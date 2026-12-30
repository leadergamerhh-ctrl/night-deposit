cd /tmp/claude-0/s/936695750120/scratchpad/p3t1foot
for a in "pockets" "carry 1 3" "bags 1.0" "grid 1.3" "wild 1 400 0" "wild 2 200 1" "wild 3 300 0 1"; do echo "### $a"; timeout 1500 ./p3t1foot_rules $a; echo "exit $?"; done > rules1.log 2>&1
