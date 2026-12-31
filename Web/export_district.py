"""Packs the open district for the browser from Art/kit_data/district.json and the finished art.
  Art/bl ../Web/export_district.py [models|pack] [name ...]     models: thin the art (slow, cached in Web/build/district); pack: light, visibility and files
One vertex is 16 bytes: place 3 x int16, palette, flags; facing 3 x int8, shade; texture 2 x int16. Every model is one draw call."""
import json
import math
import os
import sys
import time
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); ART = ROOT + "/Art"; OUT = ROOT + "/Web/data"; CACHE = ROOT + "/Web/build/district"
sys.path[:0] = [ART, ART + "/kit"]; os.makedirs(CACHE, exist_ok=True); os.environ.pop("NR_PREVIEW", None)
import bpy  # noqa: E402
import bmesh  # noqa: E402
import numpy as np  # noqa: E402
import nr_mesh  # noqa: E402
from nr_mesh import MATS, TILE  # noqa: E402
T0 = time.time(); say = lambda *a: print(*a, round(time.time() - T0), "s", flush=True)

# model: triangles of each distance version, smallest loose part kept (metres) in each
FAR = {"BldSash", "BldSashWorn", "BldSashCream", "BldCurtain", "BldVelvet", "BldLinen", "BldGalv", "BldTin", "BldLeaf", "BldChina", "BldClay", "BldDenim", "BldGhost"}  # in windows, not seen from afar
PANE = {"GlassDark", "BldRoom", "BldWallLit", "BldWallCool", "BldDrapeLit", "BldShadeGlow", "BldBlindLit", "BldShadow", "BldDoorWorn"}  # what closes a window: when thinning ate it, one looked through the house
THIN_IRON = {"Iron", "BldSash", "BldSashWorn", "BldSashCream"}
BLD = ((16000, 7500, 4200), (.05, .30, .9)); SLIM = (0, .055, .20)   # and bars thinner than this go with the distance
CARS = ((9000, 2600, 620), (.03, .12, .4)); WHOLE = 1 << 20   # ground near the feet keeps every face: with fixed tile edges, a small budget tears holes along the kerbs
THIN = {"SM_StreetLamp": ((2600, 700, 160), (.02, .1, .3)), "SM_Elevated_Bay": ((1900, 900, 320), (.05, .2, .5)), "SM_Newsstand": ((6500, 1500, 260), (.02, .12, .5)), "SM_PhoneBooth": ((3600, 900, 160), (.02, .12, .4)),
        "SM_WaterTower": ((3000, 900, 260), (.05, .2, .5)), "SM_TrainCar": ((9000, 2500, 700), (.05, .15, .4)), "SM_TrafficSignal": ((2600, 600, 120), (.02, .1, .3)), "SM_StreetClock": ((2600, 700, 140), (.02, .1, .3)),
        "SM_Sign_Hotel": ((4200, 1400, 420), (.02, .1, .2)), "SM_NeonCocktail": ((2600, 1000, 300), (.02, .08, .2)), "SM_NeonArrow": ((2600, 900, 300), (.02, .08, .2)), "SM_Dumpster_Period": ((3000, 700, 90), (.03, .12, .5)),
        "SM_Street_12m": ((WHOLE, 1900, 110), (0, 0, 0)), "SM_Intersection": ((WHOLE, 3300, 2800), (0, 0, 0)), "SM_Alley_6m": ((WHOLE, 60, 60), (0, 0, 0)), "SM_Alley_Mouth_1m": ((WHOLE, 420, 300), (0, 0, 0)),
        "SM_Junction_T": ((WHOLE, 3300, 2800), (0, 0, 0)), "SM_Junction_L": ((WHOLE, 3300, 2800), (0, 0, 0)), "SM_Yards": ((9000, 9000, 9000), (0, 0, 0)), "SM_Barricade": ((900, 300, 60), (.0, .05, .3)), "SM_Bld_Garage": ((6000, 2200, 500), (.03, .25, .9)), "SM_Bld_Hideout": ((9000, 3000, 700), (.02, .25, .9)),
        "SM_Bld_Bank": ((15000, 7000, 3600), (.05, .3, .9)), "SM_Bld_Ferry": ((6000, 4500, 3000), (.05, .2, .4)), "SM_Bld_Power": ((6500, 5000, 3000), (.05, .2, .4)), "SM_Bld_Radio": ((7000, 5000, 3200), (.02, .05, .08)), "SM_Bld_Pier": ((4500, 3200, 2200), (.02, .05, .1)), "SM_Shut_Cafe": ((500, 260, 90), (.0, .03, .3)), "SM_Shut_Hotel": ((700, 320, 120), (.0, .03, .3)), "SM_RugRack": ((900, 300, 80), (.0, .05, .2)), "SM_Hideout_Room": ((15000, 4500, 700), (.0, .07, .5)), "SM_Hideout_Lane": ((6000, 2000, 400), (.0, .06, .4)),
        "SM_AlleyPipes": ((2600, 600, 120), (.02, .1, .4)), "SM_Laundry": ((3000, 700, 200), (.03, .1, .3)), "SM_CablesSpan": ((900, 300, 90), (.02, .1, .3)), "SM_PosterSet": ((3200, 900, 200), (.02, .06, .3)), "SM_Bench": ((1600, 400, 60), (.02, .1, .3)),
        "SM_Mailbox": ((1500, 350, 60), (.02, .08, .3)), "SM_Hydrant": ((1500, 350, 60), (.02, .06, .2)), "SM_TrashCan": ((1200, 260, 50), (.02, .08, .3)), "SM_Crate": ((1200, 220, 24), (.02, .1, .3)), "SM_FireAlarmBox": ((1600, 350, 60), (.02, .06, .3)),
        "SM_RooftopVent": ((1800, 420, 70), (.03, .1, .3)), "SM_SteamVent": ((900, 240, 60), (.02, .08, .3)), "SM_AlleyCat": ((2200, 500, 80), (.0, .02, .1)), "SM_Pigeon": ((1200, 260, 60), (.0, .02, .05)), "SM_CrateStack": ((2200, 420, 60), (.02, .1, .3)), "SM_TrunkStack": ((1600, 400, 60), (.02, .1, .3)),
        "SM_Bld_SkylightLeaf": ((140, 90, 40), (.02, .1, .3)), "SM_Bld_HatchLid": ((120, 60, 24), (.02, .1, .3)), "SM_Awning": ((1200, 400, 80), (.02, .1, .3)), "SM_PuddleDecal": None}
for n in ("SM_Sedan", "SM_Sedan_Maroon", "SM_Taxi", "SM_PoliceCar", "SM_DeliveryTruck"): THIN[n] = CARS
HIDDEN = {"VhSeat", "VhTrim", "VhDial"}  # behind dark glass
SIGNS = {"SM_Bld_VelvetHour": [("VELVET", "THEATER"), ("MARINE", "THEATER"), ("SILVER", "THEATER")], "SM_Bld_Hotel": [("LANTERN",), ("HARBOUR",), ("PELICAN",)], "SM_Bld_Cafe": [("CAPER",), ("COMET",), ("DAISY",)]}
TINTS = {1: {"NeonRed": "NeonTeal"}, 2: {"NeonRed": "NeonAmber", "NeonTeal": "NeonRed"}}


def sources():
    """Every model the plan uses. Buildings come without their names; the names are models of their own, so one house can carry several."""
    from kit import buildings as B, ground, props, vehicles, pawnshop
    import district as plan
    out, real = {}, B.letters; words = {w for v in SIGNS.values() for s in v[0] for w in [s]}
    def quiet(m, text, *a, **k): return 0 if text in words and m.name.startswith("SM_Bld") else real(m, text, *a, **k)
    B.letters = quiet
    for f in (B.pawnshop, B.velvet_hour, B.hotel, B.cafe, B.tenement, B.skylight_leaf, B.hatch_lid): o = f(); out[o.name] = o
    B.letters = real
    for name, sets in SIGNS.items():
        f = {"SM_Bld_VelvetHour": B.velvet_hour, "SM_Bld_Hotel": B.hotel, "SM_Bld_Cafe": B.cafe}[name]; calls = []
        def note(m, text, *a, **k):
            if text in words and m.name.startswith("SM_Bld"): calls.append((text, a, k)); return 0
            return 0
        B.letters = note; bpy.data.objects.remove(f()); B.letters = real
        for v, new in enumerate(sets):
            m = B.Mesh(name.replace("SM_Bld", "SM_Name") + f"_{v}")
            for text, a, k in calls:
                a = list(a); a[4] = TINTS.get(v, {}).get(a[4], a[4]); real(m, new[sets[0].index(text)], *a, **k)
            o = m.finish(); out[o.name] = o
    keep = set(THIN)
    for mod in (ground, props, vehicles, pawnshop):
        for o in mod.assets():
            if o.name.split(".")[0] in keep and o.type == "MESH": out[o.name.split(".")[0]] = o
    out.update(shut(out)); junctions(out)
    import nr_kit; o = nr_kit.elevated(); out[o.name] = o
    for o in plan.models(): out[o.name] = o
    import registry
    for n in registry.TURN & set(out): registry.outward(out[n].data)
    return out


