cmake_minimum_required(VERSION 3.0)
project(livesource-service)

find_package(PkgConfig REQUIRED)

pkg_check_modules(ADK_CONFIG adk-config)
pkg_check_modules(ADK_MEDIAPLAYER adk-mediaplayer)
pkg_check_modules(SYSTEMD libsystemdq)

set(COMMON_SOURCES
  src/main.cc
  src/livesource-service.cc
  src/livesource-service-sdbus.cc
)

SET (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wl,--no-as-needed -lpthread -ldl")

add_definitions(
    -DCONFIG_FILENAME="/data/adk.audiomanager.db"
    -DCONFIGURE_SINGLE_PLAYBACK
)

add_definitions(-DDUALMONO_ENABLED)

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
)

target_include_directories(
  ${PROJECT_NAME} PUBLIC
  ${ADK_CONFIG_INCLUDE_DIRS}
  ${ADK_MEDIAPLAYER_INCLUDE_DIRS}
  ${SYSTEMD_INCLUDE_DIRS}
)

install(
  TARGETS ${PROJECT_NAME} RUNTIME
  DESTINATION ${CMAKE_INSTALL_BINDIR}
)

