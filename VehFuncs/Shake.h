#pragma once
#include "VehFuncsCommon.h"
ShakePart ReadShakePart(RwFrame *frame);
void ProcessShake(CVehicle *vehicle, vector<ShakePart> &parts);