DOORS = {"SM_Bld_Cafe": (-3.0, -1.8, .72, .90, .06, 2.41), "SM_Bld_Hotel": (-.935, .935, .40, .60, .55, 2.59)}   # where their doors hang. One can walk into one house of each kind; all the others are shut


def shut(src):
    """The doors that thin() takes out of these houses, as models of their own, with a card behind the glass: SM_Shut_Cafe and SM_Shut_Hotel stand wherever nobody can go in."""
    from kit import buildings as B
    out = {}
    for name, (x0, x1, y0, y1, z0, z1) in DOORS.items():
        dg = bpy.context.evaluated_depsgraph_get(); me = bpy.data.meshes.new_from_object(src[name].evaluated_get(dg), preserve_all_data_layers=True, depsgraph=dg); bm = bmesh.new(); bm.from_mesh(me)
        bmesh.ops.delete(bm, geom=[f for f in bm.faces if not all(x0 < v.co.x < x1 and y0 < v.co.y < y1 and z0 - .02 < v.co.z < z1 + .02 for v in f.verts)], context="FACES"); bm.to_mesh(me); bm.free(); q = bpy.data.objects.new("doors", me); bpy.context.scene.collection.objects.link(q)
        cafe = "Cafe" in name; x, y, z = (-2.4, .795, 1.52) if cafe else (.47, .505, 1.62); m = B.Mesh("card"); m.box(x - .21, x + .21, y, y + .008, z - .08, z + .08, "BldLinen"); B.letters(m, "CLOSED", x, y - .002, z - .035, .07, "PaintRed", w=.045, t=.011); m.tube([(x - .15, y + .004, z + .08), (x, y + .004, z + .2), (x + .15, y + .004, z + .08)], .003, "BldSash", 4); c = m.finish()
        bpy.ops.object.select_all(action="DESELECT"); [b.select_set(True) for b in (q, c)]; bpy.context.view_layer.objects.active = q; bpy.ops.object.join(); q.name = "SM_Shut_" + name[7:]; out[q.name] = q
    return out


def cut(o, M, planes):
    """A copy of a tile, moved by M and cut; planes: (point, direction that stays)."""
    from mathutils import Vector
    dg = bpy.context.evaluated_depsgraph_get(); me = bpy.data.meshes.new_from_object(o.evaluated_get(dg), preserve_all_data_layers=True, depsgraph=dg); bm = bmesh.new(); bm.from_mesh(me); bm.transform(M)
    for p, n in planes: bmesh.ops.bisect_plane(bm, geom=bm.verts[:] + bm.edges[:] + bm.faces[:], dist=1e-5, plane_co=Vector((*p, 0)), plane_no=Vector((*n, 0)), clear_inner=True, clear_outer=False)
    bm.to_mesh(me); bm.free(); q = bpy.data.objects.new("cut", me); bpy.context.scene.collection.objects.link(q); return q


def junctions(out):
    """Corners and side streets of the outer ring, cut from the crossing and the street so that every edge still meets."""
    from mathutils import Matrix
    X, S = out["SM_Intersection"], out["SM_Street_12m"]; I = Matrix.Identity(4); go = lambda x, y=0, a=0: Matrix.Rotation(math.radians(a), 4, "Z") @ Matrix.Translation((x, y, 0)); U, D, E, W = (0, 1), (0, -1), (1, 0), (-1, 0); o = (0, 0); e = 10.22
    T = [cut(X, I, [(o, D)]), cut(S, go(-4.22), [(o, U)]), cut(S, go(7.78), [(o, U), ((e, 0), W)])]
    L = [cut(X, I, [(o, D), (o, E)]), cut(S, go(4.22), [(o, U), (o, E)]), cut(S, go(-4.22), [(o, U), (o, W), (o, (1, 1))]), cut(S, go(-4.22, 0, 90), [(o, W), (o, D)]), cut(S, go(4.22, 0, 90), [(o, W), (o, U), (o, (-1, -1))])]
    for name, bits in (("SM_Junction_T", T), ("SM_Junction_L", L)):
        bpy.ops.object.select_all(action="DESELECT"); [b.select_set(True) for b in bits]; bpy.context.view_layer.objects.active = bits[0]; bpy.ops.object.join(); bits[0].name = name; out[name] = bits[0]


def plain(name):
    """Far version of a street or alley tile: the same section in a handful of faces."""
    from kit import ground as g
    m = g.G(name); q = lambda x0, x1, a, b, mat, u: m.quad([(x0, a[0], a[1]), (x1, a[0], a[1]), (x1, b[0], b[1]), (x0, b[0], b[1])], mat, uv=[(p[0] / u, p[1] / u) for p in ((x0, a[0]), (x1, a[0]), (x1, b[0]), (x0, b[0]))])
    if "Alley" in name: P = [(-2, 0, "GndCobble", 2), (-.25, -.08, "GndCobble", 2), (0, -.11, "GndCobble", 2), (.25, -.08, "GndCobble", 2), (2, 0, "", 2)]; h = 3
    else: r = [g.road_z(d) for d in (.02, 1.5, 6)]; P = [(-g.EDGE, g.TOP, "GndPaving", 3), (-6.22, g.KTOP, "GndKerb", 3), (-6.01, g.KTOP, "GndKerb", 3), (-6, r[0], "GndRoad", 4), (-4.5, r[1], "GndRoad", 4), (0, r[2], "GndRoad", 4), (4.5, r[1], "GndRoad", 4), (6, r[0], "GndKerb", 3), (6.01, g.KTOP, "GndKerb", 3), (6.22, g.KTOP, "GndPaving", 3), (g.EDGE, g.TOP, "", 3)]; h = 6
    for a, b in zip(P, P[1:]): q(-h, h, a, b, a[2], a[3])
    o = m.done(); return o


def parts(bm):
    """Loose parts by shared places. Returns a label for every face and the size of every part."""
    bm.faces.ensure_lookup_table(); bm.verts.index_update(); par = list(range(len(bm.verts)))
    def root(a):
        while par[a] != a: par[a] = par[par[a]]; a = par[a]
        return a
    for e in bm.edges: a, b = root(e.verts[0].index), root(e.verts[1].index); par[a] = b
    lo, hi = {}, {}
    for v in bm.verts:
        r = root(v.index); c = v.co
        if r in lo: l, h = lo[r], hi[r]; [l.__setitem__(k, min(l[k], c[k])) or h.__setitem__(k, max(h[k], c[k])) for k in range(3)]
        else: lo[r], hi[r] = list(c), list(c)
    size = {r: math.dist(lo[r], hi[r]) for r in lo}; return [root(f.verts[0].index) for f in bm.faces], size, lo, hi


