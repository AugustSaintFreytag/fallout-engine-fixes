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

		// Overhauls passivity of teammates in combat to be more practically useful. 0 = vanilla
		// In vanilla, "aggressive" means the teammate attacks any living being on sight, "passive" means the teammate starts attacking as soon as combat begins.
		// With engagement management enabled, "aggressive" means the teammate joins combat if initiated, "passive" means the teammate will not enagage in combat at all and flee if necessary.
		bool manageTeammateEngagement = true;

		// Command teammates from distance by pointing and interacting. 0 = vanilla
		bool enableTeammateControl = true;

		// Maximum distance to point at teammate or ground, in game units (70 units are about 1 meter).
		float teammateCommandDistance = 2100.0f;

		// Maximum distance to let teammates attack a target, in game units (70 units are about 1 meter). 0 = no attack command
		float teammateAttackDistance = 8000.0f;

		// Duration of teammate selection, in seconds.
		float teammateSelectionDuration = 8.0f;

		// Key to hold for alternative teammate commands, as scan code. 42 = Left Shift, 0 = no key
		int teammateModifierKey = 42;

		// Cooldown for teammate voice line responses on commands, in seconds. 0 = vanilla
		float teammateCommandResponseCooldown = 30.0f;

		// Lets all command responses of a teammate share one cooldown.
		bool teammateCommandResponsesShareCooldown = true;
	};

	// Recipe Menu

	struct RecipeMenuSettings {
		// Update recipe menu icons and ingredient order before draw. Requires ySI Recipe Menu Support, 0 = vanilla
		bool updateIconsBeforeDraw = true;
	};

	// Addiction

	struct AddictionSettings {
		// Skip addiction message and effects if player already has a matching withdrawal effect. 0 = vanilla
		bool skipRepeatAddictionMessage = true;

		// Show withdrawal message when suppressed withdrawal effect is reinstated, even if it was suppressed by a different item. 0 = vanilla
		bool showReturningWithdrawalEffectMessage = true;
	};

	// Pool Sound Selection

	struct PoolSoundSelectionSettings {
		// Keep sounds without sound file out of audio cache. 0 = vanilla
		// Prevents one missing sound file from replacing all pool sounds.
		bool skipCachingMissingSounds = true;

		// Keep a single record history of picked sounds in a pool, avoid playing the same alternate twice in a row. 0 = vanilla
		bool preventImmediateRepeat = true;

		// Maximum number of sound files in a pool to preload at once. 0 = no preload
		int maxNumberOfPreloadedFiles = 6;
	};

	// Audio Cache

	struct AudioCacheSettings {
		// Keep size count of audio cache correct when sounds are removed from audio cache. 0 = vanilla
		bool fixCacheSizeTracking = true;

		// Remove cached sounds without an associated buffer to free up slots and cache space. 0 = vanilla
		bool removeCachedSoundsWithoutBuffer = true;

		// Maximum number of cached sounds, oldest sounds are removed first. 0 = no limit
		int maxNumberOfCachedSounds = 768;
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
		PoolSoundSelectionSettings poolSoundSelection;
		AudioCacheSettings audioCache;
	};

	// Access

	void Load(const std::string& iniPath);

	const Settings& Get();

}
