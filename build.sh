#!/bin/bash
set -e

echo "==================================================="
echo "Configuring and Building ABFGRH on Linux/macOS"
echo "==================================================="

# Check for cmake
if ! command -v cmake &> /dev/null; then
    echo "ERROR: cmake could not be found. Please install CMake."
    exit 1
fi

# Create build directory
mkdir -p build

# Configure build
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release

# Build binaries
cmake --build build --config Release

echo "==================================================="
echo "Build Successful!"
echo "==================================================="
