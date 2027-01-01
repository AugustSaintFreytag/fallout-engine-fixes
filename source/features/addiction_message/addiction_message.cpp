#include "features/addiction_message/addiction_message.h"

#include "config/settings.h"
#include "utils/log.h"
#include "utils/memory.h"

#include <cstdint>

namespace sef::addiction_message {

	namespace {

		// Returns true if actor has an active addiction that the given item would apply.
		//
		// Thread: Main
		bool __fastcall IsAddictedFromItemOrWithWithdrawal(void* magicTarget, void* /*unusedEdx*/, void* itemMagic, std::uint32_t includeInactive) {
			using IsAddictedFunction = bool(__thiscall*)(void* magicTarget, void* itemMagic, std::uint32_t includeInactive);
			using GetActiveEffectsFunction = void*(__thiscall*)(void* magicTarget);

			constexpr std::uintptr_t kIsAddictedAddress = 0x825610;
			constexpr std::uintptr_t kGetActiveEffectsOffset = 0x8;
			constexpr std::uintptr_t kItemMagicOffset = 0x30;
			constexpr std::uintptr_t kItemWithdrawalOffset = 0xC0;
			constexpr std::uintptr_t kSpellMagicOffset = 0x18;
			constexpr std::uintptr_t kEffectMagicOffset = 0x8;
			constexpr std::uintptr_t kNodeEffectOffset = 0x0;
			constexpr std::uintptr_t kNodeNextOffset = 0x4;

			// If item already caused addiction, vanilla answer stands.
			if (reinterpret_cast<IsAddictedFunction>(kIsAddictedAddress)(magicTarget, itemMagic, includeInactive)) {
				return true;
			}

			void* item = static_cast<std::uint8_t*>(itemMagic) - kItemMagicOffset;
			void* withdrawal = mem::Field<void*>(item, kItemWithdrawalOffset);
			void* withdrawalMagic = static_cast<std::uint8_t*>(withdrawal) + kSpellMagicOffset;

			void* node = mem::VirtualFunction<GetActiveEffectsFunction>(magicTarget, kGetActiveEffectsOffset)(magicTarget);

			while (node) {
				void* effect = mem::Field<void*>(node, kNodeEffectOffset);

				// If player has withdrawal, even a suppressed one, addiction is old news and message is skipped.
				if (effect && mem::Field<void*>(effect, kEffectMagicOffset) == withdrawalMagic) {
					MLOG("Addiction Message: Skipped.");
					return true;
				}

				node = mem::Field<void*>(node, kNodeNextOffset);
			}

			return false;
		}

	}

	// Installs hook to manage addiction message presentation. 
	//
	// Thread: Main
	bool InstallAddictionMessageFeature() {
		constexpr std::uintptr_t kIsAddictedBeforeMessageCallAddress = 0x825005;

		// call 825610h
		constexpr std::uint8_t kIsAddictedBeforeMessageCallBytes[] = { 0xE8, 0x06, 0x06, 0x00, 0x00 };

		if (!config::Get().addiction.skipRepeatAddictionMessage) {
			MLOG("Addiction Message: Disabled.");
			return true;
		}

		if (!mem::ReplaceWithCall(kIsAddictedBeforeMessageCallAddress, kIsAddictedBeforeMessageCallBytes, sizeof(kIsAddictedBeforeMessageCallBytes), reinterpret_cast<void*>(&IsAddictedFromItemOrWithWithdrawal))) {
			MLOG("Addiction Message: Failed, could not find call.");
			return false;
		}

		MLOG("Addiction Message: Hook installed");
		return true;
	}

}
