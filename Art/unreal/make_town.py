"""Writes what the whole city needs on top of make_pieces.py into Art/unreal/town:  Art/bl unreal/make_town.py [--tree DIR] [shop] [city] [extra] [ways]
shop   the pawnshop, every piece once; panes, doors and drawers by themselves
city   houses whose windows can be dark one by one, the hollow pawnshop, the hideout, and what the bigger town of phase 3 adds
extra  what the browser makes in code: sawhorses, steering wheel, shutter, rain, splashes, steam, dust, light cones, things of the test room
ways   landmarks and signs that lead the way, from Web/src/ways.js. First:  node Art/unreal/dump_ways.mjs DIR OUT, then --ways OUT
room   the inside of the hideout alone, after a change of Art/hideout.py or Art/workshop.py
velvet the picture house alone, after a change of velvet_hour() in Art/kit/buildings.py
signs  the card in the door of the pawnshop, "Open" on one side and "Closed" on the other
night  what differs from night to night at the pawnshop: the alley gate with its chain, two fur coats, the second switch and the card on the dead fuse box
backdoor the back door of the pawnshop alone, after a change of it in doors() of Art/kit/pawnshop.py
nooks  one piece for each kind of hiding place, Art/kit/nooks.py
alleys over the alleys: fire escapes, washing, vents, a lamp, Art/alleys.py; and five big bills for the boards with posters
home   the garage: money in the safe in five sizes, the door of the safe, what the steps 2 to 5 add, Art/home_steps.py. After a change of the safe run room too
cells  the cells of the police station, Art/cells.py, looks only
cafe   the house of the cafes, and the Comet with what changes in the one hour it is shut
stores the three shops of phase 4, step 2, Art/stores.py: three houses of their own and what changes with the hour
boards more of the same boards where Unreal needs them, cut out of the finished models of "ways": after ways, always run boards too
--tree names a checkout with another version of the town; its sources are only read. Without one everything comes from here.
A set replaces only its own models. Art/unreal/town/manifest.json carries the facts that are checked after the import."""
import json
import math
import os
import sys
sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(os.path.dirname(HERE)); OUT = os.path.join(HERE, "town")
args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]
take = lambda k, d: (args.pop(args.index(k) + 1), args.remove(k))[0] if k in args else d
TREE, WAYS = take("--tree", ROOT), take("--ways", "")
SETS = args or ["shop", "city", "extra"]
sys.path[:0] = [TREE + "/Art", TREE + "/Art/kit", TREE + "/Web", ROOT + "/Content/Python"]
import bpy  # before bmesh, which comes with it
import bmesh
import numpy as np
if set(SETS) <= {"boards", "room", "signs", "velvet", "night", "nooks", "backdoor", "perch", "waysin", "finds", "city", "yard", "ads", "stores", "home", "alleys", "cafe", "cells", "crew", "coats", "hardware", "radio", "backdoors", "pinboard", "hotstreet", "chance", "dog", "ticketbox", "spy"}: sys.modules.setdefault("PIL", type(sys)("PIL")); sys.modules["PIL"].Image = None  # paints no picture, so Blender itself is enough:  blender -b -P Art/unreal/make_town.py -- boards
from PIL import Image
from nr_mesh import MATS

bpy.ops.wm.read_factory_settings(use_empty=True)
TAU = 2 * math.pi
WINDOW = {"M_BldBlindLit", "M_BldRoom", "M_BldDrapeLit", "M_BldWallLit", "M_BldShadow", "M_BldPrism", "M_BldPrismDim", "M_BldBlock"}
# texture, colour, roughness, metal, glow
OWN = {"M_TwnCardOpen": (None, (.012, .075, .045), .3, 0, 0), "M_TwnCardShut": (None, (.16, .014, .012), .3, 0, 0), "M_TwnCardPaint": (None, (.72, .64, .46), .45, 0, 0), "M_TwnSaw": (None, (.42, .40, .34), .7, 0, 0), "M_TwnSawRed": (None, (.30, .026, .018), .7, 0, 0), "M_TwnCrate": (None, (.12, .085, .045), .85, 0, 0), "M_TwnZinc": ("Metal", (.42, .44, .46), .75, .75, 0), "M_TwnBox": (None, (.045, .05, .055), .5, .6, 0), "M_TwnBrass": (None, (.42, .28, .10), .35, 1, 0),
       "M_TwnWheel": (None, (.012, .012, .013), .35, 0, 0), "M_TwnChrome": (None, (.62, .64, .66), .18, 1, 0), "M_TwnCone": (None, (.82, .20, .03), .55, 0, 0), "M_TwnBand": (None, (.72, .72, .70), .5, 0, 0), "M_TwnRubber": (None, (.02, .02, .021), .85, 0, 0), "M_TwnTarget": (None, (.52, .10, .06), .6, 0, 0)}
OWN.update({"M_TwnBeacon": (None, (1.0, .36, .04), .2, 0, 6), "M_TwnKraft": (None, (.245, .140, .062), .85, 0, 0), "M_TwnKraftDark": (None, (.190, .105, .045), .85, 0, 0), "M_TwnTwine": (None, (.46, .36, .20), .85, 0, 0), "M_TwnPine": ("Wood", (7, 12.5, 16), 1, 0, 0), "M_TwnStraw": (None, (.50, .36, .12), .9, 0, 0), "M_TwnNotice": (None, (.46, .41, .31), .9, 0, 0), "M_TwnSatin": (None, (.050, .075, .19), .35, 0, 0), "M_TwnSequin": (None, (.40, .25, .06), .22, .8, 0), "M_TwnCork": (None, (.36, .20, .095), .9, 0, 0), "M_TwnTapGrey": (None, (.115, .125, .13), .5, .4, 0), "M_TwnWireRed": (None, (.28, .015, .010), .5, 0, 0), "M_TwnPaper": (None, (.34, .25, .15), .88, 0, 0), "M_TwnCamLeather": (None, (.018, .016, .015), .78, 0, 0), "M_TwnCamRed": (None, (.30, .012, .008), .55, 0, .25), "M_TwnCamGlass": (None, (.012, .018, .035), .04, 0, 0), "M_TwnNote": (None, (.085, .115, .055), .85, 0, 0), "M_TwnDogBlack": (None, (.022, .018, .016), .62, 0, 0), "M_TwnDogTan": (None, (.20, .095, .035), .72, 0, 0), "M_TwnDogEye": (None, (.55, .30, .06), .12, 0, .5), "M_TwnDogTongue": (None, (.34, .085, .075), .35, 0, 0), "M_TwnSack": (None, (.060, .052, .042), .97, 0, 0), "M_TwnBlanketRed": (None, (.10, .018, .014), .97, 0, 0), "M_TwnSausage": (None, (.105, .026, .013), .38, 0, 0), "M_TwnSplinter": (None, (.23, .135, .06), .9, 0, 0), "M_TwnCarton": (None, (.19, .115, .055), .9, 0, 0), "M_TwnCopper": (None, (.36, .13, .055), .3, 1, 0), "M_TwnNavy": (None, (.014, .024, .056), .55, 0, 0), "M_TwnTune": (None, (.15, .105, .05), .35, 0, 0), "M_TwnTuneOn": (None, (1, .50, .14), .3, 0, 5)})  # the front of Halloran, Art/halloran.py
OWN.update({"M_TwnIron": (None, (.020, .021, .023), .55, .5, 0), "M_TwnRust": (None, (.085, .034, .014), .85, .1, 0), "M_TwnLink": (None, (.23, .235, .24), .38, 1, 0), "M_TwnMink": (None, (.052, .021, .009), 1, 0, 0), "M_TwnMinkDark": (None, (.024, .010, .005), 1, 0, 0), "M_TwnFox": (None, (.088, .085, .083), 1, 0, 0),
            "M_TwnFoxDark": (None, (.030, .031, .034), 1, 0, 0), "M_TwnSlate": (None, (.030, .032, .036), .42, 0, 0), "M_TwnTag": (None, (.52, .43, .26), .8, 0, 0), "M_TwnTagInk": (None, (.30, .012, .010), .6, 0, 0), "M_TwnGateLamp": (None, (1, .62, .28), .3, 0, 14), "M_TwnGateSign": (None, (.55, .52, .44), .45, 0, 0), "M_TwnPit": (None, (.0025, .0025, .003), 1, 0, 0), "M_TwnPaper": (None, (.74, .69, .56), .8, 0, 0), "M_TwnBake": (None, (.010, .009, .009), .28, 0, 0), "M_TwnDial": (None, (1, .90, .70), .4, 0, .9), "M_TwnFlask": (None, (.020, .060, .040), .35, .3, 0), "M_TwnTin": (None, (.50, .51, .50), .3, 1, 0)})
OWN.update({"M_TwnAd" + k: (None, c, .9, 0, 0) for k, c in {"Cream": (.40, .34, .23), "Red": (.20, .026, .018), "Teal": (.018, .085, .080), "Navy": (.018, .028, .065), "Gold": (.36, .20, .045), "Black": (.018, .017, .018), "Green": (.022, .075, .035)}.items()})  # old paint on bricks
OWN.update({"M_TwnBl" + k: (None, c, .75, 0, 0) for k, c in {"Cream": (.46, .40, .28), "Red": (.30, .035, .022), "Teal": (.020, .115, .110), "Navy": (.018, .030, .075), "Gold": (.46, .27, .055), "Black": (.018, .017, .017), "Skin": (.42, .25, .15), "Old": (.30, .26, .19)}.items()})
info, mats_used = {}, set()


# ---------------------------------------------------------------- a small workshop
class Shape:
    """Faces with a material and their own corners in the texture."""
    def __init__(self, name): self.name, self.v, self.f, self.m, self.uv, self.slots = name, [], [], [], [], []
    def face(self, P, mat, uv=None):
        i = len(self.v); self.v += P; self.f.append(tuple(range(i, i + len(P))))
        if mat not in self.slots: self.slots.append(mat)
        self.m.append(self.slots.index(mat)); self.uv += uv or self.flat(P)
        return self
    def flat(self, P):
        n = np.cross(np.subtract(P[1], P[0]), np.subtract(P[2], P[0])); k = int(np.argmax(abs(n))); a, b = [(1, 2), (0, 2), (0, 1)][k]
        return [(p[a], p[b]) for p in P]
    def box(self, x0, x1, y0, y1, z0, z1, mat):
        p = lambda i: (x1 if i & 1 else x0, y1 if i & 2 else y0, z1 if i & 4 else z0)
        for q in ((0, 1, 5, 4), (3, 2, 6, 7), (1, 3, 7, 5), (2, 0, 4, 6), (4, 5, 7, 6), (2, 3, 1, 0)): self.face([p(i) for i in q], mat)
        return self
    def turn(self, prof, mat, n=20, at=(0, 0, 0)):
        """A body round the upright axis: [(radius, height)] from below."""
        for (r, a), (s, b) in zip(prof, prof[1:]):
            for k in range(n):
                c, d = k / n * TAU, (k + 1) / n * TAU; q = lambda r, h, t: (at[0] + r * math.cos(t), at[1] + r * math.sin(t), at[2] + h)
                P = [q(r, a, c), q(r, a, d), q(s, b, d), q(s, b, c)]
                if r < 1e-5: P = P[1:]
                elif s < 1e-5: P = P[:3]
                self.face(P, mat)
        return self
    def ring(self, R, r, mat, n=40, m=8, x=0):
        """A tube round the x axis."""
        q = lambda a, b: (x + r * math.sin(b), (R + r * math.cos(b)) * math.cos(a), (R + r * math.cos(b)) * math.sin(a))
        for i in range(n):
            for j in range(m):
                a, c, b, d = i / n * TAU, (i + 1) / n * TAU, j / m * TAU, (j + 1) / m * TAU; self.face([q(a, b), q(a, d), q(c, d), q(c, b)], mat)
        return self
    def done(self, smooth=35):
        me = bpy.data.meshes.new(self.name); me.from_pydata(self.v, [], self.f)
        for s in self.slots: me.materials.append(bpy.data.materials.get(s) or bpy.data.materials.new(s))
        me.polygons.foreach_set("material_index", self.m); me.uv_layers.new(name="UVMap").data.foreach_set("uv", [float(c) for p in self.uv for c in p])
        bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5); bm.to_mesh(me); bm.free()
        if smooth: me.shade_smooth(); me.set_sharp_from_angle(angle=math.radians(smooth))
        o = bpy.data.objects.new(self.name, me); bpy.context.scene.collection.objects.link(o); return o


def bare(o):
    """The finished shape of an object as one mesh of its own, with one set of corners in the texture and no empty slot."""
    if o.name not in bpy.context.scene.collection.all_objects: bpy.context.scene.collection.objects.link(o)
    dg = bpy.context.evaluated_depsgraph_get(); me = bpy.data.meshes.new_from_object(o.evaluated_get(dg), preserve_all_data_layers=True, depsgraph=dg)
    while me.color_attributes: me.color_attributes.remove(me.color_attributes[0])
    for l in [l for l in me.uv_layers if l.name != me.uv_layers[0].name]: me.uv_layers.remove(l)
    q = bpy.data.objects.new("piece", me); bpy.context.scene.collection.objects.link(q); return q


def clear(q, wrong):
    """Takes away every face for which wrong(face) is true."""
    bm = bmesh.new(); bm.from_mesh(q.data); bmesh.ops.delete(bm, geom=[f for f in bm.faces if wrong(f)], context="FACES"); bm.to_mesh(q.data); bm.free(); return q


def slots(q):
    me = q.data; used = np.empty(len(me.polygons), np.int32); me.polygons.foreach_get("material_index", used); keep = sorted(set(used.tolist())); mats = [me.materials[i] for i in keep]
    me.materials.clear(); [me.materials.append(s) for s in mats]; me.polygons.foreach_set("material_index", np.searchsorted(keep, used).astype(np.int32)); me.update(); return q


def export(q, name, group, **more):
    slots(q); q.name = name; q.data.name = name
    for m in q.data.materials:  # the pictures come in Unreal; their nodes would write the folder of this computer into the file
        if m.node_tree: [m.node_tree.nodes.remove(n) for n in list(m.node_tree.nodes) if n.type == "TEX_IMAGE"]
    bpy.ops.object.select_all(action="DESELECT"); q.select_set(True); bpy.context.view_layer.objects.active = q
    bpy.ops.export_scene.fbx(filepath=f"{OUT}/{name}.fbx", use_selection=True, object_types={"MESH"}, mesh_smooth_type="FACE", axis_forward="Y", axis_up="Z", path_mode="STRIP", bake_anim=False)
    me = q.data; me.calc_loop_triangles(); v = np.empty(len(me.vertices) * 3, np.float32); me.vertices.foreach_get("co", v); v = v.reshape(-1, 3); mats = [m.name.split(".")[0] for m in me.materials]; mats_used.update(mats)
    info[name] = {"set": group, "tris": len(me.loop_triangles), "lo": [round(float(c), 4) for c in v.min(0)], "hi": [round(float(c), 4) for c in v.max(0)], "materials": mats, "bytes": os.path.getsize(f"{OUT}/{name}.fbx"), **more}
    print(f"{name:30} {info[name]['tris']:7} triangles {info[name]['bytes'] / 1e6:6.2f} MB", flush=True); bpy.data.objects.remove(q)


