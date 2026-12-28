cmake_minimum_required(VERSION 3.16)
project(MatamStory CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(MatamStory
        main.cpp
        MatamStory.cpp
        Utilities.cpp
        Players/Player.cpp)
target_include_directories(MatamStory PRIVATE .)
target_compile_options(MatamStory PRIVATE -Wall -Wextra -pedantic)

# Each tests/<name>.expected is the exact output for <name>.events and <name>.players
enable_testing()
file(GLOB EXPECTED_FILES CONFIGURE_DEPENDS tests/*.expected)
foreach(EXPECTED ${EXPECTED_FILES})
    get_filename_component(NAME ${EXPECTED} NAME_WE)
    add_test(NAME ${NAME}
            COMMAND ${CMAKE_COMMAND} -DGAME=$<TARGET_FILE:MatamStory> -DCASE=${CMAKE_SOURCE_DIR}/tests/${NAME}
            -P ${CMAKE_SOURCE_DIR}/tests/run_test.cmake)
    set_tests_properties(${NAME} PROPERTIES TIMEOUT 10)
endforeach()
