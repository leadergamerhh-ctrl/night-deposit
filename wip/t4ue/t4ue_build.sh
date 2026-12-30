cd /tmp/claude-0/s/936695750120/scratchpad/t4ue
nice python3 h/export.py h/tmp_e h/map_main.txt > h/export.log 2>&1; echo "export $?"; wc -l h/map_main.txt; tail -3 h/export.log
cd hr; X="-include $PWD/pre.h" ; X="$X" nice python3 cc.py Game/NRFx Game/NRGame Game/NRHands Game/NRHandsClips Game/NRPeople Game/NRSaveFile Game/NRScreen Game/NRSound Game/NRTown Game/NRTownCars Game/NRTownGroup Game/NRTownRoom Game/NRTownShop Game/NRTownSky Trial/NRTrialStreet > build.log 2>&1; echo "cc $?"; grep -v " ok 0" build.log | head -20
