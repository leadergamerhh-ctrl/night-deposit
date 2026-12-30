import numpy as np, json, math
W='/tmp/claude-0/s/936695750120/scratchpad/p3t4foot'; L=np.load(W+'/lib.npz'); J=json.load(open(W+'/things.json')); TOP=3.4
out=[];names=[]
for i,t in enumerate(J['things']):
    P,K=L['P_'+t['n']],L['K_'+t['n']]; a=math.radians(t['yaw']); c,s=math.cos(a),math.sin(a); q=P*np.array([t['sx'],t['sy'],1],np.float32)
    if t.get('on'): pass
    v=np.stack([q[...,0]*c-q[...,1]*s+t['x'],q[...,0]*s+q[...,1]*c+t['y'],q[...,2]+t['z']],-1); k=v[...,2].min(1)<TOP; v=v[k]
    r=np.zeros((len(v),11),np.float32); r[:,:9]=v.reshape(-1,9); r[:,9]=i; r[:,10]=K[k]; out.append(r)
    names.append(f"{t['n']}|{t.get('shop') or '-'}|{t.get('move') or '-'}|{t['x']:.2f}|{t['y']:.2f}")
o=np.concatenate(out); o.tofile(W+'/town.bin'); open(W+'/names.txt','w').write('\n'.join(n.replace(' ','') for n in names)); open(W+'/mats.txt','w').write('\n'.join(J['mats'])); print(len(o),'triangles below',TOP)
print([ (t['shop'],t['n'],t['move'],t['on'],t['x'],t['y'],t['z']) for t in J['things'] if t.get('on')][:20])
print(J['mats'])