# ---------------------------------------------------------------- the pawnshop from inside
def loose(me, faces):
    """The faces in groups that hang together by place."""
    par = {}
    def root(a):
        while par[a] != a: par[a] = par[par[a]]; a = par[a]
        return a
    key = lambda f: [tuple(round(c * 250) for c in me.vertices[i].co) for i in f.vertices]
    for f in faces:
        k = key(f); [par.setdefault(p, p) for p in k]
        for p in k[1:]: par[root(p)] = root(k[0])
    out = {}
    for f in faces: out.setdefault(root(key(f)[0]), []).append(f.index)
    return [set(v) for v in out.values()]


def shop(only=None):
    from kit import pawnshop as p
    by = {o.name: o for o in p.assets()}
    for name in sorted({only} if only else {e["asset"] for e in p.layout()}):
        q = bare(by[name]); me = q.data; glass = [f for f in me.polygons if "Glass" in me.materials[f.material_index].name and not any(k in me.materials[f.material_index].name for k in ("Edge", "Lit", "Dim"))]
        panes = sorted(loose(me, glass), key=lambda s: [round(sum(me.polygons[i].center[k] for i in s) / len(s), 2) for k in (2, 1, 0)])
        for i, some in enumerate(panes):
            one = bpy.data.objects.new("pane", me.copy()); bpy.context.scene.collection.objects.link(one); clear(one, lambda f: f.index not in some); export(one, f"SM_Pane_{name[3:]}_{i}", "shop", pane=name)
        if glass: gone = {f.index for f in glass}; clear(q, lambda f: f.index in gone)
        export(q, name, "shop")
    for k, a in p.ALPHA.items(): alpha["M_" + k] = a


# ---------------------------------------------------------------- houses
def windows(q):
    """Every lit window gets a number, so that the material can put out some of them: it stands in the texture corners of the glowing faces, which have no texture. x: number, y: 1 above the ground floor."""
    me = q.data; uv = me.uv_layers[0].data; hot = [f for f in me.polygons if me.materials[f.material_index].name.split(".")[0] in WINDOW]
    if not hot: return q
    P = [np.array([me.vertices[i].co for i in f.vertices]) for f in hot]
    a = np.array([[p[:, 0].min() - .12, p[:, 2].min() - .12, p[:, 0].max() + .12, p[:, 2].max() + .12] for p in P]); side = np.array([p[:, 1].mean() > 9 for p in P]); lab = np.arange(len(P))
    for _ in range(12):
        new = np.array([lab[(a[:, 0] < b[2]) & (a[:, 2] > b[0]) & (a[:, 1] < b[3]) & (a[:, 3] > b[1]) & (side == s)].min() for b, s in zip(a, side)])
        if (new == lab).all(): break
        lab = new
    number = np.unique(lab, return_inverse=True)[1]
    for f, n, b in zip(hot, number, a):
        high = max(b[3] for b, m in zip(a, number) if m == n) > 4.6
        for i in f.loop_indices: uv[i].uv = ((n % 250 + .5) / 256, 1.0 if high else 0.0)
    print(q.name, "windows", number.max() + 1); return q


def city():
    import export_district as town
    src = town.sources(); new = os.path.exists(TREE + "/Art/hideout.py"); end = "_New" if new else ""
    def house(name):
        q = bare(src[name])
        if name in town.DOORS:
            x0, x1, y0, y1, z0, z1 = town.DOORS[name]; clear(q, lambda f: all(x0 < v.co.x < x1 and y0 < v.co.y < y1 and z0 - .02 < v.co.z < z1 + .02 for v in f.verts))
        if name == "SM_Bld_Pawnshop":  # the real shop stands inside: the front, the walls and everything above stay
            def inside(f): c = f.calc_center_median(); return c.z < 4.12 and .115 < c.y < 11.8 and abs(c.x) < 4.47 or c.z < 2.3 and c.y > 11.5 and 2.05 < c.x < 3.4
            clear(q, inside)
        return windows(q)
    if TREE == ROOT or not new:
        for k in ("Tenement", "Cafe", "Hotel", "VelvetHour", "Pawnshop", "Garage"): export(house("SM_Bld_" + k), "SM_House_" + k, "city")
        export(bare(src["SM_TrainCar"]), "SM_TrainCar", "city")
    export(windows(bare(src["SM_Bld_Hideout"])), "SM_Bld_Hideout" + end, "city" + end)
    if new:
        for n in ("SM_Alley_6m", "SM_Alley_Mouth_1m", "SM_Elevated_Bay", "SM_Yards"):
            q = bare(src[n]); floor = -.3 if "Alley" in n else -9; export(clear(q, lambda f: f.calc_center_median().z < floor), n + "_New", "city_New")  # sewers under the grates
        for n in ("SM_Bld_Bank", "SM_Bld_Ferry", "SM_Bld_Power", "SM_Bld_Radio", "SM_Bld_Pier"): export(windows(bare(src[n])), n, "city_New")
        for n in ("SM_Hideout_Room", "SM_Hideout_Lane", "SM_RugRack"): export(bare(src[n]), n, "city_New")


def alleys():
    from kit import ground, props, pawnshop  # they know the materials
    import alleys as a
    for m in a.models(): export(bare(a.B.done(m)), m.name, "alleys")
    # Big bills over the same five posters that hung on every board of the town. 0 is the wall at the ground. Firms, films and men are our own
    N, W, L, H = "M_TwnBl", 2.04, .29, 2.07; c, mid = (L + H) / 2, .0
    def start(n, ground):
        s = Shape("SM_Bill_" + n); s.box(-W, W, -.030, -.012, L, H, N + "Cream"); rect(s, -W + .04, W - .04, L + .04, H - .04, ground)
        for P in ([(-W, H - .03), (-1.38, H - .03), (-1.46, 2.165), (-1.75, 2.15), (-W, 2.18)], [(1.55, H - .03), (W, H - .03), (W, 2.13), (1.7, 2.16)], [(-W, .20), (-1.5, .23), (-1.62, L + .03), (-W, L + .03)], [(1.2, .22), (W, .19), (W, L + .03), (1.3, L + .03)]): poly(s, P, "Old", -1)     # what is left of older ones
        return s
    def poly(s, P, mat, k=1): n = sum(p[0] * q[1] - q[0] * p[1] for p, q in zip(P, P[1:] + P[:1])); P = [(x, -.030 - .0016 * k, z) for x, z in P]; s.face(P if n > 0 else P[::-1], N + mat)
    def rect(s, x0, x1, z0, z1, mat, k=1): poly(s, [(x0, z0), (x1, z0), (x1, z1), (x0, z1)], mat, k)
    def disc(s, x, z, r, mat, k=1, rz=None, n=32): poly(s, [(x + r * math.cos(TAU * i / n), z + (rz or r) * math.sin(TAU * i / n)) for i in range(n)], mat, k)
    def say(s, t, x, z, high, mat, wide, font="BarlowCondensed-Bold", k=4): words(s, t, (x, -.030 - .0016 * k, z), high, N + mat, wide, font)
    s = start("Circus", "Red")
    for i in range(6): x = -1.75 + .25 * i; poly(s, [(x, .55), (x + .25, .55), (x + .25, 1.15), (x, 1.15)], ("Cream", "Gold")[i % 2], 2); poly(s, [(x, 1.15), (x + .25, 1.15), (-1.0, 1.75)], ("Gold", "Cream")[i % 2], 2)
    poly(s, [(-1.0, 1.74), (-.97, 1.74), (-.97, 1.93), (-1.0, 1.93)], "Cream", 3); poly(s, [(-.97, 1.93), (-.72, 1.88), (-.97, 1.82)], "Gold", 3); poly(s, [(-1.13, .55), (-.87, .55), (-1.0, .98)], "Black", 3)
    say(s, "CIRCUS", .85, 1.62, .48, "Gold", 1.9, "Limelight"); say(s, "VARGA", .85, 1.14, .36, "Cream", 1.9, "Limelight"); say(s, "LIONS, TIGERS, ONE HONEST MAN", .85, .80, .14, "Cream", 2.0); say(s, "PIER 9, TILL SUNDAY", .85, .54, .17, "Gold", 1.9); export(s.done(0), s.name, "alleys")
    s = start("Boat", "Navy"); disc(s, 1.35, 1.58, .27, "Cream", 2); rect(s, -W + .04, W - .04, L + .04, .78, "Teal", 2)
    poly(s, [(-1.75, .98), (.25, .98), (.05, .66), (-1.55, .66)], "Black", 3); rect(s, -1.35, -.15, .98, 1.14, "Cream", 3); rect(s, -1.15, -.40, 1.14, 1.27, "Cream", 3); [poly(s, [(x, 1.27), (x + .14, 1.27), (x + .10, 1.62), (x - .04, 1.62)], "Red", 3) for x in (-1.0, -.68)]
    [disc(s, -1.25 + .19 * i, 1.06, .032, "Gold", 4, n=10) for i in range(6)]; [rect(s, 1.35 - .25 + .05 * (i % 2), 1.35 + .2 - .07 * (i % 3), .70 - .07 * i, .725 - .07 * i, "Cream", 3) for i in range(5)]
    say(s, "THE NIGHT BOAT", .15, 1.86, .17, "Gold", 2.6, "Limelight"); say(s, "ISLANDS", .78, 1.18, .24, "Cream", 1.0); say(s, "BY MORNING", .78, .94, .12, "Cream", 1.0); say(s, "FERRY HOUSE, 11 PM, 1.50", -.45, .47, .15, "Cream", 2.6); export(s.done(0), s.name, "alleys")
    s = start("Mayor", "Cream"); rect(s, -W + .04, -.62, L + .04, H - .04, "Teal", 2); disc(s, -1.3, 1.22, .28, "Skin", 3, .36); poly(s, [(-1.9, .33), (-.70, .33), (-.86, .74), (-1.14, .88), (-1.46, .88), (-1.74, .74)], "Navy", 3); poly(s, [(-1.40, .88), (-1.20, .88), (-1.30, .50)], "Cream", 4); poly(s, [(-1.34, .84), (-1.26, .84), (-1.24, .52), (-1.30, .44), (-1.36, .52)], "Red", 5)
    rect(s, -1.78, -.82, 1.42, 1.48, "Navy", 5); rect(s, -1.60, -1.0, 1.48, 1.74, "Navy", 5); rect(s, -1.60, -1.0, 1.48, 1.54, "Gold", 6)
    for g in (-1, 1): disc(s, -1.3 + .11 * g, 1.28, .026, "Black", 4, n=10); poly(s, [(-1.3, 1.09), (-1.3 + .11 * g, 1.13), (-1.3 + .24 * g, 1.10), (-1.3 + .36 * g, 1.22), (-1.3 + .26 * g, 1.05), (-1.3 + .12 * g, 1.05)], "Black", 7); disc(s, -1.3 + .11 * g, 1.28, .075, "Black", 4, n=18); disc(s, -1.3 + .11 * g, 1.28, .060, "Skin", 5, n=18); disc(s, -1.3 + .11 * g, 1.28, .026, "Black", 6, n=10)
    say(s, "HOLLIS", .72, 1.62, .46, "Red", 2.3); say(s, "FOR MAYOR", .72, 1.18, .28, "Navy", 2.3); say(s, "HE NEVER SAW A THING", .72, .80, .19, "Navy", 2.3); say(s, "PAID FOR BY HIS FRIENDS", .72, .50, .10, "Black", 1.6); export(s.done(0), s.name, "alleys")
    s = start("Soap", "Teal"); [disc(s, x, z, q, "Cream", 2) for x, z, q in ((1.55, 1.70, .20), (1.20, 1.86, .09), (1.72, 1.32, .11), (-1.72, 1.78, .13), (-1.45, 1.90, .07), (1.40, 1.42, .07))]; [disc(s, x, z, q, "Teal", 3) for x, z, q in ((1.57, 1.69, .165), (1.205, 1.855, .07), (1.725, 1.315, .088), (-1.715, 1.775, .105))]
    rect(s, -1.62, -.62, .62, 1.18, "Gold", 2); rect(s, -1.56, -.56, .56, .62, "Navy", 2); rect(s, -.62, -.56, .56, 1.12, "Navy", 2); say(s, "MERMAID", -1.12, .90, .17, "Red", .84, "Limelight"); say(s, "MERMAID SOAP", 0, 1.56, .34, "Cream", 2.2, "Limelight"); say(s, "WASHES OFF ANYTHING", .72, 1.06, .18, "Gold", 1.9); say(s, "ALMOST.", .72, .74, .22, "Cream", 1.9); export(s.done(0), s.name, "alleys")
    s = start("Train", "Gold"); disc(s, -1.05, 1.12, .72, "Red", 2); poly(s, [(-1.95, .33), (-.15, .33), (-.95, 1.02), (-1.15, 1.02)], "Navy", 3); [poly(s, [(-1.05 + g * .62, .33), (-1.05 + g * .54, .33), (-1.05 + g * .07, 1.02), (-1.05 + g * .09, 1.02)], "Cream", 4) for g in (-1, 1)]
    disc(s, -1.05, 1.10, .43, "Black", 5); disc(s, -1.05, 1.10, .36, "Gold", 6); disc(s, -1.05, 1.10, .335, "Black", 7); disc(s, -1.05, 1.10, .05, "Gold", 8); [poly(s, [(-1.05 + g * .03, 1.085), (-1.05 + g * .30, 1.045), (-1.05 + g * .30, 1.075), (-1.05 + g * .03, 1.115)], "Gold", 8) for g in (-1, 1)]
    disc(s, -1.05, 1.58, .135, "Black", 5); disc(s, -1.05, 1.58, .10, "Cream", 6); poly(s, [(-1.19, 1.66), (-.91, 1.66), (-.86, 1.88), (-1.24, 1.88)], "Black", 4); rect(s, -1.60, -.50, .62, .74, "Red", 7); [disc(s, -1.05 + g * .42, .68, .085, "Black", 8) for g in (-1, 1)]; [disc(s, -1.05 + g * .42, .68, .05, "Gold", 9) for g in (-1, 1)]
    poly(s, [(-1.52, .58), (-.58, .58), (-.44, .36), (-1.66, .36)], "Black", 5); [poly(s, [(-1.50 + .15 * i, .56), (-1.47 + .15 * i, .56), (-1.56 + .19 * i, .38), (-1.60 + .19 * i, .38)], "Gold", 6) for i in range(7)]; [disc(s, -.80 + .24 * i, 1.84 + .03 * (i % 2), .15, "Cream", 3 if i else 2, .075) for i in range(3)]; say(s, "THE LAST TRAIN", .80, 1.44, .24, "Black", 2.1, "Limelight"); say(s, "TO SORROW", .80, 1.12, .26, "Red", 2.1, "Limelight"); say(s, "NOBODY BOUGHT A RETURN", .80, .80, .13, "Black", 2.0); say(s, "VELVET, FROM FRIDAY", .80, .52, .17, "Navy", 2.0); export(s.done(0), s.name, "alleys")


def grows():
    from kit import ground, props, pawnshop  # they know the materials
    import home_steps as h, home_work as w
    for m in h.models() + w.models(): export(bare(h.B.done(m)), m.name, "home")


def cells():
    from kit import ground, props, pawnshop  # they know the materials
    import cells as c
    for m in c.models(): export(bare(c.B.done(m)), m.name, "cells")
    s = Shape("SM_Cell_Pane")      # the glass behind the bars, with the rain on it; it stands where the cells stand
    for a, b in c.CELLS: u, v, y = (a + b) / 2 - c.WIN[0], (a + b) / 2 + c.WIN[0], c.BACK + .30; s.face([(u, y, c.WIN[1]), (v, y, c.WIN[1]), (v, y, c.WIN[2]), (u, y, c.WIN[2])], "M_TwnCellPane", [(0, 0), (1, 0), (1, 1), (0, 1)])
    export(s.done(30), s.name, "cells")


