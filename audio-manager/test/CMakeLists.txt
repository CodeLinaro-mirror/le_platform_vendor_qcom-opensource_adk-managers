cmake_minimum_required(VERSION 3.0)

project(audio-manager-unit-test)

link_directories(
  ${ADK_IPC_LIBRARY_DIRS}
  ${ADK_CONFIG_LIBRARY_DIRS}
  ${SDBUSCPP_LIBRARY_DIRS}
)

include_directories(
  ../src
)

set(COMMON_SOURCES
  ../src/audio-manager.cc
  ../src/global-controller.cc
  ../src/effect-controller.cc
  ../src/effect-controller-bassboost.cc
  ../src/effect-controller-equalizer.cc
  ../src/effect-controller-presetreverb.cc
  ../src/effect-controller-dap.cc
  ../src/effect-controller-trumpet.cc
  ../src/effect-controller-virtualx-soundx.cc
  ../src/effect-controller-virtualx-mcdynamics.cc
  ../src/effect-controller-meloD.cc
  ../src/effect-controller-dtsx-imax.cc
)

if(SYSTEMD_FOUND)
  pkg_check_modules(ADK_MEDIAPLAYER adk-mediaplayer)
  add_definitions(-DWITH_SYSTEMD)
  set(PLAYER_CONTROLLER_SOURCES
  ../src/player-controller.cc
  ../src/player-controller-sdbus.cc
  ../src/prompt-controller.cc
  ../src/device-controller.cc
  ../src/pa-sink-graph.cc
  ../src/device-ioevents-handler.cc
  ../src/device-arm-loopback.cc
  ../src/device-dsp-loopback.cc
  ../src/a2dp-nonsplit.cc
  ../src/a2dp-split.cc
  ../src/bt-audio.cc
  ../src/bt-control.cc
  ../src/device-bluetooth-handler.cc
  ../src/audio-manager-sdbus.cc
  ../src/global-controller-sdbus.cc
  )
endif()

add_library(audio-manager-lib
  ${COMMON_SOURCES}
  ${PLAYER_CONTROLLER_SOURCES}
)

target_link_libraries(
  audio-manager-lib
  ${CMAKE_THREAD_LIBS_INIT}
  ${ADK_MESSAGE_SERVICE_LIBRARIES}
  ${ADK_CONFIG_LIBRARIES}
  ${PULSE_LIBRARIES}
  ${SYSTEMD_LIBRARIES}
  ${ADK_MEDIAPLAYER_LIBRARIES}
  gtest
  paqtieffect
  paqtiloopback
)

add_executable(
  ${PROJECT_NAME}
  audio-manager-unit-tests.cc
  dap-unit-tests.cc
  trumpet-unit-tests.cc
  virtualx-unit-tests.cc
  effects-unit-tests.cc
  controllers-unit-tests.cc
)

target_include_directories(
  audio-manager-lib PUBLIC
  ${PROJECT_SOURCE_DIR}/src
  ${ADK_CONFIG_INCLUDE_DIRS}
  ${SDBUSCPP_INCLUDE_DIRS}
  ${PULSE_INCLUDE_DIRS}
  ${SYSTEMD_INCLUDE_DIRS}
  ${ADK_MEDIAPLAYER_INCLUDE_DIRS}
)

target_include_directories(
  ${PROJECT_NAME} PUBLIC
  ${ADK_MEDIAPLAYER_INCLUDE_DIRS}
)

target_link_libraries(
  ${PROJECT_NAME}
  ${ADK_MESSAGE_SERVICE_LIBRARIES}
  audio-manager-lib
  gtest_main
  ${ADK_MEDIAPLAYER_LIBRARIES}
)

install(
  TARGETS ${PROJECT_NAME} RUNTIME
  DESTINATION ${CMAKE_INSTALL_BINDIR}
)
