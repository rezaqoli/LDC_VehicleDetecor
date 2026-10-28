// ============================================================
// hal_esp32.cpp  —  on-device pass-throughs
// ============================================================
#include "hal/Hal.h"
#include <Arduino.h>

namespace hal {

/** @brief Implements the millis now operation. */
  uint32_t millis_now() { return ::millis(); }
/** @brief Implements the sleep ms operation. */
  void     sleep_ms(uint32_t ms) { vTaskDelay(pdMS_TO_TICKS(ms)); }

/** @brief Implements the adc read milli volts operation. */
  uint32_t adcReadMilliVolts(int pin) { return ::analogReadMilliVolts(pin); }
/** @brief Implements the set adc mock operation. */
  void     setAdcMock(int, uint32_t)  { /* no-op on device */ }

/** @brief Implements the unix time sec operation. */
  int64_t  unixTimeSec() { return (int64_t)::time(nullptr); }
/** @brief Implements the set unix time sec operation. */
  void     setUnixTimeSec(int64_t) { /* not used on device */ }

}  // namespace hal
