project(led-manager-unit-tests)

#set(CONFIG_LED_DB "adk.led-test.db" CACHE STRING "")
add_definitions(-DLED_CONFIG_FILENAME="${CONFIG_LED_DB}")

find_package(GTest)

link_directories(
    ${ADK_CONFIG_LIBRARY_DIRS}
)

# Locate GTest
if (GTEST_FOUND) 
    include_directories(
        ${GTEST_INCLUDE_DIRS}
        ../src
    )

    add_library(led-manager-lib
        ${PROJECT_SOURCE_DIR}/../src/ledpattern.cc
        ${PROJECT_SOURCE_DIR}/../src/ledconfig.cc
        ${PROJECT_SOURCE_DIR}/../src/ledgroup.cc
        ${PROJECT_SOURCE_DIR}/../src/led.cc
    )

    target_include_directories(
        led-manager-lib PUBLIC
        ${ADK_CONFIG_INCLUDE_DIRS}
        ${CMAKE_SOURCE_DIR}
        ${ADK_IPC_INCLUDE_DIRS}
        ${SDBUSCPP_INCLUDE_DIRS}
    )
                
    add_executable(
        ${PROJECT_NAME}
        led-test.cc
    )

    add_custom_command(
        OUTPUT ${CONFIG_LED_DB}
        COMMAND sqlite3 ${CONFIG_LED_DB} < "${CMAKE_CURRENT_SOURCE_DIR}/unit-test-db.txt"
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
        DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/unit-test-db.txt"
        COMMENT "Building custom command ${CONFIG_LED_DB} for test"
        VERBATIM
    )

    add_custom_target (
        create_example_db ALL
        DEPENDS ${CONFIG_LED_DB}
        COMMENT "Building custom target ${CONFIG_LED_DB} for test" VERBATIM
    )

    add_dependencies( ${PROJECT_NAME} create_example_db)

    enable_testing()

    add_test(NAME ${PROJECT_NAME}
        COMMAND ${PROJECT_NAME})
           
    target_link_libraries(
        ${PROJECT_NAME}
        ${GTEST_LIBRARIES}
        ${ADK_CONFIG_LIBRARIES}
        led-manager-lib
        pthread
    )

else(GTEST_FOUND)
    message ("GTEST Not found; not building unit tests for LED manager")
endif()
