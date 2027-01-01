#include "engine/teammates.h"

#include "engine/addresses.h"
#include "engine/player.h"
#include "engine/types.h"
#include "utils/memory.h"

#include <cstddef>
#include <cstdint>

namespace sef::engine {

	// Returns the first node of the player teammate list, null if there is no player.
	//
	// Thread: Main
	TeammateListNode* GetTeammateList() {
		void* player = GetPlayer();

		if (!player) {
			return nullptr;
		}

		return &mem::Field<TeammateListNode>(player, kTeammateListOffset);
	}

	// Returns true if the given reference is a player teammate.
	//
	// Thread: Main, AI
	bool IsTeammate(void* reference) {
		constexpr std::uint8_t kPlacedCharacterType = 0x3B;
		constexpr std::uint8_t kPlacedCreatureType = 0x3C;

		if (!reference) {
			return false;
		}

		const std::uint8_t formType = mem::Field<std::uint8_t>(reference, kFormTypeOffset);

		if (formType != kPlacedCharacterType && formType != kPlacedCreatureType) {
			return false;
		}

		return mem::Field<bool>(reference, kIsTeammateOffset);
	}

	// Returns true if the given teammate can accept commands.
	//
	// Thread: Main
	bool CanCommandTeammate(void* teammate) {
		// Commands share conditions with companion wheel.
		return reinterpret_cast<ShouldCompanionWheelOpenFunction>(kShouldCompanionWheelOpenAddress)(teammate);
	}

	// Thread: Main, AI
	bool IsTeammateWaiting(void* teammate) {
		// Engine returns -1 when teammate does not have a "Waiting" state variable, assume both 0 and -1 mean "is waiting".
		return reinterpret_cast<GetScriptVariableFunction>(kGetScriptVariableAddress)(teammate, "Waiting") > 0.0;
	}

	// Returns true if the given reference is a passive teammate.
	// Passive in vanilla means the teammate engages in combat only when provoked.
	//
	// Thread: Main, AI
	bool IsTeammatePassive(void* reference) {
		if (!IsTeammate(reference)) {
			return false;
		}

		// Engine returns -1 if the variable doesn't exist, 0 if "passive", 1 if "aggressive".
		bool hasFollowerAggressionSwitch = reinterpret_cast<GetScriptVariableFunction>(kGetScriptVariableAddress)(reference, "FollowerSwitchAggressive") == 0.0;
		return hasFollowerAggressionSwitch;
	}

	// Returns true if engagement of the given teammate can be switched between passive and aggressive.
	//
	// Thread: Main
	bool HasTeammateEngagement(void* teammate) {
		// Engine returns -1 if the variable doesn't exist, e.g. for some modded teammates.
		return reinterpret_cast<GetScriptVariableFunction>(kGetScriptVariableAddress)(teammate, "FollowerSwitchAggressive") >= 0.0;
	}

	// Sets the given teammate to passive or aggressive.
	//
	// Thread: Main
	void SetTeammatePassive(void* teammate, bool isPassive) {
		double aggressiveValue = 1.0;

		if (isPassive) {
			aggressiveValue = 0.0;
		}

		reinterpret_cast<SetScriptVariableFunction>(kSetScriptVariableAddress)(teammate, "FollowerSwitchAggressive", aggressiveValue);
	}

	// Returns true if follow distance of the given teammate can be switched between default and long.
	//
	// Thread: Main
	bool HasTeammateFollowDistance(void* teammate) {
		// Engine returns -1 if the variable doesn't exist, e.g. for some modded teammates.
		return reinterpret_cast<GetScriptVariableFunction>(kGetScriptVariableAddress)(teammate, "IsFollowingLong") >= 0.0;
	}

	// Returns true if the given teammate is following at long distance.
	//
	// Thread: Main
	bool IsTeammateFollowingLong(void* teammate) {
		return reinterpret_cast<GetScriptVariableFunction>(kGetScriptVariableAddress)(teammate, "IsFollowingLong") == 1.0;
	}

	// Sets the wait position of the given teammate. 
	// Returns false if wait package of teammate is not running.
	//
	// Thread: Main
	bool SetTeammateWaitPosition(void* teammate, const Vector3& position) {
		constexpr std::uint32_t kInitialGuardState = 0;

		constexpr std::uint8_t kFollowPackageType = 1;
		constexpr std::uint8_t kGuardPackageType = 14;
		constexpr std::uint8_t kNearCurrentLocationType = 2;

		void* player = GetPlayer();
		void* process = mem::Field<void*>(teammate, kActorProcessOffset);

		if (!player || !process || !IsTeammateWaiting(teammate)) {
			return false;
		}

		void* package = mem::VirtualFunction<GetCurrentPackageFunction>(process, kGetCurrentPackageOffset)(process);

		if (!package || mem::Field<std::uint8_t>(package, kPackageTypeOffset) == kFollowPackageType) {
			return false;
		}

		// Only packages near current location read start location. 
		// Engine resets start location on package start, start location can only be set once the wait package is running.
		void* packageLocation = mem::Field<void*>(package, kPackageLocationOffset);

		if (!packageLocation || mem::Field<std::uint8_t>(packageLocation, 0) != kNearCurrentLocationType) {
			return false;
		}

		void* worldspace = reinterpret_cast<GetWorldspaceFunction>(kGetWorldspaceAddress)(player);
		void* cell = mem::Field<void*>(player, kParentCellOffset);
		const float angle = mem::Field<Vector3>(teammate, kRotationOffset).z;

		reinterpret_cast<SetPackageStartLocationFunction>(kSetPackageStartLocationAddress)(teammate, worldspace, cell, &position, angle);

		// If teammate runs guard package, start guard package over to pick up set position right away.
		// Guard package only starts new path once previous path is complete.
		void* packageData = reinterpret_cast<GetPackageDataFunction>(kGetPackageDataAddress)(process);

		if (packageData && mem::Field<std::uint8_t>(package, kPackageTypeOffset) == kGuardPackageType) {
			mem::Field<std::uint32_t>(packageData, kGuardStateOffset) = kInitialGuardState;
		}

		return true;
	}

	// Runs the given dialog topic on the given teammate.
	// Will play associated voice lines and run result scripts if set.
	//
	// Thread: Main
	void RunTeammateTopic(void* teammate, const char* topicEditorId) {
		constexpr std::uint8_t kTopicType = 0x45;

		constexpr std::size_t kCompanionWheelMenuSize = 0x100;
		constexpr std::uint32_t kNoSoundId = 0xFFFFFFFF;

		void* topic = reinterpret_cast<FindFormFunction>(kLookupByEditorIdAddress)(topicEditorId);

		if (!topic || mem::Field<std::uint8_t>(topic, kFormTypeOffset) != kTopicType) {
			return;
		}

		// Both topic functions belong to companion wheel, but only use teammate, sound, and subtitle fields of companion wheel menu.
		// Empty stand-in menu runs both functions without opening companion wheel.
		alignas(8) std::uint8_t companionWheelMenu[kCompanionWheelMenuSize] = {};

		mem::Field<void*>(companionWheelMenu, kWheelTeammateOffset) = teammate;
		mem::Field<std::uint32_t>(companionWheelMenu, kWheelSoundOffset) = kNoSoundId;

		reinterpret_cast<WheelTopicFunction>(kPlayTopicResponseAddress)(companionWheelMenu, topic);
		reinterpret_cast<WheelTopicFunction>(kRunTopicResultScriptsAddress)(companionWheelMenu, topic);
	}

}
