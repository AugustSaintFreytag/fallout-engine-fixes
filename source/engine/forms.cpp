#include "engine/forms.h"

#include "engine/addresses.h"
#include "engine/types.h"
#include "utils/memory.h"

#include <cstdint>

namespace sef::engine {

	// Finds form with form id. Returns null if not found.
	//
	// Thread: Main
	void* FindFormById(std::uint32_t formId) {
		void* form = reinterpret_cast<FindFormByIdFunction>(kFindFormByIdAddress)(formId);
		return form;
	}

	// Returns true if the given reference is a creature.
	//
	// Thread: Main
	bool IsCreature(void* reference) {
		constexpr std::uint8_t kPlacedCreatureType = 0x3C;
		const bool isCreature = mem::Field<std::uint8_t>(reference, kFormTypeOffset) == kPlacedCreatureType;
		
		return isCreature;
	}

}
