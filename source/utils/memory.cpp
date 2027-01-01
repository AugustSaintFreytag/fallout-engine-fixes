#include "utils/memory.h"

#include <Windows.h>

#include <algorithm>
#include <cstring>

namespace sef::mem {

	// Patches code bytes at address with replacement bytes.
	// Bails and returns false on byte mismatch.
	//
	// Thread: Main
	bool PatchBytes(std::uintptr_t address, const std::uint8_t* expectedBytes, const std::uint8_t* replacementBytes, std::size_t numberOfBytes) {
		auto* code = reinterpret_cast<std::uint8_t*>(address);

		// If code bytes differ from expected bytes, leave patch of other plugin in place.
		if (std::memcmp(code, expectedBytes, numberOfBytes) != 0) {
			return false;
		}

		DWORD previousProtection = 0;

		if (!VirtualProtect(code, numberOfBytes, PAGE_EXECUTE_READWRITE, &previousProtection)) {
			return false;
		}

		std::memcpy(code, replacementBytes, numberOfBytes);
		VirtualProtect(code, numberOfBytes, previousProtection, &previousProtection);
		FlushInstructionCache(GetCurrentProcess(), code, numberOfBytes);

		return true;
	}

	// Replaces instructions at address with leading bytes and call to target function, padded with NOPs.
	// Bails and returns false on byte mismatch.
	//
	// Thread: Main
	bool ReplaceWithCallAfterBytes(std::uintptr_t address, const std::uint8_t* expectedBytes, std::size_t numberOfBytes, const std::uint8_t* leadingBytes, std::size_t numberOfLeadingBytes, void* targetFunction) {
		constexpr std::uint8_t kCallOpcode = 0xE8;
		constexpr std::uint8_t kNopOpcode = 0x90;
		constexpr std::size_t kCallSize = 5;
		constexpr std::size_t kMaxNumberOfBytes = 64;

		if (numberOfBytes < numberOfLeadingBytes + kCallSize || numberOfBytes > kMaxNumberOfBytes) {
			return false;
		}

		std::uint8_t replacementBytes[kMaxNumberOfBytes];
		const std::uintptr_t nextInstruction = address + numberOfLeadingBytes + kCallSize;
		const auto relativeTarget = static_cast<std::int32_t>(reinterpret_cast<std::uintptr_t>(targetFunction) - nextInstruction);

		std::memset(replacementBytes, kNopOpcode, numberOfBytes);
		std::copy_n(leadingBytes, numberOfLeadingBytes, replacementBytes);
		replacementBytes[numberOfLeadingBytes] = kCallOpcode;
		std::memcpy(replacementBytes + numberOfLeadingBytes + 1, &relativeTarget, sizeof(relativeTarget));

		return PatchBytes(address, expectedBytes, replacementBytes, numberOfBytes);
	}

	// Replaces instructions at address with call to target function, padded with NOPs.
	// Bails and returns false on byte mismatch.
	//
	// Thread: Main
	bool ReplaceWithCall(std::uintptr_t address, const std::uint8_t* expectedBytes, std::size_t numberOfBytes, void* targetFunction) {
		return ReplaceWithCallAfterBytes(address, expectedBytes, numberOfBytes, nullptr, 0, targetFunction);
	}

	// Redirects call at address to replacement function.
	// Returns previous call target, or 0 if instruction is not a call.
	//
	// Thread: Main
	std::uintptr_t RedirectCall(std::uintptr_t callAddress, void* replacementFunction) {
		constexpr std::uint8_t kCallOpcode = 0xE8;
		constexpr std::size_t kCallSize = 5;

		auto* instruction = reinterpret_cast<std::uint8_t*>(callAddress);

		if (instruction[0] != kCallOpcode) {
			return 0;
		}

		auto* relativeTarget = reinterpret_cast<std::int32_t*>(callAddress + 1);
		const std::uintptr_t nextInstruction = callAddress + kCallSize;

		// Previous target may belong to other plugin, returned to keep call chain intact.
		const std::uintptr_t previousTarget = nextInstruction + *relativeTarget;

		DWORD previousProtection = 0;

		if (!VirtualProtect(relativeTarget, sizeof(std::int32_t), PAGE_EXECUTE_READWRITE, &previousProtection)) {
			return 0;
		}

		*relativeTarget = static_cast<std::int32_t>(reinterpret_cast<std::uintptr_t>(replacementFunction) - nextInstruction);
		VirtualProtect(relativeTarget, sizeof(std::int32_t), previousProtection, &previousProtection);
		FlushInstructionCache(GetCurrentProcess(), instruction, kCallSize);

		return previousTarget;
	}

}
