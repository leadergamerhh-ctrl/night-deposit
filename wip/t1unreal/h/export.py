import sys,os,json
sys.dont_write_bytecode=True; R="/tmp/claude-0/s/936695750120/scratchpad/t1unreal/repo"; sys.path.insert(0,R+"/Tools"); import check_game as c, nr_town_check as town
tree,out=sys.argv[1:]; p=town.project(tree)
for n in("AudioSource","Source"): os.symlink(f"{R}/{n}",f"{p}/{n}")
os.symlink(R+"/Art/proof",p+"/Art/proof"); import shutil; shutil.copytree(R+"/Content/Slate",p+"/Content/Slate"); E=c.Engine(p,town.api()); E.run(p+"/Content/Python/nr_street.py")
s=open("/tmp/claude-0/s/936695750120/scratchpad/t1unreal/h/t1export2.py").read(); s=s[s.index("f=open(out"):]
exec(s)
f.close(); g=open(out,"a")
done=set(l.split("\t")[1] for l in open(out) if l.startswith("A"))
for n,a in E.assets.items():
    if n not in done: g.write("A\t%s\t0 0 0 0 0 0\t\n"%n)
g.close(); pass
