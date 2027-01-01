#include "engine/player.h"

#include "engine/addresses.h"
#include "engine/input.h"
#include "engine/types.h"
#include "utils/memory.h"

#include <cstdint>

namespace sef::engine {

	// Returns player reference or null if no player exists.
	//
	// Thread: Main
	void* GetPlayer() {
		return mem::Global<void*>(kPlayerAddress);
	}

	// Returns true if player is aiming down sights, with or without a weapon.
	//
	// Thread: Main
	bool IsAimingDownSights() {
		constexpr int kAimControl = 6;

		void* player = GetPlayer();

		if (!player) {
			return false;
		}

		// Engine only tracks iron sights for drawn guns. Without a gun, aim control has to be held.
		return IsControlHeld(kAimControl) || reinterpret_cast<GetIronSightsFunction>(kGetIronSightsAddress)(player);
	}

}
