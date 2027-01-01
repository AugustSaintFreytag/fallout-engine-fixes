#pragma once

#include <string>

namespace sef::config {

	// Stats Menu

	struct StatsMenuSettings {
		// Keep separate Pip-Boy knob indices for status subpage buttons and status action buttons. 0 = vanilla
		bool separateKnobIndices = true;

		// Mute button hover sound on Pip-Boy knob turn if hover sound and knob sound share sound file. 0 = vanilla
		bool muteHoverSoundOnKnobTurn = true;

		// Sync knob index of status subpage buttons on subpage switch by key or controller. 0 = vanilla
		bool syncKnobIndexOnSubpageKey = true;
	};

	// Radio

	struct RadioSettings {
		// Hotkey to select next Pip-Boy radio station. Read from Stewie Tweaks, 0 = no hotkey
		int nextRadioStationKey = 0;

		// Hotkey to select previous Pip-Boy radio station. Read from Stewie Tweaks, 0 = no hotkey
		int previousRadioStationKey = 0;

		// Hotkey to toggle Pip-Boy radio off, or back on to last radio station. 0 = no hotkey
		int radioToggleKey = 0;

		// Includes "off" in radio station cycle, between last and first station. 0 = stations only
		bool radioCycleIncludesOff = true;
	};

	// Power

	struct PowerSettings {
		// Keeps system and displays awake while game has focus. 0 = vanilla
		// Prevents game from losing video device and freezing when displays turn off.
		bool keepSystemAwake = true;
	};

	// Renderer

	struct RendererSettings {
		// Tries to fix video device recovery after failed device reset, e.g. after displays turn off. 0 = vanilla
		bool fixVideoDeviceRecovery = true;
	};

	// Companions

	struct CompanionSettings {
		// Skip equipment reset of companion (creatures only) after trade, if weapon and ammo are unchanged. 0 = vanilla
		// Fixes unwanted movement after exchanging items (e.g. Mr. Handy rotating their arms back and forth).
		bool skipUnchangedEquipmentReset = true;
	};

	// Recipe Menu

	struct RecipeMenuSettings {
		// Update recipe menu icons and ingredient order before draw. Requires ySI Recipe Menu Support, 0 = vanilla
		bool updateIconsBeforeDraw = true;
	};

	// Addiction

	struct AddictionSettings {
		// Skip addiction message and sound if player already has same withdrawal. 0 = vanilla
		bool skipRepeatAddictionMessage = true;
	};

	// Settings

	struct Settings {
		StatsMenuSettings statsMenu;
		RadioSettings radio;
		PowerSettings power;
		RendererSettings renderer;
		CompanionSettings companions;
		RecipeMenuSettings recipeMenu;
		AddictionSettings addiction;
	};

	// Access

	void Load(const std::string& iniPath);

	const Settings& Get();

}
