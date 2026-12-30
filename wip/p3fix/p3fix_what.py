import numpy as np,sys
C='/home/user/NickelRain/Web/build/district/'
def hits(k,l,O,Q):
    d=np.load(C+f'SM_Bld_{k}.{l}.npz'); T=d['P'].reshape(-1,3,3).astype(float); m=[str(x) for x in d['mats']]; O=np.array(O); D=np.array(Q)-O; a=T[:,0];u=T[:,1]-a;v=T[:,2]-a;p=np.cross(D,v);det=(p*u).sum(1);det[abs(det)<1e-12]=1e-12;s=O-a;U=(p*s).sum(1)/det;q=np.cross(s,u);V=(q@D)/det;t=(v*q).sum(1)/det;h=(U>=0)&(V>=0)&(U+V<=1)&(t>0); print(k,l,[(round(t[i],3),m[d['M'][i*3]],T[i].min(0).round(2).tolist(),T[i].max(0).round(2).tolist()) for i in sorted(np.flatnonzero(h),key=lambda i:t[i])[:5]])
for l in(0,1,2): hits('Tenement',l,(-.8,-8.6,5.3),(.1,0,1.4))
