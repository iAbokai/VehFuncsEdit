#pragma once
#include "plugin.h"
#include <vector>

using namespace std;

class F_footpegs
{
public:
	RwFrame *frame;
	float progress;

	// Read from the node name the first time the part moves
	bool parsed;
	bool legacy; // name without '=': rotation only, at a fixed speed
	float speedValue;
	float ax, ay, az;
	float x, y, z;

	F_footpegs(RwFrame *newframe)
	{
		frame = newframe;
		progress = 0.0f;
		parsed = false;
		legacy = false;
		speedValue = 0.0f;
		ax = ay = az = 0.0f;
		x = y = z = 0.0f;
	}
};

void ProcessFootpegs(CVehicle *vehicle, vector<F_footpegs*> &items, int mode);
