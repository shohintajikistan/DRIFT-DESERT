cmake_minimum_required(VERSION 3.22)
project(SHOHIN_DRIFT LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(shohin_game_core STATIC
    src/game/vehicle_state.cpp
)
target_include_directories(shohin_game_core PUBLIC include)
target_compile_features(shohin_game_core PUBLIC cxx_std_20)

option(SHOHIN_ENABLE_FILAMENT "Build the Google Filament renderer adapter" OFF)
if(SHOHIN_ENABLE_FILAMENT)
    message(FATAL_ERROR
        "Filament integration is the next migration milestone. Configure the "
        "official Filament SDK/toolchain for the selected platform before enabling it.")
endif()
