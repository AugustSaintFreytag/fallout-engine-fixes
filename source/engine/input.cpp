#include "engine/input.h"

#include "engine/addresses.h"
#include "engine/types.h"
#include "utils/memory.h"

#include <cstdint>

namespace sef::engine {

	namespace {

		constexpr int kHeldState = 0;
		constexpr int kPressedState = 1;

	}

	// Returns true if keyboard key was pressed this frame. Key 0 returns false.
	//
	// Thread: Main
	bool WasKeyPressed(int key) {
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

	// Returns true if keyboard key is held. Key 0 returns false.
	//
	// Thread: Main
	bool IsKeyHeld(int key) {
		if (key <= 0) {
			return false;
		}

		void* inputGlobals = mem::Global<void*>(kInputGlobalsAddress);

		if (!inputGlobals) {
			return false;
		}

		bool isHeld = reinterpret_cast<GetKeyStateFunction>(kGetKeyStateAddress)(inputGlobals, key, kHeldState);
		return isHeld;
	}

	// Returns true if key or button bound to control was pressed this frame.
	//
	// Thread: Main
	bool IsControlPressed(int control) {
		void* inputGlobals = mem::Global<void*>(kInputGlobalsAddress);

		if (!inputGlobals) {
			return false;
		}

		bool isPressed = reinterpret_cast<GetControlStateFunction>(kGetControlStateAddress)(inputGlobals, control, kPressedState);
		return isPressed;
	}

	// Returns true if key or button bound to control is held.
	//
	// Thread: Main
	bool IsControlHeld(int control) {
		void* inputGlobals = mem::Global<void*>(kInputGlobalsAddress);

		if (!inputGlobals) {
			return false;
		}

		bool isHeld = reinterpret_cast<GetControlStateFunction>(kGetControlStateAddress)(inputGlobals, control, kHeldState);
		return isHeld;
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
