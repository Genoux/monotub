#include "app/state.h"

MonotubState g;

const char* fanReasonName(FanReason reason) {
  switch (reason) {
    case FanReason::Manual:
      return "manual";
    case FanReason::Fae:
      return "fae";
    case FanReason::Vent:
      return "vent";
    case FanReason::Off:
    default:
      return "off";
  }
}

const char* mistReasonName(MistReason reason) {
  switch (reason) {
    case MistReason::HumidityAutomation:
      return "humidity_automation";
    case MistReason::Manual:
    default:
      return "manual";
  }
}

const char* growModeName(GrowMode mode) {
  switch (mode) {
    case GrowMode::Colonize:
      return "colonize";
    case GrowMode::Fruit:
      return "fruit";
    case GrowMode::Manual:
    default:
      return "manual";
  }
}

bool parseGrowMode(const String& name, GrowMode& mode) {
  for (GrowMode candidate : {GrowMode::Manual, GrowMode::Colonize, GrowMode::Fruit}) {
    if (name.equalsIgnoreCase(growModeName(candidate))) {
      mode = candidate;
      return true;
    }
  }
  return false;
}
