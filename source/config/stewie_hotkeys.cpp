#include "config/stewie_hotkeys.h"

#include <Windows.h>

#include <algorithm>
#include <vector>

namespace sef::config {

	constexpr const char* kStewieConfigName = "nvse_stewie_tweaks.ini";
	constexpr const char* kOverlayFolder = "Tweaks\\INIs\\";
	constexpr const char* kHotkeySection = "Hotkeys";

	// Reads Stewie Tweaks hotkey from main config and overlay configs. 0 = no hotkey.
	//
	// Thread: Main
	int ReadStewieHotkey(const std::string& pluginsDirectory, const char* keyName) {
		const std::string stewieConfigPath = pluginsDirectory + kStewieConfigName;
		int hotkey = GetPrivateProfileIntA(kHotkeySection, keyName, 0, stewieConfigPath.c_str());

		// If overlay configs are switched off, main config hotkey is final.
		if (GetPrivateProfileIntA("INI", "bMultiINISupport", 1, stewieConfigPath.c_str()) == 0) {
			return hotkey;
		}

		std::vector<std::string> overlayNames;
		WIN32_FIND_DATAA foundFile;
		
		const auto overlayFolderPath = pluginsDirectory + kOverlayFolder;
		HANDLE findHandle = FindFirstFileA((overlayFolderPath + "*.ini").c_str(), &foundFile);

		if (findHandle != INVALID_HANDLE_VALUE) {
			do {
				if (!(foundFile.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
					overlayNames.push_back(foundFile.cFileName);
				}
			} while (FindNextFileA(findHandle, &foundFile));

			FindClose(findHandle);
		}

		std::sort(overlayNames.begin(), overlayNames.end(), [](const std::string& first, const std::string& second) {
			return _stricmp(first.c_str(), second.c_str()) < 0;
		});

		// Overlay configs apply in name order, so last overlay config with hotkey wins.
		for (const auto& overlayName : overlayNames) {
			const auto fileName = overlayFolderPath + overlayName;
			hotkey = GetPrivateProfileIntA(kHotkeySection, keyName, hotkey, fileName.c_str());
		}

		return hotkey;
	}

}
