#include "features/pool_sound_selection/pool_sound_selection.h"

#include "config/settings.h"
#include "engine/sounds.h"
#include "features/pool_sound_selection/file_selection.h"
#include "utils/log.h"
#include "utils/memory.h"

#include <cstdint>
#include <string>

namespace sef::pool_sound_selection {

	namespace {

		// Original function adding a sound to audio cache.
		std::uintptr_t g_addToCache = 0;

		// Original function resolving file name of a sound.
		std::uintptr_t g_loadFromFilename = 0;

		// Original function looking up a sound in game audio cache.
		std::uintptr_t g_getFromCache = 0;

		// Remember a file out of a pool sound as oversized if sound is too large for audio cache.
		// Cache size depends on game config setting, space is limited on a 32bit runtime.
		//
		// Thread: Audio
		void RememberOversizedSoundFile(void* sound) {
			constexpr std::uintptr_t kSoundFilePathOffset = 0x36;
			constexpr std::uintptr_t kSoundHashOffset = 0x144;
			constexpr std::uintptr_t kDirectoryHashOffset = 0x148;
			constexpr std::uintptr_t kSoundSizeOffset = 0x14C;
			constexpr std::uintptr_t kMaxCachedSoundSizeAddress = 0x11F6ED8; // Value of `iMaxSizeForCachedSound`, in KB.

			const std::uint32_t directoryHash = mem::Field<std::uint32_t>(sound, kDirectoryHashOffset);
			const std::uint32_t maxCachedSoundSize = mem::Global<std::uint32_t>(kMaxCachedSoundSizeAddress) * 1024;

			// If sound is no pool sound or fits into audio cache, bail.
			if (!directoryHash || mem::Field<std::uint32_t>(sound, kSoundSizeOffset) <= maxCachedSoundSize) {
				return;
			}

			const std::string soundFilePath = &mem::Field<char>(sound, kSoundFilePathOffset);
			const std::size_t lastSlash = soundFilePath.find_last_of("\\/");

			if (lastSlash == std::string::npos) {
				return;
			}

			const std::string directoryPath = soundFilePath.substr(0, lastSlash + 1);

			// If file exists outside directory of pool sound, game will use fallback, bail.
			if (engine::HashSoundPath(directoryPath.c_str()) != directoryHash) {
				return;
			}

			GetSoundPoolFromDirectory(directoryPath.c_str()).oversizedHashes.insert(mem::Field<std::uint32_t>(sound, kSoundHashOffset));
		}

		// Adds the given sound to the audio cache if valid.
		//
		// Thread: Audio
		void __fastcall AddToCacheIfFileResolved(void* audioManager, void* /*unusedEdx*/, void* sound) {
			using AddToCacheFunction = void(__thiscall*)(void* audioManager, void* sound);
			constexpr std::uintptr_t kSoundFilePathOffset = 0x36;

			if (sound) {
				const char* filePath = &mem::Field<char>(sound, kSoundFilePathOffset);

				// If no sound file was found, file path still names the directory. Such a sound stays out of
				// audio cache, because the cached sound would later stand in for every pool sound.
				if (config::Get().poolSoundSelection.skipCachingMissingSounds && engine::IsDirectoryPath(filePath)) {
					// Sound pool is requested only to have the empty directory logged once.
					GetSoundPoolFromDirectory(filePath);
					return;
				}

				RememberOversizedSoundFile(sound);
			}

			reinterpret_cast<AddToCacheFunction>(g_addToCache)(audioManager, sound);
		}

