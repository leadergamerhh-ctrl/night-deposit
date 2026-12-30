import numpy as np,sys
W='/tmp/claude-0/s/936695750120/scratchpad/p3t4foot'; T=np.fromfile(W+'/town.bin',np.float32).reshape(-1,11); N=open(W+'/names.txt').read().split('\n'); M=open(W+'/mats.txt').read().split('\n')
for a in sys.argv[1:]:
    x,y,r=map(float,a.split(',')); P=T[:,:9].reshape(-1,3,3); k=(P[...,0].max(1)>x-r)&(P[...,0].min(1)<x+r)&(P[...,1].max(1)>y-r)&(P[...,1].min(1)<y+r)&(P[...,2].max(1)>.05)
    q=T[k]; print('at',a,len(q))
    for key in sorted({(int(i),int(m)) for i,m in q[:,9:]}):
        s=q[(q[:,9]==key[0])&(q[:,10]==key[1])][:,:9].reshape(-1,3); print('  ',N[key[0]],M[key[1]],len(s)//3,'lo',s.min(0).round(2),'hi',s.max(0).round(2))
