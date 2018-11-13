cmake_minimum_required(VERSION 2.8)
set(CMAKE_CXX_STANDARD 11)

link_directories(
  ${ADK_IPC_LIBRARY_DIRS}
  ${ADK_CONFIG_LIBRARY_DIRS}
  ${DBUSCPP_LIBRARY_DIRS}
)

project(display-bridge.server)
add_executable(${PROJECT_NAME}
  src/main.cc
  src/display-bridge.cc
  src/sse-server.cc
  )
include(FindProtobuf)

find_package(PkgConfig REQUIRED)
find_package(Threads REQUIRED)
pkg_check_modules(PROCESS_CPP process-cpp)
pkg_check_modules(ADK_MESSAGE_SERVICE adk-message-service REQUIRED)
pkg_check_modules(ADK_MESSAGES adk-messages REQUIRED)

target_link_libraries (
  ${PROJECT_NAME}
  ${CMAKE_THREAD_LIBS_INIT}
  ${ADK_IPC_LIBRARIES}
  ${ADK_CONFIG_LIBRARIES}
  ${DBUSCPP_LIBRARIES}
  ${PROCESS_CPP_LIBRARIES}
  ${ADK_MESSAGES_LIBRARIES}
  ${ADK_MESSAGE_SERVICE_LIBRARIES}
  ${PROTOBUF_LIBRARY}

)
target_include_directories(
  ${PROJECT_NAME} PUBLIC
  ${ADK_IPC_INCLUDE_DIRS}
  ${ADK_CONFIG_INCLUDE_DIRS}
  ${DBUSCPP_INCLUDE_DIRS}
  ${ADK_MESSAGES_INCLUDE_DIRS}
  ${ADK_MESSAGE_SERVICE_INCLUDE_DIRS}
)

install(
  TARGETS ${PROJECT_NAME} RUNTIME
  DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if (UNIT_TESTS_ENABLED)
  add_subdirectory(test)
endif()
