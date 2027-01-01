"""Writes everybody of the game for Unreal into Art/unreal/people:  Art/bl unreal/people/make_people.py [name ...]
The figures are those of Art/kit/characters.py, the guns and masks those of Web/data/arsenal.glb, which Web/export_arsenal.py made from Art/kit/arsenal.py. New here is what the browser never had: helmet, breastplate, tank, gas mask, coil.
Bones only, no animations: Source/NickelRain/Game/NRPeopleMove.h works every movement out while playing.

Everybody and everything wears one material. The second UV set says which column of the palette a face takes, the material's Row says which clothes. rows() is the wardrobe;
Game/NRPeopleData.inl gets its order. manifest.json carries what is checked after the import."""
import json
import math
import os
import sys
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path[:0] = [ROOT + "/Art", ROOT + "/Art/kit"]
import bpy  # before bmesh, which comes with it
import bmesh
import numpy as np
from mathutils import Matrix, Vector as V
from mathutils.bvhtree import BVHTree
NAMES = {a for a in (sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]) if not a.startswith("-")}
PLAIN = {"colours", "SK_P_Officer", "SK_P_Trench", "SK_P_Suit", "SK_P_Woman", "SM_P_Plate", "SM_P_Tank", "SM_P_Coil", "SM_P_Helmet", "SM_P_Stripes_L", "SM_P_Stripes_R", "SM_P_GasMask", "SM_P_Brim", "SM_P_Case", "SM_P_Apron", "SM_P_Paper", "SM_P_Cap", "SM_P_Bow", "SM_P_CapDark", "SM_P_Flat", "SM_P_Bib", "SM_P_Long", "SM_P_VestCoat", "SM_P_VestPadded", "SM_P_VestSteel", "SM_P_Lantern", "SM_P_Tray", "SM_P_Toolbag", "SM_P_Glass", "SM_P_Brooch", "SM_P_Silver", "SM_P_Fur", "SM_P_Notes", "SM_P_Pipe", "SM_P_Handbag", "SM_P_LadyHat", "SM_P_Tape", "SM_P_CapSea", "SM_P_HatSailor", "SM_P_Envelope", "SM_P_Extra", "SM_P_Bundle"}
if NAMES and NAMES <= PLAIN: sys.modules.setdefault("PIL", type(sys)("PIL")); sys.modules["PIL"].Image = None  # figures alone paint no picture, so Blender itself is enough:  blender -b -P Art/unreal/people/make_people.py -- SK_P_Trench
import characters as kit
import gadgets, pawnshop, props  # noqa: E401  they enter their colours into MATS
from nr_mesh import MATS

bpy.ops.wm.read_factory_settings(use_empty=True)
COLUMNS, CELL, MAX = [], 4, 128          # names of the colours, pixels of a cell, columns and rows of the palette
FACTS = {}
FIGURES = {"SK_P_Officer": "SK_Guard", "SK_P_Trench": "SK_Detective", "SK_P_Suit": "SK_Citizen_Man", "SK_P_Woman": "SK_Citizen_Woman"}
STEPS = (("", 1.0), ("_L1", 6500), ("_L2", 1900))  # triangles from 7 m, from 22 m

OWN = {  # colour, roughness, metal
    "P_Cap": ((.070, .050, .024), .85, 0), "P_CapBand": ((.030, .021, .011), .7, 0), "P_Bow": ((.010, .010, .011), .45, 0), "P_CapDark": ((.016, .017, .020), .8, 0), "P_CapPeak": ((.008, .008, .009), .30, 0), "P_Tweed": ((.135, .120, .095), .9, 0), "P_TweedSeam": ((.060, .052, .040), .9, 0),
    "P_Denim": ((.028, .042, .072), .85, 0), "P_DenimSeam": ((.120, .105, .060), .8, 0), "P_LampGlass": ((.62, .50, .26), .15, 0), "P_TieWine": ((.14, .010, .014), .2, 0), "P_BottleGreen": ((.012, .045, .018), .15, 0),
    "P_Walnut": ((.085, .036, .016), .42, 0), "P_Helmet": ((.020, .026, .040), .42, .2), "P_HelmetEdge": ((.010, .012, .016), .5, .2), "P_Plate": ((.15, .155, .165), .36, 1), "P_PlateEdge": ((.045, .046, .05), .42, 1),
    "P_Strap": ((.040, .020, .010), .62, 0), "P_Tank": ((.10, .125, .055), .40, .1), "P_TankBand": ((.36, .24, .03), .45, 0), "P_Rubber": ((.012, .012, .013), .72, 0), "P_Glass": ((.05, .065, .07), .08, .3), "P_Can": ((.075, .085, .05), .5, .2),
    "P_Cable": ((.018, .018, .02), .55, 0), "P_Copper": ((.50, .20, .09), .34, 1), "P_Steel": ((.30, .31, .33), .32, 1), "P_Grip": ((.17, .018, .014), .5, 0), "P_Stripe": ((.42, .29, .07), .6, 0), "P_Bakelite": ((.012, .010, .010), .22, 0), "P_White": ((.55, .53, .48), .6, 0), "P_Ink": ((.016, .015, .014), .8, 0), "P_Half": ((.17, .16, .14), .85, 0),
    "Ch_EyeWhite": ((.14, .13, .117), .5, 0), "Ch_Pupil": ((.002, .002, .002), .38, 0), "Ch_Lipstick": ((.28, .012, .016), .42, 0), "Ch_IrisBlue": ((.05, .10, .14), .42, 0), "Ch_IrisBrown": ((.055, .025, .010), .42, 0), "Ch_Leather": ((.012, .009, .008), .54, 0), "Ch_LeatherBrown": ((.045, .019, .009), .54, 0),  # no glare from the eyes in the shade of a brim, no silver on wet shoes
    "P_Hood": ((.20, .175, .095), .8, 0), "P_HoodSeam": ((.085, .072, .038), .8, 0), "P_Pole": ((.27, .16, .055), .5, 0), "P_Brim": ((.115, .080, .045), .75, 0), "P_BrimBand": ((.030, .018, .010), .6, 0), "P_Case": ((.085, .036, .014), .48, 0)}
CLOTH = ("Ch_Trench", "Ch_Overcoat", "Ch_Uniform", "Ch_Suit", "Ch_Woman", "Ch_Trouser", "Ch_Shirt", "Ch_Felt", "Ch_Lining", "A_Canvas", "PR_Umbrella")


def srgb(c): c = np.clip(np.asarray(c, float), 0, 1); return np.where(c < .0031308, 12.92 * c, 1.055 * c ** (1 / 2.4) - .055)
def linear(c): c = np.asarray(c, float); return np.where(c < .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4)


ARSENAL = {n: (linear([r / 255, g / 255, b / 255]), ro / 255, me / 255) for n, r, g, b, ro, me in json.load(open(ROOT + "/Web/data/arsenal.json"))["palette"]}


def look(name):
    """Colour, roughness, metal of a name from any of the kits."""
    if name in OWN: return OWN[name]
    if name in ARSENAL and name not in MATS: return ARSENAL[name]
    m = MATS[name]; tex, c, r, me = m[0], m[1], m[2], m[3]
    k = {"Wood": (.20, .115, .06), "Leather": (.30, .16, .09)}.get(tex)
    return (np.array(c) * k if k else c), r, me


def column(name):
    if name not in COLUMNS: COLUMNS.append(name); assert len(COLUMNS) <= MAX, "the palette is full"
    return COLUMNS.index(name)


def paint(me, names, uv0=None):
    """One slot for the whole mesh: metres in the first UV set for the weave of the cloth, the column in the second. names: one for each face."""
    li = np.empty(len(me.loops), np.int32); me.loops.foreach_get("vertex_index", li); co = np.empty(len(me.vertices) * 3); me.vertices.foreach_get("co", co); co = co.reshape(-1, 3)[li]
    fn = np.empty(len(me.polygons) * 3); me.polygons.foreach_get("normal", fn); n = np.array([len(p.vertices) for p in me.polygons]); ax = np.repeat(np.abs(fn.reshape(-1, 3)).argmax(1), n)
    a, b = np.where(ax == 0, co[:, 1], co[:, 0]), np.where(ax == 2, co[:, 1], co[:, 2])
    while me.uv_layers: me.uv_layers.remove(me.uv_layers[0])
    me.uv_layers.new(name="UVMap").data.foreach_set("uv", np.stack([a, b], 1).ravel() if uv0 is None else uv0)
    c = np.repeat([(column(x) + .5) / MAX for x in names], n); me.uv_layers.new(name="Column").data.foreach_set("uv", np.stack([c, np.zeros_like(c)], 1).ravel())  # v 0 is 1 in Unreal: Row multiplies it
    me.materials.clear(); me.materials.append(bpy.data.materials.get("M_People") or bpy.data.materials.new("M_People")); me.polygons.foreach_set("material_index", np.zeros(len(me.polygons), np.int32)); me.update()


def link(name, me): o = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(o); return o
def select(*os): bpy.ops.object.select_all(action="DESELECT"); [o.select_set(True) for o in os]; bpy.context.view_layer.objects.active = os[0]


def thinned(o, tris, soft=None):
    """A copy with fewer triangles; the vertex group soft keeps more of them where it is small."""
    d = o.modifiers.new("d", "DECIMATE"); d.ratio = min(1, tris / sum(len(p.vertices) - 2 for p in o.data.polygons)); d.use_collapse_triangulate = True
    if soft: d.vertex_group, d.vertex_group_factor = soft, 1.0
    off = [m for m in o.modifiers if m != d]; [setattr(m, "show_viewport", False) for m in off]; dg = bpy.context.evaluated_depsgraph_get(); dg.update()
    me = bpy.data.meshes.new_from_object(o.evaluated_get(dg), preserve_all_data_layers=True, depsgraph=dg); o.modifiers.remove(d); [setattr(m, "show_viewport", True) for m in off]
    for a in [a for a in me.attributes if a.name == "custom_normal"]: me.attributes.remove(a)
    me.shade_smooth(); me.set_sharp_from_angle(angle=1.0); return me


def note(name, objs, rigged, scale=1.0):
    p = np.array([o.matrix_world @ v.co for o in objs if o.type == "MESH" for v in o.data.vertices]); t = sum(len(q.vertices) - 2 for o in objs if o.type == "MESH" for q in o.data.polygons)
    FACTS[name] = {"tris": t, "lo": [round(float(x), 4) for x in p.min(0)], "hi": [round(float(x), 4) for x in p.max(0)], "materials": sorted({m.name for o in objs if o.type == "MESH" for m in o.data.materials}), "rigged": rigged}
    if rigged: FACTS[name].update(bones=list(kit.ORDER), head=round(kit.JOINTS["head"][1][2] * scale, 4))


