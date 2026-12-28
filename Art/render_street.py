"""Preview the first street in Blender:  python Art/render_street.py out.png [shot] [width] [samples]"""
import math
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
from mathutils import Vector as V
import registry
from kit import buildings as B

out, shot = os.path.abspath(sys.argv[1]), sys.argv[2] if len(sys.argv) > 2 else "street"
W, S = int(sys.argv[3]) if len(sys.argv) > 3 else 960, int(sys.argv[4]) if len(sys.argv) > 4 else 48
bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene
src = registry.collect()
for o in src.values():
    for c in [o] + list(o.children_recursive):
        c.hide_render = True

    if o.type == "ARMATURE" and o.animation_data:  # people stand and walk instead of holding the modelling pose
        act = next((a for a in bpy.data.actions if a.name.split(".")[0].endswith("Walk" if "Man" in o.name else "Idle")), None)
        if act:
            o.animation_data.action = act
            if len(act.slots): o.animation_data.action_slot = act.slots[-1 if "Woman" in o.name and len(act.slots) > 1 else 0]
sc.frame_set(9)


def put(name, x, y, z=0, rot=0):
    def dup(s, parent=None):
        o = s.copy(); o.hide_render = False; sc.collection.objects.link(o)
        if parent:
            o.parent = parent
            for md in o.modifiers:
                if md.type == "ARMATURE": md.object = parent
        for c in s.children: dup(c, o)
        return o
    o = dup(src[name])
    o.location, o.rotation_euler = (x, y, z), (0, 0, math.radians(rot))


def light(kind, at, power, col, size=.3, rot=None):
    d = bpy.data.lights.new("l", kind); d.energy, d.color = power, col
    if kind == "AREA": d.size = size
    elif kind == "SPOT": d.spot_size, d.spot_blend, d.shadow_soft_size = 1.0, .6, .08
    else: d.shadow_soft_size = size
    o = bpy.data.objects.new("l", d); o.location = at
    if rot: o.rotation_euler = rot
    sc.collection.objects.link(o)


for i in range(-2, 9): put("SM_Street_12m", i * 12, 0)
if shot != "cast":
    x = -12
    for n, w in (("SM_Bld_Tenement", 13), ("SM_Bld_Pawnshop", 9), ("SM_Bld_VelvetHour", 14), ("SM_Bld_Hotel", 12), ("SM_Bld_Cafe", 10), ("SM_Bld_Tenement", 13), ("SM_Bld_VelvetHour", 14), ("SM_Bld_Hotel", 12)):
        put(n, x + w / 2, 10.1, .16); x += w + (2.2 if n == "SM_Bld_Pawnshop" else 0)
        if n == "SM_Bld_Hotel": put("SM_Sign_Hotel", x - w + .6, 10.1, 7)
    x = -14
    for n, w in (("SM_Bld_Hotel", 12), ("SM_Bld_Cafe", 10), ("SM_Bld_Tenement", 13), ("SM_Bld_Pawnshop", 9), ("SM_Bld_Hotel", 12), ("SM_Bld_VelvetHour", 14), ("SM_Bld_Cafe", 10)):
        put(n, x + w / 2, -10.1, .16, 180); x += w
    for i in range(4, 8): put("SM_Elevated_Bay", i * 12 - 6, 0)
    put("SM_WaterTower", 25, 16, 18)
for i in range(6):
    for s in (-1, 1):
        lx = -6 + i * 14 + (7 if s < 0 else 0)
        put("SM_StreetLamp", lx, s * 6.7, .16); light("POINT", (lx, s * 6.7, 4.4), 260, (1, .56, .24), .2)
for n, x, y, r in (("SM_Taxi", 9, 4.75, 180), ("SM_Sedan_Maroon", 17, 4.8, 180), ("SM_Taxi", 21, -1.9, 180), ("SM_DeliveryTruck", 30.5, 4.8, 180), ("SM_PoliceCar", 38, 1.7, 0), ("SM_Sedan", 5, -4.8, 0), ("SM_Sedan", 13, -4.8, 0)):
    put(n, x, y, .03, r)
    if y == -1.9:
        for s in (-.69, .69): light("SPOT", (x - 2.55, y + s, .8), 700, (1, .78, .5), rot=(math.radians(86), 0, math.radians(90)))
for n, x, y, r in (("SK_Detective", 6.4, 7.4, -70), ("SK_Citizen_Woman", 13.4, 8.3, -60), ("SK_Citizen_Man", 14.2, 8.7, 40), ("SM_Citizen_Dark", 27, 8.2, 90), ("SM_Citizen_Trench", 19.5, 7.6, -90), ("SK_Guard", 12, -8, 200), ("SM_Citizen_Dark", 20, -8.3, 90)):
    put(n, x, y, .165, r)
