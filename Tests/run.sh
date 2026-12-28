#!/usr/bin/env bash
# Builds and runs the engine-free tests with strict warnings and memory checks, then plays 720 whole heists.
# Independent parts run side by side.  BOT_RUNS=40 plays 2,880 heists instead.
set -euo pipefail
cd "$(dirname "$0")"; mkdir -p build
CXX="${CXX:-g++}"; Strict="-std=c++20 -Wall -Wextra -Wshadow -Werror -Wno-misleading-indentation -I../Source/NickelRain/Core"
Stale() { [ ! -x "build/$1" ] || [ -n "$(find . ../Source/NickelRain/Core -maxdepth 1 \( -name '*.h' -o -name '*.cpp' -o -name run.sh \) -newer "build/$1" -print -quit)" ]; }
Builds=()
Build() { local Out=$1; shift; if Stale "$Out"; then $CXX $Strict "$@" "$Out.cpp" -o "build/$Out" & Builds+=($!); fi; }
Build core_tests -fsanitize=address,undefined -g
Build heist_tests -fsanitize=address,undefined -g -O1
Build heist_sim -O2
for B in "${Builds[@]}"; do wait "$B"; done
Jobs=(); ./build/core_tests & Jobs+=($!); ./build/heist_tests & Jobs+=($!)
for Level in 0 1 2; do ./build/heist_sim "${BOT_RUNS:-10}" $Level > build/heists_$Level.txt & Jobs+=($!); done
Bad=0; for J in "${Jobs[@]}"; do wait "$J" || Bad=1; done
cat build/heists_?.txt | grep -E "heists,|DEAD|BROKEN" || true
exit $Bad
