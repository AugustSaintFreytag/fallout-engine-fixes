#include "features/companion_animation_reset/companion_animation_reset.h"

#include "config/settings.h"
#include "engine/equipment.h"
#include "utils/log.h"
#include "utils/memory.h"

#include <cstdint>

namespace sef::companion_animation_reset {

	namespace {

		// Returns true if equipment reset would change equipped weapon or ammo of creature.
		//
		// Thread: Main
		bool IsEquipmentResetNeeded(void* creature) {
			void* equippedWeapon = engine::GetEquippedWeapon(creature);

			if (engine::GetBestWeaponForCreature(creature) != equippedWeapon) {
				return true;
			}

			// If creature fights without weapon, equipment reset is not needed for ammo.
			if (!equippedWeapon) {
				return false;
			}

			return engine::GetDefaultAmmoForWeapon(creature, equippedWeapon) != engine::GetEquippedAmmo(creature);
		}

		// Resets equipment of creature if equipment reset is needed.
		//
		// Thread: Main
		void __fastcall ResetCreatureEquipment(void* baseForm, void* /*unusedEdx*/, void* creature, std::uint32_t equipArmor, std::uint32_t equipWeapon, std::uint32_t allowChanges) {
			using InitDefaultWornFunction = void(__thiscall*)(void* baseForm, void* creature, std::uint32_t equipArmor, std::uint32_t equipWeapon, std::uint32_t allowChanges);
			constexpr std::uintptr_t kInitDefaultWornAddress = 0x5F9E00;

			// If no equipment reset is needed, skip reset to keep creature animations from restarting.
			if (!IsEquipmentResetNeeded(creature)) {
				MLOG("Companion Animation Reset: Skipped.");

				return;
			}

			MLOG("Companion Animation Reset: Equipment changed.");
			reinterpret_cast<InitDefaultWornFunction>(kInitDefaultWornAddress)(baseForm, creature, equipArmor, equipWeapon, allowChanges);
		}

	}

	// Installs hook to manage companion animation reset. Returns false if hook could not be installed.
	//
	// Thread: Main
	bool InstallCompanionAnimationResetFeature() {
		constexpr std::uintptr_t kInitDefaultWornCallAddress = 0x75B975;

		// call 5F9E00h
		constexpr std::uint8_t kInitDefaultWornCallBytes[] = { 0xE8, 0x86, 0xE4, 0xE9, 0xFF };

		if (!config::Get().companions.skipUnchangedEquipmentReset) {
			MLOG("Companion Animation Reset: Disabled.");
			return true;
		}

		if (!mem::ReplaceWithCall(kInitDefaultWornCallAddress, kInitDefaultWornCallBytes, sizeof(kInitDefaultWornCallBytes), reinterpret_cast<void*>(&ResetCreatureEquipment))) {
			MLOG("Companion Animation Reset: Failed, could not find call.");
			return false;
		}

		MLOG("Companion Animation Reset: Hook Installed");

		return true;
	}

}
