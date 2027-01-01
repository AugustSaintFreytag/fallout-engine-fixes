#pragma once

#include "nvse/nvse_minimal.h"

namespace sef::teammate_control {

	bool InstallTeammateControlFeature(const NVSEEventManagerInterface* eventInterface);

	void HandleMainLoopMessage(NVSEMessagingInterface::Message* message);

}
