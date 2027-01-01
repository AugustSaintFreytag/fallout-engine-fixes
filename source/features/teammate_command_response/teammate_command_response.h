#pragma once

namespace sef::teammate_command_response {

	bool InstallTeammateCommandResponseFeature();

	void RunCommandTopic(void* teammate, const char* topicEditorId);

}
