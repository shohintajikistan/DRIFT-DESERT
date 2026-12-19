cmake_minimum_required(VERSION 3.22)
project(SHOHIN_DRIFT LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(shohin_game_core STATIC
    src/game/vehicle_state.cpp
    src/game/drift_simulation.cpp
)
target_include_directories(shohin_game_core PUBLIC include)
target_compile_features(shohin_game_core PUBLIC cxx_std_20)

include(CTest)
if(BUILD_TESTING)
    add_executable(shohin_simulation_tests tests/simulation_tests.cpp)
    target_link_libraries(shohin_simulation_tests PRIVATE shohin_game_core)
    add_test(NAME shohin_simulation_tests COMMAND shohin_simulation_tests)
endif()

option(SHOHIN_ENABLE_FILAMENT "Build the Google Filament renderer adapter" OFF)
if(SHOHIN_ENABLE_FILAMENT)
    if(NOT DEFINED FILAMENT_DIST_DIR)
        message(FATAL_ERROR "Set FILAMENT_DIST_DIR to the official Filament distribution built for this Android NDK/ABI.")
    endif()
    message(FATAL_ERROR "Filament renderer source is staged separately; enable only after the Android SDK and native window target are configured.")
endif()
