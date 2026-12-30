"""The two pictures of the opening that Unreal cannot make itself: the two sides of the nickel and the neon sign. Needs Blender as a Python module and Google Chrome.

    python make_screen.py

SM_Coin.fbx in Art/export is made by Art/build_assets.py.
T_Coin: left heads, right tails. Red and green: how the metal leans. Blue: how bright it is.
T_Sign: the sign of Web/src/title.js, drawn by the same browser with the same strokes. Green: glow, red: tube, blue: its white heart."""
import base64
import math
import os
import subprocess
import tempfile

import bpy
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
SIZE, MORE = 512, 3


def coin():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=os.path.join(ROOT, "Art", "export", "SM_Coin.fbx"))
    o = next(o for o in bpy.context.scene.objects if o.type == "MESH")
    me = o.data
    at = [o.matrix_world @ v.co for v in me.vertices]
    lo, hi = [min(v[i] for v in at) for i in range(3)], [max(v[i] for v in at) for i in range(3)]
    thin = min(range(3), key=lambda i: hi[i] - lo[i])
    a, b = [i for i in range(3) if i != thin]
    r, mid = max(hi[a] - lo[a], hi[b] - lo[b]) / 2, [(p + q) / 2 for p, q in zip(lo, hi)]
    tree = BVHTree.FromPolygons(at, [tuple(p.vertices) for p in me.polygons])
    tone = [me.materials[p.material_index].name if me.materials else "" for p in me.polygons]
    n, out = SIZE * MORE, []
    for side in (1, -1):
        h, g = np.zeros((n, n), np.float32), np.full((n, n), .5, np.float32)
        for y in range(n):
            for x in range(n):
                u, v = (x + .5) / n * 2 - 1, 1 - (y + .5) / n * 2
                if u * u + v * v > 1.02:
                    continue
                p, d = Vector((0, 0, 0)), Vector((0, 0, 0))
                p[a], p[b], p[thin] = mid[a] + u * r * side, mid[b] + v * r, mid[thin] + side * r
                d[thin] = -side
                q = tree.ray_cast(p, d)
                if q[0] is None:
                    continue
                h[y, x] = (q[0][thin] - mid[thin]) * side / r
                g[y, x] = .92 if "Bright" in tone[q[2]] else .52 if "Tone" in tone[q[2]] else .34 if "Shade" in tone[q[2]] else .74
        dy, dx = np.gradient(h, 2 / n)
        keep = h != 0
        dx, dy = np.clip(dx, -2.5, 2.5) * keep, np.clip(dy, -2.5, 2.5) * keep
        l = np.sqrt(dx * dx + dy * dy + 1)
        soft, w = h, np.hanning(2 * (n // 50) + 1)
        for k in (0, 1):
            soft = np.apply_along_axis(np.convolve, k, soft, w / w.sum(), "same")
        g = np.clip(g * (1 + np.clip((h - soft) * 9, -.55, .25)), 0, 1)  # dirt lies in the deep places
        out.append(np.stack([-dx / l * .5 + .5, dy / l * .5 + .5, g], -1))
    im = Image.fromarray((np.concatenate(out, 1) * 255 + .5).astype(np.uint8)).resize((SIZE * 2, SIZE), Image.BOX)
    im.save(os.path.join(HERE, "T_Coin.png"), optimize=True)


def sign():
    font = base64.b64encode(open(os.path.join(ROOT, "Content", "Slate", "Fonts", "Limelight-Regular.ttf"), "rb").read()).decode()
    page = """<style>@font-face{font-family:Limelight;src:url(data:font/ttf;base64,%s)}body{margin:0;background:#000}canvas{display:block}</style><canvas width=2048 height=512></canvas><script>
document.fonts.load('236px Limelight').catch(e=>document.title=''+e).then(()=>{const c=document.querySelector('canvas'),x=c.getContext('2d');x.fillStyle='#000';x.fillRect(0,0,2048,512);x.textAlign='center';x.textBaseline='middle';x.font='236px Limelight';const N='NIGHT DEPOSIT',line=(s,w,b)=>{x.lineWidth=w;x.shadowBlur=b;x.shadowColor=x.strokeStyle=s;x.strokeText(N,1024,262)};
x.globalCompositeOperation='lighter';line('#003000',26,90);line('#004800',14,44);line('#006000',8,18);x.shadowBlur=0;x.lineWidth=7;x.strokeStyle='#ff0000';x.strokeText(N,1024,262);x.lineWidth=2;x.strokeStyle='#0000ff';x.strokeText(N,1024,262);
const left=1024-x.measureText(N).width/2,px=t=>(left+x.measureText(t).width)/2048;document.title=[px('NIGHT DEPO'),px('NIGHT DEPOS'),(px('NIGHT')+px('NIGHT '))/2].map(v=>v.toFixed(4)).join(' ')})</script>""" % font
    with tempfile.TemporaryDirectory() as t:
        open(os.path.join(t, "s.html"), "w").write(page)
        base = ["google-chrome", "--headless=new", "--no-sandbox", "--hide-scrollbars", "--force-device-scale-factor=1", "--virtual-time-budget=9000", "--disable-background-networking", "--disable-component-update", "--user-data-dir=" + os.path.join(t, "u")]
        subprocess.run(base + ["--window-size=2048,512", "--screenshot=" + os.path.join(t, "s.png"), "file://" + os.path.join(t, "s.html")], check=True, capture_output=True, timeout=90)
        dom = subprocess.run(base + ["--dump-dom", "file://" + os.path.join(t, "s.html")], check=True, capture_output=True, timeout=90, text=True).stdout
        Image.open(os.path.join(t, "s.png")).convert("RGB").crop((0, 0, 2048, 512)).save(os.path.join(HERE, "T_Sign.png"), optimize=True)
        print("where the loose S sits, and where DEPOSIT begins:", dom.split("<title>")[1].split("</title>")[0] if "<title>" in dom else "not told")


if __name__ == "__main__":
    coin()
    sign()
