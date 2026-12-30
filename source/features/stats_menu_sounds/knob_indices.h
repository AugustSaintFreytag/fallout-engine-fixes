#pragma once

#include <array>
#include <cstdint>

namespace sef::stats_menu_sounds {

	// Tile ids of Status subpage buttons (CND, RAD, EFF, H2O, FOD, SLP), in subpage order.
	constexpr std::array<int, 6> kSubpageButtonTileIds = { 28, 29, 30, 53, 55, 57 };

	// Editor id of Pip-Boy knob sound.
	constexpr const char* kKnobSoundEditorId = "UIPipBoyScroll";

	// Knob group of Status page buttons, each knob group with separate last knob index.
	enum class KnobGroup {
		Subpage,
		Action,
	};

	KnobGroup GetKnobGroup(void* tile);

	std::uint32_t* GetLastKnobIndexAddress(KnobGroup knobGroup);

	bool WillKnobTurn(void* tile);

	void ResetLastKnobIndices();

	void SyncSubpageKnobIndex(void* statsMenu);

}
