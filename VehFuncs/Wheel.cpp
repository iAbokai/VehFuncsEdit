#include "VehFuncsCommon.h"
#include "Utilities.h"
#include "NodeName.h"
#include "CVisibilityPlugins.h"

extern bool createCloneNoRender;

int CVehicle__GetReplacementUpgrade(CVehicle *_this, int nodeId)
{
	return ((int(__thiscall*)(CVehicle*, int))0x6D3A50)(_this, nodeId);
}

void SetWheel(RwFrame * frame[6], CVehicle * vehicle)
{
	if (useLog) lg << "Wheel: Processing wheel \n";
	createCloneNoRender = false;
	int wheelUpgrade = CVehicle__GetReplacementUpgrade(vehicle, 2);
	bool hasTuningWheel = wheelUpgrade != -1;
	if (useLog) lg << "Wheel: upgrade " << wheelUpgrade << std::endl;
	for (int j = 0; j < 6; j++)
	{
		if (frame[j])
		{
			if (IsFrameOwnedBy(frame[j], vehicle))
			{
				const string name = GetFrameNodeName(frame[j]);

				for (int i = 8; i <= 13 && i <= (int)name.length(); i++)
				{
					if (name[i] == '\0' || name[i] == ':' || name[i] == '?') break;
					if (name[i] == '1')
					{
						int wheelId;
						int subClass = vehicle->m_nVehicleSubClass;

						switch (i)
						{
						case 8:
							if (subClass == 9 || subClass == 10) wheelId = 4;
							else wheelId = CAR_WHEEL_RF;
							break;
						case 9:
							if (subClass == 9 || subClass == 10) wheelId = 5;
							else wheelId = CAR_WHEEL_RB;
							break;
						case 10:
							wheelId = CAR_WHEEL_LB;
							break;
						case 11:
							wheelId = CAR_WHEEL_LF;
							break;
						case 12:
							wheelId = CAR_WHEEL_RM;
							break;
						case 13:
							wheelId = CAR_WHEEL_LM;
							break;
						default:
							wheelId = 0;
							break;
						}
						if (wheelId)
						{
							RwFrame * wheelFrame = nullptr;
							if (subClass == 9 || subClass == 10) {
								wheelFrame = CClumpModelInfo::GetFrameFromId(vehicle->m_pRwClump, wheelId);
							}
							else if (subClass != 5 && subClass != 6) // boats (5) and trains (6) have no car nodes
							{
								wheelFrame = reinterpret_cast<CAutomobile*>(vehicle)->m_aCarNodes[wheelId]; // this doesn't work for bikes, idkw
							}

							if (wheelFrame && frame[j]->child) {
								if (useLog) lg << "Wheel: Copying wheel: " << wheelId << " \n";
								createCloneNoRender = hasTuningWheel;
								CloneNode(frame[j]->child, vehicle->m_pRwClump, wheelFrame, false, true);
								createCloneNoRender = false;
								CVisibilityPlugins::SetFrameHierarchyId(frame[j]->child, wheelId);
							}
							else
							{
								if (useLog) lg << "Wheel: ERROR: Unable to find wheel node for: " << wheelId << " \n";
							}
						}
					}
				}
				DestroyNodeHierarchyRecursive(frame[j]->child);
				DestroyFrameAtomics(frame[j]);
				RwFrameDestroy(frame[j]);
			}
		}
		// frame is xdata.wheelFrame: don't keep pointers to the destroyed nodes
		frame[j] = nullptr;
	}
}
