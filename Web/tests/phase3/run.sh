#!/bin/bash
# All phase 3 checks, one after the other, with a table at the end: the space, played.
#   Web/tests/phase3/run.sh               everything
#   Web/tests/phase3/run.sh space walk    only these
# space: every place from every other, blind walks, recovery, arrival points, pacing. jobs: whole jobs by 13 ways in and out. drives: home by car from everywhere.
# walk, drive, street, foot: real keys in the browser. street: the whole loud job of ../phase2/play.js on a night when the car comes to the street (seed 6, 12 ...); there it waits in the alley. junctions: what each street corner shows. home: the garage in the rain, on foot and from the car.
# ground_eye: the eye on foot and behind the car against every drawn triangle. ground_sight: earth or sky seen through the town. sweep: all differences between picture and rules as a list; only things he can walk into by 25 cm or more fail it. size: what the browser has to fetch.
# doors: every café and hotel that cannot be entered has a shut door, in the browser and in the plan for Unreal. closed: no look leaves the town (../../../Tools/check_closed.py).
# RUNS=20 jobs for each way in "jobs" (3 when left out). BUILD=1 compiles the browser's rules first, into a folder of its own; Web/build is never written. SHOTS and EXTRA as in ../phase2/kit.js.
cd "$(dirname "$0")" || exit 1; H="$(pwd)"; W="$(cd ../.. && pwd)"; T="$W/../Tests"; export SHOTS="${SHOTS:-${TMPDIR:-/tmp}/nickelrain-phase3}" NODE_PATH="${NODE_PATH:-/usr/local/lib/node_modules_global}"; mkdir -p "$SHOTS"
if [ -n "$BUILD" ]; then
	export EXTRA="${EXTRA:-$SHOTS/web}"; mkdir -p "$EXTRA/build"
	em++ -std=c++20 -O2 -fno-exceptions -Wall -I"$W/../Source/NickelRain/Core" "$W/bridge_job.cpp" -o "$EXTRA/build/job.js" -s MODULARIZE=1 -s EXPORT_NAME=NickelJob -s SINGLE_FILE=1 -s INITIAL_MEMORY=33554432 -s ALLOW_MEMORY_GROWTH=1 -s EXPORTED_FUNCTIONS=_malloc,_free -s EXPORTED_RUNTIME_METHODS=ccall,cwrap,UTF8ToString,HEAPF32 || exit 1
fi
LOG="$SHOTS/results.txt"; : > "$LOG"; bad=0; made=
rules() { # the tests without a browser, built here so that two people can test at once
	if [ -z "$made" ]; then g++ -std=c++20 -O2 -Wall -Wextra -Wshadow -Werror -Wno-misleading-indentation -I"$W/../Source/NickelRain/Core" "$T/route_tests.cpp" -o "$SHOTS/route_tests" || return 1; made=1; fi
	case $1 in jobs) timeout "${LIMIT:-3000}" "$SHOTS/route_tests" jobs "${RUNS:-3}";; *) timeout "${LIMIT:-300}" "$SHOTS/route_tests" "$1";; esac
}
for t in ${@:-space jobs drives walk drive street foot home junctions ground_eye ground_sight sweep size doors closed}; do
	s=$SECONDS; O="$SHOTS/$t.txt"
	case $t in
		space|jobs|drives) rules "$t" > "$O" 2>&1; code=$?; read -r n no <<< "$(sed -n 's/^routes: \([0-9]*\) passed, \([0-9]*\) failed.*/\1 \2/p' "$O")"; [ -n "$n" ] || { n=0; no=1; echo "NO  $t broke off" >> "$O"; } ;;
		street) k=6; while :; do (cd ../phase2 && timeout "${LIMIT:-900}" node play.js $k 0) > "$O" 2>&1; code=$?; [ $k -lt 24 ] && grep -q '^NO .*CAUGHT' "$O" || break; echo "street: the police won with seed $k, a fair end, so once more" | tee -a "$LOG"; k=$((k + 6)); done; n=$(grep -cE '^(ok|pass)' "$O"); no=$(grep -cE '^(NO|FAIL)' "$O") ;;
		sweep) { g++ -std=c++20 -O3 -I"$W/../Source/NickelRain/Core" ground_sweep.cpp -o "$SHOTS/ground_sweep" && python3 ground_dump.py "$W/data" "$SHOTS/world.bin" && timeout "${LIMIT:-300}" "$SHOTS/ground_sweep" "$SHOTS/world.bin" ground body holes eyes feet float; } > "$O" 2>&1; code=$?; [ $code -eq 0 ] || echo "NO  sweep broke off" >> "$O"; n=$(grep -cE '^ok' "$O"); no=$(grep -cE '^NO' "$O") ;;
		doors|closed) python3 "$W/../Tools/check_$t.py" > "$O" 2>&1; code=$?; n=$(grep -c "^PASS" "$O"); no=$(grep -c "^FAIL" "$O"); [ $((n + no)) -gt 0 ] || { no=1; echo "NO  $t broke off" >> "$O"; } ;;
		*) [ -f "$t.js" ] || { printf '%-10s not written yet\n' "$t" | tee -a "$LOG"; bad=1; continue; }
			k=${SEED:-5}; while :; do timeout "${LIMIT:-900}" node "$t.js" $([ "$t" = foot ] && echo "$k") > "$O" 2>&1; code=$?; [[ $t == foot && $k -lt $((${SEED:-5} + 18)) ]] && grep -qE '^NO .*(CAUGHT|HOME BY CAR|STILL CHASED)' "$O" || break; echo "foot: with seed $k the police won, stayed behind him, or he came home by car, all fair, so once more" | tee -a "$LOG"; k=$((k + 6)); done
			n=$(grep -cE '^(ok|pass)' "$O"); no=$(grep -cE '^(NO|FAIL)' "$O") ;;
	esac
	[ $code -eq 124 ] && { echo "NO  $t took too long" >> "$O"; no=$((no + 1)); }; [ $code -ne 0 ] && bad=1
	printf '%-10s %3d ok %3d not   %4d s\n' "$t" "$n" "$no" $((SECONDS - s)) | tee -a "$LOG"; grep -A3 -E '^(NO|FAIL)|STUCK' "$O" | grep -E '^(NO|FAIL)|STUCK|^      ' | cut -c1-160 | tee -a "$LOG"
done; echo "Everything in $SHOTS"; exit $bad
