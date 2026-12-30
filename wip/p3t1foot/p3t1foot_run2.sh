cd /tmp/claude-0/s/936695750120/scratchpad/p3t1foot/full
while pgrep -f p3t1foot_run1.sh >/dev/null; do sleep 3; done
B=../bin; G=Source/NickelRain/Game; T=Source/NickelRain/Tests; I="-ISource/NickelRain -ISource/NickelRain/Core -ISource/NickelRain/Tests/plain -IWeb -ITests"; W="-std=c++20 -O2 -w"
g++ $W -DNR_GAME_CHECK $I $T/game_check.cpp -o $B/game; g++ $W -DNR_TRIAL_CHECK $I $T/trial_check.cpp -o $B/trial; g++ $W -DNR_TOWN_CHECK $I $G/NRTownCheck.cpp -o $B/town; g++ $W -DNR_PEOPLE_CHECK $I $G/NRPeopleCheck.cpp -o $B/people; g++ $W -DNR_FX_CHECK $I $G/NRFxCheck.cpp -o $B/fx
for a in "$B/game" "$B/trial" "$B/town" "$B/people" "$B/fx" "python3 Content/Python/nr_town_check.py" "python3 Tools/check_game.py" "python3 Tools/check_street.py"; do echo "### $a"; timeout 900 $a > ../bin/last.txt 2>&1; c=$?; grep -E "FAIL|WRONG|passed|failed|OK|ok:|Error" ../bin/last.txt | grep -v "^PASS" | tail -12 | cut -c1-300; tail -2 ../bin/last.txt | cut -c1-300; echo "exit $c"; done
