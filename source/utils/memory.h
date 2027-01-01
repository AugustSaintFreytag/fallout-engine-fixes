#pragma once

#include <cstddef>
#include <cstdint>

namespace sef::mem {

	// Returns reference to field of engine object at byte offset.
	template <typename T>
	inline T& Field(void* base, std::uintptr_t offset) {
		return *reinterpret_cast<T*>(reinterpret_cast<std::uintptr_t>(base) + offset);
	}

	// Returns global value at fixed address.
	template <typename T>
	inline T Global(std::uintptr_t address) {
		return *reinterpret_cast<T*>(address);
	}

	// Returns virtual function of engine object at vtable offset.
	template <typename Function>
	inline Function VirtualFunction(void* object, std::uintptr_t vtableOffset) {
		void* vtable = Field<void*>(object, 0);

		return Field<Function>(vtable, vtableOffset);
	}

	bool PatchBytes(std::uintptr_t address, const std::uint8_t* expectedBytes, const std::uint8_t* replacementBytes, std::size_t numberOfBytes);

	std::uintptr_t RedirectCall(std::uintptr_t callAddress, void* replacementFunction);

	bool ReplaceWithCallAfterBytes(std::uintptr_t address, const std::uint8_t* expectedBytes, std::size_t numberOfBytes, const std::uint8_t* leadingBytes, std::size_t numberOfLeadingBytes, void* targetFunction);

	bool ReplaceWithCall(std::uintptr_t address, const std::uint8_t* expectedBytes, std::size_t numberOfBytes, void* targetFunction);

}
