cmake_minimum_required(VERSION 3.1)

find_package(PkgConfig REQUIRED)
find_package(Threads REQUIRED)
include(FindProtobuf)
find_package(Protobuf REQUIRED)

pkg_check_modules(SDBUSCPP sdbus-c++)
pkg_check_modules(DBUS REQUIRED dbus-1)
pkg_check_modules(ADK_MESSAGE_SERVICE adk-message-service REQUIRED)
pkg_check_modules(ADK_MESSAGES adk-messages REQUIRED)

option(WITH_CONNECTIVITY_MANAGER_BT_CONTROL "Enable BT-control in Connectivity Manager" OFF)
option(WITH_CONNECTIVITY_MANAGER_WIFI_CONTROL "Enable wifi-control in Connectivity Manager" OFF)
option(WITH_CONNECTIVITY_MANAGER_ZIGBEE_CONTROL "Enable Zigbee-control in Connectivity Manager" OFF)
option(WITH_DUAL_RADIO_SUPPORT "Confirm if underlying platform support dual radio" OFF)

if(WITH_CONNECTIVITY_MANAGER_BT_CONTROL)
  add_definitions(-DCONNECTIVITY_MANAGER_ENABLE_BLUETOOTH_CONTROL)
endif()

if(WITH_CONNECTIVITY_MANAGER_WIFI_CONTROL)
  add_definitions(-DCONNECTIVITY_MANAGER_ENABLE_WIFI_CONTROL)
endif()

if(WITH_CONNECTIVITY_MANAGER_ZIGBEE_CONTROL)
  pkg_check_modules(ADK_QAPI adk-qapi REQUIRED)
  add_definitions(-DENABLE_P2P_MODE -DCONFIG_DAEMON_MODE)
endif()

if(WITH_CONNECTIVITY_MANAGER_ZIGBEE_CONTROL)
  add_definitions(-DCONNECTIVITY_MANAGER_ENABLE_ZIGBEE_CONTROL)
endif()

if(WITH_DUAL_RADIO_SUPPORT)
   add_definitions(-DDUAL_RADIO_SUPPORT)
endif()

set(CONFIG_DEVICE_DB "adk.device.db" CACHE STRING "")
add_definitions(-DCONFIG_PATH_DEVICE="${CONFIG_DEVICE_DB}")

set(CONFIG_CONNECTIVITY_WIFI_DB "adk.connectivity.wifi.db" CACHE STRING "")
add_definitions(-DCONFIG_PATH_CONNECTIVITY_WIFI="${CONFIG_CONNECTIVITY_WIFI_DB}")

set(CONFIG_CONNECTIVITY_BT_DB "adk.connectivity.bt.db" CACHE STRING "")
add_definitions(-DCONFIG_PATH_CONNECTIVITY_BT="${CONFIG_CONNECTIVITY_BT_DB}")

set(CONFIG_CONNECTIVITY_STATES_DB "adk.connectivity.states.db" CACHE STRING "")
add_definitions(-DCONFIG_PATH_CONNECTIVITY_STATES="${CONFIG_CONNECTIVITY_STATES_DB}")

set(CONFIG_CONNECTIVITY_ZIGBEE_DB "adk.connectivity.zigbee.db" CACHE STRING "")
add_definitions(-DCONFIG_PATH_CONNECTIVITY_ZIGBEE="${CONFIG_CONNECTIVITY_ZIGBEE_DB}")

set(CONFIG_CONNECTIVITY_COEX_DB "adk.connectivity.coex.db" CACHE STRING "")
add_definitions(-DCONFIG_PATH_CONNECTIVITY_COEX="${CONFIG_CONNECTIVITY_COEX_DB}")

set(CONFIG_CONNECTIVITY_ETHERNET_DB "adk.connectivity.ethernet.db" CACHE STRING "")
add_definitions(-DCONFIG_PATH_CONNECTIVITY_ETHERNET="${CONFIG_CONNECTIVITY_ETHERNET_DB}")

link_directories(
  ${ADK_IPC_LIBRARY_DIRS}
  ${ADK_CONFIG_LIBRARY_DIRS}
  ${SDBUSCPP_LIBRARY_DIRS}
)
add_executable (
  ${PROJECT_NAME}
  
  main.cc
  connectivity-manager.cc
  utils/timer.cc
  utils/utils.cc
)

if(WITH_CONNECTIVITY_MANAGER_BT_CONTROL)
  target_sources(${PROJECT_NAME} PUBLIC
    bt-control/bt-control.cc
    coex-control/coex-control.cc)
endif()

if(WITH_CONNECTIVITY_MANAGER_WIFI_CONTROL)
  target_sources(${PROJECT_NAME} PUBLIC
    network-state-machine/network-state-machine.cc
    wifi-control/wifi-control.cc
    wifi-control/qcmap-control.cc
    wifi-control/wifi-scan.cc)
endif()

if(WITH_CONNECTIVITY_MANAGER_ZIGBEE_CONTROL)
  target_sources(${PROJECT_NAME} PUBLIC
    zigbee-control/zigbee-control.cc
    zigbee-control/qapi-control.cc
    zigbee-control/zigbee-control-config.cc)
endif()

if (WITH_CONNECTIVITY_MANAGER_ZIGBEE_CONTROL)
  target_link_libraries(
    ${PROJECT_NAME}
    ${ADK_QAPI_LIBRARIES}
    )
endif()

target_link_libraries(
  ${PROJECT_NAME}
  ${CMAKE_THREAD_LIBS_INIT}
  libqcmap_client.so
  libqmi.so
  libqmi_cci.so
  libnl-genl-3.so
  libnl-3.so
  cutils
  ${ADK_IPC_LIBRARIES}
  ${ADK_CONFIG_LIBRARIES}
  ${SDBUSCPP_LIBRARIES}
  ${PROTOBUF_LIBRARY}
  ${ADK_MESSAGES_LIBRARIES}
  ${ADK_MESSAGE_SERVICE_LIBRARIES}
)

target_include_directories (
  ${PROJECT_NAME} PUBLIC
  
  ${ADK_IPC_INCLUDE_DIRS}
  ${ADK_CONFIG_INCLUDE_DIRS}
  ${SDBUSCPP_INCLUDE_DIRS}
  ${ADK_MESSAGE_SERVICE_DIRS}
  ${ADK_MESSAGES_DIRS}
  ${PROTOBUF_DIRS}

  ./
)

install(
  TARGETS ${PROJECT_NAME}
  DESTINATION ${CMAKE_INSTALL_BINDIR}
)
