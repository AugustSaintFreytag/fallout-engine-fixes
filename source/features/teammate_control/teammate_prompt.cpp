#include "features/teammate_control/teammate_prompt.h"

#include "engine/addresses.h"
#include "engine/crosshair.h"
#include "engine/tiles.h"
#include "utils/memory.h"

#include <cstdint>

namespace sef::teammate_control {

	// Updates the action prompt with the given label text or hide if inactive.
	//
	// Thread: Main
	void UpdateTeammatePrompt(void* teammate, const char* actionText) {
		using UpdatePromptFunction = bool(__cdecl*)(void* reference, bool isTelekinesis, bool allowSameReference);
		constexpr std::uint32_t kVisibleTrait = 0xFA3;

		static void* previousTeammate = nullptr;
		static const char* previousActionText = nullptr;

		void* hudMenu = mem::Global<void*>(engine::kHudMenuAddress);

		// If vanilla already has an interaction target, bail.
		if (!hudMenu || engine::GetCrosshairReference()) {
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
		reinterpret_cast<UpdatePromptFunction>(engine::kUpdatePromptAddress)(teammate, false, true);

		if (teammate && actionTile) {
			engine::SetTileString(actionTile, engine::kTraitString, actionText);
		}
	}

}
