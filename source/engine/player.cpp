#include "engine/player.h"

#include "engine/addresses.h"
#include "utils/memory.h"

#include <cstdint>

namespace sef::engine {

	// Returns player reference or null if no player exists.
	//
	// Thread: Main
	void* GetPlayer() {
		return mem::Global<void*>(kPlayerAddress);
	}

}
