#include "VehFuncsCommon.h"
#include "NodeName.h"

extern float iniDefaultSteerAngle;

SteerPart ReadSteerPart(RwFrame *frame)
{
	// The frame under 'steering_dummy' can have any name, so check the length
	// before looking at a fixed position
	const char *name = GetFrameNodeName(frame);
	const size_t length = strlen(name);

	SteerPart part = { frame, iniDefaultSteerAngle, 1.0f };

	if (name[0] == 'f') {
		//f_steer180
		if (length > 7 && isdigit((unsigned char)name[7])) {
			part.mult = (float)ParseInt(&name[7]);
		}
	}
	else { //movsteer or steering
		//movsteer_0.5
		part.mult = 90.0f;
		if (length > 9 && name[8] == '_' && isdigit((unsigned char)name[9])) {
			part.extraMult = ParseFloat(&name[9], 1.0f);
		}
	}
	return part;
}

void ProcessSteer(CVehicle *vehicle, vector<SteerPart> &parts)
{
	const float baseAngle = (vehicle->m_fSteerAngle * (-1.666666f));

	// Taken by reference: this used to copy the whole list every frame, for
	// every vehicle on screen.
	for (vector<SteerPart>::iterator it = parts.begin(); it != parts.end(); )
	{
		RwFrame *frame = it->frame;
		if (!IsFrameOwnedBy(frame, vehicle))
		{
			it = parts.erase(it);
			continue;
		}

		float angle = baseAngle;
		angle *= it->mult;
		angle *= it->extraMult;

		RestoreMatrixBackup(&frame->modelling, FRAME_EXTENSION(frame)->origMatrix);
		RwFrameRotate(frame, (RwV3d*)0x008D2E0C, angle, rwCOMBINEPRECONCAT);
		RwFrameUpdateObjects(frame);
		++it;
	}
}
