import numpy as np,sys
C='/home/user/NickelRain/Web/build/district/'
W={"Tenement": (13.0,22.3), "Hotel": (12.0,19), "VelvetHour": (14.0,18), "Cafe": (10.0,19), "Pawnshop": (9.0,15.5), }
def cast(T,O,D):
    hit=np.zeros(len(D),bool); a=T[:,0];u=T[:,1]-a;v=T[:,2]-a; s=O-a; q=np.cross(s,u); 
    for i in range(0,len(D),64):
        d=D[i:i+64][:,None]; p=np.cross(d,v[None]); det=(p*u).sum(2); inv=1/np.where(np.abs(det)<1e-12,1e-12,det); U=(p*s).sum(2)*inv; V=(d*q[None]).sum(2)*inv; t=((v*q).sum(1)[None])*inv
        hit[i:i+64]=((np.abs(det)>1e-12)&(U>=0)&(V>=0)&(U+V<=1)&(t>0)).any(1)
    return hit
rng=np.random.default_rng(1)
for k,(w,top) in W.items():
    r=[]
    for lod in range(3):
        T=np.load(C+f'SM_Bld_{k}.{lod}.npz')['P'].reshape(-1,3,3).astype(np.float64)
        for side in('front','back','left','right'):
            n=h=0; ex=[]
            for e in range(12):
                off=rng.uniform(8,34); al=rng.uniform(-30,30)
                O={'front':(al,-off,1.6+rng.uniform(0,4)),'back':(al,12+off,1.6+rng.uniform(0,4)),'left':(-w/2-off,6+al,3),'right':(w/2+off,6+al,3)}[side]; O=np.array(O)
                m=400; a=rng.uniform(.2,.98,m); z=rng.uniform(.3,top-.6,m)
                P={'front':np.stack([(a-.5)*(w-.6),0*a+.0,z],1),'back':np.stack([(a-.5)*(w-.6),0*a+12,z],1),'left':np.stack([0*a-w/2,a*12,z],1),'right':np.stack([0*a+w/2,a*12,z],1)}[side]
                H=cast(T,O,P-O); n+=m; h+=(~H).sum(); ex+=[tuple(P[i].round(1)) for i in np.flatnonzero(~H)[:1]]
            r.append(f'{side[0]}{100*h/n:.1f}')
        r.append('|')
    print(k,' '.join(r))