		// Loads the given sound from pool of alternates.
		// Returns true if sound path can be resolved and used.
		//
		// Thread: Audio
		bool __fastcall LoadSelectedPoolFile(void* sound, void* /*unusedEdx*/, std::uint32_t allowDiskAccess) {
			using LoadFromFilenameFunction = bool(__thiscall*)(void* sound, std::uint32_t allowDiskAccess);
			constexpr std::uintptr_t kSoundFilePathOffset = 0x36;

			const bool isResolved = reinterpret_cast<LoadFromFilenameFunction>(g_loadFromFilename)(sound, allowDiskAccess);
			const char* filePath = &mem::Field<char>(sound, kSoundFilePathOffset);

			// If sound is no pool sound, there is nothing to select.
			if (!engine::IsDirectoryPath(filePath)) {
				return isResolved;
			}

			SoundPool& pool = GetSoundPoolFromDirectory(filePath);
			const std::string* selectedFilePath = SelectSoundFileFromPool(pool);

			// If directory holds no sound files, sound stays without a file.
			if (!selectedFilePath) {
				return isResolved;
			}

			engine::SetSoundFilePath(sound, selectedFilePath->c_str());
			PreloadOtherPoolFiles(pool, sound, *selectedFilePath);

			return true;
		}

		// Returns cached copy of sound, or null if sound does not exist in cache.
		//
		// Thread: Audio
		void* __fastcall GetSelectedFileFromCache(void* audioManager, void* /*unusedEdx*/, std::uint32_t soundHash, std::uint32_t directoryHash, std::uint32_t typeFlags) {
			using GetFromCacheFunction = void*(__thiscall*)(void* audioManager, std::uint32_t soundHash, std::uint32_t directoryHash, std::uint32_t typeFlags);

			// If both sound and directory hash exist, void directory has to prefer sound identity instead.
			if (soundHash && directoryHash) {
				directoryHash = 0;
			}

			return reinterpret_cast<GetFromCacheFunction>(g_getFromCache)(audioManager, soundHash, directoryHash, typeFlags);
		}

		// Installs hooks on calls adding sounds to game audio cache.
		//
		// Thread: Main
		bool InstallCacheHooks() {
			constexpr std::uintptr_t kAddToCacheCallAddresses[] = { 0xAD9D2F, 0xADDFE2, 0xAE4C8F, 0xAE6CE4 };

			for (const std::uintptr_t callAddress : kAddToCacheCallAddresses) {
				g_addToCache = mem::RedirectCall(callAddress, reinterpret_cast<void*>(&AddToCacheIfFileResolved));

				if (!g_addToCache) {
					MLOG("Pool Sound Selection: Failed, could not find cache call.");
					return false;
				}
			}

			return true;
		}

		// Installs hooks to select sound files for playback.
		//
		// Thread: Main
		bool InstallPlaybackHooks() {
			constexpr std::uintptr_t kLoadFromFilenameCallAddress = 0xADF230;
			constexpr std::uintptr_t kGetFromCacheCallAddress = 0xADF2A8;

			g_getFromCache = mem::RedirectCall(kGetFromCacheCallAddress, reinterpret_cast<void*>(&GetSelectedFileFromCache));
			g_loadFromFilename = mem::RedirectCall(kLoadFromFilenameCallAddress, reinterpret_cast<void*>(&LoadSelectedPoolFile));

			if (!g_getFromCache || !g_loadFromFilename) {
				MLOG("Pool Sound Selection: Failed, could not find playback calls.");
				return false;
			}

			return true;
		}

	}

	// Installs hooks to manage selection and caching of pool sounds.
	//
	// Thread: Main
	bool InstallPoolSoundSelectionFeature() {
		const auto& settings = config::Get().poolSoundSelection;
		const bool isSelectionEnabled = settings.preventImmediateRepeat || settings.maxNumberOfPreloadedFiles > 0;

		// Cache hooks notice files too large for audio cache, also cover preloading.
		const bool isCacheWatched = settings.skipCachingMissingSounds || settings.maxNumberOfPreloadedFiles > 0;

		if (!settings.skipCachingMissingSounds && !isSelectionEnabled) {
			MLOG("Pool Sound Selection: Disabled.");
			return true;
		}

		if (isCacheWatched && !InstallCacheHooks()) {
			return false;
		}

		if (isSelectionEnabled && !InstallPlaybackHooks()) {
			return false;
		}

		MLOG("Pool Sound Selection: Hooks installed.");
		return true;
	}

}
