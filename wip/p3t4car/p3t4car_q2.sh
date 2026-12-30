cd /tmp/claude-0/s/936695750120/scratchpad/p3t4car; N="nice -n 10 timeout 1500"
$N b/jam 30 1300 0 > o/jam3.txt; $N b/jam 30 1400 0 > o/jam4.txt
$N b/car_uecam_c town.bin fronts sedan 6 > o/cam_fronts_sedan.txt 2>&1
$N b/car_uecam_c town.bin fronts truck 5 > o/cam_fronts_truck.txt 2>&1
$N b/car_uecam_c town.bin streets sedan 13 > o/cam_streets_sedan.txt 2>&1
echo done > o/q2.done
