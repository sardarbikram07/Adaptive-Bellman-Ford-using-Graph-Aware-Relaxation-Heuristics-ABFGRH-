cmake_minimum_required(VERSION 3.14)
project(abfgrh LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Find Qt 6 Package Dependencies (Optional)
find_package(Qt6 COMPONENTS Widgets Charts QUIET)

if(Qt6_FOUND)
    message(STATUS "Qt6 found. GUI application target (abfgrh_gui) is enabled.")
    # Configure Qt 6 Auto-Generators
    set(CMAKE_AUTOMOC ON)
    set(CMAKE_AUTOUIC ON)
    set(CMAKE_AUTORCC ON)
else()
    message(WARNING "Qt6 not found. GUI application target (abfgrh_gui) will be disabled.")
endif()


# Configure output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Header include paths
include_directories(include)

# Create library
add_library(abfgrh_lib
    src/graph.cpp
    src/scheduler.cpp
    src/solver.cpp
    src/metrics.cpp
)
target_include_directories(abfgrh_lib PUBLIC include)

# Main executable
add_executable(abfgrh_cli src/main.cpp)
target_link_libraries(abfgrh_cli PRIVATE abfgrh_lib)

# Desktop Benchmarking GUI Executable
if(Qt6_FOUND)
    add_executable(abfgrh_gui
        src/main_gui.cpp
        src/mainwindow.cpp
        src/pages/dashboardpage.cpp
        src/pages/researchdemopage.cpp
        src/pages/graphgeneratorpage.cpp
        src/pages/loadgraphpage.cpp
        src/pages/algorithmspage.cpp
        src/pages/benchmarkpage.cpp
        src/pages/testingpage.cpp
        src/pages/statisticspage.cpp
        src/pages/chartspage.cpp
        src/pages/reportspage.cpp
        src/pages/settingspage.cpp
        src/pages/aboutpage.cpp
        src/graph/graphmodel.cpp
        src/benchmark/benchmarkengine.cpp
        src/charts/chartmanager.cpp
        src/reports/reportgenerator.cpp
        src/utils/logger.cpp
        src/utils/configurationmanager.cpp
        resources/resources.qrc
        
        # Header files for AUTOMOC
        include/mainwindow.hpp
        include/pages/dashboardpage.hpp
        include/pages/researchdemopage.hpp
        include/pages/graphgeneratorpage.hpp
        include/pages/loadgraphpage.hpp
        include/pages/algorithmspage.hpp
        include/pages/benchmarkpage.hpp
        include/pages/testingpage.hpp
        include/pages/statisticspage.hpp
        include/pages/chartspage.hpp
        include/pages/reportspage.hpp
        include/pages/settingspage.hpp
        include/pages/aboutpage.hpp
        include/graph/graphmodel.hpp
        include/benchmark/benchmarkengine.hpp
        include/charts/chartmanager.hpp
        include/reports/reportgenerator.hpp
        include/utils/logger.hpp
        include/utils/configurationmanager.hpp
    )
    target_include_directories(abfgrh_gui PRIVATE include)
    target_link_libraries(abfgrh_gui PRIVATE abfgrh_lib Qt6::Widgets Qt6::Charts)
endif()


# Include FetchContent for dependencies
include(FetchContent)

# ---------------------------------------------------------------------------
# Google Test Integration
# ---------------------------------------------------------------------------
option(BUILD_TESTING "Build unit tests" ON)
if(BUILD_TESTING)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    )
    # For Windows: Prevent overriding the parent project's compiler/linker settings
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    add_executable(abfgrh_tests
        tests/test_main.cpp
        tests/test_graphs.cpp
        tests/test_solvers.cpp
        tests/test_cycles.cpp
    )
    target_link_libraries(abfgrh_tests PRIVATE abfgrh_lib gtest_main)
endif()

# ---------------------------------------------------------------------------
# Google Benchmark Integration
# ---------------------------------------------------------------------------
option(BUILD_BENCHMARKS "Build benchmarks" ON)
if(BUILD_BENCHMARKS)
    FetchContent_Declare(
        googlebenchmark
        URL https://github.com/google/benchmark/archive/refs/tags/v1.8.3.zip
    )
    set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
    set(BENCHMARK_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googlebenchmark)

    add_executable(abfgrh_bench
        benchmarks/bench_main.cpp
        benchmarks/bench_solvers.cpp
    )
    target_link_libraries(abfgrh_bench PRIVATE abfgrh_lib benchmark::benchmark)

    add_executable(abfgrh_benchmark_runner
        benchmarks/run_benchmarks.cpp
    )
    target_link_libraries(abfgrh_benchmark_runner PRIVATE abfgrh_lib)

    add_executable(abfgrh_statistical_experiment
        benchmarks/run_statistical_experiments.cpp
    )
    target_link_libraries(abfgrh_statistical_experiment PRIVATE abfgrh_lib)
endif()
