cmake_minimum_required(VERSION 3.0)
# Compilation options
set(CMAKE_CXX_STANDARD 14)

project(wifi-ble-onboarding)

find_package(Threads REQUIRED)
pkg_check_modules(ADK_MESSAGE_SERVICE adk-message-service REQUIRED)
pkg_check_modules(PROCESS_CPP process-cpp)
pkg_check_modules(DBUSCPP dbus-cpp>=5.0 REQUIRED)
pkg_check_modules(LE_GATT_UTILS le-gatt-utils REQUIRED)
pkg_check_modules(LE_FRAMEWORK le-framework REQUIRED)
pkg_check_modules(GATT_FRAMEWORK gatt-framework REQUIRED)

add_executable(
  ${PROJECT_NAME}
  main.cc
  wifi-ble-onboarding.cc
  advertisingset-cb.cc
  gatt-server-cb.cc
  wifi-ble-onboarding-server.cc
)

target_link_libraries (
  ${PROJECT_NAME}
  ${ADK_MESSAGE_SERVICE_LDFLAGS}
  ${PROCESS_CPP_LIBRARIES}
  ${LE_GATT_UTILS_LIBRARIES}
  ${LE_FRAMEWORK_LIBRARIES}
  ${GATT_FRAMEWORK_LIBRARIES}
)

target_include_directories(
  ${PROJECT_NAME} PUBLIC
  ${ADK_MESSAGE_SERVICE_INCLUDE_DIRS}
  ${DBUSCPP_INCLUDE_DIRS}
  ${LE_GATT_UTILS_INCLUDE_DIRS}
  ${GATT_FRAMEWORK_INCLUDE_DIRS}
  ${LE_FRAMEWORK_INCLUDE_DIRS}
)

install(
  TARGETS ${PROJECT_NAME}
  DESTINATION ${CMAKE_INSTALL_BINDIR}/
)
