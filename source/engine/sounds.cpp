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

}
