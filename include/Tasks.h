/** Public interface and data declarations for Tasks. */
// ============================================================
// Tasks.h  —  FreeRTOS task declarations
// ============================================================
#pragma once
#include <stdint.h>

constexpr uint32_t WIFI_AP_MAX_IDLE_MINUTES = 1440;
bool wifiApInit();
void wifiApRequestOn();
bool wifiApIsOn();
bool wifiApHasClients();
uint32_t wifiApIdleMinutes();
bool wifiApSetIdleMinutes(uint32_t minutes);
void wifiApSetLowBattery(bool low);

void taskSensorReading(void *);
void taskDetector(void *);
void taskSpeedMatch(void *);
void taskWebServer(void *);
void taskWsLoop(void *);
void taskStatsReporter(void *);
void taskPowerMonitor(void *);
void taskTimeSync(void *);
void taskGnssIdleWatcher(void *);
void taskSmsService(void *);
