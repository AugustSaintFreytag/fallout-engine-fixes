#pragma once

namespace sef::teammate_control {

	void SelectTeammate(void* teammate);

	void ExtendTeammateSelection();

	void* GetSelectedTeammate();

	void ClearSelectedTeammate();

}
