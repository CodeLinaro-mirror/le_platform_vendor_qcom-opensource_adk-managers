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
  src/display-bridge-service.cc
  src/sse-server.cc
  )

find_package(PkgConfig REQUIRED)
find_package(Threads REQUIRED)
pkg_check_modules(PROCESS_CPP process-cpp)

target_link_libraries (
  ${PROJECT_NAME}
  ${CMAKE_THREAD_LIBS_INIT}
  ${ADK_IPC_LIBRARIES}
  ${ADK_CONFIG_LIBRARIES}
  ${DBUSCPP_LIBRARIES}
  ${PROCESS_CPP_LIBRARIES}

)
target_include_directories(
  ${PROJECT_NAME} PUBLIC
  ${ADK_IPC_INCLUDE_DIRS}
  ${ADK_CONFIG_INCLUDE_DIRS}
  ${DBUSCPP_INCLUDE_DIRS}
)

install(
  TARGETS ${PROJECT_NAME} RUNTIME
  DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if (UNIT_TESTS_ENABLED)
  add_subdirectory(test)
endif()
