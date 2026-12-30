cd /tmp/claude-0/s/936695750120/scratchpad/p3t4foot; while ! grep -q ^exit out/scene.txt; do sleep 2; done
EV=1.3 FOV=78 W=1024 H=576 SPP=8 TH=3 nice -n 3 timeout 5400 repo/Art/bl $PWD/p3t4foot_shoot.py $PWD/pic $(cut -d" " -f3- out/views.txt) >> out/shoot.txt 2>&1; echo "exit $?" >> out/shoot.txt
