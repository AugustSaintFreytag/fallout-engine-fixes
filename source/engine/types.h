#pragma once

#include "engine/vector.h"

#include <cstddef>
#include <cstdint>

namespace sef::engine {

	// Forms and References

	using FindFormByIdFunction = void*(__cdecl*)(std::uint32_t formId);
	using FindFormFunction = void*(__cdecl*)(const char*);
	using GetWorldspaceFunction = void*(__thiscall*)(void* reference);
	using GetScaleFunction = float(__thiscall*)(void* reference);
	using GetBoundFunction = Vector3*(__thiscall*)(void* reference, Vector3* bound);
	using IsActorFunction = bool(__thiscall*)(void* reference);
	using SetPackageStartLocationFunction = void(__thiscall*)(void* reference, void* worldspace, void* cell, const Vector3* position, float angle);

	// Actors

	using GetScriptVariableFunction = double(__thiscall*)(void* actor, const char* variableName);
	using SetScriptVariableFunction = bool(__thiscall*)(void* actor, const char* variableName, double value);
	using GetIronSightsFunction = bool(__thiscall*)(void* actor);
	using ShouldCompanionWheelOpenFunction = bool(__cdecl*)(void* teammate);
	using GetStartLocationFunction = void*(__thiscall*)(void* extraDataList);
	using GetStartFormFunction = void*(__thiscall*)(void* actor);
	using GetStartPositionFunction = const Vector3*(__thiscall*)(void* actor);
	using ResetStartLocationFunction = void(__thiscall*)(void* actor);
	using StartPathFunction = void(__thiscall*)(void* actor, void* pathRequest, const Vector3* destination, void* cell, void* worldspace, float radius, void* avoidedNodes);

	// Packages

	using GetPackageRadiusFunction = int(__thiscall*)(void* package, void* actor);

	// Actor Processes

	using GetPackageDataFunction = void*(__thiscall*)(void* process);
	using GetCurrentPackageFunction = void*(__thiscall*)(void* process);
	using GetEquippedItemFunction = void*(__thiscall*)(void* process);

	// Combat

	using GetShouldAttackActorFunction = bool(__thiscall*)(void* actor, void* target, bool wasAttacked, int* reaction, bool shouldIgnoreCombat);
	using CheckShouldFleeFunction = bool(__thiscall*)(void* combatState);

	// Sounds

	using CreateSoundFunction = void(__thiscall*)(void* audio, void* sound, const char* editorId, std::uint32_t flags);
	using PlaySoundFunction = void(__thiscall*)(void* sound, std::uint32_t unused);
	using SetSoundVolumeFunction = bool(__thiscall*)(void* sound, float volume);
	using GetNoActivationSoundFunction = void*(__cdecl*)();

	// Inventory

	using GetInventoryChangesFunction = void*(__cdecl*)(void* reference);
	using GetInventoryItemFunction = void*(__thiscall*)(void* inventoryChanges, void* form, std::uint32_t isLeftHand);
	using DeleteItemFunction = void*(__thiscall*)(void* item, std::uint32_t freeMemory);
	using GetBestWeaponFunction = void*(__thiscall*)(void* inventoryChanges, void* baseForm, float* weaponScore, std::uint32_t weaponCategory, std::uint32_t includeLockedWeapon);
	using GetDefaultAmmoFunction = void*(__thiscall*)(void* ammoComponent);
	using GetWeaponTypeFunction = std::uint32_t(__thiscall*)(void* weapon);
	using InitDefaultWornFunction = void(__thiscall*)(void* baseForm, void* creature, std::uint32_t equipArmor, std::uint32_t equipWeapon, std::uint32_t allowChanges);

	// Input

	using GetKeyStateFunction = bool(__thiscall*)(void*, int, int);
	using GetControlStateFunction = bool(__thiscall*)(void* inputGlobals, int control, int state);

	// Camera and Raycasting

	using PickFunction = void*(__thiscall*)(void* world, void* pick, bool usePhysics);
	using FindReferenceForNodeFunction = void*(__cdecl*)(void* node);

	struct alignas(16) PickProperties {
		float start[4];
		float end[4];
		std::uint8_t useShapeCollection;
		std::uint32_t collisionFilter;
		std::uint32_t unknown28[6];
		float hitFraction;
		std::uint32_t hitShapeKey;
		std::uint32_t unknown48[2];
		std::uint32_t hitSubshapeKey;
		std::uint32_t unknown54[23];
	};

	static_assert(offsetof(PickProperties, collisionFilter) == 0x24);
	static_assert(offsetof(PickProperties, hitFraction) == 0x40);
	static_assert(offsetof(PickProperties, hitSubshapeKey) == 0x50);
	static_assert(sizeof(PickProperties) == 0xB0);

	// Navmesh

	using FindClosestPathingPointFunction = bool(__cdecl*)(void* worldspace, void* cell, const Vector3* position, Vector3* closestPosition);

	// Radio

	using GetNearbyStationsFunction = void(__cdecl*)(void* player, void* stationList, void* unused);
	using ShouldHideStationFunction = bool(__cdecl*)(void* station);
	using SetRadioOnFunction = void(__cdecl*)(bool);
	using SetStationFunction = void(__cdecl*)(void* station, bool isOn);

	// Memory

	using HeapFreeFunction = void*(__thiscall*)(void* heap, void* block);

	// Interface

	using UpdatePromptFunction = bool(__cdecl*)(void* reference, bool isTelekinesis, bool allowSameReference);
	using InterfaceIdleFunction = void(__thiscall*)(void*);

	// Tiles

	using GetValueFunction = float(__thiscall*)(void*, std::uint32_t);
	using GetStringFunction = const char*(__thiscall*)(void*, std::uint32_t);
	using SetStringFunction = void(__thiscall*)(void*, std::uint32_t, const char*, bool clearActions);
	using GetMenuFunction = void*(__thiscall*)(void*);
	using GetChildByNameFunction = void*(__thiscall*)(void*, const char*);
	using PlayTileSoundFunction = void(__thiscall*)(void*, std::uint32_t);

	// Stats Menu

	using CreateFunction = void*(__cdecl*)();
	using MoveKnobFunction = void(__thiscall*)(void*, void*, std::uint32_t*);
	using SetStatusPageFunction = bool(__thiscall*)(void*, int);

	// Companion Wheel

	using WheelTopicFunction = void(__thiscall*)(void* companionWheelMenu, void* topic);

	// Player

	using PlayerUpdateFunction = void(__thiscall*)(void*, float);

	// Video

	using BeginOffScreenFrameFunction = bool(__thiscall*)(void* renderer);

}
