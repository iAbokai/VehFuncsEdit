#include "VehFuncsCommon.h"
#include "NodeName.h"
#include "CTimer.h"
#include "MatrixBackup.h"
#include "Anims.h"
#include "CWeather.h"

const float DEFAULT_SPEED = 0.005f;

// Reads the "=ax45z10s2" values of a node name. Done once per part: the name
// doesn't change, so there is no reason to parse it on every frame.
static void ReadAnimValues(F_an *an)
{
	const bool isWiper = (an->mode == 1001);
	const size_t startNameIndex = isWiper ? 7 : 6;

	//f_an1a=ax45z10s2
	const char *name = GetFrameNodeName(an->frame);
	const size_t length = strlen(name);

	an->parsed = true;
	an->speedValue = 0.0f;
	an->ax = 0.0f;
	an->ay = isWiper ? 60.0f : 0.0f;
	an->az = 0.0f;
	an->x = 0.0f;
	an->y = 0.0f;
	an->z = 0.0f;

	if (length <= startNameIndex || name[startNameIndex] != '=') return;

	an->ay = 0.0f;

	for (size_t j = 6; j < length; j++)
	{
		switch (name[j])
		{

		case 'a':
			switch (name[(j + 1)])
			{
			case 'x':
				an->ax = ParseFloat(&name[(j + 2)]);
				break;
			case 'y':
				an->ay = ParseFloat(&name[(j + 2)]);
				break;
			case 'z':
				an->az = ParseFloat(&name[(j + 2)]);
				break;
			}
			break;

		case 's':
			an->speedValue = ParseFloat(&name[(j + 1)]);
			break;

		case 'x':
			if (name[(j - 1)] == 'a') break;
			an->x = ParseFloat(&name[(j + 1)]) * 0.01f;
			break;

		case 'y':
			if (name[(j - 1)] == 'a') break;
			an->y = ParseFloat(&name[(j + 1)]) * 0.01f;
			break;

		case 'z':
			if (name[(j - 1)] == 'a') break;
			an->z = ParseFloat(&name[(j + 1)]) * 0.01f;
			break;
		}

		if (name[j] == '_') break;
	}
}

