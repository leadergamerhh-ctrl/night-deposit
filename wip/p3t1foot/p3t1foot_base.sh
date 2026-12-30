#!/bin/bash
# foot tester, phase 3 round 1: the builders' own suite in a copy
cd /tmp/claude-0/s/936695750120/scratchpad/p3t1foot
export SHOTS=$PWD/shots/p3 TMPDIR=$PWD/tmp; mkdir -p "$SHOTS" "$TMPDIR"
BUILD=1 nice -n 10 bash repo/Web/tests/phase3/run.sh space jobs walk home junctions foot street ground_eye ground_sight sweep > base.log 2>&1
