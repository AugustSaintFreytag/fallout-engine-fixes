#pragma once

#include "engine/vector.h"

namespace sef::teammate_control {

	enum class TeammateCommand : int {
		Follow = 0,
		Wait = 1,
		Go = 2,
		Attack = 3,
		Roam = 4,
		Aggressive = 5,
		Passive = 6,
	};

	void ToggleTeammateWaiting(void* teammate);

	void ToggleTeammateEngagement(void* teammate);

	void SendTeammateToPosition(void* teammate, const engine::Vector3& position);

	void RoamTeammate(void* teammate);

	void UpdateControlledTeammate(bool isGameLoading);

}
