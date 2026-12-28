cmake_minimum_required(VERSION 3.16)
project(MatamStory CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(GAME_FILES MatamStory.cpp Battle.cpp Utilities.cpp Events/Event.cpp Players/Player.cpp)

add_executable(MatamStory main.cpp ${GAME_FILES})
target_include_directories(MatamStory PRIVATE .)
target_compile_options(MatamStory PRIVATE -Wall -Wextra -pedantic)

# The visual version, for the desktop or (with Emscripten) for the browser
option(VISUAL "Build the visual version, which downloads raylib" OFF)
if(VISUAL)
    enable_language(C)
    include(FetchContent)
    FetchContent_Declare(raylib
            URL https://github.com/raysan5/raylib/archive/refs/tags/6.0.tar.gz
            URL_HASH SHA256=2b3ee1e2120c7a0796b33062c7e9a694dd8a8caa56a96319ac8c8ecf54a90d0b)
    FetchContent_MakeAvailable(raylib)

    add_executable(visual visual.cpp ${GAME_FILES})
    target_include_directories(visual PRIVATE .)
    target_compile_options(visual PRIVATE -Wall -Wextra)
    target_link_libraries(visual PRIVATE raylib)
    if(EMSCRIPTEN)
        target_compile_definitions(visual PRIVATE ASSETS_PATH="assets")
        set_target_properties(visual PROPERTIES OUTPUT_NAME index SUFFIX .html
                LINK_DEPENDS ${CMAKE_SOURCE_DIR}/assets/page.html)
        target_link_options(visual PRIVATE
                -sUSE_GLFW=3
                -sALLOW_MEMORY_GROWTH=1
                -sEXPORTED_RUNTIME_METHODS=HEAPF32
                --shell-file ${CMAKE_SOURCE_DIR}/assets/page.html
                --embed-file ${CMAKE_SOURCE_DIR}/assets@assets
                --exclude-file=*.html --exclude-file=*.gif)
    else()
        target_compile_definitions(visual PRIVATE ASSETS_PATH="${CMAKE_SOURCE_DIR}/assets")
    endif()
endif()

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

add_executable(battle_test tests/battle_test.cpp ${GAME_FILES})
target_include_directories(battle_test PRIVATE .)
target_compile_options(battle_test PRIVATE -Wall -Wextra -pedantic)
add_test(NAME battle COMMAND battle_test)
