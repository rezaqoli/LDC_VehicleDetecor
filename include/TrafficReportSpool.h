#pragma once

#include <Arduino.h>

void trafficReportSpoolInit();
bool trafficReportSpoolAppend(const char *report);
// The MQTT worker is the sole consumer. Remove only after successful publish.
bool trafficReportSpoolPeek(String &report, uint32_t &id);
bool trafficReportSpoolRemove(uint32_t id);
