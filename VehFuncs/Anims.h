#pragma once
#include "plugin.h"
#include <vector>

using namespace std;

class F_an
{
public:
	RwFrame *frame;
	float progress;
	int mode;
	int submode;
	bool opening;
	unsigned int nextTimeToOpen;

	// Read from the node name the first time the part moves
	bool parsed;
	float speedValue;
	float ax, ay, az;
	float x, y, z;

	F_an(RwFrame *newframe)
	{
		frame = newframe;
		progress = 0.0f;
		mode = 0;
		submode = 0;
		opening = false;
		nextTimeToOpen = 0;
		parsed = false;
		speedValue = 0.0f;
		ax = ay = az = 0.0f;
		x = y = z = 0.0f;
	}
};

void ProcessAnims(CVehicle *vehicle, vector<F_an*> &items);
