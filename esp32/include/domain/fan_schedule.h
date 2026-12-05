#pragma once

#include "app/state.h"
#include "domain/duty_rest.h"
#include <cstdint>

// Generic fan duty-cycle engine, one instance per reason to run the fan.
//
// Call every tick with the desired cycle:
//   active=false -> cycle stopped, cycle.on false.
//   active=true  -> cycle runs, starting with an ON phase unless the cycle was on
//                   less than offSeconds ago; then it waits out the rest of that off period.
// Changing (on,off) while running restarts the cycle.
void dutyCycleUpdate(DutyCycle& cycle, bool active, uint32_t onSeconds,
                     uint32_t offSeconds);
