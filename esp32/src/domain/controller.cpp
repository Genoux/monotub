#include "domain/controller.h"
#include "app/config.h"
#include "app/state.h"
#include "domain/fan_schedule.h"
#include "domain/humidity_control.h"
#include "services/clock.h"
#include "services/mqtt_service.h"
#include "services/prefs_store.h"

namespace {
bool sensorReadable() {
  return g.environment.ok && !isnan(g.environment.smoothedHumidityPercent);
}

// Debounce the raw band into the acted-upon band: a new band must hold for
// bandHoldSeconds before it engages. Until then the previous action stays put.
HumidityBand updateEngagedBand(float rh) {
  const HumidityBand band = classifyBand(rh);
  if (band != g.runtime.currentBand) {
    g.runtime.currentBand = band;
    g.runtime.bandEnteredAt = millis();
  }
  if (g.runtime.engagedBand == HumidityBand::Unknown ||
      bandHoldRemainingSeconds() == 0) {
    g.runtime.engagedBand = g.runtime.currentBand;
  }
  return g.runtime.engagedBand;
}

void driveMistForBand(HumidityBand band) {
  switch (mistIntentForBand(band)) {
    case MistIntent::On:
      g.actuators.automationMistOn = true;
      break;
    case MistIntent::Off:
      g.actuators.automationMistOn = false;
      break;
    case MistIntent::Hold:
      break;
  }
}

void runVentCycle(bool active) {
  dutyCycleUpdate(g.runtime.ventCycle, active, g.fanSettings.ventOnSeconds,
                  g.fanSettings.ventOffSeconds);
}

void runFaeCycle(bool active) {
  dutyCycleUpdate(g.runtime.faeCycle, active, g.fanSettings.faeOnSeconds,
                  g.fanSettings.faeOffSeconds);
}

void stopFanCycles() {
  runVentCycle(false);
  runFaeCycle(false);
}

void resetBandTracking() {
  g.runtime.currentBand = HumidityBand::Unknown;
  g.runtime.engagedBand = HumidityBand::Unknown;
  g.runtime.bandEnteredAt = 0;
}

void evaluateFruit() {
  // Fresh air is about CO2, not humidity, so it keeps its timer even without a sensor.
  runFaeCycle(true);
  if (!sensorReadable()) {
    g.actuators.automationMistOn = true;  // safe fallback: keep humidity up
    runVentCycle(false);
    resetBandTracking();
    return;
  }
  const HumidityBand band = updateEngagedBand(g.environment.smoothedHumidityPercent);
  driveMistForBand(band);
  runVentCycle(fanModeForBand(band) == FanMode::Vent);
}

void evaluateAutomation() {
  switch (g.grow.mode) {
    case GrowMode::Manual:
      stopFanCycles();
      return;
    case GrowMode::Colonize:
      stopFanCycles();
      g.actuators.automationMistOn = false;
      // Bands still classify so a drying tub shows up as too_dry.
      if (sensorReadable()) {
        updateEngagedBand(g.environment.smoothedHumidityPercent);
      } else {
        resetBandTracking();
      }
      return;
    case GrowMode::Fruit:
      evaluateFruit();
      return;
  }
}

bool resolveFanOn() {
  switch (g.grow.mode) {
    case GrowMode::Manual:
      return g.actuators.manualFanOn;
    case GrowMode::Colonize:
      return false;
    case GrowMode::Fruit:
    default:
      return g.runtime.ventCycle.on || g.runtime.faeCycle.on;
  }
}

bool resolveMistOn() {
  switch (g.grow.mode) {
    case GrowMode::Manual:
      return g.actuators.manualMistOn;
    case GrowMode::Colonize:
      return false;
    case GrowMode::Fruit:
    default:
      return g.actuators.automationMistOn;
  }
}

FanReason automatedFanReason() {
  if (g.runtime.ventCycle.on) return FanReason::Vent;
  if (g.runtime.faeCycle.on) return FanReason::Fae;
  return FanReason::Off;
}

void assignReasons() {
  if (g.grow.mode == GrowMode::Manual) {
    g.actuators.fanReason =
        g.actuators.manualFanOn ? FanReason::Manual : FanReason::Off;
    g.actuators.mistReason = MistReason::Manual;
    return;
  }
  g.actuators.mistReason = MistReason::HumidityAutomation;
  g.actuators.fanReason = automatedFanReason();
}

void datePhaseOnceClockSyncs() {
  if (g.runtime.phaseChangedAtMillis == 0) return;
  uint32_t now;
  if (!clockNow(now)) return;
  g.grow.phaseStartedAt = now - (millis() - g.runtime.phaseChangedAtMillis) / 1000UL;
  g.runtime.phaseChangedAtMillis = 0;
  prefsSave();
}

void startPhaseClock() {
  uint32_t now;
  if (clockNow(now)) {
    g.grow.phaseStartedAt = now;
    g.runtime.phaseChangedAtMillis = 0;
  } else {
    g.grow.phaseStartedAt = 0;
    g.runtime.phaseChangedAtMillis = millis();
  }
}
}  // namespace

void controllerInit() {
  stopFanCycles();
  resetBandTracking();
}

ActuatorChanges controllerApplyOutputs() {
  assignReasons();
  return actuatorsApply(resolveFanOn(), resolveMistOn());
}

ActuatorChanges controllerForceApplyOutputs() {
  assignReasons();
  return actuatorsForceApply(resolveFanOn(), resolveMistOn());
}

ActuatorChanges controllerTick() {
  if (millis() - g.runtime.lastControllerAt <= CONTROLLER_INTERVAL_MS) {
    return {};
  }
  g.runtime.lastControllerAt = millis();
  datePhaseOnceClockSyncs();
  evaluateAutomation();
  return controllerApplyOutputs();
}

ActuatorChanges controllerSetMode(GrowMode mode) {
  if (mode == g.grow.mode) return controllerApplyOutputs();

  if (mode == GrowMode::Manual) {
    // Hand over without a jump: manual mode starts from whatever the relays
    // are doing now, not from a manual state saved before automation ran.
    g.actuators.manualFanOn = g.actuators.fanOn;
    g.actuators.manualMistOn = g.actuators.mistOn;
  }

  g.grow.mode = mode;
  startPhaseClock();
  stopFanCycles();
  resetBandTracking();
  prefsSave();
  mqttPublishLog("MODE %s", growModeName(mode));
  return controllerApplyOutputs();
}

ActuatorChanges controllerSetFanEnabled(bool enabled) {
  if (enabled == g.actuators.manualFanOn) return {};

  g.actuators.manualFanOn = enabled;
  prefsSave();
  return controllerApplyOutputs();
}

ActuatorChanges controllerToggleFan() {
  return controllerSetFanEnabled(!g.actuators.manualFanOn);
}

ActuatorChanges controllerSetMistEnabled(bool enabled) {
  if (enabled == g.actuators.manualMistOn) return {};

  g.actuators.manualMistOn = enabled;
  prefsSave();
  return controllerApplyOutputs();
}

ActuatorChanges controllerToggleMist() {
  return controllerSetMistEnabled(!g.actuators.manualMistOn);
}
