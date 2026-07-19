# Installation and Build Guide

This document provides step-by-step instructions to compile and run the **Adaptive Bellman-Ford using Graph-Aware Relaxation Heuristics (ABFGRH)** solver suite on Windows and Linux systems.

---

## 1. Prerequisites and System Dependencies

To build the project from source, your system must have the following tools installed:

### A. Core Requirements (All Systems)
*   **C++ Compiler**: A compiler supporting **C++17** or later.
    *   *Windows*: MSVC (Visual Studio 2019 or later with C++ Desktop Development tools).
    *   *Linux*: GCC 9+ or Clang 10+.
*   **CMake**: Version **3.14** or later.

### B. Optional / GUI Component Requirements
*   **Qt 6 SDK (Widgets & Charts)**: Required to build the Desktop Benchmarking GUI (`abfgrh_gui`). If Qt 6 is not installed or configured, the CMake build will fail unless GUI targets are disabled in `CMakeLists.txt`.
    *   *Windows*: Installed via the Qt Online Installer (MSVC compiler match, e.g., Qt 6.6.2 MSVC2019 64-bit).
    *   *Linux*: Install development packages via your system package manager (e.g. `qt6-base-dev` and `qt6-charts-dev`).
*   **Python 3**: Required to execute dataset generation and visualization plotting scripts under `scripts/`.
    *   *Dependencies*: Run `pip install -r requirements.txt` (requires `numpy`, `matplotlib`, `pandas`).

---

## 2. Build Instructions: Windows (Recommended)

A helper batch script (`build.bat`) is included in the project root to automate compiler setup, CMake configuration, and compiling.

### Quick Build
1. Open a standard terminal (Command Prompt or Developer PowerShell).
2. Navigate to the project root directory:
   ```cmd
   cd d:\Desktop\DSAProject
   ```
3. Run the automated build script:
   ```cmd
   .\build.bat
   ```

### Manual/Detailed Build Steps via CMake CLI
If you prefer to configure manually or have Qt installed in a custom location, run the following commands:
1. Open the **x64 Native Tools Command Prompt for VS** (ensures compiler tools like `cl.exe` are in your PATH).
2. Configure CMake, specifying the path to your Qt 6 installation (e.g., `D:/Qt/6.6.2/msvc2019_64`):
   ```cmd
   cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="D:/Qt/6.6.2/msvc2019_64"
   ```
3. Build all targets:
   ```cmd
   cmake --build build --config Release --target ALL_BUILD
   ```

Upon completion, all binary executables will be compiled and placed in `build\bin\Release\`.

---

## 3. Build Instructions: Linux / macOS

### System Setup (Ubuntu/Debian example)
1. Install base build packages and Qt6 development libraries:
   ```bash
   sudo apt-get update
   sudo apt-get install build-essential cmake qt6-base-dev qt6-charts-dev
   ```

### Quick Build
1. Navigate to the project root and make the helper script executable:
   ```bash
   chmod +x build.sh
   ```
2. Run the shell script:
   ```bash
   ./build.sh
   ```

### Manual CMake Build
```bash
mkdir -p build
cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
make -j$(nproc)
```

Binaries will be generated inside the `build/bin/` directory.

---

## 4. Running the Executable Targets

Four main targets are built under `build/bin/Release/` (or `build/bin/` on Linux):

### A. Correctness Verification (Google Test)
To run the automated test suite verifying solver correctness and negative cycle checks:
```cmd
# Windows
.\build\bin\Release\abfgrh_tests.exe

# Linux
./build/bin/abfgrh_tests
```

### B. Command-Line Solver CLI
To solve SSSP on a specific graph file using the command-line interface:
```cmd
# Windows
.\build\bin\Release\abfgrh_cli.exe data\samples\pos_sample.txt

# Linux
./build/bin/abfgrh_cli data/samples/pos_sample.txt
```

### C. Large-Scale Benchmark Runners
To execute the benchmarking runners comparing Dijkstra, Bellman-Ford, SPFA, and ABF:
*   **Main Benchmarks** (runs all 2,100 graph files, writes raw results to `benchmark_results.csv`):
    ```cmd
    .\build\bin\Release\abfgrh_benchmark_runner.exe
    ```
*   **Statistical Experiments** (runs $N=30$ trials for standard deviation summaries, writes to `statistical_results.csv`):
    ```cmd
    .\build\bin\Release\abfgrh_statistical_experiment.exe
    ```

### D. Graphical User Interface (GUI)
To launch the interactive dashboard:
```cmd
# Windows
.\build\bin\Release\abfgrh_gui.exe

# Linux
./build/bin/abfgrh_gui
```
*Note: Make sure Qt runtime libraries are in your path. On Windows, launching the GUI via double-clicking or from the terminal will automatically link required DLLs if build scripts ran successfully.*
