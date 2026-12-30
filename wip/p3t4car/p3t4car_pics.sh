#!/bin/bash
cd /tmp/claude-0/s/936695750120/scratchpad/p3t4car
A=$(python3 - <<'P'
import math
D={}
for f in('o/al2.txt','o/eyes.txt'):
    for l in open(f):
        if ' eye ' in l: D.setdefault(l.split()[0],l.split())
o=[]
for w in "canal_05 canal_09 canal_16 canal_18 court_04 court_07 court_18 union_02 union_04 union_10 union_14 alley_01 alley_05 alley_11 east_05 east_10 east_12 east_21 south_03 south_08 south_12".split():
    if w not in D: continue
    q=D[w]; x,y,z,yaw,p=map(float,q[6:11]); o.append(f"{w}:{x:.2f},{y:.2f},{z:.2f}:{x-math.sin(yaw)*10:.2f},{y+math.cos(yaw)*10:.2f},{z+math.tan(p)*10:.2f}")
print(*o)
P
)
SPP=10 W=960 H=540 TH=2 FOV=62 EV=0.9 nice -n 10 timeout 3400 ../bl/bin/python p3t4car_shoot.py pic $A > o/pics.txt 2>&1; echo done >> o/pics.txt
