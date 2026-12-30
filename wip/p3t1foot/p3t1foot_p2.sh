#!/bin/bash
cd /tmp/claude-0/s/936695750120/scratchpad/p3t1foot
export EXTRA=$PWD/shots/p3/web SHOTS=$PWD/shots/p2 TMPDIR=$PWD/tmp LIMIT=600; mkdir -p $SHOTS
nice -n 10 bash repo/Web/tests/phase2/run.sh stuck solid camera-room camera-city whole-walk drawn-street drawn-alley drawn-doors play-auto > p2.log 2>&1
