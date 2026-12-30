cd /tmp/claude-0/s/936695750120/scratchpad/t4ue/play/walk; nice -n 10 timeout 1500 ../../hr/t1play ../../h/map4.txt walk > ../walk.txt 2>&1; echo "walk exit $?" >> ../done.txt
cd ../rescue; nice -n 10 timeout 1200 ../../hr/t1play ../../h/map4.txt rescue > ../rescue.txt 2>&1; echo "rescue exit $?" >> ../done.txt
cd ../jobs; OFF=1300 nice -n 10 timeout 4500 ../../hr/t1play ../../h/map4.txt jobs 0 15 3 ../rec > ../jobs.txt 2>&1; echo "jobs exit $?" >> ../done.txt
