#include "engine/input.h"

#include "utils/memory.h"

#include <cstdint>

namespace sef::engine {

	namespace {
		constexpr std::uintptr_t kInputGlobalsAddress = 0x11F35CC;
	}

	// Returns true if keyboard key was pressed this frame. Key 0 returns false.
	//
	// Thread: Main
	bool WasKeyPressed(int key) {
		using GetKeyStateFunction = bool(__thiscall*)(void*, int, int);
		constexpr std::uintptr_t kGetKeyStateAddress = 0xA24180;
		constexpr int kPressedState = 1;

		if (key <= 0) {
			return false;
		}

		void* inputGlobals = mem::Global<void*>(kInputGlobalsAddress);

		if (!inputGlobals) {
			return false;
		}

		return reinterpret_cast<GetKeyStateFunction>(kGetKeyStateAddress)(inputGlobals, key, kPressedState);
	}

	// Consumes key press by marking key as held since previous frame.
	//
	// Thread: Main
	void ConsumeKeyPress(int key) {
		constexpr std::uintptr_t kPreviousKeyboardStateOffset = 0x19F8;
		constexpr std::uint8_t kKeyDownBit = 0x80;

		if (key <= 0 || key > 255) {
			return;
		}

		void* inputGlobals = mem::Global<void*>(kInputGlobalsAddress);

		if (!inputGlobals) {
			return;
		}

		mem::Field<std::uint8_t>(inputGlobals, kPreviousKeyboardStateOffset + key) |= kKeyDownBit;
	}

}
