#!/usr/bin/env bash
# Compiles the game's C++ rules for the browser. Needs Emscripten.
set -euo pipefail
cd "$(dirname "$0")"; mkdir -p build
emcc -std=c++17 -O2 -fexceptions -I../Source/NickelRain/Core bridge.cpp -o build/rules.js -s MODULARIZE=1 -s EXPORT_NAME=NickelRules -s SINGLE_FILE=1 -s ALLOW_MEMORY_GROWTH=1 \
	-s EXPORTED_FUNCTIONS=_malloc,_free -s EXPORTED_RUNTIME_METHODS=ccall,UTF8ToString 2>&1 | grep -v "^cache\|^system\|INFO" || true
ls -la build/rules.js
