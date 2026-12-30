#pragma once

#include "nvse/nvse_minimal.h"

namespace sef::system_keep_awake {

	bool InstallSystemKeepAwakeFeature();

	void HandleMainLoopMessage(NVSEMessagingInterface::Message* message);

}
