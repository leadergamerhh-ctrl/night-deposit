"""The first four guns in five pieces, with the pieces to buy (Art/kit/arsenal4.py):  blender -b -P Art/unreal/hands/make_old.py
Writes guns3.glb and guns3.json beside itself. Their moves and hands stay those of Web/data/arsenal.glb; make_hands.py puts the new body and the pieces into it by name.
Afterwards:  blender -b -P Art/unreal/hands/make_hands.py -- old clips pictures"""
import json
import os
import sys
import time
sys.modules.setdefault("PIL", type(sys)("PIL")); sys.modules["PIL"].Image = None  # nothing here paints
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(os.path.dirname(os.path.dirname(HERE))); sys.path[:0] = [ROOT + "/Web", ROOT + "/Art"]
import bpy  # noqa: E402
t = time.time(); bpy.ops.wm.read_factory_settings(use_empty=True)
import export_arsenal as x  # noqa: E402
from kit import arsenal as a, arsenal4 as d  # noqa: E402
from nr_mesh import MATS  # noqa: E402
pal = x.Palette(MATS); B = x.Glb(MATS, pal); I = x.Matrix.Identity(4); AGAIN = [n for n in ("alderman",) if n not in sys.argv]
a.GUNS = [(n, d.BASE[n]) for n in AGAIN]; a.free_clips = lambda *k: {}; moves = x.first_person(B)["clips"]  # the revolver loads in another way than in Web/data/arsenal.glb: there his sleeve hid it


def put(name, over, G, k, tree):
    P, N, mm, _ = x.arrays(G.obj[k]); B.put(name, over, I, P - x.np.array(G.piv[k]), N, mm, x.VIEW, x.lit(P, N, tree))


for g, draw in d.BASE.items():
    G = draw(); g in AGAIN or B.node(g, "gun"); whole = x.tree([o for k, o in G.obj.items() if k not in ("shell", "spent", "loader")])
    for k in sorted(d.OLD[g], key=lambda k: d.OLD[g][k] is not None) if g not in AGAIN else (): B.node(f"{g}_{k}", f"{g}_{d.OLD[g][k]}" if d.OLD[g][k] else g)  # only names to hang the new ones on
    for k in d.FRESH[g] if g not in AGAIN else (): put(f"{g}_{k}", g, G, k, whole)
    for kind, f in (("new", d.NEW[g]), ("two", d.TWO[g])):
        N = f()
        for k in N.obj: put(f"{g}_{kind}_{k}", f"{g}_{d.HOME[g].get(k, k)}", N, k, x.tree([N.obj[k]]))
    print(g, round(time.time() - t), "s", flush=True)
print("GUNS3 OK", B.save(HERE + "/guns3.glb"), "MB", round(time.time() - t), "s"); json.dump({"palette": pal.meta(), "guns": {}, "clips": {k: v for k, v in moves.items() if "reload" in k}}, open(HERE + "/guns3.json", "w"), separators=(",", ":"))
