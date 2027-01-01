#pragma once

#include <cstdint>
#include <string>
#include <unordered_set>
#include <vector>

namespace sef::pool_sound_selection {

	// Sound pool of one directory, holding sound files a pool sound can play.
	struct SoundPool {
		std::vector<std::string> filePaths;

		// Hashes of sound files too large for audio cache.
		std::unordered_set<std::uint32_t> oversizedHashes;

		// Hash of last selected sound file, 0 before first selection.
		std::uint32_t lastPlayedHash = 0;
	};

	SoundPool& GetSoundPoolFromDirectory(const char* directoryPath);

	const std::string* SelectSoundFileFromPool(SoundPool& pool);

	void PreloadOtherPoolFiles(const SoundPool& pool, void* sourceSound, const std::string& selectedFilePath);

}
