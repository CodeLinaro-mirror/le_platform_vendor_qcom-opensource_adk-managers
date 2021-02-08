cmake_minimum_required(VERSION 3.0)

project(rules-manager)

set(CONFIG_RULES_DB "./adk.rules.db" CACHE STRING "")
add_definitions(-DCONFIG_FILENAME="${CONFIG_RULES_DB}")


pkg_check_modules(JSONC json-c REQUIRED)

link_directories(
  ${ADK_IPC_LIBRARY_DIRS}
  ${ADK_CONFIG_LIBRARY_DIRS}
  ${SDBUSCPP_LIBRARY_DIRS}
  ${ADK_MESSAGES_LIBRARIES}
)
add_executable (
  ${PROJECT_NAME}
  src/main.cc
  src/rules-manager.cc
  src/rules-manager-config.cc
)

target_link_libraries (
  ${PROJECT_NAME}
  ${CMAKE_THREAD_LIBS_INIT}
  ${ADK_IPC_LIBRARIES}
  ${ADK_MESSAGES_LIBRARIES}
  ${ADK_MESSAGE_SERVICE_LIBRARIES}
  ${ADK_CONFIG_LIBRARIES}
  ${SDBUSCPP_LIBRARIES}
  ${PROTOBUF_LIBRARY}
  ${JSONC_LIBRARIES}
)

target_include_directories(
  ${PROJECT_NAME} PUBLIC
  ${ADK_IPC_INCLUDE_DIRS}
  ${ADK_MESSAGES_INCLUDE_DIRS}
  ${ADK_MESSAGE_SERVICE_INCLUDE_DIRS}
  ${ADK_CONFIG_INCLUDE_DIRS}
  ${SDBUSCPP_INCLUDE_DIRS}
)

install(
  TARGETS ${PROJECT_NAME} RUNTIME
  DESTINATION ${CMAKE_INSTALL_BINDIR}
)
