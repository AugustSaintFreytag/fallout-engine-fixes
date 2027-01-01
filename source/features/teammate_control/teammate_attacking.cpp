#include "features/teammate_control/teammate_attacking.h"

#include "nvse/nvse_minimal.h"

#include "config/settings.h"
#include "engine/addresses.h"
#include "engine/forms.h"
#include "engine/teammates.h"
#include "engine/types.h"
#include "utils/log.h"
#include "utils/memory.h"

#include <cstdint>
#include <mutex>
#include <shared_mutex>
#include <vector>

namespace sef::teammate_control {

	namespace {

		// Library

		// Teammate attacking a target on command.
		struct AttackingTeammate {
			std::uint32_t teammateFormId;
			std::uint32_t targetFormId;
		};

		// Thread: Main
		const NVSEScriptInterface* g_scriptInterface = nullptr;

		// Script to start combat between a teammate and a target.
		//
		// Thread: Main
		void* g_startAttackingScript = nullptr;

		// Teammates currently attacking on command.
		//
		// Thread: Main, AI
		std::vector<AttackingTeammate> g_attackingTeammates;

		// Thread: Main, AI
		std::shared_mutex g_attackingTeammatesLock;

		// Previous target of call to check if a combat target should be attacked.
		//
		// Thread: Main, AI
		std::uintptr_t g_previousGetShouldAttackActor = 0;

		// Returns true if the given teammate should attack the given combat target via command.
		//
		// Thread: Main, AI
		bool __fastcall GetShouldAttackActorHook(void* teammate, void* /*unusedEdx*/, void* target, bool wasAttacked, int* reaction, bool shouldIgnoreCombat) {
			const std::uint32_t teammateFormId = mem::Field<std::uint32_t>(teammate, engine::kFormIdOffset);
			const std::uint32_t targetFormId = mem::Field<std::uint32_t>(target, engine::kFormIdOffset);

			{
				const std::shared_lock lock(g_attackingTeammatesLock);

				for (const AttackingTeammate& attackingTeammate : g_attackingTeammates) {
					// If teammate attacks on command, only player-selected target is recognized.
					if (attackingTeammate.teammateFormId == teammateFormId) {
						return attackingTeammate.targetFormId == targetFormId;
					}
				}
			}

			return reinterpret_cast<engine::GetShouldAttackActorFunction>(g_previousGetShouldAttackActor)(teammate, target, wasAttacked, reaction, shouldIgnoreCombat);
		}

	}

	// Installs hook for the combat targets of attacking teammates.
	//
	// Thread: Main
	bool InstallAttackingHook() {
		g_previousGetShouldAttackActor = mem::RedirectCall(engine::kGetShouldAttackActorCallAddress, reinterpret_cast<void*>(&GetShouldAttackActorHook));
		return g_previousGetShouldAttackActor != 0;
	}

	// Compiles script to start attacking.
	// Returns false if script compilation failed.
	//
	// Thread: Main
	bool PrepareAttackingScript(const NVSEScriptInterface* scriptInterface) {
		if (!config::Get().companions.enableTeammateControl) {
			return true;
		}

		if (!scriptInterface) {
			return false;
		}

		g_scriptInterface = scriptInterface;

		g_startAttackingScript = scriptInterface->CompileScript(
			"begin function { ref rTarget }\n"
			"\tStartCombat rTarget\n"
			"end\n"
		);

		return g_startAttackingScript != nullptr;
	}

	// Returns true if the given teammate is attacking on command.
	//
	// Thread: Main
	bool IsTeammateAttacking(void* teammate) {
		const std::uint32_t teammateFormId = mem::Field<std::uint32_t>(teammate, engine::kFormIdOffset);

		for (const AttackingTeammate& attackingTeammate : g_attackingTeammates) {
			if (attackingTeammate.teammateFormId == teammateFormId) {
				return true;
			}
		}

		return false;
	}

