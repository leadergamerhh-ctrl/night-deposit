"""One-metre cube and a two-metre bending post, exported three ways, to settle scale and axes once.
cd Art && ./bl pipeline_proof.py          writes all of it
cd Art && ./bl pipeline_proof.py cm       only the post in centimetres. That is how build_assets.py exports people, so this is the file that has to pass in Unreal"""
import math
import os
import sys
import bpy
from mathutils import Matrix
ONLY = set(sys.argv[1:])
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "proof")
SET = dict(use_selection=True, axis_forward="-Y", axis_up="Z", mesh_smooth_type="FACE", add_leaf_bones=False, path_mode="STRIP")
bpy.ops.wm.read_factory_settings(use_empty=True)
os.makedirs(OUT, exist_ok=True)
bpy.ops.mesh.primitive_cube_add(size=1, location=(0, 0, .5)); cube = bpy.context.object; cube.name = "SM_ProofCube"
bpy.ops.object.transform_apply(location=True)
if not ONLY: bpy.ops.export_scene.fbx(filepath=f"{OUT}/SM_ProofCube.fbx", object_types={"MESH"}, bake_anim=False, **SET)
bpy.data.objects.remove(cube)

# Unreal drops an armature object called exactly "Armature", so "root" stays the real root bone.
bpy.ops.object.armature_add(enter_editmode=True); rig = bpy.context.object; rig.name = "Armature"
eb = rig.data.edit_bones; eb.remove(eb[0])
prev = None
for name, a, b in (("root", 0, .2), ("lower", .2, 1), ("upper", 1, 2)):
    e = eb.new(name); e.head, e.tail, e.parent = (0, 0, a), (0, 0, b), prev; prev = e
bpy.ops.object.mode_set(mode="OBJECT")
bpy.ops.mesh.primitive_cylinder_add(radius=.12, depth=2, vertices=16, location=(0, 0, 1)); post = bpy.context.object; post.name = "SK_Proof"
bpy.ops.object.transform_apply(location=True)
bpy.ops.object.mode_set(mode="EDIT"); bpy.ops.mesh.select_all(action="SELECT")
for z in [i / 10 for i in range(1, 20)]:
    bpy.ops.mesh.select_all(action="SELECT"); bpy.ops.mesh.bisect(plane_co=(0, 0, z), plane_no=(0, 0, 1))
bpy.ops.object.mode_set(mode="OBJECT")
groups = {n: post.vertex_groups.new(name=n) for n in ("root", "lower", "upper")}
for v in post.data.vertices:
    t = min(1, max(0, (v.co.z - .8) / .4)); groups["upper"].add([v.index], t, "REPLACE"); groups["lower"].add([v.index], 1 - t, "REPLACE")
post.parent = rig; post.modifiers.new("rig", "ARMATURE").object = rig
sc = bpy.context.scene; sc.render.fps, sc.frame_start, sc.frame_end = 30, 1, 31
pb = rig.pose.bones["upper"]; pb.rotation_mode = "XYZ"
for f, a in ((1, 0), (16, 50), (31, 0)):
    pb.rotation_euler = (math.radians(a), 0, 0); pb.keyframe_insert("rotation_euler", frame=f)
rig.animation_data.action.name = "A_ProofBend"
bpy.ops.object.select_all(action="SELECT"); bpy.context.view_layer.objects.active = rig
for tag, opt in (("none", "FBX_SCALE_NONE"), ("all", "FBX_SCALE_ALL")):
    if not ONLY: bpy.ops.export_scene.fbx(filepath=f"{OUT}/SK_Proof_{tag}.fbx", object_types={"MESH", "ARMATURE"}, bake_anim=True, bake_anim_use_nla_strips=False, bake_anim_use_all_actions=False, apply_scale_options=opt, **SET)
# The same post with metres turned into centimetres in the data itself, in a scene that counts in centimetres: nothing is left to scale. Same settings as export() in build_assets.py.
for x in (rig.data, post.data): x.transform(Matrix.Scale(100, 4))
sc.unit_settings.scale_length = .01
bpy.ops.export_scene.fbx(filepath=f"{OUT}/SK_Proof_cm.fbx", object_types={"MESH", "ARMATURE"}, bake_anim=True, bake_anim_use_nla_strips=False, bake_anim_use_all_actions=True, bake_anim_simplify_factor=0.0, **{**SET, "axis_forward": "Y"})
# Read one back: a wrong weight or lost animation shows up here, before Unreal ever sees it. Tools/check_street.py reads the numbers in all three.
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=f"{OUT}/SK_Proof_cm.fbx")
m = next(o for o in bpy.data.objects if o.type == "MESH"); r = next(o for o in bpy.data.objects if o.type == "ARMATURE")
def top(frame):
    bpy.context.scene.frame_set(frame); e = m.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh()
    return max((m.matrix_world @ v.co for v in e.vertices), key=lambda p: p.z)
a, b = top(1), top(16)
assert [x.name for x in r.data.bones] == ["root", "lower", "upper"], "bones"
assert abs(a.z - 2) < .01 and b.z < 1.9, ("bend", a, b)
print("PROOF OK height %.3f m, bent top %.3f m" % (a.z, b.z))
