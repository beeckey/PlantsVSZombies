cmake_minimum_required(VERSION 3.28)

project(PlantsVSZombies LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)

set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
enable_testing()

# JSON PARSER ======================================================================================
include(FetchContent)
FetchContent_Declare(json
        URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz)
FetchContent_MakeAvailable(json)


add_subdirectory(logic)
add_subdirectory(headless)

# BUILD GUI =========================================================================================
option(BUILD_GUI "BUILD GUI ON" ON)
if(BUILD_GUI)
    FetchContent_Declare(SFML
        GIT_REPOSITORY https://github.com/SFML/SFML.git
        GIT_TAG 3.0.2
        # Only download this one version, not the whole git history (faster)
        GIT_SHALLOW ON
        # Only build the parts of SFML that are actually used
        EXCLUDE_FROM_ALL
        # Treat SFML headers as system headers: no warnings from SFML code
        SYSTEM)
    # disable sfml build network
    set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(SFML)

    add_subdirectory(gui)
endif()

# TESTS ============================================================================================
# After the GUI, so the tests of the GUI (only when it is built) can link with it.
add_subdirectory(tests)
