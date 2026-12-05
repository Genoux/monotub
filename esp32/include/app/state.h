#pragma once

#include "app/config.h"
#include <Arduino.h>

enum class FanReason {
  Off,
  Manual,
  Fae,
  Vent,
};

// Manual: the switches drive the relays. Colonize: both relays held off, RH only watched.
// Fruit: the band model drives the mist, the fresh-air timer and high-RH vents drive the fan.
enum class GrowMode {
  Manual,
  Colonize,
  Fruit,
};

enum class MistReason {
  Manual,
  HumidityAutomation,
};

enum class HumidityBand {
  Unknown,
  TooDry,
  Recovering,
  Healthy,
  Drying,
  TooWet,
};

struct EnvironmentState {
  float humidityPercent = NAN;
  float temperatureC = NAN;
  float smoothedHumidityPercent = NAN;
  float simulatedHumidityPercent = 88.0F;
  uint8_t sampleCount = 0;
  bool ok = false;
  bool simulationEnabled = false;
  uint32_t lastReadAt = 0;
};

struct FanSettings {
  uint32_t ventOnSeconds = DEFAULT_VENT_ON_SECONDS;
  uint32_t ventOffSeconds = DEFAULT_VENT_OFF_SECONDS;
  uint32_t faeOnSeconds = DEFAULT_FAE_ON_SECONDS;
  uint32_t faeOffSeconds = DEFAULT_FAE_OFF_SECONDS;
};

struct GrowSettings {
  GrowMode mode = GrowMode::Manual;
  // Set by the server when a preset stage is applied; the firmware only stores and reports it.
  String presetLabel;
  // Unix seconds when the mode last changed; 0 until NTP has synced.
  uint32_t phaseStartedAt = 0;
};

struct HumiditySettings {
  float rhDryBelow = DEFAULT_RH_DRY_BELOW;
  float rhBandLow = DEFAULT_RH_BAND_LOW;
  float rhBandHigh = DEFAULT_RH_BAND_HIGH;
  float rhWetAbove = DEFAULT_RH_WET_ABOVE;
  uint32_t bandHoldSeconds = DEFAULT_BAND_HOLD_SECONDS;
};

struct ActuatorState {
  bool fanOn = false;
  bool mistOn = false;
  bool manualFanOn = false;
  bool manualMistOn = true;
  bool automationMistOn = true;
  FanReason fanReason = FanReason::Off;
  MistReason mistReason = MistReason::Manual;
};

struct DutyCycle {
  explicit DutyCycle(const char* cycleName) : name(cycleName) {}
  const char* name;
  uint32_t onSeconds = 0;  // active cycle signature (0 = stopped)
  uint32_t offSeconds = 0;
  bool on = false;
  uint32_t nextToggleAt = 0;
  uint32_t lastOnEndedAt = 0;
};

struct RuntimeState {
  DutyCycle ventCycle = DutyCycle("VENT");
  DutyCycle faeCycle = DutyCycle("FAE");
  // Mode change made before NTP synced; phaseStartedAt is back-dated once it does.
  uint32_t phaseChangedAtMillis = 0;
  // Humidity band debounce.
  HumidityBand currentBand = HumidityBand::Unknown;   // candidate from latest RH
  HumidityBand engagedBand = HumidityBand::Unknown;   // acted-upon band (after hold)
  uint32_t bandEnteredAt = 0;
  // Infrastructure timers.
  uint32_t lastStatusAt = 0;
  uint32_t lastControllerAt = 0;
  uint32_t lastMqttRetry = 0;
  uint32_t lastWifiRetry = 0;
  uint32_t relayCommandSuppressUntil = 0;
  uint32_t relayBootSuppressUntil = 0;
  uint32_t lastRelayCommandAt = 0;
};

struct MqttSettings {
  String host;
  uint16_t port = 1883;
};

struct MonotubState {
  EnvironmentState environment;
  FanSettings fanSettings;
  HumiditySettings humiditySettings;
  GrowSettings grow;
  ActuatorState actuators;
  RuntimeState runtime;
  MqttSettings mqtt;
};

extern MonotubState g;

const char* fanReasonName(FanReason reason);
const char* mistReasonName(MistReason reason);
const char* growModeName(GrowMode mode);
bool parseGrowMode(const String& name, GrowMode& mode);