def thin(o, name, want, least, lod):
    dg = bpy.context.evaluated_depsgraph_get(); me = bpy.data.meshes.new_from_object(o.evaluated_get(dg), preserve_all_data_layers=True, depsgraph=dg)
    mats = [m.name.split(".")[0][2:] for m in me.materials]; bm = bmesh.new(); bm.from_mesh(me); house = name.startswith("SM_Bld") and "atch" not in name and "Leaf" not in name; flat = name.startswith(("SM_Street_12m", "SM_Intersection", "SM_Alley_", "SM_Junction", "SM_Yards"))
    gone = [f for f in bm.faces if mats[f.material_index] in HIDDEN]; bmesh.ops.delete(bm, geom=gone, context="FACES")
    for h, (x0, x1, y0, y1, z0, z1) in DOORS.items():  # shut() has them
        if name == h: gone = [f for f in bm.faces if all(x0 < v.co.x < x1 and y0 < v.co.y < y1 and z0 - .02 < v.co.z < z1 + .02 for v in f.verts)]; bmesh.ops.delete(bm, geom=gone, context="FACES")
    if name == "SM_Bld_Pawnshop": # the real shop stands inside: keep the front, the walls and everything above
        gone = [f for f in bm.faces if (c := f.calc_center_median()).z < 4.12 and .115 < c.y < 11.8 and abs(c.x) < 4.47]; bmesh.ops.delete(bm, geom=gone, context="FACES")
        gone = [f for f in bm.faces if (c := f.calc_center_median()).z < 2.3 and c.y > 11.5 and 2.05 < c.x < 3.4]; bmesh.ops.delete(bm, geom=gone, context="FACES")
    if flat: gone = [f for f in bm.faces if f.calc_center_median().z < (-.4 if "Alley" not in name else -.3)]; bmesh.ops.delete(bm, geom=gone, context="FACES")
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=.0004 if not flat else .001)
    row = name[7:] in ("Tenement", "Hotel", "Cafe", "VelvetHour", "Pawnshop"); lab, size, lo, hi = parts(bm); hot = [MATS[m][4] > .3 for m in mats]; drop = []
    keep = bm.verts.layers.int.new("wall")
    for f, r in zip(bm.faces, lab):
        if house and size[r] > (2.2 if row and mats[f.material_index] not in THIN_IRON else 7):
            for v in f.verts: v[keep] = 1
        if house and lod == 2 and mats[f.material_index] in FAR and size[r] < 7: drop.append(f); continue
        s = size[r]; k = least[lod] * (.45 if hot[f.material_index] else 1)
        if house and lo[r][1] > .6 and hi[r][2] < 4.2 and hi[r][1] < 11: k = max(k, (.12, .7, 3)[lod])  # goods on shelves
        if house and lo[r][2] > 14 and not hot[f.material_index]: k = max(k, (.1, .5, 1.6)[lod])          # roofs are far away
        if s < k or house and SLIM[lod] and sorted(hi[r][q] - lo[r][q] for q in range(3))[1] < SLIM[lod] * (.2 if hot[f.material_index] else 1): drop.append(f)
    bmesh.ops.delete(bm, geom=drop, context="FACES")
    if not flat: bmesh.ops.dissolve_limit(bm, angle_limit=(.01, .05, .12)[lod], use_dissolve_boundaries=False, verts=bm.verts, edges=bm.edges, delimit={"MATERIAL"} if house else {"MATERIAL", "UV"})
    bmesh.ops.triangulate(bm, faces=bm.faces); n0 = len(bm.faces); panes = bpy.data.meshes.new("panes") if row and lod else None
    if panes:  # these are not thinned at all, and reach a hand behind the wall all round, because the curtains and frames that hid their edges are gone
        b2 = bm.copy(); bmesh.ops.delete(b2, geom=[f for f in b2.faces if mats[f.material_index] not in PANE], context="FACES"); lab2, _, lo2, hi2 = parts(b2); out = {}
        for f, r in zip(b2.faces, lab2):
            flat2 = [q for q in range(3) if hi2[r][q] - lo2[r][q] < .02]
            if len(flat2) == 1 and flat2[0] < 2 and lo2[r][2] > 4: k = 1 - flat2[0]; out.update({v: (k, -.2 if v.co[k] < (lo2[r][k] + hi2[r][k]) / 2 else .2, -.2 if v.co.z < (lo2[r][2] + hi2[r][2]) / 2 else .2) for v in f.verts})
        for v, (k, a, c) in out.items(): v.co[k] += a; v.co.z += c
        [panes.materials.append(m) for m in me.materials]; want = [w - len(b2.faces) for w in want]; b2.to_mesh(panes); b2.free(); bmesh.ops.delete(bm, geom=[f for f in bm.faces if mats[f.material_index] in PANE], context="FACES")
    bm.to_mesh(me); bm.free()
    q = bpy.data.objects.new("thin", me); bpy.context.scene.collection.objects.link(q)
    if n0 > want[lod]:
        if house and lod:  # walls stay whole, the small things give way
            w = np.empty(len(me.vertices), np.int32); me.attributes["wall"].data.foreach_get("value", w); g = q.vertex_groups.new(name="g"); g.add(np.nonzero(w == 0)[0].tolist(), 1, "ADD")
        if flat:  # the edges have to meet the next tile exactly
            g = q.vertex_groups.new(name="g"); X = max(abs(v.co.x) for v in me.vertices); Y = max(abs(v.co.y) for v in me.vertices); g.add([v.index for v in me.vertices if abs(v.co.x) < X - .01 and abs(v.co.y) < Y - .01], 1, "ADD")
        d = q.modifiers.new("d", "DECIMATE"); d.ratio = want[lod] / n0
        if flat or house and lod: d.vertex_group = "g"; d.vertex_group_factor = 4 if flat else 20
        bpy.context.view_layer.update(); m2 = bpy.data.meshes.new_from_object(q.evaluated_get(bpy.context.evaluated_depsgraph_get())); q.modifiers.clear(); q.data = m2; me = m2
    if panes: b2 = bmesh.new(); b2.from_mesh(me); b2.from_mesh(panes); b2.to_mesh(me); b2.free()
    return q, n0


def grab(q, name):
    """Plain arrays per corner: place, facing, texture, material, shade."""
    me = q.data; me.calc_loop_triangles(); nt = len(me.loop_triangles); L = np.empty(nt * 3, np.int64); me.loop_triangles.foreach_get("loops", L); mi = np.empty(nt, np.int64); me.loop_triangles.foreach_get("material_index", mi)
    vi = np.empty(len(me.loops), np.int64); me.loops.foreach_get("vertex_index", vi); P = np.empty(len(me.vertices) * 3, np.float32); me.vertices.foreach_get("co", P); P = P.reshape(-1, 3)[vi[L]]
    N = np.empty(len(me.loops) * 3, np.float32); me.corner_normals.foreach_get("vector", N); N = N.reshape(-1, 3)[L]; UV = np.zeros((len(L), 2), np.float32); mats = [m.name.split(".")[0][2:] for m in me.materials]
    if me.uv_layers: b = np.empty(len(me.loops) * 2, np.float32); me.uv_layers[0].data.foreach_get("uv", b); UV = b.reshape(-1, 2)[L]
    if name.startswith("SM_Bld"):  # box projection again, as the art does it, so thinning cannot smear a brick
        t = np.array([TILE.get(MATS[m][0], 1.0) for m in mats], np.float32)[np.repeat(mi, 3)][:, None]; T = P.reshape(-1, 3, 3); g = np.abs(np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0])).argmax(1).repeat(3)
        UV = np.where(g[:, None] == 0, P[:, [1, 2]], np.where(g[:, None] == 1, P[:, [0, 2]], P[:, [0, 1]])) / t
    T = UV.reshape(-1, 3, 2); UV = (T - np.floor(T.mean(1, keepdims=True))).reshape(-1, 2) if not name.startswith("SM_Bld") else UV
    A = np.ones(len(L), np.float32)   # soften() fills it in when everything is packed
    return dict(P=P, N=N, UV=UV, M=np.repeat(mi, 3).astype(np.int16), A=A, mats=np.array(mats))


