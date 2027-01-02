cmake_minimum_required(VERSION 3.25)
project(SaintsEngineFixes LANGUAGES CXX)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
	message(FATAL_ERROR "FalloutNV is 32-bit: configure with -A Win32")
endif()

set(SEF_DEPLOY_DIR "F:/Games/Tale of Two Wastelands/mods/Saint's Engine Fixes"
	CACHE PATH "MO2 mod folder to deploy into (empty = no deploy)")

add_library(SaintsEngineFixes SHARED
	source/main.cpp

	source/config/settings.cpp
	source/config/stewie_hotkeys.cpp

	source/engine/crosshair.cpp
	source/engine/equipment.cpp
	source/engine/files.cpp
	source/engine/forms.cpp
	source/engine/game_settings.cpp
	source/engine/input.cpp
	source/engine/navmesh.cpp
	source/engine/player.cpp
	source/engine/radio.cpp
	source/engine/sounds.cpp
	source/engine/teammates.cpp
	source/engine/tiles.cpp

	source/features/addiction_message/addiction_message.cpp

	source/features/cache_size_tracking/cache_size_tracking.cpp

	source/features/cached_sound_buffers/cached_sound_buffers.cpp

	source/features/companion_animation_reset/companion_animation_reset.cpp

	source/features/pool_sound_selection/file_selection.cpp
	source/features/pool_sound_selection/pool_sound_selection.cpp

	source/features/radio_control/radio_keys.cpp

	source/features/recipe_menu_icons/recipe_menu_icons.cpp

	source/features/stats_menu_sounds/knob_hooks.cpp
	source/features/stats_menu_sounds/knob_indices.cpp

	source/features/system_keep_awake/system_keep_awake.cpp

	source/features/teammate_command_response/teammate_command_response.cpp

	source/features/teammate_engagement/teammate_engagement.cpp

	source/features/teammate_control/teammate_attacking.cpp
	source/features/teammate_control/teammate_command_events.cpp
	source/features/teammate_control/teammate_commands.cpp
	source/features/teammate_control/teammate_control.cpp
	source/features/teammate_control/teammate_prompt.cpp
	source/features/teammate_control/teammate_roaming.cpp
	source/features/teammate_control/teammate_selection.cpp
	source/features/teammate_control/teammate_waiting.cpp

	source/features/video_device_recovery/video_device_recovery.cpp

	source/utils/log.cpp
	source/utils/memory.cpp
)

target_include_directories(SaintsEngineFixes PRIVATE include source)
target_compile_features(SaintsEngineFixes PRIVATE cxx_std_20)
target_compile_definitions(SaintsEngineFixes PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
target_compile_options(SaintsEngineFixes PRIVATE /W4 /permissive- /utf-8 /Zi)
target_link_options(SaintsEngineFixes PRIVATE /DEBUG /INCREMENTAL:NO /OPT:REF /OPT:ICF)

# Static CRT, so users do not need the VC++ redistributable.
set_property(TARGET SaintsEngineFixes PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

if(SEF_DEPLOY_DIR)
	add_custom_command(TARGET SaintsEngineFixes POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E make_directory "${SEF_DEPLOY_DIR}/nvse/plugins"
		COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:SaintsEngineFixes>" "${SEF_DEPLOY_DIR}/nvse/plugins/"
		COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_PDB_FILE:SaintsEngineFixes>" "${SEF_DEPLOY_DIR}/nvse/plugins/"
		COMMAND ${CMAKE_COMMAND} "-DSRC=${CMAKE_CURRENT_SOURCE_DIR}/data/SaintsEngineFixes.ini" "-DDST=${SEF_DEPLOY_DIR}/nvse/plugins/SaintsEngineFixes.ini" -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/deploy_ini.cmake"
		COMMENT "Deploying to ${SEF_DEPLOY_DIR}")
endif()
