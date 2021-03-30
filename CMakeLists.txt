cmake_minimum_required(VERSION 3.0)

project(adk-managers)

# Configuration options
option(WITH_CONNECTIVITY_MANAGER "Set to ON to build the connectivity manager binaries" ON)
option(WITH_TESTS "Enable building and automatic running of unit tests" ON)
option(WITH_DISPLAY_MANAGER "Enable building the display manager" ON)
option(WITH_AUDIO_MANAGER "Enable building the audio manager" ON)
option(WITH_LED_MANAGER "Enable building the led manager" ON)
option(WITH_BUTTON_MANAGER "Enable building the button manager" ON)
option(WITH_SYSTEM_MANAGER "Enable building the system manager" ON)
option(WITH_RULES_MANAGER  "Enable building the rules manager" ON)
option(WITH_RCUHUB "Enable building the rcu-hub" ON)
option(WITH_EXAMPLES  "Enable examples" ON)

set(GTEST_DIR "" CACHE PATH "Path to googletest source directory (containing GTest/GMock)")

set(CONFIG_BUTTON_DB "adk.button.db" CACHE STRING "Path to the button-manager config database")
set(CONFIG_LED_DB "adk.led.db" CACHE STRING "Path to the led-manager config database")
# Set specific options for target platforms
# If we are using UEVENT for the button notification, set this to ON
# If it is set of OFF then the button manager will use dev/input events
option(HAVE_UEVENT_BUTTONS OFF)
#only used when HAVE_UEVENT_BUTTONS is set to ON.
set(CONFIG_BUTTON_FILE_PIPE "/tmp/button_manager.pipe" CACHE STRING "Path for the userspace test interface.")

# Compilation options
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wl,--no-as-needed -lpthread -lrt -pthread")

include(GNUInstallDirs)
include(FindProtobuf)
find_package(Protobuf REQUIRED)
find_package(PkgConfig REQUIRED)
find_package(Threads REQUIRED)

pkg_check_modules(SDBUSCPP sdbus-c++>=0.8 REQUIRED)
pkg_check_modules(ADK_IPC adk-ipc REQUIRED)
pkg_check_modules(ADK_CONFIG adk-config REQUIRED)
pkg_check_modules(ADK_MESSAGE_SERVICE adk-message-service REQUIRED)
pkg_check_modules(ADK_MESSAGES adk-messages REQUIRED)

# Unit testing with Google Test framework
if(WITH_TESTS)
  if(GTEST_DIR)
    if(NOT EXISTS ${GTEST_DIR}/googlemock/CMakeLists.txt)
        message(FATAL_ERROR "GTEST_DIR doesn't point to a googletest project")
    endif()
    message("-- Found googletest source: ${GTEST_DIR}")
    # Prevent overriding the parent project's compiler/linker settings
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    # Add googletest directly to our build. This adds the following targets:
    # gtest, gtest_main, gmock and gmock_main.
    add_subdirectory(${GTEST_DIR} ${CMAKE_BINARY_DIR}/googletest EXCLUDE_FROM_ALL)
    set(UNIT_TESTS_ENABLED ON)
  else()
    message("-- Unit tests disabled - GTest not found (set GTEST_DIR)")
  endif()
else()
  message ("-- Unit tests disabled - WITH_TESTS=OFF")
endif()

if(UNIT_TESTS_ENABLED)
  enable_testing()
  # Build common fake / stub libraries
  add_subdirectory(test)
endif()

# Add manager projects
if(WITH_BUTTON_MANAGER)
  add_subdirectory(button-manager)
endif()

if(WITH_LED_MANAGER)
  add_subdirectory(led-manager)
endif()

if(WITH_RULES_MANAGER)
  add_subdirectory(rules-manager)
endif()

if (WITH_DISPLAY_MANAGER)
  add_subdirectory(display-manager)
endif()

if(WITH_AUDIO_MANAGER)
  add_subdirectory(audio-manager)
endif()

if(WITH_SYSTEM_MANAGER)
  add_subdirectory(system-manager)
endif()

if(WITH_CONNECTIVITY_MANAGER)
  add_subdirectory(connectivity-manager)
endif()

if(WITH_RCUHUB)
  add_subdirectory(rcu-hub)
endif()

if(WITH_EXAMPLES)
  add_subdirectory(examples)
endif()

