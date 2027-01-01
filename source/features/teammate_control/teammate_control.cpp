#include "features/teammate_control/teammate_control.h"

#include "config/settings.h"
#include "engine/addresses.h"
#include "engine/crosshair.h"
#include "engine/input.h"
#include "engine/navmesh.h"
#include "engine/player.h"
#include "engine/sounds.h"
#include "engine/teammates.h"
#include "engine/types.h"
#include "features/teammate_control/teammate_attacking.h"
#include "features/teammate_control/teammate_command_events.h"
#include "features/teammate_control/teammate_commands.h"
#include "features/teammate_control/teammate_prompt.h"
#include "features/teammate_control/teammate_roaming.h"
#include "features/teammate_control/teammate_selection.h"
#include "features/teammate_control/teammate_waiting.h"
#include "utils/log.h"
#include "utils/memory.h"

#include <cstddef>
#include <cstdint>

namespace sef::teammate_control {

	namespace {

		// Library

		// Volume of sounds for selecting and deselecting teammates, as share of vanilla volume.
		constexpr float kTeammateSelectionVolume = 0.75f;

		// Previous targets of calls for the no activation sound.
		//
		// Thread: Main
		std::uintptr_t g_previousGetNoActivationSound[2] = {};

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
		void HandleUseKey(void* aimedTeammate, void* attackTarget, const engine::Vector3* walkablePosition, bool canRoam, bool canToggleEngagement, bool canToggleFollowDistance) {
			constexpr int kUseControl = 5;

			if (!aimedTeammate && !attackTarget && !walkablePosition && !canRoam && !canToggleFollowDistance) {
				return;
			}

			if (!engine::IsControlPressed(kUseControl)) {
				return;
			}

			void* selectedTeammate = GetSelectedTeammate();

			// If selection expired since aim check, there is no teammate left to command.
			if (!selectedTeammate && (attackTarget || canRoam || walkablePosition || canToggleFollowDistance)) {
				return;
			}

			// If aiming down sights at an actor, let teammate attack.
			if (attackTarget) {
				SendTeammateToAttack(selectedTeammate, attackTarget);
				SelectTeammate(selectedTeammate);

				return;
			}

			// If modifier key is held while aiming at ground or feet, toggle follow distance.
			if (canToggleFollowDistance) {
				ToggleTeammateFollowDistance(selectedTeammate);
				SelectTeammate(selectedTeammate);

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
				if (canToggleEngagement) {
					ToggleTeammateEngagement(aimedTeammate);
				}
				else {
					ToggleTeammateWaiting(aimedTeammate);
				}
			}
			else {
				engine::PlayInterfaceSound("UIVATSMove", kTeammateSelectionVolume);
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
			engine::PlayInterfaceSound("UIVATSReady", kTeammateSelectionVolume);

			MLOG("Teammate Control: Deselected");
		}

		// Prepares and sets action text for the currently viable teammate control action.
		//
		// Thread: Main
		void PrepareTeammatePrompt(void* aimedTeammate, void* attackTarget, bool canSendTeammate, bool canRoam, bool canToggleEngagement, bool canToggleFollowDistance) {
			if (attackTarget) {
				UpdateTeammatePrompt(GetSelectedTeammate(), "Attack");
				return;
			}

			if (canToggleFollowDistance) {
				const char* followDistanceText = "Back Up";

				if (engine::IsTeammateFollowingLong(GetSelectedTeammate())) {
					followDistanceText = "Closer";
				}

				UpdateTeammatePrompt(GetSelectedTeammate(), followDistanceText);
				return;
			}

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

			if (canToggleEngagement) {
				const char* engagementText = "Passive";

				if (engine::IsTeammatePassive(aimedTeammate)) {
					engagementText = "Aggressive";
				}

				UpdateTeammatePrompt(aimedTeammate, engagementText);
				return;
			}

			const char* actionText = "Command";

			if (aimedTeammate == GetSelectedTeammate()) {
				actionText = "Wait";

				if (engine::IsTeammateWaiting(aimedTeammate) || IsTeammateAttacking(aimedTeammate)) {
					actionText = "Follow";
				}
			}

			UpdateTeammatePrompt(aimedTeammate, actionText);
		}

		// Returns the no activation sound, or null if the use key commands a teammate.
		//
		// Thread: Main
		template <std::size_t callIndex>
		void* __cdecl GetNoActivationSoundHook() {
			const config::CompanionSettings& settings = config::Get().companions;
			const float commandDistance = settings.teammateCommandDistance;
			void* noActivationSound = reinterpret_cast<engine::GetNoActivationSoundFunction>(g_previousGetNoActivationSound[callIndex])();

			if (!CanUseKeyCommand()) {
				return noActivationSound;
			}

			// If aiming at a teammate, use key selects or commands, skip sound.
			if (engine::FindAimedTeammate(commandDistance)) {
				return nullptr;
			}

			void* selectedTeammate = GetSelectedTeammate();
			engine::Vector3 aimedPosition = {};

			if (!selectedTeammate || !engine::CanCommandTeammate(selectedTeammate)) {
				return noActivationSound;
			}

			// If aiming down sights at an actor, use key lets teammate attack, skip sound.
			if (engine::IsAimingDownSights() && engine::FindAimedActor(settings.teammateAttackDistance)) {
				return nullptr;
			}

			if (!engine::FindAimedPosition(commandDistance, aimedPosition)) {
				return noActivationSound;
			}

			// If aiming at ground near feet, use key lets teammate roam, skip sound.
			if (engine::IsAimingAtFeet(selectedTeammate, &aimedPosition) && !IsTeammateRoaming(selectedTeammate)) {
				return nullptr;
			}

			// If modifier key is held, use key toggles follow distance on any ground, skip sound.
			if (engine::IsKeyHeld(settings.teammateModifierKey) && engine::HasTeammateFollowDistance(selectedTeammate)) {
				return nullptr;
			}

			engine::Vector3 walkablePosition = {};

			// If aiming at walkable ground, use key sends teammate there, skip sound.
			if (engine::FindWalkablePosition(aimedPosition, walkablePosition)) {
				return nullptr;
			}

			return noActivationSound;
		}

		// Installs hooks for the no activation sound.
		// Returns false if a hook could not be installed.
		//
		// Thread: Main
		bool InstallActivationSoundHooks() {
			g_previousGetNoActivationSound[0] = mem::RedirectCall(engine::kGetNoActivationSoundCallAddresses[0], reinterpret_cast<void*>(&GetNoActivationSoundHook<0>));
			g_previousGetNoActivationSound[1] = mem::RedirectCall(engine::kGetNoActivationSoundCallAddresses[1], reinterpret_cast<void*>(&GetNoActivationSoundHook<1>));

			return g_previousGetNoActivationSound[0] && g_previousGetNoActivationSound[1];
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
			MLOG("Error: Could not install waiting hooks of teammate control.");
		}

		if (!InstallRoamingHook()) {
			MLOG("Error: Could not install roaming hook of teammate control.");
		}

		if (!InstallAttackingHook()) {
			MLOG("Error: Could not install attacking hook of teammate control.");
		}

		if (!InstallActivationSoundHooks()) {
			MLOG("Error: Could not install activation sound hooks of teammate control.");
		}

		MLOG("Teammate Control: Installed, distance %.0f, selection duration %.1fs.", settings.teammateCommandDistance, settings.teammateSelectionDuration);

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
			UpdateRoamingTeammates(true);
			UpdateAttackingTeammates(true);
			return;
		}

