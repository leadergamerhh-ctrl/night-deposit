"""Packs guns, gloved arms with their clips, masks and job gear for the browser.   Art/bl ../Web/export_arsenal.py
Also holds the small GLB writer that export_crew.py uses. Everything is standard glTF with KHR_mesh_quantization; colours come from
one shared palette (written to arsenal.json) times baked shade in COLOR_0, fine grain from tiling textures through the second UV set."""
import hashlib
import json
import math
import os
import struct
import sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path[:0] = [p for p in (ROOT + "/Web", ROOT + "/Art") if p not in sys.path]
import bpy  # noqa: E402
import numpy as np  # noqa: E402
from mathutils import Matrix, Vector as V  # noqa: E402
from mathutils.bvhtree import BVHTree  # noqa: E402
DATA = ROOT + "/Web/data/"
VIEW = Matrix(((-1, 0, 0, 0), (0, 0, 1, 0), (0, 1, 0, 0), (0, 0, 0, 1)))   # first person: muzzle and gaze along -Z
WORLD = Matrix(((1, 0, 0, 0), (0, 0, 1, 0), (0, -1, 0, 0), (0, 0, 0, 1)))  # people and things: faces +Z
MASK_TRIS = 6000                                                            # for one mask on a head
GRAIN = 4.0                                                                # metres covered by the second UV set, -1..1


# ------------------------------------------------------------------------------------------------------ surfaces
class Palette:
    """One cell for each flat material: colour, roughness, metal. 16 x 16 cells."""
    def __init__(self, mats): self.mats, self.names = mats, []

    def cell(self, m):
        if m not in self.names: self.names.append(m); assert len(self.names) <= 256
        i = self.names.index(m); return (i % 16 + .5) / 16, (i // 16 + .5) / 16

    def meta(self):
        s = lambda v: round(255 * (12.92 * v if v < .0031308 else 1.055 * v ** (1 / 2.4) - .055))
        return [[n, *[s(min(1, max(0, v))) for v in self.mats[n][1]], round(255 * self.mats[n][2]), round(255 * self.mats[n][3])] for n in self.names]


def kind(m, mats):
    return "mask" if m.startswith("A_Paint") else "glow" if m == "A_Glow" else "wood" if mats[m][0] == "Wood" else "cloth" if m.startswith(("A_Coat", "A_Shirt", "A_Canvas")) else "leather" if m.startswith(("A_Glove", "A_Strap", "G_Leather")) else "hard"


def tree(objs):
    v, f = [], []
    for o in objs:
        n = len(v); M = o.matrix_world; v += [M @ q.co for q in o.data.vertices]; f += [tuple(i + n for i in p.vertices) for p in o.data.polygons]
    return BVHTree.FromPolygons(v, f)


_dirs = [V((math.sqrt(u) * math.cos(a), math.sqrt(u) * math.sin(a), math.sqrt(1 - u))) for u, a in (((i + .5) / 26, i * 2.399963) for i in range(26))]


def shade(P, N, bvh, reach, eps=.0006):
    """Baked ambient shade for points with normals: 1 open, 0 closed in."""
    out = np.ones(len(P))
    for i in range(len(P)):
        n = V(N[i]); t = n.orthogonal().normalized(); b = n.cross(t); o = V(P[i]) + n * eps; s = 0
        for d in _dirs:
            h = bvh.ray_cast(o, t * d.x + b * d.y + n * d.z, reach)
            if h[0] is not None: s += 1 - h[3] / reach
        out[i] = 1 - s / len(_dirs)
    return out


def arrays(o, thin=None):
    """Triangle corners of an evaluated object: positions, normals, material per triangle, vertex ids."""
    d = None
    if thin: d = o.modifiers.new("thin", "DECIMATE"); d.ratio = thin
    ev = o.evaluated_get(bpy.context.evaluated_depsgraph_get()); me = ev.to_mesh(); me.calc_loop_triangles(); nt = len(me.loop_triangles)
    L = np.empty(nt * 3, np.int64); me.loop_triangles.foreach_get("loops", L); mi = np.empty(nt, np.int64); me.loop_triangles.foreach_get("material_index", mi)
    vi = np.empty(len(me.loops), np.int64); me.loops.foreach_get("vertex_index", vi); q = np.empty(len(me.vertices) * 3, np.float32); me.vertices.foreach_get("co", q)
    n = np.empty(len(me.loops) * 3, np.float32); me.corner_normals.foreach_get("vector", n); names = [m.name.split(".")[0][2:] for m in me.materials]
    P, N = q.reshape(-1, 3)[vi[L]].astype(float), n.reshape(-1, 3)[L].astype(float); a = P.reshape(-1, 3, 3); ok = np.linalg.norm(np.cross(a[:, 1] - a[:, 0], a[:, 2] - a[:, 0]), axis=1) > 2e-12
    ev.to_mesh_clear()
    if d: o.modifiers.remove(d)
    k = np.repeat(ok, 3); return P[k], N[k], [names[i] for i in mi[ok]], vi[L][k]


def planks(P):
    """Sawn wood: every separate board gets its grain along its own longest side."""
    _, vi = np.unique(np.round(P * 2e4).astype(np.int64), axis=0, return_inverse=True); t = vi.ravel().reshape(-1, 3); lab = np.arange(t.max() + 1)
    while True:
        m = lab[t].min(1); new = lab.copy(); [np.minimum.at(new, t[:, k], m) for k in range(3)]
        if (new == lab).all(): break
        lab = new
    c = lab[t[:, 0]]; fn = np.cross(P.reshape(-1, 3, 3)[:, 1] - P.reshape(-1, 3, 3)[:, 0], P.reshape(-1, 3, 3)[:, 2] - P.reshape(-1, 3, 3)[:, 0]); uv = np.zeros((len(P), 2))
    for i in np.unique(c):
        f = np.flatnonzero(c == i); k = (f[:, None] * 3 + np.arange(3)).ravel(); q = P[k]; L = int(np.argmax(np.ptp(q, axis=0))); o = [a for a in range(3) if a != L]; ax = np.repeat(np.argmax(np.abs(fn[f]), 1), 3); h = i * .37 % 1
        uv[k, 0] = np.where(ax == L, q[:, o[0]], q[:, L]) + h; uv[k, 1] = np.where(ax == L, q[:, o[1]], np.where(ax == o[0], q[:, o[1]], q[:, o[0]])) + h * 1.7
    return uv


def grain_uv(P, N, kinds, long=1):
    """Second UV set in metres. Wood runs along the long axis and round it; everything else is box mapped."""
    T = P.reshape(-1, 3, 3); fn = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); ax = np.repeat(np.argmax(np.abs(fn), 1), 3); o = [i for i in range(3) if i != long]
    u = np.where(ax == long, P[:, o[0]], P[:, long]); v = np.where(ax == long, P[:, o[1]], np.where(ax == o[0], P[:, o[1]], P[:, o[0]]))
    w = np.repeat(np.array([k == "wood" for k in kinds]), 3)
    if w.any():
        y = P[w, long]; b = np.round(y / .03).astype(int); q = P[w][:, o]; cen = np.zeros_like(q)
        for k in np.unique(b): m = np.abs(b - k) <= 1; cen[b == k] = (q[m].min(0) + q[m].max(0)) / 2
        a = np.arctan2(*(q - cen).T); a = a.reshape(-1, 3); a = a - np.round((a - a[:, :1]) / (2 * math.pi)) * 2 * math.pi; u[w], v[w] = y, a.ravel() * .030
    return np.stack([u, v], 1)


