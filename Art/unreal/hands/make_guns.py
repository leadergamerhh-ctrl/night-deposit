"""The guns of Art/kit/arsenal2.py with the hands that hold them and all their moves:  blender -b -P Art/unreal/hands/make_guns.py
Writes guns2.glb and guns2.json beside itself, made as Web/export_arsenal.py makes the first four (the browser game never sees these). make_hands.py adds them to what it reads from Web/data.
Afterwards:  blender -b -P Art/unreal/hands/make_hands.py -- guns2 clips pictures"""
import json
import os
import sys
import time
sys.modules.setdefault("PIL", type(sys)("PIL")); sys.modules["PIL"].Image = None  # nothing here paints
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(os.path.dirname(os.path.dirname(HERE))); sys.path[:0] = [ROOT + "/Web", ROOT + "/Art"]
import bpy  # noqa: E402
t = time.time(); bpy.ops.wm.read_factory_settings(use_empty=True)
import export_arsenal as x  # noqa: E402
from kit import arsenal as a, arsenal2 as b, arsenal3 as c  # noqa: E402
from nr_mesh import MATS  # noqa: E402
a.GUNS = [g for g in b.GUNS if not [k for k in sys.argv if k in b.PIECES] or g[0] in sys.argv]; a.free_clips = lambda *k: {}
pal = x.Palette(MATS); B = x.Glb(MATS, pal); meta = x.first_person(B)
for kind, g, f in [("new", g, f) for g, f in b.NEW.items()] + [("two", g, f) for g, f in c.TWO.items()]:  # pieces to change: <gun>_new_<piece> and <gun>_two_<piece>, children of the old piece and at its place
    if g not in meta["guns"]: continue
    G = f()
    for k, o in G.obj.items(): P, N, mm, _ = x.arrays(o); B.put(f"{g}_{kind}_{k}", f"{g}_{k}", x.Matrix.Identity(4), P - x.np.array(G.piv[k]), N, mm, x.VIEW, x.lit(P, N, x.tree([o])))
meta["palette"] = pal.meta(); meta["pieces"] = b.PIECES
print("GUNS2 OK", B.save(HERE + "/guns2.glb"), "MB", round(time.time() - t), "s"); json.dump(meta, open(HERE + "/guns2.json", "w"), separators=(",", ":"))
