#include "features/video_device_recovery/video_device_recovery.h"

#include "config/settings.h"
#include "utils/log.h"
#include "utils/memory.h"

#include <Windows.h>
#include <d3d9.h>

#include <cstdint>

namespace sef::video_device_recovery {

	namespace {

		// Result of last device reset. S_FALSE = no reset since recovery frame began
		//
		// Thread: Main
		HRESULT g_resetResult = S_FALSE;

		// Resets video device and records reset result.
		//
		// Thread: Main
		HRESULT __fastcall ResetDevice(IDirect3DDevice9* device, void* /*unusedEdx*/, D3DPRESENT_PARAMETERS* presentParameters) {
			g_resetResult = device->Reset(presentParameters);

			return g_resetResult;
		}

		// Begins off-screen recovery frame for video device. Returns false if recovery frame did not begin.
		//
		// Thread: Main
		bool __fastcall BeginRecoveryFrame(void* renderer) {
			using BeginOffScreenFrameFunction = bool(__thiscall*)(void* renderer);

			constexpr std::uintptr_t kBeginOffScreenFrameAddress = 0x86BA10;
			constexpr std::uintptr_t kFrameStateOffset = 0x200;
			constexpr std::uintptr_t kDeviceOffset = 0x288;
			constexpr std::uintptr_t kDeviceLostOffset = 0x6FC;
			constexpr std::uint32_t kOutsideFrame = 0;

			// Last logged reset result.
			static HRESULT previousResetResult = S_OK;

			auto& frameState = mem::Field<std::uint32_t>(renderer, kFrameStateOffset);

			// If frame is still open, close stale frame to keep further device resets from being blocked.
			if (frameState != kOutsideFrame) {
				MLOG("Video Device Recovery: Stale Frame Closed");
				frameState = kOutsideFrame;
			}

			const HRESULT deviceStatus = mem::Field<IDirect3DDevice9*>(renderer, kDeviceOffset)->TestCooperativeLevel();

			g_resetResult = S_FALSE;

			const bool hasBegun = reinterpret_cast<BeginOffScreenFrameFunction>(kBeginOffScreenFrameAddress)(renderer);

			// If device is not ready for reset, leave recovery to next retry.
			if (deviceStatus != D3DERR_DEVICENOTRESET) {
				return hasBegun;
			}

			if (g_resetResult == D3D_OK) {
				MLOG("Video Device Recovery: Device Restored");
				previousResetResult = S_OK;

				return hasBegun;
			}

			// Engine begins frame even after failed reset, but without Direct3D scene.
			// Device has to be marked as lost for frame to end without scene.
			mem::Field<bool>(renderer, kDeviceLostOffset) = true;

			// Retries run every 50 ms, so only a changed reset result is logged.
			if (g_resetResult == previousResetResult) {
				return hasBegun;
			}

			previousResetResult = g_resetResult;

			if (g_resetResult == S_FALSE) {
				MLOG("Video Device Recovery: Stopped Before Reset");
			}
			else {
				MLOG("Video Device Recovery: Reset Failed, %08X", static_cast<unsigned int>(g_resetResult));
			}

			return hasBegun;
		}

	}

	// Installs hooks for video device recovery. 
	// Returns false if a hook could not be installed.
	//
	// Thread: Main
	bool InstallVideoDeviceRecoveryFeature() {
		constexpr std::uintptr_t kResetAddress = 0xE73AE9;
		constexpr std::uintptr_t kBeginOffScreenFrameCallAddress = 0x86B3C2;

		// mov eax, [edx + 40h] / push ecx / call eax
		constexpr std::uint8_t kResetBytes[] = { 0x8B, 0x42, 0x40, 0x51, 0xFF, 0xD0 };

		// call 86BA10h
		constexpr std::uint8_t kBeginOffScreenFrameCallBytes[] = { 0xE8, 0x49, 0x06, 0x00, 0x00 };

		if (!config::Get().renderer.fixVideoDeviceRecovery) {
			MLOG("Video Device Recovery: Off");

			return true;
		}

		// Reset hook is installed first, as recovery frame relies on recorded reset result.
		if (!mem::ReplaceWithCall(kResetAddress, kResetBytes, sizeof(kResetBytes), reinterpret_cast<void*>(&ResetDevice))) {
			MLOG("Video Device Recovery: Failed, could not find reset call.");

			return false;
		}

		if (!mem::ReplaceWithCall(kBeginOffScreenFrameCallAddress, kBeginOffScreenFrameCallBytes, sizeof(kBeginOffScreenFrameCallBytes), reinterpret_cast<void*>(&BeginRecoveryFrame))) {
			MLOG("Video Device Recovery: Failed, could not find frame call.");

			return false;
		}

		MLOG("Video Device Recovery: Hooks installed.");

		return true;
	}

}
