#include "config/settings.h"

#include "config/stewie_hotkeys.h"

#include <Windows.h>

#include <cstdlib>

namespace sef::config {

	namespace {

		// Thread: Main
		Settings g_settings;

		// Decoding

		bool ReadBool(const char* iniPath, const char* section, const char* key, bool fallbackValue) {
			return GetPrivateProfileIntA(section, key, static_cast<INT>(fallbackValue), iniPath) != 0;
		}

		float ReadFloat(const char* iniPath, const char* section, const char* key, float fallbackValue) {
			char text[32] = {};
			GetPrivateProfileStringA(section, key, "", text, sizeof(text), iniPath);

			char* textEnd = nullptr;
			const float value = std::strtof(text, &textEnd);

			// If key is missing, or value is no positive number, keep fallback value.
			if (textEnd == text || !(value > 0.0f)) {
				return fallbackValue;
			}

			return value;
		}

		// Loading

		void LoadStatsMenu(const char* iniPath, StatsMenuSettings& statsMenu) {
			const char* section = "Stats Menu";

			statsMenu.separateKnobIndices = ReadBool(iniPath, section, "bSeparateKnobIndices", statsMenu.separateKnobIndices);
			statsMenu.muteHoverSoundOnKnobTurn = ReadBool(iniPath, section, "bMuteHoverSoundOnKnobTurn", statsMenu.muteHoverSoundOnKnobTurn);
			statsMenu.syncKnobIndexOnSubpageKey = ReadBool(iniPath, section, "bSyncKnobIndexOnSubpageKey", statsMenu.syncKnobIndexOnSubpageKey);
		}

		void LoadRadio(const char* iniPath, const std::string& pluginsDirectory, RadioSettings& radio) {
			const char* section = "Radio";

			radio.nextRadioStationKey = ReadStewieHotkey(pluginsDirectory, "iNextRadioStationKey");
			radio.previousRadioStationKey = ReadStewieHotkey(pluginsDirectory, "iPrevRadioStationKey");
			radio.radioToggleKey = GetPrivateProfileIntA(section, "iRadioToggleKey", radio.radioToggleKey, iniPath);
			radio.radioCycleIncludesOff = ReadBool(iniPath, section, "bRadioCycleIncludesOff", radio.radioCycleIncludesOff);
		}

		void LoadPower(const char* iniPath, PowerSettings& power) {
			const char* section = "Power";
			power.keepSystemAwake = ReadBool(iniPath, section, "bKeepSystemAwake", power.keepSystemAwake);
		}

		void LoadRenderer(const char* iniPath, RendererSettings& renderer) {
			const char* section = "Renderer";
			renderer.fixVideoDeviceRecovery = ReadBool(iniPath, section, "bFixVideoDeviceRecovery", renderer.fixVideoDeviceRecovery);
		}

		void LoadCompanions(const char* iniPath, CompanionSettings& companions) {
			const char* section = "Companions";
			companions.skipUnchangedEquipmentReset = ReadBool(iniPath, section, "bSkipUnchangedEquipmentReset", companions.skipUnchangedEquipmentReset);
			companions.manageTeammateEngagement = ReadBool(iniPath, section, "bManageTeammateEngagement", companions.manageTeammateEngagement);
			companions.enableTeammateControl = ReadBool(iniPath, section, "bEnableTeammateControl", companions.enableTeammateControl);
			companions.teammateCommandDistance = ReadFloat(iniPath, section, "fTeammateCommandDistance", companions.teammateCommandDistance);
			companions.teammateAttackDistance = ReadFloat(iniPath, section, "fTeammateAttackDistance", companions.teammateAttackDistance);
			companions.teammateSelectionDuration = ReadFloat(iniPath, section, "fTeammateSelectionDuration", companions.teammateSelectionDuration);
			companions.teammateModifierKey = GetPrivateProfileIntA(section, "iTeammateModifierKey", companions.teammateModifierKey, iniPath);
			companions.teammateCommandResponseCooldown = ReadFloat(iniPath, section, "fTeammateCommandResponseCooldown", companions.teammateCommandResponseCooldown);
			companions.teammateCommandResponsesShareCooldown = ReadBool(iniPath, section, "bTeammateCommandResponsesShareCooldown", companions.teammateCommandResponsesShareCooldown);
		}

		void LoadRecipeMenu(const char* iniPath, RecipeMenuSettings& recipeMenu) {
			const char* section = "Recipe Menu";
			recipeMenu.updateIconsBeforeDraw = ReadBool(iniPath, section, "bUpdateIconsBeforeDraw", recipeMenu.updateIconsBeforeDraw);
		}

		void LoadAddiction(const char* iniPath, AddictionSettings& addiction) {
			const char* section = "Addiction";
			addiction.skipRepeatAddictionMessage = ReadBool(iniPath, section, "bSkipRepeatAddictionMessage", addiction.skipRepeatAddictionMessage);
			addiction.showReturningWithdrawalEffectMessage = ReadBool(iniPath, section, "bShowReturningWithdrawalEffectMessage", addiction.showReturningWithdrawalEffectMessage);
		}

		void LoadAudioCache(const char* iniPath, AudioCacheSettings& audioCache) {
			const char* section = "Audio Cache";
			audioCache.fixCacheSizeTracking = ReadBool(iniPath, section, "bFixCacheSizeTracking", audioCache.fixCacheSizeTracking);
			audioCache.removeCachedSoundsWithoutBuffer = ReadBool(iniPath, section, "bRemoveCachedSoundsWithoutBuffer", audioCache.removeCachedSoundsWithoutBuffer);
			audioCache.maxNumberOfCachedSounds = GetPrivateProfileIntA(section, "iMaxNumberOfCachedSounds", audioCache.maxNumberOfCachedSounds, iniPath);
		}

		void LoadPoolSoundSelection(const char* iniPath, PoolSoundSelectionSettings& poolSoundSelection) {
			const char* section = "Pool Sound Selection";

			poolSoundSelection.skipCachingMissingSounds = ReadBool(iniPath, section, "bSkipCachingMissingSounds", poolSoundSelection.skipCachingMissingSounds);
			poolSoundSelection.preventImmediateRepeat = ReadBool(iniPath, section, "bPreventImmediateRepeat", poolSoundSelection.preventImmediateRepeat);
			poolSoundSelection.maxNumberOfPreloadedFiles = GetPrivateProfileIntA(section, "iMaxNumberOfPreloadedFiles", poolSoundSelection.maxNumberOfPreloadedFiles, iniPath);
		}

	}

	// Loads config from path, keeping default settings for missing keys.
	//
	// Thread: Main
	void Load(const std::string& iniPath) {
		const std::string pluginsDirectory = iniPath.substr(0, iniPath.find_last_of('\\') + 1);

		LoadStatsMenu(iniPath.c_str(), g_settings.statsMenu);
		LoadRadio(iniPath.c_str(), pluginsDirectory, g_settings.radio);
		LoadPower(iniPath.c_str(), g_settings.power);
		LoadRenderer(iniPath.c_str(), g_settings.renderer);
		LoadCompanions(iniPath.c_str(), g_settings.companions);
		LoadRecipeMenu(iniPath.c_str(), g_settings.recipeMenu);
		LoadAddiction(iniPath.c_str(), g_settings.addiction);
		LoadPoolSoundSelection(iniPath.c_str(), g_settings.poolSoundSelection);
		LoadAudioCache(iniPath.c_str(), g_settings.audioCache);
	}

	// Thread: Any
	const Settings& Get() {
		return g_settings;
	}

}