# ----------------------------------------------------------------------------------------------------- GLB writer
class Glb:
    def __init__(self, mats, pal):
        self.mats, self.pal, self.blob, self.off, self.seen, self.tri = mats, pal, [], 0, {}, {}
        self.j = {"asset": {"version": "2.0", "generator": "Night Deposit"}, "extensionsUsed": ["KHR_mesh_quantization"], "extensionsRequired": ["KHR_mesh_quantization"], "scene": 0, "scenes": [{"nodes": []}], "nodes": [], "meshes": [], "materials": [], "accessors": [], "bufferViews": [], "buffers": [{}], "animations": [], "skins": []}
        self.id = {}

    def acc(self, a, typ, comp, norm=False, target=None, mm=False):
        a = np.ascontiguousarray(a); b = a.tobytes(); b += b"\0" * (-len(b) % 4); key = (hashlib.md5(b).digest(), typ, comp)
        if key in self.seen: return self.seen[key]
        size = {5120: 1, 5121: 1, 5122: 2, 5123: 2, 5125: 4, 5126: 4}[comp]; dim = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}[typ]; stride = a.strides[0] if a.ndim > 1 else size
        bv = {"buffer": 0, "byteOffset": self.off, "byteLength": len(b)}
        if target: bv["target"] = target
        if stride != size * dim: bv["byteStride"] = stride
        self.j["bufferViews"].append(bv); self.blob.append(b); self.off += len(b); q = {"bufferView": len(self.j["bufferViews"]) - 1, "componentType": comp, "count": len(a), "type": typ}
        if norm: q["normalized"] = True
        if mm: q["min"], q["max"] = np.atleast_2d(a.T).T[:, :dim].min(0).tolist() if a.ndim > 1 else [float(a.min())], np.atleast_2d(a.T).T[:, :dim].max(0).tolist() if a.ndim > 1 else [float(a.max())]
        self.j["accessors"].append(q); self.seen[key] = len(self.j["accessors"]) - 1; return self.seen[key]

    def node(self, name, parent=None, M=None, **k):
        n = {"name": name, **k}
        if M is not None:
            t, r, s = M.decompose()
            if t.length > 1e-7: n["translation"] = [round(x, 6) for x in t]
            if abs(r.w) < .9999999: n["rotation"] = [round(x, 7) for x in (r.x, r.y, r.z, r.w)]
            if abs(s.x - 1) > 1e-6: n["scale"] = [s.x] * 3
        i = len(self.j["nodes"]); self.j["nodes"].append(n); assert name not in self.id, name; self.id[name] = i
        (self.j["scenes"][0]["nodes"] if parent is None else self.j["nodes"][self.id[parent]].setdefault("children", [])).append(i); return i

    def material(self, k):
        for i, m in enumerate(self.j["materials"]):
            if m["name"] == k: return i
        self.j["materials"].append({"name": k, "pbrMetallicRoughness": {"baseColorFactor": [1, 1, 1, 1], "metallicFactor": 0, "roughnessFactor": .7}}); return len(self.j["materials"]) - 1

    def mesh(self, name, P, N, tri_mats, S, light=None, conv=None, uv=None, skin=None, one=None, size=None, pic=None):
        """P, N: corners (3 for each triangle). S: matrix that brings them to glTF space. light: shade per corner. skin: (joints, weights) per corner.
        Returns (mesh index, scale) - positions are stored as shorts, so the node that carries the mesh needs that scale."""
        kinds = [one or kind(m, self.mats) for m in tri_mats]; R = np.array(S)[:3, :3]; uv = grain_uv(P, N, kinds) if uv is None else uv; b = np.repeat(np.array([m == "A_Crate" for m in tri_mats]), 3)
        if b.any(): uv = uv.copy(); uv[b] = planks(P[b])
        Q = P @ R.T + np.array(S)[:3, 3]; M = N @ R.T; size = size or float(np.abs(Q).max()) * 1.0001 + 1e-9; prims = []; light = np.ones(len(P)) if light is None else light
        cell = {m: self.pal.cell(m) for m in dict.fromkeys(tri_mats) if one or kind(m, self.mats) != "wood"}; ki = np.array(kinds)
        for k in dict.fromkeys(kinds):
            w = np.repeat(ki == k, 3); n = int(w.sum()); tm = [m for m, q in zip(tri_mats, kinds) if q == k]
            f = [("p", "<i2", 4), ("n", "i1", 4), ("c", "u1", 4), ("a", "<u2", 2), ("b", "<i2", 2)] + ([("j", "u1", 4), ("w", "u1", 4)] if skin else []); a = np.zeros(n, dtype=f)
            a["p"][:, :3] = np.round(Q[w] / size * 32767); a["n"][:, :3] = np.round(M[w] * 126); tint = np.ones((n, 3))
            if k == "mask": a["a"] = np.round(pic[w] * 65535)
            elif k == "wood": tint = np.repeat(np.array([[min(1, c / t) for c, t in zip(self.mats[m][1], (1.75, 1.30, 1.0))] for m in tm]), 3, 0)
            else: a["a"] = np.round(np.repeat(np.array([cell[m] for m in tm]), 3, 0) * 65535)
            L = light[w]; a["c"][:, :3] = np.round(np.clip(tint * (L if L.ndim > 1 else L[:, None]), 0, 1) * 255); a["c"][:, 3] = 255; a["b"] = np.round(np.clip(uv[w] / GRAIN, -1, 1) * 32767)
            if skin: a["j"], a["w"] = skin[0][w], skin[1][w]
            u, idx = np.unique(np.ascontiguousarray(a).view(f"V{a.dtype.itemsize}").ravel(), return_inverse=True); t = idx.ravel().reshape(-1, 3); t = t[(t[:, 0] != t[:, 1]) & (t[:, 1] != t[:, 2]) & (t[:, 0] != t[:, 2])]
            flat = t.ravel(); first = np.full(len(u), len(flat), np.int64); np.minimum.at(first, flat, np.arange(len(flat))); order = np.argsort(first); order = order[first[order] < len(flat)]; back = np.zeros(len(u), np.uint32); back[order] = np.arange(len(order))
            u, flat = np.frombuffer(u[order].tobytes(), a.dtype), back[flat]; AB = 34962
            at = {"POSITION": self.acc(u["p"], "VEC3", 5122, True, AB, True), "NORMAL": self.acc(u["n"], "VEC3", 5120, True, AB), "COLOR_0": self.acc(u["c"], "VEC4", 5121, True, AB), "TEXCOORD_1": self.acc(u["b"], "VEC2", 5122, True, AB)}
            if k != "wood": at["TEXCOORD_0"] = self.acc(u["a"], "VEC2", 5123, True, AB)
            if skin: at["JOINTS_0"] = self.acc(u["j"], "VEC4", 5121, False, AB); at["WEIGHTS_0"] = self.acc(u["w"], "VEC4", 5121, True, AB)
            wide = len(u) > 65535; prims.append({"attributes": at, "indices": self.acc(flat.astype("<u4" if wide else "<u2"), "SCALAR", 5125 if wide else 5123, False, 34963), "material": self.material(k)}); self.tri[name] = self.tri.get(name, 0) + len(flat) // 3
        self.j["meshes"].append({"name": name, "primitives": prims}); return len(self.j["meshes"]) - 1, size

    def put(self, name, parent, M, *a, **k):
        """A node with its own origin and the mesh as its child."""
        self.node(name, parent, M); i, s = self.mesh(name, *a, **k); self.node(name + "_mesh", name, Matrix.Scale(s, 4), mesh=i)

    def skin(self, name, joints, world, size):
        inv = np.stack([np.array(world[b].inverted() @ Matrix.Scale(size, 4), np.float32).T for b in joints]).reshape(-1, 16)
        self.j["skins"].append({"name": name, "joints": [self.id[b] for b in joints], "inverseBindMatrices": self.acc(inv, "MAT4", 5126)}); return len(self.j["skins"]) - 1

    def clip(self, name, dt, tracks, tol=(.0006, .00012)):
        """tracks: (node, 'rotation' or 'translation') -> array over frames. Keys that a straight line replaces are dropped."""
        ch, sm = [], []
        for (n, path), X in tracks.items():
            X = np.asarray(X, np.float64); rot = path == "rotation"
            if rot:
                X = X / np.linalg.norm(X, axis=1, keepdims=True)
                for i in range(1, len(X)):
                    if X[i] @ X[i - 1] < 0: X[i] = -X[i]
            keep, i, N, e = [0], 0, len(X), tol[0] if rot else tol[1]
            while i < N - 1:
                j = i + 1
                while j + 1 < N and j + 1 - i <= 24:
                    t = np.arange(1, j + 1 - i)[:, None] / (j + 1 - i)
                    if np.abs(X[i] * (1 - t) + X[j + 1] * t - X[i + 1:j + 1]).max() > e: break
                    j += 1
                keep.append(j); i = j
            if len(keep) == 2 and np.abs(X[0] - X[-1]).max() < e: keep = [0]
            ti = self.acc((np.array(keep) * dt).astype("<f4"), "SCALAR", 5126, mm=True); v = self.acc(np.round(X[keep] * 32767).astype("<i2"), "VEC4", 5122, True) if rot else self.acc(X[keep].astype("<f4"), "VEC3", 5126)
            sm.append({"input": ti, "output": v, "interpolation": "LINEAR"}); ch.append({"sampler": len(sm) - 1, "target": {"node": self.id[n], "path": path}})
        self.j["animations"].append({"name": name, "channels": ch, "samplers": sm})

    def save(self, path):
        for k in [k for k, v in self.j.items() if v == [] and k != "scenes"]: del self.j[k]
        body = b"".join(self.blob); self.j["buffers"][0]["byteLength"] = len(body); js = json.dumps(self.j, separators=(",", ":")).encode(); js += b" " * (-len(js) % 4)
        open(path, "wb").write(struct.pack("<III", 0x46546C67, 2, 28 + len(js) + len(body)) + struct.pack("<II", len(js), 0x4E4F534A) + js + struct.pack("<II", len(body), 0x004E4942) + body); return round(os.path.getsize(path) / 1e6, 2)


