add_library(sse-server-lib
            ${PROJECT_SOURCE_DIR}/src/sse-server.cc)

target_include_directories (
  sse-server-lib PUBLIC
  ${PROJECT_SOURCE_DIR}/src
)

add_executable(
 sse-server-unit-tests
 sse-server-unit-tests.cc
)

target_link_libraries(
  sse-server-unit-tests
  sse-server-lib
  gmock_main
  )

# Add test executables to ctest
add_test(NAME sse-server-unit-tests
         COMMAND sse-server-unit-tests)
