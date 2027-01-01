#include "engine/crosshair.h"

#include "engine/addresses.h"
#include "engine/player.h"
#include "engine/teammates.h"
#include "engine/types.h"
#include "utils/memory.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace sef::engine {

	namespace {

		// Library

		struct ViewRay {
			Vector3 origin;
			Vector3 direction;
		};

		// Reads the current view ray of the player camera.
		// Returns false if there is no camera to orient by.
		//
		// Thread: Main
		bool GetViewRay(ViewRay& viewRay) {
			void* sceneGraph = mem::Global<void*>(kSceneGraphAddress);

			if (!sceneGraph) {
				return false;
			}

			void* camera = mem::Field<void*>(sceneGraph, kCameraOffset);

			if (!camera) {
				return false;
			}

			// Use first column of camera rotation as view direction.
			const float* cameraRotation = &mem::Field<float>(camera, kCameraRotationOffset);

			viewRay.origin = mem::Field<Vector3>(camera, kCameraPositionOffset);
			viewRay.direction = { cameraRotation[0], cameraRotation[3], cameraRotation[6] };

			return true;
		}

		// Returns a point at the given distance along the provided view ray.
		//
		// Thread: Main
		Vector3 GetPointAlongRay(const ViewRay& viewRay, float distance) {
			return {
				viewRay.origin.x + viewRay.direction.x * distance,
				viewRay.origin.y + viewRay.direction.y * distance,
				viewRay.origin.z + viewRay.direction.z * distance
			};
		}

		// Reads the current collision filter active for the player. 
		// Returns false if player has no character body.
		//
		// Thread: Main
		bool GetPlayerCollisionFilter(std::uint32_t& collisionFilter) {
			void* player = GetPlayer();

			if (!player) {
				return false;
			}

			void* process = mem::Field<void*>(player, kActorProcessOffset);

			if (!process) {
				return false;
			}

			void* characterController = mem::Field<void*>(process, kCharacterControllerOffset);

			if (!characterController) {
				return false;
			}

			void* characterProxy = mem::Field<void*>(characterController, kCharacterProxyOffset);

			if (!characterProxy) {
				return false;
			}

			void* characterBody = mem::Field<void*>(characterProxy, kCharacterBodyOffset);

			if (!characterBody) {
				return false;
			}

			collisionFilter = mem::Field<std::uint32_t>(characterBody, kCollisionFilterOffset);

			return true;
		}

		// Casts ray from start to end. Returns false if ray could not be cast, and hit fraction is 1 if nothing is hit.
		//
		// Thread: Main
		bool CastRay(const Vector3& start, const Vector3& end, float& hitFraction, void*& hitReference) {
			constexpr std::uint32_t kCollisionGroupMask = 0xFFFF0000;
			constexpr std::uint32_t kProjectileLayer = 6;
			constexpr std::uint32_t kNoShapeKey = 0xFFFFFFFF;
			constexpr float kPhysicsUnitsPerGameUnit = 0.142875f;

			void* world = mem::Global<void*>(kWorldAddress);
			std::uint32_t playerCollisionFilter = 0;

			if (!world || !GetPlayerCollisionFilter(playerCollisionFilter)) {
				return false;
			}

			// Pick properties

			PickProperties pick = {};

			pick.start[0] = start.x * kPhysicsUnitsPerGameUnit;
			pick.start[1] = start.y * kPhysicsUnitsPerGameUnit;
			pick.start[2] = start.z * kPhysicsUnitsPerGameUnit;
			
			pick.end[0] = end.x * kPhysicsUnitsPerGameUnit;
			pick.end[1] = end.y * kPhysicsUnitsPerGameUnit;
			pick.end[2] = end.z * kPhysicsUnitsPerGameUnit;
			
			pick.hitFraction = 1.0f;
			pick.hitShapeKey = kNoShapeKey;
			pick.hitSubshapeKey = kNoShapeKey;

			// Share collision group with player to keep ray from hitting player.
			pick.collisionFilter = (playerCollisionFilter & kCollisionGroupMask) | kProjectileLayer;

			void* hitNode = reinterpret_cast<PickFunction>(kPickAddress)(world, &pick, true);

			hitFraction = pick.hitFraction;
			hitReference = nullptr;

			if (pick.hitFraction < 1.0f) {
				hitReference = reinterpret_cast<FindReferenceForNodeFunction>(kFindReferenceForNodeAddress)(hitNode);
			}

			return true;
		}

		// Finds an aim point on the body of the given teammate, as distance along the given view ray and share of body height.
		// Returns false if view ray misses body.
		//
		// Thread: Main
		bool FindAimPointOnBody(void* teammate, const ViewRay& viewRay, float& aimDistance, float& heightShare) {
			constexpr float kAimMargin = 16.0f;

			// Actor bounds will follow pose, e.g. sneaking. 
			// Bounds are relative to actor position, unscaled.

			Vector3 boundMinimum = {};
			Vector3 boundMaximum = {};

			reinterpret_cast<GetBoundFunction>(kGetBoundMinimumAddress)(teammate, &boundMinimum);
			reinterpret_cast<GetBoundFunction>(kGetBoundMaximumAddress)(teammate, &boundMaximum);

			const float scale = reinterpret_cast<GetScaleFunction>(kGetScaleAddress)(teammate);
			const float bottom = boundMinimum.z * scale;
			const float top = boundMaximum.z * scale;

			// If teammate is unloaded, count as miss.
			if (top <= bottom) {
				return false;
			}

			// Body counts as upright capsule. Radius ignores rotation, so long creatures get wide capsule.
			const float radius = std::max({ -boundMinimum.x, boundMaximum.x, -boundMinimum.y, boundMaximum.y }) * scale;
			const float middle = (bottom + top) * 0.5f;
			const float axisBottom = std::min(bottom + radius, middle);
			const float axisTop = std::max(top - radius, middle);

			const Vector3& position = mem::Field<Vector3>(teammate, kPositionOffset);
			const Vector3& direction = viewRay.direction;

			const Vector3 offset = {
				viewRay.origin.x - position.x,
				viewRay.origin.y - position.y,
				viewRay.origin.z - position.z
			};

			// Find closest points between view ray and capsule axis.
			const float offsetAlongView = direction.x * offset.x + direction.y * offset.y + direction.z * offset.z;
			const float horizontalShare = 1.0f - direction.z * direction.z;
			float axisHeight = offset.z;

			// If looking straight up or down, any height works, use camera height.
			if (horizontalShare > 0.0001f) {
				axisHeight = (offset.z - direction.z * offsetAlongView) / horizontalShare;
			}

			axisHeight = std::clamp(axisHeight, axisBottom, axisTop);
			aimDistance = axisHeight * direction.z - offsetAlongView;

			// If body is behind camera, view ray always misses body.
			if (aimDistance <= 0.0f) {
				return false;
			}

			heightShare = (offset.z + direction.z * aimDistance - bottom) / (top - bottom);

			const float missX = offset.x + direction.x * aimDistance;
			const float missY = offset.y + direction.y * aimDistance;
			const float missZ = offset.z + direction.z * aimDistance - axisHeight;
			const float reach = radius + kAimMargin;

			return missX * missX + missY * missY + missZ * missZ <= reach * reach;
		}

	}

	// Returns the reference under the crosshair within activation range. 
	// Returns null if no reference is found.
	//
	// Thread: Main
	void* GetCrosshairReference() {
		void* interfaceManager = mem::Global<void*>(kInterfaceManagerAddress);

		if (!interfaceManager) {
			return nullptr;
		}

		return mem::Field<void*>(interfaceManager, kCrosshairReferenceOffset);
	}

	// Finds a teammate that is visible and commandable by aim position, up to maximum distance. 
	// Returns null if no teammate can be found.
	//
	// Thread: Main
	void* FindAimedTeammate(float maximumDistance) {
		ViewRay viewRay = {};

		if (!GetViewRay(viewRay)) {
			return nullptr;
		}

		void* aimedTeammate = nullptr;
		float aimedDistance = maximumDistance;

		// Checks run from cheap to expensive. Without teammate in view, no ray is cast.
		for (TeammateListNode* node = GetTeammateList(); node; node = node->next) {
			void* teammate = node->teammate;

			if (!teammate) {
				continue;
			}

			const Vector3& position = mem::Field<Vector3>(teammate, kPositionOffset);

			const float distanceX = position.x - viewRay.origin.x;
			const float distanceY = position.y - viewRay.origin.y;
			const float distanceZ = position.z - viewRay.origin.z;

			if (distanceX * distanceX + distanceY * distanceY + distanceZ * distanceZ > maximumDistance * maximumDistance) {
				continue;
			}

			float aimDistance = 0.0f;
			float heightShare = 0.0f;

			// If view misses body, or closer teammate is in view, skip teammate.
			if (!FindAimPointOnBody(teammate, viewRay, aimDistance, heightShare) || aimDistance > aimedDistance) {
				continue;
			}

			if (!CanCommandTeammate(teammate)) {
				continue;
			}

			aimedTeammate = teammate;
			aimedDistance = aimDistance;
		}

		if (!aimedTeammate) {
			return nullptr;
		}

		const Vector3 aimPoint = GetPointAlongRay(viewRay, aimedDistance);

		float hitFraction = 1.0f;
		void* hitReference = nullptr;

		if (!CastRay(viewRay.origin, aimPoint, hitFraction, hitReference)) {
			return nullptr;
		}

		// If ray hits anything besides aimed teammate, treat aimed teammate as hidden.
		if (hitFraction < 1.0f && hitReference != aimedTeammate) {
			return nullptr;
		}

		return aimedTeammate;
	}

	// Finds the living actor player aims at, except for teammates, beyond activation range and up to maximum distance.
	// Returns null if no actor can be found.
	//
	// Thread: Main
	void* FindAimedActor(float maximumDistance) {
		const float activationDistance = static_cast<float>(mem::Global<int>(kActivatePickLengthAddress + kSettingValueOffset));
		ViewRay viewRay = {};

		if (maximumDistance <= activationDistance || !GetViewRay(viewRay)) {
			return nullptr;
		}

		const Vector3 end = GetPointAlongRay(viewRay, maximumDistance);

		float hitFraction = 1.0f;
		void* hitReference = nullptr;

		if (!CastRay(viewRay.origin, end, hitFraction, hitReference)) {
			return nullptr;
		}

		if (!hitReference || maximumDistance * hitFraction <= activationDistance) {
			return nullptr;
		}

		if (!mem::VirtualFunction<IsActorFunction>(hitReference, kIsActorOffset)(hitReference)) {
			return nullptr;
		}

		if (IsTeammate(hitReference) || mem::VirtualFunction<bool(__thiscall*)(void*, bool)>(hitReference, kIsDeadOffset)(hitReference, false)) {
			return nullptr;
		}

		return hitReference;
	}

	// Returns true if player aims at the feet of the given teammate.
	// Checks the lower area of the body, or the ground nearby if an aimed position is given.
	//
	// Thread: Main
	bool IsAimingAtFeet(void* teammate, const Vector3* aimedPosition) {
		constexpr float kLowerAreaShare = 0.25f;
		constexpr float kFeetRadius = 128.0f;

		if (aimedPosition) {
			const Vector3& position = mem::Field<Vector3>(teammate, kPositionOffset);

			const float distanceX = aimedPosition->x - position.x;
			const float distanceY = aimedPosition->y - position.y;
			const float distanceZ = aimedPosition->z - position.z;

			return distanceX * distanceX + distanceY * distanceY + distanceZ * distanceZ <= kFeetRadius * kFeetRadius;
		}

		ViewRay viewRay = {};
		float aimDistance = 0.0f;
		float heightShare = 0.0f;

		if (!GetViewRay(viewRay) || !FindAimPointOnBody(teammate, viewRay, aimDistance, heightShare)) {
			return false;
		}

		return heightShare <= kLowerAreaShare;
	}

	// Finds position on terrain or objects player aims at, up to maximum distance. 
	// Returns false if not found, or if aim is on actor.
	//
	// Thread: Main
	bool FindAimedPosition(float maximumDistance, Vector3& aimedPosition) {
		ViewRay viewRay = {};

		if (!GetViewRay(viewRay)) {
			return false;
		}

		const Vector3 end = GetPointAlongRay(viewRay, maximumDistance);

		float hitFraction = 1.0f;
		void* hitReference = nullptr;

		if (!CastRay(viewRay.origin, end, hitFraction, hitReference) || hitFraction >= 1.0f) {
			return false;
		}

		// If aiming at actor, assume player means actor rather than ground.
		if (hitReference && mem::VirtualFunction<IsActorFunction>(hitReference, kIsActorOffset)(hitReference)) {
			return false;
		}

		aimedPosition = GetPointAlongRay(viewRay, maximumDistance * hitFraction);

		return true;
	}

}
