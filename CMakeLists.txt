cmake_minimum_required(VERSION 3.28)

project(PlantsVSZombies LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)

set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
enable_testing()
add_subdirectory(logic)
add_subdirectory(headless)
add_subdirectory(tests)

# BUILD GUI =========================================================================================
option(BUILD_GUI "BUILD GUI ON" ON)
if(BUILD_GUI)
    include(FetchContent)

    FetchContent_Declare(SFML
        GIT_REPOSITORY https://github.com/SFML/SFML.git
        GIT_TAG 3.0.2
        # Download alleen die ene versie, niet de hele git-geschiedenis (sneller)
        GIT_SHALLOW ON
        # Bouw enkel de delen van SFML die je echt gebruikt
        EXCLUDE_FROM_ALL
        # Behandel SFML-headers als systeemheaders: geen warnings uit SFML-code
        SYSTEM)
    # disable sfml build network
    set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(SFML)

    add_subdirectory(gui)
endif()