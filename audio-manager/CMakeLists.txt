cmake_minimum_required(VERSION 3.0)

project(audio-manager)

pkg_check_modules(PULSE REQUIRED libpulse)
pkg_check_modules(SYSTEMD libsystemd)

set(COMMON_SOURCES
  src/main.cc
  src/audio-manager-service.cc
  src/audio-manager.cc
  src/global-controller.cc
)

if(UNIT_TESTS_ENABLED)
  add_definitions(-DUNIT_TESTS)
endif()

if(SYSTEMD_FOUND)
  pkg_check_modules(ADK_MEDIAPLAYER adk-mediaplayer)
  add_definitions(-DHAVE_SYSTEMD)
  set(PLAYER_CONTROLLER_SOURCES
    src/player-controller.cc
    src/prompt-controller.cc
  )
endif()

link_directories(
  ${ADK_IPC_LIBRARY_DIRS}
  ${ADK_CONFIG_LIBRARY_DIRS}
  ${DBUSCPP_LIBRARY_DIRS}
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
  ${ADK_IPC_LIBRARIES}
  ${ADK_CONFIG_LIBRARIES}
  ${DBUSCPP_LIBRARIES}
  ${PULSE_LIBRARIES}
  ${SYSTEMD_LIBRARIES}
  ${ADK_MEDIAPLAYER_LIBRARIES}
)

target_include_directories(
  ${PROJECT_NAME} PUBLIC
  ${ADK_IPC_INCLUDE_DIRS}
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
