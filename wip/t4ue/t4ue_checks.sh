#!/bin/bash
# outside tester, Unreal part: builds and runs every check that works without the engine
R=/tmp/claude-0/s/936695750120/scratchpad/t4ue/repo; B=/tmp/claude-0/s/936695750120/scratchpad/t4ue/bin; L=/tmp/claude-0/s/936695750120/scratchpad/t4ue/log; cd $R
W="-std=c++20 -O2 -Wall -Wextra -Wshadow -Wno-misleading-indentation"; I="-ISource/NickelRain -ISource/NickelRain/Core -ISource/NickelRain/Tests/plain -IWeb -ITests"
b(){ n=$1; shift; echo "== build $n"; nice -n 10 g++ "$@" -o $B/$n 2>&1 | tail -15; }
r(){ n=$1; shift; s=$SECONDS; nice -n 10 timeout 1200 "$@" > $L/$n.log 2>&1; echo "$n exit $? $((SECONDS-s))s"; tail -3 $L/$n.log | cut -c1-500; }
r ways python3 Tools/check_ways.py; r doors python3 Tools/check_doors.py; r closed python3 Tools/check_closed.py; r street python3 Tools/check_street.py; r town_py python3 Content/Python/nr_town_check.py; r game_py python3 Tools/check_game.py
b town -std=c++20 -O2 -w -DNR_TOWN_CHECK $I Source/NickelRain/Game/NRTownCheck.cpp; r town $B/town
b trial $W -DNR_TRIAL_CHECK $I Source/NickelRain/Tests/trial_check.cpp; r trial $B/trial
b game $W -DNR_GAME_CHECK $I Source/NickelRain/Tests/game_check.cpp; r game $B/game
b fx $W -DNR_FX_CHECK $I Source/NickelRain/Game/NRFxCheck.cpp; r fx $B/fx
b hands $W -DNR_HANDS_CHECK $I Source/NickelRain/Game/NRHandsCheck.cpp Source/NickelRain/Game/NRHandsClips.cpp; r hands $B/hands
b people $W -DNR_PEOPLE_CHECK $I Source/NickelRain/Game/NRPeopleCheck.cpp; r people $B/people
b screen -std=c++20 -O2 -w -DNR_SCREEN_CHECK $I $(pkg-config --cflags freetype2) Source/NickelRain/Game/NRScreenCheck.cpp -lfreetype; r screen $B/screen
b sound $W -DNR_SOUND_CHECK $I Source/NickelRain/Game/NRSoundCheck.cpp; r sound $B/sound
r solid python3 Tools/check_solid.py; echo ALL DONE
