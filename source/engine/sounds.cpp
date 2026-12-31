#include "engine/sounds.h"

#include "utils/memory.h"

#include <cstdint>
#include <cstring>

namespace sef::engine {

	// Returns the sound file path of the sound record looked up by the given editor id.
	// Returns null if no sound record was found.
	//
	// Thread: Main
	const char* GetSoundFilePath(const char* editorId) {
		using LookupFunction = void*(__cdecl*)(const char*);
		constexpr std::uintptr_t kLookupByEditorIdAddress = 0x483A00;
		constexpr std::uint8_t kSoundFormType = 0x0D;
		constexpr std::uintptr_t kFormTypeOffset = 0x04;
		constexpr std::uintptr_t kSoundFilePathOffset = 0x34;

		if (!editorId || !*editorId) {
			return nullptr;
		}

		void* form = reinterpret_cast<LookupFunction>(kLookupByEditorIdAddress)(editorId);

		if (!form || mem::Field<std::uint8_t>(form, kFormTypeOffset) != kSoundFormType) {
			return nullptr;
		}

		return mem::Field<const char*>(form, kSoundFilePathOffset);
	}

	// Returns true if two sound records play the same sound file by path.
	//
	// Thread: Main
	bool IsSameSoundFile(const char* firstEditorId, const char* secondEditorId) {
		const char* firstFilePath = GetSoundFilePath(firstEditorId);
		const char* secondFilePath = GetSoundFilePath(secondEditorId);

		// If either sound file path is missing, sound files do not count as same.
		if (!firstFilePath || !secondFilePath || !*firstFilePath) {
			return false;
		}

		return _stricmp(firstFilePath, secondFilePath) == 0;
	}

	// Returns true if sound path ends in slash, naming a directory.
	//
	// Thread: Any
	bool IsDirectoryPath(const char* path) {
		if (!path || !*path) {
			return false;
		}

		const char lastCharacter = path[std::strlen(path) - 1];

		return lastCharacter == '\\' || lastCharacter == '/';
	}

	// Returns hash of sound path, as used by audio cache.
	//
	// Thread: Any
	std::uint32_t HashSoundPath(const char* path) {
		using HashFunction = std::uint32_t(__cdecl*)(const char* path);
		constexpr std::uintptr_t kHashSoundPathAddress = 0xAE9D80;

		return reinterpret_cast<HashFunction>(kHashSoundPathAddress)(path);
	}

	// Returns true if audio cache holds sound with given sound hash.
	//
	// Thread: Audio
	bool IsSoundInCache(std::uint32_t soundHash) {
		using GetAudioManagerFunction = void*(__cdecl*)();
		using IsInCacheFunction = bool(__thiscall*)(void* audioManager, std::uint32_t soundHash, std::uint32_t includeDirectories);

		constexpr std::uintptr_t kGetAudioManagerAddress = 0xAD9060;
		constexpr std::uintptr_t kIsInCacheAddress = 0xADD480;

		void* audioManager = reinterpret_cast<GetAudioManagerFunction>(kGetAudioManagerAddress)();

		return reinterpret_cast<IsInCacheFunction>(kIsInCacheAddress)(audioManager, soundHash, 0);
	}

	// Returns sound path in the form the game stores sound paths.
	//
	// Thread: Any
	std::string NormalizeSoundPath(const char* path) {
		using NormalizePathFunction = void(__thiscall*)(void* audio, char* path);
		constexpr std::uintptr_t kAudioPointerAddress = 0x11F6D98;
		constexpr std::uintptr_t kNormalizePathOffset = 0x18;
		constexpr std::size_t kMaxPathSize = 260;

		void* audio = mem::Global<void*>(kAudioPointerAddress);

		char normalizedPath[kMaxPathSize] = {};
		strncpy_s(normalizedPath, path, _TRUNCATE);
		mem::VirtualFunction<NormalizePathFunction>(audio, kNormalizePathOffset)(audio, normalizedPath);

		return normalizedPath;
	}

	// Sets file path of sound, along with matching sound hash.
	//
	// Thread: Audio
	void SetSoundFilePath(void* sound, const char* filePath) {
		using SetFilenameFunction = bool(__thiscall*)(void* sound, const char* filePath, std::uint32_t allowDiskAccess);
		constexpr std::uintptr_t kSetFilenameAddress = 0xAE9460;

		reinterpret_cast<SetFilenameFunction>(kSetFilenameAddress)(sound, filePath, 0);
	}

	// Queues sound file to be loaded into audio cache, with playback settings of source sound.
	//
	// Thread: Audio
	void QueueSoundPreload(void* sourceSound, const char* filePath) {
		using GetAudioManagerFunction = void*(__cdecl*)();
		using CreateSoundFunction = void*(__thiscall*)(void* audio, const char* filePath);
		using CopySoundFunction = void(__thiscall*)(void* sound, void* sourceSound, std::uint32_t isPlayable);
		using PrecacheFunction = void(__thiscall*)(void* audioManager, void* sound);

		constexpr std::uintptr_t kGetAudioManagerAddress = 0xAD9060;
		constexpr std::uintptr_t kPrecacheAddress = 0xADD960;
		constexpr std::uintptr_t kAudioPointerAddress = 0x11F6D98;
		constexpr std::uintptr_t kCreateSoundOffset = 0x14;
		constexpr std::uintptr_t kCopySoundOffset = 0x2C;
		constexpr std::uintptr_t kSoundFlagsOffset = 0x8;

		void* audio = mem::Global<void*>(kAudioPointerAddress);
		void* preloadSound = mem::VirtualFunction<CreateSoundFunction>(audio, kCreateSoundOffset)(audio, nullptr);

		if (!preloadSound) {
			return;
		}

		// Copying source sound keeps directory hash, linking preloaded file to sound pool.
		mem::Field<std::uint32_t>(preloadSound, kSoundFlagsOffset) = mem::Field<std::uint32_t>(sourceSound, kSoundFlagsOffset);
		mem::VirtualFunction<CopySoundFunction>(preloadSound, kCopySoundOffset)(preloadSound, sourceSound, 1);
		SetSoundFilePath(preloadSound, filePath);

		// Once queued, preload sound is owned and deleted by the game.
		void* audioManager = reinterpret_cast<GetAudioManagerFunction>(kGetAudioManagerAddress)();
		reinterpret_cast<PrecacheFunction>(kPrecacheAddress)(audioManager, preloadSound);
	}
	
	// Plays interface sound by editor id.
	//
	// Thread: Main
	void PlayInterfaceSound(const char* editorId) {
		using CreateSoundFunction = void(__thiscall*)(void* audio, void* sound, const char* editorId, std::uint32_t flags);
		using PlaySoundFunction = void(__thiscall*)(void* sound, std::uint32_t unused);
		constexpr std::uint32_t kSystemSound2DFlags = 0x100 | 0x20 | 0x1;
		constexpr std::uint32_t kNoSoundId = 0xFFFFFFFF;

		std::uint32_t sound[3] = { kNoSoundId, 0, 0 };

		reinterpret_cast<CreateSoundFunction>(kCreateSoundAddress)(reinterpret_cast<void*>(kAudioAddress), sound, editorId, kSystemSound2DFlags);
		reinterpret_cast<PlaySoundFunction>(kPlaySoundAddress)(sound, 0);
	}

}
