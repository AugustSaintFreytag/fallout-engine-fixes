#include "engine/files.h"

#include "utils/memory.h"

namespace sef::engine {

	// Returns paths of loose files and archive files matching search pattern.
	//
	// Thread: Any
	std::vector<std::string> GetFilesMatchingPattern(const char* searchPattern, const char* basePath, std::uint32_t archiveType) {
		using BuildFileListFunction = void*(__cdecl*)(const char* searchPattern, const char* basePath, std::uint32_t archiveType, void* fileList);
		using FreeFunction = void(__cdecl*)(void* memory);
		using ClearListFunction = void(__thiscall*)(void* fileList);
		using DeleteListFunction = void*(__thiscall*)(void* fileList, std::uint32_t shouldFree);

		constexpr std::uintptr_t kBuildFileListAddress = 0xAFE420;
		constexpr std::uintptr_t kFreeAddress = 0x401030;
		constexpr std::uintptr_t kClearListAddress = 0x470470;
		constexpr std::uintptr_t kDeleteListAddress = 0x4702F0;
		constexpr std::uintptr_t kNodeFilePathOffset = 0x0;
		constexpr std::uintptr_t kNodeNextOffset = 0x4;

		std::vector<std::string> filePaths;
		void* fileList = reinterpret_cast<BuildFileListFunction>(kBuildFileListAddress)(searchPattern, basePath, archiveType, nullptr);

		// If no file matches search pattern, the game builds no file list.
		if (!fileList) {
			return filePaths;
		}

		for (void* node = fileList; node; node = mem::Field<void*>(node, kNodeNextOffset)) {
			char* listedPath = mem::Field<char*>(node, kNodeFilePathOffset);

			if (!listedPath) {
				continue;
			}

			filePaths.emplace_back(listedPath);

			// Every listed path is a separate allocation of the game.
			reinterpret_cast<FreeFunction>(kFreeAddress)(listedPath);
		}

		reinterpret_cast<ClearListFunction>(kClearListAddress)(fileList);
		reinterpret_cast<DeleteListFunction>(kDeleteListAddress)(fileList, 1);

		return filePaths;
	}

}
