cmake_minimum_required(VERSION 2.8)

project(examples)

# Configuration options
option(WITH_WIFI_BLE_ONBOARDING "Set to ON to build the wifi-ble-onboarding application" OFF)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g -Wl,--no-as-needed -lpthread -lrt -pthread")

find_package(PkgConfig REQUIRED)

if(WITH_WIFI_BLE_ONBOARDING)
  add_subdirectory(wifi-ble-onboarding)
endif()