def crew():
    """The photograph of the four in the Comet, there once a part of the cafe is his. Its picture T_Crew.png is taken in the game itself: -nrlineup=3.1 -nrlinewho=2, nr.Bare 1 before the garage, then Art/unreal/crew_photo.py."""
    s = Shape("SM_Crew_Photo"); W, H, F = .31, .235, .035
    for a, b, c, d in ((-W - F, W + F, H, H + F), (-W - F, W + F, -H - F, -H), (-W - F, -W, -H, H), (W, W + F, -H, H)): s.box(a, b, -.030, 0, c, d, "M_TwnWheel")
    s.box(-W, W, -.012, -.002, -H, H, "M_TwnCardPaint"); w, h = W - .035, H - .035
    s.face([(-w, -.0135, -h), (w, -.0135, -h), (w, -.0135, h), (-w, -.0135, h)], "M_TwnCrew", [(0, 0), (1, 0), (1, 1), (0, 1)])
    s.box(-.085, .085, -.034, -.030, -H - .028, -H - .008, "M_TwnBrass"); export(s.done(0), s.name, "crew")


def coats():
    """Ackerly, Coats and Furs: Art/coats.py."""
    import coats as co
    q = windows(co.house(clear, bare))
    for y in (12, 11.7): opening(q, 1, y, (-2.96, -1.84, 0 if y == 12 else .05, 2.14))
    export(q, "SM_House_Tenement_Coats", "coats")
    for f in (co.opened, co.shut): m = f(); export(bare(co.B.done(m)), m.name, "coats")


def hardware():
    """Canal Hardware as a real room, with the till and the boxes that go one by one: Art/hardware.py."""
    import hardware as hw
    q = windows(hw.house(clear, bare))
    for y in (12, 11.7): opening(q, 1, y, (-2.96, -1.84, 0 if y == 12 else .05, 2.14))
    export(q, "SM_House_Cafe_Hardware", "hardware")
    for f in (hw.opened, hw.shut, hw.till, hw.box): m = f(); export(bare(hw.B.done(m)), m.name, "hardware")


def opening(q, flat, at, hole):
    """Cuts a hole into every wall of q that lies in the plane flat = at (0: x, 1: y). hole: from, to along the wall, from, to in height."""
    along = 1 - flat; bm = bmesh.new(); bm.from_mesh(q.data); a, b, c, d = hole
    def there(f): return abs(f.normal[flat]) > .99 and abs(f.calc_center_median()[flat] - at) < .004 and min(v.co[along] for v in f.verts) < b and max(v.co[along] for v in f.verts) > a and min(v.co.z for v in f.verts) < d and max(v.co.z for v in f.verts) > c
    for axis, v in ((along, a), (along, b), (2, c), (2, d)):
        F = [f for f in bm.faces if there(f)]; co, no = [0, 0, 0], [0, 0, 0]; co[axis], no[axis] = v, 1
        bmesh.ops.bisect_plane(bm, geom=F + list({e for f in F for e in f.edges}) + list({w for f in F for w in f.verts}), plane_co=co, plane_no=no)
    inside = lambda f: there(f) and a < f.calc_center_median()[along] < b and c < f.calc_center_median().z < d
    out = [f for f in bm.faces if inside(f)]; assert out, "no wall to cut"
    bmesh.ops.delete(bm, geom=out, context="FACES"); bm.to_mesh(q.data); bm.free(); return q


def room_for(q, x0, x1, y0, y1, z0, z1):
    """Takes away whatever stands inside a box: longer things are cut at its sides first. Floor and walls lie outside of it."""
    bm = bmesh.new(); bm.from_mesh(q.data); lo, hi = (x0, y0, z0), (x1, y1, z1)
    def touches(f): return all(min(v.co[k] for v in f.verts) < hi[k] and max(v.co[k] for v in f.verts) > lo[k] for k in range(3))
    for k in range(3):
        for at in (lo[k], hi[k]):
            F = [f for f in bm.faces if touches(f)]; co, no = [0, 0, 0], [0, 0, 0]; co[k], no[k] = at, 1
            bmesh.ops.bisect_plane(bm, geom=F + list({e for f in F for e in f.edges}) + list({w for f in F for w in f.verts}), plane_co=co, plane_no=no)
    bmesh.ops.delete(bm, geom=[f for f in bm.faces if all(lo[k] < f.calc_center_median()[k] < hi[k] for k in range(3))], context="FACES"); bm.to_mesh(q.data); bm.free(); return q


def backdoors():
    """The four back doors: Art/backdoors.py. The holes in the walls are cut in hardware, coats and radio."""
    import backdoors as bd
    L = []
    for n in bd.PLACES: L += [bd.frame(n), bd.frame(n, True)] + [bd.leaf(n, k) for k in range(3)]
    L += [bd.wire(False), bd.wire(True)] + [bd.niche(n) for n in ("Radio", "Scrap")] + [bd.goods(n, k) for n in ("Radio", "Scrap") for k in range(4)]
    for m in L: export(bare(bd.B.done(m)), m.name, "backdoors")
    import export_district as town
    import stores as st
    q = opening(windows(st.scrap_house(clear, bare, town.sources()["SM_Bld_Garage"])), 0, -7, (5.50, 6.62, 0, 2.14))
    export(room_for(q, -6.99, -5.75, 4.88, 7.24, .01, 2.53), "SM_House_Garage_Yard", "backdoors")  # the scrapyard once its side gate can be forced


def ticketbox():
    """The booth of the cashier in the mouth of the movie theater: Art/ticketbox.py."""
    import ticketbox as tb
    for m in (tb.booth(), tb.opened(), tb.shut(), tb.money(), tb.tickets(), tb.boards(False), tb.boards(True)): export(bare(tb.B.done(m)), m.name, "ticketbox")


def spy():
    """What he spies with: Art/pocketcam.py, Art/phonetap.py."""
    import pocketcam as pc
    import phonetap as pt
    for m in pc.models() + pt.models(): n = m.name; export(bare(pc.B.done(m) if hasattr(m, "mats") else m), n, "spy")  # the booth comes finished


def pinboard():
    """The pin board over the planning table: Art/pinboard.py."""
    import pinboard as pb
    for m in pb.models(): export(bare(pb.B.done(m)), m.name, "pinboard")


def chance():
    """Small things that happen in the street: Art/chance.py."""
    import chance as ch
    for m in (ch.crate(), ch.burst(), ch.purse(), ch.parcel()): export(bare(ch.B.done(m)), m.name, "chance")
    export(bare(ch.stalled()), "SM_Ch_Stalled", "chance")
    body, front, back, bed = ch.tow(); body = clear(bare(body), lambda f: (max(v.co.x for v in f.verts) < -.195 and f.calc_center_median().z > .655) or min(v.co.z for v in f.verts) > 2.2); parts = [body, bare(bed)]
    for o, x, y in ((front, 1.80, .80), (back, -1.72, .88)):
        for s in (-1, 1): q = bare(o); q.location = (x, s * y, .40); q.rotation_euler = (0, 0, 0 if s < 0 else math.pi); parts.append(q)
    for k, m in enumerate(body.data.materials):
        if m.name.startswith("M_VhGreen"): body.data.materials[k] = next(x for x in parts[1].data.materials if x.name.startswith("M_VhMaroon"))
    bpy.ops.object.select_all(action="DESELECT"); [q.select_set(True) for q in parts]; bpy.context.view_layer.objects.active = body; bpy.ops.object.transform_apply(location=True, rotation=True, scale=True); bpy.ops.object.join(); export(body, "SM_Ch_Tow", "chance")


def hotstreet():
    """What one sees of a street that is still hot, and the stage door: Art/hotstreet.py."""
    import hotstreet as hs
    for m in hs.models(): export(bare(hs.B.done(m)), m.name, "hotstreet")


def dog():
    """The dog of the salvage yard, in parts that turn: Art/dog.py."""
    import dog as dg
    for m in dg.models(): export(bare(m.done()), m.name, "dog")


def radio():
    """Halloran Radio and Camera: Art/halloran.py."""
    import halloran as ha
    export(opening(windows(ha.house(clear, bare)), 1, 12, (-2.96, -1.84, 0, 2.14)), "SM_House_Cafe_Radio", "radio")
    for f in (ha.opened, ha.shut): m = f(); export(bare(ha.B.done(m)), m.name, "radio")


def stores():
    import export_district as town
    import stores as st
    src = town.sources()
    export(windows(st.tools_house(clear, bare)), "SM_House_Cafe_Tools", "stores")
    q = bare(src["SM_Bld_Cafe"]); x0, x1, y0, y1, z0, z1 = town.DOORS["SM_Bld_Cafe"]
    clear(q, lambda f: all(x0 < v.co.x < x1 and y0 < v.co.y < y1 and z0 - .02 < v.co.z < z1 + .02 for v in f.verts))
    clear(q, lambda f: (lambda c: abs(c.x - 3) < .4 and 11.8 < c.y < 11.87 and abs(c.z - 1.15) < .2)(f.calc_center_median()))  # the dark sheet in the back door
    m = st.M("g"); st.put(m, st.guns_room(), st.T(3, 12, 0, 180)); export(windows(st.join(q, bare(st.B.done(m)))), "SM_House_Cafe_Guns", "stores")
    export(windows(st.scrap_house(clear, bare, src["SM_Bld_Garage"])), "SM_House_Garage_Scrap", "stores")
    for f in (st.tools_open, st.tools_shut, st.guns_open, st.guns_shut, st.scrap_open, st.scrap_shut): m = f(); export(bare(st.B.done(m)), m.name, "stores")


def cafe():
    """All houses of this kind, and the Comet: a house of its own, without what is there only while it is open or shut. Changed something in Art/kit/buildings.py, cafe()? Then run the sets stores too: two shops stand in the same house."""
    import export_district as town
    import stores as st
    src = town.sources(); x0, x1, y0, y1, z0, z1 = town.DOORS["SM_Bld_Cafe"]; q = bare(src["SM_Bld_Cafe"])
    clear(q, lambda f: all(x0 < v.co.x < x1 and y0 < v.co.y < y1 and z0 - .02 < v.co.z < z1 + .02 for v in f.verts)); windows(q)
    one = lambda: bare(q)
    def tight(o): bm = bmesh.new(); bm.from_mesh(o.data); bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context="VERTS"); bm.to_mesh(o.data); bm.free(); return o     # points without a face count for the size
    lamps = one(); export(one(), "SM_House_Cafe", "city")
    glows = [(MATS.get(m_.name.split(".")[0][2:]) or (0,) * 5)[4] > 0 for m_ in q.data.materials]
    def hot(f): c = f.calc_center_median(); return c.z < 4.1 and -.5 < c.y < 4.2 and glows[f.material_index]
    def loose_(f): c = f.calc_center_median(); return 1.0505 < c.z < 1.45 and 1.93 < c.y < 2.64 and -.82 < c.x < 4.7     # cups, sugar, pie: put away at night
    clear(q, lambda f: hot(f) or loose_(f)); export(q, "SM_House_Cafe_Comet", "cafe")
    clear(lamps, lambda f: not (hot(f) or loose_(f))); off = bare(lamps); clear(off, lambda f: not hot(f))
    ball = bare(off); door = lambda f: (lambda c: abs(c.x + 2.4) < .2 and abs(c.y - .45) < .2 and 2.9 < c.z < 3.2)(f.calc_center_median()); clear(ball, lambda f: not door(f)); clear(off, door)     # the one over the door burns all night
    for i, m_ in enumerate(off.data.materials):  # the same lamps and tubes, dark
        new = st.UNLIT.get(m_.name.split(".")[0][2:])
        if new: off.data.materials[i] = bpy.data.materials.get("M_" + new) or bpy.data.materials.new("M_" + new)
    sign = bare(src["SM_Name_Cafe_1"]); dark = bare(sign)
    for i, m_ in enumerate(dark.data.materials):
        if "Neon" in m_.name: dark.data.materials[i] = bpy.data.materials.get("M_BldGalv") or bpy.data.materials.new("M_BldGalv")
    export(tight(st.join(lamps, sign)), "SM_Store_Comet_Open", "cafe"); m = st.comet_shut(); export(tight(st.join(st.join(st.join(off, dark), ball), bare(st.B.done(m)))), "SM_Store_Comet_Shut", "cafe")


def velvet():
    import export_district as town
    info_ = windows(bare(town.sources()["SM_Bld_VelvetHour"])); export(info_, "SM_House_VelvetHour", "city")


def room():
    import district, hideout
    from kit import ground, props, pawnshop  # they know the materials
    for o in hideout.models(district.P):
        if o.name in ("SM_Hideout_Room", "SM_Hideout_Lane", "SM_Range_Old"): export(bare(o), o.name, "city_New")


def crossed(name, mat, wide, low, high, tile, planes=2, spin=0):
    s = Shape(name)
    for k in range(planes):
        a = spin + math.pi * k / planes; x, y = wide / 2 * math.cos(a), wide / 2 * math.sin(a); v = (high - low) / tile
        s.face([(-x, -y, low), (x, y, low), (x, y, high), (-x, -y, high)], mat, [(k * .37, 0), (k * .37 + 1, 0), (k * .37 + 1, v), (k * .37, v)])
    return s.done(0)


def pictures():
    """Three small pictures: falling drops, something soft for steam and smoke, and a splash."""
    r = np.random.default_rng(7); n = 512; f = np.fft.fftfreq(n) * n; k = np.hypot(*np.meshgrid(f, f)); k[0, 0] = 1
    noise = np.fft.ifft2(np.fft.fft2(r.normal(size=(n, n))) * k ** -1.75 * (k > 1.5)).real; noise = np.clip(.5 + noise / noise.std() * .19, 0, 1)
    n = 512; img = np.zeros((n, n))
    for i in range(10):
        x, y, l, p = (i + r.uniform(.15, .85)) / 10 * n, r.uniform(0, n), r.uniform(.16, .36) / 3 * n, r.uniform(.55, 1)
        for t in range(int(l)):
            u = t / l; b = p * math.sin(math.pi * u) ** .5 * (.45 + .55 * u); j = int(y + t) % n  # brighter where it falls to
            for d in (-1, 0, 1): img[j, int(x + d) % n] += b * (.38 if d else 1)
    Image.fromarray((np.clip(img, 0, 1) * 255).astype(np.uint8)).convert("RGB").save(f"{OUT}/T_Drops.png")
    n = 256; y, x = np.mgrid[0:n, 0:n] / (n - 1) * 2 - 1; d = np.hypot(x, y); q = noise[:256, :256]; puff = np.clip(1 - d, 0, 1) ** 1.5 * (.35 + 1.1 * q)
    Image.fromarray((np.clip(puff, 0, 1) * 255).astype(np.uint8)).convert("RGB").save(f"{OUT}/T_Puff.png")
    s = np.zeros((128, 128)); yy, xx = np.mgrid[0:128, 0:128] / 127.0
    for i in range(9):
        a = (i - 4) / 4 * 1.05; h = .55 + .4 * r.random()
        for t in np.linspace(0, 1, 60): px, py = .5 + math.sin(a) * .42 * t, h * (1.9 * t - 1.35 * t * t); s += np.exp(-((xx - px) ** 2 + (1 - yy - py) ** 2) / .00022) * (.09 + .1 * t)
    s += np.exp(-(((xx - .5) / .3) ** 2 + ((1 - yy - .02) / .035) ** 2)) * .8
    Image.fromarray((np.clip(s, 0, 1) * 255).astype(np.uint8)).convert("RGB").save(f"{OUT}/T_Splash.png")


