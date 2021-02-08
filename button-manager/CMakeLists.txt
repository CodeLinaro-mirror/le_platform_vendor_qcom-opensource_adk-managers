cmake_minimum_required(VERSION 3.0)

project(button-manager)

add_definitions(-DCONFIG_PATH="${CONFIG_BUTTON_DB}")
add_definitions(-DTEST_FILE_PIPE="${CONFIG_BUTTON_FILE_PIPE}")

if (HAVE_UEVENT_BUTTONS)
  add_definitions(-DHAVE_UEVENT_BUTTONS)
endif()

link_directories(
  ${ADK_IPC_LIBRARY_DIRS}
  ${ADK_CONFIG_LIBRARY_DIRS}
  ${SDBUSCPP_LIBRARY_DIRS}
)

add_executable (
  ${PROJECT_NAME}
  src/main.cc
  src/button-config.cc
  src/button-manager.cc
)

target_link_libraries (
  ${PROJECT_NAME}
  ${CMAKE_THREAD_LIBS_INIT}
  ${SDBUSCPP_LIBRARIES}
  ${ADK_IPC_LIBRARIES}
  ${ADK_CONFIG_LIBRARIES}
  ${ADK_MESSAGES_LIBRARIES}
  ${ADK_MESSAGE_SERVICE_LIBRARIES}
  ${PROTOBUF_LIBRARY}

)

target_include_directories (
  ${PROJECT_NAME} PUBLIC
  ${SDBUSCPP_INCLUDE_DIRS}
  ${ADK_IPC_INCLUDE_DIRS}
  ${ADK_CONFIG_INCLUDE_DIRS}
)

install(
  TARGETS ${PROJECT_NAME} RUNTIME
  DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if (UNIT_TESTS_ENABLED)
  add_subdirectory(test)
endif()
