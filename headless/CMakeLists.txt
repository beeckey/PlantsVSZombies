# ADD LIBRARIES =======================================================================================
add_library(headless STATIC HeadlessFactory.cpp
        ReplayParser.cpp
        ReplayRunner.cpp
        SummaryObserver.cpp
        TraceObserver.cpp)
# ADD EXECUTABLES ======================================================================================
add_executable(pvz_headless main.cpp)
target_link_libraries(pvz_headless PRIVATE headless)
target_link_libraries(headless PUBLIC logic)