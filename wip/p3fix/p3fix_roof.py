import numpy as np
C='/home/user/NickelRain/Web/build/district/'
T={"Tenement": 22.3, "Hotel": 24.8, "VelvetHour": 18.0, "Cafe": 19.1, "Pawnshop": 15.7, "Garage": 6.4, "Bank": 18.0, "Ferry": 10.0, "Power": 16.0, "Radio": 16.0, "Pier": 9.0,'Hideout':6.4}
W={"Tenement": 13.0, "Hotel": 12.0, "VelvetHour": 14.0, "Cafe": 10.0, "Pawnshop": 9.0, "Garage": 14.0, "Bank": 19.0, "Ferry": 18.0, "Power": 26.0, "Radio": 14.0, "Pier": 20.0,'Hideout':14}
for k in T:
    t=np.load(C+f'SM_Bld_{k}.0.npz')['P'].reshape(-1,3,3); w=W[k]/2; out=[]
    def top(x0,x1,y0,y1):
        H=np.zeros((int((x1-x0)/.25)+1,int((y1-y0)/.25)+1))
        for q in t:
            if q[:,0].max()<x0 or q[:,0].min()>x1 or q[:,1].max()<y0 or q[:,1].min()>y1 or q[:,2].max()<3: continue
            n=int(np.ptp(q,axis=0).max()/.12)+2; u,v=np.meshgrid(np.linspace(0,1,n),np.linspace(0,1,n)); m=u+v<=1.0001; p=q[0]+u[m][:,None]*(q[1]-q[0])+v[m][:,None]*(q[2]-q[0])
            p=p[(p[:,0]>=x0)&(p[:,0]<=x1)&(p[:,1]>=y0)&(p[:,1]<=y1)]; np.maximum.at(H,(((p[:,0]-x0)/.25).astype(int),((p[:,1]-y0)/.25).astype(int)),p[:,2])
        return H
    H=top(-w+.3,w-.3,.3,11.7); r=lambda a:np.round(np.percentile(a,[0,5,50,100]),1)
    print(k,T[k],'front',r(H[:,:3].max(1)),'back',r(H[:,-4:].max(1)),'left',r(H[:3].max(0)),'right',r(H[-3:].max(0)))
