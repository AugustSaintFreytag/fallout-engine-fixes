#pragma once

namespace sef::engine {

	bool WasKeyPressed(int key);

	bool IsKeyHeld(int key);

	bool IsControlPressed(int control);

	bool IsControlHeld(int control);

	void ConsumeKeyPress(int key);

}
