
add_library(dbus-cpp-stub
            dbus-cpp-stub.cc)

target_link_libraries(
  dbus-cpp-stub
  ${CMAKE_THREAD_LIBS_INIT}
)

target_include_directories (
  dbus-cpp-stub PUBLIC
  ${DBUSCPP_INCLUDE_DIRS}
)

add_library(adk-ipc-fake
            adk-ipc-fake.cc)

target_include_directories(
  adk-ipc-fake PUBLIC
  ${ADK_IPC_INCLUDE_DIRS}
)

target_link_libraries(
  adk-ipc-fake
  dbus-cpp-stub
)
