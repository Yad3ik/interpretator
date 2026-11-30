#!/usr/bin/env bash
set -eu

cd -- "$(dirname -- "$0")/.."
cmake -S . -B build
cmake --build build --target mfy

"${CXX:-c++}" -std=c++20 -Wall -Wextra -Wpedantic target_tokens/run_tests.cpp -o build/run_tests
./build/run_tests
