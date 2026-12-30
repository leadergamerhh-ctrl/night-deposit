cd /tmp/claude-0/s/936695750120/scratchpad/p3t4foot; export EYE=$PWD
SEED=7001 nice -n 10 timeout 3600 ./b/keys_jobs jobs 2 -1 0 > out/jobs_easy.txt 2>&1; echo "exit $?" >> out/jobs_easy.txt
SEED=8001 nice -n 10 timeout 3600 ./b/keys_jobs jobs 1 -1 1 > out/jobs_normal.txt 2>&1; echo "exit $?" >> out/jobs_normal.txt
