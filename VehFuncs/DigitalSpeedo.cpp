#include "VehFuncsCommon.h"
#include "AtomicsVisibility.h"
#include "Utilities.h"
#include "NodeName.h"
#include "CAutomobile.h"
#include "CVisibilityPlugins.h"

///////////////////////////////////////////// Setup Speedo
// TODO: better code, like odometer

void SetupDigitalSpeedo(CVehicle * vehicle, RwFrame * frame) 
{
	if (useLog) lg << "DigitalSpeedo: Setup...\n";

	ExtendedData &xdata = xData.Get(vehicle);

	int setLod = GetDefaultLodForInteriorMinor(vehicle);

	frame = frame->child;
	if (frame != nullptr) 
	{
		int i = 0;
		RwFrame * frameDigits = nullptr;
		RwFrame * frameDigitsRoot = nullptr;

		while (i < 4) 
		{
			const char * name = GetFrameNodeName(frame);

			// Find 'digits'
			if (frameDigits == nullptr) 
			{
				if (strstr(name, "digits"))
				{
					frameDigits = frame;
					frameDigitsRoot = frame;
					frameDigits = frameDigits->child;
					if (frameDigits == nullptr) {
						if (useLog) lg << "DigitalSpeedo: (error) 'f_dspeedo' has no digits. Game may crash, fuck you \n";
						return;
					}
					i++;
				}
			}

			// Find 'digit1'
			if (xdata.speedoDigits[0] == nullptr)
			{
				if (strstr(name, "digit3"))
				{
					xdata.speedoDigits[0] = frame;
					FRAME_EXTENSION(frame)->LODdist = setLod;
					i++;
					continue;
				}
			}
			// Find 'digit2'
			if (xdata.speedoDigits[1] == nullptr)
			{
				if (strstr(name, "digit2")) 
				{
					xdata.speedoDigits[1] = frame;
					FRAME_EXTENSION(frame)->LODdist = setLod;
					i++;
					continue;
				}
			}
			// Find 'digit3'
			if (xdata.speedoDigits[2] == nullptr)
			{
				if (strstr(name, "digit1")) 
				{
					xdata.speedoDigits[2] = frame;
					FRAME_EXTENSION(frame)->LODdist = setLod;
					i++;
					continue;
				}
			}

			frame = frame->next;
			if (frame == nullptr) break;
		}

		if (i == 4) 
		{
			// Set digits to frames
			RpAtomic * tempAtomic;
			RpAtomic * newAtomic;
			for (int i = 0; i < 10; i++)
			{
				if (frameDigits == nullptr) break;
				tempAtomic = (RpAtomic *)GetFirstObject(frameDigits);
				// A digit node without a mesh has nothing to clone
				for (int j = 2; j >= 0 && tempAtomic; j--)
				{
					newAtomic = RpAtomicClone(tempAtomic);
					RpAtomicSetFrame(newAtomic, xdata.speedoDigits[j]);
					RpClumpAddAtomic(vehicle->m_pRwClump, newAtomic);
				}
				frameDigits = frameDigits->next;
			}
			DestroyNodeHierarchyRecursive(frameDigitsRoot);
		} else if (useLog) lg << "DigitalSpeedo: Error: Bad adapted \n";
	}
	return;
}



///////////////////////////////////////////// Process Speedo
// TODO: better code, like odometer

void ProcessDigitalSpeedo(CVehicle * vehicle, RwFrame * frame)
{
	ExtendedData &xdata = xData.Get(vehicle);
	if (frame->object.parent && FRAME_EXTENSION(frame)->owner == vehicle)
	{
		// A badly adapted model may not have all three digit nodes
		if (!FRAME_EXTENSION(frame)->flags.bNeverRender && xdata.speedoDigits[0] && xdata.speedoDigits[1] && xdata.speedoDigits[2])
		{
			RwFrame * frameDigit1 = xdata.speedoDigits[0];
			RwFrame * frameDigit2 = xdata.speedoDigits[1];
			RwFrame * frameDigit3 = xdata.speedoDigits[2];

			//CVector vectorSpeed = vehicle->m_vecMoveSpeed;
			//float fspeed = vectorSpeed.Magnitude() * 200.0;
			float fspeed = xdata.realisticSpeed;

			fspeed *= xdata.speedoMult;

			fspeed = fabsf(fspeed);

			//if (useLog) lg << "DigitalSpeedo: speed: " << fspeed << "\n";

			int ispeed = 0;

			if (fspeed > 1.0)
			{
				ispeed = (int)fspeed;
				if (ispeed > 999 || ispeed < 0) ispeed = 999;
			}

			const int speedDigit1 = ispeed / 100;       // X00
			const int speedDigit2 = (ispeed / 10) % 10; // 0X0
			const int speedDigit3 = ispeed % 10;        // 00X
			//if (useLog) lg << "DigitalSpeedo: " << speedDigit1 << speedDigit2 << speedDigit3 << "\n";

			if (ispeed < 100)
			{
				if (ispeed < 10)
				{
					HideAllAtomics(frameDigit1);
					HideAllAtomics(frameDigit2);
					HideAllAtomicsExcept(frameDigit3, abs(speedDigit3 - 9));
				}
				else
				{
					HideAllAtomics(frameDigit1);
					HideAllAtomicsExcept(frameDigit2, abs(speedDigit2 - 9));
					HideAllAtomicsExcept(frameDigit3, abs(speedDigit3 - 9));
				}
			}
			else
			{
				HideAllAtomicsExcept(frameDigit1, abs(speedDigit1 - 9));
				HideAllAtomicsExcept(frameDigit2, abs(speedDigit2 - 9));
				HideAllAtomicsExcept(frameDigit3, abs(speedDigit3 - 9));
			}
		}
	}
	else
	{
		ExtendedData &xdata = xData.Get(vehicle);
		xdata.speedoFrame = nullptr;
	}

	return;
}