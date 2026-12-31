#include "engine/forms.h"

#include "engine/addresses.h"
#include "engine/types.h"

namespace sef::engine {

	// Finds form with form id. Returns null if not found.
	//
	// Thread: Main
	void* FindFormById(std::uint32_t formId) {
		void* form = reinterpret_cast<FindFormByIdFunction>(kFindFormByIdAddress)(formId);
		
		return form;
	}

}
