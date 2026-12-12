// ============================================================
// Tasks.cpp  —  FreeRTOS task implementations
// ============================================================
#include "Tasks.h"
#include "SensorDriver.h"
#include "WsUtils.h"
#include "esp_timer.h"
#include "TrafficStats.h"
#include "DetectionControl.h"
#include "TrafficMonitor.h"
#include "MqttHandler.h"
#include "OtaUpdater.h"
#include "PersistentConfig.h"
#include "freertos/event_groups.h"
#include <atomic>

const u8_t LedSensors[8] = {LEDs1, LEDs2, LEDs3, LEDs4, LEDs5, LEDs6, LEDs7, LEDs8 };
// ============================================================
// Internal helpers (file-scoped)
// ============================================================
static portMUX_TYPE eventPoolMux = portMUX_INITIALIZER_UNLOCKED;

static EventResult *allocEventSlot()
{
  EventResult *slot = nullptr;
  if (freeEventQueue && xQueueReceive(freeEventQueue, &slot, 0) == pdTRUE)
  {
    portENTER_CRITICAL(&eventPoolMux);
    if (slot >= eventPool && slot < eventPool + EVENT_POOL_SIZE)
      eventPoolRefs[slot - eventPool] = 1;
    portEXIT_CRITICAL(&eventPoolMux);
    return slot;
  }
  return nullptr;
}

/** @brief Implements the retain event slot operation. */
static void retainEventSlot(EventResult *slot)
{
  if (slot && slot >= eventPool && slot < eventPool + EVENT_POOL_SIZE)
  {
    portENTER_CRITICAL(&eventPoolMux);
    eventPoolRefs[slot - eventPool]++;
    portEXIT_CRITICAL(&eventPoolMux);
  }
}

/** @brief Implements the release event slot operation. */
void releaseEventSlot(EventResult *slot)
{
  if (slot && freeEventQueue)
  {
    bool release = true;
    if (slot >= eventPool && slot < eventPool + EVENT_POOL_SIZE)
    {
      portENTER_CRITICAL(&eventPoolMux);
      uint8_t &refs = eventPoolRefs[slot - eventPool];
      if (refs > 1)
      {
        refs--;
        release = false;
      }
      else
        refs = 0;
      portEXIT_CRITICAL(&eventPoolMux);
    }
    if (release)
      xQueueSend(freeEventQueue, &slot, 0);
  }
}

/** @brief Implements the on recalibrate operation. */
static void onRecalibrate(const char *id)
{
  char msg[64];
  snprintf(msg, sizeof(msg), "AUTO_RECALIBRATED|%s", id);
  wsSend(msg);
}

// ============================================================
// Task: Sensor Reading (core 0, 8192 stack)
// ============================================================
void taskSensorReading(void *)
{
  TickType_t wake = xTaskGetTickCount();
  while (true)
  {
    vTaskDelayUntil(&wake, pdMS_TO_TICKS(SAMPLING_MS));
    RawFrame frame = {};
    for (int s = 0; s < 2; s++)
      for (int ch = 0; ch < 4; ch++)
        frame.filtered[s][ch] = 0;
    frame.ts_us = esp_timer_get_time();
    #ifdef ESP32s3
    readSensorChannels<TwoWire>(I2C_Bus0, i2c0Mutex, ldc1, frame, 0);
    readSensorChannels<TwoWire>(I2C_Bus1, i2c1Mutex, ldc2, frame, 1);
    #else
    readSensorChannels<SoftWire>(I2C_Bus0, i2c0Mutex, ldc1, frame, 0);
    readSensorChannels<SoftWire>(I2C_Bus1, i2c1Mutex, ldc2, frame, 1);
    #endif

    if (rawQueue)
      xQueueSend(rawQueue, &frame, 0);
  }
}

/** @brief Implements the led blink operation. */
void ledBlink(u8_t pin, uint32_t interval_ms)
{
  static uint32_t last_toggle_ms[8] = {0,0,0,0,0,0,0,0};
  uint32_t now = esp_timer_get_time() / 1000; // Convert to milliseconds
  if (now - last_toggle_ms[pin] >= interval_ms)
  {
    digitalWrite(LedSensors[pin], !digitalRead(LedSensors[pin]));
    last_toggle_ms[pin] = now;
  }
}

