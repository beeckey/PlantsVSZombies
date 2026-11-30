# Every test file is its own executable, so ctest shows one test per file.

# RECT TESTS ===========================================================================================
add_executable(pvz_test_rect TestRect.cpp)
target_link_libraries(pvz_test_rect PRIVATE headless)
add_test(NAME rect COMMAND pvz_test_rect)

# ENTITYMODEL TESTS ====================================================================================
add_executable(pvz_test_entitymodel TestEntityModel.cpp)
target_link_libraries(pvz_test_entitymodel PRIVATE headless)
add_test(NAME entitymodel COMMAND pvz_test_entitymodel)

# SUBJECT / OBSERVER TESTS =============================================================================
add_executable(pvz_test_subject TestSubject.cpp)
target_link_libraries(pvz_test_subject PRIVATE headless)
add_test(NAME subject COMMAND pvz_test_subject)

# TYPES TESTS ==========================================================================================
add_executable(pvz_test_types TestTypes.cpp)
target_link_libraries(pvz_test_types PRIVATE headless)
add_test(NAME types COMMAND pvz_test_types)

# ZOMBIE TESTS =========================================================================================
add_executable(pvz_test_zombie TestZombie.cpp)
target_link_libraries(pvz_test_zombie PRIVATE headless)
add_test(NAME zombie COMMAND pvz_test_zombie)

# ZOMBIE EVENT TESTS ===================================================================================
add_executable(pvz_test_zombieevents TestZombieEvents.cpp)
target_link_libraries(pvz_test_zombieevents PRIVATE headless)
add_test(NAME zombieevents COMMAND pvz_test_zombieevents)

# NEWSPAPER ZOMBIE TESTS ===============================================================================
add_executable(pvz_test_newspaper TestNewspaperZombie.cpp)
target_link_libraries(pvz_test_newspaper PRIVATE headless)
add_test(NAME newspaper COMMAND pvz_test_newspaper)

# POLE VAULTING ZOMBIE TESTS ===========================================================================
add_executable(pvz_test_polevaulting TestPoleVaultingZombie.cpp)
target_link_libraries(pvz_test_polevaulting PRIVATE headless)
add_test(NAME polevaulting COMMAND pvz_test_polevaulting)

# PLANT TESTS ==========================================================================================
add_executable(pvz_test_plant TestPlant.cpp)
target_link_libraries(pvz_test_plant PRIVATE headless)
add_test(NAME plant COMMAND pvz_test_plant)

# PLANT EVENT TESTS ====================================================================================
add_executable(pvz_test_plantevents TestPlantEvents.cpp)
target_link_libraries(pvz_test_plantevents PRIVATE headless)
add_test(NAME plantevents COMMAND pvz_test_plantevents)

# WALLNUT TESTS ========================================================================================
add_executable(pvz_test_wallnut TestWallNut.cpp)
target_link_libraries(pvz_test_wallnut PRIVATE headless)
add_test(NAME wallnut COMMAND pvz_test_wallnut)

# POTATO MINE TESTS ====================================================================================
add_executable(pvz_test_potatomine TestPotatoMine.cpp)
target_link_libraries(pvz_test_potatomine PRIVATE headless)
add_test(NAME potatomine COMMAND pvz_test_potatomine)

# CHERRY BOMB TESTS ====================================================================================
add_executable(pvz_test_cherrybomb TestCherryBomb.cpp)
target_link_libraries(pvz_test_cherrybomb PRIVATE headless)
add_test(NAME cherrybomb COMMAND pvz_test_cherrybomb)

# SUNFLOWER TESTS ======================================================================================
add_executable(pvz_test_sunflower TestSunflower.cpp)
target_link_libraries(pvz_test_sunflower PRIVATE headless)
add_test(NAME sunflower COMMAND pvz_test_sunflower)

# PEASHOOTER TESTS =====================================================================================
add_executable(pvz_test_peashooter TestPeashooter.cpp)
target_link_libraries(pvz_test_peashooter PRIVATE headless)
add_test(NAME peashooter COMMAND pvz_test_peashooter)

# SNOWPEA TESTS ========================================================================================
add_executable(pvz_test_snowpea TestSnowPea.cpp)
target_link_libraries(pvz_test_snowpea PRIVATE headless)
add_test(NAME snowpea COMMAND pvz_test_snowpea)

# PROJECTILE TESTS =====================================================================================
add_executable(pvz_test_projectile TestProjectile.cpp)
target_link_libraries(pvz_test_projectile PRIVATE headless)
add_test(NAME projectile COMMAND pvz_test_projectile)

# PROJECTILE EVENT TESTS ===============================================================================
add_executable(pvz_test_projectileevents TestProjectileEvents.cpp)
target_link_libraries(pvz_test_projectileevents PRIVATE headless)
add_test(NAME projectileevents COMMAND pvz_test_projectileevents)

# TORCHWOOD TESTS ======================================================================================
add_executable(pvz_test_torchwood TestTorchwood.cpp)
target_link_libraries(pvz_test_torchwood PRIVATE headless)
add_test(NAME torchwood COMMAND pvz_test_torchwood)

# SUN TESTS ============================================================================================
add_executable(pvz_test_sun TestSun.cpp)
target_link_libraries(pvz_test_sun PRIVATE headless)
add_test(NAME sun COMMAND pvz_test_sun)

# LAWN MOWER TESTS =====================================================================================
add_executable(pvz_test_lawnmower TestLawnMower.cpp)
target_link_libraries(pvz_test_lawnmower PRIVATE headless)
add_test(NAME lawnmower COMMAND pvz_test_lawnmower)