def put_mask(B, name, parent, P, N, mats, light, M=None, S=None):
    from kit import arsenal as a
    pic = np.zeros((len(P), 2)); q = next((m[8:] for m in mats if m.startswith("A_Paint")), None)
    if q: pic = a.mask_uv(P, q)
    B.put(name, parent, M or Matrix.Identity(4), P, N, mats, S or WORLD, light, pic=pic)


# ------------------------------------------------------------------------------------------------------- textures
def textures():
    """Small tiling pictures: walnut (colour, normal, roughness) and normals for steel, wool twill and leather."""
    import nr_textures as nt
    from PIL import Image
    n0 = nt.N; nt.N = n = 512
    try:
        def nrm(h, d): gy, gx = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * d, (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * d; q = np.dstack([-gx, gy, np.ones_like(h)]); return q / np.linalg.norm(q, axis=2, keepdims=True) * .5 + .5
        def put(name, a, size=None, q=84):
            im = Image.fromarray((np.clip(a, 0, 1) * 255).astype(np.uint8)); im = im.resize((size, size), Image.LANCZOS) if size else im; im.save(DATA + f"arsenal_{name}.jpg", quality=q, optimize=True)
        warp = nt.noise(31, 2.2, 1, (.35, 1)); line = nt.noise(32, 1.5, 2, (.045, 1)); pore = nt.noise(33, .8, 12, (.06, 1)); v = np.arange(n)[:, None] / n
        ring = .5 + .5 * np.sin(2 * math.pi * (5 * v + 3.2 * warp + .5 * line)); dark = np.clip(.55 * ring + .55 * line - .1, 0, 1); pores = nt.ss(.60, .74, pore)
        col = nt.mix((.62, .36, .185), (.24, .105, .048), dark) * (1 - .55 * pores)[..., None] * (.82 + .3 * nt.noise(34, 2.0, 1))[..., None]
        put("walnut_C", col ** (1 / 1.0)); put("walnut_N", nrm(line * .25 - pores * .30, 3.0)); put("walnut_R", np.dstack([np.zeros((n, n)), .34 + .22 * pores + .12 * dark, np.zeros((n, n))]))
        sc = nt.noise(35, .9, 6, (.05, 1)) * .6 + nt.noise(36, .9, 6, (1, .06)) * .4 + .35 * nt.ss(.62, .70, nt.noise(37, 1.7, 5)); put("steel_N", nrm(sc, 1.4))
        y, x = np.meshgrid(np.arange(n), np.arange(n), indexing="ij"); tw = np.sin(2 * math.pi * (x + y) / 16) * .5 + .28 * np.sin(2 * math.pi * (x - y) / 8) + 1.3 * (nt.noise(38, .5, 24) - .5) + 1.6 * (nt.noise(39, 1.6, 3) - .5); put("twill_N", nrm(tw, .55), 256, 80)
        pts = np.random.default_rng(5).random((900, 2)) * n; d1 = np.full((n, n), 1e9); d2 = d1.copy()
        for px, py in pts: d = np.hypot((x - px + n / 2) % n - n / 2, (y - py + n / 2) % n - n / 2); d2 = np.where(d < d1, d1, np.minimum(d2, d)); d1 = np.minimum(d1, d)
        put("leather_N", nrm(nt.ss(0, 5, d2 - d1) + .8 * nt.noise(40, 1.4, 4), .9))
    finally: nt.N = n0
    return {"walnut": .42, "steel": .20, "twill": .045, "leather": .036}


# -------------------------------------------------------------------------------------------------- first person
def rq(R): q = R.to_quaternion(); return [q.x, q.y, q.z, q.w]


def small(o, tris):
    """Fewer triangles for the same shape."""
    n = sum(len(q.vertices) - 2 for q in o.data.polygons); return None if n <= tris else tris / n


def fused(G, tris):
    """All parts of a prop as one object with at most `tris` triangles. The cheapest edges of the whole prop go first, so small parts give way before the outline does."""
    D = [arrays(o) for o in G.obj.values()]; P = np.concatenate([d[0] for d in D]); mats = [m for d in D for m in d[2]]; vi, n = [], 0
    for d in D: _, i = np.unique(np.round(d[0] * 1e6).astype(np.int64), axis=0, return_inverse=True); vi.append(i.ravel() + n); n += i.max() + 1
    vi = np.concatenate(vi); co = np.zeros((n, 3)); co[vi] = P; f = vi.reshape(-1, 3); ok = (f[:, 0] != f[:, 1]) & (f[:, 1] != f[:, 2]) & (f[:, 0] != f[:, 2]); names = list(dict.fromkeys(mats))
    me = bpy.data.meshes.new("fused"); me.from_pydata((co * 100).tolist(), [], f[ok].tolist())
    for k in names: me.materials.append(bpy.data.materials.get("M_" + k) or bpy.data.materials.new("M_" + k))
    me.polygons.foreach_set("material_index", np.array([names.index(m) for m in mats])[ok]); me.polygons.foreach_set("use_smooth", np.ones(int(ok.sum()), bool)); o = bpy.data.objects.new("fused", me); bpy.context.scene.collection.objects.link(o); want = min(1, tris / ok.sum())
    w = np.ones(n); [w.__setitem__(f[np.array([m == k for m in mats])].ravel(), .8) for k in ("M_Chrome", "M_Night", "M_Teal") if k in names]; vg = o.vertex_groups.new(name="give")      # bright rims and curls show their corners first
    for v in (.8, 1): vg.add(np.flatnonzero(w == v).tolist(), v, "REPLACE")
    for _ in range(6):                                                        # material seams keep a few edges back, so ask again until it fits
        o.modifiers.clear(); d = o.modifiers.new("thin", "DECIMATE"); d.ratio, d.vertex_group, d.vertex_group_factor = want, "give", 1; me2 = bpy.data.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get())); k = len(me2.polygons)
        if k <= tris: break
        want *= tris / k * .995
    o.modifiers.clear(); o.data = me2; me2.set_sharp_from_angle(angle=math.radians(56)); me2.transform(Matrix.Scale(.01, 4)); return o


