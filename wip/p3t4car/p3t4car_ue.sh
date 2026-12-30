S=/tmp/claude-0/s/936695750120/scratchpad/p3t4car; cd $S/repo; mkdir -p $S/ue; I="-ISource/NickelRain -ISource/NickelRain/Core -ISource/NickelRain/Tests/plain -IWeb -ITests"; B="nice -n 8 g++ -std=c++20 -O2 -w $I"
run() { local n=$1; shift; nice -n 8 timeout 900 "$@" > $S/ue/$n.txt 2>&1; echo "$n exit $? : $(grep -E 'passed|OK|FAILED|failed' $S/ue/$n.txt | tail -1 | cut -c1-200)"; }
$B -DNR_TRIAL_CHECK Source/NickelRain/Tests/trial_check.cpp -o $S/ue/trial && run trial $S/ue/trial
$B -DNR_GAME_CHECK Source/NickelRain/Tests/game_check.cpp -o $S/ue/game && run game $S/ue/game
$B -DNR_TOWN_CHECK Source/NickelRain/Game/NRTownCheck.cpp -o $S/ue/town && run town $S/ue/town
$B -DNR_PEOPLE_CHECK Source/NickelRain/Game/NRPeopleCheck.cpp -o $S/ue/people && run people $S/ue/people
$B -DNR_FX_CHECK Source/NickelRain/Game/NRFxCheck.cpp -o $S/ue/fx && run fx $S/ue/fx
$B -DNR_SOUND_CHECK Source/NickelRain/Game/NRSoundCheck.cpp -o $S/ue/sound && run sound $S/ue/sound
$B $(pkg-config --cflags freetype2) -DNR_SCREEN_CHECK Source/NickelRain/Game/NRScreenCheck.cpp -lfreetype -o $S/ue/screen && run screen $S/ue/screen
$B -DNR_HANDS_CHECK Source/NickelRain/Game/NRHandsCheck.cpp Source/NickelRain/Game/NRHandsClips.cpp -o $S/ue/hands && run hands $S/ue/hands
P=/tmp/claude-0/s/936695750120/scratchpad/bl/bin/python
run doors python3 Tools/check_doors.py; run closed python3 Tools/check_closed.py; run street python3 Tools/check_street.py; run town_py python3 Content/Python/nr_town_check.py; run game_py python3 Tools/check_game.py
echo UE DONE; date -u +%T
run solid python3 Tools/check_solid.py
run ways python3 Tools/check_ways.py; echo ALLDONE
