#include "TrafficReportSpool.h"
#include <LittleFS.h>
#include <esp_partition.h>
#include <freertos/semphr.h>
#include <cstring>

namespace
{
constexpr char Directory[] = "/reports";
constexpr char PendingFile[] = "/reports/pending";
constexpr size_t MaxReportBytes = 1800;
constexpr uint32_t MaxReports = 240;

SemaphoreHandle_t spoolMutex = nullptr;
bool ready = false;
uint32_t oldest = 0;
uint32_t nextId = 0;
uint32_t count = 0;

void reportPath(char (&path)[24], uint32_t id)
{
  snprintf(path, sizeof(path), "%s/%08lx", Directory, (unsigned long)id);
}

bool parseReportId(const char *name, uint32_t &id)
{
  const char *slash = strrchr(name, '/');
  const char *digits = slash ? slash + 1 : name;
  if (strlen(digits) != 8) return false;
  id = 0;
  for (; *digits; ++digits)
  {
    if (*digits >= '0' && *digits <= '9') id = (id << 4) + (*digits - '0');
    else if (*digits >= 'a' && *digits <= 'f') id = (id << 4) + (*digits - 'a' + 10);
    else return false;
  }
  return true;
}

bool partitionIsBlank()
{
  const esp_partition_t *partition = esp_partition_find_first(ESP_PARTITION_TYPE_DATA,
                                                              ESP_PARTITION_SUBTYPE_DATA_SPIFFS,
                                                              "spiffs");
  if (!partition) return false;
  uint8_t bytes[512];
  for (size_t offset = 0; offset < partition->size; offset += sizeof(bytes))
  {
    const size_t remaining = partition->size - offset;
    const size_t size = remaining < sizeof(bytes) ? remaining : sizeof(bytes);
    if (esp_partition_read(partition, offset, bytes, size) != ESP_OK) return false;
    for (size_t i = 0; i < size; ++i)
      if (bytes[i] != 0xff) return false;
  }
  return true;
}

void scanReports()
{
  count = 0;
  oldest = nextId = 0;
  File dir = LittleFS.open(Directory);
  for (File file = dir.openNextFile(); file; file = dir.openNextFile())
  {
    uint32_t id;
    if (file.isDirectory() || !parseReportId(file.name(), id)) continue;
    if (count == 0 || id < oldest) oldest = id;
    if (id >= nextId) nextId = id + 1;
    ++count;
  }
}
}

void trafficReportSpoolInit()
{
  spoolMutex = xSemaphoreCreateMutex();
  if (!spoolMutex) return;
  // Only initialize an erased partition. Preserve existing data on mount errors.
  if (!LittleFS.begin() && (!partitionIsBlank() || !LittleFS.begin(true)))
  {
    Serial.println("[REPORT] Flash storage unavailable");
    return;
  }
  if (!LittleFS.exists(Directory) && !LittleFS.mkdir(Directory)) return;
  LittleFS.remove(PendingFile);
  scanReports();
  ready = true;
  Serial.printf("[REPORT] %lu reports pending in flash\n", (unsigned long)count);
}

bool trafficReportSpoolAppend(const char *report)
{
  if (!ready || !report) return false;
  const size_t length = strlen(report);
  if (length == 0 || length > MaxReportBytes) return false;

  xSemaphoreTake(spoolMutex, portMAX_DELAY);
  bool saved = false;
  if (count < MaxReports)
  {
    char path[24];
    reportPath(path, nextId);
    File file = LittleFS.open(PendingFile, FILE_WRITE);
    if (file)
    {
      const size_t written = file.write(reinterpret_cast<const uint8_t *>(report), length);
      file.close();
      // Reopen to check the stored length before committing the record name.
      File check = LittleFS.open(PendingFile, FILE_READ);
      const bool complete = check && check.size() == length;
      check.close();
      if (written == length && complete && LittleFS.rename(PendingFile, path))
      {
        if (count == 0) oldest = nextId;
        ++nextId;
        ++count;
        saved = true;
      }
    }
    if (!saved) LittleFS.remove(PendingFile);
  }
  xSemaphoreGive(spoolMutex);
  return saved;
}

bool trafficReportSpoolPeek(String &report, uint32_t &id)
{
  if (!ready) return false;
  xSemaphoreTake(spoolMutex, portMAX_DELAY);
  bool loaded = false;
  if (count != 0)
  {
    char path[24];
    reportPath(path, oldest);
    File file = LittleFS.open(path, FILE_READ);
    if (file && file.size() > 0 && file.size() <= MaxReportBytes)
    {
      char payload[MaxReportBytes + 1];
      const size_t length = file.size();
      if (file.readBytes(payload, length) == length)
      {
        payload[length] = '\0';
        report = payload;
        loaded = report.length() == length;
        id = oldest;
      }
    }
  }
  xSemaphoreGive(spoolMutex);
  return loaded;
}

bool trafficReportSpoolRemove(uint32_t id)
{
  if (!ready) return false;
  xSemaphoreTake(spoolMutex, portMAX_DELAY);
  char path[24];
  reportPath(path, id);
  const bool removed = count != 0 && id == oldest && LittleFS.remove(path);
  if (removed)
  {
    --count;
    if (count == 0) oldest = nextId = 0;
    else
    {
      ++oldest;
      reportPath(path, oldest);
      if (!LittleFS.exists(path)) scanReports();
    }
  }
  xSemaphoreGive(spoolMutex);
  return removed;
}
