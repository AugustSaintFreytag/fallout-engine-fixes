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
		Closer = 7,
		BackUp = 8,
	};

	void ToggleTeammateWaiting(void* teammate);

	void ToggleTeammateEngagement(void* teammate);

	void ToggleTeammateFollowDistance(void* teammate);

	void SendTeammateToPosition(void* teammate, const engine::Vector3& position);

	void RoamTeammate(void* teammate);

	void SendTeammateToAttack(void* teammate, void* target);

	void UpdateControlledTeammate(bool isGameLoading);

}
