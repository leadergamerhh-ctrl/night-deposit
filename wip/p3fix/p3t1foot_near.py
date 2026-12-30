import numpy as np,struct,sys,re
f=open('world.bin','rb');n,k=np.frombuffer(f.read(8),'<i4');M=[]
for _ in range(n):
    nm=f.read(48).split(b'\0')[0].decode();L=None
    for l in range(3):
        c=np.frombuffer(f.read(4),'<i4')[0];t=np.frombuffer(f.read(36*c),'<f4').reshape(-1,3,3);f.read(4*c)
        if l==0:L=t
    M.append((nm,L))
I=[]
for _ in range(k):
    a=np.frombuffer(f.read(8),'<i4');v=np.frombuffer(f.read(24),'<f4');I.append((a[0],a[1],*v))
def sample(t):  # points on triangles, about 5 cm
    out=[]
    for a,b,c in t:
        m=max(np.linalg.norm(b-a),np.linalg.norm(c-a),np.linalg.norm(c-b));n=min(60,max(1,int(m/.05)))
        i,j=np.meshgrid(np.arange(n+1),np.arange(n+1));q=i+j<=n;i=i[q]/n;j=j[q]/n
        out.append(a+np.outer(i,b-a)+np.outer(j,c-a))
    return np.concatenate(out) if out else np.zeros((0,3))
for a in sys.argv[1:]:
    x,y=map(float,a.split(','));print('==',x,y)
    for m,kind,px,py,pz,r,sx,sy in I:
        nm,t=M[m]
        if re.search('Street|Junction|Intersect|Alley_|Yards',nm):continue
        c,s=np.cos(r),np.sin(r);X=t[...,0]*sx;Y=t[...,1]*sy;w=np.stack([X*c-Y*s+px,X*s+Y*c+py,t[...,2]+pz],-1)
        lo=w.min(1);hi=w.max(1);q=(lo[:,0]<x+.3)&(hi[:,0]>x-.3)&(lo[:,1]<y+.3)&(hi[:,1]>y-.3)&(lo[:,2]<1.7)&(hi[:,2]>.08)
        if not q.any():continue
        p=sample(w[q]);p=p[(p[:,2]>.08)&(p[:,2]<1.7)];d=np.hypot(p[:,0]-x,p[:,1]-y);p=p[d<.27];d=d[d<.27]
        if len(d):
            h=np.histogram(p[:,2],bins=np.arange(0,1.8,.2))[0];print(f'  {nm}: nearest {d.min():.2f} m, heights {p[:,2].min():.2f}..{p[:,2].max():.2f}, by 0.2 m',h, 'box x %.2f..%.2f y %.2f..%.2f'%(p[:,0].min(),p[:,0].max(),p[:,1].min(),p[:,1].max()))
