cmake_minimum_required(VERSION 3.0)

project(adk-test)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g -Wl,--no-as-needed -lpthread")

include(GNUInstallDirs)

find_package(PkgConfig REQUIRED)
find_package(Threads REQUIRED)
find_package(GTest REQUIRED)

pkg_check_modules(PROCESS-CPP REQUIRED process-cpp)
pkg_check_modules(DBUSCPP dbus-cpp>=5.0 REQUIRED)
pkg_check_modules(ADK_IPC adk-ipc REQUIRED)

add_subdirectory(src)