		if (message->type != NVSEMessagingInterface::kMessage_MainGameLoop) {
			return;
		}

		UpdateControlledTeammate(false);
		UpdateRoamingTeammates(false);
		UpdateAttackingTeammates(false);

		const bool canUseKeyCommand = CanUseKeyCommand();

		// Let vanilla logic handle key press first; if handled, we step back and ignore.
		const bool canHandleKeys = canUseKeyCommand && couldUseKeyCommand;
		couldUseKeyCommand = canUseKeyCommand;

		if (canHandleKeys) {
			HandleDismissKey();
		}

		void* targetTeammate = nullptr;
		void* attackTarget = nullptr;
		engine::Vector3 walkablePosition = {};

		bool canSendTeammate = false;
		bool canRoam = false;
		bool canToggleEngagement = false;
		bool canToggleFollowDistance = false;

		if (canUseKeyCommand) {
			targetTeammate = engine::FindAimedTeammate(settings.teammateCommandDistance);
			void* selectedTeammate = GetSelectedTeammate();

			if (selectedTeammate && engine::IsAimingDownSights()) {
				// Keep selection while aiming, lining up a distant target takes time.
				ExtendTeammateSelection();

				if (!targetTeammate && engine::CanCommandTeammate(selectedTeammate)) {
					attackTarget = engine::FindAimedActor(settings.teammateAttackDistance);
				}
			}

			// If a teammate is selected and aim target is not another teammate, try lower section of teammate, then ground.
			if (selectedTeammate && !attackTarget && (!targetTeammate || targetTeammate == selectedTeammate) && engine::CanCommandTeammate(selectedTeammate)) {
				engine::Vector3 aimedPosition = {};
				bool isAimingAtFeet = false;
				bool isAimingAtGround = false;

				if (targetTeammate) {
					isAimingAtFeet = engine::IsAimingAtFeet(selectedTeammate, nullptr);
					aimedPosition = mem::Field<engine::Vector3>(selectedTeammate, engine::kPositionOffset);
					isAimingAtGround = isAimingAtFeet;
				}
				else if (engine::FindAimedPosition(settings.teammateCommandDistance, aimedPosition)) {
					isAimingAtFeet = engine::IsAimingAtFeet(selectedTeammate, &aimedPosition);
					isAimingAtGround = true;
				}

				const bool isModifierHeld = engine::IsKeyHeld(settings.teammateModifierKey);

				// If modifier key is held, ground and feet toggle follow distance instead of sending teammate or letting teammate roam.
				canToggleFollowDistance = isModifierHeld && isAimingAtGround && engine::HasTeammateFollowDistance(selectedTeammate);

				canRoam = isAimingAtFeet && !canToggleFollowDistance && !IsTeammateRoaming(selectedTeammate);

				// If teammate already roams, feet count as ground, sending teammate to wait where they stand.
				canSendTeammate = isAimingAtGround && !canRoam && !canToggleFollowDistance && engine::FindWalkablePosition(aimedPosition, walkablePosition);

				// If modifier key is held while aiming at body of selected teammate, use key toggles engagement.
				canToggleEngagement = isModifierHeld && targetTeammate && !isAimingAtFeet && engine::HasTeammateEngagement(selectedTeammate);
			}
		}

		if (canHandleKeys) {
			const engine::Vector3* usablePosition = nullptr;

			if (canSendTeammate) {
				usablePosition = &walkablePosition;
			}

			HandleUseKey(targetTeammate, attackTarget, usablePosition, canRoam, canToggleEngagement, canToggleFollowDistance);
		}

		PrepareTeammatePrompt(targetTeammate, attackTarget, canSendTeammate, canRoam, canToggleEngagement, canToggleFollowDistance);
	}

}