WALL = 10.05
for n, x, y, z, r in (("SM_PhoneBooth", 11.2, 7.3, .165, 0), ("SM_Hydrant", 4.1, 6.9, .165, 0), ("SM_Mailbox", 3.2, 7.1, .165, 0), ("SM_Crate", 8.1, 9.3, .165, 14), ("SM_TrashCan", -.2, 9.4, .165, 0), ("SM_TrashCan", .6, 9.5, .165, 40),
                      ("SM_Newsstand", 16.6, -8.9, .165, 180), ("SM_StreetClock", 18.2, 7.0, .165, 90), ("SM_Bench", -1.6, 7.3, .165, 180), ("SM_FireAlarmBox", 22, 7.0, .165, 0), ("SM_PosterSet", 9.6, 13.5, .165, 0), ("SM_SteamVent", 13.2, 2.4, .03, 0),
                      ("SM_PuddleDecal", 7.2, 2.6, .055, 20), ("SM_PuddleDecal", 12.6, -3.4, .05, -30), ("SM_AlleyCat", 5.0, 9.4, .165, -30), ("SM_Pigeon", 2.4, 8.6, .165, 30), ("SM_Pigeon", 2.9, 8.9, .165, 160), ("SM_CablesSpan", 9.6, 0, 9.4, 90), ("SM_NeonCocktail", 16.4, 9.9, 5.2, 0)):
    put(n, x, y, z, r)
if shot != "cast":
    for i in range(3): put("SM_TrainCar", 49 + i * 12.2, 1.88, 7.535)
    for n, x, y, r in (("SM_Bld_Pawnshop", 5.5, 10.1, 0), ("SM_Bld_Cafe", 39.1, 10.1, 0)):  # roof hatches are separate, since they open
        for part, key in (("SM_Bld_SkylightLeaf", "leaf"), ("SM_Bld_HatchLid", "lid")):
            p = B.ROOF_ENTRIES[n].get(key)
            if p: put(part, x + p[0], y + p[1], .16 + p[2])
for k in (-1, 1): light("POINT", (16.6 + k * .62, -8.9 + .12, 2.36), 14, (1, .7, .4), .05)
light("POINT", (11.2, 7.3, 2.2), 25, (.8, .95, 1), .08)
light("AREA", (15.4, 9.2, 3.4), 220, (1, .05, .05), 5, (math.radians(-35), 0, 0)); light("AREA", (4, 9.4, 3.4), 120, (1, .45, .1), 4, (math.radians(-35), 0, 0))
light("SUN", (0, 0, 50), .22, (.42, .6, 1), rot=(math.radians(38), math.radians(-14), 0))

w = bpy.data.worlds.new("w"); sc.world = w; w.use_nodes = True
w.node_tree.nodes["Background"].inputs[0].default_value = (.010, .018, .034, 1); w.node_tree.nodes["Background"].inputs[1].default_value = 1.2
if shot != "cast":
    bpy.ops.mesh.primitive_cube_add(size=1, location=(35, 0, 14)); fog = bpy.context.object; fog.scale = (130, 60, 29)
    fm = bpy.data.materials.new("fog"); fm.use_nodes = True; nt = fm.node_tree; nt.nodes.clear()
    vs = nt.nodes.new("ShaderNodeVolumePrincipled"); vs.inputs["Density"].default_value = .011; vs.inputs["Color"].default_value = (.75, .85, 1, 1); vs.inputs["Anisotropy"].default_value = .45
    nt.links.new(vs.outputs[0], nt.nodes.new("ShaderNodeOutputMaterial").inputs["Volume"]); fog.data.materials.append(fm)

CAM = {"street": ((-3.5, -3.0, 1.65), (16, 3.6, 3.0), 28), "club": ((9.5, -4.5, 1.6), (15.5, 9, 3.6), 26), "pawn": ((1.5, 1.6, 1.6), (5.5, 10, 3.0), 24),
       "train": ((22, -6.5, 1.7), (44, 3, 6.4), 30), "stand": ((12.2, -6.7, 1.6), (16.9, -9.3, 1.4), 28), "car": ((4.2, 1.2, 1.35), (9, 4.7, .75), 35), "roof": ((-8, -13, 21), (26, 6, 5), 26), "cast": ((7.7, 3.6, 1.5), (7.2, 7.8, 1.1), 40)}[shot]
c = bpy.data.cameras.new("c"); co = bpy.data.objects.new("c", c); sc.collection.objects.link(co); sc.camera = co
co.location = CAM[0]; co.rotation_euler = (V(CAM[1]) - V(CAM[0])).to_track_quat("-Z", "Y").to_euler(); c.lens = CAM[2]
r = sc.render; r.engine = "CYCLES"; r.resolution_x, r.resolution_y, r.filepath = W, W * 9 // 16, out
cy = sc.cycles; cy.samples = S; cy.use_denoising = True; cy.max_bounces = 5; cy.volume_bounces = 0; cy.sample_clamp_indirect = 3; cy.sample_clamp_direct = 20
sc.view_settings.view_transform = "AgX"; sc.view_settings.look = "AgX - Medium High Contrast"; sc.view_settings.exposure = .55
bpy.ops.render.render(write_still=True)
