#include "engine/navmesh.h"

#include "engine/addresses.h"
#include "engine/player.h"
#include "utils/memory.h"

#include <cstdint>

namespace sef::engine {

	namespace {

		// Maximum distance between position and walkable position, in game units.
		constexpr float kMaximumWalkableDistance = 200.0f;

	}

	// Finds the nearest reachable via walking position on the navmesh from the given position. 
	// Returns false if not reachable or found.
	//
	// Thread: Main
	bool FindWalkablePosition(const Vector3& position, Vector3& walkablePosition) {
		using GetWorldspaceFunction = void*(__thiscall*)(void* reference);
		using FindClosestPathingPointFunction = bool(__cdecl*)(void* worldspace, void* cell, const Vector3* position, Vector3* closestPosition);

		void* player = GetPlayer();

		if (!player) {
			return false;
		}

		void* cell = mem::Field<void*>(player, kParentCellOffset);

		if (!cell) {
			return false;
		}

		void* worldspace = reinterpret_cast<GetWorldspaceFunction>(kGetWorldspaceAddress)(player);
		Vector3 closestPosition = {};

		if (!reinterpret_cast<FindClosestPathingPointFunction>(kFindClosestPathingPointAddress)(worldspace, cell, &position, &closestPosition)) {
			return false;
		}

		const float distanceX = closestPosition.x - position.x;
		const float distanceY = closestPosition.y - position.y;
		const float distanceZ = closestPosition.z - position.z;
		const float squaredDistance = distanceX * distanceX + distanceY * distanceY + distanceZ * distanceZ;

		// If walkable position is far from position, reject walkable position. Engine accepts any distance, so aiming at cliff or roof could pick distant walkable position.
		if (squaredDistance > kMaximumWalkableDistance * kMaximumWalkableDistance) {
			return false;
		}

		walkablePosition = closestPosition;

		return true;
	}

}