void ProcessAnims(CVehicle *vehicle, vector<F_an*> &items)
{
	// Taken by reference: this used to copy the whole list every frame, for
	// every vehicle on screen.
	for (vector<F_an*>::iterator it = items.begin(); it != items.end(); )
	{
		F_an *an = *it;

		RwFrame *frame = an->frame;

		// Decided and advanced up front: the body below uses `continue`, and the
		// dead-node path erases the entry the loop is standing on.
		const bool keep = IsFrameOwnedBy(frame, vehicle);
		if (keep) ++it; else it = items.erase(it);

		if (keep)
		{
			bool open = false;
			int mode = an->mode;
			int submode = an->submode;
			int timeLimit = 0;

			switch (mode)
			{
			case 0: // simple ping pong
				//if (useLog) lg << "Anims: Found 'f_an" << mode << "': ping pong \n";
				if (an->progress == 1.0f)
				{
					if (an->opening)
					{
						open = false;
						an->opening = false;
					}
					else
					{
						open = false;
					}
				}
				else
				{
					if (an->progress == 0.0f)
					{
						open = true;
						an->opening = true;
					}
					else
					{
						open = an->opening;
					}
				}
				break;
			case 1: // engine off
				switch (submode)
				{
				case 0:
					//if (useLog) lg << "Anims: Found 'f_an" << mode << "' " << submode << ": engine off \n";
					if (!vehicle->m_nVehicleFlags.bEngineOn)
						open = true;
					else
						open = false;
					break;
				case 1:
					//if (useLog) lg << "Anims: Found 'f_an" << mode << "' " << submode << ": engine off or alarm on \n";
					if (!vehicle->m_nVehicleFlags.bEngineOn)
						open = true;
					else
						open = false;
					break;
				}
				break;
			case 2: // occupant
				switch (submode)
				{
				case 0:
					//if (useLog) lg << "Anims: Found 'f_an" << mode << "' " << submode << ": driver \n";
					if (vehicle->m_pDriver)
						open = true;
					else
						open = false;
					break;
				case 1:
					//if (useLog) lg << "Anims: Found 'f_an" << mode << "' " << submode << ": passenger 1 \n";
					if (vehicle->m_apPassengers[0])
						open = true;
					else
						open = false;
					break;
				case 2:
					//if (useLog) lg << "Anims: Found 'f_an" << mode << "' " << submode << ": passenger 2 \n";
					if (vehicle->m_apPassengers[1])
						open = true;
					else
						open = false;
					break;
				case 3:
					//if (useLog) lg << "Anims: Found 'f_an" << mode << "' " << submode << ": passenger 3 \n";
					if (vehicle->m_apPassengers[2])
						open = true;
					else
						open = false;
					break;
				}
				break;
			case 3: // high speed
				switch (submode)
				{
				case 0:
				case 1:
					//if (useLog) lg << "Anims: Found 'f_an" << mode << "' " << submode << ": high speed \n";
					//if (useLog) lg << "Anims: Found 'f_an" << mode << "' " << submode << ": high speed and f_spoiler \n";
					if (((vehicle->m_vecMoveSpeed.Magnitude() * 50.0f) * 3.6f) > 100.0f)
						open = true;
					else
						open = false;
					break;
				}
				break;
			case 4: // brakes
				switch (submode)
				{
				case 0:
					//if (useLog) lg << "Anims: Found 'f_an" << mode << "' " << submode << ": brake \n";
					if (vehicle->m_fBreakPedal > 0.5f)
						open = true;
					else
						open = false;
					break;
				case 1:
				case 2:
					//if (useLog) lg << "Anims: Found 'f_an" << mode << "' " << submode << ": high speed brake \n";
					//if (useLog) lg << "Anims: Found 'f_an" << mode << "' " << submode << ": high speed brake and f_spoiler \n";
					if (vehicle->m_fBreakPedal > 0.5f && ((vehicle->m_vecMoveSpeed.Magnitude() * 50.0f) * 3.6f) > 100.0f)
						open = true;
					else
						open = false;
					break;
				}
				break;
			case 5: // NOT occupant
				switch (submode)
				{
				case 0:
					//if (useLog) lg << "Anims: Found 'f_an" << mode << "' " << submode << ": driver \n";
					if (!vehicle->m_pDriver)
						open = true;
					else
						open = false;
					break;
				case 1:
					//if (useLog) lg << "Anims: Found 'f_an" << mode << "' " << submode << ": passenger 1 \n";
					if (!vehicle->m_apPassengers[0])
						open = true;
					else
						open = false;
					break;
				case 2:
					//if (useLog) lg << "Anims: Found 'f_an" << mode << "' " << submode << ": passenger 2 \n";
					if (!vehicle->m_apPassengers[1])
						open = true;
					else
						open = false;
					break;
				case 3:
					//if (useLog) lg << "Anims: Found 'f_an" << mode << "' " << submode << ": passenger 3 \n";
					if (!vehicle->m_apPassengers[2])
						open = true;
					else
						open = false;
					break;
				}
				break;
			// INTERNAL
			case 1001: //rain (f_wiper)
				timeLimit = 2000;
				if (an->progress == 1.0f)
				{
					if (an->opening)
					{
						open = false;
						an->opening = false;
					}
					else
					{
						open = false;
					}
				}
				else
				{
					if (an->progress == 0.0f)
					{
						if (CWeather::Rain > 0.1f && vehicle->m_nVehicleFlags.bEngineOn && vehicle->m_pDriver)
						{
							if (CWeather::Rain > 0.4f || CTimer::m_snTimeInMilliseconds > an->nextTimeToOpen)
							{
								open = true;
								an->opening = true;
							}
						}
					}
					else
					{
						open = an->opening;
					}
				}
				break;
			}


			if (mode != 0)
			{
				if (open)
				{
					if (an->progress == 1.0f) continue;
				}
				else
				{
					if (an->progress == 0.0f) continue;
				}
			}

			RestoreMatrixBackup(&frame->modelling, FRAME_EXTENSION(frame)->origMatrix);

			// Get values (we always need it)
			if (!an->parsed) ReadAnimValues(an);

			float speed = an->speedValue * (CTimer::ms_fTimeStep * 1.66666f) * DEFAULT_SPEED;

			// Default speed value
			if (speed == 0.0f)
			{
				speed = 4 * (CTimer::ms_fTimeStep * 1.66666f) * DEFAULT_SPEED;
			}

			// Update progress and move it
			if (open)
			{
				an->progress += speed;
				if (an->progress > 1.0f) an->progress = 1.0f;
			}
			else
			{
				an->progress -= speed;
				if (an->progress < 0.0f)
				{
					an->progress = 0.0f;
					if (timeLimit > 0)
					{
						an->nextTimeToOpen = CTimer::m_snTimeInMilliseconds + timeLimit;
					}
				}
			}

			float progress = an->progress;
			if (progress != 0.0f)
			{
				if (an->x != 0 || an->y != 0 || an->z != 0)
				{
					RwV3d vec = { (an->x * progress), (an->y * progress), (an->z * progress) };
					RwFrameTranslate(frame, &vec, rwCOMBINEPRECONCAT);
				}
				if (an->ax != 0) RwFrameRotate(frame, (RwV3d *)0x008D2E00, (0.0f + progress * an->ax), rwCOMBINEPRECONCAT);
				if (an->ay != 0) RwFrameRotate(frame, (RwV3d *)0x008D2E0C, (0.0f + progress * an->ay), rwCOMBINEPRECONCAT);
				if (an->az != 0) RwFrameRotate(frame, (RwV3d *)0x008D2E18, (0.0f + progress * an->az), rwCOMBINEPRECONCAT);
			}
			RwFrameUpdateObjects(frame);
		}
		else
		{
			delete an;
		}
	}
}

