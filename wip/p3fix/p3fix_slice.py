import numpy as np,sys,re
def load(p='/tmp/claude-0/s/936695750120/scratchpad/p3fix/world.bin'):
    f=open(p,'rb');n,k=np.frombuffer(f.read(8),'<i4');M=[]
    for _ in range(n):
        nm=f.read(48).split(b'\0')[0].decode()
        for l in range(3):
            c=np.frombuffer(f.read(4),'<i4')[0];t=np.frombuffer(f.read(36*c),'<f4').reshape(-1,3,3);f.read(4*c)
            if l==0:L=t
        M.append((nm,L))
    I=[(*np.frombuffer(f.read(8),'<i4'),*np.frombuffer(f.read(24),'<f4')) for _ in range(k)]
    return M,I
def pts(t,d=.02,cap=200):
    o=[]
    for a,b,c in t:
        n=min(cap,max(1,int(max(np.linalg.norm(b-a),np.linalg.norm(c-a),np.linalg.norm(c-b))/d)))
        i,j=np.meshgrid(np.arange(n+1),np.arange(n+1));q=i+j<=n;i=i[q]/n;j=j[q]/n
        o.append(a+np.outer(i,b-a)+np.outer(j,c-a))
    return np.concatenate(o) if o else np.zeros((0,3))
if __name__=='__main__':
    name,x0,x1,y0,y1=sys.argv[1],*map(float,sys.argv[2:6]); zs=[(.05,.35),(.35,.8),(.8,1.2),(1.2,1.7),(1.7,2.2)]
    M,_=load(); t=dict(M)[name]; q=(t[...,0].max(1)>x0)&(t[...,0].min(1)<x1)&(t[...,1].max(1)>y0)&(t[...,1].min(1)<y1)&(t[...,2].min(1)<2.3); p=pts(t[q]); p=p[(p[:,0]>x0)&(p[:,0]<x1)&(p[:,1]>y0)&(p[:,1]<y1)]
    s=float(sys.argv[6]) if len(sys.argv)>6 else .1; base=float(sys.argv[7]) if len(sys.argv)>7 else 0
    for a,b in zs:
        r=p[(p[:,2]>a+base)&(p[:,2]<b+base)]; print('z',a,b,'n',len(r)); 
        W,H=int(round((x1-x0)/s)),int(round((y1-y0)/s)); g=np.zeros((H,W),bool)
        if len(r): g[np.clip(((r[:,1]-y0)/s).astype(int),0,H-1),np.clip(((r[:,0]-x0)/s).astype(int),0,W-1)]=1
        for j in range(H-1,-1,-1): print('%6.2f '%(y0+(j+.5)*s)+''.join('#' if v else '.' for v in g[j]))
