cmake_minimum_required(VERSION 2.8)

project(adk-skeleton)

find_package (Threads)

# Locate GTest
find_package(GTest REQUIRED)
include_directories(${GTEST_INCLUDE_DIRS})

add_executable(
  ${PROJECT_NAME}
  src/main.cc
  src/adk-skeleton.cc
)

target_link_libraries(
  ${PROJECT_NAME}
  ${CMAKE_THREAD_LIBS_INIT}
  ${Boost_LIBRARIES}
)

target_link_libraries (${PROJECT_NAME} ${CMAKE_THREAD_LIBS_INIT})

target_include_directories(
  ${PROJECT_NAME} PUBLIC
  ${CMAKE_SOURCE_DIR}
  ${Boost_INCLUDE_DIRS}
)

install(
  TARGETS ${PROJECT_NAME}
  DESTINATION ${CMAKE_INSTALL_LIBEXECDIR}/examples/${PROJECT_NAME}/
)


# Link runTests with what we want to test and the GTest and pthread library
include_directories("src")
include_directories("../include")
add_executable(${PROJECT_NAME}-UnitTests test/${PROJECT_NAME}-UnitTests.cc)
target_link_libraries(${PROJECT_NAME}-UnitTests ${GTEST_LIBRARIES} pthread)

# now run the tests

##################################
# Just make the test runnable with
#   $ make test

enable_testing()
add_test(NAME    ${PROJECT_NAME}-UnitTests 
         COMMAND ${PROJECT_NAME}-UnitTests)

