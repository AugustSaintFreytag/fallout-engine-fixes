#include "engine/forms.h"

#include "engine/addresses.h"

namespace sef::engine {

	// Finds form with form id. Returns null if not found.
	//
	// Thread: Main
	void* FindFormById(std::uint32_t formId) {
		using FindFormByIdFunction = void*(__cdecl*)(std::uint32_t formId);
		void* form = reinterpret_cast<FindFormByIdFunction>(kFindFormByIdAddress)(formId);
		
		return form;
	}

}
