cd /home/user/NickelRain; date -u +%T
Art/bl district.py 2>&1 | tail -2
nice -n 5 Art/bl ../Web/export_district.py models SM_Bld_Hotel 2>&1 | tail -3; date -u +%T
(nice -n 5 Art/bl ../Web/export_district.py pack 2>&1 | tail -3; date -u +%T) &
(nice -n 5 Art/bl unreal/make_pieces.py SM_Bld_Hotel 2>&1 | tail -2; nice -n 5 Art/bl unreal/make_town.py city 2>&1 | tail -2; date -u +%T) &
wait; echo ART DONE
