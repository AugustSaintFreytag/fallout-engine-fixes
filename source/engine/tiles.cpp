#include "engine/tiles.h"

#include "engine/addresses.h"
#include "utils/memory.h"

namespace sef::engine {

	// Returns the numeric value of a tile trait, 0 if unset.
	//
	// Thread: Main
	float GetTileValue(void* tile, std::uint32_t trait) {
		using GetValueFunction = float(__thiscall*)(void*, std::uint32_t);

		return reinterpret_cast<GetValueFunction>(kGetValueAddress)(tile, trait);
	}

	// Returns the string value of a tile trait, null if unset.
	//
	// Thread: Main
	const char* GetTileString(void* tile, std::uint32_t trait) {
		using GetStringFunction = const char*(__thiscall*)(void*, std::uint32_t);

		return reinterpret_cast<GetStringFunction>(kGetStringAddress)(tile, trait);
	}

	// Sets the string value on the given tile for the provided trait.
	//
	// Thread: Main
	void SetTileString(void* tile, std::uint32_t trait, const char* value) {
		using SetStringFunction = void(__thiscall*)(void*, std::uint32_t, const char*, bool clearActions);

		reinterpret_cast<SetStringFunction>(kSetStringAddress)(tile, trait, value, true);
	}

	// Returns the menu for the given tile, null if detached.
	//
	// Thread: Main
	void* GetTileMenu(void* tile) {
		using GetMenuFunction = void*(__thiscall*)(void*);

		return reinterpret_cast<GetMenuFunction>(kGetMenuAddress)(tile);
	}

	// Finds a tile by the given name at any depth below parent tile. Returns null if not found.
	//
	// Thread: Main
	void* FindTileByName(void* parentTile, const char* name) {
		using GetChildByNameFunction = void*(__thiscall*)(void*, const char*);

		return reinterpret_cast<GetChildByNameFunction>(kGetChildByNameAddress)(parentTile, name);
	}

	// Returns direct child tiles of parent tile.
	//
	// Thread: Main
	std::vector<void*> GetChildTiles(void* parentTile) {
		std::vector<void*> childTiles;

		for (void* node = mem::Field<void*>(parentTile, kFirstChildNodeOffset); node; node = mem::Field<void*>(node, kNextNodeOffset)) {
			if (void* childTile = mem::Field<void*>(node, kNodeTileOffset)) {
				childTiles.push_back(childTile);
			}
		}

		return childTiles;
	}

}
