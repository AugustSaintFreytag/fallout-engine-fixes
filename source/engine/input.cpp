#include "engine/input.h"

#include "engine/addresses.h"
#include "utils/memory.h"

#include <cstdint>

namespace sef::engine {

	namespace {

		constexpr int kPressedState = 1;

	}

	// Returns true if keyboard key was pressed this frame. Key 0 returns false.
	//
	// Thread: Main
	bool WasKeyPressed(int key) {
		using GetKeyStateFunction = bool(__thiscall*)(void*, int, int);

		if (key <= 0) {
			return false;
		}

		void* inputGlobals = mem::Global<void*>(kInputGlobalsAddress);

		if (!inputGlobals) {
			return false;
		}

		bool wasPressed = reinterpret_cast<GetKeyStateFunction>(kGetKeyStateAddress)(inputGlobals, key, kPressedState);
		return wasPressed;
	}

	// Returns true if key or button bound to control was pressed this frame.
	//
	// Thread: Main
	bool IsControlPressed(int control) {
		using GetControlStateFunction = bool(__thiscall*)(void* inputGlobals, int control, int state);

		void* inputGlobals = mem::Global<void*>(kInputGlobalsAddress);

		if (!inputGlobals) {
			return false;
		}

		bool isPressed = reinterpret_cast<GetControlStateFunction>(kGetControlStateAddress)(inputGlobals, control, kPressedState);
		return isPressed;
	}

	// Consumes key press by marking key as held since previous frame.
	//
	// Thread: Main
	void ConsumeKeyPress(int key) {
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
