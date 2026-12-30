import sys,json,numpy as np
sys.dont_write_bytecode=True; R='/tmp/claude-0/s/936695750120/scratchpad/p3t4foot/repo'; sys.path[:0]=[R+'/Tools',R+'/Content/Python']
import check_solid as s, nr_plan as p
M=p.made()['meshes']; out=[]
P=[("SM_Sedan_Body",1.62,-1.62,.805,.805,.35,"SM_Wheel_Sedan","SM_Wheel_Sedan"),("SM_Sedan_Maroon",0,0,0,0,0,0,0),("SM_Taxi_Body",1.62,-1.62,.805,.805,.35,"SM_Wheel_Sedan","SM_Wheel_Sedan"),("SM_PoliceCar_Body",1.62,-1.62,.805,.805,.35,"SM_Wheel_Sedan","SM_Wheel_Sedan"),("SM_DeliveryTruck_Body",1.80,-1.72,.80,.88,.40,"SM_Wheel_Truck","SM_Wheel_TruckDual")]
T=lambda n:s.triangles(f"{R}/{M[n]['folder']}/{n}.fbx")
for i,(b,fx,bx,fy,by,h,w1,w2) in enumerate(P):
    L=[T(b)]
    if w1:
        for x,y,w in ((fx,fy,w1),(fx,-fy,w1),(bx,by,w2),(bx,-by,w2)):
            q=T(w).copy()
            if y<0: q[...,0]*=-1;q[...,1]*=-1
            L.append(q+np.array([x,y,h],np.float32))
    V=np.concatenate(L); r=np.zeros((len(V),10),np.float32); r[:,:9]=V.reshape(-1,9); r[:,9]=i; out.append(r); print(b,len(V),V.min((0,1)).round(2),V.max((0,1)).round(2))
np.concatenate(out).tofile(W:=R[:-4]+'cars.bin')
