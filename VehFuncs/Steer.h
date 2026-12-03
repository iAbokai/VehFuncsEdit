#pragma once
#include "VehFuncsCommon.h"
SteerPart ReadSteerPart(RwFrame *frame);
void ProcessSteer(CVehicle *vehicle, vector<SteerPart> &parts);
