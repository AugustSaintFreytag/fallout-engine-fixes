#include "features/teammate_engagement/teammate_engagement.h"

#include "config/settings.h"
#include "engine/addresses.h"
#include "engine/teammates.h"
#include "engine/types.h"
#include "utils/log.h"
#include "utils/memory.h"

#include <cstddef>
#include <cstdint>

namespace sef::teammate_engagement {

	namespace {

		// Library

		// Previous targets of calls to check if an actor should flee from combat.
		//
		// Thread: Main, AI
		std::uintptr_t g_previousCheckShouldFlee[3] = {};

		// Returns the passive/aggressive switch value of the given teammate for the attack decision.
		//
		// Thread: Main, AI
		double __fastcall GetAggressiveVariableHook(void* /*teammate*/, void* /*unusedEdx*/, const char* /*variableName*/) {
			// Always return vanilla "passive" mode value.
			return 0.0;
		}

		// Returns true if the target in combat can be attacked by the given teammate.
		//
		// Thread: Main, AI
		bool __fastcall IsTargetInCombatHook(void* teammate) {
			// Engine checks combat of target again right after, so only engagement of teammate matters here.
			return !engine::IsTeammatePassive(teammate);
		}

		// Returns true if the actor of the given combat state should flee.
		//
		// Thread: Main, AI
		template <std::size_t callIndex>
		bool __fastcall CheckShouldFleeHook(void* combatState) {
			void* combatController = mem::Field<void*>(combatState, engine::kCombatStateControllerOffset);

			// If a passive teammate is dragged into combat, flee regardless of confidence.
			if (combatController && engine::IsTeammatePassive(mem::Field<void*>(combatController, engine::kCombatControllerActorOffset))) {
				return true;
			}

			return reinterpret_cast<engine::CheckShouldFleeFunction>(g_previousCheckShouldFlee[callIndex])(combatState);
		}

		// Installs hooks for combat attack decisions of teammates.
		//
		// Thread: Main
		bool InstallAttackHooks() {
			// mov ecx, [ebp+8] (target)
			constexpr std::uint8_t kLoadTargetBytes[] = { 0x8B, 0x4D, 0x08 };

			// mov ecx, [ebp-18h] (teammate)
			constexpr std::uint8_t kLoadTeammateBytes[] = { 0x8B, 0x4D, 0xE8 };

			if (!mem::RedirectCall(engine::kGetAggressiveVariableCallAddress, reinterpret_cast<void*>(&GetAggressiveVariableHook))) {
				return false;
			}

			if (!mem::RedirectCall(engine::kIsTargetInCombatCallAddress, reinterpret_cast<void*>(&IsTargetInCombatHook))) {
				return false;
			}

			return mem::PatchBytes(engine::kLoadCombatTargetAddress, kLoadTargetBytes, kLoadTeammateBytes, sizeof(kLoadTargetBytes));
		}

		// Installs hooks to let passive teammates flee from combat.
		//
		// Thread: Main
		bool InstallFleeHooks() {
			g_previousCheckShouldFlee[0] = mem::RedirectCall(engine::kCheckShouldFleeCallAddresses[0], reinterpret_cast<void*>(&CheckShouldFleeHook<0>));
			g_previousCheckShouldFlee[1] = mem::RedirectCall(engine::kCheckShouldFleeCallAddresses[1], reinterpret_cast<void*>(&CheckShouldFleeHook<1>));
			g_previousCheckShouldFlee[2] = mem::RedirectCall(engine::kCheckShouldFleeCallAddresses[2], reinterpret_cast<void*>(&CheckShouldFleeHook<2>));

			return g_previousCheckShouldFlee[0] && g_previousCheckShouldFlee[1] && g_previousCheckShouldFlee[2];
		}

	}

	// Installs teammate engagement feature and hooks.
	//
	// Thread: Main
	bool InstallTeammateEngagementFeature() {
		if (!config::Get().companions.manageTeammateEngagement) {
			MLOG("Teammate Engagement: Disabled.");
			return true;
		}

		const bool didInstallAttackHooks = InstallAttackHooks();
		const bool didInstallFleeHooks = InstallFleeHooks();

		if (!didInstallAttackHooks || !didInstallFleeHooks) {
			return false;
		}

		MLOG("Teammate Engagement: Installed.");
		return true;
	}

}
