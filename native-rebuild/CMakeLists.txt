cmake_minimum_required(VERSION 3.25)
project(LumeNativeRebuild VERSION 1.1.7 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
endif()

# The number of the build on GitHub: later builds are newer versions.
if(DEFINED ENV{UYUT_BUILD} AND "$ENV{UYUT_BUILD}" MATCHES "^[0-9]+$")
  add_compile_definitions(UYUT_BUILD="$ENV{UYUT_BUILD}")
endif()

include(CTest)
include(cmake/NativeWarnings.cmake)
include(cmake/WebView2Sdk.cmake)

set(LUME_SIGNED_TASKBAR_SOURCE "" CACHE PATH "Verified and signed taskbar payload prepared by the package script")
set(lume_taskbar_source "${CMAKE_CURRENT_SOURCE_DIR}/vendor/taskbar-runtime/2026.1")
if(LUME_SIGNED_TASKBAR_SOURCE)
  set(lume_taskbar_source "${LUME_SIGNED_TASKBAR_SOURCE}")
endif()

include(cmake/LayerCore.cmake)
include(cmake/LayerPlatform.cmake)
include(cmake/LayerSessions.cmake)
include(cmake/LayerApps.cmake)

add_subdirectory(tests/unit)
