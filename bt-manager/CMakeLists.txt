cmake_minimum_required(VERSION 3.0)
project(bt-manager)

find_package(PkgConfig REQUIRED)

set(CMAKE_CXX_STANDARD 17)
pkg_check_modules(ADK_CONFIG adk-config)
pkg_check_modules(ADK_MEDIAPLAYER adk-mediaplayer)
pkg_check_modules(SYSTEMD libsystemdq)
pkg_check_modules(SDBUSCPP sdbus-c++)
pkg_check_modules(ADK_MESSAGES adk-messages)
pkg_check_modules(ADK_MESSAGE_SERVICE adk-message-service)

set(COMMON_SOURCES
  src/main.cc
  src/device-bluetooth-handler.cc
  src/device-bluetooth-handler-sdbus
  src/a2dp-nonsplit.cc
  src/a2dp-split.cc
  src/hfp-hf.cc
  src/bt-audio.cc
  src/bt-control.cc
)

SET (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wl,--no-as-needed -lpthread -ldl -g ")

add_definitions(
    -DCONFIG_FILENAME="/data/adk.audiomanager.db"
)

link_directories(
  ${ADK_CONFIG_LIBRARY_DIRS}
  ${ADK_MEDIAPLAYER_LIBRARY_DIRS}
  ${SYSTEMD_LIBRARY_DIRS}
)

add_executable (
  ${PROJECT_NAME}
  ${COMMON_SOURCES}
)

target_link_libraries (
  ${PROJECT_NAME}
  ${CMAKE_THREAD_LIBS_INIT}
  ${ADK_CONFIG_LIBRARIES}
  ${ADK_MEDIAPLAYER_LIBRARIES}
  ${SYSTEMD_LIBRARIES}
  ${ADK_MESSAGE_SERVICE_LIBRARIES}
)

target_include_directories(
  ${PROJECT_NAME} PUBLIC
  ${SDBUSCPP_INCLUDE_DIRS}
  ${ADK_CONFIG_INCLUDE_DIRS}
  ${ADK_MEDIAPLAYER_INCLUDE_DIRS}
  ${SYSTEMD_INCLUDE_DIRS}
)

install(
  TARGETS ${PROJECT_NAME} RUNTIME
  DESTINATION ${CMAKE_INSTALL_BINDIR}
)

