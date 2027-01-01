#include "features/pool_sound_selection/file_selection.h"

#include "config/settings.h"
#include "engine/files.h"
#include "engine/sounds.h"
#include "utils/log.h"
#include "utils/memory.h"

#include <algorithm>
#include <cstring>
#include <mutex>
#include <unordered_map>

namespace sef::pool_sound_selection {

	namespace {

		// Sound pools by directory hash.
		std::unordered_map<std::uint32_t, SoundPool> g_soundPools;

		std::mutex g_soundPoolsMutex;

		// Returns paths of all sound files in directory, each listed once.
		//
		// Thread: Audio
		std::vector<std::string> CollectSoundFilesInDirectory(const char* directoryPath) {
			constexpr std::uint32_t kSoundArchiveType = 8;
			constexpr const char* kSearchPatterns[] = { "*.wav", "*.ogg" };

			std::vector<std::string> filePaths;

			for (const char* searchPattern : kSearchPatterns) {
				const std::string directorySearch = std::string(directoryPath) + searchPattern;

				for (const std::string& listedPath : engine::GetFilesMatchingPattern(directorySearch.c_str(), directoryPath, kSoundArchiveType)) {
					// Normalized paths give the same hashes as paths of sounds the game plays.
					const std::string filePath = engine::NormalizeSoundPath(listedPath.c_str());

					const auto isSamePath = [&filePath](const std::string& otherPath) {
						return _stricmp(otherPath.c_str(), filePath.c_str()) == 0;
					};

					// Each file is listed once, or a file found in two archives would be selected twice as often.
					if (std::none_of(filePaths.begin(), filePaths.end(), isSamePath)) {
						filePaths.push_back(filePath);
					}
				}
			}

			return filePaths;
		}

	}

	// Returns sound pool of directory, creating sound pool on first request.
	//
	// Thread: Audio
	SoundPool& GetSoundPoolFromDirectory(const char* directoryPath) {
		const std::uint32_t directoryHash = engine::HashSoundPath(directoryPath);
		const std::lock_guard lock(g_soundPoolsMutex);

		const auto [entry, isNewPool] = g_soundPools.try_emplace(directoryHash);
		SoundPool& pool = entry->second;

		if (isNewPool) {
			pool.filePaths = CollectSoundFilesInDirectory(directoryPath);

			if (pool.filePaths.empty()) {
				MLOG("Pool Sound Selection: No sound files in '%s'.", directoryPath);
			}
		}

		return pool;
	}

	// Selects sound file from pool and records file as last played.
	// Returns null if pool has no sound files.
	//
	// Thread: Audio
	const std::string* SelectSoundFileFromPool(SoundPool& pool) {
		using RandomFunction = std::uint32_t(__cdecl*)(std::uint32_t numberOfValues);
		constexpr std::uintptr_t kRandomAddress = 0x5A00A0;

		if (pool.filePaths.empty()) {
			return nullptr;
		}

		const bool isRepeatExcluded = config::Get().poolSoundSelection.preventImmediateRepeat && pool.filePaths.size() > 1;

		std::vector<const std::string*> candidates;

		for (const std::string& filePath : pool.filePaths) {
			if (isRepeatExcluded && engine::HashSoundPath(filePath.c_str()) == pool.lastPlayedHash) {
				continue;
			}

			candidates.push_back(&filePath);
		}

		// If every file matches last played hash, a repeat is better than silence.
		if (candidates.empty()) {
			return &pool.filePaths.front();
		}

		const auto getRandomIndex = reinterpret_cast<RandomFunction>(kRandomAddress);
		const auto numberOfCandidates = static_cast<std::uint32_t>(candidates.size());
		const std::string* selectedFilePath = candidates[getRandomIndex(numberOfCandidates)];

		// If selected file is not cached, selection is repeated once. Cached files play without delay,
		// so the second selection favours cached files, while every candidate can still be selected.
		if (!engine::IsSoundInCache(engine::HashSoundPath(selectedFilePath->c_str()))) {
			selectedFilePath = candidates[getRandomIndex(numberOfCandidates)];
		}

		pool.lastPlayedHash = engine::HashSoundPath(selectedFilePath->c_str());

		return selectedFilePath;
	}

	// Preloads other sound files of pool into audio cache, with playback settings of source sound.
	//
	// Thread: Audio
	void PreloadOtherPoolFiles(const SoundPool& pool, void* sourceSound, const std::string& selectedFilePath) {
		constexpr std::uintptr_t kSoundFlagsOffset = 0x8;
		constexpr std::uint32_t kUncachedSoundFlag = 0x10000;

		const int maxNumberOfPreloadedFiles = config::Get().poolSoundSelection.maxNumberOfPreloadedFiles;

		// If preload is off or sound bypasses audio cache, nothing is preloaded.
		if (maxNumberOfPreloadedFiles <= 0 || (mem::Field<std::uint32_t>(sourceSound, kSoundFlagsOffset) & kUncachedSoundFlag)) {
			return;
		}

		const std::size_t numberOfFiles = pool.filePaths.size();
		const auto selectedIndex = static_cast<std::size_t>(&selectedFilePath - pool.filePaths.data());

		for (std::size_t offset = 1; offset < numberOfFiles; ++offset) {
			const std::string& filePath = pool.filePaths[(selectedIndex + offset) % numberOfFiles];
			const std::uint32_t soundHash = engine::HashSoundPath(filePath.c_str());

			// If file is cached already or too large for audio cache, preload is skipped.
			// An oversized file would be read from disk on every playback, only to be rejected again.
			if (pool.oversizedHashes.contains(soundHash) || engine::IsSoundInCache(soundHash)) {
				continue;
			}

			engine::QueueSoundPreload(sourceSound, filePath.c_str());

			// If sound pool is larger than preload limit, one file is preloaded per playback.
			if (numberOfFiles > static_cast<std::size_t>(maxNumberOfPreloadedFiles)) {
				return;
			}
		}
	}

}
