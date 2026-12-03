#include "VehFuncsCommon.h"
#include "NodeName.h"
#include "CTimer.h"
#include "PerlinNoise\SimplexNoise.h"
#include "MatrixBackup.h"

ShakePart ReadShakePart(RwFrame *frame)
{
	const char *name = GetFrameNodeName(frame);
	ShakePart part = { frame, 1.0f, 0.0f, (RwV3d*)0x008D2E0C }; //y

	// Mult noise
	if (const char *found = strstr(name, "_mu=")) part.mult = ParseFloat(found + 4, 1.0f);

	// Tilt. The value is read from 6 characters after the "_tl=" starts, as it
	// always was, because existing models are adjusted to that.
	const char *tilt = strstr(name, "_tl=");
	if (tilt && strlen(tilt) >= 6) part.tilt = ParseFloat(tilt + 6);

	// Find axis
	if (strstr(name, "_x")) part.axis = (RwV3d*)0x008D2E00;
	else if (strstr(name, "_z")) part.axis = (RwV3d*)0x008D2E18;

	return part;
}

void ProcessShake(CVehicle *vehicle, vector<ShakePart> &parts)
{
	ExtendedData &xdata = xData.Get(vehicle);

	// Process dot
	xdata.dotLife += CTimer::ms_fTimeStep * (0.2f * ((xdata.smoothGasPedal * 2.0f) + 1.0f));
	if (xdata.dotLife >= 100.0f) xdata.dotLife = 1.0f;

	const bool engineRunning = vehicle->m_nVehicleFlags.bEngineOn && vehicle->m_fHealth > 0 && !vehicle->m_nVehicleFlags.bEngineBroken && !vehicle->m_nVehicleFlags.bIsDrowning;

	// Get noise (the same for every part of this vehicle)
	const float noise = engineRunning ? SimplexNoise::noise(xdata.dotLife) : 0.0f;

	// Taken by reference: this used to copy the whole list every frame, for
	// every vehicle on screen.
	for (vector<ShakePart>::iterator it = parts.begin(); it != parts.end(); )
	{
		RwFrame *frame = it->frame;
		if (!IsFrameOwnedBy(frame, vehicle))
		{
			it = parts.erase(it);
			continue;
		}

		RestoreMatrixBackup(&frame->modelling, FRAME_EXTENSION(frame)->origMatrix);

		if (engineRunning)
		{
			// Convert noise to shake (angle)
			float angle = 0.0f;
			angle += (noise * it->mult) * 0.7f;

			// Apply tilt
			angle += xdata.smoothGasPedal * it->tilt;

			// Rotate
			RwFrameRotate(frame, it->axis, angle, rwCOMBINEPRECONCAT);
		}
		RwFrameUpdateObjects(frame);
		++it;
	}
}
