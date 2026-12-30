cd /tmp/claude-0/s/936695750120/scratchpad/p3t4car
nice -n 10 timeout 900 b/car_whole keys evening 2 6101 1 o/eye_ek.bin > o/eve_k.txt 2>&1 &
nice -n 10 timeout 900 b/car_whole pad evening 2 6201 1 o/eye_ep.bin > o/eve_p.txt 2>&1; wait
FPS=25 nice -n 10 timeout 900 b/car_whole keys evening 1 6301 0 > o/eve_k25.txt 2>&1 &
FPS=144 nice -n 10 timeout 900 b/car_whole pad evening 1 6401 0 > o/eve_p144.txt 2>&1; wait; echo done > o/eve.done
