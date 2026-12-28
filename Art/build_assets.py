"""Export assets for Unreal:  python Art/build_assets.py [kit module]"""
import json
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
import nr_textures
import registry
from nr_mesh import HERE, MATS

OUT, only = os.path.join(HERE, "export"), sys.argv[1] if len(sys.argv) > 1 else None
if not os.path.exists(f"{HERE}/textures/T_Brick_C.png"):
    nr_textures.build(f"{HERE}/textures")
bpy.ops.wm.read_factory_settings(use_empty=True)
os.makedirs(OUT, exist_ok=True)
info = {}
for name, o in registry.collect(only).items():
    group = [o] + list(o.children_recursive)
    meshes = [x for x in group if x.type == "MESH"]
    bpy.ops.object.select_all(action="DESELECT")
    for x in group:
        x.select_set(True)
    bpy.context.view_layer.objects.active = o
    rig = o.type == "ARMATURE"
    if rig:
        o.name = "Armature"  # Unreal drops an object of this name; any other becomes an extra root bone
    bpy.ops.export_scene.fbx(filepath=f"{OUT}/{name}.fbx", use_selection=True, object_types={"MESH", "ARMATURE", "EMPTY"}, use_mesh_modifiers=True, mesh_smooth_type="FACE",
                             axis_forward="-Y", axis_up="Z", path_mode="STRIP", add_leaf_bones=False, bake_anim=rig, bake_anim_use_all_actions=rig, bake_anim_use_nla_strips=False,
                             bake_anim_simplify_factor=0.0)  # simplifying the keys makes planted feet slide
    o.name = name
    dg, tris, mats = bpy.context.evaluated_depsgraph_get(), 0, []
    lo, hi = [9e9] * 3, [-9e9] * 3
    for x in meshes:
        ev = x.evaluated_get(dg); e = ev.to_mesh(); e.calc_loop_triangles(); tris += len(e.loop_triangles)
        mats += [m.name for m in x.data.materials if m.name not in mats]
        for v in e.vertices:
            p = x.matrix_world @ v.co
            lo, hi = [min(a, b) for a, b in zip(lo, p)], [max(a, b) for a, b in zip(hi, p)]
    info[name] = {"tris": tris, "size_m": [round(b - a, 2) for a, b in zip(lo, hi)], "materials": mats, "rigged": rig}
if not only:  # a partial export must not drop the rest of the manifest
    mats = {"M_" + k: dict(zip(("texture", "color", "roughness", "metallic", "glow"), v)) for k, v in MATS.items()}
    json.dump({"meshes": info, "materials": mats}, open(f"{OUT}/manifest.json", "w"), indent=1)
print("\n".join(f"{k:26} {v['tris']:7} tris  {v['size_m']}{'  rigged' if v['rigged'] else ''}" for k, v in info.items()))
