# ADD LIBRARY =========================================================================================
add_library(logic STATIC commands/CollectSunCommand.cpp
        commands/PlantCommand.cpp
        commands/ShovelCommand.cpp
        config/ConfigLoader.cpp
        core/Subject.cpp
        factory/ModelFactory.cpp
        model/EntityModel.cpp
        model/LawnMower.cpp
        model/Plant.cpp
        model/Projectile.cpp
        model/Sun.cpp
        model/Zombie.cpp
        model/plants/CherryBomb.cpp
        model/plants/Peashooter.cpp
        model/plants/PotatoMine.cpp
        model/plants/ShooterPlant.cpp
        model/plants/SnowPea.cpp
        model/plants/Sunflower.cpp
        model/plants/Torchwood.cpp
        model/plants/WallNut.cpp
        model/zombie_states/DyingState.cpp
        model/zombie_states/EatingState.cpp
        model/zombie_states/VaultingState.cpp
        model/zombie_states/WalkingState.cpp
        model/zombies/NewspaperZombie.cpp
        model/zombies/PoleVaultingZombie.cpp
        score/HighscoreTable.cpp
        score/Score.cpp
        util/Stopwatch.cpp
        util/Random.cpp
        world/Lawn.cpp
        world/SeedBank.cpp
        world/WaveSpawner.cpp
        world/World.cpp)

# INCLUDE TO ROOT ===================================================================================
target_include_directories(logic PUBLIC ${PROJECT_SOURCE_DIR})
target_link_libraries(logic PRIVATE nlohmann_json::nlohmann_json)
# Floating-point the same on every platform (no fused multiply-add on ARM): replays give the same output everywhere
target_compile_options(logic PRIVATE -ffp-contract=off)