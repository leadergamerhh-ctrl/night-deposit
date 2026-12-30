# every triangle of the Unreal models (the FBX files that go into Unreal), placed as nr_plan places them
import sys,os,json,math,numpy as np
sys.dont_write_bytecode=True
R='/tmp/claude-0/s/936695750120/scratchpad/p3t4foot/repo'; W='/tmp/claude-0/s/936695750120/scratchpad/p3t4foot'; sys.path[:0]=[R+'/Content/Python']
import bpy, nr_plan as p
M=p.made()['meshes'] if 0 else p.made(); d=p.load(); T=p.town(d,M['meshes'])+p.signs(d,M)
sh=[]
for e in p.shop(): 
    if e['n'] in M['meshes']: sh.append(dict(n=e['n'],x=e['x'],y=e['y'],z=e['z'],yaw=e['yaw'],sx=1,sy=1,shop=e['id'],move=e['move'],on=e['on']))
    else: print('no model for shop piece',e['id'],e['n'])
T+=sh; names=sorted({t['n'] for t in T}); mats=[]; lib={}; bad=0
for n in names:
    m=M['meshes'][n]; bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=f"{R}/{m['folder']}/{n}.fbx"); P=[];K=[]
    for o in bpy.context.scene.objects:
        if o.type!='MESH': continue
        me=o.data; me.calc_loop_triangles(); v=np.empty(len(me.vertices)*3,np.float32); me.vertices.foreach_get('co',v); v=v.reshape(-1,3); A=np.array(o.matrix_world,np.float32); v=v@A[:3,:3].T+A[:3,3]
        t=np.empty(len(me.loop_triangles)*3,np.int32); me.loop_triangles.foreach_get('vertices',t); k=np.empty(len(me.loop_triangles),np.int32); me.loop_triangles.foreach_get('material_index',k)
        s=[]
        for q in o.material_slots:
            nm=(q.material.name if q.material else '-').split('.')[0]
            if nm not in mats: mats.append(nm)
            s.append(mats.index(nm))
        P.append(v[t].reshape(-1,3,3)); K.append(np.array(s or [0])[np.minimum(k,max(0,len(s)-1))])
    P=np.concatenate(P);K=np.concatenate(K); lo,hi=P.min((0,1)),P.max((0,1)); e=max(abs(lo-np.array(m['lo'])).max(),abs(hi-np.array(m['hi'])).max())
    if e>.02: bad+=1; print('SIZE differs from manifest',n,lo,hi,m['lo'],m['hi'])
    lib[n]=(P,K)
print(len(names),'models',sum(len(v[0]) for v in lib.values()),'triangles, size wrong',bad)
np.savez(W+'/lib.npz',**{'P_'+n:v[0] for n,v in lib.items()},**{'K_'+n:v[1] for n,v in lib.items()}); json.dump(dict(mats=mats,things=T),open(W+'/things.json','w'))
