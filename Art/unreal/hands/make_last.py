"""The guns of Art/kit/arsenal6.py (Stevedore, Ridgeback, Foundry) with their hands and moves:  blender -b -P Art/unreal/hands/make_last.py
Writes guns5.glb and guns5.json beside itself, in the way of make_guns.py. Their pieces to buy come from arsenal7.py.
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
from kit import arsenal as a, arsenal6 as b, arsenal7 as c  # noqa: E402
from nr_mesh import MATS  # noqa: E402
a.GUNS = list(b.GUNS); a.free_clips = lambda *k: {}
pal = x.Palette(MATS); B = x.Glb(MATS, pal); meta = x.first_person(B); meta["pieces"] = b.PIECES; c.put(B, x, ("stevedore", "ridgeback", "foundry")); meta["palette"] = pal.meta()  # the palette last: the pieces to buy bring colours of their own
print("GUNS5 OK", B.save(HERE + "/guns5.glb"), "MB", round(time.time() - t), "s"); json.dump(meta, open(HERE + "/guns5.json", "w"), separators=(",", ":"))
