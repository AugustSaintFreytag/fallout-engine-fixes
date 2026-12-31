#include "features/stats_menu_sounds/knob_hooks.h"

#include "config/settings.h"
#include "engine/addresses.h"
#include "engine/sounds.h"
#include "engine/tiles.h"
#include "features/stats_menu_sounds/knob_indices.h"
#include "utils/log.h"
#include "utils/memory.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace sef::stats_menu_sounds {

	namespace {

		// Library

		// Creates Stats menu and resets last knob indices.
		//
		// Thread: Main
		void* __cdecl CreateStatsMenuHook() {
			using CreateFunction = void*(__cdecl*)();

			void* menuTile = reinterpret_cast<CreateFunction>(engine::kCreateAddress)();
			ResetLastKnobIndices();

			return menuTile;
		}

		// Moves Status page knob using last knob index of button knob group.
		//
		// Thread: Main
		void __fastcall MoveStatusKnobHook(void* statsMenu, void* /*unusedEdx*/, void* tile, std::uint32_t* /*vanillaLastKnobIndex*/) {
			using MoveKnobFunction = void(__thiscall*)(void*, void*, std::uint32_t*);

			reinterpret_cast<MoveKnobFunction>(engine::kMoveKnobAddress)(statsMenu, tile, GetLastKnobIndexAddress(GetKnobGroup(tile)));
		}

		// Plays tile hover sound unless Pip-Boy knob sound uses same sound file.
		//
		// Thread: Main
		void __fastcall PlayHoverSoundHook(void* tile, void* /*unusedEdx*/, std::uint32_t soundTrait) {
			using PlayTileSoundFunction = void(__thiscall*)(void*, std::uint32_t);
			static bool hasLoggedKnobSoundFile = false;

			if (!hasLoggedKnobSoundFile) {
				const char* knobSoundFilePath = engine::GetSoundFilePath(kKnobSoundEditorId);

				if (!knobSoundFilePath) {
					knobSoundFilePath = "(not found)";
				}

				hasLoggedKnobSoundFile = true;
				MLOG("Knob Sound File: %s", knobSoundFilePath);
			}

			// If knob is about to turn, mute hover sound with same sound file to avoid doubled click.
			if (WillKnobTurn(tile)) {
				const char* hoverSoundEditorId = engine::GetTileString(tile, soundTrait);

				if (engine::IsSameSoundFile(hoverSoundEditorId, kKnobSoundEditorId)) {
					MLOG("Hover sound muted: %s, tile %d", hoverSoundEditorId, static_cast<int>(engine::GetTileValue(tile, engine::kTraitId)));
					return;
				}
			}

			reinterpret_cast<PlayTileSoundFunction>(engine::kPlayTileSoundAddress)(tile, soundTrait);
		}

		// Sets Status subpage by key and syncs last knob index of subpage knob group.
		// Returns true if subpage changed.
		//
		// Thread: Main
		bool __fastcall SetStatusPageByKeyHook(void* statsMenu, void* /*unusedEdx*/, int subpage) {
			using SetStatusPageFunction = bool(__thiscall*)(void*, int);

			const bool hasChanged = reinterpret_cast<SetStatusPageFunction>(engine::kSetStatusPageAddress)(statsMenu, subpage);

			if (hasChanged) {
				SyncSubpageKnobIndex(statsMenu);
			}

			return hasChanged;
		}

		// Replaces engine call with hook call.
		// Returns false if engine call no longer targets engine function.
		//
		// Thread: Main
		bool ReplaceEngineCall(std::uintptr_t callAddress, std::uintptr_t engineFunctionAddress, void* hookFunction) {
			constexpr std::uint8_t kCallOpcode = 0xE8;
			constexpr std::size_t kCallSize = 5;

			std::uint8_t expectedBytes[kCallSize];
			const auto relativeTarget = static_cast<std::int32_t>(engineFunctionAddress - (callAddress + kCallSize));

			expectedBytes[0] = kCallOpcode;
			std::memcpy(expectedBytes + 1, &relativeTarget, sizeof(relativeTarget));

			// If another plugin redirected engine call already, leave call to other plugin.
			return mem::ReplaceWithCall(callAddress, expectedBytes, kCallSize, hookFunction);
		}

		const char* DescribeHookResult(bool isEnabled, bool isInstalled) {
			if (!isEnabled) {
				return "Off";
			}

			if (!isInstalled) {
				return "Failed";
			}

			return "Installed";
		}

	}

	// Installs Stats menu hooks for Pip-Boy knob and hover sounds.
	// Returns false if an enabled hook could not be installed.
	//
	// Thread: Main
	bool InstallStatsMenuSoundsFeature() {
		const config::StatsMenuSettings& settings = config::Get().statsMenu;

		bool hasInstalledSeparateKnobIndices = false;
		bool hasInstalledHoverSoundMute = false;
		bool hasInstalledSubpageSync = false;

		if (settings.separateKnobIndices) {
			// StatsMenu::DoEnter, Status page call of StatsMenu::MoveKnob.
			const bool hasInstalledMoveKnob = ReplaceEngineCall(0x7DC23F, engine::kMoveKnobAddress, reinterpret_cast<void*>(&MoveStatusKnobHook));

			// Only call of StatsMenu::Create, on Pip-Boy open.
			const bool hasInstalledCreate = ReplaceEngineCall(0x704BFF, engine::kCreateAddress, reinterpret_cast<void*>(&CreateStatsMenuHook));

			hasInstalledSeparateKnobIndices = hasInstalledMoveKnob && hasInstalledCreate;
		}

		if (settings.muteHoverSoundOnKnobTurn) {
			// InterfaceManager mouse hover, Tile::PlayTileSound with mouseover sound, before menu mouse enter.
			hasInstalledHoverSoundMute = ReplaceEngineCall(0x70D5DE, engine::kPlayTileSoundAddress, reinterpret_cast<void*>(&PlayHoverSoundHook));
		}

		if (settings.syncKnobIndexOnSubpageKey) {
			// StatsMenu::DoGamepad, StatsMenu::SetStatusPage on up and down input.
			hasInstalledSubpageSync = ReplaceEngineCall(0x7DB9BB, engine::kSetStatusPageAddress, reinterpret_cast<void*>(&SetStatusPageByKeyHook));
		}

		MLOG("Stats Menu Hooks: Separate knob indices %s, hover sound mute %s, subpage sync %s", DescribeHookResult(settings.separateKnobIndices, hasInstalledSeparateKnobIndices), DescribeHookResult(settings.muteHoverSoundOnKnobTurn, hasInstalledHoverSoundMute), DescribeHookResult(settings.syncKnobIndexOnSubpageKey, hasInstalledSubpageSync));

		const bool hasFailedSeparateKnobIndices = settings.separateKnobIndices && !hasInstalledSeparateKnobIndices;
		const bool hasFailedHoverSoundMute = settings.muteHoverSoundOnKnobTurn && !hasInstalledHoverSoundMute;
		const bool hasFailedSubpageSync = settings.syncKnobIndexOnSubpageKey && !hasInstalledSubpageSync;

		return !hasFailedSeparateKnobIndices && !hasFailedHoverSoundMute && !hasFailedSubpageSync;
	}

}
