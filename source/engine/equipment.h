#pragma once

namespace sef::engine {

	void* GetEquippedWeapon(void* actor);

	void* GetEquippedAmmo(void* actor);

	void* GetBestWeaponForCreature(void* creature);

	void* GetDefaultAmmoForWeapon(void* actor, void* weapon);

}
