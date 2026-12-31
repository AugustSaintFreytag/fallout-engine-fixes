#include "features/teammate_control/teammate_control.h"

#include "config/settings.h"
#include "engine/addresses.h"
#include "engine/crosshair.h"
#include "engine/input.h"
#include "engine/navmesh.h"
#include "engine/player.h"
#include "engine/sounds.h"
#include "engine/teammates.h"
#include "features/teammate_control/teammate_command_events.h"
#include "features/teammate_control/teammate_commands.h"
#include "features/teammate_control/teammate_prompt.h"
#include "features/teammate_control/teammate_roaming.h"
#include "features/teammate_control/teammate_selection.h"
#include "features/teammate_control/teammate_waiting.h"
#include "utils/log.h"
#include "utils/memory.h"

#include <cstdint>

namespace sef::teammate_control {

	namespace {

		// Library

		// Returns true if teammate use key is viable for commands.
		// Will return false if key has vanilla bindings, menu, or VATS.
		//
		// Thread: Main
		bool CanUseKeyCommand() {
			constexpr std::uint32_t kGameMode = 1;
			constexpr std::uint8_t kPromptControlFlag = 1 << 5;

			void* interfaceManager = mem::Global<void*>(engine::kInterfaceManagerAddress);
			void* player = engine::GetPlayer();

			if (!interfaceManager || !player) {
				return false;
			}

			if (mem::Field<std::uint32_t>(interfaceManager, engine::kCurrentModeOffset) != kGameMode) {
				return false;
			}

			if (mem::Global<std::uint32_t>(engine::kVatsAddress + engine::kVatsModeOffset) != 0) {
				return false;
			}

			if (mem::Field<std::uint8_t>(player, engine::kDisabledControlsOffset) & kPromptControlFlag) {
				return false;
			}

			return !engine::GetCrosshairReference();
		}

		// Handles a teammate use key press events for the given teammate and properties.
		//
		// Thread: Main
		void HandleUseKey(void* aimedTeammate, const engine::Vector3* walkablePosition, bool canRoam) {
			constexpr int kUseControl = 5;

			if (!aimedTeammate && !walkablePosition && !canRoam) {
				return;
			}

			if (!engine::IsControlPressed(kUseControl)) {
				return;
			}

			void* selectedTeammate = GetSelectedTeammate();

			// If selection expired since aim check, there is no teammate left to command.
			if (!selectedTeammate && (canRoam || walkablePosition)) {
				return;
			}

			// If aiming at feet of selected teammate, let teammate roam.
			if (canRoam) {
				RoamTeammate(selectedTeammate);
				SelectTeammate(selectedTeammate);

				return;
			}

			// If there is a position to go to, send selected teammate.
			if (walkablePosition) {
				SendTeammateToPosition(selectedTeammate, *walkablePosition);
				SelectTeammate(selectedTeammate);

				return;
			}

			if (aimedTeammate == selectedTeammate) {
				ToggleTeammateWaiting(aimedTeammate);
			}
			else {
				engine::PlayInterfaceSound("UIVATSMove");
				MLOG("Teammate Control: Selected");
			}

			// Restart selection duration when re-selecting after an issued command.
			SelectTeammate(aimedTeammate);
		}

		// Handles teammate dismiss key press event to clear any teammate selection.
		//
		// Thread: Main
		void HandleDismissKey() {
			// Use already defined grab key to manually dismiss selection.
			constexpr int kGrabControl = 27;

			if (!GetSelectedTeammate() || !engine::IsControlPressed(kGrabControl)) {
				return;
			}

			ClearSelectedTeammate();
			engine::PlayInterfaceSound("UIVATSReady");

			MLOG("Teammate Control: Deselected");
		}