def lined(P, mats):
    """The inside of a mask is bare pressed felt: what you see while you put it on. Inside means: looks at the axis of the head and lies close to it."""
    T_ = P.reshape(-1, 3, 3); n = np.cross(T_[:, 1] - T_[:, 0], T_[:, 2] - T_[:, 0]); n /= np.maximum(np.linalg.norm(n, axis=1), 1e-12)[:, None]; c = T_.mean(1); r = np.hypot(c[:, 0], c[:, 1]); q = (n[:, 0] * c[:, 0] + n[:, 1] * c[:, 1]) / np.maximum(r, 1e-6)
    return ["A_CanvasFelt" if q[i] < -.25 and (m.startswith("A_Paint") and r[i] < .125 or m != "M_Elastic" and r[i] < .104 and abs(c[i, 0]) < .066) else m for i, m in enumerate(mats)]


def lit(P, N, bvh, reach=.05, floor=.30): return floor + (1 - floor) * shade(P, N, bvh, reach)


def first_person(B, only=None, quick=False):
    """fp > gun > {alderman, harbor, riveter, longshore} parts, both hands and held items. Arm bones hang under fp and are placed by the page."""
    import time
    from kit import arsenal as a
    A = VIEW @ a.GUN; A3 = A.to_3x3(); Ai = A.inverted(); conj = lambda M: A @ Matrix.Translation(M.translation * .001) @ M.to_3x3().to_4x4() @ Ai; I4 = Matrix.Identity(4)
    def hand_node(M): return A @ Matrix.Translation(M.translation * .001) @ M.to_3x3().to_4x4()   # hand mesh stands in its own frame
    vec = lambda p: [round(x, 5) for x in A @ (V(p) * .001)]
    meta = {"guns": {}, "clips": {}, "fps": a.FPS, "arm": {"upper": a.UPPER, "fore": a.FORE, "shoulder": [vec(p) for p in a.SHOULDER], "pole": [[round(x, 4) for x in A3 @ p] for p in a.POLE]}, "items": {}}
    B.node("fp"); B.node("gun", "fp"); Gs, Hs = {}, {}
    for n, f in a.GUNS:
        if only and n not in only: continue
        G = f(); Gs[n] = G; B.node(n, "gun"); bv = tree([o for k, o in G.obj.items() if k not in ("shell", "spent", "loader")])
        for k, o in sorted(G.obj.items(), key=lambda q: len([1 for _ in iter(lambda c=[q[0]]: (c.__setitem__(0, G.par[c[0]]) or c[0]) if c[0] else None, None)])):
            P, N, mm, _ = arrays(o); solo = tree([o]) if k in ("shell", "spent", "loader") else bv; L = None if quick else lit(P, N, solo); up = G.piv[G.par[k]] if G.par[k] else V((0, 0, 0)); B.put(f"{n}_{k}", f"{n}_{G.par[k]}" if G.par[k] else n, Matrix.Translation(VIEW @ G.piv[k] - VIEW @ up), P - np.array(G.piv[k]), N, mm, VIEW, L)
        Hs[n] = a.grips(n, G); S = G.sock; hip = conj(a.pose6(*a.HIP[n])); s, r = V(S["sight"]), V(S["rear"]); d = (s - r).normalized(); M = Matrix((d, (V((0, 0, 1)).cross(d)).normalized(), (0, 0, 1))).transposed().to_4x4()
        eye = abs(S["eye"]); aim = conj(Matrix.Translation((eye, 0, 0)) @ M.inverted() @ Matrix.Translation(-r)); D = lambda M: {"p": [round(x, 5) for x in M.translation], "q": [round(x, 6) for x in rq(M.to_3x3())]}
        meta["guns"][n] = {"muzzle": vec(S["muzzle"]), "eject": vec(S["eject"]), "sight": vec(S["sight"]), "rear": vec(S["rear"]), "hip": D(hip), "aim": D(aim), "nodes": [f"{n}_{k}" for k in G.obj], "grips": {k: {"side": "lr"[1 - h[0]], **D(hand_node(h[1]))} for k, h in Hs[n].items()}}
        print(n, sum(B.tri[f"{n}_{k}"] for k in G.obj), "tris", flush=True)
    # arms
    P, N, mm, J, W = a.arms_mesh(); bind = {}; names = []
    for s, t in ((0, "_r"), (1, "_l")):
        b = a.bind_arm(s)
        for j in a.ARMJ: names.append(j + t); bind[j + t] = b[j]
        B.node("hand" + t, "gun")
        for j in ("upperarm", "lowerarm", "twist"): B.node(j + t, "fp", b[j])
        for k in ("thumb", *a.FING):
            for i in (1, 2, 3): B.node(f"{k}_{i}{t}", f"{k}_{i - 1}{t}" if i > 1 else "hand" + t, (bind[f"{k}_{i - 1}{t}"].inverted() if i > 1 else I4) @ b[f"{k}_{i}"])
    lab = np.repeat(J.reshape(-1, 3, J.shape[1])[:, 0, 0] >= len(a.ARMJ), 3); L = np.ones(len(P))
    if not quick:
        for q in (lab, ~lab): f = np.arange(q.sum()).reshape(-1, 3).tolist(); L[q] = .4 + .6 * shade(P[q], N[q], BVHTree.FromPolygons([V(v) for v in P[q]], f), .03)
    w8 = np.round(W / W.sum(1, keepdims=True) * 255).astype(int); w8[np.arange(len(w8)), w8.argmax(1)] += 255 - w8.sum(1); mi, size = B.mesh("arms", P, N, mm, I4, L, skin=(J, w8)); sk = B.skin("arms", names, bind, size); B.node("arms", "fp", mesh=mi, skin=sk)
    # things in the hands; item_mask stays empty, the page hangs one of the mask_ nodes in it
    hold = dict(mask=dict(a.MASKS)["heron"], drill=a.drill, jemmy=a.jemmy, cord=a.tielength, bag=lambda: a.bag("cash"), wheel=a.wheel, clockkey=a.clockkey) if not only or "items" in only else {}; It, tr = {}, {}
    for n, f in hold.items():
        G = It[n] = f(); B.node("item_" + n, "gun"); bv = tree(list(G.obj.values()))
        for k, o in G.obj.items() if n != "mask" else (): P, N, mm, _ = arrays(o, small(o, 9000)); put_mask(B, f"item_{n}_{k}", "item_" + n, P, N, mm, None if quick else lit(P, N, bv, .06), S=VIEW)
        meta["items"][n] = "item_" + n
    # clips
    def put(name, clip, gun):
        t0 = time.time(); G = Gs.get(gun); n = round(clip.dur * a.FPS); tr = {}; add = lambda k, p, v: tr.setdefault((k, p), []).append(v); bend = [0, 0]
        for i in range(n + 1):
            E = a.evaluate(clip, gun, G, i / n * clip.dur); g0 = E["gun"]; gi = g0.inverted(); M = conj(g0); add("gun", "translation", M.translation[:]); add("gun", "rotation", rq(M.to_3x3()))
            for k in (clip.parts if G else ()):
                m = E["parts"][k]; q = Matrix.Translation(V(a.GUN.inverted() @ (G.piv[k] * 1000))); d = conj(q.inverted() @ m @ q); up = G.piv[G.par[k]] if G.par[k] else V((0, 0, 0)); add(f"{gun}_{k}", "translation", (VIEW @ G.piv[k] - VIEW @ up + d.translation)[:]); add(f"{gun}_{k}", "rotation", rq(d.to_3x3()))
            for s, t in ((0, "_r"), (1, "_l")):
                H, pose = E["hands"][s]; M = hand_node(gi @ H); add("hand" + t, "translation", M.translation[:]); add("hand" + t, "rotation", rq(M.to_3x3())); F = a.fk(pose)[0]
                if H.translation.y > -330: bend[s] = max(bend[s], a.limb(H, s)[1])
                for k in ("thumb", *a.FING):
                    prev = Matrix.Identity(3)
                    for j in (1, 2, 3): R = F[f"{k}_{j}"].to_3x3(); R = (a.MIR.to_3x3() @ R @ a.MIR.to_3x3()) if s else R; add(f"{k}_{j}{t}", "rotation", rq(prev.transposed() @ R)); prev = R
            for k, m in E["items"].items():
                if k in ("shell", "loader"): m = conj(gi @ m); q = f"{gun}_{k}"
                else: m = conj(gi @ m); q = "item_" + k
                add(q, "translation", m.translation[:]); add(q, "rotation", rq(m.to_3x3()))
        B.clip(name, 1 / a.FPS * (clip.dur * a.FPS / n), {k: v for k, v in tr.items() if len(v) == n + 1}, (.0012, .0002)); meta["clips"][name] = {"length": round(clip.dur, 3), "loop": clip.loop, "events": clip.events, "items": list(clip.items)}; print(f"  {name} {clip.dur:.2f}s wrist {bend[0]:.0f} {bend[1]:.0f} deg", flush=True)
    bag = a.bag_left(It["bag"]) if It else None
    for n, G in Gs.items():
        for k, cl in a.gun_clips(n, G, Hs[n], bag).items(): put(f"{n}_{k}", cl, n)
    if It:
        def view(n):
            if n not in tr: tr[n] = a.Holder(list(It[n].obj.values()))
            return tr[n]
        for k, cl in a.free_clips(It, view).items(): put("free_" + k, cl, None)
    return meta


