cmake_minimum_required(VERSION 3.0)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g -Wl,--no-as-needed -lpthread")

include(GNUInstallDirs)
find_package(PkgConfig REQUIRED)
find_package(Threads REQUIRED)
find_package(GTest REQUIRED)
include(FindProtobuf)
find_package(Protobuf REQUIRED)

pkg_check_modules(PROCESS-CPP REQUIRED process-cpp)
pkg_check_modules(DBUSCPP dbus-cpp>=5.0 REQUIRED)
pkg_check_modules(ADK_IPC adk-ipc REQUIRED)
pkg_check_modules(ADK_MESSAGE_SERVICE adk-message-service REQUIRED)
pkg_check_modules(ADK_MESSAGES adk-messages REQUIRED)


link_directories(
  ${ADK_IPC_LIBRARY_DIRS}
  ${DBUSCPP_LIBRARY_DIRS}
)

add_executable(
  ${PROJECT_NAME}

  main.cc
  connectivity-manager-wifi-control.cc
  connectivity-manager-bt-control.cc
)

target_link_libraries(
  ${PROJECT_NAME}

  ${CMAKE_THREAD_LIBS_INIT}
  ${GTEST_LIBRARIES}
  ${ADK_IPC_LIBRARIES}
  ${DBUSCPP_LIBRARIES}
  ${PROCESS-CPP_LIBRARIES}
  ${ADK_MESSAGES_LIBRARIES}
  ${ADK_MESSAGE_SERVICE_LIBRARIES}
  ${PROTOBUF_LIBRARY}
)

target_include_directories(
  ${PROJECT_NAME} PUBLIC
  ${ADK_IPC_INCLUDE_DIRS}
  ${DBUSCPP_INCLUDE_DIRS}
  ${ADK_MESSAGE_SERVICE_DIRS}
  ${ADK_MESSAGES_DIRS}
  ${PROTOBUF_DIRS}
)

install(
  TARGETS ${PROJECT_NAME}
  DESTINATION ${CMAKE_INSTALL_BINDIR}
)
