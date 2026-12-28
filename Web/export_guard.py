"""Packs the watchman and the police detective, with their animations, for the browser playtest.   Art/bl ../Web/export_guard.py"""
import json
import os
import sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path[:0] = [ROOT + "/Art", ROOT + "/Art/kit"]
import bpy  # noqa: E402
import numpy as np  # noqa: E402
bpy.ops.wm.read_factory_settings(use_empty=True)
from kit import characters as c  # noqa: E402
from nr_mesh import MATS  # noqa: E402
made = {o.name: o for o in c.assets(("SK_Guard", "SK_Detective"))}
for name in ("SK_Guard", "SK_Detective"):
    rig = made[name]; mesh = rig.children[0]
    d = mesh.modifiers.new("d", "DECIMATE"); tris = sum(len(q.vertices) - 2 for q in mesh.data.polygons); d.ratio = min(1, 24000 / tris)
    bpy.ops.object.select_all(action="DESELECT"); mesh.select_set(True); bpy.context.view_layer.objects.active = mesh; bpy.ops.object.modifier_move_to_index(modifier="d", index=0); bpy.ops.object.modifier_apply(modifier="d")
    for m in mesh.data.materials:  # flat colours travel; the playtest rebuilds materials from the names
        for n in [n for n in m.node_tree.nodes if n.type == "TEX_IMAGE"]: m.node_tree.nodes.remove(n)
    rig.select_set(True); bpy.context.view_layer.objects.active = rig
    bpy.ops.export_scene.gltf(filepath=f"{ROOT}/Web/data/{name}.glb", use_selection=True, export_format="GLB", export_animations=True, export_animation_mode="ACTIONS", export_force_sampling=True, export_frame_step=2, export_yup=True, export_skins=True, export_morph=False, export_optimize_animation_size=True)
    print("GUARD", name, tris, "->", sum(len(q.vertices) - 2 for q in mesh.data.polygons), [m.name for m in mesh.data.materials], os.path.getsize(f"{ROOT}/Web/data/{name}.glb") // 1000, "KB", flush=True)
json.dump({m: dict(zip(("tex", "c", "r", "m", "g"), MATS[m])) for m in MATS if m.startswith("Ch_")}, open(ROOT + "/Web/data/people.json", "w"))
print("ACTIONS", [a.name for a in bpy.data.actions])
