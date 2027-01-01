#include "features/teammate_control/teammate_prompt.h"

#include "engine/addresses.h"
#include "engine/crosshair.h"
#include "engine/tiles.h"
#include "engine/types.h"
#include "utils/memory.h"

#include <cstdint>

namespace sef::teammate_control {

	// Updates the action prompt with the given label text or hide if inactive.
	//
	// Thread: Main
	void UpdateTeammatePrompt(void* teammate, const char* actionText) {
		constexpr std::uint32_t kVisibleTrait = 0xFA3;
		constexpr std::uint32_t kInfoVisibilityFlag = 0x200;
		constexpr std::uintptr_t kVisibilityFlagsOffset = 0x1BC;
		constexpr std::uintptr_t kSetValueAddress = 0xA012D0;

		static void* previousTeammate = nullptr;
		static const char* previousActionText = nullptr;
		static bool didShowInfo = false;

		void* hudMenu = mem::Global<void*>(engine::kHudMenuAddress);

		if (!hudMenu) {
			return;
		}

		const bool hasVanillaTarget = engine::GetCrosshairReference() != nullptr;
		const bool isInfoVisible = mem::Field<std::uint32_t>(hudMenu, kVisibilityFlagsOffset) & kInfoVisibilityFlag;
		const bool shouldShowInfo = !isInfoVisible && teammate && !hasVanillaTarget;
		void* infoTile = mem::Field<void*>(hudMenu, engine::kInfoTileOffset);

		// Scopes hide the info tile holding the prompt. Show info tile for prompt, then hide again if still scoped in.
		if (infoTile && (shouldShowInfo || (didShowInfo && !isInfoVisible))) {
			const float visibleValue = static_cast<float>(shouldShowInfo);

			if (engine::GetTileValue(infoTile, kVisibleTrait) != visibleValue) {
				reinterpret_cast<void(__thiscall*)(void*, std::uint32_t, float, bool)>(kSetValueAddress)(infoTile, kVisibleTrait, visibleValue, true);
			}
		}

		didShowInfo = shouldShowInfo;

		// If vanilla already has an interaction target, bail.
		if (hasVanillaTarget) {
			previousTeammate = nullptr;
			previousActionText = nullptr;

			return;
		}

		void* actionTile = mem::Field<void*>(hudMenu, engine::kActionTileOffset);

		// Handle redraw after aim in or aim out.
		const bool isPromptHidden = actionTile && engine::GetTileValue(actionTile, kVisibleTrait) == 0.0f;
		const bool needsRedraw = teammate && isPromptHidden;

		if (teammate == previousTeammate && actionText == previousActionText && !needsRedraw) {
			return;
		}

		previousTeammate = teammate;
		previousActionText = actionText;

		// Allow same reference to prevent frame-wise redraw of prompt in HUD.
		reinterpret_cast<engine::UpdatePromptFunction>(engine::kUpdatePromptAddress)(teammate, false, true);

		if (teammate && actionTile) {
			engine::SetTileString(actionTile, engine::kTraitString, actionText);
		}
	}

}
