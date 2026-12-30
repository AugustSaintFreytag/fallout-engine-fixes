#pragma once

namespace sef::engine {

	const char* GetSoundFilePath(const char* editorId);

	bool IsSameSoundFile(const char* firstEditorId, const char* secondEditorId);

}
