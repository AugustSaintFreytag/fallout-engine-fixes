#include "features/system_keep_awake/system_keep_awake.h"

#include "config/settings.h"
#include "utils/log.h"

#include <Windows.h>

namespace sef::system_keep_awake {

	namespace {

		constexpr ULONGLONG kIdleResetIntervalMs = 30000;

		// Flags to reset Windows idle timers once.
		constexpr EXECUTION_STATE kIdleResetFlags = ES_SYSTEM_REQUIRED | ES_DISPLAY_REQUIRED;

	}

	// Installs System Keep Awake with first idle timer reset. 
	// Returns false if Windows rejected idle timer reset.
	//
	// Thread: Main
	bool InstallSystemKeepAwakeFeature() {
		if (!config::Get().power.keepSystemAwake) {
			MLOG("System Keep Awake: Disabled.");

			return true;
		}

		// If continuous flag is not set, system power saving will resume.
		if (!SetThreadExecutionState(kIdleResetFlags)) {
			MLOG("System Keep Awake: Failed.");
			return false;
		}

		MLOG("System Keep Awake: Installed, interval %llu ms", kIdleResetIntervalMs);

		return true;
	}

	// Handles main loop message by resetting Windows idle timers at fixed interval.
	//
	// Thread: Main
	void HandleMainLoopMessage(NVSEMessagingInterface::Message* message) {
		static ULONGLONG previousResetTime = 0;

		if (message->type != NVSEMessagingInterface::kMessage_MainGameLoop || !config::Get().power.keepSystemAwake) {
			return;
		}

		const ULONGLONG currentTime = GetTickCount64();

		if (currentTime - previousResetTime < kIdleResetIntervalMs) {
			return;
		}

		previousResetTime = currentTime;
		SetThreadExecutionState(kIdleResetFlags);
	}

}
