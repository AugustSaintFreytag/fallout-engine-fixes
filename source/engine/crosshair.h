#pragma once

#include "engine/vector.h"

namespace sef::engine {

	void* GetCrosshairReference();

	void* FindAimedTeammate(float maximumDistance);

	void* FindAimedActor(float maximumDistance);

	bool IsAimingAtFeet(void* teammate, const Vector3* aimedPosition);

	bool FindAimedPosition(float maximumDistance, Vector3& aimedPosition);

}
