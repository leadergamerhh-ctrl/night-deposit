import re,sys
sys.argv=['x'];exec(open('p3t1foot_near.py').read().split("for a in sys.argv")[0])
import numpy as np
cell=.05;out={}
for m,kind,px,py,pz,r,sx,sy in I:
    nm,t=M[m]
    if re.search('Street|Junction|Intersect|Alley_|Yards|Pigeon|AlleyCat',nm) or kind==1: continue
    c,s=np.cos(r),np.sin(r);X=t[...,0]*sx;Y=t[...,1]*sy;w=np.stack([X*c-Y*s+px,X*s+Y*c+py,t[...,2]+pz],-1)
    q=(w[...,2].min(1)<2.2)&(w[...,2].max(1)>.3)&(w[...,0].max(1)<120)&(w[...,0].min(1)>-107);
    if not q.any():continue
    # exact slices: sample 4 cm
    t2=w[q]
    for a,b,c_ in t2:
        n=min(400,max(1,int(max(np.linalg.norm(b-a),np.linalg.norm(c_-a),np.linalg.norm(c_-b))/.05)))
        if n>150: n=150
        i,j=np.meshgrid(np.arange(n+1),np.arange(n+1));k_=i+j<=n;i=i[k_]/n;j=j[k_]/n
        p=a+np.outer(i,b-a)+np.outer(j,c_-a);p=p[(p[:,2]>.3)&(p[:,2]<2.2)]
        if len(p):
            for key in map(tuple,np.unique(np.round(p/[.05,.05,.1]).astype(int),axis=0)): out[key]=nm
with open('pts.txt','w') as g:
    for (a,b,c),nm in out.items(): g.write(f'{a*.05:.2f} {b*.05:.2f} {c*.1:.1f} {nm}\n')
print(len(out))
