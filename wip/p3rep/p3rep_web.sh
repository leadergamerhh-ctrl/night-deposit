cd /home/user/NickelRain; S=/tmp/claude-0/s/936695750120/scratchpad/p3rep; export LIMIT=1500
(SHOTS=$S/w2a bash Web/tests/phase2/run.sh feel input drive chase camera-room camera-city stuck solid controls seen gun busy whole-quiet > $S/w2a.txt 2>&1; echo "exit $?" >> $S/w2a.txt; SHOTS=$S/w3c bash Web/tests/phase3/run.sh drive street size doors closed > $S/w3c.txt 2>&1; echo "exit $?" >> $S/w3c.txt) &
(SHOTS=$S/w2b bash Web/tests/phase2/run.sh drawn-shop drawn-street drawn-alley drawn-corners drawn-doors drawn-chase drawn-truck drawn-seats drawn-parked whole-loud whole-walk whole-held play play-pad > $S/w2b.txt 2>&1; echo "exit $?" >> $S/w2b.txt) &
(SHOTS=$S/w3a bash Web/tests/phase3/run.sh junctions sweep walk home ground_eye foot > $S/w3a.txt 2>&1; echo "exit $?" >> $S/w3a.txt) &
(SHOTS=$S/w3b bash Web/tests/phase3/run.sh ground_sight > $S/w3b.txt 2>&1; echo "exit $?" >> $S/w3b.txt) &
wait; echo ALL WEB DONE; date -u +%T
