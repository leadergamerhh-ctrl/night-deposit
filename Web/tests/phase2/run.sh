#!/bin/bash
# All phase 2 checks of the browser game, one after the other, with a table at the end.
#   Web/tests/phase2/run.sh             everything
#   Web/tests/phase2/run.sh feel play   only these
# BUILD=1 compiles the rules first, into a folder of its own; Web/build is never written. SHOTS and EXTRA as in kit.js.
cd "$(dirname "$0")" || exit 1; W="$(cd ../.. && pwd)"; export SHOTS="${SHOTS:-${TMPDIR:-/tmp}/nickelrain-phase2}" NODE_PATH="${NODE_PATH:-/usr/local/lib/node_modules_global}"; mkdir -p "$SHOTS"
if [ -n "$BUILD" ]; then
	export EXTRA="${EXTRA:-$SHOTS/web}"; mkdir -p "$EXTRA/build"
	em++ -std=c++20 -O2 -fno-exceptions -Wall -I"$W/../Source/NickelRain/Core" "$W/bridge_job.cpp" -o "$EXTRA/build/job.js" -s MODULARIZE=1 -s EXPORT_NAME=NickelJob -s SINGLE_FILE=1 -s INITIAL_MEMORY=33554432 -s ALLOW_MEMORY_GROWTH=1 -s EXPORTED_FUNCTIONS=_malloc,_free -s EXPORTED_RUNTIME_METHODS=ccall,cwrap,UTF8ToString,HEAPF32 || exit 1
fi
LOG="$SHOTS/results.txt"; : > "$LOG"; bad=0; for t in ${@:-feel input drive camera-room camera-city stuck controls play play-pad}; do
	s=$SECONDS; timeout "${LIMIT:-240}" node "${t%%-*}.js" $([[ $t == play* ]] && echo "${SEED:-5} ${LEVEL:-0}") $([[ $t == *-* ]] && echo "${t#*-}") > "$SHOTS/$t.txt" 2>&1; code=$?; n=$(grep -cE '^(ok|pass)' "$SHOTS/$t.txt"); no=$(grep -cE '^(NO|FAIL)' "$SHOTS/$t.txt"); [ $code -eq 124 ] && { echo "NO  $t took too long" >> "$SHOTS/$t.txt"; no=$((no + 1)); }; [ $code -ne 0 ] && bad=1
	printf '%-13s %3d ok %3d not   %3d s\n' "$t" "$n" "$no" $((SECONDS - s)) | tee -a "$LOG"; grep -A3 -E '^(NO|FAIL)' "$SHOTS/$t.txt" | grep -E '^(NO|FAIL)|^      ' | cut -c1-150 | tee -a "$LOG"
done; echo "Everything in $SHOTS"; exit $bad
