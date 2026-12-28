"""Packs the Blender pawnshop for the browser playtest, with its lighting baked in.   Art/bl ../Web/export_room.py [samples]
Light is stored per corner in three channels, so the game can switch circuits: R shop lamps, G back-room lamps, B night light."""
import json
import math
import os
import sys
import time
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); ART = ROOT + "/Art"
sys.path[:0] = [ART, ART + "/kit"]
import bpy  # noqa: E402
import bmesh  # noqa: E402
import numpy as np  # noqa: E402
from mathutils import Matrix, Vector  # noqa: E402
SAMPLES = int(next((a for a in sys.argv[1:] if a.isdigit()), 64)); OUT = ROOT + "/Web/data"; os.makedirs(OUT, exist_ok=True); T0 = time.time()
os.environ.pop("NR_PREVIEW", None)
bpy.ops.wm.read_factory_settings(use_empty=True)
from kit import pawnshop as p  # noqa: E402
sys.path.insert(0, ROOT + "/Web")
from nr_mesh import MATS  # noqa: E402
from packer import Packer  # noqa: E402
by = {o.name: o for o in p.assets()}; items = p.layout(); dg = bpy.context.evaluated_depsgraph_get(); scene = bpy.context.scene
KEEP = {"counter_0": .3, "counter_1": .3, "ceiling_shop": .2, "ceiling_back": .5, "shelf_0": .42, "shelf_1": .42, "shelf_2": .42, "shelf_3": .42, "display_table": .5, "floor_back": .25, "wall_front": .5, "wall_back": .5, "scissor_gate": .45, "cage": .6, "partition_0": .6, "partition_1": .6, "partition_2": .6, "partition_3": .6, "divider_door": .6, "divider_solid": .6, "instrument_rack": .6, "crates": .6}
SKIP = {"skylight_sash", "grate_cover"} - {"skylight_sash", "grate_cover"}


def placed(e):
    """One piece as a plain mesh object, thinned and cut fine enough to hold light."""
    o = by[e["asset"]].evaluated_get(dg); me = bpy.data.meshes.new_from_object(o, preserve_all_data_layers=True, depsgraph=dg); n = bpy.data.objects.new(e["id"], me); scene.collection.objects.link(n)
    t = time.time(); r = KEEP.get(e["id"]); n0 = len(me.polygons)
    if r:
        d = n.modifiers.new("d", "DECIMATE"); d.ratio = r; bpy.context.view_layer.update()
        m2 = bpy.data.meshes.new_from_object(n.evaluated_get(bpy.context.evaluated_depsgraph_get())); n.modifiers.clear(); n.data = m2; me = m2
    big = .34 if e["id"].startswith(("wall", "floor", "ceiling", "partition", "divider")) else .55
    bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.triangulate(bm, faces=bm.faces)
    for _ in range(7):
        long = [x for x in bm.edges if x.calc_length() > big]
        if not long: break
        bmesh.ops.subdivide_edges(bm, edges=long, cuts=1, use_grid_fill=False); bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 3])
    bm.to_mesh(me); bm.free()
    if time.time() - t > 2: print("slow", e["id"], len(me.polygons), round(time.time() - t, 1), flush=True)
    n.matrix_world = Matrix.Translation(Vector(e["pos"])) @ Matrix.Rotation(math.radians(e["yaw"]), 4, "Z")
    c = me.color_attributes.new("Light", "FLOAT_COLOR", "CORNER"); me.color_attributes.active_color = c
    return n


objs = [(e, placed(e)) for e in items if e["id"] not in SKIP]
for o in by.values(): bpy.data.objects.remove(o)
print("pieces", len(objs), "triangles", sum(len(o.data.polygons) for _, o in objs), round(time.time() - T0), "s", flush=True)
if "count" in sys.argv: print(sorted(((len(o.data.polygons), e["id"]) for e, o in objs), reverse=True)[:30]); sys.exit()
# One mesh for everything: baking then prepares the scene once instead of once per piece.
Info, mats, V0, LV, LN, PM = [], [], [], [], [], []; nv = 0
for e, o in objs:
    me = o.data; q = np.empty(len(me.vertices) * 3, np.float32); me.vertices.foreach_get("co", q); q = q.reshape(-1, 3); M = np.array(o.matrix_world, np.float32)
    vi = np.empty(len(me.loops), np.int64); me.loops.foreach_get("vertex_index", vi); mi = np.empty(len(me.polygons), np.int64); me.polygons.foreach_get("material_index", mi)
    n = np.empty(len(me.loops) * 3, np.float32); me.corner_normals.foreach_get("vector", n); n = n.reshape(-1, 3); slots = []
    for m in me.materials:
        if m not in mats: mats.append(m)
        slots.append(mats.index(m))
    uv = np.zeros((len(vi), 2), np.float32)
    if me.uv_layers: b = np.empty(len(vi) * 2, np.float32); me.uv_layers[0].data.foreach_get("uv", b); uv = b.reshape(-1, 2)
    Info.append({"q": q[vi], "n": n, "uv": uv, "mat": np.array(slots)[mi], "M": M})
    V0.append(q @ M[:3, :3].T + M[:3, 3]); LV.append(vi + nv); LN.append(n @ M[:3, :3].T); PM.append(np.array(slots)[mi]); nv += len(q)
