#include "domain/fan_schedule.h"
#include "services/mqtt_service.h"

namespace {
void setOn(DutyCycle& cycle, bool on) {
  if (cycle.on && !on) cycle.lastOnEndedAt = millis();
  cycle.on = on;
}

void stopCycle(DutyCycle& cycle) {
  setOn(cycle, false);
  cycle.nextToggleAt = 0;
  cycle.onSeconds = 0;
  cycle.offSeconds = 0;
}

void startCycle(DutyCycle& cycle, uint32_t onSeconds, uint32_t offSeconds) {
  cycle.onSeconds = onSeconds;
  cycle.offSeconds = offSeconds;
  // Leaving the vent band stops the cycle; without this rest, each return to it
  // vented at once and the off period never applied (fan every ~50 s instead of 95 s).
  const uint32_t restMs = ventRestRemainingMs(millis(), cycle.lastOnEndedAt, offSeconds);
  const bool runNow = restMs == 0;
  setOn(cycle, runNow);
  const uint32_t phaseMs = runNow ? onSeconds * 1000UL : restMs;
  cycle.nextToggleAt = millis() + phaseMs;
  mqttPublishLog("%s start %s for %us (on=%us off=%us)", cycle.name,
                 runNow ? "ON" : "OFF", (phaseMs + 999UL) / 1000UL, onSeconds,
                 offSeconds);
}
}  // namespace

void dutyCycleUpdate(DutyCycle& cycle, bool active, uint32_t onSeconds,
                     uint32_t offSeconds) {
  if (!active || onSeconds == 0 || offSeconds == 0) {
    if (cycle.onSeconds != 0 || cycle.on) stopCycle(cycle);
    return;
  }

  const bool stopped = cycle.onSeconds == 0;
  const bool paramsChanged =
      !stopped && (cycle.onSeconds != onSeconds || cycle.offSeconds != offSeconds);
  if (stopped || paramsChanged) {
    startCycle(cycle, onSeconds, offSeconds);
    return;
  }

  if ((int32_t)(millis() - cycle.nextToggleAt) < 0) return;

  setOn(cycle, !cycle.on);
  const uint32_t phaseSeconds = cycle.on ? onSeconds : offSeconds;
  cycle.nextToggleAt = millis() + phaseSeconds * 1000UL;
  mqttPublishLog("%s %s for %us (on=%us off=%us)", cycle.name,
                 cycle.on ? "ON" : "OFF", phaseSeconds, onSeconds, offSeconds);
}
