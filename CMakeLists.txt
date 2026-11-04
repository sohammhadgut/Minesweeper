cmake_minimum_required(VERSION 3.16)
project(ds2003_minesweeper VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(MINESWEEPER_BUILD_TESTS "Build the project tests" ON)

add_library(minesweeper_core
    src/engine/rng.cpp
    src/engine/board.cpp
    src/engine/generator.cpp
    src/engine/flood.cpp
    src/engine/game.cpp
    src/engine/solver.cpp
    src/services/storage.cpp
    src/services/scoreboard.cpp
    src/services/statistics.cpp
    src/services/settings.cpp
    src/services/themes.cpp
    src/services/benchmark.cpp
)

target_include_directories(minesweeper_core PUBLIC include)
target_compile_features(minesweeper_core PUBLIC cxx_std_17)

if(MSVC)
    target_compile_options(minesweeper_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(minesweeper_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(MINESWEEPER_BUILD_TESTS)
    enable_testing()
    add_executable(phase1_tests tests/phase1_tests.cpp)
    target_link_libraries(phase1_tests PRIVATE minesweeper_core)
    target_include_directories(phase1_tests PRIVATE include)
    if(MSVC)
        target_compile_options(phase1_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(phase1_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME phase1_tests COMMAND phase1_tests)

    add_executable(phase2_tests tests/phase2_tests.cpp)
    target_link_libraries(phase2_tests PRIVATE minesweeper_core)
    target_include_directories(phase2_tests PRIVATE include)
    if(MSVC)
        target_compile_options(phase2_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(phase2_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME phase2_tests COMMAND phase2_tests)

    add_executable(phase3_tests tests/phase3_tests.cpp)
    target_link_libraries(phase3_tests PRIVATE minesweeper_core)
    target_include_directories(phase3_tests PRIVATE include)
    if(MSVC)
        target_compile_options(phase3_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(phase3_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME phase3_tests COMMAND phase3_tests)

    add_executable(phase4_tests tests/phase4_tests.cpp)
    target_link_libraries(phase4_tests PRIVATE minesweeper_core)
    target_include_directories(phase4_tests PRIVATE include)
    if(MSVC)
        target_compile_options(phase4_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(phase4_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME phase4_tests COMMAND phase4_tests)

    add_executable(phase5_tests tests/phase5_tests.cpp)
    target_include_directories(phase5_tests PRIVATE include)
    if(MSVC)
        target_compile_options(phase5_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(phase5_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME phase5_tests COMMAND phase5_tests)

    add_executable(phase6_tests tests/phase6_tests.cpp)
    target_include_directories(phase6_tests PRIVATE include)
    if(MSVC)
        target_compile_options(phase6_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(phase6_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME phase6_tests COMMAND phase6_tests)

    add_executable(phase7_tests tests/phase7_tests.cpp)
    target_link_libraries(phase7_tests PRIVATE minesweeper_core)
    target_include_directories(phase7_tests PRIVATE include)
    if(MSVC)
        target_compile_options(phase7_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(phase7_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME phase7_tests COMMAND phase7_tests)
endif()

add_library(minesweeper_gui_support
    src/gui/camera.cpp
    src/gui/input.cpp
    src/gui/screens.cpp
    src/gui/animation.cpp
)
target_include_directories(minesweeper_gui_support PUBLIC include)
target_link_libraries(minesweeper_gui_support PUBLIC minesweeper_core)
target_compile_features(minesweeper_gui_support PUBLIC cxx_std_17)
if(MSVC)
    target_compile_options(minesweeper_gui_support PRIVATE /W4 /permissive-)
else()
    target_compile_options(minesweeper_gui_support PRIVATE -Wall -Wextra -Wpedantic)
endif()
if(TARGET phase5_tests)
    target_sources(phase5_tests PRIVATE src/app/controller.cpp)
    target_link_libraries(phase5_tests PRIVATE minesweeper_gui_support)
endif()
if(TARGET phase6_tests)
    target_sources(phase6_tests PRIVATE src/app/controller.cpp)
    target_link_libraries(phase6_tests PRIVATE minesweeper_gui_support)
endif()

add_executable(minesweeper_app
    src/app/controller.cpp
    src/app/main.cpp
)
target_include_directories(minesweeper_app PRIVATE include)
target_link_libraries(minesweeper_app PRIVATE minesweeper_gui_support)
target_compile_features(minesweeper_app PRIVATE cxx_std_17)
if(MSVC)
    target_compile_options(minesweeper_app PRIVATE /W4 /permissive-)
else()
    target_compile_options(minesweeper_app PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(minesweeper_benchmark src/app/benchmark_main.cpp)
target_include_directories(minesweeper_benchmark PRIVATE include)
target_link_libraries(minesweeper_benchmark PRIVATE minesweeper_core)
target_compile_features(minesweeper_benchmark PRIVATE cxx_std_17)
if(MSVC)
    target_compile_options(minesweeper_benchmark PRIVATE /W4 /permissive-)
else()
    target_compile_options(minesweeper_benchmark PRIVATE -Wall -Wextra -Wpedantic)
endif()

find_package(SFML 2.6 COMPONENTS graphics window system QUIET)
if(NOT SFML_FOUND)
    find_package(SFML 2 COMPONENTS graphics window system QUIET)
endif()
if(SFML_FOUND)
    target_sources(minesweeper_app PRIVATE src/gui/renderer.cpp)
    target_compile_definitions(minesweeper_app PRIVATE MINESWEEPER_HAS_SFML=1)
    if(TARGET SFML::Graphics)
        target_link_libraries(minesweeper_app PRIVATE SFML::Graphics SFML::Window SFML::System)
    else()
        target_link_libraries(minesweeper_app PRIVATE sfml-graphics sfml-window sfml-system)
    endif()
else()
    message(STATUS "SFML not found: minesweeper_app will use the terminal fallback")
endif()
