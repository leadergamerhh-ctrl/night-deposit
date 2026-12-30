W=/tmp/claude-0/s/936695750120/scratchpad/p3t4foot; cd $W/repo; mkdir -p $W/ue; export TMPDIR=$W/tmp; mkdir -p $TMPDIR
I="-ISource/NickelRain -ISource/NickelRain/Core -ISource/NickelRain/Tests/plain -IWeb -ITests"; B="nice -n 10 g++ -std=c++20 -O2 -w $I"
run() { local n=$1; shift; timeout 900 nice -n 10 "$@" > $W/ue/$n.txt 2>&1; echo "$n exit $? : $(grep -E 'passed|OK|FAILED|PASS|FAIL' $W/ue/$n.txt | tail -1 | cut -c1-200)"; }
$B -DNR_TRIAL_CHECK Source/NickelRain/Tests/trial_check.cpp -o $W/ue/trial && run trial $W/ue/trial
$B -DNR_GAME_CHECK Source/NickelRain/Tests/game_check.cpp -o $W/ue/game && run game $W/ue/game
$B -DNR_TOWN_CHECK Source/NickelRain/Game/NRTownCheck.cpp -o $W/ue/town && run town $W/ue/town
$B -DNR_PEOPLE_CHECK Source/NickelRain/Game/NRPeopleCheck.cpp -o $W/ue/people && run people $W/ue/people
$B -DNR_FX_CHECK Source/NickelRain/Game/NRFxCheck.cpp -o $W/ue/fx && run fx $W/ue/fx
$B -DNR_SOUND_CHECK Source/NickelRain/Game/NRSoundCheck.cpp -o $W/ue/sound && run sound $W/ue/sound
$B $(pkg-config --cflags freetype2) -DNR_SCREEN_CHECK Source/NickelRain/Game/NRScreenCheck.cpp -lfreetype -o $W/ue/screen && run screen $W/ue/screen
$B -DNR_HANDS_CHECK Source/NickelRain/Game/NRHandsCheck.cpp Source/NickelRain/Game/NRHandsClips.cpp -o $W/ue/hands && run hands $W/ue/hands
run doors python3 Tools/check_doors.py; run closed python3 Tools/check_closed.py; run street python3 Tools/check_street.py; run town_py python3 Content/Python/nr_town_check.py; run game_py python3 Tools/check_game.py
echo UE DONE; date -u +%T
