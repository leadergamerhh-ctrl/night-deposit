"""Everything the player sees of himself, for Unreal:  Art/bl unreal/hands/make_hands.py [clips | pictures | name ...]
Reads what Web/export_arsenal.py and Web/export_gear.py made from the art (Web/data/arsenal.glb and gear.bin), so Unreal shows the same corners as the browser.
Writes here: SM_H_* parts of the guns and tools in the first-person view, SK_Arms, SM_Gun_* for other people, SM_Mask_*, SM_T_* things that lie about, SM_FX_*, T_*, manifest.json.
The four guns of step 2 come from guns2.glb, which make_guns.py writes here; the word guns2 stands for all their models.
And Source/NickelRain/Game/NRHandsData.inl and NRHandsClips.inl: nodes, rest pose, moves and facts, as plain numbers for the code.

Frames. The browser looks along -z with y up. A part of the first-person view goes to Unreal as (-z, x, y): x ahead, y right, z up. A thing of the world faces +z there and +x here: (z, -x, y).
Blender's export mirrors y on the way, so the corners below carry the other sign."""
import gzip
import json
import os
import shutil
import struct
import sys
import bpy
import numpy as np
try: import PIL  # noqa: E401, F401
except ImportError: sys.modules["PIL"] = type(sys)("PIL"); sys.modules["PIL"].Image = None  # nothing here paints with it, so Blender itself is enough:  blender -b -P Art/unreal/hands/make_hands.py -- SK_Arms

HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(os.path.dirname(os.path.dirname(HERE))); DATA = ROOT + "/Web/data"; sys.path.insert(0, ROOT + "/Art"); CODE = ROOT + "/Source/NickelRain/Game"
meta = json.load(open(DATA + "/arsenal.json"))
raw = open(DATA + "/arsenal.glb", "rb").read(); cut = struct.unpack("<I", raw[12:16])[0]; glb = json.loads(raw[20:20 + cut]); body = raw[28 + cut:]
NODES = glb["nodes"]; AT = {n["name"]: i for i, n in enumerate(NODES)}; OVER = {c: i for i, n in enumerate(NODES) for c in n.get("children", [])}
SHARP = {5120: "i1", 5121: "u1", 5122: "<i2", 5123: "<u2", 5125: "<u4", 5126: "<f4"}; WIDE = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}


def numbers(i):
    a = glb["accessors"][i]; v = glb["bufferViews"][a["bufferView"]]; w = WIDE[a["type"]]; d = np.dtype(SHARP[a["componentType"]]); o = v.get("byteOffset", 0) + a.get("byteOffset", 0); s = v.get("byteStride", 0) or d.itemsize * w
    b = np.frombuffer(body, np.uint8, (a["count"] - 1) * s + d.itemsize * w, o); x = np.lib.stride_tricks.as_strided(b, (a["count"], d.itemsize * w), (s, 1)).copy().view(d).reshape(-1, w)
    return x.astype(np.float64) / np.iinfo(d).max if a.get("normalized") else x


def turn(q):
    x, y, z, w = q
    return np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)], [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)], [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])


def local(i):
    n = NODES[i]; M = np.eye(4); M[:3, :3] = turn(n.get("rotation", [0, 0, 0, 1])) * np.array(n.get("scale", [1, 1, 1])); M[:3, 3] = n.get("translation", [0, 0, 0]); return M


def pieces(i, M, deep=True, skip=()):
    """[(material, corners, normals, shade, grain, colour cell, triangles)] of a node and what hangs on it, in the frame of the node."""
    out = []
    for c in NODES[i].get("children", []):
        if NODES[c]["name"] in skip: continue
        K = M @ local(c)
        if "mesh" in NODES[c]: out += shapes(c, K)
        if deep: out += pieces(c, K, True, skip)
    return out


