W=/tmp/claude-0/s/936695750120/scratchpad/p3t4foot; cd $W/repo; export TMPDIR=$W/tmp
I="-ISource/NickelRain -ISource/NickelRain/Core -ISource/NickelRain/Tests/plain -IWeb -ITests"; B="nice -n 10 g++ -std=c++20 -O2 -w $I"
run() { local n=$1; shift; timeout 1500 nice -n 10 "$@" > $W/ue/$n.txt 2>&1; echo "$n exit $? : $(grep -E 'passed|OK|FAILED|PASS|FAIL' $W/ue/$n.txt | tail -1 | cut -c1-200)"; }
$B -DNR_GAME_CHECK Source/NickelRain/Tests/game_check.cpp -o $W/ue/game && run game $W/ue/game
for p in check_solid check_ways check_doors check_closed check_game; do run $p python3 Tools/$p.py; done; run town_py python3 Content/Python/nr_town_check.py
$B -DNR_TRIAL_CHECK Source/NickelRain/Tests/trial_check.cpp -o $W/ue/trial && run trial $W/ue/trial
$B -DNR_TOWN_CHECK Source/NickelRain/Game/NRTownCheck.cpp -o $W/ue/town && run town $W/ue/town
$B -DNR_PEOPLE_CHECK Source/NickelRain/Game/NRPeopleCheck.cpp -o $W/ue/people && run people $W/ue/people
echo UE DONE
