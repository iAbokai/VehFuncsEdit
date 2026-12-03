#pragma once
#include "VehFuncsCommon.h"

RotatingPart ReadRotatingPart(RwFrame *frame);
void ProcessRotatePart(CVehicle *vehicle, vector<RotatingPart> &parts, bool isGear);