	// Starts attack of the given teammate on the given target.
	// Returns false if attack could not be started.
	//
	// Thread: Main
	bool StartTeammateAttacking(void* teammate, void* target) {
		// Without hook, teammate would drop unaware target right away.
		if (!g_startAttackingScript || !g_previousGetShouldAttackActor) {
			return false;
		}

		const std::uint32_t teammateFormId = mem::Field<std::uint32_t>(teammate, engine::kFormIdOffset);
		const std::uint32_t targetFormId = mem::Field<std::uint32_t>(target, engine::kFormIdOffset);

		{
			const std::unique_lock lock(g_attackingTeammatesLock);

			std::erase_if(g_attackingTeammates, [teammateFormId](const AttackingTeammate& attackingTeammate) {
				return attackingTeammate.teammateFormId == teammateFormId;
			});

			g_attackingTeammates.push_back({ teammateFormId, targetFormId });
		}

		return g_scriptInterface->CallFunctionAlt(g_startAttackingScript, teammate, 1, target);
	}

	// Stops an attack command of the given teammate, unless target is already fighting back.
	//
	// Thread: Main
	void StopTeammateAttacking(void* teammate) {
		static void* stopCombatScript = nullptr;

		const std::uint32_t teammateFormId = mem::Field<std::uint32_t>(teammate, engine::kFormIdOffset);
		std::uint32_t targetFormId = 0;

		for (const AttackingTeammate& attackingTeammate : g_attackingTeammates) {
			if (attackingTeammate.teammateFormId == teammateFormId) {
				targetFormId = attackingTeammate.targetFormId;
			}
		}

		if (!targetFormId) {
			return;
		}

		{
			const std::unique_lock lock(g_attackingTeammatesLock);

			std::erase_if(g_attackingTeammates, [teammateFormId](const AttackingTeammate& attackingTeammate) {
				return attackingTeammate.teammateFormId == teammateFormId;
			});
		}

		void* target = engine::FindFormById(targetFormId);
		int reaction = 0;

		// If teammate would fight target without command, leave fight to default behavior.
		if (target && reinterpret_cast<engine::GetShouldAttackActorFunction>(engine::kGetShouldAttackActorAddress)(teammate, target, false, &reaction, false)) {
			MLOG("Teammate Control: Attack stopped, target fights back.");
			return;
		}

		if (!stopCombatScript) {
			stopCombatScript = g_scriptInterface->CompileScript(
				"begin function {}\n"
				"\tStopCombat\n"
				"end\n"
			);
		}

		if (stopCombatScript) {
			g_scriptInterface->CallFunctionAlt(stopCombatScript, teammate, 0);
		}

		MLOG("Teammate Control: Attack stopped.");
	}

	// Updates attacking teammates and ends finished attacks.
	//
	// Thread: Main
	void UpdateAttackingTeammates(bool isGameLoading) {
		if (g_attackingTeammates.empty()) {
			return;
		}

		if (isGameLoading) {
			const std::unique_lock lock(g_attackingTeammatesLock);
			g_attackingTeammates.clear();

			return;
		}

		// Copy list, as stopping an attack changes attacking teammates.
		const std::vector<AttackingTeammate> attackingTeammates = g_attackingTeammates;

		for (const AttackingTeammate& attackingTeammate : attackingTeammates) {
			void* teammate = engine::FindFormById(attackingTeammate.teammateFormId);
			void* target = engine::FindFormById(attackingTeammate.targetFormId);

			if (engine::IsTeammate(teammate)) {
				// If teammate was switched to passive, e.g. on companion wheel, call off attack.
				if (engine::IsTeammatePassive(teammate)) {
					StopTeammateAttacking(teammate);
					continue;
				}

				// Ask combat controller directly, list of combat targets on actor is updated too late for new attacks.
				void* combatController = mem::VirtualFunction<void*(__thiscall*)(void*)>(teammate, engine::kGetCombatControllerOffset)(teammate);

				// Engine removes target from combat once target is dead or lost.
				if (target && combatController && reinterpret_cast<bool(__thiscall*)(void*, void*)>(engine::kIsCombatTargetAddress)(combatController, target)) {
					continue;
				}
			}

			const std::unique_lock lock(g_attackingTeammatesLock);

			std::erase_if(g_attackingTeammates, [&attackingTeammate](const AttackingTeammate& otherTeammate) {
				return otherTeammate.teammateFormId == attackingTeammate.teammateFormId;
			});

			MLOG("Teammate Control: Attack ended.");
		}
	}

}
