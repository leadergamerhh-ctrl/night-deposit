# what nr_setup/nr_street/nr_game really spawn in L_PortSorrow (through the stand-in), against things.json made from nr_plan
import sys,os,json,math,shutil,collections
sys.dont_write_bytecode=True
R='/tmp/claude-0/s/936695750120/scratchpad/p3t4foot/repo'; W=R[:-5]; sys.path[:0]=[R+'/Tools',R+'/Content/Python']
import check_game as g, nr_town_check as town
ROOT=R; p=town.project(R); os.symlink(f"{R}/AudioSource",f"{p}/AudioSource"); os.symlink(f"{R}/Art/proof",f"{p}/Art/proof"); os.symlink(f"{R}/Source",f"{p}/Source"); shutil.copytree(f"{R}/Content/Slate",f"{p}/Content/Slate")
E=g.Engine(p,town.api()); py=p+"/Content/Python"; E.run(py+"/nr_setup.py"); E.run(py+"/nr_street.py")
lv=[k for k in E.levels if 'PortSorrow' in k]; print(lv,len(E.levels[lv[0]])); out=[]; kinds=collections.Counter()
def comp(a): return [c for k,c in a._v.items() if hasattr(c,'_v')]
for a in E.levels[lv[0]]:
    kinds[type(a).__name__]+=1; done=False
    for c in comp(a)+[a]:
        m=c._v.get('_mesh') or c._v.get('static_mesh')
        if m is None: continue
        name=next((k.rsplit('/',1)[1] for k,v in E.assets.items() if v is m),'?')
        out.append((name,a._v.get('_label'),a)); done=True
print(kinds)
# groups
A=E.levels[lv[0]]; print({k:type(v).__name__ for k,v in A[0]._v.items()}); 
G=[a for a in A if any('nstance' in str(k) for c in comp(a) for k in c._v)]
print(len(G)); 
if G: print({k:str(v)[:80] for c in comp(G[0]) for k,v in c._v.items()})
import pickle
rows=[]
for a in A:
    at=a._v.get('_at'); tu=a._v.get('_turn'); sc=a._v.get('_scale')
    for c in comp(a):
        m=c._v.get('_mesh')
        if m is None: continue
        name=next((k.rsplit('/',1)[1] for k,v in E.assets.items() if v is m),'?')
        ins=[q['t'] for q in c._v.get('_all',[])]
        if ins:
            for t in ins:
                v=dict(t._v); v['scale3d']=v.get('scale3d') or v['scale']; rows.append((name,v['location'].x/100,-v['location'].y/100,v['location'].z/100,-v['rotation'].yaw,v['scale3d'].x,v['scale3d'].y))
        else: rows.append((name,at.x/100,-at.y/100,at.z/100,-tu.yaw,sc.x,sc.y))
json.dump(rows,open(W+'/level.json','w')); print(len(rows))
want=collections.Counter((t['n'],round(t['x'],2),round(t['y'],2),round(t['z'],2),round(t['yaw'])%360,round(t['sx'],2)) for t in json.load(open(W+'/things.json'))['things']); have=collections.Counter((n,round(x,2),round(y,2),round(z,2),round(w)%360,round(sx,2)) for n,x,y,z,w,sx,sy in rows)
a=want-have; b=have-want; print('in my town, not in the level',sum(a.values()),list(a)[:15]); print('in the level, not in my town',sum(b.values()),collections.Counter(k[0] for k in b)); shutil.rmtree(p)
