#include "engine/player.h"

#include "utils/memory.h"

#include <cstdint>

namespace sef::engine {

	// Returns player reference or null if no player exists.
	//
	// Thread: Main
	void* GetPlayer() {
		constexpr std::uintptr_t kPlayerAddress = 0x11DEA3C;
		return mem::Global<void*>(kPlayerAddress);
	}

}
