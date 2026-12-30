cd /tmp/claude-0/s/936695750120/scratchpad/p3t4foot
for s in 2 3 4; do EYE=$PWD nice -n 10 timeout 1500 ./b/keys_w wild $s 120 > wild$s.txt 2>&1; echo "exit $?" >> wild$s.txt; done
