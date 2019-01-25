# Create code under test "libraries"
add_library(button-config-lib
            ${PROJECT_SOURCE_DIR}/src/button-config.cc)

link_directories(
  ${ADK_CONFIG_LIBRARY_DIRS}
)

target_include_directories(
  button-config-lib PUBLIC
  ${ADK_CONFIG_INCLUDE_DIRS}
)

target_link_libraries(
  button-config-lib
  dbus-cpp-stub
  ${ADK_CONFIG_LIBRARIES}
)

add_library(button-manager-lib
            ${PROJECT_SOURCE_DIR}/src/button-manager.cc)

target_link_libraries(
  button-manager-lib
  button-config-lib
  dbus-cpp-stub
)

target_include_directories (
  button-config-lib PUBLIC
  ${PROJECT_SOURCE_DIR}/src
)

target_include_directories (
  button-manager-lib PUBLIC
  ${PROJECT_SOURCE_DIR}/src
)

# Create test executables
add_executable(
 button-config-unit-tests
 button-config-unit-tests.cc
)

add_executable(
  button-manager-unit-tests
  button-manager-unit-tests.cc
)

target_link_libraries(
  button-config-unit-tests
  gtest_main
  button-config-lib
)

target_link_libraries(
  button-manager-unit-tests
  gmock_main
  adk-ipc-fake
  button-manager-lib
  ${ADK_MESSAGE_SERVICE_LIBRARIES}

)

# Add test executables to ctest
add_test(NAME button-config-unit-tests
         COMMAND button-config-unit-tests)

add_test(NAME button-manager-unit-tests
         COMMAND button-manager-unit-tests)

# Generate test ADK config database
add_custom_command(
  OUTPUT adk.button.db
  COMMAND sqlite3 adk.button.db < ${CMAKE_CURRENT_SOURCE_DIR}/test.adkschema.txt
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
  DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/test.adkschema.txt
  VERBATIM
)

add_custom_target (
    create_button_db ALL
    DEPENDS adk.button.db
    COMMENT "Building custom target adk.button.db for test" VERBATIM
)
