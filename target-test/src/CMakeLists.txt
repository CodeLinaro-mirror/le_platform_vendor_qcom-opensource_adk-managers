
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
)

target_include_directories(
  ${PROJECT_NAME} PUBLIC
  ${ADK_IPC_INCLUDE_DIRS}
  ${DBUSCPP_INCLUDE_DIRS}
)

install(
  TARGETS ${PROJECT_NAME}
  DESTINATION ${CMAKE_INSTALL_BINDIR}
)
