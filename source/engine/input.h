#pragma once

namespace sef::engine {

	bool WasKeyPressed(int key);

	bool IsControlPressed(int control);

	void ConsumeKeyPress(int key);

}
