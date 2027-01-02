// xNVSE plugin entry points for Saint's Engine Fixes.

#include "nvse/nvse_minimal.h"

#include "config/settings.h"
#include "features/addiction_message/addiction_message.h"
#include "features/cache_size_tracking/cache_size_tracking.h"
#include "features/cached_sound_buffers/cached_sound_buffers.h"
#include "features/companion_animation_reset/companion_animation_reset.h"
#include "features/pool_sound_selection/pool_sound_selection.h"
#include "features/radio_control/radio_keys.h"
#include "features/recipe_menu_icons/recipe_menu_icons.h"
#include "features/stats_menu_sounds/knob_hooks.h"
#include "features/system_keep_awake/system_keep_awake.h"
#include "features/teammate_command_response/teammate_command_response.h"
#include "features/teammate_engagement/teammate_engagement.h"
#include "features/teammate_control/teammate_attacking.h"
#include "features/teammate_control/teammate_control.h"
#include "features/teammate_control/teammate_roaming.h"
#include "features/video_device_recovery/video_device_recovery.h"
#include "utils/log.h"

#include <cstdint>
#include <string>

namespace {

	constexpr const char* kPluginName = "SaintsEngineFixes";
	constexpr std::uint32_t kPluginVersion = 1;

}

extern "C" {

	// Version

	__declspec(dllexport) bool NVSEPlugin_Query(const NVSEInterface* nvse, PluginInfo* info) {
		info->infoVersion = PluginInfo::kInfoVersion;
		info->name = kPluginName;
		info->version = kPluginVersion;

		if (nvse->isEditor) {
			return false;
		}

		return nvse->runtimeVersion == RUNTIME_VERSION_1_4_0_525;
	}

	// Load

	__declspec(dllexport) bool NVSEPlugin_Load(NVSEInterface* nvse) {
		const std::string runtimeDirectory = nvse->GetRuntimeDirectory();

		sef::log::Open((runtimeDirectory + "SaintsEngineFixes.log").c_str());
		MLOG("Loading %s v%u (xNVSE %08X, runtime %08X).", kPluginName, kPluginVersion, nvse->nvseVersion, nvse->runtimeVersion);

		sef::config::Load(runtimeDirectory + "Data\\NVSE\\Plugins\\SaintsEngineFixes.ini");

		// If hooks of one fix fail, remaining fixes still install.
		if (!sef::stats_menu_sounds::InstallStatsMenuSoundsFeature()) {
			MLOG("Error: Could not install all Stats menu hooks.");
		}

		if (!sef::system_keep_awake::InstallSystemKeepAwakeFeature()) {
			MLOG("Error: Could not install System Keep Awake.");
		}

		if (!sef::video_device_recovery::InstallVideoDeviceRecoveryFeature()) {
			MLOG("Error: Could not install Video Device Recovery.");
		}

		if (!sef::companion_animation_reset::InstallCompanionAnimationResetFeature()) {
			MLOG("Error: Could not install Companion Animation Reset.");
		}

		if (!sef::teammate_command_response::InstallTeammateCommandResponseFeature()) {
			MLOG("Error: Could not install all hooks of Teammate Command Response.");
		}

		if (!sef::teammate_engagement::InstallTeammateEngagementFeature()) {
			MLOG("Error: Could not install all hooks of Teammate Engagement.");
		}

		if (!sef::addiction_message::InstallAddictionMessageFeature()) {
			MLOG("Error: Could not install Addiction Message.");
		}

		if (!sef::pool_sound_selection::InstallPoolSoundSelectionFeature()) {
			MLOG("Error: Could not install Pool Sound Selection.");
		}

		if (!sef::cache_size_tracking::InstallCacheSizeTrackingFeature()) {
			MLOG("Error: Could not install Cache Size Tracking.");
		}

		// Cached Sound Buffers wraps hooks of Pool Sound Selection, so a sound is checked after all changes to audio cache.
		if (!sef::cached_sound_buffers::InstallCachedSoundBuffersFeature()) {
			MLOG("Error: Could not install Cached Sound Buffers.");
		}

		static const auto* scriptInterface = static_cast<const NVSEScriptInterface*>(nvse->QueryInterface(kInterface_Script));

		if (!sef::recipe_menu_icons::InstallRecipeMenuIconsFeature(scriptInterface)) {
			MLOG("Error: Could not install Recipe Menu Icons.");
		}

		const auto* eventInterface = static_cast<const NVSEEventManagerInterface*>(nvse->QueryInterface(kInterface_EventManager));

		if (!sef::teammate_control::InstallTeammateControlFeature(eventInterface)) {
			MLOG("Error: Could not register event of Teammate Control.");
		}

		// Make xNVSE ignore second listener to let all features share one listener.

		auto* messaging = static_cast<NVSEMessagingInterface*>(nvse->QueryInterface(kInterface_Messaging));
		const auto handleMessage = [](NVSEMessagingInterface::Message* message) {
			// If all plugins are loaded, install Radio Keys on top of call replaced by Stewie Tweaks.
			if (message->type == NVSEMessagingInterface::kMessage_PostPostLoad && !sef::radio_control::InstallRadioControlFeature()) {
				MLOG("Error: Could not install Radio Keys.");
			}

			// Script commands and forms are only available once game data is loaded.
			if (message->type == NVSEMessagingInterface::kMessage_DeferredInit && !sef::teammate_control::PrepareRoamingScripts(scriptInterface)) {
				MLOG("Error: Could not compile roaming scripts of Teammate Control.");
			}

			if (message->type == NVSEMessagingInterface::kMessage_DeferredInit && !sef::teammate_control::PrepareAttackingScript(scriptInterface)) {
				MLOG("Error: Could not compile attacking script of Teammate Control.");
			}

			sef::system_keep_awake::HandleMainLoopMessage(message);
			sef::teammate_control::HandleMainLoopMessage(message);
		};

		if (!messaging || !messaging->RegisterListener(nvse->GetPluginHandle(), "NVSE", handleMessage)) {
			MLOG("Error: Could not register for NVSE messages. Radio Keys, System Keep Awake, and Teammate Control stay off.");
		}

		MLOG("Plugin loaded.");

		return true;
	}

}
