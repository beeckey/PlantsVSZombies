# ADD LIBRARY =========================================================================================
add_library(gui STATIC Animation.cpp
        Button.cpp
        Camera.cpp
        ConcreteFactory.cpp
        Game.cpp
        Hud.cpp
        LevelInput.cpp
        StateManager.cpp
        TextureAtlas.cpp
        states/ErrorState.cpp
        states/GameEndState.cpp
        states/LevelClearedState.cpp
        states/LevelState.cpp
        states/MenuState.cpp
        states/PausedState.cpp
        states/State.cpp
        views/EntityView.cpp
        views/LawnMowerView.cpp
        views/PlantView.cpp
        views/ProjectileView.cpp
        views/SunView.cpp
        views/ZombieView.cpp)

# ADD EXECUTABLE =====================================================================================
add_executable(game main.cpp)
# LINK LIBRARIES =====================================================================================
target_link_libraries(gui PUBLIC logic SFML::Graphics)
# The TextureAtlas reads pvz_atlas.json
target_link_libraries(gui PRIVATE nlohmann_json::nlohmann_json)
target_link_libraries(game PRIVATE gui)