# LAWN TESTS ===========================================================================================
add_executable(pvz_test_lawn TestLawn.cpp)
target_link_libraries(pvz_test_lawn PRIVATE headless)
add_test(NAME lawn COMMAND pvz_test_lawn)

# CONFIGLOADER TESTS ===================================================================================
add_executable(pvz_test_configloader TestConfigLoader.cpp)
target_link_libraries(pvz_test_configloader PRIVATE headless)
# Runs from the project root, so the test can read config/stats.json
add_test(NAME configloader COMMAND pvz_test_configloader WORKING_DIRECTORY ${PROJECT_SOURCE_DIR})

# LEVEL LOADER TESTS ===================================================================================
add_executable(pvz_test_levelloader TestLevelLoader.cpp)
target_link_libraries(pvz_test_levelloader PRIVATE headless)
# Runs from the project root, so the test can read levels/level1.json, ...
add_test(NAME levelloader COMMAND pvz_test_levelloader WORKING_DIRECTORY ${PROJECT_SOURCE_DIR})

# SINGLETON TESTS (Random, Stopwatch) ==================================================================
add_executable(pvz_test_singletons TestSingletons.cpp)
target_link_libraries(pvz_test_singletons PRIVATE headless)
add_test(NAME singletons COMMAND pvz_test_singletons)

# MODEL FACTORY TESTS ==================================================================================
add_executable(pvz_test_modelfactory TestModelFactory.cpp)
target_link_libraries(pvz_test_modelfactory PRIVATE headless)
# Runs from the project root, so the test can read config/stats.json
add_test(NAME modelfactory COMMAND pvz_test_modelfactory WORKING_DIRECTORY ${PROJECT_SOURCE_DIR})

# WAVE SPAWNER TESTS ===================================================================================
add_executable(pvz_test_wavespawner TestWaveSpawner.cpp)
target_link_libraries(pvz_test_wavespawner PRIVATE headless)
add_test(NAME wavespawner COMMAND pvz_test_wavespawner)

# SEED BANK TESTS ======================================================================================
add_executable(pvz_test_seedbank TestSeedBank.cpp)
target_link_libraries(pvz_test_seedbank PRIVATE headless)
add_test(NAME seedbank COMMAND pvz_test_seedbank)

# WORLD TESTS ==========================================================================================
add_executable(pvz_test_world TestWorld.cpp)
target_link_libraries(pvz_test_world PRIVATE headless)
# Runs from the project root, so the test can read config/stats.json
add_test(NAME world COMMAND pvz_test_world WORKING_DIRECTORY ${PROJECT_SOURCE_DIR})

# WORLD ACTION TESTS (plant, shovel, collect sun, full fights) =========================================
add_executable(pvz_test_worldactions TestWorldActions.cpp)
target_link_libraries(pvz_test_worldactions PRIVATE headless)
# Runs from the project root, so the test can read config/stats.json
add_test(NAME worldactions COMMAND pvz_test_worldactions WORKING_DIRECTORY ${PROJECT_SOURCE_DIR})

# END OF A LEVEL TESTS (mowers, game over, cleared, progress) ==========================================
add_executable(pvz_test_worldend TestWorldEnd.cpp)
target_link_libraries(pvz_test_worldend PRIVATE headless)
# Runs from the project root, so the test can read config/stats.json
add_test(NAME worldend COMMAND pvz_test_worldend WORKING_DIRECTORY ${PROJECT_SOURCE_DIR})

# SCORE TESTS ==========================================================================================
add_executable(pvz_test_score TestScore.cpp)
target_link_libraries(pvz_test_score PRIVATE headless)
add_test(NAME score COMMAND pvz_test_score)

# REPLAY PARSER TESTS (and the commands) ===============================================================
add_executable(pvz_test_replayparser TestReplayParser.cpp)
target_link_libraries(pvz_test_replayparser PRIVATE headless)
# Runs from the project root, so the test can read config/stats.json
add_test(NAME replayparser COMMAND pvz_test_replayparser WORKING_DIRECTORY ${PROJECT_SOURCE_DIR})

# HEADLESS OBSERVER TESTS (trace and summary) ==========================================================
add_executable(pvz_test_headlessobservers TestHeadlessObservers.cpp)
target_link_libraries(pvz_test_headlessobservers PRIVATE headless)
# Runs from the project root, so the test can read config/stats.json
add_test(NAME headlessobservers COMMAND pvz_test_headlessobservers WORKING_DIRECTORY ${PROJECT_SOURCE_DIR})

# REPLAY RUNNER TESTS (arguments and whole runs) =======================================================
add_executable(pvz_test_replayrunner TestReplayRunner.cpp)
target_link_libraries(pvz_test_replayrunner PRIVATE headless)
# Runs from the project root, so the test can read config/stats.json
add_test(NAME replayrunner COMMAND pvz_test_replayrunner WORKING_DIRECTORY ${PROJECT_SOURCE_DIR})

# HIGHSCORE TABLE TESTS ================================================================================
add_executable(pvz_test_highscoretable TestHighscoreTable.cpp)
target_link_libraries(pvz_test_highscoretable PRIVATE headless)
add_test(NAME highscoretable COMMAND pvz_test_highscoretable)

# GUI TESTS (only when the GUI is built: they need SFML) ===============================================
if(TARGET gui)
    add_executable(pvz_test_camera TestCamera.cpp)
    target_link_libraries(pvz_test_camera PRIVATE gui)
    add_test(NAME camera COMMAND pvz_test_camera)

    add_executable(pvz_test_animation TestAnimation.cpp)
    target_link_libraries(pvz_test_animation PRIVATE gui)
    # Runs from the project root, so the test can read the sprite pack
    add_test(NAME animation COMMAND pvz_test_animation WORKING_DIRECTORY ${PROJECT_SOURCE_DIR})
endif()
