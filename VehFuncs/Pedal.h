#pragma once
#include "VehFuncsCommon.h"
PedalPart ReadPedalPart(RwFrame *frame);
void ProcessPedal(CVehicle *vehicle, vector<PedalPart> &parts, int mode);
