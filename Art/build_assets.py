"""Exports everything Unreal imports into Art/export:  Art/bl build_assets.py [kit module | asset names]
With no names it writes every asset. The manifest carries the facts Content/Python/nr_setup.py checks after importing."""
import json
import os
import shutil
import subprocess
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
import numpy as np
from mathutils import Matrix
import nr_textures
import registry
from nr_mesh import HERE, MATS, Mesh

OUT, VOICE = os.path.join(HERE, "export"), os.path.join(HERE, "..", "Web", "data", "voice")
names = {a for a in sys.argv[1:] if a.startswith(("SM_", "SK_"))}
module = next((a for a in sys.argv[1:] if a not in names), None)
if not os.path.exists(f"{HERE}/textures/T_Brick_C.png"):
    nr_textures.build(f"{HERE}/textures")
bpy.ops.wm.read_factory_settings(use_empty=True)
os.makedirs(f"{OUT}/voice", exist_ok=True)


def facts(o, meshes, rig):
    """Bounds in metres, before Unreal mirrors Y. A rig is measured in its rest pose, as Unreal measures it."""
    if rig:
        o.data.pose_position = "REST"
    dg, tris, slots, pts = bpy.context.evaluated_depsgraph_get(), 0, [], []
    for x in meshes:
        e = x.evaluated_get(dg).to_mesh(); e.calc_loop_triangles(); tris += len(e.loop_triangles)
        slots += [m.name for m in x.data.materials if m.name not in slots]
        v = np.empty(len(e.vertices) * 3, np.float32); e.vertices.foreach_get("co", v)
        M = np.array(x.matrix_world); pts.append(v.reshape(-1, 3) @ M[:3, :3].T + M[:3, 3])
    if rig:
        o.data.pose_position = "POSE"
    p = np.concatenate(pts); lo, hi = p.min(0), p.max(0)
    out = {"tris": tris, "size_m": [round(float(v), 2) for v in hi - lo], "lo": [round(float(v), 4) for v in lo], "hi": [round(float(v), 4) for v in hi], "materials": slots, "rigged": rig}
    if rig:
        fps = bpy.context.scene.render.fps
        out["clips"] = {a.name: round((a.frame_range[1] - a.frame_range[0]) / fps, 3) for a in bpy.data.actions}
        out["bones"] = [b.name for b in o.data.bones]
    return out


def shell():
    """What the shop room lacks from outside: brick skins with the back door let in, a roof round the skylight, a lamp over the door. Same origin as the room."""
    from kit import buildings, ground, pawnshop as p  # the first two register the outdoor materials
    m, X, Y0, Y1 = Mesh("SM_Pawn_Shell"), p.W / 2, -.72, p.D + .1
    x, y, hx, hy = p.SKY; hx += .1; hy += .1; a, b = p.BACK_DOOR_X - .56, p.BACK_DOOR_X + .56; top, para = 4.06, 4.5
    for s in (-1, 1):
        x0, x1 = sorted((s * (X + .1), s * (X + .32))); m.box(x0, x1, Y0, Y1 + .22, -.2, para, "GndBrickWet"); m.box(x0 - .04, x1 + .04, Y0 - .04, Y1 + .26, para, para + .08, "GndKerb")
    for x0, x1, z0 in ((-X - .1, a, -.2), (b, X + .1, -.2), (a, b, 2.2)):
        m.box(x0, x1, Y1, Y1 + .22, z0, para, "GndBrickWet")
    m.box(a - .12, b + .12, Y1 + .2, Y1 + .26, 2.2, 2.42, "GndKerb"); m.box(a, b, Y1, Y1 + .3, -.2, .0, "GndKerb")
    m.box(-X - .1, X + .1, Y0, Y0 + .1, 3.2, para, "GndBrickWet")
    for y0, y1 in ((Y0 - .04, Y0 + .26), (Y1 - .04, Y1 + .26)):
        m.box(-X - .06, X + .06, y0, y1, para, para + .08, "GndKerb")
    for x0, x1, y0, y1 in ((-X - .1, x - hx, Y0, Y1), (x + hx, X + .1, Y0, Y1), (x - hx, x + hx, Y0, y - hy), (x - hx, x + hx, y + hy, Y1)):
        m.box(x0, x1, y0, y1, 3.84, top, "GndRoof")
    c, y = p.BACK_DOOR_X, Y1 + .22
    m.tube([(c, y, 2.72), (c, y + .16, 2.84), (c, y + .34, 2.80)], .014, "GndIron", 8); m.lathe([(.05, .0), (.05, .02)], "GndIron", (c, y + .01, 2.70), 12)
    m.lathe([(.17, -.12), (.165, -.10), (.06, .0), (.03, .05)], "GndIron", (c, y + .34, 2.78), 20, caps=False); m.lathe([(.012, -.115), (.034, -.085), (.034, -.06), (.02, -.02)], "BldBulb", (c, y + .34, 2.78), 12)
    return m.finish()


