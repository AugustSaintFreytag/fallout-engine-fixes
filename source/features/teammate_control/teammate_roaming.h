#pragma once

struct NVSEScriptInterface;

namespace sef::teammate_control {

	bool InstallRoamingHook();

	bool PrepareRoamingScripts(const NVSEScriptInterface* scriptInterface);

	bool IsTeammateRoaming(void* teammate);

	bool StartTeammateRoaming(void* teammate);

	void StopTeammateRoaming(void* teammate);

	void UpdateRoamingTeammates(bool isGameLoading);

}
