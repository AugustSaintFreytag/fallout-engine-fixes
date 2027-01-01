#pragma once

#include <cstdint>

namespace sef::engine {

	void* FindFormById(std::uint32_t formId);

	bool IsCreature(void* reference);

}
