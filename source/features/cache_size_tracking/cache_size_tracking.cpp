#include "features/cache_size_tracking/cache_size_tracking.h"

#include "config/settings.h"
#include "utils/log.h"
#include "utils/memory.h"

#include <cstddef>
#include <cstdint>

namespace sef::cache_size_tracking {

	namespace {

		// Subtracts size of evicted sound from cache size, if sound size was counted.
		//
		// Thread: Audio
		void __fastcall SubtractCountedSoundSize(void* audioManager, void* sound) {
			constexpr std::uintptr_t kSoundFlagsOffset = 0x8;
			constexpr std::uintptr_t kSoundSizeOffset = 0x14C;
			constexpr std::uintptr_t kCacheSizeOffset = 0xA0;
			constexpr std::uint32_t kUncountedSoundFlag = 0x20000000;

			// If sound has uncounted sound flag, do not remove its size from tally.
			if (mem::Field<std::uint32_t>(sound, kSoundFlagsOffset) & kUncountedSoundFlag) {
				return;
			}

			mem::Field<std::uint32_t>(audioManager, kCacheSizeOffset) -= mem::Field<std::uint32_t>(sound, kSoundSizeOffset);
		}

	}

	// Installs hook for cache size tracking.
	//
	// Thread: Main
	bool InstallCacheSizeTrackingFeature() {
		constexpr std::uintptr_t kSubtractSizeAddress = 0xADD138;
		constexpr std::size_t kNumberOfSubtractSizeBytes = 39;

		// Original instructions subtracting sound size from cache size.
		constexpr std::uint8_t kSubtractSizeBytes[kNumberOfSubtractSizeBytes] = {
			0x8B, 0x55, 0xF4, 0x8B, 0x82, 0x4C, 0x01, 0x00, 0x00, 0x89, 0x45, 0x84,
			0x8B, 0x8D, 0x70, 0xFF, 0xFF, 0xFF, 0x8B, 0x91, 0xA0, 0x00, 0x00, 0x00,
			0x2B, 0x55, 0x84, 0x8B, 0x85, 0x70, 0xFF, 0xFF, 0xFF, 0x89, 0x90, 0xA0,
			0x00, 0x00, 0x00
		};

		// Instructions passing audio manager and evicted sound to hook: mov ecx, [ebp-90h], mov edx, [ebp-0Ch].
		constexpr std::uint8_t kArgumentBytes[] = { 0x8B, 0x8D, 0x70, 0xFF, 0xFF, 0xFF, 0x8B, 0x55, 0xF4 };

		if (!config::Get().audioCache.fixCacheSizeTracking) {
			MLOG("Cache Size Tracking: Disabled.");
			return true;
		}

		if (!mem::ReplaceWithCallAfterBytes(kSubtractSizeAddress, kSubtractSizeBytes, kNumberOfSubtractSizeBytes, kArgumentBytes, sizeof(kArgumentBytes), reinterpret_cast<void*>(&SubtractCountedSoundSize))) {
			MLOG("Cache Size Tracking: Failed, could not find subtraction.");
			return false;
		}

		MLOG("Cache Size Tracking: Hook installed.");
		return true;
	}

}
