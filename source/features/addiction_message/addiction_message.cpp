#include "features/addiction_message/addiction_message.h"

#include "config/settings.h"
#include "engine/addresses.h"
#include "engine/game_settings.h"
#include "utils/log.h"
#include "utils/memory.h"

#include <cstdint>

namespace sef::addiction_message {

	namespace {

		constexpr std::uintptr_t kGetActiveEffectsOffset = 0x8;
		constexpr std::uintptr_t kNodeEffectOffset = 0x0;
		constexpr std::uintptr_t kNodeNextOffset = 0x4;
		constexpr std::uintptr_t kEffectMagicOffset = 0x8;
		constexpr std::uintptr_t kEffectIsActiveOffset = 0x10;
		constexpr std::uintptr_t kEffectIsTerminatedOffset = 0x13;
		constexpr std::uintptr_t kEffectFlagsOffset = 0x18;
		constexpr std::uint32_t kEffectRemovalFlag = 0x80000000;

		constexpr std::uintptr_t kMagicGetTypeOffset = 0x18;
		constexpr int kIngestibleMagicType = 7;
		
		constexpr std::uintptr_t kItemMagicOffset = 0x30;
		constexpr std::uintptr_t kItemWithdrawalOffset = 0xC0;
		constexpr std::uintptr_t kSpellMagicOffset = 0x18;
		
		constexpr char kWithdrawalEffectMessageFormat[] = "You are suffering from %s.";

		engine::GameSetting g_withdrawalEffectMessageSetting;

		// Addiction State

		// Returns withdrawal effect for item. 
		// Returns null when item does not have an associated withdrawal effect.
		void* GetWithdrawalEffectForItem(void* itemMagic) {
			void* item = static_cast<std::uint8_t*>(itemMagic) - kItemMagicOffset;
			void* withdrawalSpell = mem::Field<void*>(item, kItemWithdrawalOffset);

			if (!withdrawalSpell) {
				return nullptr;
			}

			return static_cast<std::uint8_t*>(withdrawalSpell) + kSpellMagicOffset;
		}

		// Returns first node of active effects on magic effect target.
		void* GetActiveEffects(void* magicTarget) {
			using GetActiveEffectsFunction = void*(__thiscall*)(void* magicTarget);
			return mem::VirtualFunction<GetActiveEffectsFunction>(magicTarget, kGetActiveEffectsOffset)(magicTarget);
		}

		// Returns true if actor is addicted via withdrawal effect granted by the given item.
		bool IsAddictedWithWithdrawalEffect(void* magicTarget, void* itemMagic) {
			void* withdrawalEffect = GetWithdrawalEffectForItem(itemMagic);

			if (!withdrawalEffect) {
				return false;
			}

			for (void* node = GetActiveEffects(magicTarget); node; node = mem::Field<void*>(node, kNodeNextOffset)) {
				void* effect = mem::Field<void*>(node, kNodeEffectOffset);

				if (effect && mem::Field<void*>(effect, kEffectMagicOffset) == withdrawalEffect) {
					return true;
				}
			}

			return false;
		}

		// Returns true if any active item effect suppresses a pending withdrawal effect.
		bool IsWithdrawalEffectSuppressed(void* magicTarget, void* withdrawalEffect) {
			using GetMagicTypeFunction = int(__thiscall*)(void* magic);

			for (void* node = GetActiveEffects(magicTarget); node; node = mem::Field<void*>(node, kNodeNextOffset)) {
				void* effect = mem::Field<void*>(node, kNodeEffectOffset);

				if (!effect || !mem::Field<bool>(effect, kEffectIsActiveOffset)) {
					continue;
				}

				// Expired effects look active until update ends, skip when looking at suppression.
				const bool isTerminated = mem::Field<bool>(effect, kEffectIsTerminatedOffset);
				const bool isRemoved = (mem::Field<std::uint32_t>(effect, kEffectFlagsOffset) & kEffectRemovalFlag) != 0;

				if (isTerminated || isRemoved) {
					continue;
				}

				void* magic = mem::Field<void*>(effect, kEffectMagicOffset);

				if (mem::VirtualFunction<GetMagicTypeFunction>(magic, kMagicGetTypeOffset)(magic) != kIngestibleMagicType) {
					continue;
				}

				if (GetWithdrawalEffectForItem(magic) == withdrawalEffect) {
					return true;
				}
			}

			return false;
		}

		// Repeat Addiction Message

		// Returns true if actor is already addicted with a matching withdrawal effect.
		//
		// Thread: Main
		bool __fastcall IsAddictedWithWithdrawalEffect(void* magicTarget, void* /*unusedEdx*/, void* itemMagic, std::uint32_t /*includeInactive*/) {
			if (!IsAddictedWithWithdrawalEffect(magicTarget, itemMagic)) {
				return false;
			}

			MLOG("Addiction Message: Skipped.");
			return true;
		}

		// Returning Withdrawal Effect Message

