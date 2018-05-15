cmake_minimum_required(VERSION 3.0)

project(audio-manager-unit-test)

link_directories(
  ${ADK_IPC_LIBRARY_DIRS}
  ${ADK_CONFIG_LIBRARY_DIRS}
  ${DBUSCPP_LIBRARY_DIRS}
)

include_directories(
  ../src
)

set(COMMON_SOURCES
  ../src/audio-manager.cc
  ../src/global-controller.cc
)

if(SYSTEMD_FOUND)
  pkg_check_modules(ADK_MEDIAPLAYER adk-mediaplayer)
  add_definitions(-DWITH_SYSTEMD)
  set(PLAYER_CONTROLLER_SOURCES
  ../src/player-controller.cc
  ../src/prompt-controller.cc
  )
endif()

add_library(audio-manager-lib
  ${COMMON_SOURCES}
  ${PLAYER_CONTROLLER_SOURCES}
)

target_link_libraries(
  audio-manager-lib
  ${CMAKE_THREAD_LIBS_INIT}
  ${ADK_IPC_LIBRARIES}
  ${ADK_CONFIG_LIBRARIES}
  ${DBUSCPP_LIBRARIES}
  ${PULSE_LIBRARIES}
  ${SYSTEMD_LIBRARIES}
  ${ADK_MEDIAPLAYER_LIBRARIES}
)

add_executable(
  ${PROJECT_NAME}
  audio-manager-unit-tests.cc
)

target_include_directories(
  audio-manager-lib PUBLIC
  ${PROJECT_SOURCE_DIR}/src
  ${ADK_IPC_INCLUDE_DIRS}
  ${ADK_CONFIG_INCLUDE_DIRS}
  ${DBUSCPP_INCLUDE_DIRS}
  ${PULSE_INCLUDE_DIRS}
  ${SYSTEMD_INCLUDE_DIRS}
  ${ADK_MEDIAPLAYER_INCLUDE_DIRS}
)

target_include_directories(
  ${PROJECT_NAME} PUBLIC
  ${DBUSCPP_INCLUDE_DIRS}
  ${ADK_MEDIAPLAYER_INCLUDE_DIRS}
)

target_link_libraries(
  ${PROJECT_NAME}
  audio-manager-lib
  gtest_main
  ${ADK_MEDIAPLAYER_LIBRARIES}
)

install(
  TARGETS ${PROJECT_NAME} RUNTIME
  DESTINATION ${CMAKE_INSTALL_BINDIR}
)
