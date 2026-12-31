#include "features/teammate_control/teammate_command_events.h"

#include "nvse/nvse_minimal.h"

#include <cstdint>
#include <iterator>

namespace sef::teammate_control {

	namespace {

		constexpr const char* kDistantCommandEventName = "SaintsEngineFixes:OnTeammateDistantCommand";

		// Parameter types of distant command event, for teammate, command, and target.
		//
		// Thread: Main
		std::uint8_t g_distantCommandParameterTypes[] = {
			NVSEEventManagerInterface::eParamType_AnyForm,
			NVSEEventManagerInterface::eParamType_Int,
			NVSEEventManagerInterface::eParamType_AnyForm,
		};

		// Thread: Main
		const NVSEEventManagerInterface* g_eventInterface = nullptr;

	}

	// Registers the distant command event for scripts. 
	//
	// Thread: Main
	bool RegisterDistantCommandEvent(const NVSEEventManagerInterface* eventInterface) {
		if (!eventInterface) {
			return false;
		}

		const auto numberOfParameters = static_cast<std::uint8_t>(std::size(g_distantCommandParameterTypes));

		if (!eventInterface->RegisterEvent(kDistantCommandEventName, numberOfParameters, g_distantCommandParameterTypes, NVSEEventManagerInterface::kFlags_None)) {
			return false;
		}

		g_eventInterface = eventInterface;
		return true;
	}

	// Dispatches the distant command event with teammate, command, and optional target.
	//
	// Thread: Main
	void DispatchDistantCommandEvent(void* teammate, TeammateCommand command, void* target) {
		if (!g_eventInterface) {
			return;
		}

		g_eventInterface->DispatchEvent(kDistantCommandEventName, nullptr, teammate, static_cast<int>(command), target);
	}

}
