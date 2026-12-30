"""tree + compile. cc.py [3] files... ; objects stay in obj/ or obj3/"""
import os,re,shutil,subprocess,sys,glob
OPEN=os.environ.get("X",""); S=os.path.dirname(os.path.abspath(__file__)); R="/tmp/claude-0/s/936695750120/scratchpad/t1unreal/repo/Source/NickelRain"
a=sys.argv[1:]; p3=a and a[0]=="3"; a=a[1:] if p3 else a; T=S+("/tree3" if p3 else "/tree"); O=S+("/obj3" if p3 else "/obj"); O+="_open" if OPEN else ""; os.makedirs(O,exist_ok=True)
shutil.rmtree(T,ignore_errors=True)
for d in ("Trial","Tests","Player","Game"): shutil.copytree(f"{R}/{d}",f"{T}/{d}")
shutil.copytree("/tmp/claude-0/s/936695750120/scratchpad/phase3_tree/Source/NickelRain/Core" if p3 else R+"/Core",T+"/Core")
shutil.copy(R+"/../../Source/NickelRain/NickelRain.cpp",T) if os.path.exists(R+"/NickelRain.cpp") else 0
def rec():
  q=T+"/Game/NRGameRun.h"; z=open(q).read(); n=0
  def r(a,b):
    nonlocal z,n; assert z.count(a)==1,a; z=z.replace(a,b)
  r('#include "Game/NRGameState.h"','#include "Game/NRGameState.h"\n#include "'+S+'/rec.h"')
  r("void Begin(const Plan& P, Memory& City) { // nj_begin","void Begin(const Plan& P, Memory& City) { { unsigned B_=0; for(size_t k=0;k<P.Bag.size();++k) B_|=unsigned(P.Bag[k]+1)<<(4*k); RecOp(1,float(P.Seed),float(P.Level),float(P.Gun),float(P.Deploy),float(B_),float(P.Tricks),P.OpenFor,P.bGray); }")
  r("void Roam(bool bOn, float X, float Y, float Yaw) {","void Roam(bool bOn, float X, float Y, float Yaw) { RecOp(2,bOn,X,Y,Yaw);")
  r("void Place(float X, float Y, float Yaw) {","void Place(float X, float Y, float Yaw) { RecOp(3,X,Y,Yaw);")
  r("bool SwitchGun(int Slot) {","bool SwitchGun(int Slot) { RecOp(4,float(Slot));")
  r("void Order(nr::EOrder O, float X, float Y) {","void Order(nr::EOrder O, float X, float Y) { RecOp(5,float(int(O)),X,Y);")
  r("bool Pick(int Slot) {","bool Pick(int Slot) { RecOp(6,float(Slot));")
  r("int Dial(int Dir) {","int Dial(int Dir) { RecOp(7,float(Dir));"); r("bool Handle() {","bool Handle() { RecOp(8);"); r("void LeaveDial() {","void LeaveDial() { RecOp(9);")
  r("bool LeaveCar() {","bool LeaveCar() { RecOp(10);"); r("void Horn() {","void Horn() { RecOp(11);")
  r("Taps = 0; Tick(Dt); ++Steps;","Taps = 0; RecOp(12,Dt,In.MoveX,In.MoveY,In.Yaw,In.Pitch,float(In.Buttons),Wheel_.Throttle,Wheel_.Steer,Wheel_.bHand); Tick(Dt); ++Steps;")
  r("Gather(); Keep(Now, Dt); Listen(Dt);","Gather(); Keep(Now, Dt); if(Rec_&&!Rec_Mute){ std::fwrite(&Now.Stage,4,NumbersCount,Rec_); std::fwrite(&Now.Drive,4,RoadCount,Rec_); } Listen(Dt);")
  open(q,"w").write(z)
rec()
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
  c=subprocess.run(["nice","-n","10","clang++","-std=c++20","-O1","-g1","-c","-Wall","-Wextra","-Wshadow-all","-Wno-misleading-indentation","-Wno-unused-private-field","-Wno-unused-parameter",*X,"-I"+T,"-I"+"/tmp/claude-0/s/936695750120/scratchpad/t1unreal/hr/stub",f"{T}/{f}.cpp","-o",o],capture_output=True,text=True)
  L=[x for x in c.stderr.splitlines() if re.search("error|warning:",x) and "/Core/" not in x and "ue.h" not in x]; L+=[x for x in c.stderr.splitlines() if "ue.h" in x and "error" in x]
  print(f,"ok" if not c.returncode else "FAILED",len(L),flush=True); print("\n".join(L[:12])) if L else 0; bad+=c.returncode
sys.exit(bad)
