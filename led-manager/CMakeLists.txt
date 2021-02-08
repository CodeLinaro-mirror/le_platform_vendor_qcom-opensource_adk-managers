cmake_minimum_required(VERSION 3.0)

project(led-manager)

add_definitions(-DLED_CONFIG_FILENAME="${CONFIG_LED_DB}")

link_directories(
  ${ADK_IPC_LIBRARY_DIRS}
  ${ADK_CONFIG_LIBRARY_DIRS}
  ${SDBUSCPP_LIBRARY_DIRS}
)

add_executable (
  ${PROJECT_NAME}
  src/led.cc
  src/ledconfig.cc
  src/ledgroup.cc
  src/ledpattern.cc
  src/led-manager-service.cc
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

if(UNIT_TESTS_ENABLED)
  add_subdirectory(test)
endif()
