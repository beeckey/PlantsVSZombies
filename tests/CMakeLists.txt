# Every test file is its own executable, so ctest shows one test per file.

# RECT TESTS ===========================================================================================
add_executable(pvz_test_rect TestRect.cpp)
target_link_libraries(pvz_test_rect PRIVATE headless)
add_test(NAME rect COMMAND pvz_test_rect)

# ENTITYMODEL TESTS ====================================================================================
add_executable(pvz_test_entitymodel TestEntityModel.cpp)
target_link_libraries(pvz_test_entitymodel PRIVATE headless)
add_test(NAME entitymodel COMMAND pvz_test_entitymodel)