def extra():
    ex = lambda o: export(o, o.name, "extra")
    # a police sawhorse; it points along +x as the rules turn it
    for broken in (0, 1):
        s = Shape("SM_Horse_Broken" if broken else "SM_Horse"); cut = [(-1.2, .12, 0), (.12, 1.2, 1)] if broken else [(-1.2, 1.2, 0)]
        def lay(P, half):
            if not broken: return P
            a, (sx, dx, dy) = ((.30, (1, -.35, .10)) if half else (-.42, (1, .25, -.18))); c, d = math.cos(a), math.sin(a); return [(dx + x * c - y * d, dy + x * d + y * c, max(.02, .10 + (z - .95) * .9 + (.05 if half else 0) + x * (.10 if half else -.04))) for x, y, z in P]
        def board(x0, x1, y0, y1, z0, z1, mat, half):
            t = Shape("t"); t.box(x0, x1, y0, y1, z0, z1, mat)
            for f in t.f: s.face(lay([t.v[i] for i in f], half), mat)
        for x0, x1, half in cut:
            edges = sorted({x0, x1, *[e for e in np.arange(-1.2, 1.21, .3) if x0 < e < x1]})
            for i, (a, b) in enumerate(zip(edges, edges[1:])): board(a, b, -.03, .03, .86, 1.04, "M_TwnSaw" if i % 2 else "M_TwnSawRed", half)
        for x in (-1, 1):
            for e in (-1, 1):
                if broken:
                    for i in range(1): t = Shape("t"); t.box(-.5, .5, -.04, .04, 0, .08, "M_TwnCrate"); a = x * 1.1 + e * .45; [s.face([(x * .95 + p[0] * math.cos(a) - p[1] * math.sin(a), e * .30 + p[0] * math.sin(a) + p[1] * math.cos(a), p[2]) for p in (t.v[i] for i in f)], "M_TwnCrate") for f in t.f]
                else:
                    P = lambda z, w: [(x - .04, w - .035, z), (x + .04, w - .035, z), (x + .04, w + .035, z), (x - .04, w + .035, z)]; a, b = P(0, e * .27), P(.93, e * .045)
                    for i in range(4): s.face([a[i], a[(i + 1) % 4], b[(i + 1) % 4], b[i]], "M_TwnCrate")
                    s.face(a[::-1], "M_TwnCrate")
            if not broken: s.box(x - .03, x + .03, -.20, .20, .28, .35, "M_TwnCrate")
        ex(s.done())
    # a steering wheel round the x axis, its face towards -x, where the driver sits; a hair bigger than the still one in the body so that it covers it
    s = Shape("SM_SteeringWheel"); s.ring(.208, .0145, "M_TwnWheel", 48, 10); s.ring(.122, .0062, "M_TwnChrome", 40, 8, -.004)
    for a in (90, 210, 330):
        c, d = math.cos(math.radians(a)), math.sin(math.radians(a)); t = Shape("t"); t.box(-.006, .008, .03, .205, -.012, .012, "M_TwnChrome")
        for f in t.f: s.face([(x, y * c - z * d, y * d + z * c) for x, y, z in (t.v[i] for i in f)], "M_TwnChrome")
    for r0, x0, r1, x1 in ((.046, .02, .046, -.012), (.046, -.012, .030, -.026), (.030, -.026, 0, -.030)):
        for k in range(24):
            a, b = k / 24 * TAU, (k + 1) / 24 * TAU; P = [(x0, r0 * math.cos(a), r0 * math.sin(a)), (x0, r0 * math.cos(b), r0 * math.sin(b)), (x1, r1 * math.cos(b), r1 * math.sin(b)), (x1, r1 * math.cos(a), r1 * math.sin(a))]; s.face((P if r1 else P[:3])[::-1], "M_TwnChrome")
    ex(s.done())
    # the steel shutter over the shop's door, for a town that has learned: a slat of .1 m, the foot with its padlock, and the box with the rails. x 0 is the middle of the door
    s = Shape("SM_Shutter_Slat"); W = .66
    for (y0, z0), (y1, z1) in zip([(.004, 0), (-.014, .018), (-.02, .05), (-.014, .082)], [(-.014, .018), (-.02, .05), (-.014, .082), (.004, .1)]):
        s.face([(-W, y0, z0), (W, y0, z0), (W, y1, z1), (-W, y1, z1)], "M_TwnZinc"); s.face([(W, y0 + .005, z0), (-W, y0 + .005, z0), (-W, y1 + .005, z1), (W, y1 + .005, z1)], "M_TwnZinc")
    ex(s.done())
    s = Shape("SM_Shutter_Foot"); s.box(-W, W, -.03, .03, 0, .07, "M_TwnBox"); s.box(-.05, .05, -.07, -.03, .0, .085, "M_TwnBrass"); s.box(-.022, .022, -.062, -.045, .085, .115, "M_TwnChrome"); ex(s.done())
    s = Shape("SM_Shutter_Frame"); s.box(-.70, .70, -.10, .14, 2.32, 2.56, "M_TwnBox")
    for x in (-1, 1): s.box(min(x * .655, x * .71), max(x * .655, x * .71), -.035, .035, 0, 2.32, "M_TwnBox")
    s.box(.71, .75, -.02, .02, 1.05, 2.44, "M_TwnBox"); s.box(.71, .83, -.012, .012, 1.05, 1.075, "M_TwnBox"); s.box(.81, .835, -.014, .014, .93, 1.07, "M_TwnBrass"); ex(s.done())
    # air
    ex(crossed("SM_RainColumn", "M_TwnRain", 1.5, -6, 6, 3)); ex(crossed("SM_Splash", "M_TwnSplash", 1, 0, 1, 1)); s = Shape("SM_Puff"); s.face([(0, .5, -.5), (0, -.5, -.5), (0, -.5, .5), (0, .5, .5)], "M_TwnPuff", [(0, 0), (1, 0), (1, 1), (0, 1)]); ex(s.done(0))
    s, n = Shape("SM_LightCone"), 40
    for k in range(n):
        for i in range(8):
            a, b, u, w = k / n * TAU, (k + 1) / n * TAU, i / 8, (i + 1) / 8; q = lambda t, v: ((.16 + 1.19 * v) * math.cos(t), (.16 + 1.19 * v) * math.sin(t), -2.3 * v); s.face([q(a, w), q(b, w), q(b, u), q(a, u)], "M_TwnBeam", [(k / n, w), ((k + 1) / n, w), ((k + 1) / n, u), (k / n, u)])
    ex(s.done(180))
    s, r = Shape("SM_Dust"), np.random.default_rng(3)  # one lamp's share, 60 motes; x of the texture says when each one glints
    for i in range(60):
        a, d, z, w, p = r.uniform(0, TAU), 1.2 * math.sqrt(r.random()), -r.uniform(.15, 2.2), r.uniform(.0012, .0026), r.random(); x, y = d * math.cos(a), d * math.sin(a); T = [(x + w, y, z), (x, y + w, z), (x - w, y, z), (x, y - w, z)]
        for j in range(4): s.face([T[j], T[(j + 1) % 4], (x, y, z + w)], "M_TwnDust", [(p, 0)] * 3); s.face([T[(j + 1) % 4], T[j], (x, y, z - w)], "M_TwnDust", [(p, 0)] * 3)
    ex(s.done(0))
    # the plain test room: a cone that a car can knock over, and a target that falls back
    s = Shape("SM_TestCone"); s.box(-.2, .2, -.2, .2, 0, .04, "M_TwnRubber"); s.turn([(.17, .04), (.118, .23)], "M_TwnCone"); s.turn([(.118, .23), (.077, .38)], "M_TwnBand"); s.turn([(.077, .38), (.022, .585), (0, .59)], "M_TwnCone"); ex(s.done())
    s = Shape("SM_TestTarget"); s.turn([(.34, 0), (.34, .03), (.27, .05)], "M_TwnRubber"); s.turn([(.26, .05), (.26, 1.0)], "M_TwnTarget", 28); s.turn([(.262, 1.0), (.262, 1.3)], "M_TwnBand", 28); s.turn([(.26, 1.3), (.26, 1.5), (.20, 1.54), (.05, 1.55)], "M_TwnTarget", 28); s.turn([(.14 * math.cos(a) + 1e-6, 1.64 + .14 * math.sin(a)) for a in np.linspace(-math.pi / 2, math.pi / 2, 10)], "M_TwnTarget", 20); ex(s.done())
    pictures()


# ---------------------------------------------------------------- landmarks and signs that lead the way
KINDS = {0: "", 1: "", 2: "", 3: "Run", 4: "Uplit", 5: "Uplit", 6: "Blink", 7: "Wind", 8: "Neon", 9: "Chalk", 10: "", 11: ""}
MOVES = {1: "Bell", 5: "Bell", 2: "Wheel", 10: "Minute", 11: "Hour"}


