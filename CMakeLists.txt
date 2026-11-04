cmake_minimum_required(VERSION 3.28)

project(PlantsVSZombies LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)

# Weiger te compileren als de compiler C++17 niet ondersteunt
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Laad de FetchContent-module: daarmee kan CMake externe code downloaden
include(FetchContent)

# Beschrijf WAT er gedownload moet worden (nog niet downloaden)
FetchContent_Declare(SFML
        GIT_REPOSITORY https://github.com/SFML/SFML.git
        GIT_TAG 3.0.2
        # Download alleen die ene versie, niet de hele git-geschiedenis (sneller)
        GIT_SHALLOW ON
        # Bouw enkel de delen van SFML die je echt gebruikt
        EXCLUDE_FROM_ALL
        # Behandel SFML-headers als systeemheaders: geen warnings uit SFML-code
        SYSTEM)
FetchContent_MakeAvailable(SFML)


add_executable(game main.cpp)

# Koppel de SFML Graphics-module aan je programma
# (Graphics trekt automatisch Window en System mee)
target_link_libraries(game PRIVATE SFML::Graphics)