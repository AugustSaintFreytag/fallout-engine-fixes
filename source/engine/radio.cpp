#include "engine/radio.h"

#include "engine/player.h"
#include "utils/memory.h"

#include <algorithm>
#include <cstdint>
#include <cstring>

namespace sef::engine {

	// Returns true if radio is on.
	//
	// Thread: Main
	bool IsRadioOn() {
		constexpr std::uintptr_t kRadioEnabledAddress = 0x11DD434;

		return mem::Global<std::uint8_t>(kRadioEnabledAddress) != 0;
	}

	// Returns current radio station, or null if no radio station is selected.
	//
	// Thread: Main
	void* GetCurrentRadioStation() {
		constexpr std::uintptr_t kCurrentRadioEntryAddress = 0x11DD42C;
		constexpr std::uintptr_t kStationOffset = 0x00;

		void* radioEntry = mem::Global<void*>(kCurrentRadioEntryAddress);

		if (!radioEntry) {
			return nullptr;
		}

		return mem::Field<void*>(radioEntry, kStationOffset);
	}

	// Returns visible nearby radio stations, sorted by name.
	//
	// Thread: Main
	std::vector<void*> GetSortedNearbyRadioStations() {
		using GetNearbyStationsFunction = void(__cdecl*)(void* player, void* stationList, void* unused);
		using ShouldHideStationFunction = bool(__cdecl*)(void* station);
		using HeapFreeFunction = void*(__thiscall*)(void* heap, void* block);

		constexpr std::uintptr_t kGetNearbyStationsAddress = 0x4FF1A0;
		constexpr std::uintptr_t kShouldHideStationAddress = 0x79BE30;
		constexpr std::uintptr_t kGameHeapAddress = 0x11F6238;
		constexpr std::uintptr_t kHeapFreeAddress = 0xAA4060;

		constexpr std::uintptr_t kListNodeDataOffset = 0x00;
		constexpr std::uintptr_t kListNodeNextOffset = 0x04;

		// Station is either talking activator form or reference to talking activator form.
		constexpr std::uint8_t kTalkingActivatorFormType = 0x16;
		constexpr std::uintptr_t kFormTypeOffset = 0x04;
		constexpr std::uintptr_t kReferenceBaseFormOffset = 0x20;
		constexpr std::uintptr_t kFormNameOffset = 0x34;

		std::vector<void*> stations;
		void* player = GetPlayer();

		if (!player) {
			return stations;
		}

		// First node of station list is local, following nodes are allocated on game heap.
		struct {
			void* data;
			void* next;
		} stationList = {};

		reinterpret_cast<GetNearbyStationsFunction>(kGetNearbyStationsAddress)(player, &stationList, nullptr);

		void* firstNode = &stationList;

		for (void* node = firstNode; node; node = mem::Field<void*>(node, kListNodeNextOffset)) {
			void* station = mem::Field<void*>(node, kListNodeDataOffset);

			if (station && !reinterpret_cast<ShouldHideStationFunction>(kShouldHideStationAddress)(station)) {
				stations.push_back(station);
			}
		}

		void* nodeToFree = stationList.next;

		while (nodeToFree) {
			void* followingNode = mem::Field<void*>(nodeToFree, kListNodeNextOffset);

			reinterpret_cast<HeapFreeFunction>(kHeapFreeAddress)(reinterpret_cast<void*>(kGameHeapAddress), nodeToFree);
			nodeToFree = followingNode;
		}

		auto getStationName = [&](void* station) -> const char* {
			void* form = station;

			if (mem::Field<std::uint8_t>(station, kFormTypeOffset) != kTalkingActivatorFormType) {
				form = mem::Field<void*>(station, kReferenceBaseFormOffset);
			}

			if (!form) {
				return "";
			}

			const char* name = mem::Field<const char*>(form, kFormNameOffset);

			if (!name) {
				return "";
			}

			return name;
		};

		std::stable_sort(stations.begin(), stations.end(), [&](void* firstStation, void* secondStation) {
			return std::strcmp(getStationName(firstStation), getStationName(secondStation)) < 0;
		});

		return stations;
	}

	// Turns radio on or off.
	//
	// Thread: Main
	void SetRadioOn(bool isOn) {
		using SetRadioOnFunction = void(__cdecl*)(bool);
		constexpr std::uintptr_t kSetRadioOnAddress = 0x8324E0;

		reinterpret_cast<SetRadioOnFunction>(kSetRadioOnAddress)(isOn);
	}

	// Turns radio on and sets radio station.
	//
	// Thread: Main
	void SetRadioStation(void* station) {
		using SetStationFunction = void(__cdecl*)(void* station, bool isOn);
		constexpr std::uintptr_t kSetStationAddress = 0x832240;

		// If radio is on, turn radio off first to stop playing dialogue line.
		if (IsRadioOn()) {
			SetRadioOn(false);
		}

		SetRadioOn(true);
		
		reinterpret_cast<SetStationFunction>(kSetStationAddress)(station, true);
	}

}
