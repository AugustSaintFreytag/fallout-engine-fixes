#include "features/teammate_control/teammate_roaming.h"

#include "nvse/nvse_minimal.h"

#include "config/settings.h"
#include "engine/addresses.h"
#include "engine/forms.h"
#include "engine/teammates.h"
#include "engine/types.h"
#include "utils/memory.h"

#include <cstdint>

namespace sef::teammate_control {

	namespace {

		// Library

		// Form id of vanilla package "DefaultSandboxCurrentLocation1024".
		constexpr std::uint32_t kRoamPackageFormId = 0x28D96;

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

	}

	// Compiles scripts to start and stop roaming.
	// Returns false if scripts could not be compiled.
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

		// TESTING: Limit wander range of teammates to 1536.
		static std::uintptr_t previousGetRadius = 0;

		struct RadiusOverride {
			static int __fastcall GetRadius(void* package, void* /*unusedEdx*/, void* actor) {
				if (mem::Field<std::uint32_t>(package, engine::kFormIdOffset) == 0x236BD && engine::IsTeammate(actor)) {
					return 1536;
				}

				return reinterpret_cast<int(__thiscall*)(void*, void*)>(previousGetRadius)(package, actor);
			}
		};

		previousGetRadius = mem::RedirectCall(0x8ED4CE, reinterpret_cast<void*>(&RadiusOverride::GetRadius));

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

		// TESTING: Creatures roam with vanilla package `DefaultWanderEditorLocation2048`.
		const std::uint32_t packageFormId = package ? mem::Field<std::uint32_t>(package, engine::kFormIdOffset) : 0;

		return packageFormId == kRoamPackageFormId || packageFormId == 0x236BD;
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

		// TESTING: Creatures roam with vanilla package `DefaultWanderEditorLocation2048`.
		const bool isCreature = mem::Field<std::uint8_t>(teammate, engine::kFormTypeOffset) == 0x3C;
		void* roamPackage = engine::FindFormById(isCreature ? 0x236BD : kRoamPackageFormId);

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

}