def export(name, o, group, rig):
    if rig:  # bake metres to centimetres into the data: any scale left on the armature would end up on Unreal's root bone
        for d in [o.data] + [x.data for x in group if x.type == "MESH"]:
            d.transform(Matrix.Scale(100, 4))
        o.name = "Armature"  # Unreal drops an object of this name; any other becomes an extra root bone
    bpy.context.scene.unit_settings.scale_length = .01 if rig else 1
    bpy.ops.object.select_all(action="DESELECT")
    for x in group:
        x.select_set(True)
    bpy.context.view_layer.objects.active = o
    # Z up and Y forward are the axes Unreal converts to, so the file goes in as it is and only Y gets mirrored.
    bpy.ops.export_scene.fbx(filepath=f"{OUT}/{name}.fbx", use_selection=True, object_types={"MESH", "ARMATURE", "EMPTY"}, use_mesh_modifiers=True, mesh_smooth_type="FACE",
                             axis_forward="Y", axis_up="Z", path_mode="STRIP", add_leaf_bones=False, bake_anim=rig, bake_anim_use_all_actions=rig, bake_anim_use_nla_strips=False,
                             bake_anim_simplify_factor=0.0)  # simplifying the keys makes planted feet slide
    o.name = name


def picture(name, a):
    """Saves an array of 0..1 values, height x width x 3."""
    h, w = a.shape[:2]; im = bpy.data.images.new(name, w, h); im.file_format = "PNG"; im.filepath_raw = f"{OUT}/{name}.png"
    im.pixels.foreach_set(np.dstack([a[::-1], np.ones((h, w))]).astype(np.float32).ravel()); im.save(); bpy.data.images.remove(im)


def small_textures():
    """Neutral maps for untextured materials, and falling rain: streaks that tile both ways."""
    for k, c in (("C", (1, 1, 1)), ("R", (1, 1, 1)), ("N", (.5, .5, 1))):
        picture(f"T_Flat_{k}", np.ones((8, 8, 3)) * c)
    r, a = np.random.default_rng(1947), np.zeros((512, 512))
    for _ in range(230):
        x, y, n, v = r.integers(512), r.integers(512), int(r.uniform(26, 90)), r.uniform(.15, 1) ** 1.6
        for k in range(n):
            a[(y + k) % 512, x] = max(a[(y + k) % 512, x], v * np.sin(np.pi * (k + 1) / (n + 1)) ** .7)
    picture("T_Rain", np.repeat(np.maximum(a, .45 * np.maximum(np.roll(a, 1, 1), np.roll(a, -1, 1)))[..., None], 3, 2))


def voices():
    """Unreal reads WAV but not MP3."""
    done = [f for f in sorted(os.listdir(VOICE)) if f.endswith(".mp3")] if os.path.isdir(VOICE) else []
    if done and not shutil.which("ffmpeg"):
        print("VOICES skipped: ffmpeg is not installed"); return
    for f in done:
        subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", f"{VOICE}/{f}", "-ac", "1", "-ar", "44100", "-c:a", "pcm_s16le", "-map_metadata", "-1", "-bitexact", f"{OUT}/voice/{f[:-4]}.wav"], check=True)
    print("VOICES", len(done))


info, scaled, written = {}, False, 0
found = registry.collect(module)
if module in (None, "pawnshop"):
    found["SM_Pawn_Shell"] = shell()
for name, o in found.items():
    group, rig = [o] + list(o.children_recursive), o.type == "ARMATURE"
    info[name] = facts(o, [x for x in group if x.type == "MESH"], rig)
    if names and name not in names:
        continue
    if rig and not scaled:  # the rigs share their actions, so the keys are scaled once
        for fc in (fc for a in bpy.data.actions for l in a.layers for s in l.strips for b in s.channelbags for fc in b.fcurves if fc.data_path.endswith(".location")):
            q = np.empty(len(fc.keyframe_points) * 2, np.float32); fc.keyframe_points.foreach_get("co", q); q[1::2] *= 100; fc.keyframe_points.foreach_set("co", q); fc.update()
        scaled = True
    export(name, o, group, rig); written += 1
if names - set(info):
    sys.exit("No such asset: " + ", ".join(sorted(names - set(info))))
small_textures(); voices()
mats = {}
for k, v in MATS.items():
    mats["M_" + k] = d = dict(zip(("texture", "color", "roughness", "metallic", "glow"), v))
    m = bpy.data.materials.get("M_" + k); a = next((n.inputs["Alpha"].default_value for n in m.node_tree.nodes if n.type == "BSDF_PRINCIPLED"), 1) if m else 1
    if a < 1:
        d["alpha"] = round(a, 3)  # glass: see-through and two-sided in Unreal
path = f"{OUT}/manifest.json"
if module and os.path.exists(path):  # exporting one family must not drop the rest of the manifest
    old = json.load(open(path)); info, mats = {**old["meshes"], **info}, {**old["materials"], **mats}
json.dump({"meshes": info, "materials": mats}, open(path, "w"), indent=1)
print("\n".join(f"{k:26} {v['tris']:7} tris  {v['size_m']}{'  rigged' if v['rigged'] else ''}" for k, v in info.items() if not names or k in names))
print("EXPORT OK", written, "written, manifest lists", len(info))