def scenery(B):
    """Masks for the heads, things that lie about, and light guns for the hands of other people."""
    from kit import arsenal as a
    out = {}
    for n, f in a.MASKS:
        G = f(); bv = tree(list(G.obj.values())); P, N, mm, _ = arrays(fused(G, MASK_TRIS)); mm = lined(P, mm); put_mask(B, "mask_" + n, None, P, N, mm, lit(P, N, bv, .03, .35)); out["mask_" + n] = {"node": "mask_" + n}; print("mask", n, B.tri["mask_" + n], "tris", flush=True)
    for n, f in a.THINGS:
        if n in ("wheel", "jemmy", "cord"): continue
        G = f(); B.node("thing_" + n); bv = tree(list(G.obj.values())); out[n] = {"node": "thing_" + n, "parts": [f"thing_{n}_{k}" for k in G.obj], **{k: [round(x, 4) for x in WORLD @ a.GUN @ (V(v) * .001)] for k, v in G.sock.items() if isinstance(v, tuple)}}; total = sum(len(q.vertices) - 2 for o in G.obj.values() for q in o.data.polygons)
        for k, o in G.obj.items():
            t = min(1, 7000 / total); P, N, mm, _ = arrays(o, t if t < .98 else None); B.put(f"thing_{n}_{k}", "thing_" + n, Matrix.Translation(WORLD @ G.piv[k]), P - np.array(G.piv[k]), N, mm, WORLD, lit(P, N, bv, .09))
    return out


def main(only=None, quick=False):
    import time
    bpy.ops.wm.read_factory_settings(use_empty=True)
    from nr_mesh import MATS
    from kit import arsenal as a  # noqa: F401
    t = time.time(); have = all(os.path.exists(DATA + f"arsenal_{k}.jpg") for k in ("walnut_C", "steel_N", "twill_N", "leather_N", "masks_C")); grain = {"walnut": .42, "steel": .20, "twill": .045, "leather": .036}
    if not have or "paint" in (only or ()):
        textures()
        from PIL import Image
        Image.fromarray((a.paint_masks() * 255).astype(np.uint8)).save(DATA + "arsenal_masks_C.jpg", quality=86, optimize=True)
    pal = Palette(MATS); B = Glb(MATS, pal); meta = first_person(B, only, quick); meta["things"] = scenery(B) if not only else {}; meta["palette"] = pal.meta(); meta["grain"] = grain; mb = B.save(DATA + "arsenal.glb"); meta["tris"] = B.tri; json.dump(meta, open(DATA + "arsenal.json", "w"), separators=(",", ":")); print(mb, "MB", round(time.time() - t), "s")


if __name__ == "__main__": main([k for k in sys.argv[1:] if k not in ("--", "quick")] or None, "quick" in sys.argv)
