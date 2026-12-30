#include "engine/equipment.h"

#include "utils/memory.h"

#include <cstdint>

namespace sef::engine {

	namespace {

		using GetEquippedItemFunction = void*(__thiscall*)(void* process);
		using GetInventoryChangesFunction = void*(__cdecl*)(void* reference);
		using DeleteItemFunction = void*(__thiscall*)(void* item, std::uint32_t freeMemory);

		constexpr std::uintptr_t kGetInventoryChangesAddress = 0x4BF220;
		constexpr std::uintptr_t kDeleteItemAddress = 0x4459E0;

		constexpr std::uintptr_t kActorProcessOffset = 0x68;
		constexpr std::uintptr_t kItemFormOffset = 0x08;

	}

	// Returns form of equipped weapon, or null if no weapon is equipped.
	//
	// Thread: Main
	void* GetEquippedWeapon(void* actor) {
		constexpr std::uintptr_t kGetCurrentWeaponOffset = 0x148;

		void* process = mem::Field<void*>(actor, kActorProcessOffset);

		if (!process) {
			return nullptr;
		}

		void* item = mem::VirtualFunction<GetEquippedItemFunction>(process, kGetCurrentWeaponOffset)(process);

		if (!item) {
			return nullptr;
		}

		return mem::Field<void*>(item, kItemFormOffset);
	}

	// Returns form of equipped ammo, or null if no ammo is equipped.
	//
	// Thread: Main
	void* GetEquippedAmmo(void* actor) {
		constexpr std::uintptr_t kGetCurrentAmmoOffset = 0x14C;

		void* process = mem::Field<void*>(actor, kActorProcessOffset);

		if (!process) {
			return nullptr;
		}

		void* item = mem::VirtualFunction<GetEquippedItemFunction>(process, kGetCurrentAmmoOffset)(process);

		if (!item) {
			return nullptr;
		}

		return mem::Field<void*>(item, kItemFormOffset);
	}

	// Returns form of best weapon for creature, or null if no weapon is usable.
	//
	// Thread: Main
	void* GetBestWeaponForCreature(void* creature) {
		using GetBestWeaponFunction = void*(__thiscall*)(void* inventoryChanges, void* baseForm, float* weaponScore, std::uint32_t weaponCategory, std::uint32_t includeLockedWeapon);

		constexpr std::uintptr_t kGetBestWeaponAddress = 0x4C7400;
		constexpr std::uintptr_t kReferenceBaseFormOffset = 0x20;
		constexpr std::uint32_t kAnyWeaponCategory = 6;

		void* baseForm = mem::Field<void*>(creature, kReferenceBaseFormOffset);
		void* inventoryChanges = reinterpret_cast<GetInventoryChangesFunction>(kGetInventoryChangesAddress)(creature);

		if (!baseForm || !inventoryChanges) {
			return nullptr;
		}

		float weaponScore = 0.0f;
		void* item = reinterpret_cast<GetBestWeaponFunction>(kGetBestWeaponAddress)(inventoryChanges, baseForm, &weaponScore, kAnyWeaponCategory, true);

		if (!item) {
			return nullptr;
		}

		void* weapon = mem::Field<void*>(item, kItemFormOffset);

		// Inventory item is a copy owned by caller and has to be deleted.
		reinterpret_cast<DeleteItemFunction>(kDeleteItemAddress)(item, true);

		return weapon;
	}

	// Returns form of default ammo for weapon, or null if actor carries no default ammo.
	//
	// Thread: Main
	void* GetDefaultAmmoForWeapon(void* actor, void* weapon) {
		using GetDefaultAmmoFunction = void*(__thiscall*)(void* ammoComponent);
		using GetWeaponTypeFunction = std::uint32_t(__thiscall*)(void* weapon);
		using GetInventoryItemFunction = void*(__thiscall*)(void* inventoryChanges, void* form, std::uint32_t isLeftHand);

		constexpr std::uintptr_t kGetDefaultAmmoAddress = 0x474920;
		constexpr std::uintptr_t kGetWeaponTypeAddress = 0x446390;
		constexpr std::uintptr_t kGetInventoryItemAddress = 0x4D0650;
		constexpr std::uintptr_t kWeaponAmmoComponentOffset = 0xA4;

		constexpr std::uint32_t kGrenadeWeaponType = 10;
		constexpr std::uint32_t kMineWeaponType = 11;
		constexpr std::uint32_t kThrownWeaponType = 13;

		void* ammoComponent = &mem::Field<std::uint8_t>(weapon, kWeaponAmmoComponentOffset);
		void* ammo = reinterpret_cast<GetDefaultAmmoFunction>(kGetDefaultAmmoAddress)(ammoComponent);

		if (!ammo) {
			const std::uint32_t weaponType = reinterpret_cast<GetWeaponTypeFunction>(kGetWeaponTypeAddress)(weapon);

			// If weapon is thrown, weapon itself counts as default ammo.
			if (weaponType == kGrenadeWeaponType || weaponType == kMineWeaponType || weaponType == kThrownWeaponType) {
				ammo = weapon;
			}
		}

		void* inventoryChanges = reinterpret_cast<GetInventoryChangesFunction>(kGetInventoryChangesAddress)(actor);

		if (!ammo || !inventoryChanges) {
			return nullptr;
		}

		void* item = reinterpret_cast<GetInventoryItemFunction>(kGetInventoryItemAddress)(inventoryChanges, ammo, false);

		if (!item) {
			return nullptr;
		}

		// Inventory item is a copy owned by caller and has to be deleted.
		reinterpret_cast<DeleteItemFunction>(kDeleteItemAddress)(item, true);

		return ammo;
	}

}