		// Prepares and sets action text for the currently viable teammate control action.
		//
		// Thread: Main
		void PrepareTeammatePrompt(void* aimedTeammate, bool canSendTeammate, bool canRoam) {
			if (canRoam) {
				UpdateTeammatePrompt(GetSelectedTeammate(), "Roam");
				return;
			}

			if (canSendTeammate) {
				UpdateTeammatePrompt(GetSelectedTeammate(), "Go Here");
				return;
			}

			if (!aimedTeammate) {
				UpdateTeammatePrompt(nullptr, nullptr);
				return;
			}

			const char* actionText = "Command";

			if (aimedTeammate == GetSelectedTeammate()) {
				actionText = "Wait";

				if (engine::IsTeammateWaiting(aimedTeammate)) {
					actionText = "Follow";
				}
			}

			UpdateTeammatePrompt(aimedTeammate, actionText);
		}

	}

	// Installs teammate control feature and hooks.
	// Returns false if events could not be registered.
	//
	// Thread: Main
	bool InstallTeammateControlFeature(const NVSEEventManagerInterface* eventInterface) {
		const config::CompanionSettings& settings = config::Get().companions;

		if (!settings.enableTeammateControl) {
			MLOG("Teammate Control: Disabled.");
			return true;
		}

		if (!InstallTeammateWaitingHooks()) {
			MLOG("Error: Could not install waiting hooks of Teammate Control.");
		}

		MLOG("Teammate Control: Installed, distance %.0f, selection duration %.1f s", settings.teammateCommandDistance, settings.teammateSelectionDuration);

		return RegisterDistantCommandEvent(eventInterface);
	}

	// Handles main loop and game load messages for teammate control.
	//
	// Thread: Main
	void HandleMainLoopMessage(NVSEMessagingInterface::Message* message) {
		static bool couldUseKeyCommand = false;

		const config::CompanionSettings& settings = config::Get().companions;

		if (!settings.enableTeammateControl) {
			return;
		}

		if (message->type == NVSEMessagingInterface::kMessage_PreLoadGame || message->type == NVSEMessagingInterface::kMessage_ExitToMainMenu) {
			ClearSelectedTeammate();
			UpdateControlledTeammate(true);
			return;
		}

		if (message->type != NVSEMessagingInterface::kMessage_MainGameLoop) {
			return;
		}

		UpdateControlledTeammate(false);

		const bool canUseKeyCommand = CanUseKeyCommand();

		// Let vanilla logic handle key press first; if handled, we step back and ignore.
		const bool canHandleKeys = canUseKeyCommand && couldUseKeyCommand;
		couldUseKeyCommand = canUseKeyCommand;

		if (canHandleKeys) {
			HandleDismissKey();
		}

		void* targetTeammate = nullptr;
		engine::Vector3 walkablePosition = {};

		bool canSendTeammate = false;
		bool canRoam = false;

		if (canUseKeyCommand) {
			targetTeammate = engine::FindAimedTeammate(settings.teammateCommandDistance);
			void* selectedTeammate = GetSelectedTeammate();

			// If a teammate is selected and aim target is not another teammate, try lower section of teammate, then ground.
			if (selectedTeammate && (!targetTeammate || targetTeammate == selectedTeammate) && engine::CanCommandTeammate(selectedTeammate)) {
				engine::Vector3 aimedPosition = {};
				bool isAimingAtFeet = false;

				if (targetTeammate) {
					isAimingAtFeet = engine::IsAimingAtFeet(selectedTeammate, nullptr);
					aimedPosition = mem::Field<engine::Vector3>(selectedTeammate, engine::kPositionOffset);
					canSendTeammate = isAimingAtFeet;
				}
				else if (engine::FindAimedPosition(settings.teammateCommandDistance, aimedPosition)) {
					isAimingAtFeet = engine::IsAimingAtFeet(selectedTeammate, &aimedPosition);
					canSendTeammate = true;
				}

				canRoam = isAimingAtFeet && !IsTeammateRoaming(selectedTeammate);

				// If teammate already roams, feet count as ground, sending teammate to wait where they stand.
				canSendTeammate = canSendTeammate && !canRoam && engine::FindWalkablePosition(aimedPosition, walkablePosition);
			}
		}

		if (canHandleKeys) {
			const engine::Vector3* usablePosition = nullptr;

			if (canSendTeammate) {
				usablePosition = &walkablePosition;
			}

			HandleUseKey(targetTeammate, usablePosition, canRoam);
		}

		PrepareTeammatePrompt(targetTeammate, canSendTeammate, canRoam);
	}

}
