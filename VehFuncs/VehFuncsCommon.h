#pragma once
#include "plugin.h"
#include "CModelInfo.h"
#include "MatrixBackup.h"
#include <time.h>
#include <stdlib.h>
#include <algorithm>
#include <fstream>
#include <functional>
#include <list>
#include <map>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// Mod funcs
#include "Footpegs.h"
#include "Anims.h"

using namespace plugin;
using namespace std;
using namespace injector;

extern unsigned int FramePluginOffset;

#define PLUGIN_ID_STR 'VEHF'
#define PLUGIN_ID_NUM 0x56454846

#define FRAME_EXTENSION(frame) ((FramePlugin *)((unsigned int)frame + FramePluginOffset))

CVector* GetVehicleDummyPosAdapted(CVehicle* vehicle, int dummyId);

// Older plugin-sdk versions had this as plugin::Random and the current one does
// not. It keeps the same formula, on top of rand()/srand(), so seeded vehicles
// (saved cars, fixed seeds) pick the same variations as before.
inline unsigned int Random(unsigned int min, unsigned int max)
{
	return min + (rand() % (max - min + 1));
}

// Asks the game itself, as older plugin-sdk versions did. The current one reads
// the model table's address once when the mod loads, which would be stale if a
// limit adjuster loaded after VehFuncs and moved the table.
inline CBaseModelInfo* GetModelInfoById(int modelId)
{
	return plugin::CallAndReturn<CBaseModelInfo*, 0x403DA0, int>(modelId);
}

// Number parsing for node names and ini values. std::stoi/std::stof throw when
// there is no number to read and nothing catches it, so a typo in a model's node
// name closed the game. These return the fallback instead.
inline int ParseInt(const char* str, int fallback = 0, int base = 10)
{
	char* end;
	const long value = strtol(str, &end, base);
	return end == str ? fallback : (int)value;
}

inline float ParseFloat(const char* str, float fallback = 0.0f)
{
	char* end;
	const float value = strtof(str, &end);
	return end == str ? fallback : value;
}


struct FramePlugin
{
	// plugin data
	MatrixBackup * origMatrix;
	CVehicle *owner;
	int8_t LODdist;
	struct
	{
		unsigned char bNeverRender : 1;
		unsigned char bIsVarWheel : 1;
		unsigned char bDestroyOnRemoveUpgrade : 1;
	} flags;

	// plugin interface
	static RwFrame * Init(RwFrame *frame)
	{
		FRAME_EXTENSION(frame)->owner = nullptr;
		FRAME_EXTENSION(frame)->origMatrix = nullptr;
		FRAME_EXTENSION(frame)->flags.bNeverRender = false;
		FRAME_EXTENSION(frame)->flags.bIsVarWheel = false;
		FRAME_EXTENSION(frame)->flags.bDestroyOnRemoveUpgrade = false;
		FRAME_EXTENSION(frame)->LODdist = -100;
		return frame;
	}

	static RwFrame * Destroy(RwFrame *frame)
	{
		if (FRAME_EXTENSION(frame)->origMatrix != nullptr)
		{
			delete FRAME_EXTENSION(frame)->origMatrix;
			FRAME_EXTENSION(frame)->origMatrix = nullptr;
		}
		// So a pointer still held to this frame no longer passes the owner check
		FRAME_EXTENSION(frame)->owner = nullptr;
		return frame;
	}

	static RwFrame * Copy(RwFrame *copy, RwFrame *frame)
	{
		return copy;
	}
};

// True while the frame is still part of a model and still belongs to this vehicle
inline bool IsFrameOwnedBy(RwFrame *frame, CVehicle *vehicle)
{
	return frame->object.parent && FRAME_EXTENSION(frame)->owner == vehicle;
}

// Animated parts. Whatever comes from the node name is read once, when the part
// is found, instead of on every frame.
struct RotatingPart // f_gear, f_fan, f_spin
{
	RwFrame *frame;
	float mult;
	RwV3d *axis;
};

struct ShakePart // f_shake
{
	RwFrame *frame;
	float mult;
	float tilt;
	RwV3d *axis;
};

struct PedalPart // f_gas, f_brake
{
	RwFrame *frame;
	float angle[3]; // x, y, z
	bool used[3];
};

struct SteerPart // f_steer, movsteer, steering_dummy
{
	RwFrame *frame;
	float mult;
	float extraMult;
};

class ExtendedData {
public:

	// Process flags
	bool nodesProcess;
	bool nodesProcessForIndieHandling;
	bool nodesProcessInRender;

