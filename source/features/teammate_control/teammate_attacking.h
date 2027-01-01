#pragma once

struct NVSEScriptInterface;

namespace sef::teammate_control {

	bool InstallAttackingHook();

	bool PrepareAttackingScript(const NVSEScriptInterface* scriptInterface);

	bool IsTeammateAttacking(void* teammate);

	bool StartTeammateAttacking(void* teammate, void* target);

	void StopTeammateAttacking(void* teammate);

	void UpdateAttackingTeammates(bool isGameLoading);

}
