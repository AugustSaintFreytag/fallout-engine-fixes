#include "features/stats_menu_sounds/knob_indices.h"

#include "config/settings.h"
#include "engine/tiles.h"
#include "utils/memory.h"

#include <algorithm>
#include <cstddef>

namespace sef::stats_menu_sounds {

	// Returns knob group of Status page button.
	//
	// Thread: Main
	KnobGroup GetKnobGroup(void* tile) {
		const int tileId = static_cast<int>(engine::GetTileValue(tile, engine::kTraitId));
		const bool isSubpageButton = std::find(kSubpageButtonTileIds.begin(), kSubpageButtonTileIds.end(), tileId) != kSubpageButtonTileIds.end();

		if (isSubpageButton) {
			return KnobGroup::Subpage;
		}

		return KnobGroup::Action;
	}

	// Returns address of last knob index of knob group.
	//
	// Thread: Main
	std::uint32_t* GetLastKnobIndexAddress(KnobGroup knobGroup) {
		constexpr std::uintptr_t kVanillaLastKnobIndexAddress = 0x11DAD60;
		static std::uint32_t lastSubpageKnobIndex = 0;
		static std::uint32_t lastActionKnobIndex = 0;

		// If knob indices are not separated, all knob groups share vanilla last knob index.
		if (!config::Get().statsMenu.separateKnobIndices) {
			return reinterpret_cast<std::uint32_t*>(kVanillaLastKnobIndexAddress);
		}

		if (knobGroup == KnobGroup::Subpage) {
			return &lastSubpageKnobIndex;
		}

		return &lastActionKnobIndex;
	}

	// Returns true if Pip-Boy knob will turn on tile hover.
	//
	// Thread: Main
	bool WillKnobTurn(void* tile) {
		constexpr std::uintptr_t kStatsMenuAddress = 0x11DACE0;
		constexpr std::uintptr_t kMenuRootTileOffset = 0x04;
		constexpr int kStatusPage = 0;

		void* statsMenu = mem::Global<void*>(kStatsMenuAddress);

		if (!tile || !statsMenu || engine::GetTileMenu(tile) != statsMenu) {
			return false;
		}

		void* rootTile = mem::Field<void*>(statsMenu, kMenuRootTileOffset);

		if (!rootTile || static_cast<int>(engine::GetTileValue(rootTile, engine::kTraitPage)) != kStatusPage) {
			return false;
		}

		const float listIndex = engine::GetTileValue(tile, engine::kTraitListIndex);

		if (listIndex <= 0.0f) {
			return false;
		}

		// Knob index is truncated and unsigned to match engine comparison.
		const auto knobIndex = static_cast<std::uint32_t>(static_cast<int>(listIndex));

		return *GetLastKnobIndexAddress(GetKnobGroup(tile)) != knobIndex;
	}

	// Resets last knob index of every knob group.
	//
	// Thread: Main
	void ResetLastKnobIndices() {
		*GetLastKnobIndexAddress(KnobGroup::Subpage) = 0;
		*GetLastKnobIndexAddress(KnobGroup::Action) = 0;
	}

	// Syncs last knob index of subpage knob group to list index of current subpage button.
	//
	// Thread: Main
	void SyncSubpageKnobIndex(void* statsMenu) {
		constexpr std::uintptr_t kTilesOffset = 0x90;
		constexpr std::size_t kSubpageContainerTileId = 5;

		void** tiles = &mem::Field<void*>(statsMenu, kTilesOffset);
		void* subpageContainer = tiles[kSubpageContainerTileId];

		if (!subpageContainer) {
			return;
		}

		const int subpage = static_cast<int>(engine::GetTileValue(subpageContainer, engine::kTraitPage));

		if (subpage < 0 || subpage >= static_cast<int>(kSubpageButtonTileIds.size())) {
			return;
		}

		void* subpageButton = tiles[kSubpageButtonTileIds[subpage]];

		if (!subpageButton) {
			return;
		}

		const float listIndex = engine::GetTileValue(subpageButton, engine::kTraitListIndex);

		if (listIndex <= 0.0f) {
			return;
		}

		*GetLastKnobIndexAddress(KnobGroup::Subpage) = static_cast<std::uint32_t>(static_cast<int>(listIndex));
	}

}
