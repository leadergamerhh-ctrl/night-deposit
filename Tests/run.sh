#!/usr/bin/env bash
# Builds and runs every engine-free test with strict warnings, as many side by side as the machine has cores.
#   bash Tests/run.sh             everything, small samples
#   bash Tests/run.sh drive       only programs with "drive" in their name
#   CORES=1 bash Tests/run.sh     one at a time, when others need the machine
#   SAFE=1 bash Tests/run.sh      the big tests also look for memory errors (minutes to build)
#   SPEED=1 bash Tests/run.sh     only what one step of a car chase costs
#   LIMITS=1 bash Tests/run.sh    only the aims of the balance: 60 jobs of each plan on each level for who owns nothing, careers of 25 jobs, builds against each other, 100 hunts on normal (on four free cores about ten minutes; LIMITS=1 bash Tests/run.sh career for the careers alone)
#   RUNS=10 bash Tests/run.sh     ten times as many simulated heists, jobs and chases
# What each program printed is in Tests/build/<name>.txt
set -uo pipefail
cd "$(dirname "$0")"; mkdir -p build
CXX="${CXX:-g++}"; Core=../Source/NickelRain/Core; Only="${1:-}"; N="${RUNS:-1}"; Cores="${CORES:-$(nproc 2>/dev/null || echo 4)}"; Start=$SECONDS
Strict="-std=c++20 -Wall -Wextra -Wshadow -Werror -Wno-misleading-indentation -I$Core"; Safe="-fsanitize=address,undefined -g"; Deep=""; [ -z "${SAFE:-}" ] || Deep="$Safe"
#     name          how it is built   what it is given (one program for each line)
List="core_tests    |$Safe|
day_tests     |$Safe|
scene_tests   |$Safe|
money_tests   |$Safe|
parts_tests   |$Safe|
climb_tests   |$Safe|
spy_tests     |$Deep -O1|
dress_tests   |$Safe|
streets_tests |$Safe -O1|
stores_tests  |$Safe -O1|
chance_tests  |$Safe -O1|
cell_tests    |$Safe -O1|
jail_tests    |$Safe|
partner_tests |$Safe|
jail_sim      |-O2|$((N * 400))
plan_tests    |$Deep -O1|
front_tests   |-O2|
hunt_tests    |-O2|
heist_tests   |$Deep -O1|
player_tests  |$Deep -O1|
drive_tests   |-O2|
foot_tests    |-O2|
traffic_tests |-O2|
close_tests   |-O2|20
world_tests   |-O2|6000
heist_sim     |-O2|$((N * 6)) 0
heist_sim     |-O2|$((N * 6)) 1
heist_sim     |-O2|$((N * 6)) 2
job_sim       |-O2|$N 0
job_sim       |-O2|$N 1
job_sim       |-O2|$N 2
job_sim       |-O2|--visit 36
career_sim    |-O2|$N 0 0
career_sim    |-O2|$N 1 0
career_sim    |-O2|$N 2 0
night_sim     |-O2 -I../Source/NickelRain|$((N * 2))
drive_sim     |-O2|$((N * 2))
drive_sim     |-O2|1 0 0 0 24
hunt_sim      |-O2|$((N * 3)) 1
hunt_sim      |-O2|--stand
route_tests   |-O2|space
route_tests   |-O2|jobs $((N * 3))
route_tests   |-O2|drives $((N * 20))"
[ -z "${SPEED:-}" ] || List="drive_sim     |-O2|--speed" # what a step of a chase costs: only true on a quiet machine, so it is not part of the usual run
[ -z "${LIMITS:-}" ] || List="job_sim       |-O2|--limits 0 60 80000
job_sim       |-O2|--limits 1 60 80000
job_sim       |-O2|--limits 2 60 80000
career_sim    |-O2|--limits 0 0 6
career_sim    |-O2|--limits 1 0 6
career_sim    |-O2|--limits 2 0 6
career_sim    |-O2|--limits 1 1 3
career_sim    |-O2|--limits 1 2 3
career_sim    |-O2|--builds 20 0
career_sim    |-O2|--builds 20 1
career_sim    |-O2|--builds 20 2
night_sim     |-O2 -I../Source/NickelRain|--limits 0 40 90000
night_sim     |-O2 -I../Source/NickelRain|--limits 1 40 90000
night_sim     |-O2 -I../Source/NickelRain|--limits 2 40 90000
hunt_sim      |-O2|--limits 20 3000
hunt_sim      |-O2|--turn
hunt_sim      |-O2|--thrown
hunt_sim      |-O2|--circle" # numbers of the balance: small changes of the rules move them by a few points, so they are not part of the usual run
Side() { # name of the job, command: runs it in the background as soon as a core is free
	while [ "$(jobs -rp | wc -l)" -ge "$Cores" ]; do wait -n 2>/dev/null || true; done
	{ local S=$SECONDS; if eval "$2" > "build/$1.txt" 2>&1; then echo ok; else echo "FAILED"; fi > "build/$1.end"; echo $((SECONDS - S)) >> "build/$1.end"; } &
}
Done() { sed -n 1p "build/$1.end" 2>/dev/null; }
Stale() { [ "$(cat "build/$1.how" 2>/dev/null)" = "$2" ] || return 0; [ ! -x "build/$1" ] || [ -n "$(find . $Core ../Source/NickelRain/Game -maxdepth 1 \( -name '*.h' -o -name "$1.cpp" -o -name run.sh \) -newer "build/$1" -print -quit)" ]; }
List=$(grep -- "$Only" <<< "$List"); [ -n "$List" ] || { echo "No test has \"$Only\" in its name."; exit 2; }; rm -f build/*.end; Bad=0
while IFS='|' read -r P F _; do P=${P// /}; if [ ! -f "$P.cpp" ]; then echo FAILED > "build/make_$P.end"; echo "Tests/$P.cpp is missing" > "build/make_$P.txt"; elif [ ! -e "build/make_$P.end" ]; then : > "build/make_$P.end"; if Stale "$P" "$F"; then Side "make_$P" "$CXX $Strict $F $P.cpp -o build/$P.new && mv build/$P.new build/$P && echo '$F' > build/$P.how"; else echo ok > "build/make_$P.end"; fi; fi; done <<< "$List"
wait; Built=$((SECONDS - Start))
while IFS='|' read -r P _ A; do P=${P// /}; [ "$(Done "make_$P")" = ok ] && Side "$P${A:+_${A// /_}}" "./build/$P $A"; done <<< "$List"
wait
for E in build/make_*.end; do B=$(basename "$E" .end); [ "$(Done "$B")" = ok ] || { Bad=1; echo "NOT BUILT  ${B#make_}"; grep -m 6 -E "error|missing" "build/$B.txt" | cut -c1-300; }; done
for E in $(ls build/*.end | grep -v "/make_"); do B=$(basename "$E" .end); printf '%-7s %3ss  %-22s %s\n' "$(Done "$B")" "$(sed -n 2p "$E")" "$B" "$( { grep -E "passed,.*failed" "build/$B.txt" || tail -n 1 "build/$B.txt"; } | tail -n 1 | cut -c1-120)"; [ "$(Done "$B")" = ok ] || { Bad=1; grep -m 8 -E "FAIL|OFF |WRONG|TOO LONG|DEAD|BROKEN|WALL|ERROR|runtime error" "build/$B.txt" | cut -c1-240 | sed 's/^/          /'; }; done
echo "built in ${Built}s, all done in $((SECONDS - Start))s"; exit $Bad
