cmake_minimum_required(VERSION 3.0)
project(audio-manager)

set(CONFIG_AUDIO_VOLUME_SINK "offload0" CACHE STRING "Name of the sink used for controlling the volume, leave empty for the default sink")

pkg_check_modules(PULSE REQUIRED libpulse)
pkg_check_modules(SYSTEMD libsystemdq)

find_program(SQLite sqlite3)

if(SQLite)
    execute_process(COMMAND bash "-c" "cat ${CMAKE_CURRENT_SOURCE_DIR}/adk-schema.sql | ${SQLite} ${CMAKE_CURRENT_SOURCE_DIR}/adk.audiomanager.db")
else()
    message("-- SQLite not found, Database can't be created")
endif()

if(CONFIG_AUDIO_DB)
    message("-- Detected Audio Manager Database (CONFIG_AUDIO_DB=${CONFIG_AUDIO_DB})")
else()
    message("-- CONFIG_AUDIO_DB not found (setting default CONFIG_AUDIO_DB)")
    set(CONFIG_AUDIO_DB "${CMAKE_CURRENT_SOURCE_DIR}/adk.audiomanager.db")
endif()

add_definitions(-DCONFIG_FILENAME="${CONFIG_AUDIO_DB}")
if (CONFIG_AUDIO_VOLUME_SINK)
    add_definitions(-DCONFIG_AUDIO_VOLUME_SINK="${CONFIG_AUDIO_VOLUME_SINK}")
endif()

set(COMMON_SOURCES
  src/main.cc
  src/audio-manager.cc
  src/global-controller.cc
  src/effect-controller.cc
  src/effect-controller-bassboost.cc
  src/effect-controller-equalizer.cc
  src/effect-controller-presetreverb.cc
  src/effect-controller-dap.cc
  src/effect-controller-trumpet.cc
  src/effect-controller-virtualx-soundx.cc
  src/effect-controller-virtualx-mcdynamics.cc
  src/effect-controller-meloD.cc
)
SET (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -ldl")

if(UNIT_TESTS_ENABLED)
 add_definitions(-DUNIT_TESTS)
endif()

if(SYSTEMD_FOUND)
  pkg_check_modules(ADK_MEDIAPLAYER adk-mediaplayer)
  add_definitions(-DHAVE_SYSTEMD)
  set(PLAYER_CONTROLLER_SOURCES
    src/player-controller.cc
    src/prompt-controller.cc
    src/device-controller.cc
    src/device-ioevents-handler.cc
    src/device-arm-loopback.cc
    src/device-dsp-loopback.cc
    src/a2dp-nonsplit.cc
    src/a2dp-split.cc
    src/bt-audio.cc
    src/bt-control.cc
    src/device-bluetooth-handler.cc
  )
endif()

link_directories(
  ${ADK_CONFIG_LIBRARY_DIRS}
  ${PULSE_LIBRARY_DIRS}
  ${SYSTEMD_LIBRARY_DIRS}
  ${ADK_MEDIAPLAYER_LIBRARY_DIRS}
)

add_executable (
  ${PROJECT_NAME}
  ${COMMON_SOURCES}
  ${PLAYER_CONTROLLER_SOURCES}
)

target_link_libraries (
  ${PROJECT_NAME}
  ${CMAKE_THREAD_LIBS_INIT}
  ${ADK_CONFIG_LIBRARIES}
  ${PULSE_LIBRARIES}
  ${SYSTEMD_LIBRARIES}
  ${ADK_MEDIAPLAYER_LIBRARIES}
  ${ADK_MESSAGE_SERVICE_LIBRARIES}
  paqtieffect
  paqtiloopback
)

target_include_directories(
  ${PROJECT_NAME} PUBLIC
  ${ADK_CONFIG_INCLUDE_DIRS}
  ${DBUSCPP_INCLUDE_DIRS}
  ${PULSE_INCLUDE_DIRS}
  ${SYSTEMD_INCLUDE_DIRS}
  ${ADK_MEDIAPLAYER_INCLUDE_DIRS}
)

install(
  TARGETS ${PROJECT_NAME} RUNTIME
  DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(UNIT_TESTS_ENABLED)
 add_subdirectory(test)
endif()
