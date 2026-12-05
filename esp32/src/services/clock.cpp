#include "services/clock.h"
#include <Arduino.h>
#include <time.h>

namespace {
// Any time before 2023-11-14 means SNTP has not answered yet (the epoch starts at 1970).
constexpr time_t SYNCED_AFTER = 1700000000;
}  // namespace

// Must run after WiFi init: configTime() before the TCP/IP stack is up crashes on ESP32.
void clockInit() { configTime(0, 0, "pool.ntp.org", "time.google.com"); }

bool clockNow(uint32_t& unixSeconds) {
  const time_t now = time(nullptr);
  if (now < SYNCED_AFTER) return false;
  unixSeconds = (uint32_t)now;
  return true;
}
