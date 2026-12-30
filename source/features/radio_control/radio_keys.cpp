#include "features/radio_control/radio_keys.h"

#include "config/settings.h"
#include "engine/input.h"
#include "engine/radio.h"
#include "utils/log.h"
#include "utils/memory.h"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace sef::radio_control {

	namespace {

		// Previous target of player update call.
		//
		// Thread: Main
		std::uintptr_t g_previousPlayerUpdateCall = 0;

		// Last radio station that was on, null before first radio station.
		//
		// Thread: Main
		void* g_lastRadioStation = nullptr;

		// Turns the Pip-Boy radio off. Returns false if radio was off already.
		//
		// Thread: Main
		bool TurnRadioOff() {
			if (!engine::IsRadioOn()) {
				return false;
			}

			engine::SetRadioOn(false);
			return true;
		}

		// Cycles through available Pip-Boy radio station in the given direction.
		// Returns false if radio station selection did not change.
		//
		// Thread: Main
		bool CycleRadioStations(int direction) {
			const std::vector<void*> stations = engine::GetSortedNearbyRadioStations();
			const int numberOfStations = static_cast<int>(stations.size());
			int numberOfSlots = numberOfStations;

			// If Off is part of cycle, add one slot after last station.
			const bool includesOff = config::Get().radio.radioCycleIncludesOff;

			if (includesOff) {
				numberOfSlots++;
			}

			if (numberOfSlots == 0) {
				return false;
			}

			// If radio is off without Off slot, or station is out of range, cycle from slot before first slot.
			int currentSlot = -1;

			if (!engine::IsRadioOn()) {
				if (includesOff) {
					currentSlot = numberOfStations;
				}
			}
			else {
				const auto currentStation = std::find(stations.begin(), stations.end(), engine::GetCurrentRadioStation());

				if (currentStation != stations.end()) {
					currentSlot = static_cast<int>(currentStation - stations.begin());
				}
			}

			int targetSlot = currentSlot + direction;

			if (targetSlot >= numberOfSlots) {
				targetSlot = 0;
			}
			else if (targetSlot < 0) {
				targetSlot = numberOfSlots - 1;
			}

			if (targetSlot == numberOfStations) {
				return TurnRadioOff();
			}

			// Set the selected station.
			engine::SetRadioStation(stations[targetSlot]);

			return true;
		}

		// Toggles the Pip-Boy radio off, or back on to the last radio station.
		// Returns false if radio did not change.
		//
		// Thread: Main
		bool ToggleRadio() {
			if (engine::IsRadioOn()) {
				return TurnRadioOff();
			}

			const std::vector<void*> stations = engine::GetSortedNearbyRadioStations();

			if (stations.empty()) {
				return false;
			}

			// If last radio station is out of range or unknown, turn on first radio station.
			if (std::find(stations.begin(), stations.end(), g_lastRadioStation) == stations.end()) {
				engine::SetRadioStation(stations.front());
				return true;
			}

			engine::SetRadioStation(g_lastRadioStation);

			return true;
		}

		// Handles radio hotkeys.
		//
		// Thread: Main
		void HandleRadioKeys() {
			using CreateSoundFunction = void(__thiscall*)(void* audio, void* sound, const char* soundName, std::uint32_t flags);
			using PlaySoundFunction = void(__thiscall*)(void* sound, std::uint32_t unused);

			constexpr std::uintptr_t kInterfaceManagerAddress = 0x11D8A80;
			constexpr std::uintptr_t kCurrentModeOffset = 0x0C;
			constexpr std::uint32_t kGameMode = 1;

			constexpr std::uintptr_t kAudioAddress = 0x11F6D98;
			constexpr std::uintptr_t kCreateSoundAddress = 0xAD7550;
			constexpr std::uintptr_t kPlaySoundAddress = 0xAD8830;
			constexpr std::uint32_t kSystemSound2DFlags = 0x100 | 0x20 | 0x1;
			constexpr const char* kStepSoundEditorId = "UIMenuPrevNext";

			void* interfaceManager = mem::Global<void*>(kInterfaceManagerAddress);

			if (!interfaceManager) {
				return;
			}

			// If radio is on, note current station for later switching.
			if (engine::IsRadioOn()) {
				if (void* currentStation = engine::GetCurrentRadioStation()) {
					g_lastRadioStation = currentStation;
				}
			}

			const config::RadioSettings& settings = config::Get().radio;
			const bool wasNextPressed = engine::WasKeyPressed(settings.nextRadioStationKey);
			const bool wasPreviousPressed = engine::WasKeyPressed(settings.previousRadioStationKey);

			// If station hotkey was pressed, consume key press in any mode to keep Stewie Tweaks from handling same hotkey.
			if (wasNextPressed) {
				engine::ConsumeKeyPress(settings.nextRadioStationKey);
			}

			if (wasPreviousPressed) {
				engine::ConsumeKeyPress(settings.previousRadioStationKey);
			}

			if (mem::Field<std::uint32_t>(interfaceManager, kCurrentModeOffset) != kGameMode) {
				return;
			}

			bool hasChanged = false;

			if (wasNextPressed) {
				hasChanged = CycleRadioStations(1);
			}
			else if (wasPreviousPressed) {
				hasChanged = CycleRadioStations(-1);
			}
			else if (engine::WasKeyPressed(settings.radioToggleKey)) {
				hasChanged = ToggleRadio();
			}

			void* audio = mem::Global<void*>(kAudioAddress);

			if (!hasChanged || !audio) {
				return;
			}

			std::uint32_t sound[3] = {};

			reinterpret_cast<CreateSoundFunction>(kCreateSoundAddress)(audio, sound, kStepSoundEditorId, kSystemSound2DFlags);
			reinterpret_cast<PlaySoundFunction>(kPlaySoundAddress)(sound, 0);
		}

		// Handles radio hotkeys before running wrapped player update.
		//
		// Thread: Main
		void __fastcall PlayerUpdateHook(void* player, void* /*unusedEdx*/, float timeDelta) {
			using PlayerUpdateFunction = void(__thiscall*)(void*, float);

			HandleRadioKeys();
			reinterpret_cast<PlayerUpdateFunction>(g_previousPlayerUpdateCall)(player, timeDelta);
		}

	}

	// Installs radio hotkey hook for next station, previous station, and radio toggle.
	// Returns false if radio hotkey hook could not be installed.
	//
	// Thread: Main
	bool InstallRadioControlFeature() {
		constexpr std::uintptr_t kPlayerUpdateCallAddress = 0x940C78;

		const config::RadioSettings& settings = config::Get().radio;
		const bool hasAnyKey = settings.nextRadioStationKey > 0 || settings.previousRadioStationKey > 0 || settings.radioToggleKey > 0;

		if (!hasAnyKey) {
			MLOG("Radio Keys: Disabled.");
			return true;
		}

		g_previousPlayerUpdateCall = mem::RedirectCall(kPlayerUpdateCallAddress, reinterpret_cast<void*>(&PlayerUpdateHook));

		if (!g_previousPlayerUpdateCall) {
			MLOG("Radio Keys: Could not find player update call.");
			return false;
		}

		MLOG("Radio Keys: Hook installed, Wrapped call target %08X, next %d, previous %d, toggle %d, cycle includes off %d", static_cast<unsigned int>(g_previousPlayerUpdateCall), settings.nextRadioStationKey, settings.previousRadioStationKey, settings.radioToggleKey, settings.radioCycleIncludesOff);
		return true;
	}

}
