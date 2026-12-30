#!/bin/bash
# build.sh [3]: all real parts with everything open, then the play
cd "$(dirname "$0")"; P=$1; export X="-include $PWD/prelude.h -Wno-everything"
F="Game/NRFx Game/NRGame Game/NRHands Game/NRHandsClips Game/NRPeople Game/NRSaveFile Game/NRScreen Game/NRSound Game/NRTown Game/NRTownCars Game/NRTownGroup Game/NRTownRoom Game/NRTownShop Game/NRTownSky Trial/NRTrialStreet ${ALSO}"
python3 cc.py $P ${ONLY:-$F} || exit 1
