W=/tmp/claude-0/s/936695750120/scratchpad/p3t4foot; cd $W; export EYE=$W; cp b/keys b/keys_c
while ! grep -q ^done out/living.txt; do sleep 3; done
R() { local n=$1; shift; nice -n 10 timeout 1800 ./b/keys_c "$@" > out/$n.txt 2>&1; echo "exit $?" >> out/$n.txt; }
R home home; R loop loop 3; R push3 push3; R homecar homecar 100; R oob oob 300
for s in 11 12 13 14; do R carry$s carry $s; done
SEED=9101 R jobs_easy jobs 1 -1 0
for s in 41 42 43; do R throws$s throws $s 400; done
SEED=9301 R jobs_normal jobs 1 -1 1
for s in 51 52 53; do R wild$s wild $s 120; R lean$s lean $s 500; done
FPS=30 R wild30 wild 54 100; FPS=144 R wild144 wild 55 40; R out1 out 61 400; R push push; SEED=9501 R jobs_hard jobs 1 -1 2
echo done > out/c.done
