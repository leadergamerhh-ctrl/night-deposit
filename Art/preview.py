"""Quick look at one asset:  python Art/preview.py <kit module|base> <asset> <out.png> [yaw] [pitch] [zoom] [width] [frame] [action]
yaw 0 looks at the front (-Y side), 90 at the right (+X) side. Only two previews render at once, to be kind to the CPU."""
import fcntl
import math
import os
import sys
import time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
from mathutils import Vector as V
import registry

a = sys.argv[1:] + [None] * 9
mod, name, out = a[0], a[1], os.path.abspath(a[2])
yaw, pitch, zoom, W = float(a[3] or 25), float(a[4] or 12), float(a[5] or 1), int(a[6] or 640)
bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene
objs = registry.collect(None if mod == "base" else mod)
if name not in objs:
    sys.exit("no such asset; have: " + ", ".join(objs))
o = objs.pop(name)
for x in objs.values():
    for c in [x] + list(x.children_recursive):
        c.hide_render = True
if a[8] and o.type == "ARMATURE":
    o.animation_data_create(); act = bpy.data.actions[a[8]]; o.animation_data.action = act
    if hasattr(o.animation_data, "action_slot") and act.slots: o.animation_data.action_slot = act.slots[0]
sc.frame_set(int(a[7] or 1))
dg, pts = bpy.context.evaluated_depsgraph_get(), []
for x in [o] + list(o.children_recursive):
    if x.type == "MESH":
        ev = x.evaluated_get(dg); pts += [x.matrix_world @ v.co for v in ev.to_mesh().vertices]
lo, hi = V([min(p[i] for p in pts) for i in range(3)]), V([max(p[i] for p in pts) for i in range(3)])
mid, rad = (lo + hi) / 2, (hi - lo).length / 2
y, p = math.radians(yaw), math.radians(pitch)
d = V((math.sin(y) * math.cos(p), -math.cos(y) * math.cos(p), math.sin(p)))
c = bpy.data.objects.new("c", bpy.data.cameras.new("c")); sc.collection.objects.link(c); sc.camera = c
c.data.lens, c.data.clip_start = 50, .001
c.location = mid + d * rad * 3.0 / zoom; c.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler()
bpy.ops.mesh.primitive_plane_add(size=rad * 60, location=(mid.x, mid.y, lo.z - rad * .002))
g = bpy.data.materials.new("floor"); g.use_nodes = True; g.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (.09, .095, .105, 1); g.node_tree.nodes["Principled BSDF"].inputs["Roughness"].default_value = .35
bpy.context.object.data.materials.append(g)
for ang, h, e, col, s in ((-50, 1.4, 55, (1, .86, .7), 1.2), (60, .8, 22, (.55, .7, 1), 1.6), (170, 1.6, 60, (.7, .82, 1), 1.0)):
    q = y + math.radians(ang); L = bpy.data.lights.new("l", "AREA"); L.energy, L.color, L.size = e * rad * rad, col, s * rad
    lo_ = bpy.data.objects.new("l", L); lo_.location = mid + V((math.sin(q) * 2.4, -math.cos(q) * 2.4, h * 1.5)) * rad
    lo_.rotation_euler = (mid - lo_.location).to_track_quat("-Z", "Y").to_euler(); sc.collection.objects.link(lo_)
w = bpy.data.worlds.new("w"); sc.world = w; w.use_nodes = True; w.node_tree.nodes["Background"].inputs[0].default_value = (.05, .06, .08, 1)
r = sc.render; r.engine = "CYCLES"; r.resolution_x, r.resolution_y, r.filepath = W, int(W * .75), out
r.threads_mode, r.threads = "FIXED", 2
sc.cycles.samples, sc.cycles.use_denoising, sc.cycles.max_bounces = 20, True, 4
sc.view_settings.view_transform = "AgX"; sc.view_settings.look = "AgX - Medium High Contrast"
while True:  # wait for one of two render slots
    for i in (0, 1):
        f = open(f"/tmp/nr_render_{i}.lock", "w")
        try:
            fcntl.flock(f, fcntl.LOCK_EX | fcntl.LOCK_NB); break
        except BlockingIOError:
            f.close(); f = None
    if f: break
    time.sleep(.5)
bpy.ops.render.render(write_still=True)