def ways():
    """Web/src/ways.js builds all of it in the browser; dump_ways.mjs took it out. Colour and glow of plain parts become one small palette, painted signs share one picture."""
    d = json.load(open(f"{WAYS}/ways.json")); V = np.array(d["v"], np.float64).reshape(-1, 14); T = np.array(d["i"]).reshape(-1, 3)
    P = np.stack([V[:, 0], -V[:, 2], V[:, 1]], 1); kind = V[:, 12].round().astype(int); phase = V[:, 13]
    look = [tuple(r) for r in V[:, 6:10].round(4)]; table = {}
    for i in np.flatnonzero(V[:, 10] < 0): table.setdefault(look[i], len(table))
    n = 1 << math.ceil(math.log2(max(len(table), 2))); most = max(k[3] for k in table)
    # two pictures of one row: colour and glow. Glow is stored as its root, because most of them are small
    srgb = lambda c: np.where(c <= .0031308, c * 12.92, 1.055 * np.maximum(c, 1e-9) ** (1 / 2.4) - .055); C, G = np.zeros((4, n, 3), np.uint8), np.zeros((4, n, 3), np.uint8)
    top = max(1, max(max(k[:3]) for k in table))
    for k, i in table.items(): C[:, i] = (srgb(np.array(k[:3]) / top) * 255).round(); G[:, i] = round(math.sqrt(k[3] / most) * 255)
    Image.fromarray(C).save(f"{OUT}/T_WayTone_C.png"); Image.fromarray(G).save(f"{OUT}/T_WayTone_R.png")
    atlas = Image.open(f"{WAYS}/ways.png").convert("RGB"); shine = np.zeros(atlas.size[::-1], np.float32); S = atlas.size[0]
    def piece(name, tri, off=(0, 0, 0), **more):
        o = Shape(name); off = np.array(off)
        for t in tri:
            i = t[0]; sign = V[i, 10] >= 0; k = KINDS[kind[i]]; mat = "M_TwnWay" + ("Chalk" if k == "Chalk" else "Sign" if sign else k or "Paint")
            if sign:
                uv = [(V[j, 10], V[j, 11] - (1 if V[j, 11] > 1 else 0)) for j in t]; b = np.array(uv); x0, x1 = (b[:, 0].min() * S, b[:, 0].max() * S); y0, y1 = ((1 - b[:, 1].max()) * S, (1 - b[:, 1].min()) * S); w = shine[int(y0) - 1:int(y1) + 2, int(x0) - 1:int(x1) + 2]; np.maximum(w, V[i, 9], out=w)
            else: uv = [((table[look[j]] + .5) / n, phase[j]) for j in t]
            o.face([tuple(P[j] - off) for j in t], mat, uv)
        export(o.done(30), name, "ways", **more)
    spots = {"Bell": d["pivot"], "Wheel": d["hub"]}; first = T[:, 0]
    for part, (a, b) in d["parts"].items():
        mine = T[(first >= a) & (first < b)]; move = np.array([MOVES.get(k, "") for k in kind[mine[:, 0]]]); c = P[mine] - np.array(d["hub"]); move[(abs(c[:, :, :2]) < .13).all((1, 2)) & (c[:, :, 2] < -.6).all(1)] = ""; title = part[0].upper() + part[1:]
        if (move == "").any():
            chalk = kind[mine[:, 0]] == 9; still = move == ""
            if (still & ~chalk).any(): piece("SM_Way_" + title, mine[still & ~chalk])
            if chalk.any(): piece("SM_Way_Chalk", mine[chalk])
        for m in ("Bell", "Wheel"):
            if (move == m).any(): piece("SM_Way_" + m + "Turning", mine[move == m], spots[m], at=[round(c, 4) for c in spots[m]], move=m)
        for m in ("Hour", "Minute"):  # the hand of one dial is enough, it is placed four times
            if (move == m).any(): own = mine[move == m]; one = own[np.abs(phase[own[:, 0]]) < 1e-6]; f = d["ferry"]; piece("SM_Way_" + m, one, (f[2], f[3], 26), at=[f[2], f[3], 26], move=m)
    glow = np.sqrt(np.clip(shine / 2.5, 0, 1)); atlas.save(f"{OUT}/T_WaySigns_C.png"); Image.fromarray((glow * 255).round().astype(np.uint8)).resize((S // 4, S // 4), Image.BOX).convert("RGB").save(f"{OUT}/T_WaySigns_R.png")
    facts["ways"] = {"glow": round(most, 3), "top": round(top, 4), "sign_glow": 2.5, "parts": [k for k in info if info[k]["set"] == "ways"], "landmarks": json.load(open(TREE + "/Art/kit_data/district.json"))["landmarks"]}
    print("WAYS", len(table), "tones, most glow", most)


# ---------------------------------------------------------------- boards that only stand in Unreal
def boards():
    """Quay Road gets the board that Union Avenue has, 68.44 m further west and 3 m higher, clear of the street plate before it, and that of Union Avenue goes up as far, because from the corner across the street plate and the traffic light hid the name on it. The mouth of the alley gets the board of the walkway: larger, high enough for a truck and for the bell behind it, with the name of the street on its back."""
    def faces(name, wanted):
        """Every wanted face of a finished model: corners, material, corners in the texture."""
        old = set(bpy.data.objects); bpy.ops.import_scene.fbx(filepath=f"{OUT}/{name}.fbx"); new = [o for o in bpy.data.objects if o not in old]; out = []
        for o in new:
            if o.type != "MESH": continue
            me = o.data; uv = me.uv_layers[0].data; at = [o.matrix_world @ v.co for v in me.vertices]
            for f in me.polygons:
                P = [tuple(at[i]) for i in f.vertices]
                if wanted(P): out.append((P, me.materials[f.material_index].name.split(".")[0], [tuple(uv[i].uv) for i in f.loop_indices]))
        for o in new: bpy.data.objects.remove(o)
        return out
    def lift(name, wanted, up, y=0):
        """Moves the wanted faces of a finished model up, or along y, and writes it again."""
        old = set(bpy.data.objects); bpy.ops.import_scene.fbx(filepath=f"{OUT}/{name}.fbx"); o = next(o for o in bpy.data.objects if o not in old); o.data.transform(o.matrix_world); o.matrix_world.identity(); me = o.data
        for i, m in enumerate(me.materials): me.materials[i] = bpy.data.materials.get(m.name.split(".")[0], m)      # a second import calls them .001
        for i in {i for f in me.polygons if wanted([tuple(me.vertices[i].co) for i in f.vertices]) for i in f.vertices}: me.vertices[i].co.z += up; me.vertices[i].co.y += y
        export(o, name, "ways")
    inside = lambda x0, x1, y0, y1, z0, z1: lambda P: all(x0 < a < x1 and y0 < b < y1 and z0 < c < z1 for a, b, c in P)
    s = Shape("SM_Way_Boards"); UP = 3; own = lambda z: inside(-23.2, -17.3, -62.3, -60.4, 3.2 + z, 7.6 + z); quay = faces("SM_Way_Turns", own(0))
    if any(m == "M_TwnWaySign" and min(p[2] for p in P) < 4 for P, m, _ in quay): lift("SM_Way_Turns", own(0), UP)
    else: quay = [([(a, b, c - UP) for a, b, c in P], m, uv) for P, m, uv in faces("SM_Way_Turns", own(UP))]; assert quay      # it was lifted before
    own_part = {f: (np.min(q, 0), np.max(q, 0)) for f in (True, False) for q in [np.array([t for P, m, uv in quay if m == "M_TwnWaySign" and (min(b for _, b, _ in P) < -61.2) == f for t in uv])]}
    rail = inside(57, 63.4, -62.5, -60.4, 2.8, 7)      # the one at Railway Avenue comes 3.5 m nearer to the crossing: signal and street plate stood before it, and higher up the railway would
    if faces("SM_Way_Turns", rail): lift("SM_Way_Turns", rail, 0, -3.5)
    for P, m, uv in quay: s.face([(a - 68.44, b, c + 3) for a, b, c in P], m, uv)
    X, Y, Z, K = -11.0, 14.15, 6.3, 1.7; goods = faces("SM_Way_Walkway", inside(4.3, 6.9, -.3, .2, 2.95, 5.05)); assert goods      # its front looks west, to Union Avenue
    for P, m, uv in goods:
        if m == "M_TwnWaySign" and min(p[1] for p in P) > -.05: continue          # the back is for those who come out
        s.face([(X + (b + .05) * K, Y - (a - 5.6) * K, Z + (c - 3.02) * K) for a, b, c in P], m, uv)
    iron = next((m, uv) for P, m, uv in quay if m == "M_TwnWayPaint" and max(p[2] for p in P) - min(p[2] for p in P) < .2 and max(p[0] for p in P) - min(p[0] for p in P) > 4)
    tone = lambda P: s.face(P, iron[0], [iron[1][0]] * len(P))
    for z in (Z + .1, Z + 1.2):      # two bars from wall to wall carry it
        for q in (((0, 0), (1, 0)), ((1, 0), (1, 1)), ((1, 1), (0, 1)), ((0, 1), (0, 0))): (a, b), (c, d) = q; r = .05; f = lambda u, v, y: (X - r + 2 * r * u, y, z - r + 2 * r * v); tone([f(a, b, 11.95), f(c, d, 11.95), f(c, d, 17.7), f(a, b, 17.7)])
    plate = [q for q in faces("SM_Way_Plates", inside(-20.6, -20.2, -5, 1, 4.4, 5.4)) if q[1] == "M_TwnWaySign" and np.cross(np.subtract(q[0][1], q[0][0]), np.subtract(q[0][2], q[0][0]))[0] > 0]; assert plate
    lo, hi = (k([p for P, _, _ in plate for p in P], 0) for k in (np.min, np.max)); mid, k = (lo + hi) / 2, 3.4 / (hi - lo)[1]
    for P, m, uv in plate: s.face([(X + .12 * K, Y + (b - mid[1]) * k, Z + .67 + (c - mid[2]) * k) for a, b, c in P], m, uv)
    # Foundry Road: before Canal Street the large board of the pawnshop from either side, and at the streets before it the one that says "at the next corner". On the back stands the street that comes next.
    def part(name, wanted):
        """The place in the picture that a finished board shows."""
        q = np.array([t for P, m, uv in faces(name, wanted) if m == "M_TwnWaySign" for t in uv]); assert len(q); return q.min(0), q.max(0)
    street = lambda y: part("SM_Way_Plates", inside(97, 120, y - .5, y + .5, 3.8, 4.8)); CANAL, CHANDLER, CANNERY = street(-2.8), street(51), street(-71.2)
    LEFT, RIGHT = part("SM_Way_Adverts", inside(-17.8, -17.4, -30, -22, 2.8, 7)), part("SM_Way_Adverts", inside(-17.8, -17.4, 1, 9, 2.8, 7)); NEXT_L, NEXT_R = part("SM_Way_Turns", lambda P: all(57 < a < 62.5 and b < -64.75 for a, b, c in P)), part("SM_Way_Turns", lambda P: all(-23.2 < a < -17.3 and b < -61.25 and c > 5 for a, b, c in P))
    ROAD, OLD, Y0 = 109.2, -27.7, -61.2
    # The backs were a small street name on an empty cream board. Now: a dark field, the banner of the harbor week and under it the name as large as the board. Also laid over the backs of the older boards
    SHOW = part("SM_Way_Banner", lambda P: True) if os.path.exists(f"{OUT}/SM_Way_Banner.fbx") else (np.array([.0005, 1 - 794 / 1400]), np.array([849 / 1400, 1 - 623 / 1400])); dark = (.5 / 64, .5)      # a dark green of the small picture that does not glow
    def back_of(x0, x1, y, k, name):
        """k: +1 is seen from +y, -1 from -y. x0 to x1: the small plate that was there."""
        mid = (x0 + x1) / 2
        def sheet(w, z0, z1, off, mat, uv):
            P = [(mid + k * w, y + k * off, z0), (mid - k * w, y + k * off, z0), (mid - k * w, y + k * off, z1), (mid + k * w, y + k * off, z1)]; s.face(P, mat, uv)
        square = lambda q: [(q[0][0], q[0][1]), (q[1][0], q[0][1]), (q[1][0], q[1][1]), (q[0][0], q[1][1])]
        sheet(2.42, 6.60, 9.46, .030, "M_TwnWayPaint", [dark] * 4); sheet(2.28, 8.26, 9.18, .045, "M_TwnWaySign", square(SHOW)); sheet(2.28, 6.86, 7.88, .045, "M_TwnWaySign", square(name))
    for name, more in (("SM_Way_Turns", 0), ("SM_Way_Turns", -68.44)):
        for P, m, uv in faces(name, own(UP)):
            a, b = np.min(P, 0), np.max(P, 0)
            if m == "M_TwnWaySign" and a[1] > -61.2 and len(P) >= 3 and np.cross(np.subtract(P[1], P[0]), np.subtract(P[2], P[0]))[1] > 0 and abs(b[2] - a[2] - .78) < .05: back_of(a[0] + more, b[0] + more, a[1], 1, CANNERY); break
    for y, turned, front, back in ((-61.2, False, NEXT_L, CANNERY), (6.2, False, LEFT, CANAL), (-27.3, True, RIGHT, CANAL), (41.2, True, NEXT_R, CHANDLER)):
        for P, m, uv in quay:
            k = -1 if turned else 1; at = [(ROAD + k * (a - OLD), y + k * (b - Y0), c + UP) for a, b, c in P]
            if m == "M_TwnWaySign":
                fore = min(b for _, b, _ in P) < Y0; lo, hi = own_part[fore]; to = front if fore else back; uv = [tuple(to[0] + (np.array(t) - lo) / (hi - lo) * (to[1] - to[0])) for t in uv]
                if not fore: continue
            s.face(at, m, uv)
        k = -1 if turned else 1; back_of(ROAD + k * (-22.55 - OLD), ROAD + k * (-18.15 - OLD), y + k * .1, k, back)
    export(s.done(30), "SM_Way_Boards", "boards")


# ---------------------------------------------------------------- the card in the door
def signs():
    """An enamel card of 38 by 20 cm with a brass edge on a small chain. x runs along the door, -y looks at the street with "Open"; turned half round it says "Closed". The hook is at height 0."""
    font, top, W, H, T = bpy.data.fonts.load(ROOT + "/Content/Slate/Fonts/OldStandardTT-Bold.ttf"), -.115, .19, .10, .004
    s = Shape("SM_Shop_Card"); z0 = top - 2 * H
    def round_(w, h, r, n=5):
        return [(sx * (w - r) + r * math.cos(a), sz * (h - r) + r * math.sin(a)) for sx, sz, q in ((1, 1, 0), (-1, 1, 1), (-1, -1, 2), (1, -1, 3)) for a in [(q + k / n) * math.pi / 2 for k in range(n + 1)]]
    mid, big, small, line = top - H, round_(W, H, .018), round_(W - .008, H - .008, .013), round_(W - .017, H - .017, .009); hair = round_(W - .0195, H - .0195, .008)
    for side, mat in ((-1, "M_TwnCardOpen"), (1, "M_TwnCardShut")):
        at = lambda p, y: (p[0] * -side, side * y, mid + p[1])   # seen from its own side the text runs from left to right
        turn = lambda P: P
        s.face(turn([at(p, T) for p in small]), mat)
        for a, b, y0, y1, m in ((big, small, T + .0012, T + .0012, "M_TwnBrass"), (line, hair, T + .0006, T + .0006, "M_TwnCardPaint")):
            for k in range(len(a)): j = (k + 1) % len(a); s.face(turn([at(a[k], y0), at(a[j], y0), at(b[j], y1), at(b[k], y1)]), m)
        for k in range(len(small)): j = (k + 1) % len(small); s.face(turn([at(small[k], T + .0012), at(small[j], T + .0012), at(small[j], T), at(small[k], T)]), "M_TwnBrass")
        c = bpy.data.curves.new("t", "FONT"); c.body, c.font, c.size, c.resolution_u = "OPEN" if side < 0 else "CLOSED", font, 1, 4
        o = bpy.data.objects.new("t", c); me = bpy.data.meshes.new_from_object(o); v = np.array([q.co[:2] for q in me.vertices]); lo, hi = v.min(0), v.max(0); k = min((2 * W - .075) / (hi - lo)[0], .098 / (hi - lo)[1])
        v = (v - (lo + hi) / 2) * k
        for q in me.polygons: s.face(turn([at(v[i], T + .0009) for i in q.vertices]), "M_TwnCardPaint")
        bpy.data.objects.remove(o); bpy.data.meshes.remove(me)
    for k in range(len(big)): j = (k + 1) % len(big); s.face([(big[k][0], -T - .0012, mid + big[k][1]), (big[j][0], -T - .0012, mid + big[j][1]), (big[j][0], T + .0012, mid + big[j][1]), (big[k][0], T + .0012, mid + big[k][1])], "M_TwnBrass")
    for x in (-1, 1):  # the chain: links as small flat rods from the hook to the corners
        n = 9
        for k in range(n):
            a, b = [np.array((x * (.004 + (W - .034) * t), 0, -.004 + (top + .006) * t)) for t in ((k + .06) / n, (k + .94) / n)]; d = b - a; e = np.array((-d[2], 0, d[0])) / np.linalg.norm(d) * .0022; f = np.array((0, .0022, 0))
            if k % 2: e, f = e * .45, f * 1.3
            for g, h in ((e, f), (f, -e), (-e, -f), (-f, e)): s.face([tuple(a + g), tuple(b + g), tuple(b + h), tuple(a + h)], "M_TwnBrass")
    s.turn([(0, -.012), (.011, -.012), (.014, -.004), (.011, .006), (0, .008)], "M_TwnBrass", 14)
    q = s.done(30); bm = bmesh.new(); bm.from_mesh(q.data)
    # every face looks away from the middle of the card
    for f in bm.faces:
        c = f.calc_center_median()
        if abs(f.normal.y) > .5 and abs(c.y) > .002 and c.z < top and f.normal.y * c.y < 0: f.normal_flip()
    bm.to_mesh(q.data); bm.free(); export(q, "SM_Shop_Card", "signs")


def words(s, text, mid, high, mat, wide=9., font="BarlowCondensed-Bold"):
    """Letters that lie on the plane y = mid[1] and look towards -y."""
    files = [f for f in sorted(os.listdir(ROOT + "/Content/Slate/Fonts")) if font.lower() in f.lower() and f.endswith(".ttf")] or ["OldStandardTT-Bold.ttf"]
    c = bpy.data.curves.new("t", "FONT"); c.body, c.font, c.size, c.resolution_u = text, bpy.data.fonts.load(ROOT + "/Content/Slate/Fonts/" + files[0], check_existing=True), 1, 3
    o = bpy.data.objects.new("t", c); me = bpy.data.meshes.new_from_object(o); v = np.array([q.co[:2] for q in me.vertices]); lo, hi = v.min(0), v.max(0); k = min(high / (hi - lo)[1], wide / (hi - lo)[0]); v = (v - (lo + hi) / 2) * k
    for q in me.polygons:
        P = [(mid[0] + v[i][0], mid[1], mid[2] + v[i][1]) for i in q.vertices]; n = np.cross(np.subtract(P[1], P[0]), np.subtract(P[2], P[0])); s.face(P if n[1] < 0 else P[::-1], mat)
    bpy.data.objects.remove(o); bpy.data.meshes.remove(me)


def rod(s, a, b, r, mat, n=8, r1=None):
    a, b = np.array(a, float), np.array(b, float); d = (b - a) / np.linalg.norm(b - a); u = np.cross(d, (0, 0, 1) if abs(d[2]) < .9 else (1, 0, 0)); u /= np.linalg.norm(u); w = np.cross(d, u); r1 = r if r1 is None else r1
    q = lambda p, k, R: tuple(p + (u * math.cos(k / n * TAU) + w * math.sin(k / n * TAU)) * R)
    for k in range(n): s.face([q(a, k, r), q(a, k + 1, r), q(b, k + 1, r1), q(b, k, r1)], mat)
    s.face([q(a, k, r) for k in range(n)][::-1], mat)
    if r1 > 1e-4: s.face([q(b, k, r1) for k in range(n)], mat)


def perch():
    """A small iron balcony high on a wall, for the marksman: 0 is where he stands, he looks towards -y. The wall is behind him, from about y .1 on."""
    s, I, R = Shape("SM_Perch"), "M_TwnIron", "M_TwnRust"; W, F, B, H = .92, -.72, .30, .98
    for k in range(13): y = F + .03 + (B - F - .03) * k / 12; s.box(-W, W, y - .022, y + .022, -.030, -.008, I)   # slats with gaps, he can be seen from below through them
    for x in (-W, -.3, .3, W): s.box(x - .025, x + .025, F, B, -.085, -.030, R if abs(x) < .5 else I)
    s.box(-W - .02, W + .02, F - .025, F + .012, -.095, .035, I)
    for x in (-W, W):
        s.box(x - .012, x + .012, F, B, -.02, .035, I)
        for y in (F, .08): rod(s, (x, y, -.03), (x, y, H), .017, I, 8); s.turn([(.017, H), (.030, H + .02), (.030, H + .035), (0, H + .055)], I, 10, (x, y, 0))
        for z, r in ((H - .02, .017), (.12, .010), (.80, .010)): rod(s, (x, F, z), (x, B, z), r, I, 8)
        for k in range(1, 7): y = F + .80 * k / 7; rod(s, (x, y, .12), (x, y, .80), .0075, I, 6)
        rod(s, (x, F + .10, -.06), (x, B, -.78), .020, I, 8); s.box(x - .05, x + .05, B - .22, B, -.86, -.70, R)          # bracket below
        rod(s, (x, F + .02, H), (x, B, 2.05), .011, I, 6); s.box(x - .05, x + .05, B - .22, B, 1.99, 2.11, R)               # stay above
    for z, r in ((H - .02, .017), (.12, .010), (.80, .010)): rod(s, (-W, F, z), (W, F, z), r, I, 8)
    for k in range(1, 16): x = -W + 2 * W * k / 16; rod(s, (x, F, .12), (x, F, .80), .0075, I, 6)
    for k in range(8): x = -W + 2 * W * (k + .5) / 8; rod(s, (x - .05, F, .89), (x + .05, F, .89), .007, I, 5); rod(s, (x, F, .80), (x, F, H - .02), .007, I, 5)
    export(s.done(), "SM_Perch", "perch")


def waysin():
    """What one climbs and lifts to get into the shop: an iron ladder up the wall beside it, and a grate in the pavement before its window."""
    I, R = "M_TwnIron", "M_TwnRust"
    # the ladder: 0 is the wall at the ground, he stands at -y. The roof edge is at 15.7
    s, H, Y = Shape("SM_Way_Ladder"), 16.5, -.17
    for x in (-.22, .22):
        s.box(x - .010, x + .010, Y - .030, Y + .030, .32, H, I); rod(s, (x, Y, H), (x, Y + .10, H + .09), .016, I, 8); rod(s, (x, Y + .10, H + .09), (x, .42, H + .09), .016, I, 8); rod(s, (x, .42, H + .09), (x, .42, 15.72), .016, I, 8)
        for k in range(7): z = .9 + k * 2.35; s.box(x - .022, x + .022, Y, .012, z - .006, z + .006, I); s.box(x - .045, x + .045, -.012, .006, z - .07, z + .07, R)
    for k in range(int((H - .5) / .30)): rod(s, (-.22, Y, .50 + k * .30), (.22, Y, .50 + k * .30), .0135, "M_TwnZinc", 8)   # worn bright by boots, so that one finds it in the dark
    export(s.done(), "SM_Way_Ladder", "waysin")
    # the grate: 0 is the middle of its edge at the wall, on the pavement; it reaches .74 towards -y. Below it is dark
    s, W, L = Shape("SM_Way_GrateFrame"), .47, .74
    s.box(-W, W, -L, 0, .001, .004, "M_TwnPit")
    for x in (-W - .035, W): s.box(x, x + .035, -L - .035, .035, .0, .016, I)
    for y in (-L - .035, 0): s.box(-W, W, y, y + .035, .0, .016, I)
    for k in range(5): x = -.36 + k * .18; s.box(x - .012, x + .012, -L, 0, .004, .0055, R)   # the rungs down there, seen dimly
    export(s.done(), "SM_Way_GrateFrame", "waysin")
    s = Shape("SM_Way_GrateLid")   # hinged at y 0
    for x in (-W + .004, W - .034): s.box(x, x + .03, -L + .004, -.004, .006, .026, I)
    for y in (-L + .004, -.034): s.box(-W + .034, W - .034, y, y + .03, .006, .026, I)
    for k in range(1, 20): x = -W + .034 + (2 * W - .068) * k / 20; s.box(x - .006, x + .006, -L + .034, -.034, .008, .025, I)
    for k in range(1, 4): y = -L * k / 4; s.box(-W + .034, W - .034, y - .006, y + .006, .008, .022, I)
    s.box(-.06, .06, -L + .03, -L + .11, .010, .028, R); s.ring(.030, .005, I, 20, 6)
    for i in range(len(s.v) - 20 * 6 * 4, len(s.v)): x, y, z = s.v[i]; s.v[i] = (y, z * .9 - L + .075, x + .034)   # the ring to lift it lies flat
    for x in (-.30, .30): rod(s, (x - .05, 0, .016), (x + .05, 0, .016), .012, R, 8)
    export(s.done(), "SM_Way_GrateLid", "waysin")


def yard():
    """A lamp for the walls of the back yards: an iron arm with a wide enamel shade. 0 is the wall at the height of the arm, it looks towards -y (nr_plan.yard_lamps)."""
    s, I = Shape("SM_YardLamp"), "M_TwnIron"; s.box(-.09, .09, -.025, 0, -.22, .22, I)
    for z in (-.16, .16): rod(s, (0, -.02, z), (0, -.04, z), .018, I, 6)
    P = [(-.02, 0), (-.35, .22), (-.85, .30), (-1.12, .24), (-1.20, .10)]
    for a, b in zip(P, P[1:]): rod(s, (0, a[0], a[1]), (0, b[0], b[1]), .022, I, 8)
    rod(s, (0, -.02, -.16), (0, -.62, .27), .010, I, 6); rod(s, (0, -.03, .10), (0, -.03, -2.1), .012, I, 6)
    s.turn([(.045, .12), (.06, .06), (.16, .02), (.27, -.06), (.275, -.075), (.255, -.065), (.15, .0), (.04, .03)], "M_TwnSlate", 28, (0, -1.20, 0)); s.turn([(0, -.11), (.05, -.09), (.066, -.04), (.045, .02), (.03, .04)], "M_TwnGateLamp", 18, (0, -1.20, 0)); export(s.done(), s.name, "yard")


def ads():
    """Advertisements painted on the blank sides of the houses, long ago, and the lamps over some of them; and the lamp under the railway. 0 is the wall at the lower edge, they look towards -y (nr_plan.wall_ads, rail_lamps).
    The paint lies on the bricks: M_TwnGhost in nr_town_looks.py lets them show through and has worn places. All the firms are our own."""
    A, W, H = "M_TwnAd", 4.2, 6.6
    def start(n, ground):
        s = Shape("SM_Ad_" + n); s.face([(-W, -.012, 0), (W, -.012, 0), (W, -.012, H), (-W, -.012, H)], A + ground); return s
    def poly(s, P, mat, k=1):
        y = -.012 - .005 * k; P = [(x, y, z) for x, z in P]; n = sum(a[0] * b[2] - b[0] * a[2] for a, b in zip(P, P[1:] + P[:1])); s.face(P if n > 0 else P[::-1], A + mat)
    def rect(s, x0, x1, z0, z1, mat, k=1): poly(s, [(x0, z0), (x1, z0), (x1, z1), (x0, z1)], mat, k)
    def disc(s, x, z, r, mat, k=1, rz=None, n=36): poly(s, [(x + r * math.cos(TAU * i / n), z + (rz or r) * math.sin(TAU * i / n)) for i in range(n)], mat, k)
    def rim(s, mat, a=.14, b=.09):
        for q in ((-W + a, W - a, a, a + b), (-W + a, W - a, H - a - b, H - a), (-W + a, -W + a + b, a + b, H - a - b), (W - a - b, W - a, a + b, H - a - b)): rect(s, *q, mat)
    def say(s, t, x, z, high, mat, wide=7.6, font="BarlowCondensed-Bold", k=2): words(s, t, (x, -.012 - .005 * k, z), high, A + mat, wide, font)
    def stroke(s, P, w, mat, k=1):
        for a, b in zip(P, P[1:]): d = math.hypot(b[0] - a[0], b[1] - a[1]); u, v = -(b[1] - a[1]) / d * w / 2, (b[0] - a[0]) / d * w / 2; poly(s, [(a[0] + u, a[1] + v), (b[0] + u, b[1] + v), (b[0] - u, b[1] - v), (a[0] - u, a[1] - v)], mat, k)
    def end(s): s.uv = [(u / 1.8, v / 1.8) for u, v in s.uv]; export(s.done(0), s.name, "ads")     # as large as the bricks of the walls
    s = start("Gull", "Teal"); rim(s, "Cream"); disc(s, 0, 4.75, 1.25, "Gold")      # the laundry whose vans drive here
    poly(s, [(-2.9, 5.35), (-1.9, 5.5), (-.9, 5.15), (-.15, 4.62), (.2, 4.66), (.95, 5.3), (1.9, 5.75), (2.95, 5.65), (2.0, 5.4), (1.2, 4.85), (.62, 4.25), (.95, 3.95), (.2, 4.02), (-.35, 4.12), (-.9, 4.6), (-1.9, 5.1)], "Cream", 2)
    say(s, "GULL LAUNDRY", 0, 2.75, 1.35, "Cream"); say(s, "WHITE AS THE MORNING", 0, 1.55, .62, "Gold", 7.2); say(s, "HARBOR 0417", 0, .72, .42, "Cream", 3.2, "BarlowCondensed-SemiBold"); rect(s, -3.7, -2.0, .68, .76, "Cream"); rect(s, 2.0, 3.7, .68, .76, "Cream"); end(s)
    s = start("Owl", "Navy"); rim(s, "Gold"); disc(s, -2.05, 4.05, 1.75, "Gold")
    poly(s, [(-2.05 + .88 * math.cos(TAU * i / 28), 3.75 + 1.18 * math.sin(TAU * i / 28)) for i in range(28)], "Black", 2); poly(s, [(-2.85, 5.45), (-2.5, 4.95), (-1.6, 4.95), (-1.25, 5.45), (-1.28, 4.3), (-2.82, 4.3)], "Black", 3)
    for g in (-1, 1): disc(s, -2.05 + g * .36, 4.55, .32, "Cream", 4); disc(s, -2.05 + g * .33, 4.55, .15, "Black", 5); stroke(s, [(-2.05 + g * .25, 2.62), (-2.05 + g * .25, 2.4)], .1, "Gold", 4)
    poly(s, [(-2.17, 4.33), (-1.93, 4.33), (-2.05, 4.02)], "Gold", 5); [stroke(s, [(-2.5 + .1 * j, 3.7 - .3 * j), (-2.05, 3.5 - .3 * j), (-1.6 - .1 * j, 3.7 - .3 * j)], .06, "Navy", 4) for j in range(3)]; stroke(s, [(-3.5, 2.36), (-.6, 2.36)], .12, "Cream", 3)
    say(s, "OWL", 1.85, 4.75, 1.7, "Cream", 3.6, "Limelight"); say(s, "COCOA", 1.85, 3.2, .95, "Gold", 3.6); say(s, "SLEEP WELL,", 0, 1.55, .62, "Cream", 7); say(s, "PORT SORROW", 0, .8, .62, "Cream", 7); end(s)
    s = start("Light", "Cream"); rim(s, "Navy"); disc(s, 0, 4.9, .95, "Gold"); rect(s, -.36, .36, 3.55, 4.12, "Navy", 2); [rect(s, -.42, .42, 3.58 + j * .18, 3.66 + j * .18, "Cream", 3) for j in range(3)]; stroke(s, [(-.3, 4.15), (-.22, 4.95), (0, 4.7), (.22, 4.95), (.3, 4.15)], .06, "Red", 2)
    for k in range(9): a = math.radians(-10 + 25 * k); poly(s, [(1.15 * math.cos(a - .05), 4.9 + 1.15 * math.sin(a - .05)), (1.15 * math.cos(a + .05), 4.9 + 1.15 * math.sin(a + .05)), (1.62 * math.cos(a), 4.9 + 1.4 * math.sin(a))], "Red", 1)
    say(s, "LEAVE A LIGHT ON", 0, 2.6, 1.15, "Red", 7.6); rect(s, -W + .23, W - .23, .55, 1.7, "Navy"); say(s, "SORROW ELECTRIC", 0, 1.12, .72, "Cream", 7.2); end(s)
    s = start("Comet", "Red"); rim(s, "Cream")
    for j, c in enumerate(("Cream", "Gold", "Cream", "Gold", "Cream")): o = (j - 2) * .17; poly(s, [(-3.75, 4.1 + o * 2.3), (-3.75, 4.1 + o * 2.3 + .12), (1.9, 5.55 + o + .13), (1.9, 5.55 + o)], c, 1)
    poly(s, [(2.3 + (1.0 if i % 2 == 0 else .42) * math.sin(TAU * i / 10), 5.35 + (1.0 if i % 2 == 0 else .42) * math.cos(TAU * i / 10)) for i in range(10)], "Cream", 2)
    say(s, "COMET", 0, 2.95, 1.55, "Cream", 7.4, "Limelight"); say(s, "COFFEE, ALL NIGHT", 0, 1.5, .75, "Gold", 7.2); say(s, "5 CENTS", 0, .72, .46, "Cream", 3, "BarlowCondensed-SemiBold"); end(s)
    s = start("Radio", "Black"); rim(s, "Red"); stroke(s, [(-3.15, 2.5), (-2.35, 5.6), (-1.55, 2.5)], .09, "Cream"); [stroke(s, [(-2.35 - .8 * (1 - q), 2.5 + 3.1 * q), (-2.35 + .8 * (1 - q - .17), 2.5 + 3.1 * (q + .17))], .06, "Cream") for q in (0, .2, .4, .6)]; [stroke(s, [(-2.35 + .8 * (1 - q), 2.5 + 3.1 * q), (-2.35 - .8 * (1 - q - .17), 2.5 + 3.1 * (q + .17))], .06, "Cream") for q in (0, .2, .4, .6)]
    for r in (.45, .8, 1.15):
        for g in (0, math.pi): stroke(s, [(-2.35 + r * math.cos(g + t), 5.6 + r * .75 * math.sin(g + t)) for t in [-.6 + .15 * i for i in range(9)]], .09, "Red")
    disc(s, -2.35, 5.6, .14, "Red", 2); say(s, "RADIO", 1.3, 5.2, 1.1, "Cream", 4.8); say(s, "SORROW", 1.3, 3.85, 1.1, "Cream", 4.8); say(s, "1240", 1.3, 2.72, .8, "Gold", 4.6); say(s, "SOMEBODY IS LISTENING", 0, 1.15, .85, "Cream", 7.4); end(s)
    s = start("Fish", "Green"); rim(s, "Cream"); F = [(-2.5 + 5.0 * t, 4.75 + .95 * math.sin(math.pi * t) ** .8) for t in [i / 14 for i in range(15)]]; poly(s, F + [(x, 9.5 - z) for x, z in F[::-1]][1:-1], "Cream", 1); poly(s, [(2.3, 4.75), (3.35, 5.6), (3.05, 4.75), (3.35, 3.9)], "Cream", 2); disc(s, -1.75, 4.95, .2, "Black", 2); disc(s, -1.8, 4.98, .07, "Cream", 3); stroke(s, [(-1.15, 5.45), (-.95, 4.75), (-1.15, 4.05)], .08, "Green", 2)
    for i in range(4):
        for j in range(3 - i // 3): x, z = -.35 + i * .58 + (j % 2) * .28, 5.2 - j * .42; stroke(s, [(x - .12, z + .16), (x + .08, z), (x - .12, z - .16)], .05, "Green", 2)
    say(s, "NEPTUNE", 0, 3.0, 1.15, "Cream", 7.4); say(s, "SARDINES", 0, 1.85, .8, "Gold", 7); say(s, "FRESH FROM PIER 9", 0, .85, .6, "Cream", 7); end(s)
    s, I = Shape("SM_Ad_Lamps"), "M_TwnIron"; rod(s, (-3.6, -.06, 0), (3.6, -.06, 0), .022, I, 8)                     # three lamps on one pipe: 0 is the upper edge of the picture
    for x in (-2.7, 0, 2.7):
        s.box(x - .05, x + .05, -.08, 0, -.07, .07, I); P = [(-.06, 0), (-.3, .32), (-.8, .42), (-1.15, .30), (-1.25, .16)]
        for a, b in zip(P, P[1:]): rod(s, (x, a[0], a[1]), (x, b[0], b[1]), .018, I, 7)
        s.turn([(.04, .20), (.07, .14), (.20, .02), (.21, 0), (.19, .012), (.05, .11)], "M_TwnSlate", 22, (x, -1.25, 0)); s.turn([(0, .0), (.045, .02), (.055, .06), (.03, .11)], "M_TwnGateLamp", 14, (x, -1.25, 0))
    export(s.done(), s.name, "ads")
    s = Shape("SM_RailLamp"); s.box(-.12, .12, -.06, .06, -.03, 0, I); rod(s, (0, 0, -.03), (0, 0, -.42), .020, I, 8)          # 0 is the beam it hangs from
    s.turn([(.05, -.40), (.07, -.48), (.20, -.54), (.36, -.66), (.37, -.69), (.34, -.67), (.18, -.57), (.05, -.52)], "M_TwnSlate", 28); s.turn([(0, -.76), (.06, -.74), (.08, -.67), (.05, -.58), (.03, -.52)], "M_TwnGateLamp", 18)
    for k in range(6): a = TAU * k / 6; rod(s, (.10 * math.cos(a), .10 * math.sin(a), -.56), (.10 * math.cos(a), .10 * math.sin(a), -.79), .006, I, 5)
    s.turn([(.105, -.79), (.105, -.80), (.0, -.81)], I, 12); export(s.done(), s.name, "ads")


def finds():
    """What the secrets of the town talk about (Secrets in NRDrive.h). All look towards -y; 0 is the wall, or the ground."""
    I, R, B, K, P, T = "M_TwnIron", "M_TwnRust", "M_TwnBrass", "M_TwnBake", "M_TwnPaper", "M_TwnTin"; ex = lambda s: export(s.done(), s.name, "finds")
    def disc(s, c, r, mat, n=28): s.face([(c[0] + r * math.sin(-TAU * k / n), c[1], c[2] + r * math.cos(TAU * k / n)) for k in range(n)], mat)
    # 0: a crate with a lantern, a flask and a cup on it. The chair beside it is the banker's chair of the shop
    s = Shape("SM_Find_Watch"); W = .24
    for z in (.02, .17, .32): s.box(-W, W, -W, W, z, z + .11, "M_TwnCrate")
    for x in (-W + .02, W - .02):
        for y in (-W - .012, W): s.box(x - .035, x + .035, y, y + .012, 0, .45, "M_TwnCrate")
    s.box(-W - .01, W + .01, -W - .01, W + .01, .43, .455, "M_TwnCrate"); at = (-.09, .05, .455)
    s.turn([(.065, 0), (.070, .012), (.066, .045), (.030, .055), (.034, .065)], I, 20, at); s.turn([(.034, .065), (.050, .095), (.048, .135), (.030, .165)], "M_TwnGateLamp", 20, at); s.turn([(.032, .165), (.055, .172), (.040, .20), (.018, .215), (0, .216)], I, 20, at)
    for x in (-.068, .068): rod(s, (at[0] + x, at[1], .47), (at[0] + x, at[1], .64), .005, I, 6)
    for k in range(8): a, b = math.pi * k / 8, math.pi * (k + 1) / 8; rod(s, (at[0] + .068 * math.cos(a), at[1], .64 + .07 * math.sin(a)), (at[0] + .068 * math.cos(b), at[1], .64 + .07 * math.sin(b)), .003, I, 5)
    s.turn([(.040, 0), (.042, .01), (.042, .19), (.030, .215), (.022, .22)], "M_TwnFlask", 20, (.10, .08, .455)); s.turn([(.030, .22), (.031, .27), (.027, .285), (0, .286)], T, 18, (.10, .08, .455))
    s.turn([(.027, 0), (.033, .055), (.030, .055), (.026, .012), (0, .012)], T, 16, (.06, -.10, .455)); s.turn([(.0285, .038), (0, .038)], K, 16, (.06, -.10, .455))
    s.box(-.20, -.04, -.20, -.08, .456, .459, P); s.box(-.17, -.03, -.19, -.07, .459, .461, P); ex(s)   # his notes
    # 1: a telephone on the wall, with its sign and a small lamp; 0 is the middle of the phone
    s = Shape("SM_Find_Phone"); s.box(-.23, .23, -.022, 0, -.36, .52, "M_TwnSlate"); s.box(-.12, .12, -.15, -.022, -.24, .22, K)
    s.box(-.125, .125, -.155, -.145, -.245, -.215, T); s.box(-.125, .125, -.155, -.145, .195, .225, T); s.box(-.07, .07, -.156, -.15, -.19, -.11, T)
    for x in (-.06, 0, .06): s.turn([(.018, 0), (.018, .012), (.011, .012)], T, 14, (x, -.10, .22))
    for r, y, m in ((.075, -.158, T), (.062, -.162, K), (.030, -.166, P)): disc(s, (0, y, .06), r, m)
    for k in range(10): a = .5 + k * .52; disc(s, (.046 * math.sin(a), -.1645, .06 + .046 * math.cos(a)), .009, P, 10)
    rod(s, (-.165, -.10, -.11), (-.165, -.10, .11), .016, K, 10)
    for z, e in ((.12, 1), (-.12, -1)): rod(s, (-.165, -.10, z - .02 * e), (-.165, -.065, z + .005 * e), .030, K, 14, .026)
    rod(s, (-.12, -.09, .07), (-.175, -.085, .07), .010, T, 8)
    L = [(-.165 + .06 * math.sin(k / 12 * math.pi), -.09, -.14 - .17 * math.sin(k / 12 * math.pi) * 1.0 - 0 * k) for k in range(13)]; L = L[:-1] + [(-.08, -.09, -.235)]
    for a, b in zip(L, L[1:]): rod(s, a, b, .005, I, 6)
    s.box(-.22, .22, -.030, -.022, .32, .46, P); words(s, "TELEPHONE", (0, -.032, .39), .062, "M_TwnTagInk", .40); rod(s, (0, 0, .58), (0, -.16, .60), .010, I, 8); s.turn([(.02, .62), (.10, .565), (.104, .555), (.02, .60)], I, 20, (0, -.18, 0)); s.turn([(0, .535), (.026, .55), (.022, .58)], "M_TwnGateLamp", 14, (0, -.18, 0)); ex(s)
    # 2: under a small work lamp, a letter stuck behind a strap of the iron post, and a chalk arrow that points at it
    s = Shape("SM_Find_Letter"); c, d = math.cos(.16), math.sin(.16); q = lambda x, y, z: (x * c - z * d, y, x * d + z * c)
    for y0, m in ((-.012, P),):
        for X in ([(-.10, y0, -.07), (.10, y0, -.07), (.10, y0, .07), (-.10, y0, .07)],): s.face([q(*p) for p in X], m)
        s.face([q(*p) for p in [(-.10, y0 + .004, .07), (.10, y0 + .004, .07), (.10, y0 + .004, -.07), (-.10, y0 + .004, -.07)]], m)
    for a, b in (((-.10, .07), (0, -.01)), ((.10, .07), (0, -.01))): rod(s, q(a[0], -.0125, a[1]), q(b[0], -.0125, b[1]), .0012, "M_TwnCrate", 4)
    s.box(-.17, .17, -.019, -.004, -.055, -.030, R); ex(s)
    s = Shape("SM_Find_Chalk")
    for a, b in (((-.10, -.52), (.01, -.14)), ((.01, -.14), (-.075, -.20)), ((.01, -.14), (.055, -.235))): u = (b[0] - a[0], b[1] - a[1]); l = math.hypot(*u); n = (-u[1] / l * .010, u[0] / l * .010); s.face([(p[0] + g * n[0], -.002, p[1] + g * n[1]) for p, g in ((a, 1), (a, -1), (b, -1), (b, 1))], P); s.face([(p[0] + g * n[0], -.002, p[1] + g * n[1]) for p, g in ((b, 1), (b, -1), (a, -1), (a, 1))], P)
    s.box(-.04, .04, -.012, 0, .60, .72, I); rod(s, (0, 0, .69), (0, -.17, .71), .010, I, 8); s.turn([(.02, .73), (.095, .675), (.099, .665), (.02, .71)], I, 20, (0, -.19, 0)); s.turn([(0, .645), (.026, .66), (.022, .69)], "M_TwnGateLamp", 14, (0, -.19, 0))
    ex(s)
    # 4: a station clock in a case. 0 is the middle of its dial. The door of the case opens when the riddle is solved
    s = Shape("SM_Find_Clock"); G = "M_TwnFlask"
    N = 40; ring = lambda r, y: [(r * math.sin(TAU * k / N), y, r * math.cos(TAU * k / N)) for k in range(N)]
    def hoop(r0, y0, r1, y1, mat):
        a, b = ring(r0, y0), ring(r1, y1)
        for k in range(N): j = (k + 1) % N; s.face([a[k], a[j], b[j], b[k]], mat)
    hoop(.245, 0, .245, -.13, G); hoop(.245, -.13, .225, -.155, B); hoop(.225, -.155, .205, -.140, B); disc(s, (0, -.132, 0), .21, "M_TwnDial", N)
    for k in range(60):
        a = TAU * k / 60; r0, w = (.160, .007) if k % 15 == 0 else (.172, .0045) if k % 5 == 0 else (.190, .0015); u, v = (math.sin(a), math.cos(a)), (math.cos(a), -math.sin(a)); s.face([(u[0] * r + v[0] * e, -.1335, u[1] * r + v[1] * e) for r, e in ((r0, -w), (r0, w), (.198, w), (.198, -w))], K)
    words(s, "PORT SORROW", (0, -.1335, .085), .022, K, .16)
    for x0, x1, z0, z1 in ((-.17, -.15, -.72, -.20), (.15, .17, -.72, -.20), (-.17, .17, -.74, -.72)): s.box(x0, x1, -.13, 0, z0, z1, G)
    s.box(-.15, .15, -.012, 0, -.72, -.20, "M_TwnPit"); s.box(-.15, .15, -.12, -.012, -.56, -.548, G)
    s.box(-.19, .19, -.15, 0, -.77, -.74, B)
    # the mask of tin: a face without a name, leaning in the case; the key hangs under it
    m = lambda u, v: (.075 * u * (1 - .22 * max(0, -v) ** 2), -.040 - .050 * math.sqrt(max(0, 1 - (u * .95) ** 2)) * (1 - .25 * v * v), -.44 + .095 * v)
    n = 12
    for i in range(n):
        for j in range(n):
            u0, u1, v0, v1 = (-1 + 2 * i / n, -1 + 2 * (i + 1) / n, -1 + 2 * j / n, -1 + 2 * (j + 1) / n); uc, vc = (u0 + u1) / 2, (v0 + v1) / 2
            if uc * uc + vc * vc * .82 > 1.02: continue
            eye = abs(abs(uc) - .42) < .20 and abs(vc - .25) < .12; s.face([m(u0, v0), m(u1, v0), m(u1, v1), m(u0, v1)], "M_TwnPit" if eye else T)
    rod(s, (.02, -.05, -.60), (.02, -.05, -.69), .005, B, 8)
    for k in range(12): a, b = k / 12 * TAU, (k + 1) / 12 * TAU; rod(s, (.02 + .018 * math.cos(a), -.05, -.585 + .018 * math.sin(a)), (.02 + .018 * math.cos(b), -.05, -.585 + .018 * math.sin(b)), .004, B, 6)
    s.box(.02, .045, -.053, -.047, -.69, -.682, B); s.box(.02, .040, -.053, -.047, -.672, -.664, B); ex(s)
    s = Shape("SM_Find_ClockDoor"); s.box(0, .30, -.018, 0, -.52, 0, G); s.box(.03, .27, -.022, -.018, -.49, -.03, B); s.box(.04, .26, -.024, -.020, -.48, -.04, G); s.turn([(.009, 0), (.012, .012), (.008, .024), (0, .025)], B, 12, (.275, -.030, -.26)); ex(s)   # hinged at x 0, hangs down
    for name, l, w in (("SM_Find_HandH", .115, .010), ("SM_Find_HandM", .175, .006)):
        s = Shape(name); s.face([(-w, 0, -.03), (w, 0, -.03), (w * .6, 0, l), (-w * .6, 0, l)], K); disc(s, (0, -.001, 0), .014, K, 14); ex(s)


def nooks():
    from kit import nooks as n
    for o in n.all_of_them(): export(bare(o), o.name, "nooks")


def night():
    ex = lambda o: export(o, o.name, "night")
    # half of the alley gate: hinged at x 0, it reaches to x 1.5, 2.2 m high; its sign looks towards -y
    s, W, H = Shape("SM_Gate_Leaf"), 1.5, 2.2
    for x in (.03, W - .03): s.box(x - .03, x + .03, -.03, .03, .06, H - .12, "M_TwnIron")
    for z, h in ((.09, .035), (1.05, .03), (H - .16, .035)): s.box(.06, W - .06, -.018, .018, z - h, z + h, "M_TwnIron")
    for k in range(1, 11):
        x = .03 + (W - .06) * k / 11; rod(s, (x, 0, .09), (x, 0, H - .09), .0105, "M_TwnIron", 8); rod(s, (x, 0, H - .09), (x, 0, H - .01), .019, "M_TwnIron", 6, .0)
        if k % 2: rod(s, (x - .035, 0, 1.05 + .16), (x + .035, 0, 1.05 + .16), .008, "M_TwnIron", 6)
    rod(s, (.05, .022, .12), (W - .05, .022, 1.02), .013, "M_TwnIron", 6)
    for z in (.32, H - .34): s.box(-.055, .035, -.038, .038, z - .045, z + .045, "M_TwnRust")
    s.box(W - .075, W + .012, -.045, .045, 1.00, 1.16, "M_TwnRust")
    for y, e in ((-.028, -1), (.028, 1)):  # the sign can be read from both sides
        s.box(.36, 1.14, y - .004, y + .004, 1.28, 1.66, "M_TwnTagInk"); s.box(.375, 1.125, y + e * .0055 - .002, y + e * .0055 + .002, 1.295, 1.645, "M_TwnGateSign")
        t = Shape("t"); words(t, "PRIVATE ALLEY", (0, 0, 1.555), .085, "M_TwnTagInk", .66); words(t, "LOCKED AT NIGHT", (0, 0, 1.43), .06, "M_TwnTagInk", .62); words(t, "DELIVERIES 8 TO 5", (0, 0, 1.345), .042, "M_TwnTagInk", .56)
        for f in t.f: s.face([(.75 + (t.v[i][0] if e < 0 else -t.v[i][0]), y + e * .0095, t.v[i][2]) for i in f], "M_TwnTagInk")
    ex(s.done())
    s = Shape("SM_Gate_Post"); s.box(-.06, .06, -.06, .06, 0, 2.42, "M_TwnIron"); s.box(-.08, .08, -.08, .08, 0, .10, "M_TwnRust"); s.turn([(.055, 2.42), (.075, 2.47), (.055, 2.53), (.02, 2.57), (0, 2.575)], "M_TwnIron", 12); ex(s.done())
    # an iron bow from post to post, 4.3 m, with a caged lamp in the middle; the bulb by itself, so that it can be out by day
    s = Shape("SM_Gate_Arch"); P = [(-2.15 + 4.3 * k / 16, 0, 2.44 + .52 * math.sin(math.pi * k / 16)) for k in range(17)]; Q = [(x, 0, z - .16) if 0 < k < 16 else (x, 0, z) for k, (x, _, z) in enumerate(P)]
    for L in (P, Q):
        for a, b in zip(L, L[1:]): rod(s, a, b, .018, "M_TwnIron", 8)
    for k in range(2, 15, 2): rod(s, P[k], Q[k], .010, "M_TwnIron", 6)
    s.turn([(.012, 2.80), (.012, 2.74), (.05, 2.73), (.17, 2.65), (.175, 2.635), (.04, 2.68)], "M_TwnIron", 24)
    for k in range(6): a = k / 6 * TAU; q = lambda r, z: (r * math.cos(a), r * math.sin(a), z); rod(s, q(.085, 2.67), q(.085, 2.54), .004, "M_TwnIron", 5); rod(s, q(.085, 2.54), q(.0, 2.49), .004, "M_TwnIron", 5)
    ex(s.done()); s = Shape("SM_Gate_Bulb"); s.turn([(.028, 2.68), (.035, 2.64), (.055, 2.60), (.055, 2.56), (.035, 2.525), (0, 2.515)][::-1], "M_TwnGateLamp", 18); ex(s.done())
    # the chain between the two halves: links in turn flat and upright, a padlock in the middle. x runs from one half to the other
    def links(s, P, r=.0085, l=.062, w=.020):
        for k, (a, b) in enumerate(zip(P, P[1:])):
            a, b = np.array(a, float), np.array(b, float); m, d = (a + b) / 2, (b - a) / np.linalg.norm(b - a); u = np.cross(d, (0, 1, 0)); u /= np.linalg.norm(u); u = u if k % 2 else np.cross(d, u); L = []
            for i in range(12): t = i / 12 * TAU; L.append(m + d * (math.cos(t) * l * .62) + u * (math.sin(t) * w))
            for i in range(12): rod(s, L[i], L[(i + 1) % 12], r, "M_TwnLink", 5)
    s = Shape("SM_Gate_Chain"); n = 27; hang = lambda t, low: (-.70 + 1.40 * t, 0, 1.08 - low * (1 - (2 * t - 1) ** 2))
    links(s, [hang(k / n, .16) for k in range(n + 1)]); links(s, [np.add(hang(k / n, .30), (0, .03, 0)) for k in range(n + 1)])
    s.box(-.055, .055, -.03, .028, .74, .86, "M_TwnBrass"); s.box(-.040, .040, -.034, -.0295, .755, .845, "M_TwnLink"); s.box(-.008, .008, -.036, -.033, .775, .815, "M_TwnIron")
    for x in (-.034, .034): rod(s, (x, 0, .86), (x, 0, .915), .009, "M_TwnLink", 8)
    for k in range(8): a, b = k / 8 * math.pi, (k + 1) / 8 * math.pi; rod(s, (.034 * math.cos(a), 0, .915 + .034 * math.sin(a)), (.034 * math.cos(b), 0, .915 + .034 * math.sin(b)), .009, "M_TwnLink", 8)
    s.box(-.24, .24, -.006, .006, .50, .72, "M_TwnTagInk"); s.box(-.225, .225, -.009, .009, .515, .705, "M_TwnGateSign")  # a pale plate: it shows from ten metres that something hangs there
    for e in (-1, 1):
        t = Shape("t"); words(t, "NO ENTRY", (0, 0, .61), .095, "M_TwnTagInk", .40)
        for f in t.f: s.face([(-e * t.v[i][0], e * .0125, t.v[i][2]) for i in f], "M_TwnTagInk")
    for x in (-.19, .19): rod(s, (x, 0, .72), (x, .015, .84), .004, "M_TwnLink", 5)
    ex(s.done(60))
    s, r = Shape("SM_Gate_ChainDown"), np.random.default_rng(5); P, a, p = [], 0., np.array((-.5, 0., .012))
    for k in range(48): P.append(tuple(p)); a += r.uniform(-.5, .62); p = p + np.array((math.cos(a) * .052, math.sin(a) * .052, 0)); p[2] = .012 + .012 * r.random()
    links(s, P); s.box(.05, .16, -.10, .02, .0, .05, "M_TwnBrass"); ex(s.done(60))
    # a fur coat on its hanger: the hook is at 0, the front looks towards -y
    for name, main, dark, long, pelts in (("SM_Fur_Mink", "M_TwnMink", "M_TwnMinkDark", 1.08, 14), ("SM_Fur_Fox", "M_TwnFox", "M_TwnFoxDark", .84, 9)):
        s, r, N, R = Shape(name), np.random.default_rng(pelts), pelts * 4, 20; fox = name.endswith("Fox")
        def out(P, n, mat): s.face(P if np.dot(np.cross(np.subtract(P[1], P[0]), np.subtract(P[2], P[0])), n) > 0 else P[::-1], mat)
        def hair(p, n, many, long_):  # tufts that lie down over the skin and stand off a little, so that the edge of the coat is soft
            for _ in range(many):
                n1 = n / max(np.linalg.norm(n), 1e-6); side = np.cross(n1, (0, 0, 1)); side = side / max(np.linalg.norm(side), 1e-6); d = np.array((0, 0, -1.)) + n1 * r.uniform(.18, .55) + side * r.uniform(-.35, .35); d /= np.linalg.norm(d); l, w = long_ * r.uniform(.6, 1.3), long_ * r.uniform(.12, .22); b = p + side * r.uniform(-.014, .014) + np.array((0, 0, r.uniform(-.014, .014)))
                out([tuple(b - side * w), tuple(b + side * w), tuple(b + d * l * .6 + side * w * .7 + n1 * .003), tuple(b + d * l)], n1, dark if r.random() < .42 else main)
        def skin(form, n, rows, stripes, rough):
            G = [[np.array(form(k / n * TAU, i / rows)) for k in range(n)] for i in range(rows + 1)]; noise = r.normal(0, rough, (rows + 1, n)); C = [sum(g) / n for g in G]
            V = [[tuple(G[i][k] + (G[i][k] - C[i]) * np.array((1, 1, 0)) / max(np.linalg.norm((G[i][k] - C[i])[:2]), .01) * (noise[i][k] + .006 * abs(math.cos(k / n * stripes * math.pi)) - .004 * (i % 4 == 0)) - np.array((0, 0, abs(noise[i][k]) * 1.4))) for k in range(n)] for i in range(rows + 1)]
            for i in range(rows):
                for k in range(n):
                    j = (k + 1) % n; m = (np.array(V[i][k]) + V[i + 1][j]) / 2; o = m - (C[i] + C[i + 1]) / 2; o[2] = 0; out([V[i][k], V[i + 1][k], V[i + 1][j], V[i][j]], o, dark)
                    hair(m, o, 5 if fox else 4, .052 if fox else .030)
        def body(t, v):
            z = -.10 - v * (long - .10); w = np.interp(v, (0, .05, .11, .3, .6, 1), (.060, .125, .205, .215, .245, .300)); d = np.interp(v, (0, .1, .4, 1), (.045, .066, .080, .098)); c, q = math.cos(t), math.sin(t)
            return (w * math.copysign(abs(c) ** .8, c), d * math.copysign(abs(q) ** .8, q) - (.012 if q < 0 and abs(c) < .16 else 0), z - .05 * abs(c) * (1 - min(1, v * 6)))
        skin(body, N, R, pelts, .002)
        for e in (-1, 1):
            def sleeve(t, v): z = -.17 - v * .56; w = np.interp(v, (0, .15, .9, 1), (.058, .068, .064, .078)); return (e * (.205 + .055 * math.sin(v * 1.4)) + w * math.cos(t), -.006 - .02 * v + w * .95 * math.sin(t), z)
            skin(sleeve, 16, 12, 6, .002)
        def collar(t, v):  # a shawl from the neck down both sides of the front
            a = (t / TAU - .5) * 2; side = math.copysign(1, a); a = abs(a); x = np.interp(a, (0, .25, .5, 1), (0, .085, .10, .025)); y = np.interp(a, (0, .25, .45, 1), (.055, .02, -.068, -.092)); z = np.interp(a, (0, .25, .5, 1), (-.10, -.105, -.16, -.46)); b = v * TAU; g = np.interp(a, (0, .5, .9, 1), (.040, .058, .046, .014)); return (side * (x + g * math.cos(b) * .9), y + g * .55 * math.sin(b), z + g * math.cos(b) * .7)
        cr = 40; ring = 12
        for i in range(cr):
            for k in range(ring):
                q = lambda a, b: tuple(collar(a / cr * TAU * .9999, (b % ring) / ring)); m = np.array(collar((i + .5) / cr * TAU * .9999, (k + .5) / ring)); a = np.array(collar((i + .5) / cr * TAU * .9999, 0)); b = np.array(collar((i + .5) / cr * TAU * .9999, .5)); out([q(i, k), q(i + 1, k), q(i + 1, k + 1), q(i, k + 1)], m - (a + b) / 2, dark)
                if k % 2 == 0: m = np.array(collar((i + .5) / cr * TAU * .9999, (k + .5) / ring)); a = np.array(collar((i + .5) / cr * TAU * .9999, 0)); b = np.array(collar((i + .5) / cr * TAU * .9999, .5)); hair(m, m - (a + b) / 2, 4, .058 if fox else .036)
        rod(s, (-.19, 0, -.155), (0, 0, -.085), .009, "M_TwnCrate", 6); rod(s, (0, 0, -.085), (.19, 0, -.155), .009, "M_TwnCrate", 6); rod(s, (0, 0, -.09), (0, 0, -.022), .0028, "M_TwnLink", 6)
        for k in range(9): a, b = [-.5 * math.pi + j / 9 * 4.1 for j in (k, k + 1)]; rod(s, (.022 * math.cos(a), 0, .0 + .022 * math.sin(a)), (.022 * math.cos(b), 0, .0 + .022 * math.sin(b)), .0028, "M_TwnLink", 6)
        rod(s, (.10, -.09, -.40), (.112, -.105, -.47), .0012, "M_TwnTag", 4); s.box(.082, .142, -.108, -.1055, -.575, -.47, "M_TwnTag"); words(s, "$ 390" if name.endswith("Mink") else "$ 210", (.112, -.1088, -.52), .020, "M_TwnTagInk", .05)
        q = s.done(180)
        ex(q)
    # the second place of the main switch: a slate board with a knife switch, a pipe up to the ceiling. The wall is at y 0, everything looks towards -y; the knife turns round x at height 0
    s = Shape("SM_Switch_Board"); s.box(-.13, .13, -.022, 0, -.19, .25, "M_TwnCrate"); s.box(-.112, .112, -.034, -.022, -.172, .232, "M_TwnSlate")
    for x in (-.045, .045):
        for z in (0, .13): s.box(x - .014, x + .014, -.040, -.034, z - .022, z + .022, "M_TwnBrass"); s.box(x - .009, x - .005, -.068, -.040, z - .014, z + .014, "M_TwnBrass"); s.box(x + .005, x + .009, -.068, -.040, z - .014, z + .014, "M_TwnBrass")
        rod(s, (x, -.046, -.06), (x, -.046, -.135), .011, "M_TwnTag", 10); s.box(x - .015, x + .015, -.044, -.034, -.15, -.045, "M_TwnBrass")
    for x in (-.095, .095):
        for z in (-.155, .215): rod(s, (x, -.034, z), (x, -.039, z), .007, "M_TwnBrass", 10)
    words(s, "MAIN", (0, -.0348, .197), .026, "M_TwnCardPaint", .12); rod(s, (0, -.018, .25), (0, -.018, 2.2), .014, "M_TwnBox", 10); s.box(-.03, .03, -.040, -.002, .245, .285, "M_TwnBox"); [s.box(-.026, .026, -.036, 0, z, z + .02, "M_TwnBox") for z in (.8, 1.5)]; ex(s.done())
    s = Shape("SM_Switch_Knife")
    for x in (-.045, .045): s.box(x - .005, x + .005, -.012, .006, -.012, .150, "M_TwnBrass")
    s.box(-.062, .062, -.016, -.004, .150, .172, "M_TwnWheel"); rod(s, (0, -.01, .172), (0, -.01, .182), .010, "M_TwnBrass", 10); rod(s, (0, -.01, .182), (0, -.01, .262), .015, "M_TwnWheel", 12, .018); ex(s.done())
    s = Shape("SM_Switch_Card"); s.box(-.085, .085, -.003, 0, -.15, -.04, "M_TwnTag"); words(s, "OUT OF ORDER", (0, -.0036, -.075), .022, "M_TwnTagInk", .15); words(s, "USE THE SWITCH IN THE SHOP", (0, -.0036, -.113), .012, "M_TwnTagInk", .15); [rod(s, (0, -.001, 0), (x, -.001, -.045), .0012, "M_TwnTag", 4) for x in (-.07, .07)]; ex(s.done())


# ----------------------------------------------------------------
os.makedirs(OUT, exist_ok=True); path = f"{OUT}/manifest.json"; have = json.load(open(path)) if os.path.exists(path) else {"meshes": {}, "materials": {}}; alpha, facts = {}, {}
for s in SETS: {"shop": shop, "crew": crew, "coats": coats, "hardware": hardware, "radio": radio, "backdoors": backdoors, "dog": dog, "ticketbox": ticketbox, "spy": spy, "pinboard": pinboard, "hotstreet": hotstreet, "chance": chance, "city": city, "extra": extra, "ways": ways, "boards": boards, "room": room, "signs": signs, "velvet": velvet, "night": night, "nooks": nooks, "backdoor": lambda: shop("SM_Door_Back"), "perch": perch, "waysin": waysin, "finds": finds, "yard": yard, "ads": ads, "stores": stores, "home": grows, "alleys": alleys, "cafe": cafe, "cells": cells}[s]()
made = {v["set"] for v in info.values()} & set(SETS + ["city_New"] * ("city" in SETS)); meshes = {**{k: v for k, v in have["meshes"].items() if v["set"] not in made}, **info}; mats = dict(have["materials"])
for k in sorted(mats_used):
    row = OWN.get(k) or MATS.get(k[2:])
    if not row:
        if not k.startswith("M_Twn"): sys.exit("nobody knows the material " + k)
        mats[k] = {"own": True}; continue  # made by nr_town.py
    d = mats[k] = dict(zip(("texture", "color", "roughness", "metallic", "glow"), row)); m = bpy.data.materials.get(k); a = alpha.get(k) or next((x.inputs["Alpha"].default_value for x in (m.node_tree.nodes if m and m.node_tree else []) if x.type == "BSDF_PRINCIPLED"), 1)
    if a < 1: d["alpha"] = round(a, 3)
used = {m for v in meshes.values() for m in v["materials"]}; mats = {k: v for k, v in sorted(mats.items()) if k in used}
for f in os.listdir(OUT):
    if f.endswith(".fbx") and f[:-4] not in meshes: os.remove(f"{OUT}/{f}")
json.dump({**{k: v for k, v in have.items() if k not in ("meshes", "materials")}, **facts, "meshes": dict(sorted(meshes.items())), "materials": mats}, open(path, "w"), indent=1)
print("TOWN OK", len(info), "new,", len(meshes), "models", round(sum(v["bytes"] for v in meshes.values()) / 1e6, 1), "MB", len(mats), "materials")
