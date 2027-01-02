#pragma once

#include <cstdint>

namespace sef::engine {

	// Forms & References

	constexpr std::uintptr_t kFindFormByIdAddress = 0x4839C0;
	constexpr std::uintptr_t kLookupByEditorIdAddress = 0x483A00;
	constexpr std::uintptr_t kFormTypeOffset = 0x4;
	constexpr std::uintptr_t kFormIdOffset = 0xC;
	constexpr std::uintptr_t kFormNameOffset = 0x34;
	constexpr std::uintptr_t kReferenceBaseFormOffset = 0x20;
	constexpr std::uintptr_t kPositionOffset = 0x30;
	constexpr std::uintptr_t kRotationOffset = 0x24;
	constexpr std::uintptr_t kParentCellOffset = 0x40;

	constexpr std::uintptr_t kGetWorldspaceAddress = 0x575D70;
	constexpr std::uintptr_t kGetScaleAddress = 0x567400;
	constexpr std::uintptr_t kGetBoundMinimumAddress = 0x933630;
	constexpr std::uintptr_t kGetBoundMaximumAddress = 0x933700;
	constexpr std::uintptr_t kSetPackageStartLocationAddress = 0x56AE10;

	// Player

	constexpr std::uintptr_t kPlayerAddress = 0x11DEA3C;
	constexpr std::uintptr_t kTeammateListOffset = 0x5FC;
	constexpr std::uintptr_t kDisabledControlsOffset = 0x680;

	// Actors

	constexpr std::uintptr_t kGetScriptVariableAddress = 0x8C1740;
	constexpr std::uintptr_t kSetScriptVariableAddress = 0x8C16C0;
	constexpr std::uintptr_t kShouldCompanionWheelOpenAddress = 0x754D90;
	constexpr std::uintptr_t kGetStartLocationAddress = 0x418B70;
	constexpr std::uintptr_t kGetStartWorldspaceAddress = 0x56AD30;
	constexpr std::uintptr_t kGetStartCellAddress = 0x56AD80;
	constexpr std::uintptr_t kGetStartPositionAddress = 0x56ADD0;
	constexpr std::uintptr_t kActorProcessOffset = 0x68;
	constexpr std::uintptr_t kExtraDataListOffset = 0x44;
	constexpr std::uintptr_t kIsTeammateOffset = 0x18D;
	constexpr std::uintptr_t kIsActorOffset = 0x100;
	constexpr std::uintptr_t kIsDeadOffset = 0x22C;
	constexpr std::uintptr_t kGetCombatControllerOffset = 0x428;
	constexpr std::uintptr_t kGetIronSightsAddress = 0x8BBC10;

	// Actor Processing

	constexpr std::uintptr_t kGetPackageDataAddress = 0x8D0430;
	constexpr std::uintptr_t kGetCurrentWeaponOffset = 0x148;
	constexpr std::uintptr_t kGetCurrentAmmoOffset = 0x14C;
	constexpr std::uintptr_t kGetCurrentPackageOffset = 0x22C;
	constexpr std::uintptr_t kCharacterControllerOffset = 0x138;
	constexpr std::uintptr_t kCharacterProxyOffset = 0x594;
	constexpr std::uintptr_t kCharacterBodyOffset = 0x8;
	constexpr std::uintptr_t kCollisionFilterOffset = 0x2C;

	// Packages

	constexpr std::uintptr_t kPackageTypeOffset = 0x20;
	constexpr std::uintptr_t kPackageLocationOffset = 0x2C;
	constexpr std::uintptr_t kGuardStateOffset = 0x4;

	// Combat

	constexpr std::uintptr_t kGetShouldAttackActorAddress = 0x8B06D0;
	constexpr std::uintptr_t kIsCombatTargetAddress = 0x97FA10;
	constexpr std::uintptr_t kCombatStateControllerOffset = 0x1C4;
	constexpr std::uintptr_t kCombatControllerActorOffset = 0xBC;

	// Sounds

	constexpr std::uintptr_t kAudioAddress = 0x11F6D98;
	constexpr std::uintptr_t kCreateSoundAddress = 0xAD7550;
	constexpr std::uintptr_t kPlaySoundAddress = 0xAD8830;
	constexpr std::uintptr_t kSetSoundVolumeAddress = 0xAD89E0;
	constexpr std::uintptr_t kSoundFilePathOffset = 0x34;
	constexpr std::uintptr_t kGetNoActivationSoundCallAddresses[] = { 0x940810, 0x9433B7 };

