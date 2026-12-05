#pragma once

#include "app/state.h"
#include "domain/actuators.h"

void controllerInit();
ActuatorChanges controllerTick();
ActuatorChanges controllerApplyOutputs();
ActuatorChanges controllerForceApplyOutputs();
ActuatorChanges controllerSetMode(GrowMode mode);
ActuatorChanges controllerSetFanEnabled(bool enabled);
ActuatorChanges controllerToggleFan();
ActuatorChanges controllerSetMistEnabled(bool enabled);
ActuatorChanges controllerToggleMist();
