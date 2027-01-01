#include "features/teammate_control/teammate_selection.h"

#include "config/settings.h"
#include "engine/addresses.h"
#include "engine/forms.h"
#include "engine/teammates.h"
#include "utils/memory.h"

#include <Windows.h>

#include <cstdint>

namespace sef::teammate_control {

	namespace {

		// Form id of the selected teammate.
		//
		// Thread: Main
		std::uint32_t g_selectedTeammateFormId = 0;

		// Time for expiration of current teammate selection, in ms since system start.
		//
		// Thread: Main
		ULONGLONG g_selectionEndTime = 0;

	}

	// Selects the given teammate for command and control.
	//
	// Thread: Main
	void SelectTeammate(void* teammate) {
		constexpr float kMillisecondsPerSecond = 1000.0f;

		g_selectedTeammateFormId = mem::Field<std::uint32_t>(teammate, engine::kFormIdOffset);
		g_selectionEndTime = GetTickCount64() + static_cast<ULONGLONG>(config::Get().companions.teammateSelectionDuration * kMillisecondsPerSecond);
	}

	// Extends the current teammate selection by another full duration.
	//
	// Thread: Main
	void ExtendTeammateSelection() {
		void* selectedTeammate = GetSelectedTeammate();

		if (selectedTeammate) {
			SelectTeammate(selectedTeammate);
		}
	}

	// Returns the currently selected teammate.
	// Returns null if no teammate is selected or after selection has expired.
	//
	// Thread: Main
	void* GetSelectedTeammate() {
		if (!g_selectedTeammateFormId || GetTickCount64() >= g_selectionEndTime) {
			return nullptr;
		}

		void* teammate = engine::FindFormById(g_selectedTeammateFormId);

		// If teammate was dismissed or unloaded while selected, bail.
		if (!engine::IsTeammate(teammate)) {
			return nullptr;
		}

		return teammate;
	}

	// Thread: Main
	void ClearSelectedTeammate() {
		g_selectedTeammateFormId = 0;
		g_selectionEndTime = 0;
	}

}