	// Management
	int randomSeed;
	int randomSeedUsage;
	RwFrame *classFrame;

	// Characteristics
	int8_t paintjob;
	int32_t driverModel;
	vector<int> occupantsModels;
	uint8_t passAddChance;
	int8_t doubleExhaust;
	int8_t swingingChassis;
	float bodyTilt;
	float dirtyLevel;
	int32_t color[4];
	RwFrame *wheelFrame[6];

	// Utilities
	float realisticSpeed;
	float dotLife;
	float smoothGasPedal;
	float smoothBrakePedal;
	float brakeHeat;
	double kms;

	// Coplight / Taxilight
	RwFrame *taxilightFrame;
	RwFrame *coplightFrame;
	RwFrame *coplightoutFrame;

	// MDPM
	int16_t mdpmCustomChances;
	float mdpmCustomMinVol;
	float mdpmCustomMaxVol;

	//Soundize
	int backfireMode;
	int turbo;

	// Speedometer
	RwFrame * speedoFrame;
	float speedoMult;
	RwFrame * speedoDigits[3];
	RpAtomic * speedoAtomics[10];

	// Odometer
	RwFrame * odometerFrame;
	double odometerMult;
	bool odometerHideZero;
	RwFrame * odometerDigits[9];
	RpAtomic * odometerAtomics[10];

	// Materials
	RpMaterial *taxiSignMaterial;
	RpMaterial *brakeDiscMaterial;

	// Popup lights
	float popupProgress[2];
	RwFrame * popupFrame[2];

	// Flags
	struct
	{
		unsigned char bBusRender : 1;
		unsigned char bDamageUpdated : 1;
		unsigned char bUpgradesUpdated : 1;
		unsigned char bPreservePaintjobColor : 1;
		unsigned char bPreservePaintjobColorButNotForever : 1;
		unsigned char bWasRenderedOnce : 1;
		unsigned char bBackfireIsUpdated : 1;
	} flags;

	RwFrame *triforkFrame;
	RwFrame *hitchFrame;
	// vector rather than list: an empty list still costs one allocation each, per vehicle
	vector<RotatingPart> gearFrame;
	vector<RotatingPart> fanFrame;
	vector<ShakePart> shakeFrame;
	vector<PedalPart> gaspedalFrame;
	vector<PedalPart> brakepedalFrame;
	vector<F_footpegs*> fpegFront;
	vector<F_footpegs*> fpegBack;
	vector<RwFrame*> spoilerFrames;
	vector<F_an*> anims;
	vector<SteerPart> steer;

	//Backfire
	FxSystem_c* backfire[2];
	FxSystem_c* backfireHigh[2];
	RwMatrix* backfireMatrix[2];

	int extraExhaustsCount;
	FxSystem_c** backfireExtra;
	FxSystem_c** backfireHighExtra;
	RwMatrix** backfireMatrixExtra;
	