// ============================================================
// Task: Detector (core 0, 12288 stack)
// ============================================================
void taskDetector(void *)
{
  RawFrame frame;
  static EventResult ev;
  static uint32_t ledOffTime[8] = {0,0,0,0,0,0,0,0};
  static bool ledActive[8] = {0,0,0,0,0,0,0,0};

  for (int s = 0; s < 2; s++)
    for (int ch = 0; ch < 4; ch++)
    {
      det[s][ch].onRecalibrateNeeded = onRecalibrate;
      det[s][ch].startCalibration();
    }

  while (true)
  {
    if (xQueueReceive(rawQueue, &frame, pdMS_TO_TICKS(10)) == pdTRUE)
    {
      if (g_detectionPaused)
      {
        // Paused: drop the frame so the queue doesn't grow.
        continue;
      }
      for (int s = 0; s < 2; s++)
      {
        for (int ch = 0; ch < 4; ch++)
        {
          uint32_t val = frame.filtered[s][ch];
          if (val == 0)
          {
            det[s][ch].noteInvalidSample((uint32_t)(frame.ts_us / 1000));
            continue;
          }
          if (det[s][ch].feed(val, frame.ts_us, ev))
          {
            trafficMonitorOnRawEvent(ev);

            if (det[s][ch].isDualLoopMode())
            {
              EventResult *slot = allocEventSlot();
              if (slot)
              {
                *slot = ev;
                if (xQueueSend(eventQueue, &slot, 0) != pdTRUE)
                {
                  Serial.printf("[%s] Event queue full - dropping event\n", ev.channel_id);
                  releaseEventSlot(slot);
                }
              }
              else
              {
                Serial.printf("[%s] Event pool exhausted - dropping dual-loop event\n",
                              det[s][ch].id());
              }
            }
            else
            {
              reportEvent(ev, wsSend);
              trafficMonitorOnSingleEvent(ev);
              ledOffTime[s*4 + ch] = esp_timer_get_time() / 1000 + 500; // Convert to milliseconds + 500ms blink
              digitalWrite(LedSensors[s*4 + ch], HIGH);
              ledActive[s*4 + ch ] = true;
            }
          }
        }
      }

      // Update latestData snapshot
      if (xSemaphoreTake(dataMutex, pdMS_TO_TICKS(5)) == pdTRUE)
      {
        for (int ch = 0; ch < 4; ch++)
        {
          latestData.filtered1[ch] = frame.filtered[0][ch];
          latestData.filtered2[ch] = frame.filtered[1][ch];
          latestData.mean1[ch] = det[0][ch].baseline();
          latestData.mean2[ch] = det[1][ch].baseline();
          latestData.stdDev1[ch] = det[0][ch].noiseStd();
          latestData.stdDev2[ch] = det[1][ch].noiseStd();
          latestData.anomalyScore1[ch] = (uint8_t)fminf(100.0f, fabsf(det[0][ch].currentAnomaly()) * 100000.0f);
          latestData.anomalyScore2[ch] = (uint8_t)fminf(100.0f, fabsf(det[1][ch].currentAnomaly()) * 100000.0f);
          const char *status1 = det[0][ch].health() == SensorHealth::FAULT ? "FAULT" :
                                det[0][ch].health() == SensorHealth::DEGRADED ? "DEGRAD" : "OK";
          const char *status2 = det[1][ch].health() == SensorHealth::FAULT ? "FAULT" :
                                det[1][ch].health() == SensorHealth::DEGRADED ? "DEGRAD" : "OK";
          strncpy(latestData.status1[ch], status1, sizeof(latestData.status1[ch]) - 1);
          latestData.status1[ch][sizeof(latestData.status1[ch]) - 1] = '\0';
          strncpy(latestData.status2[ch], status2, sizeof(latestData.status2[ch]) - 1);
          latestData.status2[ch][sizeof(latestData.status2[ch]) - 1] = '\0';
        }
        latestData.valid = true;
        xSemaphoreGive(dataMutex);
      }
    }

    // LED blink (2s toggle)
    static uint32_t last_toggle_us = 0;
    uint32_t now = esp_timer_get_time() / 1000;
    if (now - last_toggle_us >= 2000)
    {
      digitalWrite(ESP_RUN_LED, !digitalRead(ESP_RUN_LED));
      last_toggle_us = now;
    }

    for(u8_t i = 0 ; i<8 ; i++)
    {
      if(ledActive[i] & now >= ledOffTime[i])
      {
        digitalWrite(LedSensors[i] , LOW);
        ledActive[i] = false;
      }
    }
    

    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

// ============================================================
// Task: Speed Match (core 0, 12288 stack)
// ============================================================
void taskSpeedMatch(void *)
{
  while (true)
  {
    EventResult *ev = nullptr;
    if (xQueueReceive(eventQueue, &ev, pdMS_TO_TICKS(20)) == pdTRUE)
    {
      if (g_detectionPaused)
      {
        // Paused: don't process events; release the slot and skip.
        releaseEventSlot(ev);
        continue;
      }
      uint8_t matchCount = 0;
      for (uint8_t i = 0; i < SPEED_PAIR_COUNT; i++)
      {
        LoopConfig &cfgPair = loopCfg[i];
        SpeedPairState &st = speedState[i];
        if (!cfgPair.dualLoop)
          continue;

        char id1[8], id2[8];
        formatLoopChannelId(cfgPair.sensor1, cfgPair.ch1, id1, sizeof(id1));
        formatLoopChannelId(cfgPair.sensor2, cfgPair.ch2, id2, sizeof(id2));

        if (ev && strcmp(ev->channel_id, id1) == 0)
        {
          if (st.e1)
            releaseEventSlot(st.e1);
          if (matchCount > 0)
            retainEventSlot(ev);
          st.e1 = ev;
          st.h1 = true;
          matchCount++;
        }
        if (ev && strcmp(ev->channel_id, id2) == 0)
        {
          if (st.e2)
            releaseEventSlot(st.e2);
          if (matchCount > 0)
            retainEventSlot(ev);
          st.e2 = ev;
          st.h2 = true;
          matchCount++;
        }
      }
      if (matchCount == 0)
        releaseEventSlot(ev);
    }

    const uint64_t now_us = (uint64_t)esp_timer_get_time();
    for (uint8_t i = 0; i < SPEED_PAIR_COUNT; i++)
    {
      LoopConfig &cfgPair = loopCfg[i];
      SpeedPairState &st = speedState[i];
      if (!cfgPair.dualLoop)
        continue;

      // A lone event must not hold an event-pool slot indefinitely while
      // waiting for a partner that will never arrive.
      if (st.h1 && !st.h2 && st.e1 &&
          now_us - (uint64_t)st.e1->end_us > SPEED_PAIR_TIMEOUT_US)
      {
        releaseEventSlot(st.e1);
        st.e1 = nullptr;
        st.h1 = false;
      }
      if (st.h2 && !st.h1 && st.e2 &&
          now_us - (uint64_t)st.e2->end_us > SPEED_PAIR_TIMEOUT_US)
      {
        releaseEventSlot(st.e2);
        st.e2 = nullptr;
        st.h2 = false;
      }

      if (!st.h1 || !st.h2 || !st.e1 || !st.e2)
        continue;

      char id1[8], id2[8];
      formatLoopChannelId(cfgPair.sensor1, cfgPair.ch1, id1, sizeof(id1));
      formatLoopChannelId(cfgPair.sensor2, cfgPair.ch2, id2, sizeof(id2));

      if (strcmp(id1, id2) == 0)
      {
        releaseEventSlot(st.e1);
        releaseEventSlot(st.e2);
        st.e1 = nullptr;
        st.e2 = nullptr;
        st.h1 = st.h2 = false;
        continue;
      }

      uint32_t event_delta_us = (st.e1->end_us > st.e2->end_us) ? (st.e1->end_us - st.e2->end_us) : (st.e2->end_us - st.e1->end_us);
      if (event_delta_us > SPEED_PAIR_TIMEOUT_US)
      {
        releaseEventSlot(st.e1);
        releaseEventSlot(st.e2);
        st.e1 = nullptr;
        st.e2 = nullptr;
        st.h1 = st.h2 = false;
        continue;
      }

      float delay_ms = event_delta_us / 1000.0f;
      float abs_delay_ms = fabsf(delay_ms);

      if (abs_delay_ms > 0.05f && abs_delay_ms < 1000.0f)
      {
        float speed_ms = cfgPair.distance / (abs_delay_ms / 1000.0f);

        float length = speed_ms * ((st.e1->duration_ms + st.e2->duration_ms) * 0.5f / 1000.0f);
        st.e1->estimated_length_m = length;
        st.e2->estimated_length_m = length;
        st.e1->spatial_speed_ms = speed_ms;
        st.e2->spatial_speed_ms = speed_ms;
        det[cfgPair.sensor1][cfgPair.ch1].reclassify(*st.e1);
        det[cfgPair.sensor2][cfgPair.ch2].reclassify(*st.e2);
        const char *type = st.e1->vehicle_class;

        st.valid = true;
        st.last_speed_kmh = speed_ms * 3.6f;
        st.last_length_m = length;
        st.last_delay_ms = delay_ms;
        st.last_update_us = esp_timer_get_time();
        strncpy(st.last_type, type, sizeof(st.last_type) - 1);
        st.last_type[sizeof(st.last_type) - 1] = '\0';

        trafficMonitorOnDualMatch(i, st.e1, st.e2, st.last_speed_kmh);

        reportEvent(*st.e1, wsSend);
        reportEvent(*st.e2, wsSend);

        char betweenMsg[256] = {};
        if (trafficMonitorBuildBetweenLinesEvent(i, st.e1, st.e2,
                                                 st.last_speed_kmh,
                                                 betweenMsg,
                                                 sizeof(betweenMsg)))
        {
          wsSend(betweenMsg);
          #ifdef ENABLE_MQTT
            mqttPublishEvent(betweenMsg);
          #endif
          Serial.println(betweenMsg);
        }

        char msg[192];
        snprintf(msg, sizeof(msg),
                 "SPEED|idx:%u|speed:%.1f|len:%.2f|type:%s|delay:%.2f|dist:%.2f|a:%s|b:%s",
                 i, st.last_speed_kmh, st.last_length_m, st.last_type, st.last_delay_ms, cfgPair.distance, id1, id2);
        wsSend(msg);
        #ifdef ENABLE_MQTT
          mqttPublishEvent(msg);
        #endif
        Serial.println(msg);
      }

      releaseEventSlot(st.e1);
      releaseEventSlot(st.e2);
      st.e1 = nullptr;
      st.e2 = nullptr;
      st.h1 = st.h2 = false;
    }
    vTaskDelay(1);
  }
}

// ============================================================
// Task: WebServer (core 1, 8192 stack)
// ============================================================
namespace
{
constexpr EventBits_t AP_ON = BIT0;
constexpr EventBits_t AP_CLIENTS = BIT1;
constexpr EventBits_t AP_REQUEST_ON = BIT2;
constexpr EventBits_t AP_STATIONS_CHANGED = BIT3;
constexpr EventBits_t AP_TIMEOUT_CHANGED = BIT4;
constexpr EventBits_t AP_WAKE_EVENTS = AP_REQUEST_ON | AP_STATIONS_CHANGED | AP_TIMEOUT_CHANGED;
constexpr uint32_t DEFAULT_AP_IDLE_MINUTES = 20;
constexpr char AP_TIMEOUT_KEY[] = "wifi_ap_idle";

EventGroupHandle_t apEvents = nullptr;
SemaphoreHandle_t apSettingsMutex = nullptr;
std::atomic<uint32_t> apIdleMinutes{DEFAULT_AP_IDLE_MINUTES};
std::atomic<bool> apLowBattery{false};
}

bool wifiApInit()
{
  apEvents = xEventGroupCreate();
  apSettingsMutex = xSemaphoreCreateMutex();
  if (!apEvents || !apSettingsMutex) return false;

  uint32_t minutes;
  PersistentConfig::getUint(AP_TIMEOUT_KEY, &minutes, DEFAULT_AP_IDLE_MINUTES);
  if (minutes <= WIFI_AP_MAX_IDLE_MINUTES) apIdleMinutes.store(minutes);

  WiFi.setHostname(DEVICE_HOSTNAME);
  WiFi.onEvent([](WiFiEvent_t event) {
    if (event == ARDUINO_EVENT_WIFI_AP_STACONNECTED || event == ARDUINO_EVENT_WIFI_AP_STADISCONNECTED)
      xEventGroupSetBits(apEvents, AP_STATIONS_CHANGED);
  });
  wifiApRequestOn();
  return true;
}

void wifiApRequestOn() { xEventGroupSetBits(apEvents, AP_REQUEST_ON); }
bool wifiApIsOn() { return apEvents && (xEventGroupGetBits(apEvents) & AP_ON); }
bool wifiApHasClients() { return apEvents && (xEventGroupGetBits(apEvents) & AP_CLIENTS); }
uint32_t wifiApIdleMinutes() { return apIdleMinutes.load(); }
void wifiApSetLowBattery(bool low) { apLowBattery.store(low); }

bool wifiApSetIdleMinutes(uint32_t minutes)
{
  if (minutes > WIFI_AP_MAX_IDLE_MINUTES) return false;
  xSemaphoreTake(apSettingsMutex, portMAX_DELAY);
  const bool saved = minutes == wifiApIdleMinutes() || PersistentConfig::setUint(AP_TIMEOUT_KEY, minutes);
  if (saved) apIdleMinutes.store(minutes);
  xSemaphoreGive(apSettingsMutex);
  if (saved) xEventGroupSetBits(apEvents, AP_TIMEOUT_CHANGED);
  return saved;
}

void taskWebServer(void *)
{
  for (;;)
  {
    xEventGroupWaitBits(apEvents, AP_REQUEST_ON, pdTRUE, pdTRUE, portMAX_DELAY);
    if (!WiFi.mode(WIFI_AP) || !WiFi.softAP("ESP-AP"))
    {
      WiFi.mode(WIFI_OFF);
      Serial.println("[WiFi] Could not start ESP-AP");
      continue;
    }

    httpServer.begin();
    xEventGroupSetBits(apEvents, AP_ON);
    Serial.printf("[WiFi] ESP-AP at http://%s\n", WiFi.softAPIP().toString().c_str());

    int64_t idleSinceMs = esp_timer_get_time() / 1000;
    bool hadClients = false;
    EventBits_t events = 0;
    for (;;)
    {
      const int64_t nowMs = esp_timer_get_time() / 1000;
      const bool hasClients = WiFi.softAPgetStationNum() != 0;
      if (hasClients || hadClients || (events & (AP_REQUEST_ON | AP_STATIONS_CHANGED)))
        idleSinceMs = nowMs;
      hadClients = hasClients;

      TickType_t waitTicks;
      if (hasClients)
      {
        xEventGroupSetBits(apEvents, AP_CLIENTS);
        // Both OTA paths share Arduino Update's writer.
        if (!otaIsRunning()) httpServer.handleClient();
        waitTicks = pdMS_TO_TICKS(apLowBattery.load() ? 50 : 10);
      }
      else
      {
        xEventGroupClearBits(apEvents, AP_CLIENTS);
        const uint32_t minutes = wifiApIdleMinutes();
        const int64_t remainingMs = minutes * 60000LL - (nowMs - idleSinceMs);
        if (minutes == 0)
        {
          waitTicks = portMAX_DELAY;
        }
        else if (remainingMs <= 0)
        {
          // Recheck before disabling the radio in case a station just joined.
          if (WiFi.softAPgetStationNum() != 0) continue;
          if (WiFi.mode(WIFI_OFF)) break;
          Serial.println("[WiFi] Could not turn off ESP-AP");
          waitTicks = pdMS_TO_TICKS(1000);
        }
        else
        {
          // Bound the conversion for long timeouts and occasionally recheck the station count.
          waitTicks = pdMS_TO_TICKS(remainingMs > 60000 ? 60000 : remainingMs);
          if (waitTicks == 0) waitTicks = 1;
        }
      }
      events = xEventGroupWaitBits(apEvents, AP_WAKE_EVENTS, pdTRUE, pdFALSE, waitTicks);
    }

    xEventGroupClearBits(apEvents, AP_ON);
    httpServer.stop();
    Serial.println("[WiFi] ESP-AP off after idle timeout. Send WIFI_AP_ON over Serial to reopen it.");
  }
}

// ============================================================
// Task: WebSocket Loop (core 1, 12288 stack)
// ============================================================
void taskWsLoop(void *)
{
  TickType_t lastSensorSend = xTaskGetTickCount();
  const TickType_t sensorPeriod = pdMS_TO_TICKS(50);

  while (true)
  {
    xEventGroupWaitBits(apEvents, AP_CLIENTS, pdFALSE, pdTRUE, portMAX_DELAY);
    wsStart();
    while (wifiApHasClients())
    {
      wsLoop();

      WsTxMessage *msg = nullptr;
      for (uint8_t i = 0; i < 4 && xQueueReceive(wsTxQueue, &msg, 0) == pdTRUE; i++)
      {
        if (msg)
        {
          wsBroadcast(msg->text);
          xQueueSend(freeWsMsgQueue, &msg, 0);
        }
      }

      TickType_t now = xTaskGetTickCount();
      if (dataStreamOnWs && (now - lastSensorSend) >= sensorPeriod)
      {
        lastSensorSend = now;
        if (xSemaphoreTake(dataMutex, pdMS_TO_TICKS(2)) == pdTRUE)
        {
          const SensorDataSnapshot snapshot = latestData;
          xSemaphoreGive(dataMutex);
          if (snapshot.valid) sendCombinedWebSocketData(snapshot);
        }
      }

      vTaskDelay(pdMS_TO_TICKS(apLowBattery.load() ? 50 : 5));
    }
    wsStop();
    WsTxMessage *pending = nullptr;
    while (!wifiApHasClients() && xQueueReceive(wsTxQueue, &pending, 0) == pdTRUE)
      xQueueSend(freeWsMsgQueue, &pending, 0);
  }
}

// ============================================================
// Task: Traffic Stats Reporter (core 1, 4096 stack)
// ============================================================
void taskStatsReporter(void *)
{
  while (true)
  {
    trafficStatsPeriodic();
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}
