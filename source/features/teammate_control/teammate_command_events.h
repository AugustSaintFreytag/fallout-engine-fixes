#pragma once

#include "features/teammate_control/teammate_commands.h"

struct NVSEEventManagerInterface;

namespace sef::teammate_control {

	bool RegisterDistantCommandEvent(const NVSEEventManagerInterface* eventInterface);

	void DispatchDistantCommandEvent(void* teammate, TeammateCommand command, void* target);

}