def models(only):
    src = sources(); names = open(CACHE + "/names.json", "w"); json.dump(sorted(src), names); names.close(); say("art built", len(src))
    for name, o in sorted(src.items()):
        if only and not any(k in name for k in only) or name in ("SM_PuddleDecal", "SM_Street_Crossing"): continue
        want, least = THIN.get(name) or (BLD if name.startswith("SM_Bld") else ((2500, 1100, 420), (.0, .0, .0))); note = []
        for lod in range(3):
            q, n0 = (plain(name), 0) if lod == 2 and name == "SM_Street_12m" or lod and name == "SM_Alley_6m" else thin(o, name, want, least, lod)
            d = grab(q, name); np.savez_compressed(f"{CACHE}/{name}.{lod}.npz", **d); note.append((n0, len(d["P"]) // 3)); bpy.data.objects.remove(q)
        say(name, note)


# ---------------------------------------------------------------- pack
LAYERS = ["Brick", "Metal", "Plaster", "Wood", "Stone", "Planks", "Concrete", "Road", "Paving", "Cobble", "Asphalt", "RoadPaint"]   # the first four are the shop's own pictures
WINDOW = {"BldBlindLit", "BldRoom", "BldDrapeLit", "BldWallLit", "BldShadow", "BldPrism", "BldPrismDim", "BldBlock"}
STEP, HIGH, PAD = 1.0, 12, 14      # light grid: metres, layers, margin round the walkable ground
CELL = 8.0                        # visibility cells

# Light with shadows, and what can be seen from where. Plain boxes in, bytes out.
HELPER = r"""
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>
struct Box { float x, y, c, s, hx, hy, z0, z1; int kind; float R; }; struct Lamp { float x, y, z, r, g, b, p, soft; int ch; }; struct Thing { float x0, y0, x1, y1, z0, z1; };
static bool hit(const Box& q, const float* a, const float* b) {
	const float ax = a[0] - q.x, ay = a[1] - q.y, bx = b[0] - q.x, by = b[1] - q.y; const float o[3] = {ax * q.c + ay * q.s, ay * q.c - ax * q.s, a[2] - (q.z0 + q.z1) * .5f}, e[3] = {bx * q.c + by * q.s, by * q.c - bx * q.s, b[2] - (q.z0 + q.z1) * .5f}, h[3] = {q.hx, q.hy, (q.z1 - q.z0) * .5f}; float t0 = 0, t1 = 1;
	for (int k = 0; k < 3; ++k) { const float d = e[k] - o[k]; if (std::fabs(d) < 1e-7f) { if (std::fabs(o[k]) >= h[k]) return false; continue; } float u = (-h[k] - o[k]) / d, v = (h[k] - o[k]) / d; if (u > v) std::swap(u, v); t0 = std::max(t0, u); t1 = std::min(t1, v); if (t0 >= t1) return false; } return true; }
static uint32_t S = 1; static float rnd() { S ^= S << 13; S ^= S >> 17; S ^= S << 5; return float(S >> 8) / 16777216.f; }
int main(int, char** v) {
	FILE* f = fopen(v[1], "r"); int nb, nl, nt, W, D, H, CW, CD; float X0, Y0, st, cell, B0, B1, B2, B3; if (fscanf(f, "%d %d %d %f %f %f %d %d %d %f %d %d %f %f %f %f", &nb, &nl, &nt, &X0, &Y0, &st, &W, &D, &H, &cell, &CW, &CD, &B0, &B1, &B2, &B3) != 16) return 1;
	std::vector<Box> B(nb); std::vector<Lamp> L(nl); std::vector<Thing> T(nt); std::vector<float> z(H); for (float& q : z) if (fscanf(f, "%f", &q) != 1) return 1;
	for (Box& q : B) { float a; if (fscanf(f, "%f %f %f %f %f %f %f %d", &q.x, &q.y, &a, &q.hx, &q.hy, &q.z0, &q.z1, &q.kind) != 8) return 1; q.c = std::cos(a); q.s = std::sin(a); q.R = std::hypot(q.hx, q.hy); }
	for (Lamp& q : L) if (fscanf(f, "%f %f %f %f %f %f %f %f %d", &q.x, &q.y, &q.z, &q.r, &q.g, &q.b, &q.p, &q.soft, &q.ch) != 9) return 1; for (Thing& q : T) if (fscanf(f, "%f %f %f %f %f %f", &q.x0, &q.y0, &q.x1, &q.y1, &q.z0, &q.z1) != 6) return 1; fclose(f);
	const size_t N = size_t(W) * D * H; std::vector<float> E(N * 8, 0.f); std::vector<uint8_t> solid(N, 0); // four kinds of light, a direction, open sky
	const auto at = [&](int i, int j, int k) { return (size_t(k) * D + j) * W + i; };
	for (const Box& q : B) if (q.hx > .5f && q.hy > .5f) for (int k = 0; k < H; ++k) for (int j = 0; j < D; ++j) for (int i = 0; i < W; ++i) { const float x = X0 + i * st - q.x, y = Y0 + j * st - q.y; if (z[k] > q.z0 && z[k] < q.z1 && std::fabs(x * q.c + y * q.s) < q.hx && std::fabs(y * q.c - x * q.s) < q.hy) solid[at(i, j, k)] = 1; }
	for (const Lamp& l : L) {
		const float R = std::min(26.f, 7.f + 13.f * std::sqrt(l.p)); std::vector<Box> near; for (const Box& q : B) if (std::hypot(q.x - l.x, q.y - l.y) < R + q.R && !(q.kind == 2 && std::hypot(q.x - l.x, q.y - l.y) < .6f)) near.push_back(q);
		float o[6][3]; for (int k = 0; k < 6; ++k) { const float a = k * 2.4f, u = -1 + (k + .5f) / 3, w = std::sqrt(1 - u * u); o[k][0] = l.x + l.soft * w * std::cos(a); o[k][1] = l.y + l.soft * w * std::sin(a); o[k][2] = l.z + l.soft * .7f * u; }
		for (int k = 0; k < H; ++k) for (int j = std::max(0, int((l.y - R - Y0) / st)); j <= std::min(D - 1, int((l.y + R - Y0) / st) + 1); ++j) for (int i = std::max(0, int((l.x - R - X0) / st)); i <= std::min(W - 1, int((l.x + R - X0) / st) + 1); ++i) {
			const size_t n = at(i, j, k); if (solid[n]) continue; const float p[3] = {X0 + i * st, Y0 + j * st, z[k]}, dx = l.x - p[0], dy = l.y - p[1], dz = l.z - p[2], d2 = dx * dx + dy * dy + dz * dz; if (d2 > R * R) continue; int open = 0;
			for (auto& s : o) { bool b = false; for (const Box& q : near) if (hit(q, p, s)) { b = true; break; } open += !b; } if (!open) continue;
			const float w = 1 - d2 / (R * R), e = l.p * open / 6.f * w * w / (d2 + .8f), d = std::sqrt(d2) + 1e-3f; float* g = &E[n * 8]; if (l.ch == 0) g[0] += e; else if (l.ch == 1) { g[1] += e * l.r; g[2] += e * l.b; } else g[3] += e; g[4] += e * dx / d; g[5] += e * dy / d; g[6] += e * dz / d; } }
	for (int k = 0; k < H; ++k) for (int j = 0; j < D; j += 3) for (int i = 0; i < W; i += 3) { // open sky, coarser
		float sky = 0; const float p[3] = {X0 + std::min(i + 1, W - 1) * st, Y0 + std::min(j + 1, D - 1) * st, z[k] + .3f}; for (int r = 0; r < 20; ++r) { const float u = (r + .5f) / 20, a = r * 2.39996f, w = std::sqrt(1 - u * u), q[3] = {p[0] + 60 * w * std::cos(a), p[1] + 60 * w * std::sin(a), p[2] + 60 * u}; bool b = false; for (const Box& c : B) if (c.kind != 2 && c.z1 > 3 && hit(c, p, q)) { b = true; break; } sky += !b; }
		for (int y = j; y < std::min(D, j + 3); ++y) for (int x = i; x < std::min(W, i + 3); ++x) E[at(x, y, k) * 8 + 7] = sky / 20; }
	{ std::vector<float> A(E), C(N * 4); for (int c = 0; c < 4; ++c) { for (size_t n = 0; n < N; ++n) C[n * 4 + c] = E[n * 8 + c]; for (int ax = 0; ax < 2; ++ax) { std::vector<float> t(N); for (int k = 0; k < H; ++k) for (int j = 0; j < D; ++j) for (int i = 0; i < W; ++i) { float s = 0; int m = 0; for (int o = -5; o <= 5; ++o) { const int x = i + (ax ? 0 : o), y = j + (ax ? o : 0); if (x >= 0 && y >= 0 && x < W && y < D) { if (!solid[at(x, y, k)]) s += C[at(x, y, k) * 4 + c]; ++m; } } t[at(i, j, k)] = s / m; } for (size_t n = 0; n < N; ++n) C[n * 4 + c] = t[n]; } }
		for (int k = 0; k < H; ++k) for (int j = 0; j < D; ++j) for (int i = 0; i < W; ++i) { const size_t n = at(i, j, k); if (!solid[n]) for (int c = 0; c < 4; ++c) E[n * 8 + c] += C[n * 4 + c] * .30f; } } // light thrown back by walls and road
	for (int pass = 0; pass < 3; ++pass) { std::vector<uint8_t> was(solid); std::vector<float> A(E); for (int k = 0; k < H; ++k) for (int j = 0; j < D; ++j) for (int i = 0; i < W; ++i) { const size_t n = at(i, j, k); if (!was[n]) continue; float s[8] = {}; int m = 0; for (int y = -1; y <= 1; ++y) for (int x = -1; x <= 1; ++x) if (i + x >= 0 && j + y >= 0 && i + x < W && j + y < D && !was[at(i + x, j + y, k)]) { ++m; for (int c = 0; c < 8; ++c) s[c] += A[at(i + x, j + y, k) * 8 + c]; } if (m) { for (int c = 0; c < 8; ++c) E[n * 8 + c] = s[c] / m; solid[n] = 0; } } }
	std::vector<uint8_t> out(N * 8); for (size_t n = 0; n < N; ++n) { const float* g = &E[n * 8]; for (int c = 0; c < 4; ++c) out[n * 4 + c] = uint8_t(std::min(255.f, std::sqrt(g[c] / 1.2f) * 255.f + .5f)); const float m = g[0] + g[1] + g[2] + g[3] + 1e-5f; for (int c = 0; c < 3; ++c) out[N * 4 + n * 4 + c] = uint8_t(std::clamp(g[4 + c] / m * 127.f + 128.f, 0.f, 255.f)); out[N * 4 + n * 4 + 3] = uint8_t(g[7] * 255.f); }
	f = fopen(v[2], "wb"); fwrite(out.data(), 1, out.size(), f); fclose(f);
	std::vector<Box> wall; for (const Box& q : B) if (q.kind == 0 && q.z1 > 3 && q.z0 < 1 && q.hx > 1 && q.hy > 1 && q.hx < 40 && q.hy < 40) { Box w = q; w.hx -= .2f; w.hy -= .2f; wall.push_back(w); }   // a hand narrower than drawn, so a look along the edge counts
	// What is behind the houses. Round every eye goes a ring of directions; each knows how high the houses stand up to any distance, and a thing is seen where its top rises over what stands before it.
	const int NT = nt, stride = (NT + 7) / 8, DIR = 2880; const float PI = 3.14159265f, U = DIR / (2 * PI); std::vector<uint8_t> vis(size_t(CW) * CD * stride, 0); const auto in = [&](float x, float y, float g) { if (std::fabs(x) < 4.4f && y > -.2f && y < 11.4f) return false; for (const Box& q : wall) { const float a = x - q.x, b = y - q.y; if (std::fabs(a * q.c + b * q.s) < q.hx + g && std::fabs(b * q.c - a * q.s) < q.hy + g) return true; } return false; };
	std::vector<Box> as(NT); for (int t = 0; t < NT; ++t) { const Thing& q = T[t]; as[t] = {(q.x0 + q.x1) * .5f, (q.y0 + q.y1) * .5f, 1, 0, (q.x1 - q.x0) * .5f, (q.y1 - q.y0) * .5f, q.z0, q.z1, 0, std::hypot(q.x1 - q.x0, q.y1 - q.y0) * .5f}; }
	std::vector<int> of(NT, -1); for (int t = 0; t < NT; ++t) for (int w = 0; w < int(wall.size()); ++w) { const Box& q = wall[w]; const float a = as[t].x - q.x, b = as[t].y - q.y; if (std::fabs(a * q.c + b * q.s) < q.hx && std::fabs(b * q.c - a * q.s) < q.hy) of[t] = w; } // a house hides neither itself nor its door, for the walls of the plan have no openings
	std::vector<float> dx(DIR), dy(DIR); for (int k = 0; k < DIR; ++k) { dx[k] = std::cos(k / U); dy[k] = std::sin(k / U); }
	struct Rise { float t, a, b; int w; }; std::vector<std::vector<Rise>> ring(DIR);
	const auto fan = [&](const Box& q, float x, float y, auto f) { // every direction that meets a box, with the distance to it
		const float X = q.x - x, Y = q.y - y, d = std::hypot(X, Y), half = d <= q.R ? PI : std::asin(q.R / d), m = std::atan2(Y, X), ox = -(X * q.c + Y * q.s), oy = -(Y * q.c - X * q.s); int k0 = int(std::floor((m - half) * U)), k1 = int(std::ceil((m + half) * U)); if (k1 - k0 >= DIR) { k0 = 0; k1 = DIR - 1; }
		for (int k = k0; k <= k1; ++k) { const int i = ((k % DIR) + DIR) % DIR; const float ex = dx[i] * q.c + dy[i] * q.s, ey = dy[i] * q.c - dx[i] * q.s, ix = 1 / (std::fabs(ex) < 1e-7f ? 1e-7f : ex), iy = 1 / (std::fabs(ey) < 1e-7f ? 1e-7f : ey); float a = (-q.hx - ox) * ix, b = (q.hx - ox) * ix, c = (-q.hy - oy) * iy, e = (q.hy - oy) * iy; if (a > b) std::swap(a, b); if (c > e) std::swap(c, e); a = std::max(a, c); b = std::min(b, e); if (b > std::max(a, 0.f) && f(i, std::max(a, .05f))) return true; } return false; };
	const float LO = 1.f, HI = 5.6f; // heights of an eye; what holds at both holds between them
	for (int cy = 0; cy < CD; ++cy) for (int cx = 0; cx < CW; ++cx) { uint8_t* bits = &vis[(size_t(cy) * CW + cx) * stride]; const float X = B0 + cx * cell, Y = B1 + cy * cell; const auto put = [&](int t) { bits[t / 8] |= uint8_t(1 << (t % 8)); }; bool any = false;
		for (int j = 0; j < 13; ++j) for (int i = 0; i < 13; ++i) { const float x = X + (i / 12.f) * (cell + .6f) - .3f, y = Y + (j / 12.f) * (cell + .6f) - .3f; if (x > B2 + 1 || y > B3 + 1 || in(x, y, .02f)) continue; any = true; for (auto& r : ring) r.clear();
			for (int w = 0; w < int(wall.size()); ++w) fan(wall[w], x, y, [&](int k, float t) { if (t > .05f) ring[k].push_back({t, (wall[w].z1 - LO) / t, (wall[w].z1 - HI) / t, w}); return false; });   // from inside the shop its walls hide nothing: it has windows
			for (int t = 0; t < NT; ++t) if (!(bits[t / 8] >> (t % 8) & 1)) { const Box& q = as[t]; if (fan(q, x, y, [&](int k, float d) { float a = -1e9f, b = -1e9f; for (const Rise& r : ring[k]) if (r.t < d - .3f && r.w != of[t]) { a = std::max(a, r.a); b = std::max(b, r.b); } return (q.z1 - LO) / d > a || (q.z1 - HI) / d > b; })) put(t); } }
		for (int t = 0; t < NT && any; ++t) { const Thing& q = T[t]; if (std::max(q.x1 - q.x0, q.y1 - q.y0) > 40 || (q.x0 < X + cell && q.x1 > X && q.y0 < Y + cell && q.y1 > Y)) put(t); } } // the ground under the whole town, and what stands in this cell
	f = fopen(v[3], "wb"); fwrite(vis.data(), 1, vis.size(), f); fclose(f); return 0; }
"""


def pictures():
    """New pictures for the browser: colour, and bumps with roughness in the blue channel. The shop's four sets are used as they are."""
    import subprocess
    T = ART + "/textures/T_"
    for n in LAYERS:
        c, b = f"{OUT}/district_{n}_C.jpg", f"{OUT}/district_{n}_B.jpg"; size = "1024x1024" if n in ("Road", "Paving", "Stone") else "768x768"
        if n not in LAYERS[:4] and not os.path.exists(c): subprocess.run(["convert", f"{T}{n}_C.png", "-resize", size, "-quality", "80", c], check=True)
        if n not in LAYERS[:4] and not os.path.exists(b): subprocess.run(["convert", f"{T}{n}_N.png", f"{T}{n}_R.png", "-resize", size, "(", "-clone", "0", "-channel", "R", "-separate", ")", "(", "-clone", "0", "-channel", "G", "-separate", ")", "(", "-clone", "1", "-channel", "R", "-separate", ")", "-delete", "0,1", "-combine", "-sampling-factor", "4:4:4", "-quality", "76", b], check=True)


def group(m, glow):
    if m in WINDOW: return 1                                              # rooms: some are dark
    if m.startswith(("Neon", "PR_Neon")) or m == "BldTube": return 2
    if m in ("PR_Globe",): return 3                                       # street lamps
    if m in ("PR_NSRed", "PR_NSGreen", "PR_EWRed", "PR_EWGreen"): return {"PR_NSRed": 4, "PR_NSGreen": 5, "PR_EWRed": 6, "PR_EWGreen": 7}[m]
    if m in ("VhBeam", "VhTail", "VhPark", "VhLens"): return 8
    if m == "VhBeacon": return 9
    if m in ("VhBlack", "VhMaroon"): return 10                            # car paint
    return 0


def rooms(P, M, mats):
    """A number for every lit window, so a whole window goes dark at once."""
    ids = np.zeros(len(P), np.uint8); hot = np.isin(M, [i for i, m in enumerate(mats) if m in WINDOW]).reshape(-1, 3)[:, 0]; T = P.reshape(-1, 3, 3)[hot]
    if not len(T): return ids
    a = np.concatenate([T[:, :, [0, 2]].min(1) - .12, T[:, :, [0, 2]].max(1) + .12], 1); side = (T[:, :, 1].mean(1) > 9).astype(int); lab = np.arange(len(T))
    for _ in range(12):
        new = lab.copy()
        for i in range(len(T)): o = (a[:, 0] < a[i, 2]) & (a[:, 2] > a[i, 0]) & (a[:, 1] < a[i, 3]) & (a[:, 3] > a[i, 1]) & (side == side[i]); new[i] = lab[o].min()
        if (new == lab).all(): break
        lab = new
    u = np.unique(lab, return_inverse=True)[1] % 250 + 1; full = np.zeros(len(hot), np.uint8); full[hot] = u; return np.repeat(full, 3)


SOFT = r"""
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <unordered_map>
#include <vector>
using namespace std; struct V { float x, y, z; }; static V operator+(V a, V b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; } static V operator-(V a, V b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; } static V operator*(V a, float k) { return {a.x * k, a.y * k, a.z * k}; } static float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; } static V cross(V a, V b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; } static float len(V a) { return sqrt(dot(a, a)); }
struct Tri { V a, u, v; }; struct Node { float lo[3], hi[3]; int l, r, n; }; static vector<Tri> T; static vector<int> O; static vector<Node> B; static vector<V> C;
static int build(int a, int b) { const int k = int(B.size()); B.push_back({}); Node N; for (int i = 0; i < 3; ++i) N.lo[i] = 1e9f, N.hi[i] = -1e9f; float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f}; for (int i = a; i < b; ++i) { const Tri& t = T[O[i]]; const V p[3] = {t.a, t.a + t.u, t.a + t.v}; for (const V& q : p) { const float* f = &q.x; for (int j = 0; j < 3; ++j) N.lo[j] = min(N.lo[j], f[j] - 1e-4f), N.hi[j] = max(N.hi[j], f[j] + 1e-4f); } const float* f = &C[O[i]].x; for (int j = 0; j < 3; ++j) lo[j] = min(lo[j], f[j]), hi[j] = max(hi[j], f[j]); }
	if (b - a <= 4) { N.l = a; N.r = 0; N.n = b - a; } else { int x = 0; for (int j = 1; j < 3; ++j) if (hi[j] - lo[j] > hi[x] - lo[x]) x = j; const int m = (a + b) / 2; nth_element(O.begin() + a, O.begin() + m, O.begin() + b, [&](int p, int q) { return (&C[p].x)[x] < (&C[q].x)[x]; }); N.n = 0; N.l = build(a, m); N.r = build(m, b); } B[k] = N; return k; }
static bool hit(V o, V d, float far) { const float I[3] = {1 / (fabs(d.x) < 1e-7f ? 1e-7f : d.x), 1 / (fabs(d.y) < 1e-7f ? 1e-7f : d.y), 1 / (fabs(d.z) < 1e-7f ? 1e-7f : d.z)}, P[3] = {o.x, o.y, o.z}; int S[64], n = 0; S[n++] = 0; while (n) { const Node& N = B[S[--n]]; float t0 = 0, t1 = far; for (int j = 0; j < 3; ++j) { float a = (N.lo[j] - P[j]) * I[j], b = (N.hi[j] - P[j]) * I[j]; if (a > b) swap(a, b); t0 = max(t0, a); t1 = min(t1, b); } if (t0 > t1) continue; if (!N.n) { S[n++] = N.l; S[n++] = N.r; continue; }
	for (int i = N.l; i < N.l + N.n; ++i) { const Tri& t = T[O[i]]; const V p = cross(d, t.v); const float e = dot(t.u, p); if (fabs(e) < 1e-12f) continue; const V s = o - t.a; const float u = dot(s, p) / e; if (u < 0 || u > 1) continue; const V q = cross(s, t.u); const float v = dot(d, q) / e; if (v < 0 || u + v > 1) continue; const float w = dot(t.v, q) / e; if (w > 1e-4f && w < far) return true; } } return false; }
static float open_(V p, V n, float far, uint32_t s) { const V a = fabs(n.z) < .9f ? V{0, 0, 1} : V{1, 0, 0}; V u = cross(a, n); u = u * (1 / len(u)); const V v = cross(n, u); int k = 0; const int R = 40; const float turn = float(s % 628) * .01f; for (int i = 0; i < R; ++i) { const float z = (i + .5f) / R, r = sqrt(z), h = sqrt(1 - z), w = i * 2.399963f + turn; k += !hit(p, u * (r * cos(w)) + v * (r * sin(w)) + n * h, far); } return float(k) / R; }
int main(int, char** A) { FILE* f = fopen(A[1], "rb"); int nm, nv, ni; if (fread(&nm, 4, 1, f) != 1 || fread(&nv, 4, 1, f) != 1 || fread(&ni, 4, 1, f) != 1) return 1; struct L { float s, far; int v0, nv, i0, ni; }; vector<L> M(nm); vector<uint8_t> D(size_t(nv) * 16); vector<uint16_t> I(ni); if (fread(M.data(), sizeof(L), nm, f) != size_t(nm) || fread(D.data(), 1, D.size(), f) != D.size() || fread(I.data(), 2, ni, f) != size_t(ni)) return 1; fclose(f);
	for (const L& m : M) { T.clear(); O.clear(); B.clear(); C.clear(); const auto at = [&](int i) { const int16_t* p = reinterpret_cast<const int16_t*>(&D[size_t(m.v0 + i) * 16]); return V{p[0] * m.s / 32767, p[1] * m.s / 32767, p[2] * m.s / 32767}; }; const auto facing = [&](int i) { const int8_t* n = reinterpret_cast<const int8_t*>(&D[size_t(m.v0 + i) * 16 + 8]); V v{float(n[0]), float(n[1]), float(n[2])}; const float l = len(v); return l > 1 ? v * (1 / l) : V{0, 0, 1}; };
		for (int t = 0; t < m.ni; t += 3) { const V a = at(I[m.i0 + t]), b = at(I[m.i0 + t + 1]), c = at(I[m.i0 + t + 2]); T.push_back({a, b - a, c - a}); C.push_back((a + b + c) * (1 / 3.f)); O.push_back(t / 3); } if (T.empty()) continue; build(0, int(T.size()));
		struct Sum { float a = 0, w = 0; }; unordered_map<uint64_t, Sum> S; const auto key = [&](int i) { const V n = facing(i); const uint16_t* p = reinterpret_cast<const uint16_t*>(&D[size_t(m.v0 + i) * 16]); uint64_t k = uint64_t(p[0]) << 32 | uint64_t(p[1]) << 16 | p[2]; return k ^ uint64_t(int(round(n.x * 3)) + 4) << 48 ^ uint64_t(int(round(n.y * 3)) + 4) << 53 ^ uint64_t(int(round(n.z * 3)) + 4) << 58; };
		for (int t = 0; t < m.ni; t += 3) for (int k = 0; k < 3; ++k) { const int i = I[m.i0 + t + k]; const V p = at(i), n = facing(i), g = C[t / 3] - p; const float d = len(g); V face = cross(T[t / 3].u, T[t / 3].v); const float l = len(face); if (l < 1e-9f) continue; face = face * (1 / l); if (dot(face, n) < 0) face = face * -1.f; float a = 0; for (const float in : {.03f, .10f, .30f, .8f}) { const float q = min(in, d * (in < .05f ? .3f : .55f)); a = open_(p + g * (q / max(d, 1e-6f)) + face * .003f, n, m.far, uint32_t(i * 7 + k)); if (a > .06f || q < in) break; } Sum& s = S[key(i)]; const float w = a > .06f ? 1.f : .02f; s.a += a * w; s.w += w; }
		for (int i = 0; i < m.nv; ++i) { const auto s = S.find(key(i)); if (s != S.end() && s->second.w > 0) D[size_t(m.v0 + i) * 16 + 7] = uint8_t(min(255.f, 255 * s->second.a / s->second.w + .5f)); } }
	f = fopen(A[2], "wb"); fwrite(D.data(), 1, D.size(), f); fclose(f); return 0; }
"""


def soften(raw, verts, models):
    """Soft contact shadow for the packed shapes, asked a little inside every corner: at the corners themselves lie joints and trims."""
    import struct, subprocess, tempfile
    L = [(m["s"], 1.0 if n.startswith(("SM_Sedan", "SM_Taxi", "SM_Police", "SM_Delivery")) else 2.2, *l) for n, m in models.items() if not n.startswith("SM_Name") for l in sorted({tuple(l) for l in m["l"]})]; t = tempfile.mkdtemp() + "/"
    open(t + "s.cpp", "w").write(SOFT); subprocess.run(["g++", "-std=c++17", "-O3", "-march=native", "-o", t + "s", t + "s.cpp"], check=True)
    open(t + "in", "wb").write(struct.pack("3i", len(L), verts, (len(raw) - verts * 16) // 2) + b"".join(struct.pack("2f4i", *l) for l in L) + bytes(raw)); subprocess.run(["nice", "-n", "10", t + "s", t + "in", t + "out"], check=True); return open(t + "out", "rb").read() + bytes(raw[verts * 16:])


def apart(raw, verts, models, want=(.004, .010, .025), but=("SM_Street_", "SM_Inter", "SM_Junction", "SM_Alley_", "SM_Yards", "SM_Sedan", "SM_Taxi", "SM_Police", "SM_Delivery")):
    b = np.frombuffer(bytes(raw), np.uint8).copy(); V = b[:verts * 16].reshape(-1, 16); pos = V[:, :6].copy().view("<i2").reshape(-1, 3).astype(np.int32); I = b[verts * 16:].view("<u2"); moved = 0
    side = lambda a, c, p: (c[0] - a[0]) * (p[1] - a[1]) - (c[1] - a[1]) * (p[0] - a[0])
    def over(A, B):   # area two triangles share
        P = [tuple(p) for p in A]; s = np.sign(side(B[0], B[1], B[2]))
        for i in range(3):
            Q = []
            for p, q in zip(P, P[1:] + P[:1]):
                u, v = s * side(B[i], B[(i + 1) % 3], p), s * side(B[i], B[(i + 1) % 3], q)
                if u >= 0: Q.append(p)
                if u * v < 0: Q.append((p[0] + (q[0] - p[0]) * u / (u - v), p[1] + (q[1] - p[1]) * u / (u - v)))
            P = Q
            if len(P) < 3: return 0
        return abs(sum(p[0] * q[1] - q[0] * p[1] for p, q in zip(P, P[1:] + P[:1]))) / 2
    done = set()
    for name, m in models.items():
        if name.startswith(but): continue
        S = m["s"]
        for lod, (v0, nv, i0, ni) in enumerate(m["l"]):
            if v0 in done: continue
            done.add(v0); T = I[i0:i0 + ni].astype(np.int64).reshape(-1, 3); mat = V[v0 + T[:, 0], 6]; gap = want[lod]
            for turn in range(4):
                p = pos[v0:v0 + nv] / 32767 * S; q = p[T]; n = np.cross(q[:, 1] - q[:, 0], q[:, 2] - q[:, 0]); a = np.linalg.norm(n, axis=1) + 1e-12; n = n / a[:, None]; lift = {}
                for ax in range(3):
                    o = [k for k in range(3) if k != ax]
                    for sg in (-1, 1):
                        f = np.where((n[:, ax] * sg > .999) & (a > 1e-4))[0]
                        if not len(f): continue
                        up = {}   # sheets: triangles of one paint that hang together
                        def root(k):
                            while up.setdefault(k, k) != k: k = up[k] = up[up[k]]
                            return k
                        for t in f:
                            r = root(T[t, 0]); up[root(T[t, 1])] = r; up[root(T[t, 2])] = r
                        sheet = np.array([root(T[t, 0]) for t in f]); size = np.bincount(sheet, a[f]); d = q[f][:, :, ax].mean(1) * sg; s = np.argsort(d); f, d, sheet = f[s], d[s], sheet[s]; lo, hi = q[f][:, :, o].min(1), q[f][:, :, o].max(1); end = np.searchsorted(d, d + gap - S / 32767 * .6)
                        for x in range(len(f)):
                            y = np.arange(x + 1, end[x])
                            if len(y): y = y[(mat[f[y]] != mat[f[x]]) & np.all(lo[y] < hi[x] - .002, 1) & np.all(hi[y] > lo[x] + .002, 1)]
                            for z in y:
                                A, B, g = sheet[x], sheet[z], d[z] - d[x]
                                if A == B or over(q[f[x]][:, o], q[f[z]][:, o]) < 1e-4: continue
                                if g < S / 32767 * .6 and size[B] > size[A]: B, g = A, -g   # level: the smaller sheet goes in front
                                k = (B, ax, sg); lift[k] = max(lift.get(k, 0), gap - g)
                        for (B, x2, g2), h in list(lift.items()):
                            if (x2, g2) != (ax, sg): continue
                            c = np.unique(T[f[sheet == B]]); own = np.ones(nv, bool); rest = np.ones(len(T), bool); rest[f[sheet == B]] = False; own[np.unique(T[rest])] = False; c = c[own[c]]; pos[v0 + c, ax] += int(round(sg * h / S * 32767)); moved += len(c)
                if not lift: break
    V[:, :6] = np.clip(pos, -32767, 32767).astype("<i2").view(np.uint8).reshape(-1, 6); return b.tobytes(), moved


def pack():
    import gzip
    import subprocess
    from kit import buildings, ground, props, vehicles, pawnshop  # noqa: F401  their paints
    import district as plan
    plan.furnish() if not plan.P["tiles"] else None; Q = plan.P; pal, models_, V, I = [], {}, [], []; nv = ni = 0; pictures(); names = sorted({f[:-6] for f in os.listdir(CACHE) if f.endswith(".0.npz")} & set(json.load(open(CACHE + "/names.json"))))
    inst = []; put = lambda n, x, y, z=0, yaw=0, sx=1, sy=1, seed=None, state=0, **k: inst.append({"n": n, "x": x, "y": y, "z": z, "yaw": yaw, "sx": sx, "sy": sy, "seed": seed if seed is not None else (len(inst) * .6180339) % 1, "state": state, **k})
    for b in Q["buildings"]:
        n = "SM_Bld_" + ("Hideout" if b.get("id") == "hideout" else b["kind"]); sd = (b["x"] * .137 + b["y"] * .311 + b["v"] * .27) % 1; sy = .958 if b["kind"] == "Pawnshop" else 1; put(n, b["x"], b["y"], 0, b["yaw"], 1, sy, sd)
        if b["kind"] in ("Cafe", "Hotel", "VelvetHour"): put(f"SM_Name_{b['kind']}_{b['v'] % 3}", b["x"], b["y"], 0, b["yaw"], 1, 1, sd)
        if b["kind"] in ("Cafe", "Hotel") and not b.get("room"): put("SM_Shut_" + b["kind"], b["x"], b["y"], 0, b["yaw"], 1, 1, sd)
    hide = next(b for b in Q["buildings"] if b.get("id") == "hideout"); [put(n, hide["x"], hide["y"], 0, hide["yaw"]) for n in plan.home.build()["models"]]
    put("SM_Yards", 0, 0)
    for t in Q["tiles"]: put(t["n"], t["x"], t["y"], 0 if "Alley" in t["n"] else -.165, t["yaw"], t["sx"])
    first = len(inst)
    for i, c in enumerate(Q["cars"]): put(c["n"], c["x"], c["y"], -.13 if plan_road(Q, c["x"], c["y"]) else 0, c["yaw"], state=1 if i in (0, 6, 13) else 0)
    for p in Q["props"]:
        z = p.get("z", 0); j = p.get("j"); put(p["n"], p["x"], p["y"], z, p["yaw"], p.get("sx", 1), state=(j % 4) + (4 if abs(p["yaw"]) == 90 else 0) if j is not None else 0)
    used = {q["n"] for q in inst} | {"SM_TrainCar", "SM_PoliceCar", "SM_DeliveryTruck", "SM_Taxi", "SM_Sedan", "SM_Sedan_Maroon", "SM_Barricade"}; missing = used - set(names); assert not missing, missing
    for n in sorted(used):
        lods, box = [], None
        for lod in range(3):
            d = np.load(f"{CACHE}/{n}.{lod}.npz"); P, N, UV, M, A = (d[k] for k in ("P", "N", "UV", "M", "A")); mats = [str(m) for m in d["mats"]]
            if lod == 0: box = P.min(0), P.max(0); S = float(np.abs(P).max()) * 1.0001
            if not len(P): lods.append(lods[-1]); continue
            for m in mats:
                if m not in pal: pal.append(m)
            v = np.zeros(len(P), np.dtype([("p", "<i2", 3), ("m", "u1"), ("a", "u1"), ("n", "i1", 3), ("w", "u1"), ("t", "<i2", 2)])); v["p"] = np.round(np.clip(P / S, -1, 1) * 32767); v["m"] = np.array([pal.index(m) for m in mats], np.uint8)[M]; v["a"] = np.round(np.clip(A, 0, 1) * 255); v["n"] = np.round(np.clip(N, -1, 1) * 127); v["t"] = np.round(np.clip(UV * 1000, -32767, 32767)); v["w"] = rooms(P, M, mats) if n.startswith("SM_Bld") else 0
            raw = v.view(np.uint64).reshape(-1, 2); _, a, b = np.unique(raw, axis=0, return_index=True, return_inverse=True); order = np.argsort(a); rank = np.empty(len(a), np.int64); rank[order] = np.arange(len(a)); ix = rank[b.reshape(-1)].reshape(-1, 3); u = v[a[order]]
            ix = ix[(ix[:, 0] != ix[:, 1]) & (ix[:, 1] != ix[:, 2]) & (ix[:, 0] != ix[:, 2])]; assert len(u) < 65536, n; lods.append([nv, len(u), ni, ix.size]); V.append(u.tobytes()); I.append(ix.astype(np.uint16).tobytes()); nv += len(u); ni += ix.size
        c = (box[0] + box[1]) / 2; models_[n] = {"s": round(S, 5), "c": [round(float(q), 3) for q in c], "r": round(float(np.linalg.norm(box[1] - box[0]) / 2), 3), "l": lods, "box": [round(float(q), 2) for q in (*box[0], *box[1])]}
    if len(pal) > 255: raise SystemExit("too many paints")
    # light and visibility
    B0, B1, B2, B3 = Q["bounds"]; x0, y0 = B0 - PAD, B1 - PAD; W, D = int((B2 - B0 + 2 * PAD) / STEP) + 1, int((B3 - B1 + 2 * PAD) / STEP) + 1; k = 2.85; z = [2 * (2 ** (i / k) - 1) for i in range(HIGH)]; CW, CD = math.ceil((B2 - B0) / CELL), math.ceil((B3 - B1) / CELL)
    boxes = [[b[0], b[1], math.radians(b[2]), b[3], b[4], b[5], b[6], b[7]] for b in Q["boxes"] if b[5] < 25 and not (b[8] and b[7] != 0)]; r = Q["rail"]; boxes += [[r["x"], y, 0, 4.9, 6, 6.3, 7.3, 1] for y in np.arange(B1 - 20, B3 + 20, 12)]
    boxes += [[b["x"] - plan.rot(0, -6, b["yaw"])[0], b["y"] - plan.rot(0, -6, b["yaw"])[1], math.radians(b["yaw"]), plan.WIDTH[b["kind"]] / 2, 6, 0, plan.TOPS[b["kind"]], 0] for b in Q["buildings"] if b.get("outer")]; boxes += [[*plan.at(b, *plan.TOWER[b["id"]][:2]), math.radians(b["yaw"]), 3.4, 3.4, 0, plan.TOWER[b["id"]][2] - 8, 0] for b in Q["buildings"] if b.get("id") in ("bank", "ferry")]
    boxes += [[0, 5.45, 0, 4.4, 5.75, 0, 15.7, 0]]; boxes += [[c["x"], c["y"], math.radians(c["yaw"]), 2.4, .85, .25, 1.35, 1] for c in Q["cars"]]
    low = {plan.TOPS["Hotel"]: 19.1, plan.TOPS["Garage"]: 5.5}; boxes = [b[:6] + [low.get(b[6], b[6]), b[7]] for b in boxes]   # what stands on these two roofs is narrow, one sees past it
    chan = {"lamp": 0, "neon": 1, "sign": 3, "door": 3, "room": 3}; L = Q["lights"]; lines = [f"{len(boxes)} {len(L)} {len(inst)} {x0} {y0} {STEP} {W} {D} {HIGH} {CELL} {CW} {CD} {B0} {B1} {B2} {B3}", " ".join(map(str, z))] + [" ".join(map(str, b)) for b in boxes]
    lines += [f"{l['at'][0]} {l['at'][1]} {l['at'][2]} {l['c'][0]} {l['c'][1]} {l['c'][2]} {l['p']} {l['r']} {chan[l['k']]}" for l in L]
    for q in inst:
        m = models_[q["n"]]; b = m["box"]; p = [plan.rot(x * q["sx"], y * q["sy"], q["yaw"]) for x in (b[0], b[3]) for y in (b[1], b[4])]; lines.append(f"{q['x'] + min(a[0] for a in p)} {q['y'] + min(a[1] for a in p)} {q['x'] + max(a[0] for a in p)} {q['y'] + max(a[1] for a in p)} {q['z'] + b[2]} {q['z'] + b[5]}")
    t = CACHE + "/"; open(t + "in.txt", "w").write("\n".join(lines)); open(t + "h.cpp", "w").write(HELPER); subprocess.run(["g++", "-O3", "-march=native", "-o", t + "h", t + "h.cpp"], check=True); subprocess.run(["nice", "-n", "10", t + "h", t + "in.txt", t + "light.bin", t + "vis.bin"], check=True); say("light and sight", W, D, HIGH)
    n = list(models_); bld = {b["id"]: b for b in Q["buildings"] if "id" in b}; area = lambda b, X0, Y0, X1, Y1: (lambda p, q: [round(v, 2) for v in (min(p[0], q[0]), min(p[1], q[1]), max(p[0], q[0]), max(p[1], q[1]))])(plan.at(b, X0, Y0), plan.at(b, X1, Y1))
    dry = [[r["x"] - 4.9, B1 - 30, r["x"] + 4.9, B3 + 30], area(bld["hideout"], -6.9, .1, 6.9, 11.95), area(bld["cafe"], -4.8, -1.1, 4.8, 4), area(bld["hotel"], -5.8, -1.3, 5.8, 4.7), [9, -1.9, 17.5, 1.6], [19.7, -18.6, 23.5, -16.2]]
    glow = [[l["at"], l["c"], l["p"], {"lamp": 0, "neon": 1}.get(l["k"], 2)] for l in L]
    flat = lambda q: [n.index(q["n"]), round(q["x"], 3), round(q["y"], 3), round(q["z"], 3), q["yaw"], q["sx"], q["sy"], round(q["seed"], 3), q["state"]]
    files = {"district_shapes.bin": soften(apart(b"".join(V) + b"".join(I), nv, models_)[0], nv, models_), "district_light.bin": open(t + "light.bin", "rb").read() + open(t + "vis.bin", "rb").read()}; size = {}
    for f, b in files.items(): g = gzip.compress(b, 9, mtime=0); open(f"{OUT}/{f}", "wb").write(g); size[f] = len(g)
    J = {"v": 2, "verts": nv, "size": size, "models": models_, "pal": [[*(round(float(v), 4) for v in MATS[m][1]), MATS[m][2], MATS[m][3], round(min(MATS[m][4], 14), 3), LAYERS.index(MATS[m][0]) if MATS[m][0] else -1, group(m, MATS[m][4]) + (100 if m.startswith("Gnd") and m not in ("GndConcreteDark",) or m == "SM_Yards" else 0)] for m in pal],
         "inst": [flat(q) for q in inst], "cars": [first, len(Q["cars"])], "grid": {"x": x0, "y": y0, "step": STEP, "w": W, "d": D, "h": HIGH, "k": k}, "seen": {"x": B0, "y": B1, "cell": CELL, "w": CW, "d": CD}, "layers": LAYERS, "glow": glow, "dry": dry, "rail": r, "places": Q["places"], "landmarks": Q["landmarks"], "streets": Q["streets"], "junctions": Q["junctions"], "teach": Q["teach"]}
    json.dump(J, open(OUT + "/district.json", "w"), separators=(",", ":")); say("packed", len(inst), "things,", len(n), "models,", nv, "corners,", ni // 3, "triangles,", len(pal), "paints", {**size, "json": os.path.getsize(OUT + "/district.json")})


def plan_road(Q, x, y): return any(r["x0"] < x < r["x1"] and r["y0"] < y < r["y1"] for r in Q["roads"])


if __name__ == "__main__":
    bpy.ops.wm.read_factory_settings(use_empty=True); a = [v for v in sys.argv[1:] if not v.isdigit()]
    if a and a[0] == "models": models(a[1:])
    if a and a[0] == "pack": pack()
