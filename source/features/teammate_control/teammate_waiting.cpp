#include "features/teammate_control/teammate_waiting.h"

#include "engine/addresses.h"
#include "engine/teammates.h"
#include "engine/types.h"
#include "engine/vector.h"
#include "utils/memory.h"

#include <cstdint>

namespace sef::teammate_control {

	namespace {

		// Library

		// Previous target of package path call.
		//
		// Thread: AI
		std::uintptr_t g_previousStartPackagePath = 0;

		// Previous target of start location reset call for missing worldspace.
		//
		// Thread: Main, AI
		std::uintptr_t g_previousResetForWorldspace = 0;

		// Previous target of start location reset call for missing cell.
		//
		// Thread: Main, AI
		std::uintptr_t g_previousResetForCell = 0;

		// Returns true if actor should keep their start location.
		//
		// Thread: Main, AI
		bool ShouldKeepStartLocation(void* actor) {
			if (!engine::IsTeammate(actor) || !engine::IsTeammateWaiting(actor)) {
				return false;
			}

			void* extraDataList = &mem::Field<std::uint8_t>(actor, engine::kExtraDataListOffset);

			return reinterpret_cast<engine::GetStartLocationFunction>(engine::kGetStartLocationAddress)(extraDataList) != nullptr;
		}

		// Starts package path of a waiting teammate towards start location.
		//
		// Thread: AI
		void __fastcall StartPackagePathHook(void* actor, void* /*unusedEdx*/, void* pathRequest, const engine::Vector3* destination, void* cell, void* worldspace, float radius, void* avoidedNodes) {
			// If waiting teammate would path to own position, path to start location instead.
			// Workaround actor not moving at all due to vanilla pathing to own position for packages near current location.
			const bool isOwnPosition = destination == &mem::Field<engine::Vector3>(actor, engine::kPositionOffset);

			if (isOwnPosition && ShouldKeepStartLocation(actor)) {
				destination = reinterpret_cast<engine::GetStartPositionFunction>(engine::kGetStartPositionAddress)(actor);
				cell = reinterpret_cast<engine::GetStartFormFunction>(engine::kGetStartCellAddress)(actor);
				worldspace = reinterpret_cast<engine::GetStartFormFunction>(engine::kGetStartWorldspaceAddress)(actor);
			}

			reinterpret_cast<engine::StartPathFunction>(g_previousStartPackagePath)(actor, pathRequest, destination, cell, worldspace, radius, avoidedNodes);
		}

		// Resets start location for missing worldspace, unless actor should keep start location.
		//
		// Thread: Main, AI
		void __fastcall ResetStartLocationForWorldspaceHook(void* actor, void* /*unusedEdx*/) {
			// If actor should keep start location, skip reset.
			// Interior start locations don't have an associated worldspace, skip to prevent reset.
			if (ShouldKeepStartLocation(actor)) {
				return;
			}

			reinterpret_cast<engine::ResetStartLocationFunction>(g_previousResetForWorldspace)(actor);
		}

		// Resets start location for missing cell, unless actor should keep start location.
		//
		// Thread: Main, AI
		void __fastcall ResetStartLocationForCellHook(void* actor, void* /*unusedEdx*/) {
			// Exterior start locations don't have an associated cell, skip to prevent reset.
			if (ShouldKeepStartLocation(actor)) {
				return;
			}

			reinterpret_cast<engine::ResetStartLocationFunction>(g_previousResetForCell)(actor);
		}

	}

	// Installs hooks for teammate go and wait control.
	//
	// Thread: Main
	bool InstallTeammateWaitingHooks() {
		g_previousStartPackagePath = mem::RedirectCall(engine::kStartPackagePathCallAddress, reinterpret_cast<void*>(StartPackagePathHook));
		g_previousResetForWorldspace = mem::RedirectCall(engine::kResetForWorldspaceCallAddress, reinterpret_cast<void*>(ResetStartLocationForWorldspaceHook));
		g_previousResetForCell = mem::RedirectCall(engine::kResetForCellCallAddress, reinterpret_cast<void*>(ResetStartLocationForCellHook));

		return g_previousStartPackagePath && g_previousResetForWorldspace && g_previousResetForCell;
	}

}
