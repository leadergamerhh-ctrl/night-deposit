"""Packs the gadgets, tools and Wren's gloved hands for the browser playtest.   Art/bl ../Web/export_gear.py"""
import math
import os
import sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path[:0] = [ROOT + "/Web", ROOT + "/Art", ROOT + "/Art/kit"]
import bpy  # noqa: E402
from mathutils import Matrix, Vector as V  # noqa: E402
bpy.ops.wm.read_factory_settings(use_empty=True)
from kit import gadgets, characters  # noqa: E402,F401
from nr_mesh import MATS, Mesh  # noqa: E402
from packer import Packer, corners  # noqa: E402
K = Packer(MATS); K.meta["items"] = {}
MATS["Glove"] = (None, (.030, .016, .010), .42, 0, 0); MATS["Sleeve"] = (None, (.052, .046, .040), .95, 0, 0); MATS["Cuff"] = (None, (.33, .31, .27), .85, 0, 0)


def capsules(name, parts, size, mat):
    """Rounded limbs melted into one surface."""
    m = Mesh(name)
    for a, b, ra, rb in parts:
        a, b = V(a), V(b); d = (b - a).normalized() if (b - a).length > 1e-5 else V((0, 0, 1)); side = d.orthogonal().normalized(); up = d.cross(side); rings = []
        for t, k in [(-1, .02), (-.92, .39), (-.7, .71), (-.38, .92), (0, 1)]: rings.append([a + d * ra * t + (side * math.cos(q) + up * math.sin(q)) * ra * k for q in [2 * math.pi * j / 14 for j in range(14)]])
        for t, k in [(0, 1), (.38, .92), (.7, .71), (.92, .39), (1, .02)]: rings.append([b + d * rb * t + (side * math.cos(q) + up * math.sin(q)) * rb * k for q in [2 * math.pi * j / 14 for j in range(14)]])
        m.loft(rings, mat)
    o = m.finish(); bpy.context.view_layer.objects.active = o
    r = o.modifiers.new("r", "REMESH"); r.mode, r.voxel_size, r.use_smooth_shade = "VOXEL", size, True
    s = o.modifiers.new("s", "SMOOTH"); s.factor, s.iterations = .5, 5; d = o.modifiers.new("d", "DECIMATE"); d.ratio = .22
    return o


def hand(name, curl):
    """Right hand, palm down the -Z side, fingers along +Y, wrist at the origin. curl 0 open .. 1 fist."""
    P = [((-.012, 0, 0), (-.026, .072, 0), .025, .017), ((.010, 0, 0), (.004, .080, .002), .025, .017), ((.026, .004, 0), (.028, .070, -.002), .020, .016), ((0, -.05, 0), (0, .01, 0), .027, .026)]
    for x, l, r in ((-.030, .040, .0112), (-.010, .045, .0118), (.010, .042, .0112), (.029, .032, .0098)):
        p, a = V((x, .082, .002)), 0.
        for k, f in enumerate((1.0, .66, .52)):
            a += math.radians((12, 16, 12)[k] + curl * (72, 86, 58)[k]); q = p + V((-x * .08 * (1 - curl), math.cos(a), -math.sin(a))) * l * f; P.append((p, q, r * (1 - .07 * k), r * (.94 - .07 * k))); p = q
    t0 = V((-.030, .012, -.008)); t1 = t0 + V((-.022, .034, -.016 - .010 * curl)); t2 = t1 + V((.004 + .022 * curl, .030 - .008 * curl, -.012)); t3 = t2 + V((.012 + .012 * curl, .022 - .012 * curl, -.004))
    P += [(t0, t1, .017, .0135), (t1, t2, .0135, .012), (t2, t3, .012, .0105)]
    g = capsules(name, P, .0034, "Glove")
    m = Mesh(name + "_arm"); n = 28; sl = []
    for y, r, w in ((-.045, .041, 0), (-.052, .047, .002), (-.075, .049, .003), (-.13, .053, .004), (-.20, .057, .003), (-.30, .062, .004), (-.42, .068, .003), (-.56, .074, 0)): sl.append([(math.cos(2 * math.pi * k / n) * (r + w * math.sin(k * 1.9 + y * 60)), y, -math.sin(2 * math.pi * k / n) * (r * .92 + w * math.cos(k * 2.3 + y * 40))) for k in range(n)])
    m.loft([x[::-1] for x in sl], "Sleeve")
    m.loft([[(math.cos(2 * math.pi * k / n) * r, y, -math.sin(2 * math.pi * k / n) * r * .92) for k in range(n)][::-1] for y, r in ((-.030, .034), (-.034, .0375), (-.062, .039))], "Cuff")
    return [g, m.finish()]


def add(name, objs):
    dg, parts = bpy.context.evaluated_depsgraph_get(), {}
    for o in objs:
        me = o.evaluated_get(dg).to_mesh()
        for k, v in corners(me, o.matrix_world).items(): parts.setdefault(k, []).extend(v)
    K.meta["items"][name] = K.add(parts); print("GEAR", name, sum(g["ni"] for g in K.meta["items"][name]) // 3, flush=True)


for o in gadgets.assets():
    d = o.modifiers.new("thin", "DECIMATE"); n = len(o.data.polygons); d.ratio = min(1, 4200 / max(n, 1)); add(o.name, [o])
add("Hand_Fist", hand("Hand_Fist", 1.0)); add("Hand_Hold", hand("Hand_Hold", .55)); add("Hand_Open", hand("Hand_Open", .12))
print("GEAR total", K.save(ROOT + "/Web/data/gear"), "MB")
# A look at the hands before they go in.
if "look" in sys.argv:
    import numpy as np  # noqa: F401
    sc = bpy.context.scene; keep = [o for o in bpy.data.objects if o.name.startswith("Hand_")]
    for o in list(bpy.data.objects):
        if o not in keep: o.hide_render = True
    for k, n in enumerate(("Hand_Fist", "Hand_Hold", "Hand_Open")):
        for o in keep:
            if o.name.startswith(n): o.location.x += (k - 1) * .22
    cam = bpy.data.objects.new("c", bpy.data.cameras.new("c")); sc.collection.objects.link(cam); cam.location = (.05, -.62, .40); cam.rotation_euler = (V((0, .02, 0)) - cam.location).to_track_quat("-Z", "Y").to_euler(); sc.camera = cam
    for at, e in (((.6, -.3, .9), 14), ((-.7, .5, .5), 9)): l = bpy.data.objects.new("l", bpy.data.lights.new("l", "POINT")); l.data.energy, l.location = e, at; sc.collection.objects.link(l)
    sc.render.engine = "CYCLES"; sc.cycles.samples = 24; sc.cycles.use_denoising = True; sc.render.resolution_x, sc.render.resolution_y = 960, 480; sc.render.filepath = sys.argv[-1]; bpy.ops.render.render(write_still=True)
