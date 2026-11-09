add_executable(pvz_tests main.cpp)
target_link_libraries(pvz_tests PRIVATE headless)

add_test(NAME pvz_tests COMMAND pvz_tests)