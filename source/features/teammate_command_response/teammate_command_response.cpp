#include "features/teammate_command_response/teammate_command_response.h"

#include "config/settings.h"
#include "engine/addresses.h"
#include "engine/teammates.h"
#include "engine/types.h"
#include "utils/log.h"
#include "utils/memory.h"

#include <chrono>
#include <cstdint>
#include <map>
#include <utility>

namespace sef::teammate_command_response {

	namespace {

		// Library

		// Times of previously played responses, by form ids of teammate and topic.
		//
		// Thread: Main
		std::map<std::pair<std::uint32_t, std::uint32_t>, std::chrono::steady_clock::time_point> g_previousResponseTimes;

		// Returns true if the given teammate can play a command response for the given topic.
		//
		// Thread: Main
		bool CanPlayCommandResponse(void* teammate, void* topic) {
			const config::CompanionSettings& companions = config::Get().companions;

			const std::uint32_t teammateFormId = mem::Field<std::uint32_t>(teammate, engine::kFormIdOffset);
			const std::uint32_t topicFormId = mem::Field<std::uint32_t>(topic, engine::kFormIdOffset);
			const auto currentTime = std::chrono::steady_clock::now();

			for (const auto& [responseFormIds, responseTime] : g_previousResponseTimes) {
				const auto [responseTeammateFormId, responseTopicFormId] = responseFormIds;

				if (responseTeammateFormId != teammateFormId) {
					continue;
				}

				// If command responses do not share a cooldown, only previous response to same topic matters.
				if (!companions.teammateCommandResponsesShareCooldown && responseTopicFormId != topicFormId) {
					continue;
				}

				const std::chrono::duration<float> timeSinceResponse = currentTime - responseTime;

				if (timeSinceResponse.count() < companions.teammateCommandResponseCooldown) {
					return false;
				}
			}

			return true;
		}

		// Plays the topic response of a companion wheel command, unless response is on cooldown.
		//
		// Thread: Main
		void __fastcall PlayTopicResponseHook(void* companionWheelMenu, void* /*unusedEdx*/, void* topic) {
			void* teammate = mem::Field<void*>(companionWheelMenu, engine::kWheelTeammateOffset);

			if (teammate && topic) {
				if (!CanPlayCommandResponse(teammate, topic)) {
					return;
				}

				g_previousResponseTimes[{ mem::Field<std::uint32_t>(teammate, engine::kFormIdOffset), mem::Field<std::uint32_t>(topic, engine::kFormIdOffset) }] = std::chrono::steady_clock::now();
			}

			reinterpret_cast<engine::WheelTopicFunction>(engine::kPlayTopicResponseAddress)(companionWheelMenu, topic);
		}

	}

	// Installs teammate command response feature and hooks.
	//
	// Thread: Main
	bool InstallTeammateCommandResponseFeature() {
		const float responseCooldown = config::Get().companions.teammateCommandResponseCooldown;

		if (responseCooldown <= 0.0f) {
			MLOG("Teammate Command Response: Disabled.");
			return true;
		}

		bool didInstallHooks = true;

		for (const std::uintptr_t callAddress : engine::kPlayTopicResponseCallAddresses) {
			if (!mem::RedirectCall(callAddress, reinterpret_cast<void*>(&PlayTopicResponseHook))) {
				didInstallHooks = false;
			}
		}

		if (!didInstallHooks) {
			return false;
		}

		MLOG("Teammate Command Response: Installed, cooldown %.0fs.", responseCooldown);

		return true;
	}

	// Runs the command topic with the given editor id on the given teammate.
	//
	// Thread: Main
	void RunCommandTopic(void* teammate, const char* topicEditorId) {
		constexpr std::uint8_t kTopicType = 0x45;

		void* topic = reinterpret_cast<engine::FindFormFunction>(engine::kLookupByEditorIdAddress)(topicEditorId);

		if (!topic || mem::Field<std::uint8_t>(topic, engine::kFormTypeOffset) != kTopicType) {
			return;
		}

		const bool canPlayResponse = CanPlayCommandResponse(teammate, topic);

		if (canPlayResponse) {
			g_previousResponseTimes[{ mem::Field<std::uint32_t>(teammate, engine::kFormIdOffset), mem::Field<std::uint32_t>(topic, engine::kFormIdOffset) }] = std::chrono::steady_clock::now();
		}

		engine::RunTeammateTopic(teammate, topic, canPlayResponse);
	}

}
