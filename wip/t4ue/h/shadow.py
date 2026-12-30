"""locals and parameters that hide a function of a namespace, or a member function; reads clang's AST text"""
import subprocess,sys,re,os
S=os.path.dirname(os.path.abspath(__file__)); T=S+"/tree"; W=("/Game/","/Trial/","/Core/","/Player/","/Tests/")
def run(f):
    p=subprocess.Popen(["nice","-n","10","clang++","-std=c++20","-fsyntax-only","-w","-fno-color-diagnostics","-Xclang","-ast-dump","-I"+T,"-I"+S+"/stub",f"{T}/{f}.cpp"],stdout=subprocess.PIPE,stderr=subprocess.DEVNULL,text=True,errors="replace")
    funcs={};meth={};loc=[];cur="";line=0;stack=[]
    for l in p.stdout:
        m=re.match(r"^([ |`]*)-?(\w+)",l)
        if not m: continue
        d=len(m.group(1)); kind=m.group(2)
        # position: <a, b> pos
        for g in re.finditer(r"(/[^\s:<>,]+|<scratch space>):(\d+):\d+|line:(\d+):\d+",l.split("'")[0]):
            if g.group(1): cur=g.group(1);line=int(g.group(2))
            elif g.group(3): line=int(g.group(3))
        while stack and stack[-1][0]>=d: stack.pop()
        inf=any(k in("FunctionDecl","CXXMethodDecl","LambdaExpr","CXXConstructorDecl") for _,k,_ in stack)
        rec=next((n for _,k,n in reversed(stack) if k in("CXXRecordDecl",)),None)
        h=l.split("'")[0]; nm=re.findall(r"(?:referenced |used |invalid |constexpr |implicit )*([\w~]+) $",h); nm=nm[0] if nm else ""
        if kind=="CXXRecordDecl":
            r=re.search(r"(?:struct|class) (\w+) definition",l); nm=r.group(1) if r else ""
        ours=any(w in cur for w in W)
        if kind=="FunctionDecl" and not inf and ours: funcs[nm]=f"{os.path.relpath(cur,T)}:{line}"
        if kind=="CXXMethodDecl" and not inf: meth.setdefault(rec or "?",set()).add(nm)
        if kind in("VarDecl","ParmVarDecl","BindingDecl") and inf and ours and nm: loc.append((nm,os.path.relpath(cur,T),line,rec))
        stack.append((d,kind,nm))
    return funcs,meth,loc
seen=set()
for f in sys.argv[1:]:
    F,M,L=run(f)
    for n,c,l,r in L:
        k=(n,c,l)
        if k in seen: continue
        if n in F: seen.add(k);print(f"{c}:{l}: {n} hides {F[n]}")
        elif r and n in M.get(r,()): seen.add(k);print(f"{c}:{l}: {n} hides a function of {r}")
print(len(seen))
