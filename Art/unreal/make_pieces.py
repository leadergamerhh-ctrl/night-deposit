"""Writes the models of the Unreal street test into Art/unreal:  Art/bl unreal/make_pieces.py [name ...]
Without Art/bl, with Blender itself:  blender -b -P Art/unreal/make_pieces.py -- SM_Sedan_Body ...   (cars alone need nothing else; houses and streets also need Pillow)
Only what Content/Python/nr_plan.py places or the code shows. manifest.json carries the facts that are checked after the import."""
import json
import math
import os
import sys
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); OUT = os.path.join(ROOT, "Art", "unreal")
sys.path[:0] = [ROOT + "/Art", ROOT + "/Art/kit", ROOT + "/Web", ROOT + "/Content/Python"]
import bpy  # before bmesh, which comes with it
import bmesh
import numpy as np
NAMES = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]
CARS = ("SM_Sedan_Body", "SM_Sedan_Maroon", "SM_Taxi_Body", "SM_PoliceCar_Body", "SM_DeliveryTruck_Body", "SM_Wheel_Sedan", "SM_Wheel_Truck", "SM_Wheel_TruckDual")
ALONE = bool(NAMES) and set(NAMES) <= set(CARS)
if NAMES: sys.modules.setdefault("PIL", type(sys)("PIL")); sys.modules["PIL"].Image = None  # no model paints a picture
if not ALONE: import export_district as city  # the browser builds the same district; its corners, side streets and house names are made there
import nr_plan
from nr_mesh import MATS

bpy.ops.wm.read_factory_settings(use_empty=True)


def rain():
    """Three open tubes round the eye. Every streak keeps its size on each of them."""
    m, n = bpy.data.meshes.new("SM_Rain"), 24
    v, f, uv = [], [], []
    for r, wide in ((2.2, 3), (5.0, 5), (10.0, 8)):
        i = len(v)
        for k in range(n + 1):
            a = 2 * math.pi * k / n
            v += [(r * math.cos(a), r * math.sin(a), z) for z in (-6, 6)]
        for k in range(n):
            f.append((i + 2 * k, i + 2 * k + 2, i + 2 * k + 3, i + 2 * k + 1))
            uv += [(wide * k / n, 0), (wide * (k + 1) / n, 0), (wide * (k + 1) / n, 1.5), (wide * k / n, 1.5)]  # M_NR_Rain repeats this 3 and 2.2 times
    m.from_pydata(v, [], f)
    m.materials.append(bpy.data.materials.new("M_Rain"))
    m.uv_layers.new(name="UVMap").data.foreach_set("uv", [c for p in uv for c in p])
    return bpy.data.objects.new("SM_Rain", m)


def plain(o, name):
    """The finished shape as one mesh of its own, without what nobody can see from the street."""
    dg = bpy.context.evaluated_depsgraph_get()
    me = bpy.data.meshes.new_from_object(o.evaluated_get(dg), preserve_all_data_layers=True, depsgraph=dg)
    bm = bmesh.new(); bm.from_mesh(me)
    if name.startswith(("SM_Street", "SM_Inter", "SM_Junction", "SM_Alley_")):  # sewers under the grates
        floor = -.3 if "Alley" in name else -.4
        bmesh.ops.delete(bm, geom=[f for f in bm.faces if f.calc_center_median().z < floor], context="FACES")
    if not ALONE and name in city.DOORS:
        x0, x1, y0, y1, z0, z1 = city.DOORS[name]
        bmesh.ops.delete(bm, geom=[f for f in bm.faces if all(x0 < v.co.x < x1 and y0 < v.co.y < y1 and z0 - .02 < v.co.z < z1 + .02 for v in f.verts)], context="FACES")
    bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context="VERTS")  # points without a face would count for the size of the model
    bm.to_mesh(me); bm.free()
    used = np.empty(len(me.polygons), np.int32); me.polygons.foreach_get("material_index", used)
    keep = sorted(set(used.tolist())); slots = [me.materials[i] for i in keep]  # empty slots would each ask for a material
    me.materials.clear(); [me.materials.append(s) for s in slots]
    me.polygons.foreach_set("material_index", np.searchsorted(keep, used).astype(np.int32)); me.update()
    for l in [l for l in me.uv_layers if l.name != me.uv_layers[0].name]: me.uv_layers.remove(l)
    while me.color_attributes: me.color_attributes.remove(me.color_attributes[0])
    q = bpy.data.objects.new("piece", me); bpy.context.scene.collection.objects.link(q)
    return q