def write(name, objs, rig=False):
    """Bones as Art/build_assets.py exports them: centimetres in the data, no scale on the armature."""
    note(name, objs, rig, .935 if "Woman" in name else 1.0)
    if rig:
        for o in objs: o.data.transform(Matrix.Scale(100, 4))
        objs[0].name = "Armature"
    bpy.context.scene.unit_settings.scale_length = .01 if rig else 1; select(*objs)
    bpy.ops.export_scene.fbx(filepath=f"{HERE}/{name}.fbx", use_selection=True, object_types={"MESH", "ARMATURE"}, use_mesh_modifiers=False, mesh_smooth_type="FACE", axis_forward="Y", axis_up="Z", path_mode="STRIP", add_leaf_bones=False, bake_anim=False)
    big = max(b - a for a, b in zip(FACTS[name]["lo"], FACTS[name]["hi"])); assert .05 < big < 2, f"{name} is {big} m"
    print("WROTE", name, FACTS[name]["tris"], os.path.getsize(f"{HERE}/{name}.fbx") // 1024, "KB")


# ---------------------------------------------------------------- figures
def figure(name, source):
    fn, scale, tag = kit.CAST[source]; parts = fn()
    me, W = kit.build_mesh(name, parts, scale); full = link(name + "_all", me)
    for j, b in enumerate(kit.ORDER):
        g = full.vertex_groups.new(name=b)
        for i in np.flatnonzero(W[:, j]): g.add([int(i)], float(W[i, j]), "REPLACE")
    co = np.array([v.co[:] for v in me.vertices]) / scale; face = np.flatnonzero((co[:, 2] > 1.52) & (co[:, 2] < 1.74) & (co[:, 1] < -.01)); g = full.vertex_groups.new(name="thin")
    g.add(np.setdiff1d(np.arange(len(co)), face).tolist(), 1.0, "REPLACE"); g.add(face.tolist(), .5, "REPLACE")
    for step, tris in STEPS:
        m = me.copy() if step == "" else thinned(full, tris, "thin")
        slots = [x.name[2:].split(".")[0] for x in m.materials]; names = [slots[p.material_index] for p in m.polygons]
        paint(m, names); arm = kit.armature(name + step, scale, tag); o = link(name + step + "_Mesh", m)
        for g in full.vertex_groups: o.vertex_groups.new(name=g.name)
        o.vertex_groups.remove(o.vertex_groups["thin"]); o.parent = arm; o.modifiers.new("Armature", "ARMATURE").object = arm
        write(name + step, [arm, o], True); bpy.data.objects.remove(o); bpy.data.objects.remove(arm)
    bpy.data.objects.remove(full)


# ---------------------------------------------------------------- things that are worn or held. A held thing has its grip at 0, z runs through the fist to the thumb and -y the way the fingers point; a gun lies as in the frame of the rest pose
class Clay:
    """Plain solids with a colour each."""
    def __init__(self): self.bm, self.names = bmesh.new(), []
    def add(self, name, made):  # every face keeps the number of its colour: their order changes when a ball is made
        if name not in self.names: self.names.append(name)
        for f in self.bm.faces:
            if not f.tag: f.tag = True; f.material_index = self.names.index(name)
        return made
    def tube(self, name, a, b, ra, rb=None, n=16, ends=True):
        a, b = V(a), V(b); d = b - a; m = Matrix.Translation((a + b) / 2) @ d.to_track_quat("Z", "Y").to_matrix().to_4x4(); bmesh.ops.create_cone(self.bm, cap_ends=ends, segments=n, radius1=ra, radius2=ra if rb is None else rb, depth=d.length, matrix=m); self.add(name, None)
    def ball(self, name, at, r, n=14): m = Matrix.Translation(at) @ Matrix.Diagonal((*(r if hasattr(r, "__len__") else (r,) * 3), 1)); bmesh.ops.create_uvsphere(self.bm, u_segments=n, v_segments=n // 2 + 1, radius=1, matrix=m); self.add(name, None)
    def box(self, name, at, size, turn=None): m = Matrix.Translation(at) @ (turn.to_4x4() if turn else Matrix()) @ Matrix.Diagonal((*size, 1)); bmesh.ops.create_cube(self.bm, size=1, matrix=m); self.add(name, None)
    def pipe(self, name, pts, r, n=8, closed=False):
        pts = [V(p) for p in pts]; rings = []; N = len(pts)
        for i, p in enumerate(pts):
            d = (pts[(i + 1) % N] - pts[i - 1]) if closed or 0 < i < N - 1 else (pts[1] - pts[0] if i == 0 else pts[-1] - pts[-2]); q = d.to_track_quat("Z", "Y"); rings.append([self.bm.verts.new(p + q @ V((math.cos(t) * r, math.sin(t) * r, 0))) for t in (2 * math.pi * k / n for k in range(n))])
        for i in range(N if closed else N - 1):
            A, B = rings[i], rings[(i + 1) % N]; s = min(range(n), key=lambda s: sum((A[k].co - B[(k + s) % n].co).length for k in range(n))) if closed and i == N - 1 else 0
            for k in range(n): self.bm.faces.new((A[k], A[(k + 1) % n], B[(k + 1 + s) % n], B[(k + s) % n]))
        if not closed: self.bm.faces.new(rings[0][::-1]); self.bm.faces.new(rings[-1])
        self.add(name, None)
    def sheet(self, name, grid, thick):  # rows of points, given a thickness inwards
        R, C = len(grid), len(grid[0]); G = [[V(p) for p in r] for r in grid]; out = [[self.bm.verts.new(p) for p in r] for r in G]; n = lambda i, j: (G[min(i + 1, R - 1)][j] - G[max(i - 1, 0)][j]).cross(G[i][min(j + 1, C - 1)] - G[i][max(j - 1, 0)]).normalized()
        inn = [[self.bm.verts.new(G[i][j] - n(i, j) * thick) for j in range(C)] for i in range(R)]; f = self.bm.faces.new
        for i in range(R - 1):
            for j in range(C - 1): f((out[i][j], out[i + 1][j], out[i + 1][j + 1], out[i][j + 1])); f((inn[i][j], inn[i][j + 1], inn[i + 1][j + 1], inn[i + 1][j]))
        for i in range(R - 1): f((out[i][0], inn[i][0], inn[i + 1][0], out[i + 1][0])); f((out[i][-1], out[i + 1][-1], inn[i + 1][-1], inn[i][-1]))
        for j in range(C - 1): f((out[0][j], out[0][j + 1], inn[0][j + 1], inn[0][j])); f((out[-1][j], inn[-1][j], inn[-1][j + 1], out[-1][j + 1]))
        self.add(name, None)
    def done(self, name, turn=None):
        me = bpy.data.meshes.new(name); self.bm.normal_update(); self.bm.to_mesh(me); self.bm.free()
        if turn: me.transform(turn)
        me.shade_smooth(); me.set_sharp_from_angle(angle=.7); return me, [self.names[p.material_index] for p in me.polygons]


def second(me, which, slot):  # some faces with a material of their own
    me.materials.append(bpy.data.materials.get(slot) or bpy.data.materials.new(slot)); me.polygons.foreach_set("material_index", np.array(which, np.int32)); me.update()


def piece(name, me, names):
    paint(me, names); lit = [n == "G_Bulb" for n in names]
    if any(lit): second(me, lit, "M_Bulb")
    write(name, [link(name, me)])


def from_kit(module, asset, tris, move):
    import importlib
    objs = {o.name: o for o in importlib.import_module(module).assets()}; o = objs[asset]; dg = bpy.context.evaluated_depsgraph_get(); me = bpy.data.meshes.new_from_object(o.evaluated_get(dg), preserve_all_data_layers=True, depsgraph=dg)
    q = link("tmp", me); m2 = thinned(q, tris) if tris else me.copy(); m2.transform(move); names = [m2.materials[p.material_index].name[2:].split(".")[0] for p in m2.polygons]; bpy.data.objects.remove(q); [bpy.data.objects.remove(x) for x in objs.values()]; return m2, names


def arsenal(nodes, tris, move, root=None):
    """Some meshes of the browser's file as one. Its first UV set holds the cell of its own palette."""
    if "arsenal" not in bpy.data.collections:
        c = bpy.data.collections.new("arsenal"); bpy.context.scene.collection.children.link(c); have = set(bpy.data.objects); bpy.context.scene.unit_settings.scale_length = 1; bpy.ops.import_scene.gltf(filepath=ROOT + "/Web/data/arsenal.glb")
        for o in set(bpy.data.objects) - have: [k.objects.unlink(o) for k in list(o.users_collection)]; c.objects.link(o)
        bpy.context.view_layer.update()  # the parents hold the scale of the packed numbers
    table = json.load(open(ROOT + "/Web/data/arsenal.json"))["palette"]; bm = bmesh.new(); names, uvs = [], []
    for n in nodes:
        o = bpy.data.objects[n + "_mesh"]; me = o.data.copy(); me.transform((bpy.data.objects[root].matrix_world.inverted() if root else Matrix()) @ o.matrix_world); kinds = [m.name.split(".")[0] for m in me.materials]; uv = np.empty(len(me.loops) * 2, np.float32); me.uv_layers[0].data.foreach_get("uv", uv); uv = uv.reshape(-1, 2)
        for p in me.polygons:
            k = kinds[p.material_index]; c = uv[p.loop_start:p.loop_start + p.loop_total].mean(0); names.append("P_Walnut" if k == "wood" else "MASK" if k == "mask" else table[int((1 - c[1]) * 16) * 16 + int(c[0] * 16)][0])
        uvs.append(uv); bm.from_mesh(me)
    me = bpy.data.meshes.new("tmp"); bm.to_mesh(me); bm.free(); me.materials.clear(); every = list(dict.fromkeys(names)); [me.materials.append(bpy.data.materials.new(x)) for x in every]; me.polygons.foreach_set("material_index", [every.index(x) for x in names]); me.transform(move)
    bmm = bmesh.new(); bmm.from_mesh(me); bmesh.ops.remove_doubles(bmm, verts=bmm.verts, dist=.0002); bmm.to_mesh(me); bmm.free()
    q = link("tmp", me); m2 = thinned(q, tris); names = [every[p.material_index] for p in m2.polygons]; bpy.data.objects.remove(q); return m2, names


HALF = Matrix.Rotation(math.pi, 4, "Z")  # the browser's guns point to +y once they are in Blender, a figure looks to -y
GUNS = {"Alderman": ("body crane cylinder ejector hammer trigger", 2600), "Harbor": ("body bolt slide trigger", 2600), "Riveter": ("body bolt drum trigger", 3000), "Longshore": ("body bolt magazine trigger", 3000)}


def mask(which):
    me, names = arsenal([f"mask_{which}"], 4200, Matrix.Translation(V(kit.JOINTS["head"][1]) + V((0, -.020, -.068)))); uv = np.empty(len(me.loops) * 2, np.float32); me.uv_layers[0].data.foreach_get("uv", uv)
    paint(me, ["P_White" if n == "MASK" else n for n in names], uv); second(me, [n == "MASK" for n in names], "M_Mask"); write(f"SM_P_Mask_{which.title()}", [link("m", me)])


def body_hull(arms, who="guard"):
    me, W = kit.build_mesh("hull", getattr(kit, who)(), 1.0); a = W[:, [j for j, b in enumerate(kit.ORDER) if b[-2:] in ("_l", "_r") and b.startswith(("upperarm", "lowerarm", "hand", "index", "middle", "ring", "pinky", "thumb"))]].sum(1)
    return BVHTree.FromPolygons([v.co.copy() for v in me.vertices], [tuple(p.vertices) for p in me.polygons if arms or max(a[i] for i in p.vertices) < .5])


def shell(tree, z, a, gap, reach=.5):
    """The outermost surface of the officer at a height and an angle (0 ahead, left positive), a little outside of it."""
    d = V((math.sin(a), -math.cos(a), 0)); h = tree.ray_cast(V((0, .012, z)) + d * reach, -d); return (h[0] if h[0] else V((0, .012, z)) + d * .13) + d * gap


def smooth(g, n=2):  # evens out the folds of the coat below
    g = np.array([[p[:] for p in r] for r in g])
    for _ in range(n): q = g.copy(); q[1:-1] = .5 * g[1:-1] + .25 * (g[:-2] + g[2:]); g = q.copy(); g[:, 1:-1] = .5 * q[:, 1:-1] + .25 * (q[:, :-2] + q[:, 2:])
    return g


def pieces(want):
    go = lambda n: not want or n in want
    for g, (parts, tris) in GUNS.items():
        if go(f"SM_P_{g}"): me, names = arsenal([f"{g.lower()}_{p}" for p in parts.split()], tris, HALF, g.lower()); piece(f"SM_P_{g}", me, names)
    for m in ("heron", "moon", "furnace", "clock"):
        if go(f"SM_P_Mask_{m.title()}"): mask(m)
    if go("SM_P_Umbrella"): me, n = from_kit("props", "SM_Umbrella", 1500, Matrix.Translation((0, 0, -.11))); piece("SM_P_Umbrella", me, n)
    if go("SM_P_Torch"): me, n = from_kit("gadgets", "SM_Torch", 1100, Matrix.Rotation(-math.pi / 2, 4, "X") @ Matrix.Translation((0, 0, -.028))); piece("SM_P_Torch", me, n)
    if go("SM_P_Suitcase"): me, n = from_kit("pawnshop", "SM_Goods_Suitcase", 0, Matrix(((0, 1, 0, 0), (0, 0, 1, 0), (1, 0, 0, 0), (0, 0, 0, 1))) @ Matrix.Translation((0, 0, -.455))); piece("SM_P_Suitcase", me, n)
    if go("SM_P_Bag"): me, n = arsenal(["thing_bag_cash_body", "thing_bag_cash_handle"], 2200, Matrix.Translation((0, 0, -.155))); piece("SM_P_Bag", me, n)
    if go("SM_P_Grenade"): me, n = arsenal(["thing_grenade_body"], 700, Matrix.Translation((0, 0, -.06))); piece("SM_P_Grenade", me, n)
    if go("SM_P_Rope"): me, n = arsenal(["thing_rope_body"], 900, Matrix()); piece("SM_P_Rope", me, n)
    if go("SM_P_Phone"):  # a handset; the ear is at +z
        c = Clay(); c.pipe("P_Bakelite", [(0, 0, -.085), (0, .012, -.05), (0, .016, 0), (0, .012, .05), (0, 0, .085)], .0125, 10); [c.tube("P_Bakelite", (0, .004, z), (0, -.034, z * 1.04), .021, .029, 18) for z in (-.085, .085)]; c.pipe("P_Cable", [(0, 0, -.09), (0, .02, -.16), (.02, .05, -.30), (.05, .10, -.48)], .004, 6); piece("SM_P_Phone", *c.done("p"))
    if go("SM_P_Club"): c = Clay(); c.tube("P_Bakelite", (0, 0, -.07), (0, 0, .36), .013, .0165, 14); c.ball("P_Bakelite", (0, 0, .36), .0165); c.ball("P_Bakelite", (0, 0, -.07), .017); c.pipe("P_Strap", [(.0, -.013, -.05), (.0, -.05, -.10), (.0, 0, -.14), (0, .05, -.10), (0, .013, -.05)], .0025, 5); piece("SM_P_Club", *c.done("p"))
    if go("SM_P_Cutters"):  # bolt cutters, held at one handle
        c = Clay()
        for s in (-1, 1): c.pipe("P_Grip", [(s * .055 - .055, 0, -.13), (s * .06 - .055, 0, 0)], .013, 10); c.pipe("P_Steel", [(s * .06 - .055, 0, 0), (s * .045 - .055, 0, .20), (s * .012 - .055, 0, .30)], .009, 8); c.box("P_Steel", (s * .013 - .055, 0, .335), (.022, .018, .07), Matrix.Rotation(-s * .16, 3, "Y"))
        c.tube("P_PlateEdge", (-.055, -.014, .30), (-.055, .014, .30), .014, None, 12); piece("SM_P_Cutters", *c.done("p"))
    if go("SM_P_Paper"):  # an open newspaper as one holds it: the reader at +y, the back of it with a headline and a picture at -y
        c = Clay()
        for s in (-1, 1):
            t = Matrix.Rotation(s * .24, 3, "Z"); at = lambda x, y, z: t @ V((s * x, y, z)) + V((0, -.035, 0)); c.box("P_White", at(.165, 0, .03), (.33, .003, .46), t)
            for y, a in ((-.0022, 1), (.0022, 0)):
                if a and s > 0: c.box("P_Ink", at(.165, y, .225), (.27, .0012, .030), t); c.box("P_Ink", at(.165, y, .172), (.29, .0012, .020), t); c.box("P_Ink", at(.165, y, .138), (.22, .0012, .014), t); c.box("P_Half", at(.095, y, .030), (.145, .0012, .155), t)
                elif a: c.box("P_Ink", at(.165, y, .215), (.25, .0012, .018), t); c.box("P_Half", at(.235, y, -.085), (.13, .0012, .15), t)
                for k in range(13 if a else 24):
                    z = (.115 if a and s > 0 else .185) - k * .0165
                    for q in range(4):
                        x = .045 + q * .078
                        if z > -.185 and not (a and s > 0 and x < .17 and z > -.06) and not (a and s < 0 and x > .16 and z < 0): c.box("P_Half", at(x + .003, y, z), (.064 - .012 * ((k * 7 + q * 5) % 4 == 0), .0008, .006), t)
        piece("SM_P_Paper", *c.done("p"))
    if go("SM_P_Spanner"): c = Clay(); c.box("P_Steel", (0, 0, .04), (.026, .009, .24)); [c.tube("P_Steel", (0, -.006, z), (0, .006, z), .027, None, 14) for z in (-.09, .17)]; c.box("P_PlateEdge", (0, 0, .19), (.020, .014, .035)); piece("SM_P_Spanner", *c.done("p"))
    if any(go(n) for n in ("SM_P_Plate", "SM_P_Tank", "SM_P_Coil", "SM_P_Helmet", "SM_P_Stripes_L", "SM_P_Stripes_R", "SM_P_GasMask", "SM_P_Brim", "SM_P_Case", "SM_P_Apron", "SM_P_Cap", "SM_P_CapSea", "SM_P_Bow", "SM_P_CapDark", "SM_P_Flat", "SM_P_Bib", "SM_P_Long", "SM_P_VestCoat", "SM_P_VestPadded", "SM_P_VestSteel", "SM_P_LadyHat", "SM_P_Tape", "SM_P_HatSailor")): worn(go)
    if go("SM_P_Envelope"):  # point 13, the wrong man: held at its near end, which is at 0; the long side goes to -y
        c = Clay(); c.box("A_Canvas", (0, -.085, 0), (.105, .225, .007)); c.box("P_Stripe", (0, -.085, .0038), (.004, .215, .0006)); c.box("P_Walnut", (0, .012, .0038), (.100, .003, .0006)); c.box("P_Walnut", (0, -.050, .0038), (.003, .120, .0006)); c.ball("G_RedDeep", (0, -.050, .004), (.011, .011, .003), 12); piece("SM_P_Envelope", *c.done("p"))
    if go("SM_P_Extra"):  # the boy's sheet, folded once: its lower edge is at 0, the front looks to -y
        c = Clay(); c.box("P_White", (0, 0, .19), (.300, .006, .400)); f = -.0036; bar = lambda x0, z0, x1, z1, w=.013: c.box("P_Ink", ((x0 + x1) / 2, f, (z0 + z1) / 2), (w, .001, math.hypot(x1 - x0, z1 - z0) + w * .6), Matrix.Rotation(math.atan2(x1 - x0, z1 - z0), 3, "Y"))
        h, lo = .078, .262
        for k, L in enumerate(("E", "X", "T", "R", "A")):
            x = -.112 + .056 * k; g = lambda a, b, p, q: bar(x - .017 + .034 * a, lo + h * b, x - .017 + .034 * p, lo + h * q)
            for s in {"E": ((0, 0, 0, 1), (0, 1, 1, 1), (0, .5, .8, .5), (0, 0, 1, 0)), "X": ((0, 0, 1, 1), (0, 1, 1, 0)), "T": ((0, 1, 1, 1), (.5, 0, .5, 1)), "R": ((0, 0, 0, 1), (0, 1, .9, 1), (1, .9, 1, .6), (0, .5, .9, .5), (.35, .5, 1, 0)), "A": ((0, 0, .5, 1), (.5, 1, 1, 0), (.2, .36, .8, .36))}[L]: g(*s)
        c.box("P_Ink", (0, f, .368), (.270, .001, .004)); c.box("P_Ink", (0, f, .235), (.270, .001, .012)); c.box("P_Half", (-.068, f, .130), (.130, .001, .150))
        for k in range(10): c.box("P_Half", (.070, f, .200 - k * .0165), (.128 - .02 * (k % 4 == 3), .001, .006))
        c.box("P_Half", (0, .0036, .19), (.262, .001, .340)); piece("SM_P_Extra", *c.done("p"))
    if go("SM_P_Bundle"):  # under his left arm: the middle is at 0, x is the thickness, the folds look down
        c = Clay(); [c.box("P_White" if k % 2 else "A_Canvas", (-.027 + .009 * k, .004 * ((k * 5) % 3 - 1), .003 * ((k * 7) % 3 - 1)), (.0085, .300, .380 if k % 3 else .372)) for k in range(7)]; [c.box("P_Ink", (.0318, 0, z), (.001, .250, t)) for z, t in ((.135, .040), (.095, .014))]; c.box("P_Half", (.0318, -.06, .01), (.001, .125, .120)); c.pipe("P_Walnut", [(x, y, 0) for x, y in ((.033, -.152), (.033, .152), (-.033, .152), (-.033, -.152))], .0022, 5, True); piece("SM_P_Bundle", *c.done("p"))
    # the three buyers of phase 4, step 3: what they look at, and what they have with them
    ring = lambda r, z0=0, y=0, n=24: [(r * math.cos(a), y, z0 + r * math.sin(a)) for a in np.linspace(0, 2 * math.pi, n, endpoint=False)]
    if go("SM_P_Glass"):  # a magnifying glass; one looks along y through an open ring
        c = Clay(); c.tube("P_Walnut", (0, 0, -.055), (0, 0, .050), .0085, .0070, 12); c.ball("G_Brass", (0, 0, -.056), .0095); c.tube("G_Brass", (0, 0, .050), (0, 0, .072), .0055, None, 10); c.pipe("G_Brass", ring(.043, .115), .0042, 8, True); c.pipe("G_NickelBright", ring(.0385, .115), .0018, 6, True); piece("SM_P_Glass", *c.done("p"))
    if go("SM_P_Brooch"):  # lies on the palm: its back is at 0
        c = Clay(); c.ball("G_Brass", (0, 0, .004), (.027, .020, .005), 18); c.ball("G_RedDeep", (0, 0, .009), (.012, .009, .006), 14); [c.ball("G_NickelBright", (.0205 * math.cos(a), .0145 * math.sin(a), .008), .0036, 8) for a in np.linspace(0, 2 * math.pi, 12, endpoint=False)]; piece("SM_P_Brooch", *c.done("p"))
    if go("SM_P_Silver"):  # a silver cup with two handles, 15 cm; it stands on its foot at 0
        c = Clay()
        for a, b, r, q in ((0, .008, .036, .034), (.008, .020, .030, .010), (.020, .046, .008, .008), (.046, .062, .010, .034), (.062, .100, .034, .043), (.100, .150, .043, .048)): c.tube("G_NickelBright", (0, 0, a), (0, 0, b), r, q, 26)
        c.tube("P_PlateEdge", (0, 0, .1495), (0, 0, .1505), .044, None, 26); c.pipe("G_NickelBright", [(.048 * math.cos(a), .048 * math.sin(a), .150) for a in np.linspace(0, 2 * math.pi, 26, endpoint=False)], .0028, 6, True)
        for s in (-1, 1): c.pipe("G_NickelBright", [(s * .044, 0, .132), (s * .072, 0, .138), (s * .080, 0, .112), (s * .064, 0, .084), (s * .038, 0, .074)], .0042, 7)
        piece("SM_P_Silver", *c.done("p"))
    if go("SM_P_Fur"):  # a mink collar over the hand: both ends hang down; the top of the hand is at 0
        rng = np.random.default_rng(5); c = Clay(); P0 = [(-.115, -.02, -.26), (-.120, -.01, -.13), (-.090, 0, -.015), (-.035, 0, .028), (.035, 0, .030), (.090, 0, -.012), (.122, .01, -.12), (.116, .02, -.23)]
        c.pipe("Ch_HairBrown", P0, .040, 12); [c.ball("Ch_HairBrown", P0[k], (.040, .040, .050), 12) for k in (0, -1)]
        for k in range(1100):
            i = rng.integers(0, 7); t = rng.random(); p = V(P0[i]).lerp(V(P0[i + 1]), t); d = (V(P0[i + 1]) - V(P0[i])).normalized(); a = rng.random() * 2 * math.pi; n = d.cross(V((math.cos(a), math.sin(a), .3))).normalized(); q = p + n * .037; f = (d if p.x > 0 else -d); c.tube("Ch_HairBrown", q - n * .004, q + n * (.007 + .006 * rng.random()) + f * .020 + V((0, 0, -.008)), .0055, .0004, 4, False)
        piece("SM_P_Fur", *c.done("p"))
    if go("SM_P_Notes"):  # a bundle in the left hand: flat, x is its long side, 0 its middle; the top ones are fanned
        c = Clay(); c.box("A_Canvas", (0, 0, 0), (.156, .066, .010)); t = lambda k: Matrix.Rotation(.05 * k, 3, "Z"); [c.box("A_Canvas", (.004 * k, .003 * k, .0058 + .0016 * k), (.156, .066, .0008), t(k)) for k in range(5)]; top = V((.016, .012, .0129)); [c.box("A_Olive", top + t(4) @ V(p), q, t(4)) for p, q in (((0, .026, 0), (.140, .004, .0006)), ((0, -.026, 0), (.140, .004, .0006)), ((-.068, 0, 0), (.004, .056, .0006)), ((.068, 0, 0), (.004, .056, .0006)), ((0, 0, 0), (.034, .042, .0006)), ((-.045, .012, 0), (.018, .014, .0006)), ((.045, -.012, 0), (.018, .014, .0006)))]; piece("SM_P_Notes", *c.done("p"))
    if go("SM_P_Pipe"):  # the end between his lips is at 0, the bowl hangs before his chin
        c = Clay(); c.pipe("P_Bakelite", [(0, .012, .001), (0, -.030, -.002), (0, -.068, -.012)], .0045, 8); c.pipe("P_Walnut", [(0, -.066, -.011), (0, -.095, -.024), (0, -.112, -.026)], .0075, 10); c.tube("P_Walnut", (0, -.116, -.036), (0, -.120, .016), .0150, .0175, 16); c.ball("P_Walnut", (0, -.116, -.036), .0150, 14); c.tube("P_Ink", (0, -.1200, .0155), (0, -.1201, .0168), .0125, None, 14); c.pipe("G_NickelBright", [(.0078 * math.cos(a), -.068, -.0115 + .0078 * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 12, endpoint=False)], .0016, 5, True); piece("SM_P_Pipe", *c.done("p"))
    if go("SM_P_Handbag"):  # stands on her knees
        c = Clay(); side = lambda x, k: [(x, .046 * k * y, .165 * z) for y, z in ((-1, 0), (-1.1, .35), (-.8, .8), (-.22, 1), (.22, 1), (.8, .8), (1.1, .35), (1, 0), (-1, 0))]
        c.sheet("PawnLeather", [side(x, k) for x, k in ((-.128, .82), (-.118, 1), (0, 1.08), (.118, 1), (.128, .82))], .005); [c.box("PawnLeather", (s * .121, 0, .078), (.006, .074, .140)) for s in (-1, 1)]; c.box("PawnLeather", (0, 0, .004), (.240, .088, .008))
        for s in (-1, 1): c.tube("G_Brass", (-.118, s * .008, .167), (.118, s * .008, .167), .0048, None, 10)
        c.ball("G_Brass", (-.007, -.004, .177), .008); c.ball("G_Brass", (.007, .004, .177), .008); c.pipe("PawnLeather", [(-.085, 0, .168), (-.080, 0, .225), (-.040, 0, .262), (.040, 0, .262), (.080, 0, .225), (.085, 0, .168)], .0058, 8); piece("SM_P_Handbag", *c.done("p"))
    hang = lambda h: Matrix(((0, 1, 0, 0), (0, 0, 1, 0), (1, 0, 0, 0), (0, 0, 0, 1))) @ Matrix.Translation((0, 0, -h))  # as the suitcase hangs: built upright and along x, held at the height h
    if go("SM_P_Lantern"):  # the night watchman: a railroad lantern, 27 cm high, with a wire bail
        c = Clay(); c.tube("P_Can", (0, 0, 0), (0, 0, .055), .066, .060, 20); c.tube("P_Can", (0, 0, .055), (0, 0, .070), .060, .040, 20); c.tube("G_Bulb", (0, 0, .070), (0, 0, .110), .036, .047, 18); c.tube("G_Bulb", (0, 0, .110), (0, 0, .158), .047, .034, 18); c.tube("P_Can", (0, 0, .158), (0, 0, .172), .046, .046, 20); c.tube("P_Can", (0, 0, .172), (0, 0, .215), .040, .022, 18); c.tube("P_Can", (0, 0, .215), (0, 0, .225), .030, .030, 18)
        for a in (.8, 2.35, 3.95, 5.5): c.pipe("P_Steel", [(.058 * math.cos(a), .058 * math.sin(a), .06), (.060 * math.cos(a), .060 * math.sin(a), .115), (.044 * math.cos(a), .044 * math.sin(a), .168)], .0028, 6)
        for z in (.095, .135): c.pipe("P_Steel", [(.060 * math.cos(a), .060 * math.sin(a), z) for a in np.linspace(0, 2 * math.pi, 21)[:-1]], .0024, 5, True)
        c.pipe("P_Steel", [(-.050, 0, .165), (-.072, 0, .225), (-.060, 0, .290), (-.030, 0, .318), (.030, 0, .318), (.060, 0, .290), (.072, 0, .225), (.050, 0, .165)], .0030, 6); c.tube("P_Walnut", (-.042, 0, .318), (.042, 0, .318), .0105, None, 12); piece("SM_P_Lantern", *c.done("p", hang(.318)))
    if go("SM_P_Tray"):  # the waiter: a round tray with two glasses, a bottle and a folded napkin; its middle lies on his palm
        c = Clay(); c.tube("P_Steel", (0, 0, .004), (0, 0, .009), .165, .170, 32); c.pipe("P_Steel", [(.172 * math.cos(a), .172 * math.sin(a), .014) for a in np.linspace(0, 2 * math.pi, 33)[:-1]], .0055, 6, True)
        for x, y in ((.075, .050), (.095, -.040)): c.tube("P_LampGlass", (x, y, .009), (x, y, .105), .026, .032, 16); c.tube("P_TieWine", (x, y, .012), (x, y, .062), .0285, .0305, 14)
        c.tube("P_BottleGreen", (-.050, .045, .009), (-.050, .045, .150), .035, None, 18); c.tube("P_BottleGreen", (-.050, .045, .150), (-.050, .045, .185), .035, .013, 18); c.tube("P_BottleGreen", (-.050, .045, .185), (-.050, .045, .245), .013, .012, 14); c.tube("P_White", (-.050, .045, .050), (-.050, .045, .118), .0357, None, 18); c.tube("P_Stripe", (-.050, .045, .228), (-.050, .045, .249), .0142, None, 12)
        c.box("P_White", (-.035, -.075, .018), (.115, .075, .018)); piece("SM_P_Tray", *c.done("p"))
    if go("SM_P_Toolbag"):  # the telephone man: a long leather bag, 62 cm, so that a typewriter-long gun goes in
        c = Clay(); ring = lambda x, k=1.: [(x, .098 * k * y, .012 + .245 * z) for y, z in ((-1, 0), (-1.04, .30), (-.90, .62), (-.45, .93), (-.10, 1.), (.10, 1.), (.45, .93), (.90, .62), (1.04, .30), (1, 0), (-1, 0))]
        c.sheet("P_Case", [ring(x, k) for x, k in ((-.31, .80), (-.295, .97), (-.15, 1.02), (0, 1.03), (.15, 1.02), (.295, .97), (.31, .80))], .006)
        for s in (-1, 1): c.box("P_Case", (s * .303, 0, .125), (.008, .150, .215)); c.tube("P_Steel", (s * .309, 0, .170), (s * .315, 0, .170), .018, None, 14)
        c.box("P_Strap", (0, 0, .006), (.60, .185, .012)); c.tube("P_Steel", (-.300, 0, .259), (.300, 0, .259), .0065, None, 10)
        for x in (-.18, .18): c.pipe("P_Strap", [(x, -.104, .02), (x, -.107, .09), (x, -.094, .165), (x, -.047, .243), (x, 0, .264), (x, .047, .243), (x, .094, .165), (x, .107, .09), (x, .104, .02)], .0085, 6); c.box("P_Steel", (x, -.108, .105), (.034, .008, .026))
        for s in (-1, 1): c.pipe("P_Strap", [(-.110, s * .020, .255), (-.085, s * .014, .318), (-.045, s * .004, .345), (.045, s * .004, .345), (.085, s * .014, .318), (.110, s * .020, .255)], .0075, 8)
        piece("SM_P_Toolbag", *c.done("p", hang(.345)))


def worn(go):
    tree, D = body_hull(False), math.radians
    if go("SM_P_Helmet"):  # a deep steel bowl with a rim, over the head without its cap
        c = Clay(); z0, top, at = 1.700, .150, V((0, .012, 0)); prof = [(0, 1), (.30, .965), (.56, .86), (.78, .66), (.93, .40), (1.0, .10), (1.03, 0)]; g = []
        for r, h in prof[1:]: g.append([at + V((math.sin(a) * r * .108, -math.cos(a) * r * .132, z0 + h * top - .016 * max(0, -math.cos(a)) * (h < .2) * -1)) for a in np.linspace(0, 2 * math.pi, 33)])
        ring = [c.bm.verts.new(p) for p in g[0][:-1]]; tip = c.bm.verts.new(at + V((0, 0, z0 + top))); [c.bm.faces.new((tip, ring[k], ring[(k + 1) % 32])) for k in range(32)]; last = ring
        for r in g[1:]:
            now = [c.bm.verts.new(p) for p in r[:-1]]; [c.bm.faces.new((last[k], now[k], now[(k + 1) % 32], last[(k + 1) % 32])) for k in range(32)]; last = now
        c.add("P_Helmet", None); low = [V(p) for p in g[-1][:-1]]; brim = [at + V(((p - at).x * 1.20, (p - at).y * (1.26 if p.y < 0 else 1.16), z0 - .014)) for p in low]
        a = last; b = [c.bm.verts.new(p) for p in brim]; [c.bm.faces.new((a[k], b[k], b[(k + 1) % 32], a[(k + 1) % 32])) for k in range(32)]; i_ = [c.bm.verts.new(at + V(((p - at).x * .96, (p - at).y * .96, z0 - .002))) for p in low]; [c.bm.faces.new((b[k], i_[k], i_[(k + 1) % 32], b[(k + 1) % 32])) for k in range(32)]
        t2 = c.bm.verts.new(at + V((0, 0, z0 + .05))); [c.bm.faces.new((i_[k], t2, i_[(k + 1) % 32])) for k in range(32)]; c.add("P_Helmet", None); c.pipe("P_HelmetEdge", brim, .0032, 6, True)
        for s in (-1, 1): c.pipe("P_Strap", [(s * .092, .000, 1.700), (s * .080, -.028, 1.63), (s * .046, -.062, 1.565), (0, -.074, 1.552)], .0045, 6)
        c.ball("P_Stripe", (0, -.1375, 1.745), (.020, .006, .024), 10); piece("SM_P_Helmet", *c.done("p"))
    if go("SM_P_Plate"):  # breast and belly steel over the coat, one plate over the other, straps to the back
        c = Clay(); A = np.linspace(D(-64), D(64), 17)
        for z in ((1.455, 1.33, 1.22), (1.23, 1.15, 1.07), (1.08, 1.01, .93), (.94, .86, .78)):
            zs = np.linspace(z[0], z[2], 5); k = np.linspace(0, 1, 5); w = lambda t: 1 if z[0] < 1.4 else .62 + .38 * min(1, t * 2.2); g = smooth([[shell(tree, q - (.028 * math.cos(a * 1.4) if t == 0 and z[0] > 1.4 else 0), a * w(t), .026 + .012 * t) for a in A] for q, t in zip(zs, k)]); c.sheet("P_Plate", g[::-1], .006)
            c.pipe("P_PlateEdge", g[-1], .0065, 6)
            for j in (2, 8, 14) if z[0] < 1.4 else (3, 13): p = V(g[2 if z[0] < 1.4 else 3][j]); c.ball("P_PlateEdge", p, .008, 8)
        g = smooth([[shell(tree, q, math.pi + a, .024) for a in A * .8] for q in np.linspace(1.44, 1.02, 7)]); c.sheet("P_Plate", g[::-1], .006); c.pipe("P_PlateEdge", g[-1], .006, 6)
        for s in (-1, 1):
            c.pipe("P_Strap", [shell(tree, 1.40, s * D(42), .035), (s * .118, -.085, 1.485), (s * .120, .012, 1.522), (s * .116, .10, 1.485), shell(tree, 1.39, math.pi - s * D(40), .033)], .013, 7)
            for z in (1.22, 1.06): c.pipe("P_Strap", [shell(tree, z, s * D(q), .026) for q in (58, 80, 102, 128)], .011, 6)
        # a steel collar up to the jaw and plates that make him a third wider: at 25 m he is a block, not a man in a coat
        ring = lambda z, k: [V((math.sin(a) * .128 * k, .018 - math.cos(a) * .128 * k, z + .030 * (1 - math.cos(a)) / 2)) for a in np.linspace(D(38), D(322), 21)]
        c.sheet("P_Plate", [ring(1.485, 1.12), ring(1.53, 1.04), ring(1.575, 1.04), ring(1.612, 1.12)][::-1], .006); c.pipe("P_PlateEdge", ring(1.614, 1.12), .0075, 6)
        for s in (-1, 1):
            for lift, x0, x1, half in ((0, .100, .262, .125), (-.050, .180, .292, .118)):
                g = []
                for t in np.linspace(0, 1, 6): x = x0 + (x1 - x0) * t; top = 1.545 + lift - .085 * t ** 2; g.append([V((s * x, .010 + math.sin(b) * half, top - (1 - math.cos(b)) * .085)) for b in np.linspace(-1.45, 1.45, 11)])
                c.sheet("P_Plate", g if s > 0 else g[::-1], .006); c.pipe("P_PlateEdge", g[-1], .0075, 6)
        piece("SM_P_Plate", *c.done("p"))
    if go("SM_P_Tank"):  # tear gas on the back, a hose over the shoulder
        c = Clay(); y = shell(tree, 1.25, math.pi, .0).y + .092; X, R, lo, hi = .122, .082, 1.00, 1.66  # the necks stand up on both sides of his head: two horns against the light
        for s in (-1, 1): c.tube("P_Tank", (s * X, y, lo), (s * X, y, hi), R, None, 20); c.ball("P_Tank", (s * X, y, hi), (R, R, .055), 20); c.ball("P_Tank", (s * X, y, lo), (R, R, .035), 20); [c.tube("P_TankBand", (s * X, y, z), (s * X, y, z + .045), R + .0015, None, 20) for z in (1.10, 1.50)]; c.tube("P_PlateEdge", (s * X, y, hi + .04), (s * X, y, hi + .10), .018, None, 12); c.tube("P_Grip", (s * X, y, hi + .10), (s * X, y, hi + .115), .034, None, 14)
        c.pipe("P_PlateEdge", [(-X, y, hi + .075), (-.05, y, hi + .095), (.05, y, hi + .095), (X, y, hi + .075)], .010, 8); c.box("P_PlateEdge", (0, y - .062, 1.22), (.24, .02, .34))
        c.pipe("P_Rubber", [(-X, y, hi + .075), (-.20, y - .03, 1.66), (-.205, .06, 1.575), (-.165, -.05, 1.50), shell(tree, 1.38, D(-46), .025), shell(tree, 1.24, D(-40), .025)], .013, 8)
        for s in (-1, 1): c.pipe("P_Strap", [(s * .10, y - .055, 1.34), (s * .115, .11, 1.475), (s * .118, .012, 1.522), (s * .114, -.08, 1.475), shell(tree, 1.36, s * D(40), .014), shell(tree, 1.20, s * D(52), .014), shell(tree, 1.12, s * D(88), .016), shell(tree, 1.10, s * D(130), .016)], .010, 6)
        piece("SM_P_Tank", *c.done("p"))
    if go("SM_P_GasMask"):
        c = Clay(); H = [(1.475, .150, .135), (1.52, .118, .118), (1.57, .100, .112), (1.63, .104, .122), (1.70, .108, .128), (1.76, .100, .120), (1.80, .074, .092), (1.825, .036, .045)]  # an oilcloth hood down to the shoulders instead of the cap
        c.sheet("P_Hood", [[V((math.sin(a) * rx, .016 - math.cos(a) * ry * (.80 if abs(a) < .55 and z < 1.75 and z > 1.55 else 1), z)) for a in np.linspace(-math.pi, math.pi, 25)] for z, rx, ry in H][::-1], .004); c.ball("P_Hood", (0, .016, 1.815), (.045, .055, .018), 14); c.pipe("P_HoodSeam", [(0, .016 + ry * 1.0, z) for z, rx, ry in H], .004, 5)
        g = []; at = V((0, .012, 0))
        for z in np.linspace(1.742, 1.560, 9): g.append([shell(tree, z, a, .010, .16) if abs(a) > .5 or z > 1.70 else at + V((math.sin(a), -math.cos(a), 0)) * max((shell(tree, z, a, .010, .16) - at).xy.length, 0) + V((0, 0, z)) for a in np.linspace(D(-78), D(78), 15)])
        c.sheet("P_Rubber", smooth(g, 3)[::-1], .004)
        for s in (-1, 1): c.tube("P_PlateEdge", (s * .034, -.078, 1.684), (s * .041, -.115, 1.684), .030, None, 18); c.tube("P_Glass", (s * .040, -.112, 1.684), (s * .0412, -.1165, 1.684), .025, None, 18); c.pipe("P_Strap", [(s * .078, -.045, 1.68), (s * .094, .01, 1.69), (s * .082, .075, 1.69), (0, .112, 1.69)], .006, 6)
        c.tube("P_PlateEdge", (0, -.095, 1.612), (0, -.128, 1.600), .024, None, 16); c.tube("P_Can", (0, -.122, 1.602), (0, -.185, 1.578), .043, None, 20); c.tube("P_PlateEdge", (0, -.183, 1.579), (0, -.188, 1.577), .034, None, 16); piece("SM_P_GasMask", *c.done("p"))
    if go("SM_P_Coil"):  # the lineman: cable over the shoulder, a belt with tools
        c = Clay(); rng = np.random.default_rng(5)
        for k in range(5):
            o = .010 * (k - 2); pts = []
            for t in np.linspace(0, 2 * math.pi, 40, endpoint=False):
                h, s = math.cos(t), math.sin(t); x = -.155 + (.155 - h * .155) + o * .7; z = 1.285 + h * .235; z = min(z, 1.53); a = math.atan2(x, 1); w = shell(tree, min(z, 1.46), 0 if s > 0 else math.pi, 0); front = tree.ray_cast(V((x, -.6 if s > 0 else .6, min(z, 1.455))), V((0, 1 if s > 0 else -1, 0)))[0]; y = (front.y if front else 0) * (1 if abs(s) > .35 else abs(s) / .35) + (-1 if s > 0 else 1) * .020 * min(1, abs(s) * 3); pts.append((x + rng.normal(0, .002), y + o * .4, z + o * .5))
            c.pipe("P_Cable" if k % 2 else "P_Rubber", pts, .0085, 7, True)
        for k in range(7):  # the rest of the cable hangs from his shoulder as a big ring, further out than his arm
            w = .012 * (k - 3); c.pipe("P_Cable" if k % 2 else "P_Rubber", [(-.10 + w * .4 - .275 * math.sin(t), .175 + w, 1.16 + .275 * math.cos(t) + rng.normal(0, .003)) for t in np.linspace(0, 2 * math.pi, 40, endpoint=False)], .0095, 7, True)
        for t in (.6, 2.4, 4.4): c.pipe("P_Copper", [(-.10 - .275 * math.sin(t) + .024 * math.cos(q) * math.sin(t), .175 + .055 * math.sin(q), 1.16 + .275 * math.cos(t) - .024 * math.cos(q) * math.cos(t)) for q in np.linspace(0, 2 * math.pi, 12, endpoint=False)], .005, 5, True)
        A, B = V((-.10, .150, .62)), V((.235, .150, 2.26)); c.tube("P_Pole", A, B, .017, .015, 12); u = (B - A).normalized(); [c.tube("P_PlateEdge", A + u * q, A + u * (q + .05), .021, None, 12) for q in (.02, .85, 1.58)]  # the pole with which he pulls a line down: more than a head above him
        c.pipe("P_Steel", [B, B + u * .10, B + u * .17 + V((.05, 0, .01)), B + u * .16 + V((.12, 0, 0)), B + u * .09 + V((.155, 0, -.01)), B + u * .03 + V((.135, 0, -.015))], .010, 8); c.pipe("P_Steel", [B + u * .10, B + u * .23], .008, 8)
        c.pipe("P_Strap", [shell(tree, 1.02, t, .014) for t in np.linspace(0, 2 * math.pi, 28, endpoint=False)], .017, 6, True)
        for t, l, n in ((62, .16, "P_Grip"), (84, .13, "P_Steel"), (-66, .15, "P_Walnut")): p = shell(tree, 1.0, D(t), .036); c.box("P_Strap", p + V((0, 0, -.02)), (.045, .045, .10), Matrix.Rotation(D(t), 3, "Z")); c.tube(n, p + V((0, 0, .02)), p + V((0, 0, l * .6)), .011, .009, 10)
        piece("SM_P_Coil", *c.done("p"))
    if go("SM_P_Brim"):  # the marksman: a broad stiff hat with four dents, such as the mounted police wore
        c = Clay(); at = V((0, .012, 0)); L = [(1.728, .102, .124), (1.77, .099, .121), (1.82, .092, .112), (1.87, .078, .094), (1.902, .048, .058), (1.915, .012, .015)]
        c.sheet("P_Brim", [[at + V((math.sin(a) * rx * (1 - .10 * (z > 1.79) * max(0, math.cos(4 * a + math.pi)) ** 2), -math.cos(a) * ry * (1 - .10 * (z > 1.79) * max(0, math.cos(4 * a + math.pi)) ** 2), z)) for a in np.linspace(-math.pi, math.pi, 33)] for z, rx, ry in L][::-1], .004); c.ball("P_Brim", (0, .012, 1.909), (.022, .026, .008), 12)
        c.sheet("P_Brim", [[at + V((math.sin(a) * rx, -math.cos(a) * ry, z + (rx > .13) * ((rx - .10) * .20 * math.sin(a) ** 2 - (ry - .12) * .16 * math.cos(a) ** 2))) for a in np.linspace(-math.pi, math.pi, 41)] for z, rx, ry in ((1.734, .098, .120), (1.727, .150, .172), (1.728, .205, .225), (1.733, .245, .258))][::-1], .013); c.pipe("P_BrimBand", [at + V((math.sin(a) * .245, -math.cos(a) * .258, 1.727 + .029 * math.sin(a) ** 2 - .022 * math.cos(a) ** 2)) for a in np.linspace(0, 2 * math.pi, 40, endpoint=False)], .009, 6, True)  # curled up at the sides and thick at its edge: seen from the front a flat one is a line
        c.sheet("P_BrimBand", [[at + V((math.sin(a) * .1035, -math.cos(a) * .1255, z)) for a in np.linspace(-math.pi, math.pi, 33)] for z in (1.756, 1.732)], .003); c.pipe("P_Strap", [(.088, .0, 1.73), (.078, -.028, 1.64), (.044, -.062, 1.566), (0, -.074, 1.552), (-.044, -.062, 1.566), (-.078, -.028, 1.64), (-.088, 0, 1.73)], .004, 6); piece("SM_P_Brim", *c.done("p"))
    if go("SM_P_LadyHat"):  # Mrs. Pell: a hat from before the war, wider than her shoulders, with a ribbon, roses and a feather
        c = Clay(); at = V((0, .016, 0)); turn = np.linspace(-math.pi, math.pi, 41)
        c.sheet("Ch_FeltDark", [[at + V((math.sin(a) * rx, -math.cos(a) * ry, z)) for a in turn] for z, rx, ry in ((1.742, .108, .128), (1.790, .112, .130), (1.836, .106, .122), (1.858, .078, .092), (1.862, .010, .012))][::-1], .004); c.ball("Ch_FeltDark", (0, .016, 1.860), (.020, .024, .004), 12)
        edge = lambda a, k: .016 * k * math.sin(2 * a + .7) + .020 * k * math.cos(a - .5)
        c.sheet("Ch_FeltDark", [[at + V((math.sin(a) * rx, -math.cos(a) * ry, z + edge(a, k))) for a in turn] for z, rx, ry, k in ((1.746, .104, .124, 0), (1.742, .160, .180, .4), (1.738, .225, .240, .8), (1.730, .285, .295, 1))][::-1], .008); c.pipe("Ch_FeltDark", [at + V((math.sin(a) * .285, -math.cos(a) * .295, 1.727 + edge(a, 1))) for a in np.linspace(0, 2 * math.pi, 48, endpoint=False)], .0068, 6, True)
        c.sheet("Ch_RibbonRed", [[at + V((math.sin(a) * .1155, -math.cos(a) * .1345, z)) for a in turn] for z in (1.784, 1.750)], .003)
        for x, y, z, r, n in ((-.105, -.070, 1.776, .034, "M_CoralDark"), (-.128, -.020, 1.772, .028, "G_RedDeep"), (-.078, -.112, 1.770, .026, "G_RedDeep")):  # roses on her right side
            c.ball(n, (x, y, z), (r, r, r * .8), 12); [c.ball(n, (x + r * .62 * math.cos(a), y + r * .62 * math.sin(a), z - .004), (r * .55, r * .55, r * .5), 8) for a in np.linspace(0, 2 * math.pi, 6, endpoint=False)]
        quill = [V((-.110, .010, 1.782)), V((-.150, .080, 1.850)), V((-.150, .170, 1.880)), V((-.120, .270, 1.862)), V((-.085, .340, 1.820))]; c.pipe("Ch_FeltDark", quill, .0026, 5)
        for k in range(60):
            t = k / 60 * 3.999; i = int(t); p = quill[i].lerp(quill[i + 1], t - i); d = (quill[i + 1] - quill[i]).normalized(); w = .052 * math.sin(math.pi * min(1, .15 + k / 64)) + .008
            for s in (-1, 1): u = (d * .7 + V((s * .7, 0, -.15))).normalized(); c.tube("M_CoralDark", p, p + u * w, .0042, .0008, 4)
        piece("SM_P_LadyHat", *c.done("p"))
    if go("SM_P_Tape"):  # Otto: a tape measure round his neck, both ends hang over the jacket
        c = Clay()
        for s, low in ((-1, 1.02), (1, .93)):
            line = [(0, .098, 1.512), (s * .060, .085, 1.514), (s * .098, .030, 1.520), (s * .100, -.030, 1.495)] + [tuple(shell(tree, z, D(s * a), .012)) for z, a in ((1.44, 40), (1.36, 33), (1.26, 28), (1.16, 25), (1.08, 25), (low, 26))]
            out = [V((0, 1, .5)), V((s * .5, .8, .5)), V((s, .1, .4)), V((s * .7, -.6, .4))] + [V((s * .45, -.9, 0))] * 6; L = [V(p) for p in line]; rail = []
            for i, p in enumerate(L):
                d = (L[min(i + 1, len(L) - 1)] - L[max(i - 1, 0)]).normalized(); w = d.cross(out[i].normalized()).normalized() * .0105; rail.append((p - w, p + w))
            g = [[q + out[i].normalized() * .002 for q in rail[i]] for i in range(len(L))]
            for i in range(len(L) - 1):
                a, b, e, f = (c.bm.verts.new(q) for q in (*g[i], *g[i + 1][::-1])); c.bm.faces.new((a, b, e, f)); a, b, e, f = (c.bm.verts.new(q) for q in (*[q - out[j].normalized() * .002 for j, q in ((i, g[i][1]), (i, g[i][0]))], *[q - out[i + 1].normalized() * .002 for q in g[i + 1]])); c.bm.faces.new((a, b, e, f))
            c.add("P_Stripe", None); n = 0
            for i in range(3, len(L) - 1):
                for t in np.arange(0, 1, .025 / (L[i + 1] - L[i]).length): p = L[i].lerp(L[i + 1], t) + out[i].normalized() * .0055; w = (rail[i][1] - rail[i][0]) * (.5 if n % 4 == 0 else .28); q = rail[i][0].lerp(rail[i + 1][0], t) + out[i].normalized() * .0055; c.tube("P_Ink", q, q + w, .0011, None, 4); n += 1
            c.box("G_Brass", L[-1] + out[-1].normalized() * .002, (.024, .006, .012))
        piece("SM_P_Tape", *c.done("p"))
    if go("SM_P_Case"):  # and the long leather case of his rifle across the back, from the hip to above the other shoulder
        c = Clay(); y = shell(tree, 1.25, math.pi, .0).y + .060; A, B = V((-.30, y, .74)), V((.30, y, 1.80)); u = (B - A).normalized(); q = u.to_track_quat("Z", "Y").to_matrix(); L = (B - A).length
        c.tube("P_Case", A, A + u * L * .42, .072, .066, 16); c.tube("P_Case", A + u * L * .42, B, .066, .042, 16); c.ball("P_Case", A, .072, 16); c.ball("P_Case", B, .042, 14); [c.tube("P_BrimBand", A + u * L * k, A + u * (L * k + .03), .074 - .024 * max(0, k - .3), None, 16) for k in (.06, .40, .78)]
        c.pipe("P_Strap", [A + u * L * .30, shell(tree, 1.10, D(-120), .014), shell(tree, 1.12, D(-60), .014), shell(tree, 1.26, D(-8), .014), shell(tree, 1.40, D(38), .014), (.112, -.07, 1.485), (.116, .012, 1.522), (.112, .10, 1.48), A + u * L * .72], .010, 6); piece("SM_P_Case", *c.done("p"))
    if go("SM_P_Apron"):  # the waitress of the cafe: a white apron round the waist, its string tied behind
        t = body_hull(False, "citizen_woman"); c = Clay(); zs = np.linspace(1.075, .60, 9); A = np.linspace(-1, 1, 15); ring = lambda z, gap, n=29: [shell(t, z, 2 * math.pi * k / (n - 1), gap) for k in range(n)]
        g = smooth([[shell(t, z, a * (.95 + .25 * min(1, 4 * k / 8)) * (1 if k < 7 else 1 - .05 * (k - 6) ** 2 * abs(a) ** 3), .012 + .016 * k / 8) for a in A] for k, z in enumerate(zs)], 3); c.sheet("P_White", g[::-1], .004); c.pipe("P_White", g[-1], .006, 6)
        for z in (1.07, 1.085, 1.10): c.pipe("P_White", smooth([ring(z, .010)] * 3, 1)[1], .0085, 6, True)
        b = shell(t, 1.085, math.pi, .022)
        for s in (-1, 1): c.pipe("P_White", [b, b + V((s * .05, .012, .035)), b + V((s * .085, .010, .012)), b + V((s * .05, .010, -.020)), b], .0085, 6); c.pipe("P_White", [b, b + V((s * .020, .012, -.09)), b + V((s * .035, .020, -.20))], .0085, 6)
        piece("SM_P_Apron", *c.done("p"))
    for name, top, band, tall, wide in (("SM_P_Cap", "P_Cap", "P_CapBand", 1., 1.), ("SM_P_CapDark", "P_CapDark", "P_CapPeak", 1.16, 1.04), ("SM_P_CapSea", "P_CapDark", "P_CapPeak", .94, 1.13)):  # telephone man: a soft cap with eight seams, a button and a short peak. Night watchman: the same in black with a peak that shines
        if not go(name): continue
        c = Clay(); at = V((0, .012, 0)); up = lambda z: 1.728 + (z - 1.728) * tall; ring = lambda rx, ry, z, lean=0.: [at + V((math.sin(a) * rx * (1 - .03 * max(0, math.cos(8 * a)) ** 6), -math.cos(a) * ry * (1 - .03 * max(0, math.cos(8 * a)) ** 6), up(z) + lean * math.cos(a))) for a in np.linspace(-math.pi, math.pi, 65)]
        c.sheet(top, [ring(.099, .121, 1.728), ring(.103, .125, 1.752), ring(.114 * wide, .137 * wide, 1.776, -.006), ring(.113 * wide, .136 * wide, 1.795, -.010), ring(.092, .112, 1.815, -.012), ring(.052, .064, 1.826, -.010), ring(.010, .012, 1.829, -.008)][::-1], .004); c.ball(band, (0, .010, up(1.832)), (.010, .010, .005), 10)
        c.sheet(band, [ring(.1010, .1230, 1.750), ring(.0998, .1218, 1.726)], .003)
        if name == "SM_P_CapSea": c.ball("G_Brass", (0, -.118, 1.752), (.015, .005, .012), 10); c.pipe("G_Brass", [at + V((math.sin(a) * .103, -math.cos(a) * .126, 1.737)) for a in np.linspace(-1.1, 1.1, 21)], .0032, 6)  # the captain: lower and wider, a badge, a cord of brass over the peak
        peak = lambda k: [at + V((math.sin(a) * (.100 + .012 * k), -math.cos(a) * (.122 + .062 * k * max(0, math.cos(a * 1.35)) ** .6), 1.733 - .020 * k - .012 * math.sin(a) ** 2)) for a in np.linspace(-1.12, 1.12, 25)]
        c.sheet(band, [peak(k) for k in (0, .35, .7, 1)][::-1], .005); piece(name, *c.done("p"))
    if go("SM_P_HatSailor"):  # the white round hat of a sailor: a crown of four cuts, its brim turned up all round, worn to one side
        c = Clay(); at = V((.004, .010, 0)); ring = lambda rx, ry, z, lean=.012: [at + V((math.sin(a) * rx, -math.cos(a) * ry, z + lean * math.sin(a) - .008 * math.cos(a))) for a in np.linspace(-math.pi, math.pi, 49)]
        c.sheet("P_White", [ring(.100, .122, 1.738), ring(.101, .123, 1.775), ring(.094, .115, 1.800), ring(.066, .082, 1.817), ring(.012, .016, 1.823)][::-1], .004)
        c.sheet("P_White", [ring(.101, .123, 1.737), ring(.111, .133, 1.742), ring(.117, .140, 1.765), ring(.117, .141, 1.790), ring(.113, .137, 1.794)], .006); c.pipe("P_Stripe", ring(.1185, .1415, 1.752), .0012, 4); piece("SM_P_HatSailor", *c.done("p"))
    if go("SM_P_Flat"):  # his second coat: a flat tweed cap, drawn forward over a small peak
        c = Clay(); at = V((0, .012, 0)); ring = lambda rx, ry, z, fall=0., fwd=0.: [at + V((math.sin(a) * rx, -math.cos(a) * ry - fwd, z - fall * (.5 + .5 * math.cos(a)))) for a in np.linspace(-math.pi, math.pi, 49)]
        def soft(G, n=4):  # a round shape through a few rings
            at_ = lambda i: np.array([p[:] for p in G[min(max(i, 0), len(G) - 1)]]); return [[V(p) for p in .5 * (2 * b + (d - a) * t + (2 * a - 5 * b + 4 * d - e) * t * t + (3 * b - a - 3 * d + e) * t ** 3)] for i in range(len(G) - 1) for a, b, d, e in [(at_(i - 1), at_(i), at_(i + 1), at_(i + 2))] for t in np.arange(0, 1, 1 / n)] + [G[-1]]
        c.sheet("P_Tweed", soft([ring(.099, .121, 1.726), ring(.112, .136, 1.752, .002, .006), ring(.120, .150, 1.780, .012, .016), ring(.113, .142, 1.808, .020, .016), ring(.078, .100, 1.828, .020, .010), ring(.012, .016, 1.833, .016)])[::-1], .005); c.ball("P_TweedSeam", (0, .010, 1.827), (.009, .009, .004), 10)
        for s in (-1, 1): c.pipe("P_TweedSeam", [at + V((s * x, y, z)) for x, y, z in ((.004, .0, 1.827), (.056, -.052, 1.817), (.090, -.100, 1.796))], .0020, 5)
        peak = lambda k: [at + V((math.sin(a) * (.100 + .006 * k), -math.cos(a) * (.121 + .050 * k * max(0, math.cos(a * 1.4)) ** .6), 1.736 - .016 * k - .010 * math.sin(a) ** 2)) for a in np.linspace(-1.08, 1.08, 25)]
        c.sheet("P_Tweed", [peak(k) for k in (0, .35, .7, 1)][::-1], .006); piece("SM_P_Flat", *c.done("p"))
    if go("SM_P_Bib"):  # the bib of the telephone man's overall, over the breast, with two straps to the back and a pocket for pencils
        t = body_hull(False, "citizen_man"); c = Clay(); g = smooth([[shell(t, z, a * (.62 if z > 1.15 else .62 + (1.15 - z) * 4.5), .010) for a in np.linspace(-1, 1, 17)] for z in np.linspace(1.395, .98, 11)], 3); c.sheet("P_Denim", g[::-1], .005)
        for row in (g[0], [r[0] for r in g], [r[-1] for r in g]): c.pipe("P_DenimSeam", [V(p) + V((0, -.002, 0)) for p in row], .0024, 5)
        pocket = [[shell(t, z, a * .24, .018) for a in np.linspace(-1, 1, 7)] for z in (1.325, 1.285, 1.235)]; c.sheet("P_Denim", pocket[::-1], .005); c.pipe("P_DenimSeam", pocket[0], .0022, 5); c.pipe("P_Stripe", [shell(t, z, .10, .020) for z in (1.345, 1.30)], .0035, 6)
        for s in (-1, 1):
            a, b = shell(t, 1.385, s * .56, .014), shell(t, 1.30, math.pi - s * .25, .012); over = [a, shell(t, 1.43, s * .60, .012), V((s * .098, -.060, 1.500)), V((s * .100, .010, 1.528)), V((s * .092, .075, 1.500)), shell(t, 1.42, math.pi - s * .48, .012), b, shell(t, 1.05, math.pi - s * .12, .012)]
            over = [V(p) for p in over]
            for k in (2, 3, 4):
                hit = t.ray_cast(V((over[k].x, over[k].y, 1.58)), V((0, 0, -1)))  # from below the hat
                if hit[0]: over[k].z = hit[0].z + .010
            c.sheet("P_Denim", [[p + V((d, 0, 0)) for p in over] for d in (-.017, .017)], .004); c.box("P_Steel", a + V((0, -.006, 0)), (.036, .006, .026))
        piece("SM_P_Bib", *c.done("p"))
    if go("SM_P_Long"):  # the waiter's long apron, its string tied behind
        t = body_hull(False, "citizen_man"); c = Clay(); zs = np.linspace(1.05, .58, 10); ring = lambda z, gap, n=29: [shell(t, z, 2 * math.pi * k / (n - 1), gap) for k in range(n)]
        g = smooth([[shell(t, max(z, .80), a * 1.45, .014 + .010 * k / 9) + V((0, -.060 * (.80 - z) / .3 if z < .80 else 0, min(0, z - .80))) for a in np.linspace(-1, 1, 19)] for k, z in enumerate(zs)], 3); c.sheet("P_White", g[::-1], .004); c.pipe("P_White", g[-1], .005, 6)
        for z in (1.045, 1.058): c.pipe("P_White", smooth([ring(z, .012)] * 3, 1)[1], .0075, 6, True)
        b = shell(t, 1.05, math.pi, .026)
        for s in (-1, 1): c.pipe("P_White", [b, b + V((s * .040, .012, .026)), b + V((s * .070, .010, .006)), b + V((s * .040, .010, -.018)), b], .007, 6); c.pipe("P_White", [b, b + V((s * .016, .012, -.08)), b + V((s * .028, .018, -.17))], .007, 6)
        piece("SM_P_Long", *c.done("p"))
    if any(go(n) for n in ("SM_P_VestCoat", "SM_P_VestPadded", "SM_P_VestSteel")):  # what he buys at the hardware shop and takes from the shelves (nr::EVest), over his own coat
        t = body_hull(False, "detective")
        def over(c, s, x, out, r, lo=1.36, col="P_Strap"):  # a strap over the shoulder, from the breast to the back. Both edges lie on the cloth; its ends go under the vest
            def edge(d):
                w = d / .17; rows = [shell(t, lo - .03, s * D(x) + s * w, .012), shell(t, lo, s * D(x) + s * w, out), shell(t, 1.425, s * D(x) + s * w, out)]
                for y in np.linspace(-.085, .100, 8):
                    hit = t.ray_cast(V((s * (.118 + d), y, 1.60)), V((0, 0, -1))); rows.append(V((s * (.118 + d), y, (hit[0].z if hit[0] else 1.50) + .012)))
                return rows + [shell(t, z, math.pi - s * D(x - 2) - s * w, q) for z, q in ((1.425, out), (lo, out), (lo - .03, .012))]
            g = np.array([[p[:] for p in edge(d)] for d in np.linspace(-r, r, 4)])
            for _ in range(2): g[:, 1:-1] = .5 * g[:, 1:-1] + .25 * (g[:, :-2] + g[:, 2:])
            g[:, 3:-3, 2] += .005; c.sheet(col, g[::1 if s > 0 else -1], .006)
        loop = lambda z, gap, n=33: smooth([[shell(t, z, 2 * math.pi * k / (n - 1), gap) for k in range(n)]] * 3, 2)[1]
        if go("SM_P_VestCoat"):  # a band of cartridges across the breast and four pouches on the belt
            c = Clay(); P = [shell(t, z, D(a), .014) for z, a in ((1.44, 40), (1.37, 27), (1.29, 9), (1.21, -12), (1.13, -36), (1.07, -66))] + [shell(t, z, D(a), .014) for z, a in ((1.08, -110), (1.17, -150), (1.28, 180), (1.38, 150), (1.45, 138))] + [V((.112, .070, 1.515)), V((.116, .005, 1.535)), V((.108, -.065, 1.508))]
            for k in (11, 12, 13):
                hit = t.ray_cast(V((P[k].x, P[k].y, 1.60)), V((0, 0, -1)))
                if hit[0]: P[k].z = hit[0].z + .012
            c.pipe("P_Strap", P, .0155, 8, True); L = [P[i].lerp(P[i + 1], q) for i in range(5) for q in (.1, .35, .6, .85)]
            for i, p in enumerate(L):  # the cartridges stand in loops, points down
                out = (V((p.x, p.y - .012, 0))).normalized(); q = p + out * .018; c.tube("P_TankBand", q + V((0, 0, .026)), q - V((0, 0, .020)), .0068, None, 10); c.tube("P_Plate", q - V((0, 0, .020)), q - V((0, 0, .033)), .0062, .0025, 10); c.box("P_Strap", q + out * .001 - V((0, 0, .002)), (.019, .017, .013), Matrix.Rotation(math.atan2(out.x, -out.y), 3, "Z"))
            for z in (1.005, 1.022, 1.039): c.pipe("P_Strap", loop(z, .012)[:-1], .010, 6, True)
            f = shell(t, 1.022, 0, .026); c.box("P_Steel", f, (.050, .008, .046)); c.box("P_Strap", f + V((0, -.002, 0)), (.030, .009, .028))
            for a in (30, 56, -30, -56):
                p = shell(t, 1.015, D(a), .034); R = Matrix.Rotation(D(a), 3, "Z"); c.box("P_Case", p, (.074, .042, .092), R); c.box("P_Case", p + R @ V((0, -.004, .030)), (.080, .046, .040), R); c.ball("P_TankBand", p + R @ V((0, -.028, .018)), .0055, 8)
            piece("SM_P_VestCoat", *c.done("p"))
        if go("SM_P_VestPadded"):  # thick canvas with wool in it, sewn in bands, laced at the sides
            c = Clay(); zs = np.linspace(1.415, 1.025, 45); puff = lambda k: .018 + .0065 * abs(math.sin(math.pi * k / 44 * 11)) ** .7
            for mid, half in ((0, D(80)), (math.pi, D(80))):
                g = [[shell(t, z, mid + a * half * (.60 + .40 * min(1, k / 15)), puff(k)) + V((0, 0, .030 * abs(a) ** 2 * (k == 0))) for a in np.linspace(-1, 1, 23)] for k, z in enumerate(zs)]; q = np.array([[p[:] for p in r] for r in g])
                q[:, 1:-1] = .5 * q[:, 1:-1] + .25 * (q[:, :-2] + q[:, 2:]); g = q; c.sheet("P_Hood", g[::-1], .008); [c.pipe("P_HoodSeam", g[k], .0016, 5) for k in range(4, 44, 4)]
                for row in (g[0], g[-1], [r[0] for r in g], [r[-1] for r in g]): c.pipe("P_HoodSeam", row, .0050, 6)
            for s in (-1, 1):
                over(c, s, 27, .022, .030, 1.40, "P_Hood")
                for z in (1.235, 1.150, 1.065): c.pipe("P_Strap", [shell(t, z, s * D(q), .026) for q in (70, 82, 98, 110)], .0075, 6); c.box("P_Steel", shell(t, z, s * D(69), .032), (.024, .010, .026), Matrix.Rotation(s * D(69), 3, "Z"))
            piece("SM_P_VestPadded", *c.done("p"))
        if go("SM_P_VestSteel"):  # four strips of steel over each other on canvas, riveted; lighter than the plate of the Bulldogs
            c = Clay()
            for mid in (0, math.pi):
                g = smooth([[shell(t, z, mid + a * D(74) * (.58 if z > 1.33 else .58 + .42 * min(1, (1.33 - z) * 9)), .014) for a in np.linspace(-1, 1, 19)] for z in np.linspace(1.43, 1.00, 13)], 2); c.sheet("P_Can", g[::-1], .006); c.pipe("P_Strap", g[-1], .0055, 6)
                for j, (hi, lo) in enumerate(((1.418, 1.300), (1.318, 1.205), (1.223, 1.110), (1.128, 1.015))):
                    w = D((40, 60, 66, 66)[j]); g = smooth([[shell(t, z, mid + a * w, .024 + .007 * k / 4 + .002 * (3 - j)) for a in np.linspace(-1, 1, 17)] for k, z in enumerate(np.linspace(hi, lo, 5))], 2); c.sheet("P_Plate", g[::-1], .005); c.pipe("P_PlateEdge", g[-1], .0042, 6)
                    for q in (1, 5, 11, 15): c.ball("P_PlateEdge", V(g[3][q]), .0068, 8)
            for s in (-1, 1):
                over(c, s, 24, .020, .021, 1.405)
                for z in (1.215, 1.075): c.pipe("P_Strap", [shell(t, z, s * D(q), .028) for q in (60, 78, 102, 120)], .010, 6); c.box("P_Steel", shell(t, z, s * D(76), .038), (.032, .010, .034), Matrix.Rotation(s * D(76), 3, "Z"))
            piece("SM_P_VestSteel", *c.done("p"))
    if go("SM_P_Bow"):  # the waiter: a black bow tie under his chin
        t = body_hull(False, "citizen_man"); c = Clay(); o = shell(t, 1.497, 0, .006)
        for s in (-1, 1): c.sheet("P_Bow", [[o + V((s * x, -.004 - .006 * math.sin(math.pi * min(1, x / .050)) + .05 * x * x / .05, h * (.008 + .016 * min(1, x / .034)) - .10 * x * x)) for x in np.linspace(.004, .052, 9)] for h in np.linspace(-1, 1, 6)][::s], .006)
        c.ball("P_Bow", o + V((0, -.008, 0)), (.0085, .0075, .0105), 12); piece("SM_P_Bow", *c.done("p"))
    for s, name in ((1, "SM_P_Stripes_L"), (-1, "SM_P_Stripes_R")):  # three chevrons on each upper arm, in the rest pose
        if not go(name): continue
        c = Clay(); a, b = V(kit.JOINTS["upperarm_l"][1]), V(kit.JOINTS["lowerarm_l"][1]); d = (b - a).normalized(); out = V((d.z, 0, -d.x)) * -1; out = out if out.z > 0 else -out; side = d.cross(out); tree = body_hull(True)
        for k in range(3):
            q = []
            for t in np.linspace(-1, 1, 9): ang = t * .85; way = out * math.cos(ang) + side * math.sin(ang); o = a + d * (.115 + k * .020 + .030 * abs(t)); h = tree.ray_cast(o + way * .3, -way)[0]; p = (h if h else o + way * .06) + way * .003; q.append(V((p.x * s, p.y, p.z)))
            c.pipe("P_Stripe", q, .0052, 5)
        piece(name, *c.done("p"))


# ---------------------------------------------------------------- the wardrobe
SKIN = {"pale": ((.53, .32, .23), (.36, .15, .11)), "ruddy": ((.42, .205, .135), (.33, .14, .10)), "olive": ((.30, .165, .095), (.24, .10, .07)), "tan": ((.36, .20, .125), (.28, .12, .085)), "brown": ((.135, .068, .040), (.115, .045, .035)), "dark": ((.060, .031, .020), (.075, .030, .026))}
HAIR = ((.012, .009, .007), (.035, .018, .009), (.075, .070, .066), (.070, .020, .009), (.10, .062, .026), (.018, .012, .009))
COATS = ((.055, .046, .040), (.018, .022, .034), (.070, .054, .034), (.030, .030, .032), (.040, .018, .018), (.024, .036, .030), (.085, .075, .060), (.050, .036, .050))  # as in Web/src/people.js
TIES = ((.16, .010, .012), (.012, .013, .020), (.02, .05, .035), (.12, .07, .012), (.045, .02, .06))


def of(skin, hair, **more):
    """What one person looks like: column name -> colour. A name that ends in * takes every column that begins so."""
    s, l = SKIN[skin]; d = {k: s for k in ("Ch_Skin", "Ch_SkinRuddy", "Ch_SkinPale", "Ch_SkinOlive")}; d.update(Ch_Lip=l, Ch_Nail=tuple(x * 1.06 for x in s), Ch_Shave=tuple(x * .62 for x in s)); d.update({k: HAIR[hair] for k in ("Ch_HairDark", "Ch_HairBrown", "Ch_HairGrey", "Ch_HairAuburn")}); d.update(more); return d


def coat(c, hat=None, trim=.7, **more):
    t = tuple(x * trim for x in c); d = {k: c for k in ("Ch_Trench", "Ch_Overcoat", "Ch_Suit", "Ch_WomanCoat", "Ch_Uniform")}; d.update({k: t for k in ("Ch_TrenchTrim", "Ch_OvercoatTrim", "Ch_SuitTrim", "Ch_WomanTrim", "Ch_UniformTrim")})
    if hat: d.update({k: hat for k in ("Ch_Felt", "Ch_FeltGrey", "Ch_FeltDark")})
    d.update(more); return d


def rows():
    """name -> list of outfits. The name says who wears them; NRPeopleLook.h picks one of the list by the number of the person."""
    navy, R = (.012, .018, .040), {}
    skins = ("ruddy", "pale", "tan", "olive", "brown", "pale", "ruddy", "dark")
    cop = lambda c, n, **m: [{**of(skins[i], (1, 0, 2, 0, 5, 3, 4, 5)[i]), **coat(c), **m} for i in range(n)]
    R["Plain"] = [{}]
    R["Watchman"] = cop((.050, .046, .036), 4, Ch_Brass=(.30, .30, .31), Ch_UniformTrim=(.024, .021, .016))
    R["Patrolman"] = cop(navy, 8)
    R["Riot"] = cop((.014, .017, .026), 4)
    R["Bulldog"] = cop((.016, .016, .018), 4)
    R["Gasser"] = cop((.034, .038, .026), 4)
    R["Lineman"] = cop((.045, .036, .022), 4, Ch_UniformTrim=(.022, .017, .010))
    R["Marksman"] = cop((.020, .024, .030), 4, Ch_Brass=(.05, .05, .05))
    R["Sergeant"] = [{**of("ruddy", 2), **coat((.015, .022, .050))}]
    man = lambda k, i: {**of(("pale", "olive", "ruddy", "tan", "brown", "pale", "dark", "olive")[(i * 5 + k) % 8], (0, 1, 2, 3, 4, 5)[(i * 7 + k) % 6]), **coat(COATS[i % 8], tuple(x * .55 for x in COATS[i % 8]) if i % 3 else None), "Ch_TieRed": TIES[(i * 3 + k) % 5], "Ch_TieDark": TIES[(i * 3 + k + 1) % 5], "Ch_Trouser": tuple(x * .55 for x in COATS[(i + 3) % 8])}
    R["Suit"] = [{**man(0, i), "Ch_Trouser": COATS[i % 8]} for i in range(16)]  # a suit: jacket and trousers of one cloth
    R["Trench"] = [man(1, i + (0 if i < 8 else 0)) if i else {**of("pale", 0)} for i in range(16)]
    lips = ((.28, .012, .016), (.20, .02, .03), (.33, .05, .04))
    R["Woman"] = [{**of(("pale", "tan", "brown", "olive", "pale", "dark", "ruddy", "pale")[i % 8], (3, 0, 5, 1, 4, 5, 2, 0)[i % 8]), **coat(COATS[(i * 3 + 1 + i // 8) % 8] if i % 5 else (.10, .012, .016), tuple(x * .5 for x in COATS[(i * 3 + 1) % 8])), "Ch_Lipstick": lips[i % 3], "Ch_RibbonRed": TIES[i % 5], "Ch_Stocking": tuple(x * .42 for x in SKIN[("pale", "tan", "brown", "olive", "pale", "dark", "ruddy", "pale")[i % 8]][0])} for i in range(16)]
    R["Clerk"] = [{**of("pale", 2), **coat((.060, .050, .038)), "Ch_TieRed": (.02, .05, .035)}]
    R["Dot"] = [{**of("pale", 0), **coat((.10, .030, .036), (.030, .010, .012), .65), "Ch_Lipstick": (.26, .012, .018), "Ch_RibbonRed": (.012, .010, .010)}]
    R["Sal"] = [{**of("olive", 0), **coat((.030, .034, .040), (.016, .018, .022), .65), "Ch_TieDark": (.10, .012, .012)}]
    R["Augie"] = [{**of("brown", 5), **coat((.060, .050, .030), (.034, .026, .016), .65), "Ch_TieDark": (.12, .07, .012)}]
    R["Wren"] = [{**of("pale", 1), **coat((.022, .026, .034), (.012, .013, .016), .65), "Ch_TieDark": (.012, .013, .020)}]
    R["Porter"] = [{**of("pale", 4), **coat((.095, .018, .022), None, .6), "Ch_TieRed": (.015, .014, .016), "Ch_TieDark": (.015, .014, .016), "Ch_Trouser": (.016, .015, .018), "Ch_Glove": SKIN["pale"][0]}]
    R["Waitress"] = [{**of("tan", 3), **coat((.16, .30, .27), (.62, .58, .50), .8), "Ch_Lipstick": lips[2], "Ch_RibbonRed": (.3, .02, .02), "Ch_Glove": SKIN["tan"][0]}]
    him = of("pale", 1); black = (.012, .012, .013); wool = (.045, .028, .018)  # the clothes he borrows, in the order of nr.Suit 1 to 5: night watchman, telephone man, waiter, policeman, and a second coat of his own
    R["Borrowed"] = [{**him, **coat((.014, .015, .018), None, .9), "Ch_Trouser": (.022, .022, .024), "Ch_TieRed": black, "Ch_TieDark": black, "Ch_Glove": (.085, .040, .018)},
                     {**him, **coat((.120, .090, .050), None, .85), "Ch_Trouser": (.028, .042, .072), "Ch_TieRed": (.05, .036, .018), "Ch_TieDark": (.05, .036, .018), "Ch_Glove": (.20, .105, .040)},
                     {**him, **coat((.60, .58, .53), None, .92), "Ch_Trouser": black, "Ch_TieRed": (.55, .54, .50), "Ch_TieDark": (.55, .54, .50), "Ch_Glove": (.56, .54, .50)},
                     {**him, **coat(navy), "Ch_Glove": black},
                     {**him, **coat((.230, .165, .090), None, .7), "Ch_Trouser": (.050, .046, .042), "Ch_TieRed": (.020, .045, .060), "Ch_TieDark": (.020, .045, .060)}]
    R["Buyers"] = [{**of("pale", 2), **coat((.085, .022, .050), (.03, .008, .02), .6), "Ch_Lipstick": lips[1], "Ch_RibbonRed": (.03, .008, .02), "Ch_Stocking": (.05, .045, .045), "Ch_Glove": (.030, .010, .020)},  # Mrs. Pell, Captain Rourke, Otto
                   {**of("ruddy", 2), **coat((.011, .016, .030), None, .8), "Ch_Trouser": (.030, .028, .026), "Ch_Shirt": (.020, .024, .034), "Ch_TieRed": (.020, .024, .034), "Ch_TieDark": (.020, .024, .034), "Ch_Glove": SKIN["ruddy"][0]},
                   {**of("olive", 0), **coat((.085, .020, .026), None, .6), "Ch_Trouser": (.022, .020, .022), "Ch_TieRed": (.30, .17, .03), "Ch_TieDark": (.30, .17, .03), "Ch_Glove": SKIN["olive"][0]}]
    return R


def palette():
    R = rows(); flat = [o for l in R.values() for o in l]; assert len(flat) <= MAX, len(flat); C, M = np.zeros((MAX, MAX, 3)), np.zeros((MAX, MAX, 3))  # no alpha: Unreal would paint over whatever is under an alpha of 0
    for x, n in enumerate(COLUMNS):
        c, r, m = look(n); C[:, x], M[:, x] = c, (r, m, 1. if n.startswith(CLOTH) else .5 if n.startswith("Ch_Hair") else .25 if n.startswith(("Ch_Skin", "Ch_Eye", "Ch_Iris", "Ch_Pupil", "Ch_Lip", "Ch_Leather")) else 0.)  # cloth 1, hair a half: the material draws its strands; skin, eyes and wet shoes a quarter: they mirror less
        for y, o in enumerate(flat):
            if n in o: C[y, x] = o[n]
    C = srgb(C); big = lambda a: a.repeat(CELL, 0).repeat(CELL, 1)
    picture("T_People_C", big(C)); picture("T_People_R", big(M)); at, order = 0, []
    for k, l in R.items(): order.append((k, at, len(l))); at += len(l)
    with open(ROOT + "/Source/NickelRain/Game/NRPeopleData.inl", "w") as f:
        f.write("// Written by Art/unreal/people/make_people.py: the wardrobe. Do not change by hand.\n// Name, first row of the palette, how many outfits.\n" + "".join(f'\t{{"{k}", {a}, {n}}},\n' for k, a, n in order))
    return order


def picture(name, a):
    h, w = a.shape[:2]; a = np.dstack([a, np.ones((h, w))]) if a.shape[2] == 3 else a; im = bpy.data.images.new(name, w, h, alpha=True); im.alpha_mode = "STRAIGHT"; im.colorspace_settings.name = "Non-Color"; im.file_format = "PNG"; im.filepath_raw = f"{HERE}/{name}.png"; im.pixels.foreach_set(a[::-1].astype(np.float32).ravel()); im.save(); bpy.data.images.remove(im)


if __name__ == "__main__":
    names = NAMES; mf = f"{HERE}/manifest.json"; old = json.load(open(mf)) if os.path.exists(mf) else {}
    COLUMNS += old.get("columns", [])                                 # columns keep their place, so that one model can be made anew by itself
    for n, s in FIGURES.items():
        if not names or n in names: figure(n, s)
    if not names or any(n.startswith("SM_") for n in names): pieces({n for n in names if n.startswith("SM_")} if names else None)
    import shutil
    for t in ("masks_C.jpg", "twill_N.jpg"): shutil.copyfile(f"{ROOT}/Web/data/arsenal_{t}", f"{HERE}/T_People_{t[:-6].title()}_{t[-5]}.jpg")
    order = palette(); man = {"meshes": {**old.get("meshes", {}), **FACTS}, "columns": COLUMNS, "rows": order, "cells": MAX}; json.dump(man, open(mf, "w"), indent=1); print("COLUMNS", len(COLUMNS), "ROWS", sum(n for _, _, n in order))
