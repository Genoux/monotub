#pragma once

#include <cstdint>

// Milliseconds still to rest before the fan may run again; 0 when it may run now.
// lastOnEndedAt == 0 means the cycle has not run since boot.
inline uint32_t ventRestRemainingMs(uint32_t now, uint32_t lastOnEndedAt,
                                    uint32_t offSeconds) {
  if (lastOnEndedAt == 0) return 0;
  const uint32_t restMs = offSeconds * 1000UL;
  const uint32_t elapsed = now - lastOnEndedAt;
  return elapsed >= restMs ? 0 : restMs - elapsed;
}
