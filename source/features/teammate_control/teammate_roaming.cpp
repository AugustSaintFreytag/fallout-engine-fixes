#include "features/teammate_control/teammate_roaming.h"

#include "nvse/nvse_minimal.h"

#include "config/settings.h"
#include "engine/addresses.h"
#include "engine/forms.h"
#include "engine/teammates.h"
#include "engine/types.h"
#include "utils/log.h"
#include "utils/memory.h"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace sef::teammate_control {

	namespace {

		// Library

		// Form id of vanilla package "DefaultSandboxCurrentLocation1024".
		constexpr std::uint32_t kRoamPackageFormId = 0x28D96;

		// Form id of vanilla package "DefaultWanderEditorLocation2048".
		constexpr std::uint32_t kCreatureRoamPackageFormId = 0x236BD;

		// Radius of creature roam package for teammates, in game units.
		constexpr int kCreatureRoamRadius = 1536;

		// Thread: Main
		const NVSEScriptInterface* g_scriptInterface = nullptr;

		// Script to add roam package to a teammate. Null until compiled.
		//
		// Thread: Main
		void* g_startRoamingScript = nullptr;

		// Script to remove roam package from a teammate. Null until compiled.
		//
		// Thread: Main
		void* g_stopRoamingScript = nullptr;

		// Form ids of roaming teammates.
		//
		// Thread: Main
		std::vector<std::uint32_t> g_roamingTeammates;

		// Previous target of package radius call.
		//
		// Thread: Main, AI
		std::uintptr_t g_previousGetPackageRadius = 0;

		// Returns the radius of the given package in game units.
		//
		// Thread: Main, AI
		int __fastcall GetPackageRadiusHook(void* package, void* /*unusedEdx*/, void* actor) {
			// If teammate roams as a creature, use smaller radius to keep teammate close to player.
			// Vanilla creatures share the package and should keep the vanilla radius.
			if (mem::Field<std::uint32_t>(package, engine::kFormIdOffset) == kCreatureRoamPackageFormId && engine::IsTeammate(actor)) {
				return kCreatureRoamRadius;
			}

			return reinterpret_cast<engine::GetPackageRadiusFunction>(g_previousGetPackageRadius)(package, actor);
		}

	}

	// Installs hook for the roaming radius of teammates.
	//
	// Thread: Main
	bool InstallRoamingHook() {
		g_previousGetPackageRadius = mem::RedirectCall(engine::kGetPackageRadiusCallAddress, reinterpret_cast<void*>(GetPackageRadiusHook));

		return g_previousGetPackageRadius != 0;
	}

	// Compiles scripts to start and stop roaming.
	// Returns false if script compilation failed.
	//
	// Thread: Main
	bool PrepareRoamingScripts(const NVSEScriptInterface* scriptInterface) {
		if (!config::Get().companions.enableTeammateControl) {
			return true;
		}

		if (!scriptInterface) {
			return false;
		}

		g_scriptInterface = scriptInterface;

		g_startRoamingScript = scriptInterface->CompileScript(
			"begin function { ref rPackage }\n"
			"\tAddScriptPackage rPackage\n"
			"end\n"
		);

		g_stopRoamingScript = scriptInterface->CompileScript(
			"begin function {}\n"
			"\tRemoveScriptPackage\n"
			"end\n"
		);

		return g_startRoamingScript && g_stopRoamingScript;
	}

	// Returns true if the given teammate is currently running the roam package.
	//
	// Thread: Main
	bool IsTeammateRoaming(void* teammate) {
		void* process = mem::Field<void*>(teammate, engine::kActorProcessOffset);

		if (!process) {
			return false;
		}

		void* package = mem::VirtualFunction<engine::GetCurrentPackageFunction>(process, engine::kGetCurrentPackageOffset)(process);

		if (!package) {
			return false;
		}

		const std::uint32_t packageFormId = mem::Field<std::uint32_t>(package, engine::kFormIdOffset);

		return packageFormId == kRoamPackageFormId || packageFormId == kCreatureRoamPackageFormId;
	}

	// Starts roaming around the current position of the given teammate.
	// Returns false if wait package of teammate is not running.
	//
	// Thread: Main
	bool StartTeammateRoaming(void* teammate) {
		constexpr std::uint8_t kFollowPackageType = 1;

		void* process = mem::Field<void*>(teammate, engine::kActorProcessOffset);

		if (!g_startRoamingScript || !process || !engine::IsTeammateWaiting(teammate)) {
			return false;
		}

		// If teammate still follows, switch to wait package is pending, would replace roam package.
		void* currentPackage = mem::VirtualFunction<engine::GetCurrentPackageFunction>(process, engine::kGetCurrentPackageOffset)(process);

		if (!currentPackage || mem::Field<std::uint8_t>(currentPackage, engine::kPackageTypeOffset) == kFollowPackageType) {
			return false;
		}

		std::uint32_t packageFormId = kRoamPackageFormId;

		// If teammate is a creature, use wander package instead.
		// For creatures (can't use furniture or eat), assign separate package suitable for them.
		// When confronted with an impossible action (e.g. Mr. Handy, time for bed), creature will lock up.
		if (engine::IsCreature(teammate)) {
			packageFormId = kCreatureRoamPackageFormId;
		}

		void* roamPackage = engine::FindFormById(packageFormId);

		if (!roamPackage) {
			return false;
		}

		return g_scriptInterface->CallFunctionAlt(g_startRoamingScript, teammate, 1, roamPackage);
	}

	// Stops roaming and returns the given teammate to their own packages.
	//
	// Thread: Main
	void StopTeammateRoaming(void* teammate) {
		if (!g_stopRoamingScript || !IsTeammateRoaming(teammate)) {
			return;
		}

		g_scriptInterface->CallFunctionAlt(g_stopRoamingScript, teammate, 0);
	}

	// Updates roaming teammates and reels back teammates who no longer wait.
	//
	// Thread: Main
	void UpdateRoamingTeammates(bool isGameLoading) {
		if (isGameLoading) {
			g_roamingTeammates.clear();
			return;
		}

		// Collect teammates by their running package to include teammates already roaming in a loaded game.
		for (auto* node = engine::GetTeammateList(); node; node = node->next) {
			void* teammate = node->teammate;

			if (!teammate || !IsTeammateRoaming(teammate) || !engine::IsTeammateWaiting(teammate)) {
				continue;
			}

			const std::uint32_t formId = mem::Field<std::uint32_t>(teammate, engine::kFormIdOffset);

			if (std::find(g_roamingTeammates.begin(), g_roamingTeammates.end(), formId) == g_roamingTeammates.end()) {
				g_roamingTeammates.push_back(formId);
			}
		}

		// Engine keeps the roam package running after a teammate follows or is dismissed.
		std::erase_if(g_roamingTeammates, [](std::uint32_t formId) {
			void* teammate = engine::FindFormById(formId);

			if (!teammate) {
				return true;
			}

			// If roam package is interrupted, e.g. by combat, keep teammate to stop roaming later.
			if (!IsTeammateRoaming(teammate)) {
				return false;
			}

			if (engine::IsTeammate(teammate) && engine::IsTeammateWaiting(teammate)) {
				return false;
			}

			StopTeammateRoaming(teammate);
			MLOG("Teammate Control: Roaming stopped");

			return true;
		});
	}

}
