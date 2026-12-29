"""Shows opening.hlsl and moods.hlsl without Unreal: Google Chrome reads the same text as its own shader language.

    python look.py out_folder [width height] [picture behind the moods]"""
import base64
import json
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
WORDS = """#version 300 es
precision highp float; precision highp int;
#define float2 vec2
#define float3 vec3
#define float4 vec4
#define lerp mix
#define frac fract
#define fmod mod
#define atan2 atan
#define saturate(x) clamp(x,0.,1.)
#define Texture2D sampler2D
#define Texture2DSampleLevel(t,s,u,l) textureLod(t,u,max(l,0.))
out vec4 Out; in vec2 uv;
"""
NUMBERS = "uniform float Time,On,Hit,Shape,Calm,Zoom,Lod,Fine,Hurt,Noir,Focus,Mask,Wet,Rush,Grain; uniform vec4 At; uniform vec3 Spin; uniform sampler2D A,B;\n"
MAIN = {"opening": "void main(){vec3 c=Main(A,B,vec2(uv.x,1.-uv.y),Time,On,Hit,Shape,Calm,Zoom,Lod,At,Spin,Fine);Out=vec4(pow(c,vec3(1./2.2)),1.);}", "moods": "void main(){Out=vec4(Main(vec2(uv.x,1.-uv.y),Time,Shape,Hurt,Noir,Focus,Mask,Wet,Rush,Grain),1.);}"}
JS = """const D=%s,c=document.querySelector('canvas'),g=c.getContext('webgl2',{preserveDrawingBuffer:true});
const S=(k,t)=>{const s=g.createShader(k);g.shaderSource(s,t);g.compileShader(s);if(!g.getShaderParameter(s,g.COMPILE_STATUS))document.title='ERROR '+g.getShaderInfoLog(s);return s};
const p=g.createProgram();g.attachShader(p,S(g.VERTEX_SHADER,'#version 300 es\\nout vec2 uv;void main(){vec2 q=vec2(gl_VertexID&1,gl_VertexID>>1)*2.;uv=q;gl_Position=vec4(q*2.-1.,0.,1.);}'));g.attachShader(p,S(g.FRAGMENT_SHADER,D.code));g.linkProgram(p);g.useProgram(p);
Promise.all(D.pics.map((u,i)=>new Promise(r=>{const m=new Image();m.onload=()=>{const t=g.createTexture();g.activeTexture(g.TEXTURE0+i);g.bindTexture(g.TEXTURE_2D,t);g.pixelStorei(g.UNPACK_FLIP_Y_WEBGL,D.flip);g.texImage2D(g.TEXTURE_2D,0,g.RGBA,g.RGBA,g.UNSIGNED_BYTE,m);g.generateMipmap(g.TEXTURE_2D);g.texParameteri(g.TEXTURE_2D,g.TEXTURE_WRAP_S,g.CLAMP_TO_EDGE);g.texParameteri(g.TEXTURE_2D,g.TEXTURE_WRAP_T,g.CLAMP_TO_EDGE);g.uniform1i(g.getUniformLocation(p,'AB'[i]),i);r()};m.src=u}))).then(()=>{for(const k in D.set){const v=D.set[k],l=g.getUniformLocation(p,k);Array.isArray(v)?g['uniform'+v.length+'f'](l,...v):g.uniform1f(l,v)}g.drawArrays(g.TRIANGLES,0,3);if(!document.title)document.title='ok'})"""


def show(kind, file, w, h, pics, **numbers):
    text = open(os.path.join(HERE, kind + ".hlsl")).read()
    code = WORDS + NUMBERS + ("vec3 Look(vec2 u){return pow(texture(A,clamp(u,0.,1.)).rgb,vec3(2.2));}\n" if kind == "moods" else "")
    code += text.replace("SamplerState SignSampler, ", "").replace("SamplerState CoinSampler, ", "").replace("(Sign, SignSampler, ", "(Sign, ").replace("(Coin, CoinSampler, ", "(Coin, ") if kind == "opening" else text
    code = code.replace("textureLod(Sign, ", "textureLod(Sign, ") + "\n" + MAIN[kind]
    code = code.replace("#define Texture2DSampleLevel(t,s,u,l)", "#define Texture2DSampleLevel(t,u,l)")
    data = {"code": code, "flip": kind == "moods", "set": {"Shape": w / h, **numbers}, "pics": ["data:image/%s;base64,%s" % ("jpeg" if p.endswith("jpg") else "png", base64.b64encode(open(p, "rb").read()).decode()) for p in pics]}
    with tempfile.TemporaryDirectory() as t:
        open(os.path.join(t, "p.html"), "w").write("<style>body{margin:0;background:#000}canvas{display:block}</style><canvas width=%d height=%d></canvas><script>%s</script>" % (w, h, JS % json.dumps(data)))
        base = ["google-chrome", "--headless=new", "--no-sandbox", "--hide-scrollbars", "--use-angle=swiftshader", "--enable-unsafe-swiftshader", "--force-device-scale-factor=1", "--virtual-time-budget=6000", "--disable-background-networking", "--disable-component-update", "--user-data-dir=" + os.path.join(t, "u")]
        subprocess.run(base + ["--window-size=%d,%d" % (w, h), "--screenshot=" + file, "file://" + os.path.join(t, "p.html")], check=True, capture_output=True, timeout=110)
        dom = subprocess.run(base + ["--dump-dom", "file://" + os.path.join(t, "p.html")], check=True, capture_output=True, timeout=110, text=True).stdout
        print(os.path.basename(file), dom.split("<title>")[1].split("</title>")[0] if "<title>" in dom else "nothing drawn")


if __name__ == "__main__":
    out = os.path.abspath(sys.argv[1])
    size = (int(sys.argv[2]), int(sys.argv[3])) if len(sys.argv) > 3 else (1280, 720)
    os.makedirs(out, exist_ok=True)
    pics = [os.path.join(HERE, "T_Sign.png"), os.path.join(HERE, "T_Coin.png")]
    base = {"Calm": 0, "Lod": max(0, .9 - .5 * (size[0] / 1280 - 1)), "Fine": 1 / size[1]}
    for name, n in {"fall": dict(Time=1.9, On=0, Hit=-1, Zoom=.86, At=[.05, .42, .33, 1], Spin=[1.9 * 5.3, 1.9 * 1.7, 1.9 * .8]), "near": dict(Time=2.9, On=0, Hit=-1, Zoom=.9, At=[.02, -.25, .1, 1], Spin=[.5, .25, .2]), "ring": dict(Time=4.35, On=.6, Hit=.75, Zoom=.95, At=[0, 0, 0, 0], Spin=[0, 0, 0]), "sign": dict(Time=6.1, On=1, Hit=2.6, Zoom=1, At=[0, 0, 0, 0], Spin=[0, 0, 0])}.items():
        show("opening", os.path.join(out, "opening_%s.png" % name), *size, pics, **{**base, **n})
    if len(sys.argv) > 4:
        none = dict(Hurt=0, Noir=0, Focus=0, Mask=0, Wet=0, Rush=0, Grain=1, Time=3.3)
        for name, n in {"hurt": dict(Hurt=.8), "film": dict(Noir=1), "mask": dict(Mask=.62), "mask_near": dict(Mask=.34), "focus": dict(Focus=1), "speed": dict(Rush=.8, Wet=.5)}.items():
            show("moods", os.path.join(out, "mood_%s.png" % name), *size, [os.path.abspath(sys.argv[4])], **{**none, **n})