def shapes(i, K):
    out = []
    for p in glb["meshes"][NODES[i]["mesh"]]["primitives"]:
        a = p["attributes"]; U = numbers(a["TEXCOORD_0"]) if "TEXCOORD_0" in a else np.full((glb["accessors"][a["POSITION"]]["count"], 2), .5 / 16)
        if NODES[i]["mesh"] in OTHER and "TEXCOORD_0" in a: k = np.array(OTHER[NODES[i]["mesh"]])[np.floor(U[:, 0] * 16).astype(int) + 16 * np.floor(U[:, 1] * 16).astype(int)]; U = np.stack([(k % 16 + .5) / 16, (k // 16 + .5) / 16], 1)  # its colours have other places in this palette
        P = numbers(a["POSITION"]) @ K[:3, :3].T + K[:3, 3]; N = numbers(a["NORMAL"]) @ K[:3, :3].T; N /= np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-9)
        out.append((glb["materials"][p["material"]]["name"], P, N, numbers(a["COLOR_0"])[:, 0], numbers(a["TEXCOORD_1"]), U, numbers(p["indices"]).reshape(-1, 3).astype(np.int64)))
    return out


# ---------------------------------------------------------------- the palette: colours of the arsenal and those of the gadgets in one picture
def srgb(c): c = np.clip(np.asarray(c, float), 0, 1); return np.where(c <= .0031308, c * 12.92, 1.055 * c ** (1 / 2.4) - .055)
def linear(c): c = np.asarray(c, float); return np.where(c <= .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4)
def pixels(path):
    im = bpy.data.images.load(path); a = np.array(im.pixels[:], np.float32).reshape(im.size[1], im.size[0], im.channels)[::-1]; bpy.data.images.remove(im); return a


gear = json.load(open(DATA + "/gear.json")); gearbin = gzip.open(DATA + "/gear.bin").read()
rows = [list(r) for r in meta["palette"]]; CELL = {r[0]: i for i, r in enumerate(rows)}
def cell(name, colour, rough, metal):
    if name not in CELL: CELL[name] = len(rows); rows.append([name, *[int(round(255 * v)) for v in srgb(colour)], int(round(rough * 255)), int(round(metal * 255))])
    return CELL[name]


GEAR = [n for n in gear["items"] if "Gadget" in n] + ["SM_Coin", "SM_Torch"]
for n in GEAR:
    for g in gear["items"][n]:
        m = gear["materials"][g["m"]]; c = np.array(m["c"]); r = m["r"]
        if g["m"] not in CELL:
            if m["tex"]: c = c * linear(pixels(f"{ROOT}/Art/textures/T_{m['tex']}_C.png")[..., :3]).mean((0, 1)); r *= float(pixels(f"{ROOT}/Art/textures/T_{m['tex']}_R.png")[..., 0].mean())
            cell(g["m"], c, r, m["m"])
WALNUT = cell("X_Walnut", .55 * linear(pixels(DATA + "/arsenal_walnut_C.jpg")[..., :3]).mean((0, 1)), float(pixels(DATA + "/arsenal_walnut_R.jpg")[..., 0].mean()), 0)


# ---------------------------------------------------------------- the guns of step 2: their nodes, shapes and moves join those above
GUNS = ["alderman", "harbor", "riveter", "longshore"]; NEW, OTHER = [], {}


def join(file):
    """guns2.glb and guns3.glb are files of their own with the same fp and gun in them. Their numbers move behind those of arsenal.glb; what both have by name is taken from the first, only a shape given anew takes the place of the old one."""
    global body
    m = json.load(open(f"{HERE}/{file}.json")); r = open(f"{HERE}/{file}.glb", "rb").read(); c = struct.unpack("<I", r[12:16])[0]; g = json.loads(r[20:20 + c]); far, na, nv, nm, nt = len(body), *(len(glb[k]) for k in ("accessors", "bufferViews", "meshes", "materials")); body += r[28 + c:]; NEW.extend(m["guns"])
    for v in g["bufferViews"]: v["byteOffset"] = v.get("byteOffset", 0) + far
    for a in g["accessors"]: a["bufferView"] += nv
    cells = [cell(n, *((linear(np.array(c) / 255)), rr / 255, mm / 255)) for n, *c, rr, mm in m["palette"]]
    for k, q in enumerate(g["meshes"]):
        OTHER[nm + k] = cells
        for p in q["primitives"]: p["attributes"] = {n: i + na for n, i in p["attributes"].items()}; p["indices"] += na; p["material"] += nt
    fresh = {n["name"] for n in g["nodes"]} - set(AT); num = {}
    for i, n in enumerate(g["nodes"]):
        if n["name"] in fresh: num[i] = len(NODES); AT[n["name"]] = num[i]; NODES.append(n)
        else: num[i] = AT[n["name"]]
    for i, n in enumerate(g["nodes"]):
        kids = [num[c] for c in n.get("children", [])]
        if n["name"] in fresh:
            if "children" in n: n["children"] = kids; OVER.update({c: num[i] for c in kids})
            if "mesh" in n: n["mesh"] += nm
        else:
            old = NODES[num[i]]
            if not m["guns"] and "mesh" in n and n["name"].startswith(tuple(g + "_" for g in GUNS[:4])): old["mesh"] = n["mesh"] + nm; old["scale"] = n["scale"]
            new = [c for c in kids if NODES[c]["name"] in fresh and NODES[c]["name"] not in m["guns"] and n["name"] != "fp"]
            if new: old["children"] = old.get("children", []) + new; OVER.update({c: num[i] for c in new})
    root = NODES[AT["gun"]]["children"]; at = root.index(AT["longshore"]) + 1; root[at:at] = [AT[n] for n in m["guns"]]; OVER.update({AT[n]: AT["gun"] for n in m["guns"]})
    for k in ("accessors", "bufferViews", "meshes", "materials"): glb[k] += g[k]
    mine = [k for k in m["clips"] if k.startswith(tuple(m["guns"])) or not m["guns"]]; glb["animations"] = [q for q in glb["animations"] if q["name"] not in mine]
    for a in g.get("animations", []):
        if a["name"] not in mine: continue
        for s in a["samplers"]: s["input"] += na; s["output"] += na
        for c in a["channels"]: c["target"]["node"] = num[c["target"]["node"]]
        glb["animations"].append(a)
    meta["guns"].update(m["guns"]); meta["clips"].update({k: m["clips"][k] for k in mine}); GUNS.extend(m["guns"])


for file in ("guns2", "guns3", "guns4", "guns5"):
    if os.path.exists(f"{HERE}/{file}.glb"): join(file)


# ---------------------------------------------------------------- shapes into files
SEE = lambda P: np.stack([-P[:, 2], -P[:, 0], P[:, 1]], 1)      # noqa: E731  first-person view -> Blender
LIE = lambda P: np.stack([P[:, 2], P[:, 0], P[:, 1]], 1)        # noqa: E731  a thing of the world -> Blender
SLOT = {"hard": "Hands_Hard", "wood": "Hands_Wood", "leather": "Hands_Leather", "cloth": "Hands_Cloth", "mask": "Hands_Mask", "glow": "Hands_Glow", "glove": "Hands_Glove"}
info = {}


def mesh(name, parts, frame, slots=SLOT):
    """One Blender mesh. The first picture frame is the grain, because Unreal builds the slope of the normal map from the first; the second is the place in the palette."""
    for o in list(bpy.data.objects): bpy.data.objects.remove(o)
    for m in list(bpy.data.meshes): bpy.data.meshes.remove(m)
    P, N, C, G, U, T, S, n, order = [], [], [], [], [], [], [], 0, []
    for m, p, nn, c, g, u, t in parts:
        s = slots[m]
        if s not in order: order.append(s)
        P.append(frame(p)); N.append(frame(nn)); C.append(c); G.append(g); U.append(u); T.append(t[:, [0, 2, 1]] if np.linalg.det(np.stack([frame(e[None])[0] for e in np.eye(3)])) < 0 else t); T[-1] = T[-1] + n; S.append(np.full(len(t), order.index(s))); n += len(p)
    P, N, C, G, U, T, S = (np.concatenate(x) for x in (P, N, C, G, U, T, S)); me = bpy.data.meshes.new(name)
    me.vertices.add(len(P)); me.vertices.foreach_set("co", P.astype(np.float32).ravel()); me.loops.add(len(T) * 3); me.loops.foreach_set("vertex_index", T.astype(np.int32).ravel()); me.polygons.add(len(T)); me.polygons.foreach_set("loop_start", np.arange(0, len(T) * 3, 3, np.int32)); me.polygons.foreach_set("material_index", S.astype(np.int32))
    for s in order: me.materials.append(bpy.data.materials.get(s) or bpy.data.materials.new(s))
    L = T.ravel(); g = me.uv_layers.new(name="Grain"); g.data.foreach_set("uv", G[L].astype(np.float32).ravel()); u = me.uv_layers.new(name="Palette"); u.data.foreach_set("uv", np.stack([U[:, 0], 1 - U[:, 1]], 1)[L].astype(np.float32).ravel())
    c = me.color_attributes.new("Shade", "FLOAT_COLOR", "POINT"); c.data.foreach_set("color", np.stack([C, C, C, np.ones(len(C))], 1).astype(np.float32).ravel()); me.color_attributes.active_color = c
    me.update(calc_edges=True); me.polygons.foreach_set("use_smooth", np.ones(len(T), bool)); me.normals_split_custom_set_from_vertices(N.astype(np.float32)); me.update()
    o = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(o); return o


AXES = dict(use_selection=True, axis_forward="Y", axis_up="Z", mesh_smooth_type="FACE", path_mode="STRIP", colors_type="LINEAR", use_triangles=False)


def save(o, kind, **more):
    name = o.name; bpy.ops.object.select_all(action="DESELECT"); o.select_set(True); bpy.context.view_layer.objects.active = o; path = f"{HERE}/{name}.fbx"
    bpy.ops.export_scene.fbx(filepath=path, object_types={"MESH"}, bake_anim=False, **AXES); me = o.data; me.calc_loop_triangles(); v = np.empty(len(me.vertices) * 3, np.float32); me.vertices.foreach_get("co", v); v = v.reshape(-1, 3)
    info[name] = {"kind": kind, "tris": len(me.loop_triangles), "lo": [round(float(c), 4) for c in v.min(0)], "hi": [round(float(c), 4) for c in v.max(0)], "materials": [m.name for m in me.materials], "bytes": os.path.getsize(path), **more}
    print(f"{name:28} {info[name]['tris']:6} triangles {info[name]['bytes'] / 1e3:7.0f} KB {info[name]['materials']}", flush=True)


def lean(o, most):
    """Fewer triangles for what is only seen from some way off."""
    n = len(o.data.polygons)
    if n > most:
        w = o.modifiers.new("weld", "WELD"); w.merge_threshold = 2e-5; d = o.modifiers.new("lean", "DECIMATE"); d.ratio = most / n; dg = bpy.context.evaluated_depsgraph_get(); me = bpy.data.meshes.new_from_object(o.evaluated_get(dg), preserve_all_data_layers=True, depsgraph=dg); o.modifiers.clear(); me.name = o.name + "_"; o.data = me
    return o


def packed(name):
    """A gadget from gear.bin, see Web/packer.py: x right, y up, facing +z, 3600 steps a metre."""
    out = []
    for g in gear["items"][name]:
        a = np.frombuffer(gearbin, np.dtype([("p", "<i2", 3), ("l", "<u2"), ("n", "i1", 3), ("x", "i1"), ("c", "u1", 4), ("u", "<i2", 2)]), g["nv"], g["v"]); t = np.frombuffer(gearbin, "<u4" if g["wide"] else "<u2", g["ni"], g["i"]).reshape(-1, 3).astype(np.int64)
        P = a["p"] / 3600; N = a["n"] / 127; k = CELL[g["m"]]; c = np.clip((a["c"][:, 0] / 254) ** 2 * gear["light"], 0, 1); big = np.argmax(np.abs(N), 1); G = np.stack([np.where(big == 0, P[:, 2], P[:, 0]), np.where(big == 1, P[:, 2], P[:, 1])], 1) / 2
        out.append(("hard", P, N / np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-9), c, G, np.tile([(k % 16 + .5) / 16, (k // 16 + .5) / 16], (len(P), 1)), t))
    return out


VIEW = [n["name"] for n in NODES if n["name"].startswith(tuple(g + "_" for g in GUNS) + tuple(f"item_{k}_" for k in meta["items"])) and not n["name"].endswith("_mesh")]
THINGS = sorted({n["name"] for n in NODES if n["name"].startswith("thing_") and n["name"].count("_") == 1} | {"thing_bag_cash", "thing_bag_gold", "thing_bag_goods"})


def plain(shape, s=1.0):
    """Small round things for the pools of the effects, along +x, centred."""
    P, N, T = [], [], []
    for x0, x1, r0, r1, n in shape:
        a = np.linspace(0, 2 * np.pi, n, endpoint=False); i = len(P)
        for x, r in ((x0, r0), (x1, r1)): P += [(x, r * np.cos(b), r * np.sin(b)) for b in a]; N += [(0, np.cos(b), np.sin(b)) for b in a]
        for k in range(n): j = (k + 1) % n; T += [(i + k, i + j, i + n + j), (i + k, i + n + j, i + n + k)]
        for x, r, d in ((x0, r0, -1), (x1, r1, 1)):
            c = len(P); P.append((x, 0, 0)); N.append((d, 0, 0)); P += [(x, r * np.cos(b), r * np.sin(b)) for b in a]; N += [(d, 0, 0)] * n; T += [(c, c + 1 + (k if d > 0 else (k + 1) % n), c + 1 + ((k + 1) % n if d > 0 else k)) for k in range(n)]
    P, N = np.array(P, float) * s, np.array(N, float); return [("x", P, N, np.ones(len(P)), np.zeros((len(P), 2)), np.zeros((len(P), 2)), np.array(T))]


def rounds():
    """Ammunition that somebody dropped: an open box of card with cartridges in it. Frame of the browser: y up, its front to +z."""
    k = [r[0] for r in rows].index("M_Card"); spot = [(k % 16 + .5) / 16, (k // 16 + .5) / 16]; out = []
    def box(x, y, z, w, h, d):
        for a in range(3):
            for s in (-1, 1):
                n = np.zeros(3); n[a] = s; b, c = (a + 1) % 3, (a + 2) % 3; e = np.array([w, h, d]) / 2; q = np.zeros((4, 3)); q[:, a] = s * e[a]; q[:, b] = [-e[b], e[b], e[b], -e[b]]; q[:, c] = [-e[c], -e[c], e[c], e[c]]
                t = np.array([[0, 1, 2], [0, 2, 3]] if s > 0 else [[0, 2, 1], [0, 3, 2]]); dark = .55 if a == 1 and s > 0 and h < .05 else 1.
                out.append(("hard", q + [x, y, z], np.tile(n, (4, 1)), np.full(4, dark), np.zeros((4, 2)), np.tile(spot, (4, 1)), t))
    for w in ((0, .035, .047, .16, .07, .006), (0, .035, -.047, .16, .07, .006), (.077, .035, 0, .006, .07, .088), (-.077, .035, 0, .006, .07, .088), (0, .012, 0, .148, .012, .088), (0, .098, -.05, .16, .062, .004)): box(*w)
    shell = pieces(AT["alderman_shell"], np.eye(4)); lo = min(p.min(0)[2] for _, p, *_ in shell); hi = max(p.max(0)[2] for _, p, *_ in shell); grow = 1.5; up = np.array([[1, 0, 0], [0, 0, -1], [0, 1, 0]], float)  # its nose looks along -z
    for a in range(6):
        for b in range(3):
            at = np.array([-.062 + a * .0248, .018 + hi * grow, -.028 + b * .028]); out.extend((m, p * grow @ up.T + at, n @ up.T, c, g, u, t) for m, p, n, c, g, u, t in shell if (a * 7 + b * 5) % 9)
    return out


def effects():
    same = lambda P: P  # noqa: E731  already in Blender's frame
    q = np.array([(0, -1, -1), (0, 1, -1), (0, 1, 1), (0, -1, 1)], float)  # looks along +x, two metres wide: the code scales it to the size of a puff
    uv = np.array([(0, 1), (1, 1), (1, 0), (0, 0)], float)
    o = mesh("SM_FX_Quad", [("x", q, np.tile([1., 0, 0], (4, 1)), np.ones(4), np.stack([uv[:, 0], 1 - uv[:, 1]], 1), uv, np.array([(0, 1, 2), (0, 2, 3)]))], same, {"x": "FX_Puff"}); save(o, "fx")
    save(mesh("SM_FX_Brass", plain([(-.012, .012, .0056, .0052, 8)]), same, {"x": "FX_Brass"}), "fx"); save(mesh("SM_FX_Hull", plain([(-.029, -.017, .0099, .0099, 10), (-.017, .029, .0095, .0093, 10)]), same, {"x": "FX_Hull"}), "fx"); save(mesh("SM_FX_Cord", plain([(-.5, .5, 1, 1, 6)]), same, {"x": "FX_Cord"}), "fx")
    v = np.array([(1, 1, 1), (-1, -1, 1), (-1, 1, -1), (1, -1, -1)], float) / 3 ** .5; f = np.array([(0, 1, 3), (0, 2, 1), (0, 3, 2), (1, 2, 3)]); P = v[f].reshape(-1, 3); N = np.cross(v[f[:, 1]] - v[f[:, 0]], v[f[:, 2]] - v[f[:, 0]]); N /= np.linalg.norm(N, axis=1, keepdims=True); s = np.sign((N * v[f].mean(1)).sum(1)); assert (s > 0).all()
    save(mesh("SM_FX_Chip", [("x", P, np.repeat(N, 3, 0), np.ones(12), np.zeros((12, 2)), np.zeros((12, 2)), np.arange(12).reshape(4, 3))], same, {"x": "FX_Chip"}), "fx")


# ---------------------------------------------------------------- arms
def gloves():
    """The gloves of Art/kit/glove.py in place of those of the browser: finer, with seams and a picture of their own. -> parts for mesh(), and joints and weights for each."""
    from kit import glove as g
    p, W = g.shape(); uv, T = g.flat(p); N = np.array(p.n, float); C, slope, rough = g.paint(p.v, N, T, uv); keep("T_Hands_Glove_C", C[::-1]); keep("T_Hands_Glove_N", slope[::-1]); keep("T_Hands_Glove_R", rough[::-1].reshape(g.SIZE // 2, 2, g.SIZE // 2, 2, 3).mean((1, 3)))
    q = np.concatenate([T.reshape(-1, 1), np.round(uv.reshape(-1, 2) * 65536)], 1); _, first, back = np.unique(q, axis=0, return_index=True, return_inverse=True); at, U, F = T.ravel()[first], uv.reshape(-1, 2)[first], back.reshape(-1, 3)
    W = W / W.sum(1, keepdims=True); o = np.argsort(-W, 1)[:, :4]; w = np.take_along_axis(W, o, 1); w /= w.sum(1, keepdims=True); joint = np.array([1, 0, *range(4, 19)]); k = CELL["G_Brass"]; spot = [(k % 16 + .5) / 16, (k // 16 + .5) / 16]; s = g.snap(); sn = np.array(g.c.corner_normals(s) if s.n is None else [s.n[i] for t in s.f for i in t], float); parts, J, Q = [], [], []
    for side in (0, 1):
        m = np.array([1, -1 if side else 1, 1.]); parts.append(("glove", p.v[at] * m, N[at] * m, np.ones(len(at)), U, np.full((len(at), 2), .5 / 16), F[:, ::-1] if side else F)); J.append(joint[o[at]] + 19 * side); Q.append(w[at])
        c = [i for t in s.f for i in t]; tri, n = [], 0
        for t in s.f: tri += [(n, n + b, n + b + 1) for b in range(1, len(t) - 1)]; n += len(t)
        tri = np.array(tri); parts.append(("hard", s.v[c] * m, sn * m, np.ones(n), np.zeros((n, 2)), np.tile(spot, (n, 1)), tri[:, ::-1] if side else tri)); J.append(np.tile([1 + 19 * side, 0, 0, 0], (n, 1))); Q.append(np.tile([1., 0, 0, 0], (n, 1)))
    return parts, J, Q


def arms():
    """Flat bones under one root, in centimetres, so that nothing is left to scale (Art/pipeline_proof.py). The code sets every bone itself."""
    n = NODES[AT["arms"]]; skin = glb["skins"][n["skin"]]; names = [NODES[j]["name"] for j in skin["joints"]]; back = numbers(skin["inverseBindMatrices"]).reshape(-1, 4, 4).transpose(0, 2, 1); big = float(np.linalg.det(np.linalg.inv(back[0])[:3, :3]) ** (1 / 3))  # the packer blew the glove up to fill 16 bits
    old = [(q, p["attributes"]) for q, p in zip(shapes(AT["arms"], np.eye(4)), glb["meshes"][n["mesh"]]["primitives"]) if q[0] != "leather"]; new, J, W = gloves()  # sleeves, shirt and buttons stay
    o = mesh("SK_Arms", new + [(m, p / big, *more) for (m, p, *more), _ in old], SEE); me = o.data
    J = np.concatenate(J + [numbers(p["JOINTS_0"]) for _, p in old]).astype(int); W = np.concatenate(W + [numbers(p["WEIGHTS_0"]) for _, p in old]); W = W / W.sum(1, keepdims=True)
    for k, b in enumerate(names):
        g = o.vertex_groups.new(name=b)
        for c in range(4):
            for i in np.nonzero((J[:, c] == k) & (W[:, c] > .002))[0]: g.add([int(i)], float(W[i, c]), "ADD")
    A = bpy.data.armatures.new("Armature"); r = bpy.data.objects.new("Armature", A); bpy.context.scene.collection.objects.link(r); bpy.context.view_layer.objects.active = r; bpy.ops.object.mode_set(mode="EDIT")
    base = A.edit_bones.new("root"); base.head = (0, 0, 0); base.tail = (0, 5, 0); bind = {}
    for b, K in zip(names, back):
        M = np.linalg.inv(K); M[:3] /= big; bind[b] = M; e = A.edit_bones.new(b); h = SEE(M[None, :3, 3])[0] * 100; x = SEE(M[None, :3, 0])[0]; e.head = h; e.tail = h + x / np.linalg.norm(x) * 4; e.parent = base
    bpy.ops.object.mode_set(mode="OBJECT"); v = np.empty(len(me.vertices) * 3, np.float32); me.vertices.foreach_get("co", v); me.vertices.foreach_set("co", v * 100); me.update(); o.parent = r; m = o.modifiers.new("arm", "ARMATURE"); m.object = r
    sc = bpy.context.scene; was = sc.unit_settings.scale_length; sc.unit_settings.scale_length = .01; bpy.ops.object.select_all(action="DESELECT"); o.select_set(True); r.select_set(True); path = HERE + "/SK_Arms.fbx"
    bpy.ops.export_scene.fbx(filepath=path, object_types={"MESH", "ARMATURE"}, add_leaf_bones=False, bake_anim=False, **AXES); sc.unit_settings.scale_length = was; v = v.reshape(-1, 3)
    info["SK_Arms"] = {"kind": "arms", "tris": len(me.polygons), "lo": [round(float(c), 4) for c in v.min(0)], "hi": [round(float(c), 4) for c in v.max(0)], "materials": [m.name for m in me.materials], "bytes": os.path.getsize(path), "bones": names}; print("SK_Arms", info["SK_Arms"]["tris"], len(names), "bones", flush=True); return names, bind


# ---------------------------------------------------------------- pictures
def keep(name, a, srgbish=False):
    a = np.clip(a, 0, 1); h, w = a.shape[:2]; a = a if a.ndim == 3 else np.repeat(a[..., None], 3, 2); im = bpy.data.images.new(name, w, h, alpha=False); im.colorspace_settings.name = "Non-Color"; im.pixels = np.concatenate([a[::-1], np.ones((h, w, 1))], 2).astype(np.float32).ravel(); im.filepath_raw = f"{HERE}/{name}.png"; im.file_format = "PNG"; im.save(); bpy.data.images.remove(im); print(name, w, h, os.path.getsize(f"{HERE}/{name}.png") // 1000, "KB")


def step(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def mix(a, b, k): return a + (np.asarray(b) - a) * k[..., None]
def noise(h):
    def n(x, y): i, j = np.floor(x), np.floor(y); f, g = x - i, y - j; f, g = f * f * (3 - 2 * f), g * g * (3 - 2 * g); return (h(i, j) * (1 - f) + h(i + 1, j) * f) * (1 - g) + (h(i, j + 1) * (1 - f) + h(i + 1, j + 1) * f) * g
    return n


def pictures():
    """The palette, the grain, and the three sheets of the effects: the same sums as the shaders in Web/src/fx.js."""
    C, R = np.ones((16, 16, 3)), np.ones((16, 16, 3))
    for i, r in enumerate(rows): C[i // 16, i % 16] = np.array(r[1:4]) / 255; R[i // 16, i % 16] = (1, r[4] / 255, r[5] / 255)
    keep("T_Hands_Palette_C", C); keep("T_Hands_Palette_R", R)
    for a, b in (("leather_N", "Leather_N"), ("steel_N", "Steel_N"), ("twill_N", "Twill_N"), ("walnut_C", "Walnut_C"), ("walnut_N", "Walnut_N"), ("walnut_R", "Walnut_R"), ("masks_C", "Masks_C")): shutil.copyfile(f"{DATA}/arsenal_{a}.jpg", f"{HERE}/T_Hands_{b}.jpg")
    n = 128; k = (np.arange(n) + .5) / n * 2 - 1; x, y = np.meshgrid(k, -k); r = np.hypot(x, y); fr = lambda v: v - np.floor(v)  # noqa: E731
    def h1(a, b): a, b = fr(a * 123.34), fr(b * 456.21); d = a * (a + 45.32) + b * (b + 45.32); return fr((a + d) * (b + d))
    N = noise(h1); out = np.zeros((4 * n, 4 * n, 3)); rim = 1 - step(.90, .99, r)
    for i in range(16):
        s = i * .37 + .11; d = N(x * 1.9 + s * 9, y * 1.9 + s * 9) * .6 + N(x * 4.3 + s * 5, y * 4.3 + s * 5) * .4; puff = step(1, .1, r + (.5 - d) * .7) * rim; m = np.maximum(r, .001); st = .24 + .72 * N(x / m * 2.6 + s * 7, y / m * 2.6 + s * 7) ** 1.6; star = np.maximum(1 - r / st, 0) ** 1.4 + .1 * np.maximum(1 - r, 0) ** 3
        q = (slice(i // 4 * n, i // 4 * n + n), slice(i % 4 * n, i % 4 * n + n)); out[q] = np.stack([puff, np.minimum(star, 1), np.maximum(1 - r, 0) ** 2], 2)
    keep("T_FX_Puff_R", out)
    def h2(a, b): return fr(np.sin(a * 41.3 + b * 289.1) * 43758.5)
    N = noise(h2); a = np.arctan2(y, x); out = np.full((4 * n, 4 * n, 3), .5)
    for i, kind in enumerate([0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5]):  # NRFxSums.h knows this order
        s = i * 1.7 + .6; e = N(a * 2.2 + s * 7, np.full_like(a, s * 3)) * .5 + N(a * 6 + s, np.full_like(a, s)) * .3; c = np.full((n, n, 3), .5)
        if kind == 0: kk, o = .22 + e * .2, .5 + e * .42; c = mix(c, (.66, .64, .60), step(o, o - .12, r) * .9); c = mix(c, (.10, .095, .09), step(kk, kk - .08, r)); c *= (1 - .25 * step(1, .3, r))[..., None]
        elif kind == 1: g = np.abs(x) * 2.6 + np.abs(y) * .55; c = mix(c, (.68, .58, .45), step(.62 + e * .4, .40, g)); c = mix(c, (.08, .06, .05), step(.30 + e * .1, .20, r * 1.1))
        elif kind == 2: c = mix(c, (.80, .82, .86), step(.42, .30, r) * .8); c = mix(c, (.16,) * 3, step(.27, .19, r))
        elif kind == 3: w = step(.05, 0, np.abs(fr(a * 1.75 + e * .6) - .5) * r) * step(1, .2, r) + step(.03, 0, np.abs(r - .42 - e * .1)) * .7; c = c + (w * .42)[..., None]; c = mix(c, (.06,) * 3, step(.10, .06, r))
        elif kind == 4: c = mix(c, (.17, .09, .085), step(.9, .2, r + N(x * 4 + s, y * 4 + s) * .5) * .8)
        else: c = mix(c, (.12,) * 3, step(1, .1, r + N(x * 3 + s, y * 3 + s) * .35) * .9)
        c = mix(np.full_like(c, .5), c, np.minimum(rim, 1 - step(.93, .99, np.maximum(np.abs(x), np.abs(y))))); out[i // 4 * n:i // 4 * n + n, i % 4 * n:i % 4 * n + n] = c
    keep("T_FX_Marks", out)


# ---------------------------------------------------------------- numbers for the code
def helm(a):
    """The two moves at the wheel with a grip that closes round it (Art/kit/glove.py) -> {(node, "rotation" or "translation"): (times, values)}."""
    from kit import glove as g
    m = NODES[NODES[AT["item_wheel_body"]]["children"][0]]; P = numbers(glb["meshes"][m["mesh"]]["primitives"][0]["attributes"]["POSITION"]) * np.array(m["scale"]); r = np.hypot(P[:, 0], P[:, 1]); z = P[r > r.max() - .012, 2]; tube = float(z.max() - z.min()) / 2; H, pose, _ = g.on_wheel(float(r.max()) - tube, tube)
    way = {c["target"]["path"]: (numbers(a["samplers"][c["sampler"]]["input"])[:, 0], numbers(a["samplers"][c["sampler"]]["output"])) for c in a["channels"] if NODES[c["target"]["node"]]["name"] == "item_wheel"}; rest = NODES[AT["item_wheel"]]; end = max(float(t[-1]) for t, _ in way.values()); T = np.round(np.arange(0, end + 1e-6, 1 / 30), 6)
    def at(path, t):
        if path not in way: return np.array(rest.get(path, [0, 0, 0, 1] if path == "rotation" else [0, 0, 0]), float)
        k, v = way[path]; j = int(np.clip(np.searchsorted(k, t), 1, max(len(k) - 1, 1))) if len(k) > 1 else 0; i = max(j - 1, 0); f = 0 if i == j else float(np.clip((t - k[i]) / (k[j] - k[i]), 0, 1)); q = v[j] if path == "translation" or v[i] @ v[j] > 0 else -v[j]; q = v[i] * (1 - f) + q * f; return q if path == "translation" else q / np.linalg.norm(q)
    out = {}
    for s, side in (("_r", np.eye(4)), ("_l", np.diag([-1., 1, 1, 1]))):
        h = side @ H @ (np.diag([1., -1, 1, 1]) if s == "_l" else np.eye(4)); p, q = [], []
        for t in T:
            W = np.eye(4); W[:3, :3] = turn(at("rotation", t)); W[:3, 3] = at("translation", t); W = W @ h; k = g.a.Matrix(W[:3, :3].tolist()).to_quaternion(); k = np.array([k.x, k.y, k.z, k.w]); q.append(k if not q or q[-1] @ k > 0 else -k); p.append(W[:3, 3])
        out[AT["hand" + s], "translation"] = T, np.array(p); out[AT["hand" + s], "rotation"] = T, np.array(q)
        for b, k in g.turns(pose, s == "_l").items(): out[AT[b + s], "rotation"] = np.array([0., end]), np.array([k, k])
    return out


def clips(bind):
    """Nodes, rest pose, moves. Turns in 1/32767, places in tenths of a millimetre, times in 1/15000 s, which holds every thirtieth of a second exactly."""
    order = []
    def walk(i):
        if NODES[i]["name"].endswith("_mesh") or NODES[i]["name"] == "arms": return
        order.append(i); [walk(c) for c in NODES[i].get("children", [])]
    walk(AT["fp"]); num = {i: k for k, i in enumerate(order)}; words, tracks, moves = [], [], []
    for a in sorted(glb["animations"], key=lambda a: list(meta["clips"]).index(a["name"])):
        first, long = len(tracks), 0.; mine = helm(a) if a["name"] in ("free_steer", "free_drive") else {}
        for c in a["channels"]:
            s = a["samplers"][c["sampler"]]; t, v = mine.get((c["target"]["node"], c["target"]["path"])) or (numbers(s["input"])[:, 0], numbers(s["output"])); q = c["target"]["path"] == "rotation"; long = max(long, float(t[-1])); assert s.get("interpolation", "LINEAR") == "LINEAR" and np.abs(v).max() < (1.0001 if q else 3.27)
            tracks.append((num[c["target"]["node"]], int(q), len(t), len(words))); words += [int(round(x * 15000)) for x in t]; words += [int(x) & 0xffff for x in np.round(v * (32767 if q else 10000)).astype(int).ravel()]
        moves.append((a["name"], first, len(tracks) - first, long))
    words += [0] * (-len(words) % 4); w = np.array(words, np.uint16).astype(np.uint64).reshape(-1, 4); packed_ = w[:, 0] | w[:, 1] << 16 | w[:, 2] << 32 | w[:, 3] << 48
    head = "// Written by Art/unreal/hands/make_hands.py from Web/data/arsenal.glb and arsenal.json. Do not change by hand.\n"
    with open(CODE + "/NRHandsClips.inl", "w") as f:
        f.write(head + f"extern const uint64_t Words[{len(packed_)}] = {{\n"); [f.write(",".join("0x%x" % x for x in packed_[i:i + 12]) + ",\n") for i in range(0, len(packed_), 12)]; f.write("};\n")
        f.write(f"extern const Track Tracks[{len(tracks)}] = {{\n"); [f.write(",".join("{%d,%d,%d,%d}" % t for t in tracks[i:i + 16]) + ",\n") for i in range(0, len(tracks), 16)]; f.write("};\n")
    F = lambda v: "{" + ", ".join(f"{x:.9g}" for x in v) + "}"  # noqa: E731
    with open(CODE + "/NRHandsData.inl", "w") as f:
        f.write(head + f"constexpr int NodeCount = {len(order)}, ClipCount = {len(moves)};\nconstexpr NodeDef Nodes[NodeCount] = {{ // name, over it, place, turn\n")
        for i in order:
            n = NODES[i]; f.write(f'\t{{"{n["name"]}", {num.get(OVER.get(i), -1)}, {F(n.get("translation", [0, 0, 0]))}, {F(n.get("rotation", [0, 0, 0, 1]))}}},\n')
        f.write("};\nconstexpr ClipDef Clips[ClipCount] = { // name, tracks, length, longest track, repeats, moment of the blow or release, items\n")
        for name, first, count, long in moves:
            c = meta["clips"][name]; e = c["events"]; items = sum(1 << k for k, x in enumerate(list(meta["items"]) + ["shell", "loader", "spent"]) if x in c["items"]); f.write(f'\t{{"{name}", {first}, {count}, {c["length"]:.9g}, {long:.9g}, {str(c["loop"]).lower()}, {e.get("hit", 0):.9g}, {e.get("release", 0):.9g}, {items}}},\n')
        f.write(f"}};\nconstexpr GunDef Guns[{len(GUNS)}] = {{ // muzzle, port, hip, aim\n")
        for g in GUNS: m = meta["guns"][g]; f.write(f'\t{{"{g}", {F(m["muzzle"])}, {F(m["eject"])}, {F(m["hip"]["p"])}, {F(m["hip"]["q"])}, {F(m["aim"]["p"])}, {F(m["aim"]["q"])}}},\n')
        a = meta["arm"]; f.write(f"}};\nconstexpr double Upper = {a['upper']}, Fore = {a['fore']}; constexpr double Shoulder[2][3] = {{{F(a['shoulder'][0])}, {F(a['shoulder'][1])}}}, Pole[2][3] = {{{F(a['pole'][0])}, {F(a['pole'][1])}}};\n")
        f.write(f"constexpr const char* Items[7] = {{{', '.join(chr(34) + x + chr(34) for x in meta['items'])}}};\nconstexpr int BoneCount = {len(bind)};\nconstexpr BoneDef Bones[BoneCount] = {{ // of SK_Arms: name, place and turn while the glove was sewn on\n")
        for b, M in bind.items():
            t = M[:3, :3]; w = np.sqrt(max(0, 1 + t[0, 0] + t[1, 1] + t[2, 2])) / 2; q = [(t[2, 1] - t[1, 2]) / (4 * w), (t[0, 2] - t[2, 0]) / (4 * w), (t[1, 0] - t[0, 1]) / (4 * w), w] if w > .1 else None
            if q is None: k = int(np.argmax(np.diag(t))); i, j = (k + 1) % 3, (k + 2) % 3; s = np.sqrt(1 + t[k, k] - t[i, i] - t[j, j]) * 2; q = [0] * 4; q[k] = s / 4; q[i] = (t[k, i] + t[i, k]) / s; q[j] = (t[k, j] + t[j, k]) / s; q[3] = (t[j, i] - t[i, j]) / s
            assert np.abs(turn(q) - t).max() < 1e-4, b; f.write(f'\t{{"{b}", {F(M[:3, 3])}, {F(q)}}},\n')
        f.write("};\nconstexpr ViewDef Views[] = { // models of the first-person view, each on the node of the same name\n" + "".join(f'\t"{v}",\n' for v in VIEW) + "};\n")
    print("clips", len(moves), "tracks", len(tracks), "words", len(words), [os.path.getsize(CODE + "/" + x) // 1000 for x in ("NRHandsClips.inl", "NRHandsData.inl")], "KB")


if __name__ == "__main__":
    bpy.ops.wm.read_factory_settings(use_empty=True); only = set(sys.argv[1:]); path = HERE + "/manifest.json"; old = json.load(open(path))["meshes"] if only and os.path.exists(path) else {}
    if "guns2" in only: only |= {"SM_Gun_" + g.capitalize() for g in NEW} | {"SM_H_" + n for n in VIEW if n.startswith(tuple(NEW))}
    if "old" in only: only |= {"SM_H_" + n for n in VIEW if n.startswith(tuple(GUNS[:4]))}
    want = lambda n: not only or n in only  # noqa: E731
    for n in VIEW:
        if want("SM_H_" + n): i = AT[n]; save(mesh("SM_H_" + n, pieces(i, np.eye(4), False), SEE), "view")
    for g in GUNS:
        n = "SM_Gun_" + g.capitalize()
        if want(n):
            P = pieces(AT[g], np.eye(4), True, {f"{g}_{x}" for x in ("shell", "spent", "loader", "rounds", "tips", "ejector", *(f"{a}_{b}" for a in ("new", "two") for b in ("barrel", "ejector", "sight", "front", "magazine", "grip", "stock", "action")))})
            P = [("hard", p, nn, c, k, np.tile([(WALNUT % 16 + .5) / 16, (WALNUT // 16 + .5) / 16], (len(p), 1)) if m == "wood" else u, t) for m, p, nn, c, k, u, t in P]; m = meta["guns"][g]
            save(lean(mesh(n, P, SEE), 4500), "gun", muzzle=[round(-m["muzzle"][2], 4), round(m["muzzle"][0], 4), round(m["muzzle"][1], 4)], grips={s: [round(v, 5) for v in (-q["p"][2], q["p"][0], q["p"][1])] for s, q in m["grips"].items()})
    for k in ("heron", "moon", "furnace", "clock"):
        n = "SM_Mask_" + k.capitalize()
        if want(n): save(mesh(n, pieces(AT["mask_" + k], np.eye(4)), LIE), "mask")
    for t in THINGS:
        loose = {"thing_drill": ("chuck", "wheel"), "thing_timeclock": ("hour", "minute"), "thing_shutter": ("curtain",)}.get(t, ()); n = "SM_T_" + t[6:]
        if want(n): save(mesh(n, pieces(AT[t], np.eye(4), True, {f"{t}_{x}" for x in loose}), LIE), "thing", **({"grip": [round(v, 4) for v in (lambda p: (p[2], -p[0], p[1]))(meta["things"][t[6:]]["grip"])]} if "grip" in meta["things"].get(t[6:], {}) else {}))
        for x in loose:
            if want(f"{n}_{x}"): a = NODES[AT[f"{t}_{x}"]].get("translation", [0, 0, 0]); save(mesh(f"{n}_{x}", pieces(AT[f"{t}_{x}"], np.eye(4)), LIE), "thing", on=n, at=[round(v, 4) for v in (a[2], -a[0], a[1])])
    if want("SM_T_rounds"): save(mesh("SM_T_rounds", rounds(), LIE), "thing")
    for n in GEAR:
        if want(n): save(mesh(n, packed(n), LIE), "gadget" if "Gadget" in n else "thing")
    if want("fx"): effects()
    if want("SK_Arms") or want("clips"): names, bind = arms(); clips(bind)
    if want("pictures"): pictures()
    for k, v in old.items(): info.setdefault(k, v)
    if not only:
        for f in os.listdir(HERE):
            if f.endswith(".fbx") and f[:-4] not in info: os.remove(f"{HERE}/{f}")
    json.dump({"meshes": dict(sorted(info.items())), "grain": meta["grain"], "palette": [r[0] for r in rows]}, open(path, "w"), indent=1)
    print("HANDS OK", len(info), "models", round(sum(v["bytes"] for v in info.values()) / 1e6, 1), "MB")
