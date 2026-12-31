#include "features/teammate_control/teammate_commands.h"

#include "engine/addresses.h"
#include "engine/forms.h"
#include "engine/teammates.h"
#include "engine/types.h"
#include "features/teammate_control/teammate_command_events.h"
#include "features/teammate_control/teammate_roaming.h"
#include "utils/log.h"
#include "utils/memory.h"

#include <Windows.h>

#include <cstdint>
#include <optional>

namespace sef::teammate_control {

	namespace {

		// Form id of a controlled teammate with wait position or roaming still to be set.
		//
		// Thread: Main
		std::uint32_t g_controlledTeammateFormId = 0;

		// Position for a controlled teammate to go and wait. Empty if teammate should roam instead.
		//
		// Thread: Main
		std::optional<engine::Vector3> g_controlledPosition;

	}

	// Toggles the given teammate between wait and follow modes.
	//
	// Thread: Main
	void ToggleTeammateWaiting(void* teammate) {
		if (engine::IsTeammateWaiting(teammate)) {
			engine::RunTeammateTopic(teammate, "FollowersLetsGo");
			DispatchDistantCommandEvent(teammate, TeammateCommand::Follow, nullptr);
			
			MLOG("Teammate Control: Follow");

			return;
		}

		engine::RunTeammateTopic(teammate, "FollowersWait");
		DispatchDistantCommandEvent(teammate, TeammateCommand::Wait, nullptr);
		
		MLOG("Teammate Control: Wait");
	}

	// Sends the given teammate to wait at the set position.
	//
	// Thread: Main
	void SendTeammateToPosition(void* teammate, const engine::Vector3& position) {
		if (!engine::IsTeammateWaiting(teammate)) {
			engine::RunTeammateTopic(teammate, "FollowersWait");
		}

		g_controlledTeammateFormId = mem::Field<std::uint32_t>(teammate, engine::kFormIdOffset);
		g_controlledPosition = position;

		DispatchDistantCommandEvent(teammate, TeammateCommand::Go, nullptr);
		MLOG("Teammate Control: Go to %.0f, %.0f, %.0f", position.x, position.y, position.z);
	}

	// Lets the given teammate roam around the area near their current position.
	//
	// Thread: Main
	void RoamTeammate(void* teammate) {
		if (!engine::IsTeammateWaiting(teammate)) {
			engine::RunTeammateTopic(teammate, "FollowersWait");
		}

		g_controlledTeammateFormId = mem::Field<std::uint32_t>(teammate, engine::kFormIdOffset);
		g_controlledPosition.reset();

		DispatchDistantCommandEvent(teammate, TeammateCommand::Roam, nullptr);
		MLOG("Teammate Control: Roam");
	}

	// Updates the previously controlled teammate and their wait position or roaming.
	//
	// Thread: Main
	void UpdateControlledTeammate(bool isGameLoading) {
		// TESTING: Log package changes of last roaming teammate, and restore lost roam package.

		static std::uint32_t tracedFormId = 0;
		static std::uint32_t tracedPackageId = 0;
		static ULONGLONG nextTraceTime = 0;

		if (isGameLoading) {
			tracedFormId = 0;
		}

		if (g_controlledTeammateFormId) {
			tracedFormId = g_controlledPosition ? 0 : g_controlledTeammateFormId;
			tracedPackageId = 0;
		}

		if (void* traced = tracedFormId ? engine::FindFormById(tracedFormId) : nullptr) {
			void* process = mem::Field<void*>(traced, engine::kActorProcessOffset);
			void* package = process ? mem::VirtualFunction<engine::GetCurrentPackageFunction>(process, engine::kGetCurrentPackageOffset)(process) : nullptr;
			const std::uint32_t packageId = package ? mem::Field<std::uint32_t>(package, engine::kFormIdOffset) : 0;
			const bool isWaiting = engine::IsTeammateWaiting(traced);
			const ULONGLONG now = GetTickCount64();

			if (packageId != tracedPackageId || now >= nextTraceTime) {
				const auto& position = mem::Field<engine::Vector3>(traced, engine::kPositionOffset);
				const int packageType = package ? mem::Field<std::uint8_t>(package, engine::kPackageTypeOffset) : -1;
				MLOG("Trace: %08X package %08X type %d waiting %d at %.0f, %.0f, %.0f", tracedFormId, packageId, packageType, isWaiting, position.x, position.y, position.z);

				void* data = packageId == 0x28D96 ? reinterpret_cast<engine::GetPackageDataFunction>(engine::kGetPackageDataAddress)(process) : nullptr;

				if (data) {
					using IsWithinRadiusFunction = bool(__thiscall*)(void* package, void* actor, bool flag, float radius, bool otherFlag);
					using IsNotPathingFunction = bool(__thiscall*)(void* actor);
					using GetSitStateFunction = int(__thiscall*)(void* actor);

					const bool isWithin = mem::VirtualFunction<IsWithinRadiusFunction>(package, 0x13C)(package, traced, false, -1.0f, false);
					const bool isNotPathing = reinterpret_cast<IsNotPathingFunction>(0x8B3BB0)(traced);
					const int sitState = mem::VirtualFunction<GetSitStateFunction>(traced, 0x214)(traced);
					void* target = mem::Field<void*>(data, 0x3C);
					const std::uint8_t* weights = &mem::Field<std::uint8_t>(data, 0x5C);
					const auto* start = reinterpret_cast<engine::GetStartPositionFunction>(engine::kGetStartPositionAddress)(traced);

					MLOG("Trace: state %d procedure %d duration %.2f changed %.2f total %.1f location %p list %08X %08X %08X %08X flags %08X target %08X activity %d weights %d %d %d %d %d %d",
						mem::Field<int>(data, 0x4), mem::Field<int>(data, 0x8), mem::Field<float>(data, 0xC), mem::Field<float>(data, 0x14), mem::Field<float>(data, 0x18), mem::Field<void*>(data, 0x10),
						mem::Field<std::uint32_t>(data, 0x20), mem::Field<std::uint32_t>(data, 0x24), mem::Field<std::uint32_t>(data, 0x28), mem::Field<std::uint32_t>(data, 0x2C), mem::Field<std::uint32_t>(data, 0x34),
						target ? mem::Field<std::uint32_t>(target, engine::kFormIdOffset) : 0, mem::Field<int>(data, 0x58), weights[0], weights[1], weights[2], weights[3], weights[4], weights[5]);
					MLOG("Trace: within %d stands %d sit %d start %.0f, %.0f, %.0f", isWithin, isNotPathing, sitState, start ? start->x : 0.0f, start ? start->y : 0.0f, start ? start->z : 0.0f);
				}

				if (!g_controlledTeammateFormId && isWaiting && !IsTeammateRoaming(traced)) {
					MLOG("Trace: Roam package lost, restart %d", StartTeammateRoaming(traced));
				}

				tracedPackageId = packageId;
				nextTraceTime = now + 1000;
			}

			// TEMPORARY TEST: stop roaming once teammate follows again or was dismissed.
			if (!g_controlledTeammateFormId && (!isWaiting || !engine::IsTeammate(traced))) {
				if (IsTeammateRoaming(traced)) {
					MLOG("Trace: Roaming stopped, waiting %d, teammate %d", isWaiting, engine::IsTeammate(traced));
					StopTeammateRoaming(traced);
				}
				else {
					tracedFormId = 0;
				}
			}
		}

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
				MLOG("Teammate Control: Roaming started");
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
			MLOG("Teammate Control: Wait position set");
		}
	}

}
