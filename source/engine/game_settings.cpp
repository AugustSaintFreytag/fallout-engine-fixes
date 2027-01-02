#include "engine/game_settings.h"

namespace sef::engine {

	// Registers a string game setting with a default value.
	//
	// Thread: Main
	void RegisterStringGameSetting(GameSetting& setting, const char* name, const char* defaultValue) {
		using ConstructStringSettingFunction = void(__thiscall*)(void* setting, const char* name, const char* value);

		constexpr std::uintptr_t kConstructStringSettingAddress = 0x40C150;
		
		// Game keeps pointers to setting, name, and value, need to stay in memory.
		reinterpret_cast<ConstructStringSettingFunction>(kConstructStringSettingAddress)(&setting, name, defaultValue);
	}

}