	// Inventory

	constexpr std::uintptr_t kGetInventoryChangesAddress = 0x4BF220;
	constexpr std::uintptr_t kGetInventoryItemAddress = 0x4D0650;
	constexpr std::uintptr_t kDeleteItemAddress = 0x4459E0;
	constexpr std::uintptr_t kGetBestWeaponAddress = 0x4C7400;
	constexpr std::uintptr_t kGetDefaultAmmoAddress = 0x474920;
	constexpr std::uintptr_t kGetWeaponTypeAddress = 0x446390;
	constexpr std::uintptr_t kItemFormOffset = 0x08;
	constexpr std::uintptr_t kWeaponAmmoComponentOffset = 0xA4;

	// Input

	constexpr std::uintptr_t kInputGlobalsAddress = 0x11F35CC;
	constexpr std::uintptr_t kGetKeyStateAddress = 0xA24180;
	constexpr std::uintptr_t kGetControlStateAddress = 0xA24660;
	constexpr std::uintptr_t kPreviousKeyboardStateOffset = 0x19F8;

	// Camera and Raycasting

	constexpr std::uintptr_t kSceneGraphAddress = 0x11DEB7C;
	constexpr std::uintptr_t kCameraOffset = 0xAC;
	constexpr std::uintptr_t kCameraRotationOffset = 0x68;
	constexpr std::uintptr_t kCameraPositionOffset = 0x8C;

	constexpr std::uintptr_t kWorldAddress = 0x11DEA10;
	constexpr std::uintptr_t kPickAddress = 0x458440;
	constexpr std::uintptr_t kFindReferenceForNodeAddress = 0x56F930;
	constexpr std::uintptr_t kActivatePickLengthAddress = 0x11D10D4;
	constexpr std::uintptr_t kSettingValueOffset = 0x4;

	// Navmesh

	constexpr std::uintptr_t kFindClosestPathingPointAddress = 0x6D6F80;

	// Radio

	constexpr std::uintptr_t kRadioEnabledAddress = 0x11DD434;
	constexpr std::uintptr_t kSetRadioOnAddress = 0x8324E0;
	constexpr std::uintptr_t kSetStationAddress = 0x832240;
	constexpr std::uintptr_t kGetNearbyStationsAddress = 0x4FF1A0;
	constexpr std::uintptr_t kShouldHideStationAddress = 0x79BE30;

	constexpr std::uintptr_t kCurrentRadioEntryAddress = 0x11DD42C;
	constexpr std::uintptr_t kStationOffset = 0x00;

	// Memory

	constexpr std::uintptr_t kGameHeapAddress = 0x11F6238;
	constexpr std::uintptr_t kHeapFreeAddress = 0xAA4060;
	constexpr std::uintptr_t kListNodeDataOffset = 0x00;
	constexpr std::uintptr_t kListNodeNextOffset = 0x04;

	// Interface

	constexpr std::uintptr_t kInterfaceManagerAddress = 0x11D8A80;
	constexpr std::uintptr_t kCurrentModeOffset = 0x0C;
	constexpr std::uintptr_t kCrosshairReferenceOffset = 0xFC;

	constexpr std::uintptr_t kVatsAddress = 0x11F2250;
	constexpr std::uintptr_t kVatsModeOffset = 0x08;

	constexpr std::uintptr_t kHudMenuAddress = 0x11D96C0;
	constexpr std::uintptr_t kActionTileOffset = 0x9C;
	constexpr std::uintptr_t kInfoTileOffset = 0x138;
	constexpr std::uintptr_t kUpdatePromptAddress = 0x775A00;

	// Tiles

	constexpr std::uintptr_t kGetValueAddress = 0xA011B0;
	constexpr std::uintptr_t kGetStringAddress = 0xA011F0;
	constexpr std::uintptr_t kSetStringAddress = 0xA01350;
	constexpr std::uintptr_t kGetMenuAddress = 0xA03C90;
	constexpr std::uintptr_t kGetChildByNameAddress = 0xA03DA0;
	constexpr std::uintptr_t kFirstChildNodeOffset = 0x4;
	constexpr std::uintptr_t kNextNodeOffset = 0x0;
	constexpr std::uintptr_t kNodeTileOffset = 0x8;

