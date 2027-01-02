#include "features/cached_sound_buffers/cached_sound_buffers.h"

#include "config/settings.h"
#include "engine/sounds.h"
#include "utils/log.h"
#include "utils/memory.h"

#include <Windows.h>

#include <cstdint>

namespace sef::cached_sound_buffers {

	namespace {

		constexpr std::uintptr_t kCachedSoundListOffset = 0x94;
		constexpr std::uintptr_t kNumberOfCachedSoundsOffset = 0x9C;
		constexpr std::uintptr_t kCacheLockOffset = 0xDC;

		// Original function adding a sound to audio cache.
		std::uintptr_t g_addToCache = 0;

		// Original function looking up a sound in audio cache.
		std::uintptr_t g_getFromCache = 0;

		// Removes all cached sounds without an associated buffer.
		//
		// Thread: Audio
		void RemoveCachedSoundsWithoutBuffer(void* audioManager) {
			constexpr std::uintptr_t kNodeNextOffset = 0x0;
			constexpr std::uintptr_t kNodeSoundOffset = 0x8;
			constexpr std::uintptr_t kSoundFilePathOffset = 0x36;

			static bool hasLoggedRemoval = false;

			auto* cacheLock = &mem::Field<CRITICAL_SECTION>(audioManager, kCacheLockOffset);
			EnterCriticalSection(cacheLock);

			void* cacheNode = mem::Field<void*>(audioManager, kCachedSoundListOffset);

			while (cacheNode) {
				void* nextNode = mem::Field<void*>(cacheNode, kNodeNextOffset);
				void* sound = mem::Field<void*>(cacheNode, kNodeSoundOffset);

				if (!engine::HasSoundBuffer(sound)) {
					if (!hasLoggedRemoval) {
						MLOG("Cached Sound Buffers: Removed sound without buffer '%s'. Audio sources may be depleted.", &mem::Field<char>(sound, kSoundFilePathOffset));
						hasLoggedRemoval = true;
					}

					engine::RemoveSoundFromCache(audioManager, cacheNode);
				}

				cacheNode = nextNode;
			}

			LeaveCriticalSection(cacheLock);
		}

		// Removes oldest cached sounds in excess of maximum number of cached sounds.
		//
		// Thread: Audio
		void RemoveExcessCachedSounds(void* audioManager) {
			constexpr std::uintptr_t kOldestNodeOffset = 0x98;
			constexpr std::uintptr_t kNodePreviousOffset = 0x4;
			constexpr std::uintptr_t kNodeSoundOffset = 0x8;
			constexpr std::uintptr_t kSoundFlagsOffset = 0x8;
			constexpr std::uint32_t kProtectedSoundFlags = 0x20000 | 0x20000000;

			const auto maxNumberOfCachedSounds = static_cast<std::uint32_t>(config::Get().audioCache.maxNumberOfCachedSounds);
			const auto& numberOfCachedSounds = mem::Field<std::uint32_t>(audioManager, kNumberOfCachedSoundsOffset);

			auto* cacheLock = &mem::Field<CRITICAL_SECTION>(audioManager, kCacheLockOffset);
			EnterCriticalSection(cacheLock);

			// The game marks some sounds to stay in cache for longer.
			// Protected sounds are only removed if absolutely necessary to make room.
			for (const bool canRemoveProtectedSounds : { false, true }) {
				void* cacheNode = mem::Field<void*>(audioManager, kOldestNodeOffset);

				while (cacheNode && numberOfCachedSounds > maxNumberOfCachedSounds) {
					void* newerNode = mem::Field<void*>(cacheNode, kNodePreviousOffset);
					void* sound = mem::Field<void*>(cacheNode, kNodeSoundOffset);
					const bool isProtectedSound = (mem::Field<std::uint32_t>(sound, kSoundFlagsOffset) & kProtectedSoundFlags) != 0;

					if (canRemoveProtectedSounds || !isProtectedSound) {
						engine::RemoveSoundFromCache(audioManager, cacheNode);
					}

					cacheNode = newerNode;
				}
			}

			LeaveCriticalSection(cacheLock);
		}

		// Adds the given sound to the audio cache.
		//
		// Thread: Audio
		void __fastcall AddToCacheWithinLimit(void* audioManager, void* /*unusedEdx*/, void* sound) {
			using AddToCacheFunction = void(__thiscall*)(void* audioManager, void* sound);

			const auto& settings = config::Get().audioCache;

			reinterpret_cast<AddToCacheFunction>(g_addToCache)(audioManager, sound);

			// Buffer of a cached sound is only created while sound is added, so buffers can only be checked afterwards.
			if (settings.removeCachedSoundsWithoutBuffer) {
				RemoveCachedSoundsWithoutBuffer(audioManager);
			}

			if (settings.maxNumberOfCachedSounds > 0) {
				RemoveExcessCachedSounds(audioManager);
			}
		}

		// Returns a copy of a cached sound with its buffer.
		// Returns null if sound is not cached and has pending load.
		//
		// Thread: Audio
		void* __fastcall GetFromCacheWithBuffer(void* audioManager, void* /*unusedEdx*/, std::uint32_t soundHash, std::uint32_t directoryHash, std::uint32_t typeFlags) {
			using GetFromCacheFunction = void*(__thiscall*)(void* audioManager, std::uint32_t soundHash, std::uint32_t directoryHash, std::uint32_t typeFlags);

			RemoveCachedSoundsWithoutBuffer(audioManager);

			return reinterpret_cast<GetFromCacheFunction>(g_getFromCache)(audioManager, soundHash, directoryHash, typeFlags);
		}

		// Install hooks on calls to manage sounds and audio cache.
		//
		// Thread: Main
		bool InstallCacheHooks() {
			constexpr std::uintptr_t kAddToCacheCallAddresses[] = { 0xAD9D2F, 0xADDFE2, 0xAE4C8F, 0xAE6CE4 };

			for (const std::uintptr_t callAddress : kAddToCacheCallAddresses) {
				g_addToCache = mem::RedirectCall(callAddress, reinterpret_cast<void*>(&AddToCacheWithinLimit));

				if (!g_addToCache) {
					MLOG("Cached Sound Buffers: Failed, could not find cache call.");
					return false;
				}
			}

			return true;
		}

		// Install hooks on call looking up sounds in audio cache.
		//
		// Thread: Main
		bool InstallPlaybackHooks() {
			constexpr std::uintptr_t kGetFromCacheCallAddress = 0xADF2A8;

			g_getFromCache = mem::RedirectCall(kGetFromCacheCallAddress, reinterpret_cast<void*>(&GetFromCacheWithBuffer));

			if (!g_getFromCache) {
				MLOG("Cached Sound Buffers: Failed, could not find playback call.");
				return false;
			}

			return true;
		}

	}

	// Install hooks to manage cached sounds and associated sound buffers.
	//
	// Thread: Main
	bool InstallCachedSoundBuffersFeature() {
		const auto& settings = config::Get().audioCache;

		if (!settings.removeCachedSoundsWithoutBuffer && settings.maxNumberOfCachedSounds <= 0) {
			MLOG("Cached Sound Buffers: Disabled.");
			return true;
		}

		if (!InstallCacheHooks()) {
			return false;
		}

		if (settings.removeCachedSoundsWithoutBuffer && !InstallPlaybackHooks()) {
			return false;
		}

		MLOG("Cached Sound Buffers: Hooks installed.");
		return true;
	}

}
