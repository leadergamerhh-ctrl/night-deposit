cd /tmp/claude-0/s/936695750120/scratchpad/p3t4car; N="nice -n 10 timeout 1500"
$N b/car_eyecheck town.bin o/eye_lk.bin > o/cam_eye_lk.txt; $N b/car_eyecheck town.bin o/eye_lp.bin > o/cam_eye_lp.txt
$N b/mon monkey 8 9100 10 > o/monkey.txt 2>&1
$N b/mon crew 4 9200 > o/crew.txt 2>&1
$N b/mon bags 4 9300 > o/bags.txt 2>&1
for a in "60 0 0 0 60001" "60 1 1 1 61001" "60 2 1 0 62001" "60 1 1 0 63001"; do echo "== $a"; $N repo/Tests/build/drive_sim $a | tail -3 | cut -c1-240; done > o/ds.txt 2>&1
echo done > o/q3.done
