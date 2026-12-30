cd /tmp/claude-0/s/936695750120/scratchpad/p3t4foot; nice -n 5 timeout 1200 repo/Art/bl $PWD/p3t4foot_scene.py x > scene.txt 2>&1; echo "exit $?" >> scene.txt
W=640 H=360 SPP=12 nice -n 5 timeout 900 repo/Art/bl $PWD/p3t4foot_shoot.py $PWD/pic0 a:-34,-18.4,1.62:10,-9,4.5 b:-40,-10.1,1.62:0,-9,3 > shoot0.txt 2>&1; echo "exit $?" >> shoot0.txt
