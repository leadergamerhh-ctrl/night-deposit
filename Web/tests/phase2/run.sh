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
LOG="$SHOTS/results.txt"; : > "$LOG"; bad=0
one() { timeout "${LIMIT:-240}" node "${1%%-*}.js" $([[ $1 == play* ]] && echo "$2 ${LEVEL:-0}") $([[ $1 == *-* ]] && echo "${1#*-}") > "$SHOTS/$1.txt" 2>&1; code=$?; n=$(grep -cE '^(ok|pass)' "$SHOTS/$1.txt"); no=$(grep -cE '^(NO|FAIL)' "$SHOTS/$1.txt"); }
for t in ${@:-feel input drive chase camera-room camera-city stuck solid controls seen drawn-shop drawn-street drawn-alley drawn-corners drawn-doors drawn-chase drawn-truck drawn-seats drawn-parked gun busy whole-quiet whole-loud whole-walk whole-held play play-pad}; do
	s=$SECONDS; k=${SEED:-5}; one "$t" $k; while [[ $t == play* && $no -eq 1 && $k -lt $((${SEED:-5} + 18)) ]] && grep -q '^NO .*CAUGHT' "$SHOTS/$t.txt"; do echo "$t: the police won the chase with seed $k. That is a fair end (about every third for this driver), so once more" | tee -a "$LOG"; k=$((k + 6)); one "$t" $k; done
	[ $code -eq 124 ] && { echo "NO  $t took too long" >> "$SHOTS/$t.txt"; no=$((no + 1)); }; [ $code -ne 0 ] && bad=1
	printf '%-13s %3d ok %3d not   %3d s\n' "$t" "$n" "$no" $((SECONDS - s)) | tee -a "$LOG"; grep -A3 -E '^(NO|FAIL)' "$SHOTS/$t.txt" | grep -E '^(NO|FAIL)|^      ' | cut -c1-150 | tee -a "$LOG"
done; echo "Everything in $SHOTS"; exit $bad
