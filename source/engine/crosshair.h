#pragma once

#include "engine/vector.h"

namespace sef::engine {

	void* GetCrosshairReference();

	void* FindAimedTeammate(float maximumDistance);

	bool FindAimedPosition(float maximumDistance, Vector3& aimedPosition);

}
