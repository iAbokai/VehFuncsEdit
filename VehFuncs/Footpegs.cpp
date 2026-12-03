#include "VehFuncsCommon.h"
#include "NodeName.h"
#include "CTimer.h"
#include "MatrixBackup.h"
#include "Footpegs.h"

const float DEFAULT_SPEED = 0.01f;

// Reads the values of a node name once per part, instead of on every frame
static void ReadFootpegValues(F_footpegs *footpegs)
{
	//f_fpeg1=ax45z10s2
	const char *name = GetFrameNodeName(footpegs->frame);
	const size_t length = strlen(name);

	footpegs->parsed = true;
	footpegs->legacy = (length <= 7 || name[7] != '=');
	footpegs->speedValue = 0.0f;
	footpegs->ax = 0.0f;
	footpegs->ay = 0.0f;
	footpegs->az = 0.0f;
	footpegs->x = 0.0f;
	footpegs->y = 0.0f;
	footpegs->z = 0.0f;

	if (footpegs->legacy)
	{
		// retrocompatibility
		const char *found;
		if ((found = strstr(name, "_ax="))) footpegs->ax = ParseFloat(found + 4);
		if ((found = strstr(name, "_ay="))) footpegs->ay = ParseFloat(found + 4);
		if ((found = strstr(name, "_az="))) footpegs->az = ParseFloat(found + 4);
		return;
	}

	for (size_t j = 7; j < length; j++)
	{
		switch (name[j])
		{

		case 'a':
			switch (name[(j + 1)])
			{
			case 'x':
				footpegs->ax = ParseFloat(&name[(j + 2)]);
				break;
			case 'y':
				footpegs->ay = ParseFloat(&name[(j + 2)]);
				break;
			case 'z':
				footpegs->az = ParseFloat(&name[(j + 2)]);
				break;
			}
			break;

		case 's':
			footpegs->speedValue = ParseFloat(&name[(j + 1)]);
			break;

		case 'x':
			if (name[(j - 1)] == 'a') break;
			footpegs->x = ParseFloat(&name[(j + 1)]) * 0.01f;
			break;

		case 'y':
			if (name[(j - 1)] == 'a') break;
			footpegs->y = ParseFloat(&name[(j + 1)]) * 0.01f;
			break;

		case 'z':
			if (name[(j - 1)] == 'a') break;
			footpegs->z = ParseFloat(&name[(j + 1)]) * 0.01f;
			break;
		}

		if (name[j] == '_') break;
	}
}

void ProcessFootpegs(CVehicle *vehicle, vector<F_footpegs*> &items, int mode)
{
	if (items.empty()) return;

	const bool open = (mode == 1) ? (vehicle->m_pDriver != nullptr) : (vehicle->m_apPassengers[0] != nullptr);

	// Taken by reference: this used to copy the whole list every frame, for
	// every vehicle on screen.
	for (vector<F_footpegs*>::iterator it = items.begin(); it != items.end(); )
	{
		F_footpegs *footpegs = *it;
		RwFrame *frame = footpegs->frame;

		// Decided and advanced up front: the body below uses `continue`, and the
		// dead-node path erases the entry the loop is standing on.
		const bool keep = IsFrameOwnedBy(frame, vehicle);
		if (keep) ++it; else it = items.erase(it);

		if (keep)
		{
			if (open)
			{
				if (footpegs->progress == 1.0f) continue;
			}
			else
			{
				if (footpegs->progress == 0.0f) continue;
			}


			RestoreMatrixBackup(&frame->modelling, FRAME_EXTENSION(frame)->origMatrix);

			// Get values (we always need it)
			if (!footpegs->parsed) ReadFootpegValues(footpegs);

			float speed;
			if (footpegs->legacy)
			{
				speed = 0.2f * (CTimer::ms_fTimeStep / 1.66666f);
			}
			else
			{
				speed = footpegs->speedValue * (CTimer::ms_fTimeStep * 1.66666f) * DEFAULT_SPEED;

				// Default speed value
				if (speed == 0.0f)
				{
					speed = 4 * (CTimer::ms_fTimeStep * 1.66666f) * DEFAULT_SPEED;
				}
			}

			// Update progress and move it
			if (open)
			{
				footpegs->progress += speed;
				if (footpegs->progress > 1.0f) footpegs->progress = 1.0f;
			}
			else
			{
				footpegs->progress -= speed;
				if (footpegs->progress < 0.0f) footpegs->progress = 0.0f;
			}

			float progress = footpegs->progress;
			if (progress != 0.0f)
			{
				if (footpegs->x != 0 || footpegs->y != 0 || footpegs->z != 0)
				{
					RwV3d vec = { (footpegs->x * progress), (footpegs->y * progress), (footpegs->z * progress) };
					RwFrameTranslate(frame, &vec, rwCOMBINEPRECONCAT);
				}
				if (footpegs->ax != 0) RwFrameRotate(frame, (RwV3d *)0x008D2E00, (0.0f + progress * footpegs->ax), rwCOMBINEPRECONCAT);
				if (footpegs->ay != 0) RwFrameRotate(frame, (RwV3d *)0x008D2E0C, (0.0f + progress * footpegs->ay), rwCOMBINEPRECONCAT);
				if (footpegs->az != 0) RwFrameRotate(frame, (RwV3d *)0x008D2E18, (0.0f + progress * footpegs->az), rwCOMBINEPRECONCAT);
			}
			RwFrameUpdateObjects(frame);
		}
		else
		{
			delete footpegs;
		}
	}
}
