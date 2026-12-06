#!/bin/bash
set -e
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
echo "Build done. Run: ./build/ot_twin --scenario live-rca --auto-approve"
