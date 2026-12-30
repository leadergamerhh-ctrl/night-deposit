cd /tmp/claude-0/s/936695750120/scratchpad/t4ue/hr/run_w; nice -n 10 timeout 1500 ../t1play /tmp/claude-0/s/936695750120/scratchpad/t4ue/h/map_main.txt walk > ../walk.txt 2>&1; echo "walk exit $?" >> ../nights_done
cd ../run_r; nice -n 10 timeout 1200 ../t1play /tmp/claude-0/s/936695750120/scratchpad/t4ue/h/map_main.txt rescue > ../rescue.txt 2>&1; echo "rescue exit $?" >> ../nights_done
