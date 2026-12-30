import numpy as np, json, struct, sys, math
F='/tmp/claude-0/s/936695750120/scratchpad/p3t4foot/'; L=np.load(F+'lib.npz'); T=json.load(open(F+'things.json'))['things']
names=sorted({t['n'] for t in T}); ix={n:i for i,n in enumerate(names)}
with open(sys.argv[1],'wb') as f:
    f.write(struct.pack('i',len(names)))
    for n in names:
        P=L['P_'+n].astype(np.float32).reshape(-1); f.write(n.encode()[:47].ljust(48,b'\0')); f.write(struct.pack('i',len(P))); f.write(P.tobytes())
    f.write(struct.pack('i',len(T)))
    for t in T: f.write(struct.pack('i6f',ix[t['n']],t['x'],t['y'],t['z'],math.radians(t['yaw']),t['sx'],t['sy']))
print(len(names),len(T))
