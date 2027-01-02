#pragma once

#include <cstdint>
#include <string>

namespace sef::engine {

	const char* GetSoundFilePath(const char* editorId);

	bool IsSameSoundFile(const char* firstEditorId, const char* secondEditorId);

	bool IsDirectoryPath(const char* path);

	std::uint32_t HashSoundPath(const char* path);

	bool IsSoundInCache(std::uint32_t soundHash);

	bool HasSoundBuffer(void* sound);

	void __fastcall SubtractCountedSoundSize(void* audioManager, void* sound);

	void RemoveSoundFromCache(void* audioManager, void* cacheNode);

	std::string NormalizeSoundPath(const char* path);

	void SetSoundFilePath(void* sound, const char* filePath);

	void QueueSoundPreload(void* sourceSound, const char* filePath);
	
	void PlayInterfaceSound(const char* editorId, float volume);

}
