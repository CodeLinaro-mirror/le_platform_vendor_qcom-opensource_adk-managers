link_directories(
  ${ADK_IPC_LIBRARY_DIRS}
  ${ADK_CONFIG_LIBRARY_DIRS}
  ${SDBUSCPP_LIBRARY_DIRS}
)

add_executable (
  ${PROJECT_NAME}
  led-manager-service.cc
  led.cc
  ledconfig.cc
  ledgroup.cc
  ledpattern.cc
)

target_link_libraries (
  ${PROJECT_NAME}
  ${CMAKE_THREAD_LIBS_INIT}
  ${ADK_IPC_LIBRARIES}
  ${ADK_CONFIG_LIBRARIES}
  ${SDBUSCPP_LIBRARIES}
)

target_include_directories(
  ${PROJECT_NAME} PUBLIC
  ${ADK_IPC_INCLUDE_DIRS}
  ${ADK_CONFIG_INCLUDE_DIRS}
  ${SDBUSCPP_INCLUDE_DIRS}
)

install(
  TARGETS ${PROJECT_NAME} RUNTIME
  DESTINATION ${CMAKE_INSTALL_BINDIR}
)