for _, o in objs: bpy.data.objects.remove(o)
whole = bpy.data.meshes.new("whole"); V0, LV, LN, PM = (np.concatenate(x) for x in (V0, LV, LN, PM)); nf = len(LV) // 3
whole.vertices.add(nv); whole.loops.add(len(LV)); whole.polygons.add(nf); whole.vertices.foreach_set("co", V0.ravel()); whole.loops.foreach_set("vertex_index", LV.astype(np.int32)); whole.polygons.foreach_set("loop_start", (np.arange(nf) * 3).astype(np.int32))
for m in mats: whole.materials.append(m)
whole.polygons.foreach_set("material_index", PM.astype(np.int32)); whole.update(calc_edges=True); whole.normals_split_custom_set(LN)
whole.color_attributes.active_color = whole.color_attributes.new("Light", "FLOAT_COLOR", "CORNER"); whole = bpy.data.objects.new("whole", whole); scene.collection.objects.link(whole)
assert len(whole.data.loops) == len(LV)
print("merged", round(time.time() - T0), "s", flush=True)
scene.render.engine = "CYCLES"; scene.cycles.device = "CPU"; scene.cycles.samples = SAMPLES; scene.cycles.max_bounces = 4; scene.cycles.diffuse_bounces = 3
scene.render.bake.use_pass_direct = scene.render.bake.use_pass_indirect = True; scene.render.bake.use_pass_color = False; scene.render.bake.target = "VERTEX_COLORS"
world = bpy.data.worlds.new("W"); scene.world = world; world.use_nodes = True; bg = next(n for n in world.node_tree.nodes if n.type == "BACKGROUND")
glow = {}
for m in bpy.data.materials:
    b = next((n for n in m.node_tree.nodes if n.type == "BSDF_PRINCIPLED"), None) if m.node_tree else None
    if b and b.inputs["Emission Strength"].default_value > 0: glow[m.name] = (b.inputs["Emission Strength"], b.inputs["Emission Strength"].default_value)
    if b and b.inputs["Metallic"].default_value > .3: b.inputs["Metallic"].default_value = .3  # metals still bounce a little light
    if m.name in ("M_PawnGlass", "M_PawnSkyGlass", "M_PawnGlassEdge") and b: b.inputs["Alpha"].default_value = .06


def light(kind, at, power, size=.09, rot=None, colour=(1, 1, 1), shape=None):
    d = bpy.data.lights.new("L", kind); d.energy = power; d.color = colour
    if kind == "POINT": d.shadow_soft_size = size
    if kind == "SPOT": d.shadow_soft_size = size; d.spot_size = math.radians(150); d.spot_blend = .6
    if kind == "AREA": d.shape = "RECTANGLE"; d.size, d.size_y = shape
    o = bpy.data.objects.new("L", d); o.location = at; scene.collection.objects.link(o)
    if rot: o.rotation_euler = rot
    return o


