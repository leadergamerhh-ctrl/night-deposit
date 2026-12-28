#!/usr/bin/env bash
# Builds and runs the engine-free tests with strict warnings and memory checks.
set -euo pipefail
cd "$(dirname "$0")"; mkdir -p build
"${CXX:-g++}" -std=c++20 -Wall -Wextra -Wshadow -Werror -Wno-misleading-indentation -fsanitize=address,undefined -g core_tests.cpp -o build/core_tests
./build/core_tests
