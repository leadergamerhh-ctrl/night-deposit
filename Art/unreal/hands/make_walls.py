"""What a bullet touches in the pawnshop:  Art/bl unreal/hands/make_walls.py
The rules know where a shot ends, but not on what. This asks the models of the shop (Art/export) and writes plain boxes with their material: Source/NickelRain/Game/NRFxShop.inl.
Walls, partitions, floor and ceiling are asked in bands of 10 cm, so a mark sits on what is really there. Furniture is one box each: it answers in its material, but gets no mark, because the mark would hang in the air."""
import collections
import json
import math
import os
import re
import sys
import bpy
import mathutils as mu

HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
KINDS = [("Glass", r"Glass|Mica|Lens|Frost|Etch"), ("Wood", r"Walnut|Mahogany|Oak|Pine|Board|Wood|Plank|Beech|Crate|Door|Sash"), ("Metal", r"Steel|Iron|Brass|Nickel|Chrome|Metal|Safe|Tin|Gilt|Silver|Gold|Olive|Black|Cast|Vh[A-Z]|Paint|Enamel|Green(?!r)"), ("Stone", r"Brick|Stone|Concrete|Asphalt|Sidewalk|Lino|Porcelain|Cobble|Ground|Grime"), ("Cloth", r"Cloth|Velvet|Felt|Leather|Seat|Awning|Curtain|Canvas|Paper|Cash")]  # as in Web/src/rays.js, and etched panes count as glass
WALL = re.compile("Wall_[AB]|Wall_Front|Wall_Back|Partition"); FLAT = re.compile("Floor|Ceiling"); SKIP = re.compile("Loot|Lamp|Telephone|Bell|WallClock|Safe_(Bolts|Dial|Handle)|Lever|Grate_Frame|Skylight|ScissorGate")
kind = lambda n: "Plaster" if "PawnGreen" in n else next((k for k, r in KINDS if re.search(r, n)), "Plaster")  # noqa: E731  the green of the shop is a coat of paint on the plaster
man = json.load(open(ROOT + "/Art/export/manifest.json"))["meshes"]; seen, out = {}, []


def ask(name):
    """[(x0, x1, y0, y1, z0, z1, kind, flat)] in the frame of the model."""
    if name in seen: return seen[name]
    for o in list(bpy.data.objects): bpy.data.objects.remove(o)
    bpy.ops.import_scene.fbx(filepath=f"{ROOT}/Art/export/{name}.fbx"); o = [x for x in bpy.data.objects if x.type == "MESH"][0]; bpy.context.view_layer.update(); me = o.data; me.transform(o.matrix_world); o.parent = None; o.matrix_world = mu.Matrix(); bpy.context.view_layer.update()
    P = [v.co for v in me.vertices]; lo, hi = ([f(p[k] for p in P) for k in range(3)] for f in (min, max)); m = man[name]; assert max(abs(a - b) for a, b in zip(lo + hi, m["lo"] + m["hi"])) < .02, (name, lo, hi, m["lo"], m["hi"]); names = [kind(s.material.name) for s in o.material_slots]; area = collections.Counter()
    for p in me.polygons: area[names[p.material_index]] += p.area
    r = []
    def ray(a, d): ok, at, n, i = o.ray_cast(mu.Vector(a), mu.Vector(d), distance=9); return (at, names[me.polygons[i].material_index]) if ok else None
    if WALL.search(name):
        wide = 4 if hi[0] - lo[0] < 3 else 21; X = [lo[0] + (hi[0] - lo[0]) * k / wide for k in range(wide + 1)]
        for k in range(wide):
            rows = []
            for j in range(int((hi[2] - .001) / .1) + 1):
                z = j * .1 + .05; hits = [(ray((x, 2, z), (0, -1, 0)), ray((x, -2, z), (0, 1, 0))) for x in (X[k] + (X[k + 1] - X[k]) * q for q in (.2, .5, .8))]; hits = [h for h in hits if h[0] and h[1]]
                if len(hits) < 2: rows.append(None); continue
                mid = lambda v: sorted(v)[len(v) // 2]  # noqa: E731
                rows.append((round(mid([h[1][0].y for h in hits]), 3), round(mid([h[0][0].y for h in hits]), 3), collections.Counter(h[0][1] for h in hits).most_common(1)[0][0], collections.Counter(h[1][1] for h in hits).most_common(1)[0][0]))
            j = 0
            while j < len(rows):
                e = j + 1
                while e < len(rows) and rows[j] and rows[e] and rows[e][2:] == rows[j][2:] and abs(rows[e][0] - rows[j][0]) < .006 and abs(rows[e][1] - rows[j][1]) < .006: e += 1
                if rows[j]: r.append((X[k], X[k + 1], rows[j][0], rows[j][1], j * .1, e * .1, rows[j][2], True))
                j = e
        merged = []
        for b in sorted(r, key=lambda b: (b[4:], b[2:4], b[0])):  # neighbours that are the same become one
            if merged and merged[-1][2:] == b[2:] and abs(merged[-1][1] - b[0]) < 1e-6: merged[-1] = (merged[-1][0], *b[1:])
            else: merged.append(b)
        r = merged
    elif FLAT.search(name):
        up = "Floor" in name; h = [ray((lo[0] + (hi[0] - lo[0]) * (i + .5) / 9, lo[1] + (hi[1] - lo[1]) * (j + .5) / 9, 2 if up else -2), (0, 0, -1 if up else 1)) for i in range(9) for j in range(9)]; h = [q for q in h if q]; z = sorted(q[0].z for q in h)[len(h) // 2]
        r = [(lo[0], hi[0], lo[1], hi[1], lo[2] if up else z, z if up else hi[2], collections.Counter(q[1] for q in h).most_common(1)[0][0], True)]
    else: r = [(lo[0], hi[0], lo[1], hi[1], lo[2], hi[2], area.most_common(1)[0][0], False)]
    seen[name] = r; return r


bpy.ops.wm.read_factory_settings(use_empty=True)
for e in json.load(open(ROOT + "/Art/kit_data/pawnshop_layout.json"))["pieces"]:
    if SKIP.search(e["asset"]) or e.get("rides_on") or e.get("loot") or (e.get("move") and "Door" in e["asset"]): continue  # what moves is asked from the rules
    for b in ask(e["asset"]): out.append((*e["pos"], e["yaw"], *b, e["id"]))
F = lambda v: f"{v:.3f}".rstrip("0").rstrip(".").replace("-0.", "-.") + ("f" if "." in f"{v:.3f}".rstrip("0").rstrip(".") else ".f") if v else "0.f"  # noqa: E731
with open(ROOT + "/Source/NickelRain/Game/NRFxShop.inl", "w") as f:
    f.write("// Written by Art/unreal/hands/make_walls.py from the models of the shop. Do not change by hand.\nconstexpr ShopBox Shop[] = { // place, turn in degrees, box in the frame of the piece, material, can carry a mark\n")
    for x, y, z, yaw, x0, x1, y0, y1, z0, z1, k, flat, name in out: f.write(f"\t{{{F(x)}, {F(y)}, {F(float(yaw))}, {F(x0)}, {F(x1)}, {F(y0)}, {F(y1)}, {F(z + z0)}, {F(z + z1)}, EStuff::{k}, {str(flat).lower()}}}, // {name}\n")
    f.write("};\n")
print("WALLS OK", len(out), "boxes", collections.Counter(o[10] for o in out))
