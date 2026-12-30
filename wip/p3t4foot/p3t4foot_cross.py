import bpy,numpy as np,collections
R='/tmp/claude-0/s/936695750120/scratchpad/p3t4foot/repo'; W=R[:-5]
bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=R+'/Art/unreal/SM_Sedan_Body.fbx'); P=[];K=[]
for o in bpy.context.scene.objects:
    if o.type!='MESH': continue
    me=o.data; me.calc_loop_triangles(); A=np.array(o.matrix_world); v=np.array([v.co for v in me.vertices]); v=v@A[:3,:3].T+A[:3,3]; t=np.array([t.vertices for t in me.loop_triangles]); P.append(v[t]); K+= [o.material_slots[t.material_index].material.name for t in me.loop_triangles]
P=np.concatenate(P);K=np.array(K); print(P.shape,set(K))
rows=[l.split() for l in open(W+'/out/paths.txt')]; G=collections.OrderedDict()
for r in rows: G.setdefault((r[1],r[2],r[3]),[]).append(tuple(map(float,r[4:])))
res=collections.Counter(); ex={}
for key,L in G.items():
    hits=collections.Counter()
    for a,b in zip(L,L[1:]):
        a,b=np.array(a),np.array(b); d=b-a
        if np.linalg.norm(d)<1e-5: continue
        e1,e2,s=P[:,1]-P[:,0],P[:,2]-P[:,0],a-P[:,0]; h=np.cross(d,e2); k=(e1*h).sum(1); ok=abs(k)>1e-12; k=np.where(ok,k,1); u=(s*h).sum(1)/k; q=np.cross(s,e1); v=(q@d)/k; t=(e2*q).sum(1)/k; m=ok&(u>=0)&(v>=0)&(u+v<=1)&(t>=0)&(t<1)
        for i in np.where(m)[0]: hits[K[i]]+=1; ex.setdefault((key[1],key[2],K[i]),(a+d*t[i]).round(2))
    s=' '.join(f'{k}x{n}' for k,n in sorted(hits.items())) or 'nothing'; res[(key[1],'side '+key[2],s)]+=1
for k,n in sorted(res.items()): print(n,k)
for k,v in ex.items(): print(k,v)
