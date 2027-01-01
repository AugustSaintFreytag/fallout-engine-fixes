#include "features/teammate_control/teammate_commands.h"

#include "engine/addresses.h"
#include "engine/forms.h"
#include "engine/teammates.h"
#include "features/teammate_command_response/teammate_command_response.h"
#include "features/teammate_control/teammate_attacking.h"
#include "features/teammate_control/teammate_command_events.h"
#include "features/teammate_control/teammate_roaming.h"
#include "utils/log.h"
#include "utils/memory.h"

#include <cstdint>
#include <optional>

namespace sef::teammate_control {

	namespace {

		// Form id of a controlled teammate with wait position or roaming still to be set.
		//
		// Thread: Main
		std::uint32_t g_controlledTeammateFormId = 0;

		// Position for a controlled teammate to go and wait. 
		// Empty if teammate should roam instead.
		//
		// Thread: Main
		std::optional<engine::Vector3> g_controlledPosition;

	}

	// Toggles the given teammate between wait and follow modes.
	//
	// Thread: Main
	void ToggleTeammateWaiting(void* teammate) {
		// If teammate is attacking, call teammate back to follow mode first.
		const bool shouldFollow = engine::IsTeammateWaiting(teammate) || IsTeammateAttacking(teammate);

		StopTeammateAttacking(teammate);

		if (shouldFollow) {
			teammate_command_response::RunCommandTopic(teammate, "FollowersLetsGo");
			DispatchDistantCommandEvent(teammate, TeammateCommand::Follow, nullptr);
			
			MLOG("Teammate Control: Follow.");

			return;
		}

		teammate_command_response::RunCommandTopic(teammate, "FollowersWait");
		DispatchDistantCommandEvent(teammate, TeammateCommand::Wait, nullptr);
		
		MLOG("Teammate Control: Wait.");
	}

	// Toggles the given teammate between aggressive and passive.
	//
	// Thread: Main
	void ToggleTeammateEngagement(void* teammate) {
		if (engine::IsTeammatePassive(teammate)) {
			teammate_command_response::RunCommandTopic(teammate, "FollowersTacticsCombatAggressive");
			engine::SetTeammatePassive(teammate, false);
			DispatchDistantCommandEvent(teammate, TeammateCommand::Aggressive, nullptr);

			MLOG("Teammate Control: Aggressive.");

			return;
		}

		teammate_command_response::RunCommandTopic(teammate, "FollowersTacticsCombatPassive");
		engine::SetTeammatePassive(teammate, true);
		DispatchDistantCommandEvent(teammate, TeammateCommand::Passive, nullptr);

		MLOG("Teammate Control: Passive.");
	}

	// Toggles the given teammate between default and long follow distance.
	//
	// Thread: Main
	void ToggleTeammateFollowDistance(void* teammate) {
		// Result scripts of both topics set the follow distance variable of teammate.
		if (engine::IsTeammateFollowingLong(teammate)) {
			teammate_command_response::RunCommandTopic(teammate, "FollowersTacticsDistanceDefault");
			DispatchDistantCommandEvent(teammate, TeammateCommand::Closer, nullptr);

			MLOG("Teammate Control: Closer.");

			return;
		}

		teammate_command_response::RunCommandTopic(teammate, "FollowersTacticsDistanceLong");
		DispatchDistantCommandEvent(teammate, TeammateCommand::BackUp, nullptr);

		MLOG("Teammate Control: Back Up.");
	}

	// Sends the given teammate to wait at the set position.
	//
	// Thread: Main
	void SendTeammateToPosition(void* teammate, const engine::Vector3& position) {
		StopTeammateAttacking(teammate);

		if (!engine::IsTeammateWaiting(teammate)) {
			teammate_command_response::RunCommandTopic(teammate, "FollowersWait");
		}

		g_controlledTeammateFormId = mem::Field<std::uint32_t>(teammate, engine::kFormIdOffset);
		g_controlledPosition = position;

		DispatchDistantCommandEvent(teammate, TeammateCommand::Go, nullptr);
		MLOG("Teammate Control: Go to %.0f, %.0f, %.0f.", position.x, position.y, position.z);
	}

	// Lets the given teammate roam around the area near their current position.
	//
	// Thread: Main
	void RoamTeammate(void* teammate) {
		StopTeammateAttacking(teammate);

		if (!engine::IsTeammateWaiting(teammate)) {
			teammate_command_response::RunCommandTopic(teammate, "FollowersWait");
		}

		g_controlledTeammateFormId = mem::Field<std::uint32_t>(teammate, engine::kFormIdOffset);
		g_controlledPosition.reset();

		DispatchDistantCommandEvent(teammate, TeammateCommand::Roam, nullptr);
		MLOG("Teammate Control: Roam.");
	}

	// Sends the given teammate to attack the given target.
	//
	// Thread: Main
	void SendTeammateToAttack(void* teammate, void* target) {
		// Passive teammate would flee from target, switch to aggressive first.
		if (engine::IsTeammatePassive(teammate)) {
			teammate_command_response::RunCommandTopic(teammate, "FollowersTacticsCombatAggressive");
			engine::SetTeammatePassive(teammate, false);
		}

		DispatchDistantCommandEvent(teammate, TeammateCommand::Attack, target);

		if (!StartTeammateAttacking(teammate, target)) {
			MLOG("Error: Could not start attack of teammate.");
			return;
		}

		MLOG("Teammate Control: Attack %08X.", mem::Field<std::uint32_t>(target, engine::kFormIdOffset));
	}

	// Updates the previously controlled teammate and their wait position or roaming.
	//
	// Thread: Main
	void UpdateControlledTeammate(bool isGameLoading) {
		if (!g_controlledTeammateFormId) {
			return;
		}

		if (isGameLoading) {
			g_controlledTeammateFormId = 0;
			return;
		}

		void* teammate = engine::FindFormById(g_controlledTeammateFormId);

		// If teammate was dismissed or told to follow, clear previously set position.
		if (!engine::IsTeammate(teammate) || !engine::IsTeammateWaiting(teammate)) {
			g_controlledTeammateFormId = 0;
			return;
		}

		if (!g_controlledPosition) {
			if (StartTeammateRoaming(teammate)) {
				g_controlledTeammateFormId = 0;
				MLOG("Teammate Control: Roaming started.");
			}

			return;
		}

		// Stop roaming before assigning new package, clear priorities.
		if (IsTeammateRoaming(teammate)) {
			StopTeammateRoaming(teammate);
			return;
		}

		if (engine::SetTeammateWaitPosition(teammate, *g_controlledPosition)) {
			g_controlledTeammateFormId = 0;
			MLOG("Teammate Control: Wait position set.");
		}
	}

}
