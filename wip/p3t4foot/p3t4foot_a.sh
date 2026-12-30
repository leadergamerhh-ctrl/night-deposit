W=/tmp/claude-0/s/936695750120/scratchpad/p3t4foot; cd $W
for s in 1 2 3 4; do TR=1 nice -n 10 timeout 1200 ./b/keys_l living $s 25; done > out/living.txt 2>&1
