#include "VehFuncsCommon.h"
#include "NodeName.h"
#include "MatrixBackup.h"

PedalPart ReadPedalPart(RwFrame *frame)
{
	static const char *const keys[3] = { "_ax=", "_ay=", "_az=" };

	const char *name = GetFrameNodeName(frame);
	PedalPart part = {};
	part.frame = frame;

	for (int i = 0; i < 3; i++)
	{
		if (const char *found = strstr(name, keys[i]))
		{
			part.used[i] = true;
			part.angle[i] = ParseFloat(found + 4);
		}
	}
	return part;
}

void ProcessPedal(CVehicle *vehicle, vector<PedalPart> &parts, int mode)
{
	static const unsigned int axes[3] = { 0x008D2E00, 0x008D2E0C, 0x008D2E18 }; // x, y, z

	const bool engineRunning = vehicle->m_nVehicleFlags.bEngineOn && vehicle->m_fHealth > 0 && !vehicle->m_nVehicleFlags.bEngineBroken && !vehicle->m_nVehicleFlags.bIsDrowning;

	ExtendedData &xdata = xData.Get(vehicle);
	const float pedal = (mode == 1) ? xdata.smoothGasPedal : xdata.smoothBrakePedal;

	// Taken by reference: this used to copy the whole list every frame, for
	// every vehicle on screen.
	for (vector<PedalPart>::iterator it = parts.begin(); it != parts.end(); )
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
			for (int i = 0; i < 3; i++)
			{
				if (it->used[i])
				{
					float angle = 0.0f + pedal * it->angle[i];
					RwFrameRotate(frame, (RwV3d*)axes[i], angle, rwCOMBINEPRECONCAT);
				}
			}
		}
		RwFrameUpdateObjects(frame);
		++it;
	}
}
