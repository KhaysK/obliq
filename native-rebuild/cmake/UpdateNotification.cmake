include_guard(GLOBAL)
get_filename_component(_update_notification_root "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
add_library(lume-update-notification-core STATIC
  "${_update_notification_root}/core/update_notification/update_notification.cpp")
target_include_directories(lume-update-notification-core PUBLIC "${_update_notification_root}")
target_link_libraries(lume-update-notification-core PUBLIC lume-application-settings-session)
lume_enable_native_warnings(lume-update-notification-core)
add_library(lume-update-presenter STATIC
  "${_update_notification_root}/platform/windows/update_notification/update_presenter.cpp")
target_include_directories(lume-update-presenter PUBLIC "${_update_notification_root}")
target_compile_definitions(lume-update-presenter PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX _WIN32_WINNT=0x0A00 WINVER=0x0A00)
target_link_libraries(lume-update-presenter PRIVATE lume-widget-material lume-widget-ui user32 gdi32 gdiplus)
lume_enable_native_warnings(lume-update-presenter)
add_library(lume-update-notification-session STATIC
  "${_update_notification_root}/apps/shell/update_notification_session.cpp")
target_include_directories(lume-update-notification-session PUBLIC "${_update_notification_root}")
target_compile_definitions(lume-update-notification-session PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(lume-update-notification-session PUBLIC lume-update-notification-core
  PRIVATE lume-update-presenter user32 shell32)
lume_enable_native_warnings(lume-update-notification-session)
