#pragma once

#include <cstdint>
#include <vector>

namespace sef::engine {

	// Trait id of tile id.
	constexpr std::uint32_t kTraitId = 0xFAA;

	// Trait id of list index.
	constexpr std::uint32_t kTraitListIndex = 0xFAC;

	// Trait id of string.
	constexpr std::uint32_t kTraitString = 0xFC4;

	// Trait id of image filename.
	constexpr std::uint32_t kTraitFilename = 0xFCC;

	// Trait id of mouseover sound editor id.
	constexpr std::uint32_t kTraitMouseoverSound = 0xFE8;

	// Trait id of texture atlas.
	constexpr std::uint32_t kTraitTextureAtlas = 0xFF9;

	// Trait id of current page of menu or subpage container.
	constexpr std::uint32_t kTraitPage = 0x1004;

	float GetTileValue(void* tile, std::uint32_t trait);

	const char* GetTileString(void* tile, std::uint32_t trait);

	void SetTileString(void* tile, std::uint32_t trait, const char* value);

	void* GetTileMenu(void* tile);

	void* FindTileByName(void* parentTile, const char* name);

	std::vector<void*> GetChildTiles(void* parentTile);

}
