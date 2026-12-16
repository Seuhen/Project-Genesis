cmake_minimum_required(VERSION 3.20)
project(Genesis VERSION 2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$")
    add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:-Wall;-Wextra;-Wpedantic>")
endif()

add_library(genesis_game STATIC
    src/game/adventure.cpp
    src/game/crafting.cpp
    src/game/economy.cpp
    src/game/game.cpp
    src/game/inventory.cpp
    src/game/navigation.cpp
    src/game/progression.cpp
    src/game/recipe_registry.cpp
    src/game/regions.cpp
    src/game/resource_placement.cpp
    src/game/resources.cpp
    src/game/route_plan.cpp
    src/game/saved_game.cpp
    src/game/world.cpp
)
target_include_directories(genesis_game PUBLIC include)

add_library(genesis_save STATIC src/persistence/save.cpp)
target_link_libraries(genesis_save PUBLIC genesis_game)

option(GENESIS_CLASSIC_ONLY "Build only the dependency-free classic terminal frontend" OFF)

set(GENESIS_APP_SOURCES src/main.cpp src/terminal/terminal.cpp)
if(NOT GENESIS_CLASSIC_ONLY)
    include(FetchContent)

    set(GENESIS_FTXUI_ARCHIVE "${PROJECT_SOURCE_DIR}/third_party/ftxui/ftxui-7.0.3-source.tar.gz"
        CACHE FILEPATH "Vendored official FTXUI v7.0.3 source archive")
    if(NOT EXISTS "${GENESIS_FTXUI_ARCHIVE}" OR IS_DIRECTORY "${GENESIS_FTXUI_ARCHIVE}")
        message(FATAL_ERROR
            "Vendored FTXUI archive missing: ${GENESIS_FTXUI_ARCHIVE}\n"
            "Restore third_party/ftxui/ftxui-7.0.3-source.tar.gz or configure with "
            "-DGENESIS_CLASSIC_ONLY=ON.")
    endif()

    set(FTXUI_ENABLE_INSTALL OFF)
    set(BUILD_SHARED_LIBS OFF)
    if(POLICY CMP0135)
        cmake_policy(SET CMP0135 NEW)
    endif()
    FetchContent_Declare(ftxui
        URL "${GENESIS_FTXUI_ARCHIVE}"
        URL_HASH SHA256=be506d647bf6eed2e7927f99ea080bcccff0938d9a35617756161d5b76df8b8a
    )
    FetchContent_MakeAvailable(ftxui)

    list(APPEND GENESIS_APP_SOURCES
        src/tui/layout.cpp
        src/tui/main.cpp
        src/tui/panels.cpp
        src/tui/presentation.cpp
        src/tui/world_view.cpp
    )
endif()

add_executable(genesis ${GENESIS_APP_SOURCES})
target_include_directories(genesis PRIVATE src)
target_link_libraries(genesis PRIVATE genesis_save)
if(NOT GENESIS_CLASSIC_ONLY)
    target_include_directories(genesis PRIVATE src/tui)
    target_link_libraries(genesis PRIVATE ftxui::ftxui)
    target_compile_definitions(genesis PRIVATE GENESIS_WITH_TUI=1)
endif()

enable_testing()

add_executable(genesis_tests
    tests/all_tests.cpp
    tests/singly_linked_list_tests.cpp
    tests/array_2d_tests.cpp
    tests/stack_tests.cpp
    tests/circular_queue_tests.cpp
    tests/graph_tests.cpp
    tests/bfs_tests.cpp
    tests/binary_search_tree_tests.cpp
    tests/hash_table_tests.cpp
    tests/game_tests.cpp
    tests/world_navigation_tests.cpp
    tests/resource_tests.cpp
    tests/recipe_registry_tests.cpp
    tests/crafting_tests.cpp
    tests/presentation_tests.cpp
    tests/panel_tests.cpp
    tests/academic_tests.cpp
    tests/save_tests.cpp
    tests/economy_tests.cpp
    tests/adventure_tests.cpp
    src/tui/presentation.cpp
    src/tui/panels.cpp
)
target_include_directories(genesis_tests PRIVATE include src src/tui)
target_link_libraries(genesis_tests PRIVATE genesis_save)
add_test(NAME genesis COMMAND genesis_tests)
