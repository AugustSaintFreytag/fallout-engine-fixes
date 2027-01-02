#pragma once

#include <array>
#include <cstdint>

namespace sef::engine {

	// Storage of a game setting object.
	struct GameSetting : std::array<std::uintptr_t, 3> {};

	void RegisterStringGameSetting(GameSetting& setting, const char* name, const char* defaultValue);

}
