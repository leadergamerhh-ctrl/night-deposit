"""tree + compile. cc.py [3] files... ; objects stay in obj/ or obj3/"""
import os,re,shutil,subprocess,sys,glob
OPEN=os.environ.get("X",""); S=os.path.dirname(os.path.abspath(__file__)); R="/tmp/claude-0/s/936695750120/scratchpad/t1unreal/repo/Source/NickelRain"
a=sys.argv[1:]; p3=a and a[0]=="3"; a=a[1:] if p3 else a; T=S+("/tree3" if p3 else "/tree"); O=S+("/obj3" if p3 else "/obj"); O+="_open" if OPEN else ""; os.makedirs(O,exist_ok=True)
shutil.rmtree(T,ignore_errors=True)
for d in ("Trial","Tests","Player","Game"): shutil.copytree(f"{R}/{d}",f"{T}/{d}")
shutil.copytree("/tmp/claude-0/s/936695750120/scratchpad/phase3_tree/Source/NickelRain/Core" if p3 else R+"/Core",T+"/Core")
shutil.copy(R+"/../../Source/NickelRain/NickelRain.cpp",T) if os.path.exists(R+"/NickelRain.cpp") else 0
cls=re.compile(r'class NICKELRAIN_API (\w+) : public (\w+)((?:, public \w+)*)\n\{\n\tGENERATED_BODY\(\)')
for r,_,fs in os.walk(T):
  if "/Core" in r: continue
  for f in fs:
    p=os.path.join(r,f)
    if not f.endswith((".h",".cpp",".inl")): continue
    s=open(p).read(); s=cls.sub(lambda m:f"struct {m[1]} : public {m[2]}{m[3]}\n{{\n\tusing Super = {m[2]}; static UClass* StaticClass() {{ static UClass C; return &C; }}\nprivate:",s)
    s=re.sub(r"^class (U\w+|ANR\w+|AActor|AH\w+|AP\w+);",r"struct \1;",s,flags=re.M); open(p,"w").write(s)
    for i in re.findall(r'#include "([^"]+)"',s):
      if not os.path.exists(f"{T}/{i}") and not os.path.exists(f"{r}/{i}"):
        q=f"{T}/{i}"; os.makedirs(os.path.dirname(q),exist_ok=True); open(q,"w").write('#pragma once\n#include "ue.h"\n')
fl=[x for x in a if "=" not in x] or sorted(x[len(T)+1:-4] for d in ("Trial","Player","Game","Tests") for x in glob.glob(f"{T}/{d}/*.cpp")); bad=0
X=os.environ.get("X","").split()
for f in fl:
  o=f"{O}/{f.replace('/','_')}.o"
  c=subprocess.run(["nice","-n","10","clang++","-std=c++20","-O1","-g1","-c","-Wall","-Wextra","-Wshadow-all","-Wno-misleading-indentation","-Wno-unused-private-field","-Wno-unused-parameter",*X,"-I"+T,"-I"+S+"/stub",f"{T}/{f}.cpp","-o",o],capture_output=True,text=True)
  L=[x for x in c.stderr.splitlines() if re.search("error|warning:",x) and "/Core/" not in x and "ue.h" not in x]; L+=[x for x in c.stderr.splitlines() if "ue.h" in x and "error" in x]
  print(f,"ok" if not c.returncode else "FAILED",len(L),flush=True); print("\n".join(L[:12])) if L else 0; bad+=c.returncode
sys.exit(bad)