		// Returns true if withdrawal effect will apply again after item wears off.
		//
		// Thread: Main
		bool __fastcall IsWithdrawalEffectReturningAfterItem(void* magicTarget, void* /*unusedEdx*/, void* itemMagic, std::uint32_t /*includeInactive*/) {
			if (!IsAddictedWithWithdrawalEffect(magicTarget, itemMagic)) {
				return false;
			}

			if (IsWithdrawalEffectSuppressed(magicTarget, GetWithdrawalEffectForItem(itemMagic))) {
				MLOG("Addiction Message: Withdrawal effect still suppressed.");
				return false;
			}

			MLOG("Addiction Message: Withdrawal effect reinstated.");
			return true;
		}

		// Returns the name of the given withdrawal effect.
		//
		// Thread: Main
		const char* __fastcall GetNameForWithdrawalEffect(void* itemMagic) {
			using GetNameFunction = const char*(__thiscall*)(void* magic);

			constexpr std::uintptr_t kGetMagicNameAddress = 0x408DA0;
			return reinterpret_cast<GetNameFunction>(kGetMagicNameAddress)(GetWithdrawalEffectForItem(itemMagic));
		}

		// Returns the string message format for withdrawal effects.
		//
		// Thread: Main
		const char* __fastcall GetWithdrawalEffectMessageFormat(void* /*vanillaSetting*/) {
			return mem::Field<const char*>(&g_withdrawalEffectMessageSetting, engine::kSettingValueOffset);
		}

	}

	// Installs hooks to manage addiction messages.
	//
	// Thread: Main
	bool InstallAddictionMessageFeature() {
		using IsAddictedHook = bool(__fastcall*)(void* magicTarget, void* unusedEdx, void* itemMagic, std::uint32_t includeInactive);

		constexpr std::uintptr_t kIsAddictedBeforeMessageCallAddress = 0x825005;
		constexpr std::uintptr_t kIsAddictedAfterWearOffCallAddress = 0x823EC2;
		constexpr std::uintptr_t kGetNameForWithdrawalMessageCallAddress = 0x823EF4;
		constexpr std::uintptr_t kGetWithdrawalMessageFormatCallAddress = 0x823EFF;

		// call 825610h
		constexpr std::uint8_t kIsAddictedBeforeMessageCallBytes[] = { 0xE8, 0x06, 0x06, 0x00, 0x00 };

		// call 825610h
		constexpr std::uint8_t kIsAddictedAfterWearOffCallBytes[] = { 0xE8, 0x49, 0x17, 0x00, 0x00 };

		// call 408DA0h
		constexpr std::uint8_t kGetNameForWithdrawalMessageCallBytes[] = { 0xE8, 0xA7, 0x4E, 0xBE, 0xFF };

		// call 403DF0h
		constexpr std::uint8_t kGetWithdrawalMessageFormatCallBytes[] = { 0xE8, 0xEC, 0xFE, 0xBD, 0xFF };

		const config::AddictionSettings& addiction = config::Get().addiction;

		if (!addiction.skipRepeatAddictionMessage && !addiction.showReturningWithdrawalEffectMessage) {
			MLOG("Addiction Message: Disabled.");
			return true;
		}

		if (addiction.skipRepeatAddictionMessage) {
			const IsAddictedHook skipHook = &IsAddictedWithWithdrawalEffect;

			if (!mem::ReplaceWithCall(kIsAddictedBeforeMessageCallAddress, kIsAddictedBeforeMessageCallBytes, sizeof(kIsAddictedBeforeMessageCallBytes), reinterpret_cast<void*>(skipHook))) {
				MLOG("Addiction Message: Failed, could not find call.");
				return false;
			}
		}

		if (addiction.showReturningWithdrawalEffectMessage) {
			engine::RegisterStringGameSetting(g_withdrawalEffectMessageSetting, "sWithdrawalEffectMessage", kWithdrawalEffectMessageFormat);

			const bool isPatched = mem::ReplaceWithCall(kIsAddictedAfterWearOffCallAddress, kIsAddictedAfterWearOffCallBytes, sizeof(kIsAddictedAfterWearOffCallBytes), reinterpret_cast<void*>(&IsWithdrawalEffectReturningAfterItem))
				&& mem::ReplaceWithCall(kGetNameForWithdrawalMessageCallAddress, kGetNameForWithdrawalMessageCallBytes, sizeof(kGetNameForWithdrawalMessageCallBytes), reinterpret_cast<void*>(&GetNameForWithdrawalEffect))
				&& mem::ReplaceWithCall(kGetWithdrawalMessageFormatCallAddress, kGetWithdrawalMessageFormatCallBytes, sizeof(kGetWithdrawalMessageFormatCallBytes), reinterpret_cast<void*>(&GetWithdrawalEffectMessageFormat));

			if (!isPatched) {
				MLOG("Addiction Message: Failed, could not find call.");
				return false;
			}
		}

		MLOG("Addiction Message: Hooks installed.");

		return true;
	}

}
