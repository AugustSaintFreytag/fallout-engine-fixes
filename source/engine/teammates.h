#pragma once

#include "engine/vector.h"

namespace sef::engine {

	// Node of teammate list of player.
	struct TeammateListNode {
		void* teammate;
		TeammateListNode* next;
	};

	TeammateListNode* GetTeammateList();

	bool IsTeammate(void* reference);

	bool CanCommandTeammate(void* teammate);

	bool IsTeammateWaiting(void* teammate);

	bool IsTeammatePassive(void* reference);

	bool SetTeammateWaitPosition(void* teammate, const Vector3& position);

	void RunTeammateTopic(void* teammate, const char* topicEditorId);

}
