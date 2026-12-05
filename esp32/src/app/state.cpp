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


const char* growPhaseName(GrowPhase phase) {
  return phase == GrowPhase::Colonize ? "colonize" : "fruit";
}

bool parseGrowPhase(const String& name, GrowPhase& phase) {
  for (GrowPhase candidate : {GrowPhase::Colonize, GrowPhase::Fruit}) {
    if (name.equalsIgnoreCase(growPhaseName(candidate))) {
      phase = candidate;
      return true;
    }
  }
  return false;
}
