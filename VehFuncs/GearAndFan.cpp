#include "VehFuncsCommon.h"
#include "NodeName.h"
#include "CTimer.h"

RotatingPart ReadRotatingPart(RwFrame *frame)
{
	const char *name = GetFrameNodeName(frame);
	RotatingPart part = { frame, 1.0f, (RwV3d *)0x008D2E0C }; //y

	if (const char *found = strstr(name, "_mu=")) part.mult = ParseFloat(found + 4, 1.0f);

	// Find axis
	if (strstr(name, "_x")) part.axis = (RwV3d *)0x008D2E00;
	if (strstr(name, "_z")) part.axis = (RwV3d *)0x008D2E18;

	return part;
}

void ProcessRotatePart(CVehicle *vehicle, vector<RotatingPart> &parts, bool isGear)
{
	const float baseSpeed = 0.0f + CTimer::ms_fTimeStep * 22.0f;

	float gasSpeed = 0.0f;
	if (isGear)
	{
		ExtendedData &xdata = xData.Get(vehicle);
		gasSpeed = CTimer::ms_fTimeStep * fabsf(xdata.smoothGasPedal * 13.0f);
	}

	// Taken by reference: this used to copy the whole list every frame, for
	// every vehicle on screen.
	for (vector<RotatingPart>::iterator it = parts.begin(); it != parts.end(); )
	{
		if (!IsFrameOwnedBy(it->frame, vehicle))
		{
			it = parts.erase(it);
			continue;
		}

		float speedMult = baseSpeed * it->mult;
		if (isGear) speedMult += gasSpeed;

		RwFrameRotate(it->frame, it->axis, speedMult, rwCOMBINEPRECONCAT);
		RwFrameUpdateObjects(it->frame);
		++it;
	}
}