	// ---- Init
	ExtendedData(CVehicle *vehicle)
	{
		// Process flags
		nodesProcess = true;
		nodesProcessForIndieHandling = true;
		nodesProcessInRender = false;

		// Management
		randomSeed = rand();
		randomSeedUsage = 0;
		classFrame = nullptr;

		// Characteristics and misc features
		paintjob = -1;
		driverModel = -1;
		occupantsModels.clear();
		passAddChance = 0;
		dirtyLevel = -1;
		bodyTilt = 0.0f;
		color[0] = -1;
		color[1] = -1;
		color[2] = -1;
		color[3] = -1;
		memset(wheelFrame, 0, sizeof(wheelFrame));
		doubleExhaust = -1;
		swingingChassis = -1;

		// Utilities
		realisticSpeed = 0.0f;
		dotLife = 1.0f;
		smoothGasPedal = 0.0f;
		smoothBrakePedal = 0.0f;
		brakeHeat = 0.0f;
		kms = -1.0;

		// Coplight / Taxilight
		taxilightFrame = nullptr;
		coplightFrame = nullptr;
		coplightoutFrame = nullptr;

		// MDPM
		mdpmCustomChances = -1;
		mdpmCustomMinVol = 0.0f;
		mdpmCustomMaxVol = 0.0f;

		//Soundize
		backfireMode = -1;
		turbo = -1;

		// Speedometer
		speedoFrame = nullptr;
		speedoMult = 1.0f;
		memset(speedoDigits, 0, sizeof(speedoDigits));
		memset(speedoAtomics, 0, sizeof(speedoAtomics));

		// Odometer
		odometerFrame = nullptr;
		odometerMult = 1.0;
		memset(odometerDigits, 0, sizeof(odometerDigits));
		memset(odometerAtomics, 0, sizeof(odometerAtomics));
		odometerHideZero = false;

		// Flags
		flags.bBusRender = 0;
		flags.bDamageUpdated = 0;
		flags.bUpgradesUpdated = 0;
		flags.bPreservePaintjobColor = 0;
		flags.bPreservePaintjobColorButNotForever = 0;
		flags.bWasRenderedOnce = 0;
		flags.bBackfireIsUpdated = 0;

		// Popup lights
		popupProgress[0] = 0.0f;
		popupProgress[1] = 0.0f;
		popupFrame[0] = nullptr;
		popupFrame[1] = nullptr;
		triforkFrame = nullptr;

		hitchFrame = nullptr;
		taxiSignMaterial = nullptr;
		brakeDiscMaterial = nullptr;

		// Lists
		gearFrame.clear();
		fanFrame.clear();
		shakeFrame.clear();
		gaspedalFrame.clear();
		brakepedalFrame.clear();
		fpegFront.clear();
		fpegBack.clear();
		spoilerFrames.clear();
		anims.clear();
		steer.clear();

		//Backfire
		for (int i = 0; i < 2; i++)
		{
			backfire[i] = nullptr;
			backfireHigh[i] = nullptr;
			backfireMatrix[i] = nullptr;
		}
		extraExhaustsCount = 0;
		backfireExtra = nullptr;
		backfireHighExtra = nullptr;
		backfireMatrixExtra = nullptr;
	}
	 
	// ---- Destroy
	~ExtendedData()
	{
		ClearParts();
		ReleaseBackfire();
	}

	// Frees the per-part objects and forgets every animated part
	void ClearParts()
	{
		for (F_an *it : anims) delete it;
		for (F_footpegs *it : fpegFront) delete it;
		for (F_footpegs *it : fpegBack) delete it;

		gearFrame.clear();
		fanFrame.clear();
		shakeFrame.clear();
		gaspedalFrame.clear();
		brakepedalFrame.clear();
		fpegFront.clear();
		fpegBack.clear();
		spoilerFrames.clear();
		anims.clear();
		steer.clear();
	}

	// Kills every exhaust particle system this vehicle created and frees their memory
	void ReleaseBackfire()
	{
		for (int i = 0; i < 2; i++)
		{
			if (backfire[i]) backfire[i]->Kill();
			if (backfireHigh[i]) backfireHigh[i]->Kill();
			delete backfireMatrix[i];
			backfire[i] = nullptr;
			backfireHigh[i] = nullptr;
			backfireMatrix[i] = nullptr;
		}
		//Backfire Extras
		if (backfireExtra != nullptr)
		{
			for (int i = 0; i < extraExhaustsCount; i++)
			{
				if (backfireExtra[i]) backfireExtra[i]->Kill();
				if (backfireHighExtra[i]) backfireHighExtra[i]->Kill();
				delete backfireMatrixExtra[i];
			}
		}
		delete[] backfireExtra;
		delete[] backfireHighExtra;
		delete[] backfireMatrixExtra;
		extraExhaustsCount = 0;
		backfireExtra = nullptr;
		backfireHighExtra = nullptr;
		backfireMatrixExtra = nullptr;
	}

	// ---- ReInit
	// Used mainly for Tuning Mod updating
	void ReInitForReSearch()
	{
		bodyTilt = 0.0f;
		mdpmCustomChances = -1;
		speedoFrame = nullptr;
		taxilightFrame = nullptr;
		coplightFrame = nullptr;
		coplightoutFrame = nullptr;
		speedoMult = 1.0;
		memset(&flags, 0, sizeof(flags));
		memset(speedoDigits, 0, sizeof(speedoDigits));
		memset(speedoAtomics, 0, sizeof(speedoAtomics));
		odometerFrame = nullptr;
		memset(odometerDigits, 0, sizeof(odometerDigits));
		memset(odometerAtomics, 0, sizeof(odometerAtomics));

		popupFrame[0] = nullptr;
		popupFrame[1] = nullptr;
		hitchFrame = nullptr;
		taxiSignMaterial = nullptr;
		triforkFrame = nullptr;

		ClearParts();
		ReleaseBackfire();
	}
};

extern list<string> &getClassList();
extern VehicleExtendedData<ExtendedData> xData;
extern fstream lg;
extern bool useLog;