def bake(which):
    for o in [o for o in bpy.data.objects if o.type == "LIGHT"]: bpy.data.objects.remove(o)
    bg.inputs[1].default_value = 0
    for name, (s, v) in glow.items(): s.default_value = 0
    if which < 2:
        for e in items:
            if "light" in e and (e["light"]["circuit"] == "shop") == (which == 0):
                at = Vector(e["pos"]) + Vector(e["light"]["offset"]); light("SPOT", at + Vector((0, 0, -.12)), 62, .07); light("POINT", at + Vector((0, 0, -.2)), 5, .1)
        if which == 0:
            for name in ("M_PawnLumi", "M_PawnDialGlow"):
                if name in glow: glow[name][0].default_value = glow[name][1]
        else: light("POINT", (-1.65, 8.78, 1.12), 6, .05)  # desk lamp
    else:
        bg.inputs[1].default_value = .012
        light("AREA", (-1.3, -1.5, 2.4), 60, rot=(math.radians(78), 0, 0), shape=(4.6, 1.6)).rotation_euler = (math.radians(68), 0, 0)   # street lamp and neon through the window
        light("AREA", (2.2, -1.2, 2.2), 14, shape=(1.2, 1.4)).rotation_euler = (math.radians(70), 0, 0)
        light("AREA", (1.2, 3.1, 5.4), 34, shape=(1.2, 1.4))                      # sky above the skylight
        light("POINT", (2.75, 11.9, 2.3), 24, .2)                                # alley lamp through the bars of the back door
    whole.select_set(True); bpy.context.view_layer.objects.active = whole
    bpy.ops.object.bake(type="DIFFUSE")
    a = np.empty(len(whole.data.loops) * 4, np.float32); whole.data.color_attributes["Light"].data.foreach_get("color", a); a = a.reshape(-1, 4)[:, :3].mean(1)
    print("baked", which, "mean", round(float(a.mean()), 3), round(time.time() - T0), "s", flush=True)
    return a


CACHE = ROOT + "/Web/build/light_%d.npz" % SAMPLES  # packing again must not cost another bake; "bake" forces one
if os.path.exists(CACHE) and "bake" not in sys.argv and np.load(CACHE)["n"] == len(LV): L = list(np.load(CACHE)["L"])
else: L = [bake(k) for k in range(3)]; np.savez_compressed(CACHE, L=np.array(L, np.float32), n=len(LV))


def smooth(q, n, light3):
    """Corners that share a place and a facing share their light; then a light blur over the faces hides the grain."""
    key = np.concatenate([np.round(q * 500), np.round(n * 3)], 1).astype(np.int64)
    _, inv = np.unique(key, axis=0, return_inverse=True); inv = inv.ravel(); cnt = np.bincount(inv).astype(np.float32)
    for _ in range(3):
        m = np.stack([np.bincount(inv, light3[:, c]) for c in range(3)], 1) / cnt[:, None]; light3 = m[inv]
        f = light3.reshape(-1, 3, 3).mean(1, keepdims=True); light3 = (light3.reshape(-1, 3, 3) * .55 + f * .45).reshape(-1, 3)
    m = np.stack([np.bincount(inv, light3[:, c]) for c in range(3)], 1) / cnt[:, None]
    return m[inv]


K = Packer(MATS, p.ALPHA, scale=2600); meta = K.meta
meta.update({"samples": SAMPLES, "movers": {}, "lamps": [], "ways": {k: {"at": v["inside"]} for k, v in p.ROUTES.items()}})
static, at = {}, 0
L = np.stack(L, 1)
for (e, _), I in zip(objs, Info):
    q, n, uv = I["q"], I["n"], I["uv"]; C = smooth(q, n, L[at:at + len(q)]); at += len(q); uv = uv - np.round(np.median(uv, 0)); lm = np.repeat(I["mat"], 3)
    moving = "move" in e or "rides_on" in e or e.get("loot") or e["id"].startswith("lamp_")
    if not moving: M = I["M"]; q = q @ M[:3, :3].T + M[:3, 3]; n = n @ M[:3, :3].T
    parts = {} if moving else static
    for s in np.unique(lm):
        w = lm == s; slot = mats[s]; parts.setdefault(slot.name.split(".")[0][2:], []).append((q[w], n[w], uv[w], C[w]))
    if moving:
        g = K.add(parts); meta["movers"][e["id"]] = {"at": [round(v, 4) for v in e["pos"]], "yaw": e["yaw"], "move": e.get("move"), "on": e.get("rides_on"), "loot": bool(e.get("loot")), "groups": g}
    if "light" in e: meta["lamps"].append({"id": e["id"], "at": (Vector(e["pos"]) + Vector(e["light"]["offset"]))[:], "circuit": 1 if e["light"]["circuit"] == "shop" else 2})
meta["groups"] = K.add(static); mb = K.save(OUT + "/room")
print("ROOM", mb, "MB", "triangles", sum(g["ni"] for g in meta["groups"]) // 3, "+", sum(g["ni"] for m in meta["movers"].values() for g in m["groups"]) // 3, "groups", len(meta["groups"]), round(time.time() - T0), "s")
