#!/bin/bash
set -e

echo "==================================================="
echo "Running SSSP Binaries on Linux/macOS"
echo "==================================================="

BIN_DIR="build/bin"

if [ -f "$BIN_DIR/abfgrh_cli" ]; then
    echo "Running abfgrh_cli..."
    "$BIN_DIR/abfgrh_cli"
else
    echo "ERROR: abfgrh_cli not found. Did you run build.sh?"
fi

echo ""
echo "==================================================="
echo "Running Unit Tests (Google Test)"
echo "==================================================="
if [ -f "$BIN_DIR/abfgrh_tests" ]; then
    "$BIN_DIR/abfgrh_tests"
else
    echo "ERROR: abfgrh_tests not found."
fi

echo ""
echo "==================================================="
echo "Running Performance Benchmarks (Google Benchmark)"
echo "==================================================="
if [ -f "$BIN_DIR/abfgrh_bench" ]; then
    "$BIN_DIR/abfgrh_bench"
else
    echo "ERROR: abfgrh_bench not found."
fi
