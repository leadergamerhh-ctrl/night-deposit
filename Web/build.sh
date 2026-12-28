#!/usr/bin/env bash
# Compiles the game's C++ rules for the browser. Needs Emscripten.
set -euo pipefail
cd "$(dirname "$0")"; mkdir -p build
em++ -std=c++20 -O2 -fno-exceptions -Wall -I../Source/NickelRain/Core bridge_job.cpp -o build/job.tmp.js -s MODULARIZE=1 -s EXPORT_NAME=NickelJob -s SINGLE_FILE=1 -s INITIAL_MEMORY=33554432 -s ALLOW_MEMORY_GROWTH=1 \
	-s EXPORTED_FUNCTIONS=_malloc,_free -s EXPORTED_RUNTIME_METHODS=ccall,cwrap,UTF8ToString,HEAPF32
mv build/job.tmp.js build/job.js; ls -la build/job.js