	// Stats Menu

	constexpr std::uintptr_t kStatsMenuAddress = 0x11DACE0;
	constexpr std::uintptr_t kMenuRootTileOffset = 0x04;
	constexpr std::uintptr_t kTilesOffset = 0x90;

	constexpr std::uintptr_t kCreateAddress = 0x7DA2C0;
	constexpr std::uintptr_t kCreateCallAddress = 0x704BFF;

	constexpr std::uintptr_t kMoveKnobAddress = 0x7DFD20;
	constexpr std::uintptr_t kMoveKnobCallAddress = 0x7DC23F;
	constexpr std::uintptr_t kVanillaLastKnobIndexAddress = 0x11DAD60;
	constexpr std::uintptr_t kPlayTileSoundAddress = 0xA0B110;
	constexpr std::uintptr_t kPlayTileSoundCallAddress = 0x70D5DE;
	constexpr std::uintptr_t kSetStatusPageAddress = 0x7E0060;
	constexpr std::uintptr_t kSetStatusPageCallAddress = 0x7DB9BB;

	// Recipe Menu

	constexpr std::uintptr_t kRecipeMenuAddress = 0x11D8E90;
	constexpr std::uintptr_t kRecipeListOffset = 0x34;
	constexpr std::uintptr_t kIngredientListOffset = 0x40;

	// Companion Wheel

	constexpr std::uintptr_t kPlayTopicResponseAddress = 0x7573D0;
	constexpr std::uintptr_t kRunTopicResultScriptsAddress = 0x7575B0;
	constexpr std::uintptr_t kWheelTeammateOffset = 0x68;
	constexpr std::uintptr_t kWheelSoundOffset = 0x7C;

	// Calls

	// Companion wheel calls for follow distance, aggressive and passive, ranged and melee, wait and follow, and trade.
	constexpr std::uintptr_t kPlayTopicResponseCallAddresses[] = { 0x75611A, 0x75615F, 0x756206, 0x756247, 0x756317, 0x75635C, 0x7563FA, 0x75643F, 0x75691A };

	constexpr std::uintptr_t kPlayerUpdateCallAddress = 0x940C78;
	constexpr std::uintptr_t kInitDefaultWornCallAddress = 0x75B975;
	constexpr std::uintptr_t kInitDefaultWornAddress = 0x5F9E00;
	constexpr std::uintptr_t kStartPackagePathCallAddress = 0x913019;
	constexpr std::uintptr_t kResetForWorldspaceCallAddress = 0x675BE5;
	constexpr std::uintptr_t kResetForCellCallAddress = 0x675DA2;
	constexpr std::uintptr_t kGetPackageRadiusCallAddress = 0x8ED4CE;
	constexpr std::uintptr_t kGetGuardRadiusCallAddress = 0x902480;
	constexpr std::uintptr_t kGetShouldAttackActorCallAddress = 0x986E2D;
	constexpr std::uintptr_t kGetAggressiveVariableCallAddress = 0x8B0750;
	constexpr std::uintptr_t kLoadCombatTargetAddress = 0x8B0762;
	constexpr std::uintptr_t kIsTargetInCombatCallAddress = 0x8B0765;
	constexpr std::uintptr_t kCheckShouldFleeCallAddresses[] = { 0x97E745, 0x999082, 0x9AAC17 };

	// Thread Idle

	constexpr std::uintptr_t kInterfaceIdleCallAddresses[] = { 0x86EB36, 0x86ECBA };

	// Video

	constexpr std::uintptr_t kBeginOffScreenFrameAddress = 0x86BA10;
	constexpr std::uintptr_t kFrameStateOffset = 0x200;
	constexpr std::uintptr_t kDeviceOffset = 0x288;
	constexpr std::uintptr_t kDeviceLostOffset = 0x6FC;

	constexpr std::uintptr_t kResetAddress = 0xE73AE9;
	constexpr std::uintptr_t kBeginOffScreenFrameCallAddress = 0x86B3C2;

}
