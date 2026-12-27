# Tests of this edition. The original program's own test suite is in branch main;
# it checks the original texts and screens that are gone here.
foreach(name IN ITEMS
    desktop_icons_policy_test
    desktop_icons_store_test
    calendar_model_test
    calendar_preferences_codec_test
    calendar_preferences_store_test
    calendar_settings_test
    diagnostics_collector_test
    glass_service_test
    home_screen_model_test
    included_wallpapers_test
    json_settings_codec_test
    lyrics_search_test
    message_router_test
    music_cache_test
    music_host_protocol_test
    music_library_protocol_test
    music_library_test
    music_melody_analysis_test
    music_model_test
    music_online_lyrics_test
    music_provider_test
    organizer_interaction_test
    original_window_layout_test
    performance_metrics_test
    radial_page_protocol_test
    reminder_ledger_test
    screen_fit_test
    screenshot_model_test
    service_container_test
    settings_store_test
    site_file_name_test
    steam_workshop_test
    theme_test
    todo_repository_test
    tools_text_test
    wallpaper_page_protocol_test
    wallpaper_preferences_test
    wallpaper_service_test
    weather_preferences_test
    weather_provider_test
    webview_lifecycle_test
    widget_preferences_test
    widget_service_test
    window_service_test
)
  string(REPLACE "_" "-" target "lume-${name}")
  add_executable(${target} ${name}.cpp)
  target_link_libraries(${target} PRIVATE lume-core)
  if(MSVC)
    target_compile_options(${target} PRIVATE /utf-8)
  endif()
  add_test(NAME ${target} COMMAND ${target})
  set_tests_properties(${target} PROPERTIES TIMEOUT 60)
  list(APPEND core_tests ${target})
endforeach()
add_custom_target(lume-core-tests DEPENDS ${core_tests})

add_executable(lume-desktop-icons-session-test desktop_icons_session_test.cpp)
target_compile_definitions(lume-desktop-icons-session-test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX _WIN32_WINNT=0x0A00 WINVER=0x0A00)
target_link_libraries(lume-desktop-icons-session-test PRIVATE lume-desktop-icons-session user32 comctl32 ole32)
add_test(NAME lume-desktop-icons-session-test COMMAND lume-desktop-icons-session-test)
add_test(NAME lume-desktop-icons-persistence-test COMMAND lume-desktop-icons-session-test --persistence-only)
set_tests_properties(lume-desktop-icons-persistence-test PROPERTIES RUN_SERIAL TRUE TIMEOUT 30)
set_tests_properties(lume-desktop-icons-session-test PROPERTIES RUN_SERIAL TRUE TIMEOUT 60)
