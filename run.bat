@echo off
setlocal enabledelayedexpansion

echo ===================================================
echo Running SSSP CLI Application
echo ===================================================

set "BIN_DIR=build\bin\Release"
if not exist "!BIN_DIR!" (
    set "BIN_DIR=build\bin"
)

if exist "!BIN_DIR!\abfgrh_cli.exe" (
    echo Running abfgrh_cli.exe...
    "!BIN_DIR!\abfgrh_cli.exe"
) else (
    echo ERROR: abfgrh_cli.exe not found. Did you run build.bat?
)

echo.
echo ===================================================
echo Running Unit Tests (Google Test)
echo ===================================================
if exist "!BIN_DIR!\abfgrh_tests.exe" (
    echo Running abfgrh_tests.exe...
    "!BIN_DIR!\abfgrh_tests.exe"
) else (
    echo ERROR: abfgrh_tests.exe not found.
)

echo.
echo ===================================================
echo Running Performance Benchmarks (Google Benchmark)
echo ===================================================
if exist "!BIN_DIR!\abfgrh_bench.exe" (
    echo Running abfgrh_bench.exe...
    "!BIN_DIR!\abfgrh_bench.exe"
) else (
    echo ERROR: abfgrh_bench.exe not found.
)

echo.
echo ===================================================
echo Running Desktop Benchmarking GUI Application
echo ===================================================
if exist "!BIN_DIR!\abfgrh_gui.exe" (
    echo Running abfgrh_gui.exe...
    start "" "!BIN_DIR!\abfgrh_gui.exe"
) else (
    echo ERROR: abfgrh_gui.exe not found. Did you run build.bat?
)

exit /b 0