def export(q, name):
    q.name = name; q.data.name = name
    for m in q.data.materials:  # Unreal takes the pictures from the manifest; a picture named in the file would bring the folders of this computer with it
        if m.node_tree: [m.node_tree.nodes.remove(x) for x in [x for x in m.node_tree.nodes if x.type == "TEX_IMAGE"]]
    bpy.ops.object.select_all(action="DESELECT"); q.select_set(True); bpy.context.view_layer.objects.active = q
    # the same settings as Art/build_assets.py: Z up and Y forward are the axes Unreal converts to, only Y gets mirrored
    bpy.ops.export_scene.fbx(filepath=f"{OUT}/{name}.fbx", use_selection=True, object_types={"MESH"}, mesh_smooth_type="FACE", axis_forward="Y", axis_up="Z", path_mode="STRIP", bake_anim=False)
    me = q.data; me.calc_loop_triangles()
    v = np.empty(len(me.vertices) * 3, np.float32); me.vertices.foreach_get("co", v); v = v.reshape(-1, 3)
    return {"tris": len(me.loop_triangles), "lo": [round(float(c), 4) for c in v.min(0)], "hi": [round(float(c), 4) for c in v.max(0)], "materials": [m.name.split(".")[0] for m in me.materials], "bytes": os.path.getsize(f"{OUT}/{name}.fbx")}


src = {} if ALONE else city.sources()
from kit import vehicles  # noqa: E402
for o in vehicles.assets(): src.setdefault(o.name.split(".")[0], o)
for n in CARS: src[n] = src.get(n) or bpy.data.objects[n]
src["SM_Rain"] = rain()
want = sorted(nr_plan.models() | set(CARS) | {"SM_Rain"})
if not ALONE and set(want) - set(src): sys.exit("Nobody makes: " + ", ".join(sorted(set(want) - set(src))))
path, only = f"{OUT}/manifest.json", set(NAMES)
was = json.load(open(path)) if only and os.path.exists(path) else {}; old = was.get("meshes", {})
info = {}
for n in want:
    if only and n not in only and n in old: info[n] = old[n]; continue
    if src[n].name not in bpy.context.scene.collection.all_objects: bpy.context.scene.collection.objects.link(src[n])
    q = plain(src[n], n); keep = src[n].name; src[n].name = "old"; info[n] = export(q, n); bpy.data.objects.remove(q); src[n].name = keep
    print(f"{n:26} {info[n]['tris']:7} triangles {info[n]['bytes'] / 1e6:6.2f} MB", flush=True)
mats = {}
for k in sorted({m for v in info.values() for m in v["materials"]} - {"M_Rain"}):
    if ALONE and k in was.get("materials", {}): mats[k] = was["materials"][k]; continue
    d = mats[k] = dict(zip(("texture", "color", "roughness", "metallic", "glow"), MATS[k[2:]]))
    m = bpy.data.materials.get(k); a = next((x.inputs["Alpha"].default_value for x in m.node_tree.nodes if x.type == "BSDF_PRINCIPLED"), 1)
    if a < 1: d["alpha"] = round(a, 3)
for f in os.listdir(OUT):  # nothing stays behind that no list names
    if f.endswith(".fbx") and f[:-4] not in info: os.remove(f"{OUT}/{f}")
json.dump({"meshes": info, "materials": mats}, open(path, "w"), indent=1)
print("PIECES OK", len(info), "models", round(sum(v["bytes"] for v in info.values()) / 1e6, 1), "MB", len(mats), "materials")
