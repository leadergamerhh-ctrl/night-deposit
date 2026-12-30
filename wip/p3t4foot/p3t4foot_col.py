import numpy as np
W='/tmp/claude-0/s/936695750120/scratchpad/p3t4foot'; T=np.fromfile(W+'/town.bin',np.float32).reshape(-1,11); N=open(W+'/names.txt').read().split('\n'); M=open(W+'/mats.txt').read().split('\n')
P=T[:,:9].reshape(-1,3,3)
for x in np.arange(-91.2,-90,.05):
    y=27.1; a,b,c=P[:,0,:2],P[:,1,:2],P[:,2,:2]; k=(P[...,0].min(1)<=x)&(P[...,0].max(1)>=x)&(P[...,1].min(1)<=y)&(P[...,1].max(1)>=y); o=[]
    for i in np.where(k)[0]:
        A,B,C=P[i]; d=(B[1]-C[1])*(A[0]-C[0])+(C[0]-B[0])*(A[1]-C[1])
        if abs(d)<1e-9: continue
        u=((B[1]-C[1])*(x-C[0])+(C[0]-B[0])*(y-C[1]))/d; v=((C[1]-A[1])*(x-C[0])+(A[0]-C[0])*(y-C[1]))/d
        if min(u,v,1-u-v)<-1e-6: continue
        z=u*A[2]+v*B[2]+(1-u-v)*C[2]
        if z<.5: o.append((round(float(z),3),M[int(T[i,10])]))
    print(round(float(x),2),sorted(set(o),reverse=True)[:4])
