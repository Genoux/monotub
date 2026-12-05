#pragma once

#include <cstdint>

// Wall-clock time from NTP, used only to date the grow phase.
void clockInit();
// Unix seconds, or false until NTP has synced since boot.
bool clockNow(uint32_t& unixSeconds);
