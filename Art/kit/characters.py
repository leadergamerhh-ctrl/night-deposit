"""Rigged people of Port Sorrow, built in code: implicit-surface sculpting, one shared skeleton, baked actions.

Everything faces -Y, stands on z = 0, character's left is +X. Skeleton uses Unreal mannequin bone names plus
sixteen coat bones (coat_*_01/02, children of pelvis) and a hat bone (child of head).
"""
import math
import os
import random
import bpy, bmesh
import numpy as np
from mathutils.bvhtree import BVHTree
from mathutils import Matrix, Quaternion, Vector as V
from nr_mesh import MATS, Mesh, material

MATS.update({
    "Ch_Skin": (None, (0.45, 0.250, 0.165), 0.64, 0, 0), "Ch_SkinRuddy": (None, (0.42, 0.205, 0.135), 0.64, 0, 0),
    "Ch_SkinPale": (None, (0.53, 0.320, 0.230), 0.62, 0, 0), "Ch_SkinOlive": (None, (0.30, 0.165, 0.095), 0.62, 0, 0),
    "Ch_Lip": (None, (0.33, 0.140, 0.100), 0.52, 0, 0), "Ch_Lipstick": (None, (0.28, 0.012, 0.016), 0.28, 0, 0),
    "Ch_Shave": (None, (0.245, 0.145, 0.105), 0.6, 0, 0), "Ch_Nail": (None, (0.46, 0.27, 0.2), 0.3, 0, 0),
    "Ch_EyeWhite": (None, (0.58, 0.55, 0.50), 0.16, 0, 0), "Ch_IrisBlue": (None, (0.05, 0.10, 0.14), 0.12, 0, 0),
    "Ch_IrisBrown": (None, (0.055, 0.025, 0.01), 0.12, 0, 0), "Ch_Pupil": (None, (0.002, 0.002, 0.002), 0.06, 0, 0),
    "Ch_HairDark": (None, (0.012, 0.009, 0.007), 0.74, 0, 0), "Ch_HairBrown": (None, (0.035, 0.018, 0.009), 0.74, 0, 0),
    "Ch_HairGrey": (None, (0.075, 0.07, 0.066), 0.70, 0, 0), "Ch_HairAuburn": (None, (0.070, 0.02, 0.009), 0.72, 0, 0),
    "Ch_Trench": (None, (0.118, 0.088, 0.054), 0.86, 0, 0), "Ch_TrenchTrim": (None, (0.078, 0.057, 0.034), 0.8, 0, 0),
    "Ch_Overcoat": (None, (0.013, 0.015, 0.020), 0.92, 0, 0), "Ch_OvercoatTrim": (None, (0.020, 0.022, 0.028), 0.85, 0, 0),
    "Ch_Uniform": (None, (0.010, 0.015, 0.032), 0.88, 0, 0), "Ch_UniformTrim": (None, (0.006, 0.009, 0.019), 0.8, 0, 0),
    "Ch_Suit": (None, (0.040, 0.037, 0.036), 0.9, 0, 0), "Ch_SuitTrim": (None, (0.052, 0.048, 0.046), 0.86, 0, 0),
    "Ch_WomanCoat": (None, (0.026, 0.050, 0.050), 0.9, 0, 0), "Ch_WomanTrim": (None, (0.014, 0.028, 0.029), 0.8, 0, 0),
    "Ch_Lining": (None, (0.010, 0.009, 0.010), 0.7, 0, 0), "Ch_Trouser": (None, (0.022, 0.021, 0.023), 0.9, 0, 0),
    "Ch_Shirt": (None, (0.40, 0.39, 0.35), 0.8, 0, 0), "Ch_ShirtBlue": (None, (0.09, 0.125, 0.18), 0.8, 0, 0),
    "Ch_TieRed": (None, (0.16, 0.010, 0.012), 0.55, 0, 0), "Ch_TieDark": (None, (0.012, 0.013, 0.02), 0.5, 0, 0),
    "Ch_Felt": (None, (0.062, 0.050, 0.038), 0.95, 0, 0), "Ch_FeltGrey": (None, (0.045, 0.046, 0.05), 0.95, 0, 0),
    "Ch_FeltDark": (None, (0.012, 0.013, 0.016), 0.95, 0, 0), "Ch_Ribbon": (None, (0.012, 0.010, 0.010), 0.45, 0, 0),
    "Ch_RibbonRed": (None, (0.17, 0.010, 0.013), 0.45, 0, 0), "Ch_Leather": (None, (0.012, 0.009, 0.008), 0.36, 0, 0),
    "Ch_LeatherBrown": (None, (0.045, 0.019, 0.009), 0.38, 0, 0), "Ch_Glove": (None, (0.013, 0.011, 0.012), 0.60, 0, 0),
    "Ch_Sole": (None, (0.010, 0.008, 0.007), 0.7, 0, 0), "Ch_Stocking": (None, (0.17, 0.088, 0.055), 0.4, 0, 0),
    "Ch_Brass": (None, (0.50, 0.31, 0.10), 0.32, 1, 0), "Ch_Steel": (None, (0.32, 0.33, 0.35), 0.3, 1, 0),
    "Ch_Horn": (None, (0.022, 0.013, 0.008), 0.35, 0, 0), "Ch_Lens": (None, (0.10, 0.11, 0.12), 0.05, 0.4, 0),
})

# ------------------------------------------------------------------------------------------- implicit surfaces
F32 = np.float32


def smin(a, b, k):
    h = np.clip(.5 + .5 * (b - a) / k, 0, 1)
    return b + (a - b) * h - k * h * (1 - h)


def smax(a, b, k):
    return -smin(-a, -b, k)


def ell(x, y, z, c, r, tilt=0.0, turn=0.0, roll=0.0):
    """Ellipsoid; tilt about X, turn about Z, roll about Y (radians)."""
    x, y, z = x - c[0], y - c[1], z - c[2]
    if turn:
        s, k = math.sin(turn), math.cos(turn); x, y = x * k + y * s, y * k - x * s
    if tilt:
        s, k = math.sin(tilt), math.cos(tilt); y, z = y * k + z * s, z * k - y * s
    if roll:
        s, k = math.sin(roll), math.cos(roll); x, z = x * k + z * s, z * k - x * s
    k0 = np.sqrt((x / r[0]) ** 2 + (y / r[1]) ** 2 + (z / r[2]) ** 2)
    k1 = np.sqrt((x / r[0] ** 2) ** 2 + (y / r[1] ** 2) ** 2 + (z / r[2] ** 2) ** 2)
    return k0 * (k0 - 1) / np.maximum(k1, 1e-6)


def cap(x, y, z, a, b, ra, rb=None):
    """Capsule whose radius runs from ra to rb."""
    rb = ra if rb is None else rb
    d = [b[i] - a[i] for i in range(3)]
    x, y, z = x - a[0], y - a[1], z - a[2]
    h = np.clip((x * d[0] + y * d[1] + z * d[2]) / (d[0] ** 2 + d[1] ** 2 + d[2] ** 2), 0, 1)
    return np.sqrt((x - h * d[0]) ** 2 + (y - h * d[1]) ** 2 + (z - h * d[2]) ** 2) - (ra + (rb - ra) * h)


def chain(x, y, z, pts, rad, k=0.0):
    d = None
    for i in range(len(pts) - 1):
        e = cap(x, y, z, pts[i], pts[i + 1], rad[i], rad[i + 1])
        d = e if d is None else (smin(d, e, k) if k else np.minimum(d, e))
    return d


def spline(t, ts, vs):
    """Monotone-ish cubic through (ts, vs); t may be an array."""
    ts, vs = np.asarray(ts, float), np.asarray(vs, float)
    d = np.diff(vs) / np.diff(ts)
    m = np.empty_like(vs)
    m[0], m[-1] = d[0], d[-1]
    if len(vs) > 2:
        a, b = d[:-1], d[1:]
        m[1:-1] = np.where(a * b > 0, 2 * a * b / np.where(a + b == 0, 1, a + b), 0)
    q = np.clip(t, ts[0], ts[-1])
    i = np.clip(np.searchsorted(ts, q, side="right") - 1, 0, len(ts) - 2)
    h = ts[i + 1] - ts[i]
    s = (q - ts[i]) / h
    return ((1 + 2 * s) * (1 - s) ** 2 * vs[i] + s * (1 - s) ** 2 * h * m[i] + s * s * (3 - 2 * s) * vs[i + 1] - s * s * (1 - s) * h * m[i + 1])


def sstep(a, b, t):
    s = np.clip((t - a) / (b - a), 0, 1)
    return s * s * (3 - 2 * s)


def grad(f, p, e=.0008):
    g = np.stack([f(p[:, 0] + e * (i == 0), p[:, 1] + e * (i == 1), p[:, 2] + e * (i == 2)) - f(p[:, 0] - e * (i == 0), p[:, 1] - e * (i == 1), p[:, 2] - e * (i == 2)) for i in range(3)], 1)
    n = np.linalg.norm(g, axis=1, keepdims=True)
    return g / np.maximum(n, 1e-9), n / (2 * e)


def snap(f, p, steps=2, lim=.004):
    for _ in range(steps):
        n, l = grad(f, p)
        p = p - n * np.clip(f(p[:, 0], p[:, 1], p[:, 2])[:, None] / np.maximum(l, .3), -lim, lim)
    return p


def nets(f, lo, hi, h):
    """Surface nets: quads around the zero level of f, normals outward."""
    ax = [np.arange(lo[i], hi[i] + h, h) for i in range(3)]
    n, B = np.array([len(a) for a in ax]), 6                               # coarse pass first, fine samples only near the surface
    cb = [np.minimum(np.arange(0, m, B) + (B - 1) / 2, m - 1) for m in n]
    q = [lo[i] + cb[i] * h for i in range(3)]
    dc = np.broadcast_to(np.asarray(f(q[0][:, None, None].astype(F32), q[1][None, :, None].astype(F32), q[2][None, None, :].astype(F32))), tuple(len(c) for c in cb))
    D = dc.repeat(B, 0).repeat(B, 1).repeat(B, 2)[:n[0], :n[1], :n[2]].astype(F32).copy()
    blk = np.argwhere(np.abs(dc) < h * B * 1.35 + .004)
    off = np.stack(np.meshgrid(*[np.arange(B)] * 3, indexing="ij"), -1).reshape(-1, 3)
    ix = (blk[:, None, :] * B + off).reshape(-1, 3); ix = ix[(ix < n).all(1)]
    for part in np.array_split(ix, max(1, len(ix) // 200000)):
        D[tuple(part.T)] = f(*[(lo[i] + part[:, i] * h).astype(F32) for i in range(3)])
    for i in range(3):  # always closed at the box walls
        for e in (0, -1):
            sl = [slice(None)] * 3; sl[i] = e
            D[tuple(sl)] = np.maximum(D[tuple(sl)], h * .5)
    S = D < 0
    cnt = sum(S[a:S.shape[0] - 1 + a, b:S.shape[1] - 1 + b, c:S.shape[2] - 1 + c].astype(np.int8) for a in (0, 1) for b in (0, 1) for c in (0, 1))
    I = np.argwhere((cnt > 0) & (cnt < 8))
    index = np.full(cnt.shape, -1, np.int32); index[tuple(I.T)] = np.arange(len(I))
    pos, num = np.zeros((len(I), 3)), np.zeros(len(I))
    C = [(a, b, c) for a in (0, 1) for b in (0, 1) for c in (0, 1)]
    for a in C:
        for i in range(3):
            if a[i] == 0:
                b = tuple(v + (j == i) for j, v in enumerate(a))
                da, db = D[tuple((I + a).T)], D[tuple((I + b).T)]
                m = (da < 0) != (db < 0)
                t = np.where(m, da / np.where(m, da - db, 1), 0)
                q = np.array(a, float) + t[:, None] * np.eye(3)[i]
                pos[m] += q[m]; num[m] += 1
    P = np.array([a[0] for a in ax]) + (I + pos / num[:, None]) * h
    Q = []
    for i in range(3):
        j, k = (i + 1) % 3, (i + 2) % 3
        s0 = [slice(1, -1)] * 3; s0[i] = slice(0, -1); s1 = [slice(1, -1)] * 3; s1[i] = slice(1, None)
        a, b = S[tuple(s0)], S[tuple(s1)]
        E = np.argwhere(a != b); inside = a[tuple(E.T)]
        off = np.ones(3, int); off[i] = 0; E = E + off
        ej, ek = np.eye(3, dtype=int)[j], np.eye(3, dtype=int)[k]
        q = np.stack([index[tuple((E - ej - ek).T)], index[tuple((E - ek).T)], index[tuple(E.T)], index[tuple((E - ej).T)]], 1)
        q[~inside] = q[~inside][:, ::-1]
        Q.append(q)
    return P, np.concatenate(Q)


class Part:
    """Triangles or polygons with one normal per vertex (or None: split by angle) and one weight rule."""

    def __init__(self, v, f, mats, n=None, rule=None, angle=40):
        self.v, self.f, self.n, self.rule, self.angle = np.asarray(v, float), [tuple(int(i) for i in q) for q in f], n, rule, angle
        self.m = [mats] * len(self.f) if isinstance(mats, str) else list(mats)

    def tris(self):
        return sum(len(q) - 2 for q in self.f)


def sculpt(f, lo, hi, h, tris, mat, regions=(), dense=None, rule=None, ne=.0014, sym=False):
    """Implicit surface -> decimated triangles with exact gradient normals and crisp material borders.
    regions: (g(x, y, z) < 0, material). dense(p) -> 0..1, where to keep more triangles."""
    v, q = nets(f, lo, hi, h)
    v = snap(f, v)
    me = bpy.data.meshes.new("tmp"); me.from_pydata(v.tolist(), [], q.tolist())
    o = bpy.data.objects.new("tmp", me); bpy.context.scene.collection.objects.link(o)
    d = o.modifiers.new("d", "DECIMATE"); d.ratio = min(1, tris / (2 * len(q))); d.use_symmetry = sym
    if dense is not None:
        g = o.vertex_groups.new(name="d")
        w = np.clip(1 - dense(v), 0, 1)
        for lev in np.unique(np.round(w * 12)):
            g.add(np.flatnonzero(np.round(w * 12) == lev).tolist(), float(lev / 12), "REPLACE")
        d.vertex_group, d.vertex_group_factor = "d", 1.0
    ev = o.evaluated_get(bpy.context.evaluated_depsgraph_get()); em = ev.to_mesh(); em.calc_loop_triangles()
    v = np.array([p.co[:] for p in em.vertices]); t = [tuple(k.vertices) for k in em.loop_triangles]
    ev.to_mesh_clear(); bpy.data.objects.remove(o); bpy.data.meshes.remove(me)
    v = snap(f, v, 1, .002)
    mats = [mat] * len(t)
    for g, name in regions:
        v, t, mats = split(v, t, mats, g, name)
    n, _ = grad(f, v, ne)
    p = Part(v, t, mats, n, rule); p.field = f
    return p


def split(v, t, mats, g, name):
    """Cut triangles along g = 0 and paint the g < 0 side."""
    val = np.asarray(g(v[:, 0], v[:, 1], v[:, 2]), float).copy()
    val[np.abs(val) < 1e-4] = 1e-4
    v, cut, T, M = v.tolist(), {}, [], []
    def mid(a, b):
        k = (min(a, b), max(a, b))
        if k not in cut:
            s = val[a] / (val[a] - val[b]); cut[k] = len(v)
            v.append([v[a][i] + (v[b][i] - v[a][i]) * s for i in range(3)])
        return cut[k]
    for q, m in zip(t, mats):
        neg = [val[i] < 0 for i in q]
        if all(neg) or not any(neg):
            T.append(q); M.append(name if neg[0] else m); continue
        i = next(i for i in range(3) if neg[i] != neg[i - 1] and neg[i] != neg[(i + 1) % 3])
        a, b, c = q[i], q[(i + 1) % 3], q[(i + 2) % 3]
        ab, ca = mid(a, b), mid(a, c)
        one, two = (name, m) if neg[i] else (m, name)
        T += [(a, ab, ca), (ab, b, c), (ab, c, ca)]; M += [one, two, two]
    return np.array(v), T, M


# ------------------------------------------------------------------------------------------------------- heads
CHIN = 1.562  # world height of the chin; head space below is x, forward, height above chin
FACE = dict(jaw=1.0, jawdrop=0.0, chin=1.0, cheek=1.0, brow=1.0, nose=1.0, nosew=1.0, hook=0.0, lip=1.0, eye=1.0, lid=0.0, hollow=0.0, neck=1.0, fat=0.0, browarch=0.0, ear=1.0, age=0.0, short=0.0)


def eye_pos(P):
    return .0322, .0735, .121


def almond(P, x, z, grow=0.0):
    """Signed distance-like shape of the eye opening in the face plane."""
    ex, _, ez = eye_pos(P)
    u, w = x - ex, z - ez - .06 * (x - ex)
    k = P["eye"]
    up = np.sqrt((u + .0015) ** 2 + (w + .0150) ** 2) - (.0150 + .0046 * k - .0022 * P["lid"])
    dn = np.sqrt(u ** 2 + (w - .0195) ** 2) - (.0195 + .0050 * k)
    return smax(up, dn, .0012) - grow


def head_field(P):
    ex, ef, ez = eye_pos(P)
    J, N = P["jaw"], P["nose"]

    def f(x, y, z):
        x, q, z = np.abs(x), -y, z - CHIN
        z = z - P["short"] * sstep(.085, .0, z) * sstep(-.06, .0, z)
        # skull, face block, jaw
        d = ell(x, q, z, (0, -.012, .148), (.0745, .096, .090))
        d = smin(d, ell(x, q, z, (0, .040, .128), (.0610, .0540, .062)), .030)
        d = smin(d, ell(x, q, z, (0, .038, .072), (.0525 * J, .0500, .068)), .034)
        d = smin(d, chain(x, q, z, [(.0500 * J, -.008, .066), (.0440 * J, .006, .0345), (.0150 * J, .068, .0145 - .002 * P["chin"])], [.012, .0135, .0120]), .026)
        d = smin(d, ell(x, q, z, (0, .0760, .0165), (.0200 * J, .0150 * P["chin"], .0150)), .014)
        # cheekbones, brow, muzzle
        d = smin(d, chain(x, q, z, [(.032, .0715, .0930), (.0500, .0520, .0965), (.0650, .010, .1060)], [.0092 * P["cheek"], .0100 * P["cheek"], .0055]), .034)
        d = smin(d, ell(x, q, z, (.0365, .0470, .0745), (.0205, .0250, .0230)), .024); d = smin(d, ell(x, q, z, (.0545, .0170, .0800), (.0110, .0300, .0200)), .022)          # the flesh of the cheek below them, and before the ear
        d = smin(d, ell(x, q, z, (0, .0680, .0560), (.0290, .0245, .0270)), .018)
        b = P["brow"]
        d = smin(d, chain(x, q, z, [(.006, .0870, .1370), (.028, .0860, .1400 + .002 * P["browarch"]), (.0480, .0680, .1375), (.0580, .0480, .1290)], [.0065 * b, .0080 * b, .0075 * b, .0050]), .014)
        # hollows: temple, cheek, sockets
        d = smax(d, -ell(x, q, z, (.0860, .038, .1500), (.0180, .030, .030)), .022)
        if P["hollow"]:
            d = smax(d, -ell(x, q, z, (.0640, .058, .0600), (.0165 * P["hollow"], .024, .026)), .024)
        if P["fat"]:
            d = smin(d, ell(x, q, z, (.0380, .040, .0450), (.0210 * P["fat"], .030, .028)), .024)
            d = smin(d, ell(x, q, z, (0, .036, .0060), (.0360, .034, .0140 * P["fat"])), .020)
        d = smax(d, -ell(x, q, z, (ex + .000, ef + .0265, ez + .0005), (.0215, .0170, .0135)), .0125)
        d = smax(d, -ell(x, q, z, (.0175, .1020, .1190), (.0075, .0130, .0140)), .010)
        # nose
        nb, nt = .0915 + .003 * P["hook"], .0920 + .0255 * N
        n = chain(x, q, z, [(0, .0850, .1340), (0, nb + .003, .1180), (0, nb + .0085 + .003 * P["hook"], .1040), (0, nt - .0060, .0870)], [.0055, .0052, .0062 * P["nosew"], .0083 * P["nosew"]], .006)
        n = smin(n, ell(x, q, z, (0, .0890, .0900), (.0110 * P["nosew"], .0170, .0170)), .010)
        a = ell(x, q, z, (.0118 * P["nosew"], .0930 + .003 * N, .0825), (.0062, .0100, .0068))
        n = smin(n, a, .0055)
        n = smax(n, -ell(x, q, z, (.0064 * P["nosew"], .0985 + .004 * N, .0765), (.0036, .0070, .0052)), .0022)
        d = smin(d, n, .0070)
        # nasolabial fold, philtrum
        t = np.clip(((x - .0205) * .0120 - (z - .0830) * .0300) / .001044, 0, 1); way = (x - .0205 - .0120 * t) ** 2 + (z - .0830 + .0300 * t) ** 2
        d = d + .0019 * max(0, .3 + .7 * P["age"]) * (1 - .55 * t) * np.exp(-way / .0036 ** 2) * (q > .04)          # a soft groove; a channel cut through the flesh came out again beside the mouth
        d = smax(d, -cap(x, q, z, (0, .0985, .0745), (0, .0975, .0655), .0020, .0020), .0040)
        # lips
        L = P["lip"]
        up = chain(x, q, z, [(0, .0915, .0608), (.0050, .0920, .0618), (.0145, .0875, .0592), (.0235, .0800, .0562)], [.0042 * L, .0046 * L, .0036 * L, .0014], .002)
        lo = chain(x, q, z, [(0, .0912, .0512), (.0090, .0895, .0514), (.0225, .0805, .0553)], [.0053 * L, .0050 * L, .0014], .002)
        d = smin(d, up, .0038); d = smin(d, lo, .0042)
        d = smax(d, -chain(x, q, z, [(0, .1010, .0563), (.0060, .0995, .0572), (.0150, .0945, .0562), (.0250, .0865, .0555)], [.0022, .0022, .0022, .0012]), .0026)
        d = smax(d, -ell(x, q, z, (0, .0960, .0400), (.0170, .0080, .0055)), .0100)
        # eyes: lid globe, crease, opening
        d = smin(d, np.sqrt((x - ex) ** 2 + (q - ef) ** 2 + (z - ez) ** 2) - .0148, .0050)
        A = almond(P, x, z)
        ring = np.sqrt((A - .0052) ** 2 + (q - ef - .0125) ** 2 * .35) - .0010
        d = np.where((z > ez + .002), smax(d, -ring, .0030), d) if P["eye"] else d
        d = smax(d, -np.maximum(A, ef - q), .0014)
        # neck
        nk = P["neck"]
        d = smin(d, chain(x, q, z, [(0, -.022, .070), (0, -.026, .000), (0, -.030, -.085)], [.0500 * nk, .0540 * nk, .0600 * nk]), .022)
        d = smin(d, cap(x, q, z, (.056, -.016, .052), (.016, .026, -.085), .0085 * nk, .0100 * nk), .016)
        d = smin(d, ell(x, q, z, (0, .0275 * nk, -.028), (.0085, .0085, .0130)), .012) if nk > .9 else d
        # ears
        k = P["ear"]
        c, s = math.cos(-.5), math.sin(-.5)
        u, w, h = x - .0755, q + .0145, z - .1020
        u, w = u * c - w * s, w * c + u * s          # swing out from the head
        w, h = w * .97 + h * .22, h * .97 - w * .22   # lean back
        h, w = h / k, w / k
        W = .0185 + .0035 * np.clip(h / .03, -1, 1)
        rim = np.sqrt((w / W) ** 2 + (h / .0305) ** 2)
        e = np.maximum((rim - 1) * .019, np.abs(u - .0035) - .0033)
        helix = np.sqrt(((rim - .93) * .019) ** 2 + (u - .0062) ** 2) - np.where(h < -.018, .0018, .0034)
        e = smin(e, np.where((w > .010) & (h < .012), 9.0, helix), .0025)
        e = smin(e, np.sqrt(((np.sqrt((w / .0110) ** 2 + ((h + .001) / .0190) ** 2) - 1) * .0125) ** 2 + (u - .0058) ** 2) - .0022, .0030)
        e = smax(e, -ell(u, w, h, (.0105, .0010, -.0030), (.0062, .0080, .0110)), .0030)
        e = smin(e, ell(u, w, h, (.0040, .0105, -.0040), (.0038, .0040, .0060)), .0030)
        e = smin(e, ell(u, w, h, (.0040, .0040, -.0260), (.0040, .0085, .0080)), .0050)
        d = smin(d, e, .0050)
        return d
    return f


def lip_region(P):
    L = P["lip"]

    def g(x, y, z):
        x, q, z = np.abs(x), -y, z - CHIN
        top = spline(x, [0, .005, .0145, .0240], [.0640, .0658, .0620, .0570]) + (L - 1) * .004
        bot = spline(x, [0, .009, .0170, .0240], [.0455, .0462, .0500, .0545]) - (L - 1) * .004
        return np.maximum(np.maximum(z - top, bot - z), np.maximum(x - .0240, .070 - q))
    return g


def brow_region(P, thick=1.0):
    ar = P["browarch"]

    def g(x, y, z):
        x, q, z = np.abs(x), -y, z - CHIN
        c = spline(x, [.008, .020, .040, .055], [.1375 + .0032 * ar, .1415 + .0024 * ar, .1435 + .0026 * ar, .1370 + .001 * ar])
        w = spline(x, [.008, .014, .040, .055], [.0014, .0030, .0024, .0006]) * thick
        return np.maximum(np.maximum(np.abs(z - c) - w, .0095 - x), np.maximum(x - .055, .03 - q))
    return g


def eyeballs(P, iris, n=14):
    ex, ef, ez = eye_pos(P)
    out = []
    for s in (-1, 1):
        v, f, m = [], [], []
        r = .0127
        rings = [(0.0, 0), (.19, 0), (.21, 0), (.40, 0), (.47, 0), (.8, 0), (1.15, 0), (1.5, 0)]
        for a, _ in rings:
            bulge = r + .0006 * (1 - min(1, a / .5) ** 2)
            for k in range(n if a else 1):
                t = 2 * math.pi * k / n
                v.append((s * ex + bulge * math.sin(a) * math.cos(t), -(ef + bulge * math.cos(a)), CHIN + ez - .0002 + bulge * math.sin(a) * math.sin(t)))
        for i in range(len(rings) - 1):
            mat = "Ch_Pupil" if i < 1 else (iris if i < 3 else ("Ch_Pupil" if i == 3 else "Ch_EyeWhite"))
            for k in range(n):
                k2 = (k + 1) % n
                if i == 0:
                    f.append((0, 1 + k, 1 + k2))
                else:
                    a, b = 1 + (i - 1) * n, 1 + i * n
                    f.append((a + k, b + k, b + k2, a + k2))
                m.append(mat)
        c = np.array([s * ex, -ef, CHIN + ez])
        v = np.array(v); nn = v - c
        out.append(Part(v, f, m, nn / np.linalg.norm(nn, axis=1, keepdims=True), "head"))
    return out


def tache_region(x, y, z):
    ax, q, h = np.abs(x), -y, z - CHIN
    c = spline(ax, [0, .006, .016, .027], [.0672, .0680, .0650, .0580]); w = spline(ax, [0, .006, .016, .027], [.0022, .0034, .0036, .0012])
    return np.maximum(np.maximum(np.abs(h - c) - w, ax - .027), np.maximum(.0012 - ax, .06 - q))


def head(P, skin, lip, hair, iris, tris=6500, h=.0019, browthick=1.0, shave=None, zmin=-.085, tache=False):
    f0 = head_field(P)
    br = brow_region(P, browthick)

    def f(x, y, z):
        if tache: return f1(x, y, z) - .0022 * sstep(.0004, -.0024, tache_region(x, y, z)) * (1 + .25 * np.sin(np.abs(x) * 1300 + z * 500))
        return f1(x, y, z)

    def f1(x, y, z):
        return f0(x, y, z) - .0007 * sstep(.0008, -.0016, br(x, y, z)) * (1 + .5 * np.sin(np.abs(x) * 1500 + z * 700))

    def lash(x, y, z):
        ax, zz = np.abs(x), z - CHIN
        A = almond(P, ax, zz)
        return np.maximum(np.maximum(A - .0013, -(zz - eye_pos(P)[2] - .0018)), .07 + y)

    def dense(p):
        x, q, z = np.abs(p[:, 0]), -p[:, 1], p[:, 2] - CHIN
        face = sstep(.02, .07, q) * sstep(.02, .04, z) * sstep(.155, .14, z)
        eye = np.exp(-(((x - .032) / .02) ** 2 + ((z - .122) / .014) ** 2)) * (q > .05)
        lips = np.exp(-((x / .026) ** 2 + ((z - .057) / .012) ** 2)) * (q > .05)
        nose = np.exp(-((x / .018) ** 2 + ((z - .083) / .014) ** 2)) * (q > .05)
        ear = sstep(.072, .080, x) * (z > .06) * (z < .14)
        return .18 + .26 * face + .52 * np.maximum(np.maximum(eye, lips), np.maximum(nose, ear * .55))
    reg = ([(shave, "Ch_Shave")] if shave else []) + ([(tache_region, hair)] if tache else []) + [(lip_region(P), lip), (br, hair), (lash, "Ch_HairDark")]
    return [sculpt(f, (-.105, -.125, CHIN + zmin), (.105, .115, CHIN + .245), h, tris, skin, reg, dense, "head", sym=True)] + eyeballs(P, iris)


def hair_short(P, mat, tris=1700, top=.013, part=1, side=.0045, recede=0.0, seed=1):
    """Barbered 1940s cut: tapered sides, longer combed top with a side parting."""
    f0 = head_field({**P, "ear": .5})
    phi = [0, .35, .62, .85, 1.05, 1.22, 1.50, 1.60, 2.00, 2.14, 2.6, math.pi]
    line = [.197, .200, .203 + recede, .180, .150, .116, .108, .136, .138, .080, .050, .044]

    def f(x, y, z):
        q, h = -y, z - CHIN
        ax = np.abs(x)
        a = np.arctan2(ax, q + .0001)
        zl = spline(a, phi, line)
        inn = np.clip((h - zl) / .016, -1, 1)
        up = sstep(.165, .215, h)
        px = x - part * .030
        comb = np.sin((h * 1.0 + q * .55 + .05 * ax) * 480) * (1 - up) + np.sin((px + .16 * q) * 430 + 2 * np.sin(q * 60)) * up
        t = side + (top - side) * up * (1 - .75 * np.exp(-(px / .0045) ** 2) * (q > -.035)) + .0011 * comb * sstep(0, .8, inn)
        lift = .006 * up * sstep(.03, .085, q)
        return f0(x, y, z) - np.where(inn > 0, np.sqrt(np.maximum(inn, 0)) * (t + lift) - .0002, inn * .006)
    return sculpt(f, (-.105, -.125, CHIN + .025), (.105, .125, CHIN + .262), .0026, tris, mat, rule="head", ne=.0016)


def hair_waved(P, mat, tris=3000):
    """Waved shoulder-length set rolled under at the neck, brushed back off the temples."""
    f0 = head_field({**P, "ear": .3, "neck": .8})
    phi = [0, .5, .85, 1.1, 1.35, 1.6, math.pi]
    line = [.200, .196, .170, .125, .070, .03, .02]

    def f(x, y, z):
        q, h = -y, z - CHIN
        ax = np.abs(x)
        a = np.arctan2(ax, q + .0001)
        inn = np.clip((h - spline(a, phi, line)) / .020, -1, 1)
        wave = np.sin(h * 135 + a * 2.6 + .5)
        d = f0(x, y, z) - np.where(inn > 0, np.sqrt(np.maximum(inn, 0)) * (.013 + .0020 * wave), inn * .008)
        b = ell(ax, q, h, (.0700, -.020, .108), (.0230, .047, .058))
        b = smin(b, ell(ax, q, h, (.030, -.074, .085), (.055, .036, .070)), .020)
        r = chain(ax, q, h, [(.0800, .018, .056), (.0860, -.022, .042), (.0660, -.072, .034), (.0300, -.098, .032), (0, -.102, .032)], [.0165, .0215, .0245, .0250, .0250], .008)
        b = smin(b, r, .018) - .0018 * wave * sstep(.045, .07, h)
        strand = .0020 + .0003 * np.sin(a * 26 + 1.3 * np.sin(h * 70))  # hardly any: across the waves they made a chequer; the material draws the strands
        roll = ell(x, q, h, (.026, .070, .1940), (.046, .024, .0140), roll=.12)       # swept roll over the forehead
        d = smin(smin(d, b, .012), roll, .010)
        return d - strand
    return sculpt(f, (-.118, -.115, CHIN - .005), (.118, .140, CHIN + .262), .0028, tris, mat, rule="head", ne=.0018)


# -------------------------------------------------------------------------------------------------------- hats
def grid(P, mats, closed=True, rule=None, angle=50, flip=False, cap0=None, cap1=None):
    """Rows of points -> quads. mats: one per row gap. Rows run bottom to top, points counter-clockwise from above."""
    P = np.asarray(P, float); R, n = P.shape[:2]
    f, m = [], []
    for i in range(R - 1):
        for k in range(n if closed else n - 1):
            k2 = (k + 1) % n
            f.append((i * n + k, i * n + k2, (i + 1) * n + k2, (i + 1) * n + k)); m.append(mats if isinstance(mats, str) else mats[i])
    if cap0: f.append(tuple(range(n))[::-1]); m.append(cap0)
    if cap1: f.append(tuple(range((R - 1) * n, R * n))); m.append(cap1)
    if flip: f = [q[::-1] for q in f]
    return Part(P.reshape(-1, 3), f, m, None, rule, angle)


def place(part, M):
    part.v = np.array([(M @ V(p))[:] for p in part.v])
    if part.n is not None:
        R = np.array(M.to_3x3()); part.n = part.n @ R.T
    return part


def fedora(felt, ribbon, crown=.112, brim=.062, snap_front=.022, up_back=.020, up_side=.012, pinch=1.0, tilt=0.0, roll=0.0, z=.170, size=1.0, asym=0.0, n=34, band=.030, y=.010):
    A, B = .0825 * size, .1045 * size
    rows, mats = [], []
    th = [2 * math.pi * k / n for k in range(n)]
    def brim_pt(t, w, dz):
        c, s = math.cos(t), math.sin(t)            # s = +1 is the back (+y), -1 the front
        ww = brim * w * (1 + .06 * abs(s))
        zz = w * w * (up_side * c * c + (up_back * s * s if s > 0 else -snap_front * s * s)) + asym * w * w * c
        return ((A + ww) * c, (B + ww) * s, zz + dz)
    def crown_pt(t, u):
        """u 0 at the band, 1 at the crown edge, then to 2 at the centre of the top."""
        c, s = math.cos(t), math.sin(t)
        front = max(0, -s)
        if u <= 1:
            k = 1 - .055 * u - .05 * u ** 6
            pin = pinch * .20 * u ** 1.6 * math.exp(-((abs(c) - .55) / .30) ** 2) * front ** .5
            zt = crown * (1 - .10 * max(0, s) + .05 * front) - .012
            return (A * c * k * (1 - pin), B * s * k * (1 - .04 * u), .002 + zt * u)
        w = 2 - u
        k = .895 * w ** .8
        zt = crown * (1 - .10 * max(0, s * w) + .05 * max(0, -s * w))
        x, yy = A * c * k * (1 - pinch * .20 * math.exp(-((abs(c) - .55) / .30) ** 2) * front ** .5 * w), B * s * k * .96
        dent = pinch * .026 * math.exp(-(x / (.020 + .010 * (yy > 0))) ** 2) * (1 - w ** 5)
        return (x, yy, .002 + zt - .012 * w ** 7 - dent)
    row = lambda fn: rows.append([fn(t) for t in th])
    row(lambda t: (A * .55 * math.cos(t), B * .55 * math.sin(t), .012))
    row(lambda t: (A * .985 * math.cos(t), B * .985 * math.sin(t), .012)); row(lambda t: brim_pt(t, 0, -.0015))
    for w in (.35, .7, .97): row(lambda t: brim_pt(t, w, -.0015))
    row(lambda t: brim_pt(t, 1.0, .0006))
    for w in (.97, .7, .35, .02): row(lambda t: brim_pt(t, w, .0022))
    mats = ["Ch_Lining", "Ch_Lining"] + [felt] * 8
    out = lambda t, u, e: (lambda p: (p[0] * (1 + e), p[1] * (1 + e * .8), p[2]))(crown_pt(t, u))
    ub = band / (crown * .92)
    row(lambda t: out(t, .02, .030)); row(lambda t: out(t, ub, .030)); row(lambda t: out(t, ub, .0))
    mats += [ribbon, ribbon, ribbon]
    for u in (.55, .75, .9, 1.0, 1.08, 1.22, 1.4, 1.6, 1.82): row(lambda t: crown_pt(t, u)); mats.append(felt)
    p = grid(rows, mats, cap0="Ch_Lining", cap1=felt, rule="hat", angle=60)
    bow = []
    for _ in range(1):                              # flat ribbon bow on the wearer's left
        for sgn in (-1, 1):
            q = []
            for a, b in ((0, .35), (.5, 1.0), (1, .75)):
                t = sgn * .24 * a
                x, yy, _ = out(t, ub * .5, .045 + .02 * a * (1 - a) * 4)
                q.append([(x, yy, band * (.5 + e * b * .5) + .001) for e in (-1, 1)] + [(x * .955, yy * .965, band * (.5 + e * b * .5) + .001) for e in (1, -1)])
            bow.append(grid(q if sgn > 0 else q[::-1], ribbon, cap0=ribbon, cap1=ribbon, rule="hat", angle=35, flip=False))
        x, yy, _ = out(0, ub * .5, .05)
        q = [[(x + .003, -.006, zz), (x + .003, .006, zz), (x - .008, .006, zz), (x - .008, -.006, zz)] for zz in (band * .14, band * .9)]
        bow.append(grid(q, ribbon, cap0=ribbon, cap1=ribbon, rule="hat", angle=35))
    M = Matrix.Translation((0, y, CHIN + z)) @ Matrix.Rotation(roll, 4, "Y") @ Matrix.Rotation(tilt, 4, "X")
    return [place(q, M) for q in [p] + bow]


def lathe(prof, mat, M=None, n=12, rule=None, angle=40):
    """prof (r, z) from bottom to top; mat a name or one per gap."""
    rows = [[(r * math.cos(2 * math.pi * k / n), r * math.sin(2 * math.pi * k / n), z) for k in range(n)] for r, z in prof]
    p = grid(rows, mat, rule=rule, angle=angle, cap0=mat if isinstance(mat, str) else mat[0], cap1=mat if isinstance(mat, str) else mat[-1])
    return place(p, M) if M else p


def tube(pts, r, mat, n=8, rule=None, closed=False):
    m = Mesh("t"); m.tube(pts, r, mat, n)
    return Part(m.v, m.f, mat, None, rule, 50)


def aim(at, d, up=(0, 0, 1)):
    """Matrix whose Z looks along d."""
    z = V(d).normalized(); x = V(up).cross(z)
    x = x.normalized() if x.length > 1e-4 else V((1, 0, 0))
    return Matrix.Translation(at) @ Matrix((x, z.cross(x), z)).transposed().to_4x4()


def peaked_cap(cloth, trim, z=.172, n=36, tilt=.03):
    A, B = .0835, .1055
    th = [2 * math.pi * k / n for k in range(n)]
    rows, mats = [], []
    def ringrow(a, b, zf, zb, mat, yo=0.0):
        rows.append([(a * math.cos(t), b * math.sin(t) + yo, zb + (zf - zb) * (.5 - .5 * math.sin(t)) ** 1.6) for t in th]); mats.append(mat)
    L, H = "Ch_Lining", .044
    ringrow(A * .5, B * .5, .012, .012, L); ringrow(A * .98, B * .98, .012, .012, L); ringrow(A * .985, B * .985, 0, 0, L)
    ringrow(A + .001, B + .001, 0, 0, trim); ringrow(A + .002, B + .002, H, H, trim)
    ringrow(A + .0045, B + .0045, H + .001, H + .001, trim); ringrow(A + .0045, B + .0045, H + .004, H + .004, cloth)
    ringrow(A + .012, B + .008, H + .022, H + .012, cloth, -.002); ringrow(A + .029, B + .017, H + .050, H + .022, cloth, -.004)
    ringrow(A + .0335, B + .0205, H + .0575, H + .0265, trim, -.004)
    ringrow(A + .0340, B + .0210, H + .0600, H + .0290, trim, -.004); ringrow(A + .0315, B + .0185, H + .0615, H + .0305, cloth, -.004)
    ringrow(A + .015, B + .004, H + .0600, H + .0285, cloth, -.004); ringrow(A * .60, B * .60, H + .0520, H + .0270, cloth, -.003); ringrow(A * .22, B * .22, H + .0450, H + .0290, cloth)
    out = [grid(rows, mats[1:], cap0=L, cap1=cloth, rule="hat", angle=48)]
    # visor: glossy crescent
    top, bot, K = [], [], 22
    for j, w in enumerate((0, .35, .7, .95, 1.0)):
        a, b = [], []
        for i in range(K + 1):
            u = -1 + 2 * i / K; t = -math.pi / 2 + u * 1.13
            wide = .050 * max(0, 1 - abs(u) ** 2.6) ** .7 * w
            c, s = math.cos(t), math.sin(t)
            x, yy = (A + .002) * c + wide * c * .35, (B + .002) * s - wide * .93
            zz = .009 - wide * .62 - 1.5 * wide * wide - 2.2 * x * x * (w)
            a.append((x, yy, zz + (.0028 if w < 1 else .0012))); b.append((x, yy, zz))
        top.append(a); bot.append(b)
    out.append(grid(top, "Ch_Leather", closed=False, rule="hat", angle=60, flip=True)); out.append(grid(bot, "Ch_Leather", closed=False, rule="hat", angle=60))
    out.append(Part(top[-1] + bot[-1], [(i, i + 1, K + 1 + i + 1, K + 1 + i) for i in range(K)][:], "Ch_Leather", None, "hat")); out[-1].f = [q[::-1] for q in out[-1].f]
    strap = [((A + .0055) * math.cos(t), (B + .0055) * math.sin(t), .0165 + .003 * math.cos(3 * t)) for t in np.linspace(-math.pi / 2 - 1.13, -math.pi / 2 + 1.13, 19)]
    out.append(tube(strap, .0042, "Ch_Leather", 6, "hat"))
    for s in (strap[0], strap[-1]):
        out.append(lathe([(.0075, 0), (.0075, .003), (.004, .0055)], "Ch_Brass", aim((s[0] * .99, s[1] * .99, s[2]), (s[0], s[1], 0)), 10, "hat"))
    # badge: eight-point shield, original
    pts, m = [], []
    for r, d in ((1.0, 0), (1.0, .0025), (.62, .0045), (.55, .0035), (.28, .0060)):
        pts.append([(.021 * r * (1.0 if k % 2 == 0 else .74) * math.cos(2 * math.pi * k / 16 + math.pi / 2), .026 * r * (1.0 if k % 2 == 0 else .74) * math.sin(2 * math.pi * k / 16 + math.pi / 2), d) for k in range(16)])
    out.append(place(grid(pts, ["Ch_Brass", "Ch_Brass", "Ch_Brass", "Ch_UniformTrim"], cap1="Ch_Brass", rule="hat", angle=25), aim((0, -(B + .0095), H + .022), (0, -1, -.30))))
    M = Matrix.Translation((0, .010, CHIN + z)) @ Matrix.Rotation(tilt, 4, "X")
    return [place(q, M) for q in out]


# ------------------------------------------------------------------------------------------------------- people
GUARD = {**FACE, "jaw": 1.10, "chin": 1.1, "brow": 1.12, "nosew": 1.16, "nose": .92, "lip": .72, "neck": 1.10, "lid": .75, "eye": .92, "fat": .55, "age": .7, "ear": 1.05}
DETECTIVE = {**FACE, "jaw": .97, "chin": 1.12, "nose": 1.12, "nosew": .95, "hook": 1.0, "lip": .74, "hollow": .35, "lid": .45, "eye": 1.12, "age": .7, "cheek": .96}
CITIZEN = {**FACE, "jaw": .98, "chin": .92, "brow": .92, "nose": 1.0, "nosew": 1.06, "lip": .80, "fat": .9, "lid": .45, "age": .5, "neck": 1.0}
WOMAN = {**FACE, "jaw": .70, "chin": .62, "brow": .56, "nose": .74, "nosew": .74, "lip": 1.0, "eye": 1.42, "lid": .10, "neck": .78, "cheek": .82, "browarch": 1.5, "ear": .74, "short": .012, "age": -1.2, "fat": .75}

# ---------------------------------------------------------------------------------------------------- skeleton
ELB, WRI = (.366, .034, 1.238), (.530, .006, 1.044)
JOINTS = {  # name: (parent, position); left side only, mirrored below
    "root": (None, (0, 0, 0)), "pelvis": ("root", (0, .012, .965)), "spine_01": ("pelvis", (0, .012, 1.055)), "spine_02": ("spine_01", (0, .018, 1.185)),
    "spine_03": ("spine_02", (0, .024, 1.325)), "neck_01": ("spine_03", (0, .024, 1.505)), "head": ("neck_01", (0, .012, 1.610)),
    "clavicle_l": ("spine_03", (.028, .010, 1.462)), "upperarm_l": ("clavicle_l", (.186, .020, 1.448)), "lowerarm_l": ("upperarm_l", ELB), "hand_l": ("lowerarm_l", WRI),
    "thigh_l": ("pelvis", (.092, .012, .925)), "calf_l": ("thigh_l", (.100, .000, .500)), "foot_l": ("calf_l", (.106, .024, .092)), "ball_l": ("foot_l", (.116, -.104, .022)),
}
_a = (V(WRI) - V(ELB)).normalized()                                   # hand frame (left handed): x along the arm, y thumb side, z back of hand
_t = V((0, -1, 0)); _t = (_t - _a * _t.dot(_a)).normalized()
HAND = Matrix.Translation(WRI) @ Matrix((_a, _t, _t.cross(_a))).transposed().to_4x4()
FINGERS = {"index": ((.092, .031, .002), .078, .10, .0094), "middle": ((.097, .0085, .004), .087, .02, .0097), "ring": ((.092, -.0140, .003), .080, -.06, .0092), "pinky": ((.083, -.0350, 0), .062, -.15, .0080)}


def finger_pts(k):
    b, L, sp, r = FINGERS[k]
    pts, a = [V(b)], .16
    for part in (.46, .30, .24):
        pts.append(pts[-1] + V((math.cos(a) * math.cos(sp), math.cos(a) * math.sin(sp), -math.sin(a))) * L * part); a += .20
    return pts


THUMB = [V((.022, .026, -.008)), V((.055, .052, -.016)), V((.086, .066, -.021)), V((.110, .071, -.025))]
for _k in FINGERS:
    _p = finger_pts(_k)
    JOINTS[_k + "_01_l"] = ("hand_l", tuple(HAND @ _p[0])); JOINTS[_k + "_02_l"] = (_k + "_01_l", tuple(HAND @ _p[1]))
JOINTS["thumb_01_l"] = ("hand_l", tuple(HAND @ THUMB[0])); JOINTS["thumb_02_l"] = ("thumb_01_l", tuple(HAND @ THUMB[1]))
for _k, (_p, _q) in list(JOINTS.items()):
    if _k.endswith("_l"):
        JOINTS[_k[:-1] + "r"] = (_p[:-1] + "r" if _p.endswith("_l") else _p, (-_q[0], _q[1], _q[2]))
COAT = ["f", "fl", "l", "bl", "b", "br", "r", "fr"]                      # clockwise from the front through the left side
COAT_Z = (.940, .680, .400)
for _i, _k in enumerate(COAT):
    _c, _s = math.cos(_i * math.pi / 4), math.sin(_i * math.pi / 4)
    JOINTS[f"coat_{_k}_01"] = ("pelvis", (.180 * _s, .012 - .135 * _c, COAT_Z[0])); JOINTS[f"coat_{_k}_02"] = (f"coat_{_k}_01", (.215 * _s, .012 - .175 * _c, COAT_Z[1]))
JOINTS["hat"] = ("head", (0, .010, CHIN + .176))
TAIL = {"head": (0, .012, 1.80), "hand_l": tuple(HAND @ V((.09, 0, 0))), "ball_l": (.122, -.180, .022), "hat": (0, .010, CHIN + .29), "root": (0, -.15, 0)}
for _k in FINGERS:
    TAIL[_k + "_02_l"] = tuple(HAND @ finger_pts(_k)[3])
TAIL["thumb_02_l"] = tuple(HAND @ THUMB[3])
for _i, _k in enumerate(COAT):
    TAIL[f"coat_{_k}_02"] = (.245 * math.sin(_i * math.pi / 4), .012 - .21 * math.cos(_i * math.pi / 4), COAT_Z[2])
for _k in [k for k in TAIL if k.endswith("_l") and not k.startswith("coat")]:
    TAIL[_k[:-1] + "r"] = (-TAIL[_k][0],) + TAIL[_k][1:]
MAIN = {"root": None, "pelvis": "spine_01", "spine_01": "spine_02", "spine_02": "spine_03", "spine_03": "neck_01", "neck_01": "head"}


def tail_of(b):
    if b in TAIL: return TAIL[b]
    kid = MAIN.get(b) or next(k for k, (p, _) in JOINTS.items() if p == b)
    return JOINTS[kid][1]


# -------------------------------------------------------------------------------------------------- weight rules
def ramps(t, bones, joints, widths):
    """Smooth hand-over from bone to bone along the scalar t."""
    st = [np.ones_like(t)] + [sstep(j - w, j + w, t) for j, w in zip(joints, widths)] + [np.zeros_like(t)]
    return {b: st[i] - np.minimum(st[i], st[i + 1]) for i, b in enumerate(bones)}


def rule_head(v):
    c = v[:, 2] + np.clip(-v[:, 1] - .028, 0, .05) * 1.3
    return ramps(c, ["spine_03", "neck_01", "head"], [1.500, 1.575], [.028, .034])


def rule_rigid(b):
    return lambda v: {b: np.ones(len(v))}


def rule_at(rule, at):
    """Every vertex takes the weights of one anchor point: small hard things stay rigid."""
    def g(v):
        return {b: np.repeat(w, len(v)) for b, w in rule(np.array([at], float)).items()}
    return g


def rule_skirt(v):
    x, y, z = v[:, 0], v[:, 1] - .012, v[:, 2]
    a = (np.arctan2(x / 1.2, -y) % (2 * math.pi)) / (math.pi / 4)
    i = np.floor(a).astype(int) % 8; t = a - np.floor(a); t = t * t * (3 - 2 * t)
    pel = sstep(.915, 1.010, z); low = sstep(COAT_Z[1] + .075, COAT_Z[1] - .075, z)
    W = {b: w * pel for b, w in ramps(z, ["pelvis", "spine_01", "spine_02"], [1.045, 1.165], [.05, .06]).items()}
    for k, name in enumerate(COAT):
        w = ((i == k) * (1 - t) + ((i + 1) % 8 == k) * t) * (1 - pel)
        W[f"coat_{name}_01"], W[f"coat_{name}_02"] = w * (1 - low), w * low
    return W


def rule_leg(v):
    s = "l" if v[:, 0].mean() > 0 else "r"
    z = v[:, 2]
    W = ramps(-z, ["pelvis", "thigh_" + s, "calf_" + s, "foot_" + s], [-.945, -.500, -.070], [.045, .062, .035])
    return W


def rule_shoe(v):
    s = "l" if v[:, 0].mean() > 0 else "r"
    y = v[:, 1] - .10 * (np.abs(v[:, 0]) - .115)
    b = sstep(-.080, -.128, y); c = sstep(.075, .125, v[:, 2])
    return {"foot_" + s: (1 - b) * (1 - c), "ball_" + s: b * (1 - c), "calf_" + s: c}


ARM_D = (V(ELB) - V(JOINTS["upperarm_l"][1])).normalized()
ARM_L = (V(ELB) - V(JOINTS["upperarm_l"][1])).length


def arm_u(ax, y, z):
    """Distance along the arm, 0 at the shoulder joint."""
    s = JOINTS["upperarm_l"][1]
    u = (ax - s[0]) * ARM_D.x + (y - s[1]) * ARM_D.y + (z - s[2]) * ARM_D.z
    w = ARM_L + (ax - ELB[0]) * _a.x + (y - ELB[1]) * _a.y + (z - ELB[2]) * _a.z
    return np.minimum(u, ARM_L) + np.maximum(w - ARM_L, 0)


def rule_body(torso, arm, skirt_below=None):
    """Trunk, clavicles and sleeves. torso / arm are the fields before they are fused."""
    def g(v):
        x, y, z = v.T
        ax = np.abs(x)
        W = ramps(z, ["pelvis", "spine_01", "spine_02", "spine_03", "neck_01"], [1.045, 1.165, 1.300, 1.520], [.05, .06, .06, .03])
        u = arm_u(ax, y, z)
        am = sstep(-.034, .036, torso(ax, y, z) - arm(ax, y, z)) * sstep(-.055, .045, u + .15 * np.maximum(0, 1.40 - z) * (ax < .2))
        cl = sstep(.050, .165, ax) * sstep(1.285, 1.430, z) * .75
        if skirt_below is not None:
            k = sstep(skirt_below + .03, skirt_below - .03, z) * (1 - am)
            S = rule_skirt(v)
            W = {b: w * (1 - k) for b, w in W.items()}
            for b, w in S.items(): W[b] = W.get(b, 0) + w * k
        W = {b: w * (1 - am) * (1 - cl) for b, w in W.items()}
        A = ramps(u, ["upperarm", "lowerarm", "hand"], [ARM_L, ARM_L + .254], [.050, .022])
        for s, m in (("_l", x >= 0), ("_r", x < 0)):
            W["clavicle" + s] = cl * (1 - am) * m
            for b, w in A.items(): W[b + s] = w * am * m
        return W
    return g


def rule_hand(v):
    s = "_l" if v[:, 0].mean() > 0 else "_r"
    q = v.copy(); q[:, 0] = np.abs(q[:, 0])
    M = np.array(HAND.inverted()); q = q @ M[:3, :3].T + M[:3, 3]
    ch = {k: finger_pts(k) for k in FINGERS}; ch["thumb"] = THUMB
    D, U = [], []
    for k, p in ch.items():
        best, uu = np.full(len(q), 9.0), np.zeros(len(q)); at = 0.0
        for i in range(3):
            a, d = np.array(p[i]), np.array(p[i + 1] - p[i]); L = np.linalg.norm(d); t = (q - a) @ d / L / L
            tc = np.clip(t, 0, 1); e = np.linalg.norm(q - a - tc[:, None] * d, axis=1)
            tu = np.where((i == 0) | (t > 0), t, 0) if i == 0 else tc
            m = e < best; best[m] = e[m]; uu[m] = (at + tu * L)[m]; at += L
        D.append(best); U.append(uu)
    D, U = np.array(D), np.array(U); w = np.argmin(D, 0)
    W, free = {}, np.ones(len(q))
    for i, (k, p) in enumerate(ch.items()):
        m = w == i; L = (p[1] - p[0]).length; wd = .010 if k != "thumb" else .016
        f1 = sstep(-wd + (.012 if k == "thumb" else .002), wd + (.012 if k == "thumb" else .002), U[i]) * m; f2 = sstep(L - .008, L + .008, U[i]) * m
        W[k + "_01" + s], W[k + "_02" + s] = f1 - np.minimum(f1, f2), np.minimum(f1, f2); free = free - f1
    lo = sstep(.004, -.030, q[:, 0])
    W["hand" + s], W["lowerarm" + s] = free * (1 - lo), free * lo
    return W


RULES = {"head": rule_head, "hat": rule_rigid("hat")}


def mirror(part):
    v = part.v * [-1, 1, 1]
    q = Part(v, [f[::-1] for f in part.f], part.m, None if part.n is None else part.n * [-1, 1, 1], None, part.angle)
    r = RULES.get(part.rule, part.rule)
    def g(w):
        W = r(w * [-1, 1, 1])
        sw = lambda b: b[:-1] + "r" if b.endswith("_l") else (b[:-1] + "l" if b.endswith("_r") else b)
        def co(b):
            if not b.startswith("coat_"): return sw(b)
            _, k, n = b.split("_"); return f"coat_{k.replace('l', '#').replace('r', 'l').replace('#', 'r')}_{n}"
        return {co(b): x for b, x in W.items()}
    q.rule = g if r not in (rule_leg, rule_shoe, rule_hand) else r
    return q


# ------------------------------------------------------------------------------------------------ hands and feet
def hand(mat, nail=None, tris=1900, slim=1.0):
    M = np.array(HAND.inverted())
    F = {k: finger_pts(k) for k in FINGERS}

    def loc(x, y, z):
        return [M[i, 0] * x + M[i, 1] * y + M[i, 2] * z + M[i, 3] for i in range(3)]

    def f(x, y, z):
        a, b, c = loc(x, y, z)
        w = slim
        d = chain(a, b, c, [(-.060, 0, 0), (-.004, 0, 0), (.020, 0, .001)], [.0275 * w, .0245 * w, .0235 * w], .01)
        d = smax(d, np.abs(c) - .0215 * w + .03 * np.clip(a, 0, .02), .012)
        for k, yy, ra, rb in (("index", .021, .0130, .0125), ("middle", .006, .0135, .0130), ("ring", -.009, .0130, .0120), ("pinky", -.021, .0125, .0108)):
            p = F[k][0]; d = smin(d, cap(a, b, c, (.018, yy, -.001), (p.x - .004, p.y * .97, p.z - .004), ra * w, rb * w), .012)
        d = smin(d, ell(a, b, c, (.040, .030, -.012), (.030, .0165 * w, .0150 * w), turn=.5), .014)      # ball of the thumb
        d = smin(d, ell(a, b, c, (.048, -.026, -.010), (.034, .0120 * w, .0120 * w)), .012)
        d = smax(d, -ell(a, b, c, (.060, .000, -.0245), (.030, .018, .0085)), .012)                      # palm hollow
        for k in F:
            p, r = F[k], FINGERS[k][3] * w
            e = chain(a, b, c, p, [r * 1.04, r * .98, r * .90, r * .80], .002)
            e = smin(e, ell(a, b, c, tuple(p[1] + V((0, 0, r * .35))), (r * .95, r * 1.02, r * .85)), .004)
            e = smin(e, ell(a, b, c, tuple(p[0] + V((-.002, 0, r * .55))), (r * 1.2, r * .95, r * .75)), .006)
            d = smin(d, e, .0050)
        r = .0118 * w
        e = chain(a, b, c, THUMB, [r * 1.3, r * 1.04, r * .98, r * .78], .003)
        d = smin(d, e, .0090)
        # what lies under the skin of the back: tendons that run to the knuckles, and two creases over each middle joint
        back = sstep(-.002, .006, c)
        for k, y0 in (("index", .008), ("middle", .003), ("ring", -.004), ("pinky", -.010)):
            p = F[k]; u = np.clip((a - .004) / (p[0].x - .004), 0, 1)
            d = d - .0013 * np.exp(-((b - (y0 + (p[0].y - y0) * u)) / .0026) ** 2) * back * sstep(.0, .3, u) * sstep(1.12, .9, a / p[0].x)
            t = (p[2] - p[1]).normalized(); g = (a - p[1].x) * t.x + (b - p[1].y) * t.y + (c - p[1].z) * t.z; near = np.exp(-(((a - p[1].x) ** 2 + (b - p[1].y) ** 2 + (c - p[1].z) ** 2) / .0135 ** 2) ** 2)
            d = d + .0006 * (np.exp(-((g - .0022) / .0011) ** 2) + np.exp(-((g + .0022) / .0011) ** 2)) * near * back
        return d

    def nails(x, y, z):
        a, b, c = loc(x, y, z)
        d = np.full(np.shape(a), 9.0)
        for k in list(F) + ["thumb"]:
            p, r = (THUMB, .0112) if k == "thumb" else (F[k], FINGERS[k][3])
            t = (p[3] - p[2]).normalized(); c0 = p[3] - t * r * .15 + V((0, 0, r)) * .75
            if k == "thumb": c0 = p[3] - t * .003 + V((-.1, .35, .9)).normalized() * r * .7
            d = np.minimum(d, ell(a, b, c, tuple(c0), (r * .85, r * .62, r * .5), turn=FINGERS[k][2] if k != "thumb" else .25))
        return d

    def dense(p):
        return .25 + .35 * sstep(.075, .10, loc(*p.T)[0])
    lo = np.array([.49, -.12, .80]); hi = np.array([.73, .07, 1.10])
    cut = lambda x, y, z: np.maximum(f(x, y, z), -(loc(x, y, z)[0] + .045))
    return [sculpt(cut, lo, hi, .0021, tris, mat, [(nails, nail)] if nail else [], dense, rule_hand, ne=.0010)]


def turn_out(part, a=.10):
    c, s = math.cos(a), math.sin(a); o = np.array([.106, .024, 0])
    q = part.v - o; part.v = np.stack([q[:, 0] * c - q[:, 1] * s, q[:, 0] * s + q[:, 1] * c, q[:, 2]], 1) + o
    return part


def sections(rows, mat, n=20, cx=.108, rule=None, angle=50, cap=True):
    """Loft along the foot: (y, half width, z low, z high, exponent, x shift), heel to toe."""
    P = []
    for y, hw, z0, z1, p, dx in rows:
        P.append([(cx + dx + hw * math.copysign(abs(math.cos(a)) ** (2 / p), math.cos(a)), y, (z0 + z1) / 2 + (z1 - z0) / 2 * math.copysign(abs(math.sin(a)) ** (2 / p), math.sin(a))) for a in (2 * math.pi * k / n for k in range(n))])
    return grid(P, mat, rule=rule, angle=angle, cap0=mat if cap else None, cap1=mat if cap else None)


def oxford(mat, n=20):
    up = [(.094, .012, .030, .052, 2, 0), (.090, .024, .020, .066, 2.4, 0), (.074, .033, .013, .086, 2.6, 0), (.045, .0365, .012, .108, 2.6, 0), (.012, .0365, .012, .112, 2.5, 0), (-.020, .0375, .012, .098, 2.4, .001), (-.052, .0415, .012, .080, 2.3, .003),
          (-.085, .0460, .012, .0665, 2.3, .005), (-.115, .0475, .012, .0585, 2.4, .006), (-.133, .0470, .012, .0550, 2.4, .006), (-.1345, .0485, .012, .0565, 2.4, .006), (-.155, .0445, .013, .0515, 2.4, .004), (-.176, .0350, .015, .0445, 2.4, .001), (-.190, .0210, .018, .0375, 2.3, -.002), (-.197, .0080, .022, .0310, 2, -.003)]
    so = [(.099, .016, .0, .021, 5, 0), (.092, .030, .0, .021, 5, 0), (.070, .0385, .0, .020, 6, 0), (.034, .0400, .0, .019, 6, 0), (.031, .0395, .0085, .0185, 6, 0), (-.010, .0385, .0085, .0175, 6, .001), (-.055, .0455, .0040, .0160, 6, .003), (-.085, .0510, .0, .0150, 6, .005), (-.118, .0525, .0, .0150, 6, .006), (-.155, .0490, .0030, .0165, 6, .004), (-.180, .0370, .0060, .0190, 5, .001), (-.196, .0210, .0085, .0215, 5, -.002), (-.203, .0070, .0110, .0230, 3, -.003)]
    out = [sections(up, mat, n, rule=rule_shoe), sections(so, "Ch_Sole", n, rule=rule_shoe, angle=35)]
    for i, y in enumerate((-.016, -.030, -.044)):                                         # laces
        z = [.1005, .0935, .0860][i]
        out.append(tube([(.108 - .013, y, z - .004), (.108, y - .002, z + .0005), (.108 + .013, y, z - .004)], .0021, mat, 5, rule_shoe))
    return [turn_out(p) for p in out]


def pump(mat, n=20):
    up = [(.078, .010, .056, .070, 2, 0), (.073, .021, .046, .082, 2.4, 0), (.056, .0275, .042, .084, 2.6, 0), (.030, .0285, .040, .078, 2.5, 0), (.000, .0290, .033, .070, 2.4, 0), (-.030, .0320, .022, .058, 2.4, .001), (-.060, .0370, .010, .049, 2.4, .003),
          (-.092, .0400, .005, .045, 2.4, .005), (-.120, .0375, .005, .041, 2.4, .004), (-.146, .0290, .006, .035, 2.3, .001), (-.163, .0170, .009, .029, 2.2, -.001), (-.171, .0060, .013, .023, 2, -.002)]
    so = [(.080, .010, .050, .055, 4, 0), (.072, .022, .043, .049, 4, 0), (.040, .029, .039, .045, 4, 0), (.000, .029, .030, .036, 4, 0), (-.030, .032, .017, .024, 4, .001), (-.060, .038, .003, .012, 4, .003), (-.092, .0415, .0, .008, 5, .005), (-.122, .0390, .0, .008, 5, .004), (-.150, .0300, .0015, .009, 4, .001), (-.168, .0160, .005, .012, 4, -.001), (-.175, .005, .009, .014, 3, -.002)]
    he = [[(.108 + w * math.copysign(abs(math.cos(a)) ** .7, math.cos(a)), y + d * math.copysign(abs(math.sin(a)) ** .7, math.sin(a)), z) for a in (2 * math.pi * k / 12 for k in range(12))] for z, w, y, d in ((0, .0125, .052, .0125), (.012, .0130, .053, .0125), (.030, .0170, .054, .0170), (.047, .0235, .052, .0240))]
    return [turn_out(p) for p in (sections(up, mat, n, rule=rule_shoe), sections(so, "Ch_Sole", n, rule=rule_shoe, angle=35), grid(he, mat, rule=rule_shoe, cap0="Ch_Sole", cap1=mat))]


def leg_tube(rows, mat, n=20, crease=0.0, folds=0.0, seed=0):
    """Rows (z, side radius, front radius, back radius). Follows the leg bones from the hip to the ankle."""
    H, K, A = (JOINTS[k][1] for k in ("thigh_l", "calf_l", "foot_l"))
    P, mats = [], []
    for z, rx, rf, rb in rows:
        t = (H[2] - z) / (H[2] - K[2]) if z > K[2] else 1 + (K[2] - z) / (K[2] - A[2])
        c = [H[i] + (K[i] - H[i]) * t if t < 1 else K[i] + (A[i] - K[i]) * (t - 1) for i in (0, 1)]
        row = []
        for k in range(n):
            a = 2 * math.pi * k / n; cs, sn = math.cos(a), math.sin(a)
            r = 1 + crease * math.exp(-(cs / .22) ** 2)
            kn = math.exp(-((z - .50) / .07) ** 2) * (1 if sn > 0 else .5) + 1.3 * math.exp(-((z - .16) / .07) ** 2) + .7 * math.exp(-((z - .84) / .06) ** 2)
            w = folds * kn * (math.sin(z * 150 + 2.2 * cs + 1.1 * sn + seed) + .5 * math.sin(z * 83 - 1.7 * cs + seed))
            row.append((c[0] + (rx + w) * cs, c[1] + ((rb if sn > 0 else rf) * r + w) * sn, z))
        P.append(row)
    return grid(P, mat, rule=rule_leg, angle=70, cap0="Ch_Lining", cap1=mat if isinstance(mat, str) else mat[-1])


def trousers(mat, w=1.0):
    zs = [.040, .0405, .0880, .0885] + list(np.linspace(.115, .92, 21))
    prof = lambda z: (spline(z, [.04, .12, .32, .50, .70, .92], [.062, .058, .063, .066, .080, .092]) * w, spline(z, [.04, .12, .32, .50, .70, .92], [.078, .064, .062, .070, .082, .095]) * w, spline(z, [.04, .12, .32, .50, .70, .92], [.070, .064, .074, .070, .086, .105]) * w)
    rows = []
    for i, z in enumerate(zs):
        a, b, c = [float(q) for q in prof(z)]; e = .0045 if i < 3 else 0
        rows.append((z, a - (.004 if i == 0 else 0) + e, b + e, c + e))
    left = leg_tube(rows, mat, 18, .055, .0032, 1)
    seat = sculpt(lambda x, y, z: smin(ell(x, y, z, (0, .015, .945), (.165 * w, .118, .080)), np.minimum(cap(x, y, z, (.088, .012, .92), (.090, .010, .80), .085 * w), cap(x, y, z, (-.088, .012, .92), (-.090, .010, .80), .085 * w)), .03), (-.21, -.15, .69), (.21, .17, 1.06), .012, 420, mat, rule=rule_seat)
    r = mirror(left)
    return [left, r, seat]


def rule_seat(v):
    k = sstep(.945, .86, v[:, 2]); s = sstep(-.035, .035, v[:, 0])
    return {"pelvis": 1 - k, "thigh_l": k * s, "thigh_r": k * (1 - s)}


def stockings(mat):
    zs = [.040, .055, .070, .085, .10, .12, .15, .19, .24, .29, .34, .39, .43, .46, .485, .505, .53, .56, .60, .66, .74, .82, .90]
    kz = [.04, .10, .14, .24, .34, .44, .50, .56, .70, .90]
    pr = [spline(np.array(zs), kz, r) for r in ([.026, .0285, .0300, .0430, .0510, .0480, .0500, .0540, .0660, .080], [.040, .0320, .0310, .0380, .0420, .0460, .0530, .0540, .0660, .080], [.036, .0360, .0370, .0560, .0700, .0560, .0480, .0580, .0700, .085])]
    left = leg_tube([(z, *[float(p[i]) for p in pr]) for i, z in enumerate(zs)], mat, 18)
    return [left, mirror(left)]


# ------------------------------------------------------------------------------------------------------ clothes
def cast(f, O, D, reach=.6):
    """March rays onto the outside of f; returns points and normals."""
    O, D = np.atleast_2d(np.asarray(O, float)), np.atleast_2d(np.asarray(D, float))
    D = np.broadcast_to(D / np.linalg.norm(D, axis=1, keepdims=True), O.shape)
    t = np.zeros(len(O))
    for _ in range(70):
        p = O + D * t[:, None]; t = np.minimum(t + np.clip(f(*p.T), -.02, .05) * .6, reach)
    p = O + D * t[:, None]
    return p, grad(f, p, .002)[0]


def cloth_grid(P, N, t, mat, rule, angle=42, sink=.005, edge=.35):
    """Lay a grid of surface points as cloth of thickness t (number or array) with closed, slightly rounded edges."""
    P, N = np.asarray(P, float), np.asarray(N, float); R, C = P.shape[:2]
    T = np.broadcast_to(np.asarray(t, float), (R, C)).copy()[..., None]
    top = P + N * T
    ringi = [(0, j) for j in range(C)] + [(i, C - 1) for i in range(1, R)] + [(R - 1, j) for j in range(C - 2, -1, -1)] + [(i, 0) for i in range(R - 2, 0, -1)]
    v = list(top.reshape(-1, 3)); f = [(i * C + j, i * C + j + 1, (i + 1) * C + j + 1, (i + 1) * C + j) for i in range(R - 1) for j in range(C - 1)]
    c = top.mean((0, 1)); base = len(v); n = len(ringi)
    for i, j in ringi:
        out = top[i, j] - top[min(max(i, 1), R - 2) if R > 2 else i, min(max(j, 1), C - 2) if C > 2 else j]
        L = np.linalg.norm(out); out = out / L if L > 1e-6 else out * 0
        v.append(P[i, j] + N[i, j] * T[i, j] * edge + out * min(.0015, T[i, j, 0] * .3))
    for i, j in ringi: v.append(P[i, j] - N[i, j] * sink)
    for k in range(n):
        k2 = (k + 1) % n; a, b = ringi[k], ringi[k2]
        ia, ib = a[0] * C + a[1], b[0] * C + b[1]
        f.append((ib, ia, base + k, base + k2)); f.append((base + k2, base + k, base + n + k, base + n + k2))
    v = np.array(v)
    q = f[0]; g = np.cross(v[q[1]] - v[q[0]], v[q[2]] - v[q[0]])
    k = max(range((R - 1) * (C - 1)), key=lambda k: np.linalg.norm(np.cross(v[f[k][1]] - v[f[k][0]], v[f[k][2]] - v[f[k][0]])))
    g = np.cross(v[f[k][1]] - v[f[k][0]], v[f[k][2]] - v[f[k][0]]); i, j = divmod(k, C - 1)
    if g @ N[i, j] < 0: f = [w[::-1] for w in f]
    return Part(v, f, mat, None, rule, angle)


def front_panel(f, rows, cols, t, mat, rule, back=False, sub=3, **kw):
    """rows: [(xa, za, xb, zb)] polylines in the front plane, resampled and laid on f. t: number or (ta, tb)."""
    rows = np.asarray(rows, float)
    if sub > 1:
        R = [rows[i] + (rows[i + 1] - rows[i]) * k / sub for i in range(len(rows) - 1) for k in range(sub)] + [rows[-1]]; rows = np.array(R)
    u = np.linspace(0, 1, cols)
    X = rows[:, 0:1] * (1 - u) + rows[:, 2:3] * u; Z = rows[:, 1:2] * (1 - u) + rows[:, 3:4] * u
    O = np.stack([X, np.full_like(X, .45 if back else -.45), Z], -1).reshape(-1, 3)
    P, N = cast(f, O, (0, -1 if back else 1, 0))
    T = t if np.isscalar(t) else (np.interp(np.linspace(0, 1, len(X)), *t)[:, None] * np.ones(X.shape) if isinstance(t, list) else np.broadcast_to(t[0] * (1 - u) + t[1] * u, X.shape))
    return cloth_grid(P.reshape(*X.shape, 3), N.reshape(*X.shape, 3), T, mat, rule, **kw)


def top_panel(f, pts, w, t, mat, rule, cols=3):
    """Strap laid from above along pts [(x, y)], width w."""
    pts = np.asarray(pts, float); d = np.gradient(pts, axis=0); d /= np.linalg.norm(d, axis=1, keepdims=True)
    sd = np.stack([-d[:, 1], d[:, 0]], 1); W = np.broadcast_to(w, len(pts))
    O = np.array([[(*(p + n * ww * (k / (cols - 1) - .5)), 1.75) for k in range(cols)] for p, n, ww in zip(pts, sd, W)]).reshape(-1, 3)
    P, N = cast(f, O, (0, 0, -1)); return cloth_grid(P.reshape(len(pts), cols, 3), N.reshape(len(pts), cols, 3), t, mat, rule)


def girdle(f, M, half, t, mat, rule, n=36, reach=.42, wave=None):
    """Closed band laid round f in the XY plane of M."""
    M = np.array(M); rows = []
    th = np.arange(n) * 2 * math.pi / n; d = np.stack([np.cos(th), np.sin(th), 0 * th], 1)
    for h, e in ((-half, -.004), (-half, t * .6), (-half + .002, t), (half - .002, t), (half, t * .6), (half, -.004)):
        o = d * reach + [0, 0, 1] * np.full((n, 1), h)
        if wave is not None: o[:, 2] += wave(th)
        P, N = cast(f, o @ M[:3, :3].T + M[:3, 3], -d @ M[:3, :3].T); rad = -(-d @ M[:3, :3].T)
        rows.append(P + rad * e)
    return grid(rows, mat, rule=rule, angle=50)


def button(f, x, z, r, mat, rule, h=.0045, lift=0.0, n=10, back=False):
    P, N = cast(f, [(x, .45 if back else -.45, z)], (0, -1 if back else 1, 0)); p = P[0] + N[0] * lift
    return lathe([(r, -.003), (r, h * .55), (r * .78, h), (r * .62, h * .8)], mat, aim(p, N[0]), n, rule_at(rule, p), 35)


def frame_buckle(p, nrm, w, h, mat, rule, up=(0, 0, 1)):
    M = aim(p, nrm, up); q = [(-w, -h), (w, -h), (w, h), (-w, h), (-w, -h)]; out = []
    for i in range(4):
        a, b = V((*q[i], .003)), V((*q[i + 1], .003)); d = (b - a).normalized() * .0028
        out.append(tube([M @ (a - d), M @ (b + d)], .0034, mat, 6, rule))
    out.append(tube([M @ V((-w, 0, .0045)), M @ V((w * 1.05, 0, .0065))], .0022, mat, 5, rule)); return out


class Body:
    """Trunk and sleeves as one field. st: rows (z, half width, front depth, back depth)."""

    def __init__(self, st, yc=.012, sleeve=(.071, .058, .050), pad=.050, vneck=None, bust=0.0, end=.262, hem=None, folds=1.0, cut=None, blouse=0.0, gather=1.05, cuff=0.0):
        self.st = np.array(st, float); self.yc, self.sl, self.pad, self.v, self.bust, self.end, self.hem, self.fo, self.cut = yc, sleeve, pad, vneck, bust, ARM_L + end, hem, folds, cut
        self.blouse, self.gather, self.cuff = blouse, gather, cuff
        S = JOINTS["upperarm_l"][1]; self.S = S

    def torso(self, x, y, z):
        ax = np.abs(x); st = self.st; q = y - self.yc
        a, bf, bb = (spline(z, st[:, 0], st[:, i]) for i in (1, 2, 3))
        b = np.where(q < 0, bf, bb); p = 2.35
        r = ((ax / a) ** p + (np.abs(q) / b) ** p) ** (1 / p)
        d = (r - 1) * (np.minimum(a, b) * .45 + .55 * np.where(ax / a > np.abs(q) / b, a, b)) * .92
        d = np.maximum(d, z - st[-1, 0]); d = np.maximum(d, st[0, 0] - z)
        if self.bust:
            e = ell(ax, y, z, (.070, self.yc - .088, 1.285), (.062, .052 * self.bust, .062)); d = smin(d, e, .050)
        sh = cap(ax, y, z, (.040, .024, 1.490), (.190, .021, 1.444), .036, self.pad)
        d = smin(d, sh, .045)
        d = smax(d, -ell(ax, y, z, (.150, self.yc - .155, 1.415), (.060, .040, .070)), .05)                      # hollow inside the shoulder
        if self.blouse: d = d - self.blouse * np.exp(-((z - self.gather - .055) / .040) ** 2)
        if self.fo:
            g = np.exp(-((z - self.gather) / .06) ** 2); an = np.arctan2(x / 1.3, -q)
            d = d - self.fo * .0042 * g * np.sin(an * 17 + 3 * np.sin(z * 30))
            d = d - self.fo * .0040 * np.exp(-((ax - .155) / .05) ** 2 - ((z - 1.30) / .10) ** 2) * np.sin((ax * .8 + z) * 125 + 2 * np.sign(q))
            d = d - self.fo * .0030 * sstep(.02, .10, q) * np.exp(-((z - 1.22) / .10) ** 2) * np.sin((z - .5 * ax) * 95)
        return d

    def arm(self, x, y, z):
        ax = np.abs(x); r0, r1, r2 = self.sl; e = tuple(V(WRI) + V(_a) * .05); r3 = r2 - .001
        d = chain(ax, y, z, [self.S, ELB, e], [r0, r1, r3], .022)
        if self.fo:
            u = arm_u(ax, y, z); inn = np.clip((-y + .02) / .05, -1, 1)
            d = d - self.fo * .0042 * np.exp(-((u - ARM_L) / .055) ** 2) * np.sin((u + .010 * inn) * 190 + 1.2 * inn) * (.55 + .45 * inn)
            d = d - self.fo * .0024 * np.exp(-((u - self.end + .085) / .04) ** 2) * np.sin((u + .15 * y) * 170 + ax * 60)
            d = d - self.fo * .0030 * np.exp(-((u - .09) / .06) ** 2) * np.sin((u - .35 * y) * 105)
        return d

    def solid(self, x, y, z):
        return smin(self.torso(x, y, z), self.arm(x, y, z), .030)

    def __call__(self, x, y, z):
        d = self.solid(x, y, z); ax = np.abs(x); u = arm_u(ax, y, z)
        if self.v is not None:                                             # neck opening sits a little deeper than the coat
            top, w, bot = self.v
            k = np.maximum(ax - w * np.clip((z - bot) / (top - bot), 0, 1.3), bot - z)
            d = d + .009 * sstep(.004, -.004, k) * (y < 0)
        if self.cuff:
            d = d - self.cuff * sstep(self.end - .070, self.end - .066, u) * (ax > .3)
        d = np.where(ax > .30, smax(d, u - self.end, .003), d)
        e0 = tuple(V(WRI) - V(_a) * .02); e1 = tuple(V(WRI) + V(_a) * .10)
        d = smax(d, -cap(ax, y, z, e0, e1, self.sl[2] - .0105), .003)
        if self.hem:
            st = self.st; q = y - self.yc; a, b = (spline(z, st[:, 0], st[:, i]) for i in (1, 2))
            hol = ((ax / (a - .010)) ** 2.35 + (np.abs(q) / (b - .010)) ** 2.35) ** (1 / 2.35) - 1
            d = smax(d, -np.maximum(hol * .12, z - .955), .003); d = smax(d, self.hem - z, .003)
            if self.cut is not None: d = smax(d, -self.cut(x, y, z), .003)
        return d

    def rule(self, skirt_below=None):
        return rule_body(self.torso, self.arm, skirt_below)

    def mesh(self, mat, tris, h=.0062, zlo=None, regions=(), dense=None):
        z0 = zlo if zlo is not None else (self.hem - .02 if self.hem else self.gather - .045)
        f = self if zlo is None and self.hem else (lambda x, y, z: np.maximum(self(x, y, z), z0 + .01 - z))
        return sculpt(f, (-.62, -.20, z0), (.62, .22, 1.58), h, tris, mat, regions, dense, self.rule(.985 if self.hem else None), ne=.0022)


class Skirt:
    """Coat tails: a wrapped sheet from the belt to the hem with real front overlap, lining and folds."""

    def __init__(self, body, ztop, zhem, mid, hem, overlap=.42, flare=.013, nfold=9, seed=0, yc=.012, thick=.0065, bell=.35):
        self.b, self.z0, self.z1, self.mid, self.hem, self.ov, self.fl, self.nf, self.sd, self.yc, self.th, self.bell = body, ztop, zhem, mid, hem, overlap, flare, nfold, seed, yc, thick, bell
        ph = np.linspace(0, 2 * math.pi, 73); d = np.stack([np.sin(ph), -np.cos(ph), 0 * ph], 1)
        P, _ = cast(body.torso, d * .45 + [0, yc, ztop], -d); self.ph, self.rt = ph, np.linalg.norm(P[:, :2] - [0, yc], axis=1)

    def point(self, ph, z, off=0.0):
        ph, z = np.broadcast_arrays(np.asarray(ph, float), np.asarray(z, float))
        t = (self.z0 - z) / (self.z0 - self.z1); rt = np.interp(ph % (2 * math.pi), self.ph, self.rt)
        s, c = np.sin(ph), -np.cos(ph)
        def rad(q):
            b = np.where(c < 0, q[1], q[2]); return (np.abs(s / q[0]) ** 2.2 + np.abs(c / b) ** 2.2) ** (-1 / 2.2)
        k = sstep(0, self.bell, t); r = rt * (1 - k) + rad(self.mid) * k; h = np.clip((t - self.bell * .6) / (1 - self.bell * .6), 0, 1); r = r + (rad(self.hem) - rad(self.mid)) * h ** 1.15
        fo = np.sin(self.nf * ph + self.sd + 1.4 * np.sin(2 * ph + self.sd)) * .7 + .3 * np.sin((2 * self.nf + 1) * ph + 2.1 * self.sd)
        r = r + self.fl * fo * h ** .8 * (.35 + .65 * np.abs(s) ** .5 + .3 * (c > 0)) + .0030 * np.sin(17 * ph) * np.exp(-((t - .06) / .10) ** 2) + off
        return np.stack([r * s, self.yc + r * c, z], -1)

    def mesh(self, mat, lining, n=62, m=11, rule=rule_skirt):
        ov = self.ov; ph = np.linspace(ov, -ov - 2 * math.pi, n); s = np.linspace(0, 1, n)
        z = self.z0 + (self.z1 - self.z0) * np.linspace(0, 1, m) ** .9
        lay = .0085 * sstep(.70, .97, s) - .0045 * sstep(.25, .05, s)
        PH, Z = np.meshgrid(ph, z); O = self.point(PH, Z, lay[None, :]); I = self.point(PH, Z, lay[None, :] - self.th)
        E = self.point(PH[-1], Z[-1] - .0015, lay - self.th * .5)[None]
        rows = np.concatenate([I[:, :], E, O[::-1]])
        g = grid(rows, [lining] * (m - 1) + [mat] * (m + 1), closed=False, rule=rule, angle=60)
        g.f = [q[::-1] for q in g.f] if self._inward(g) else g.f
        # front edges
        R = rows.shape[0]
        for col, fl in ((0, False), (n - 1, True)):
            for i in range(m - 1):
                a, b, c, d = i * n + col, (i + 1) * n + col, (R - 2 - i) * n + col, (R - 1 - i) * n + col
                q = (a, b, c, d) if fl else (d, c, b, a); g.f.append(q); g.m.append(mat)
        return g

    def _inward(self, g):
        i = max(range(len(g.f)), key=lambda k: g.v[list(g.f[k])][:, 2].mean() - 9 * (g.m[k] == g.m[0]))
        a, b, c = g.v[list(g.f[i][:3])]; n = np.cross(b - a, c - a); p = g.v[list(g.f[i])].mean(0) - [0, self.yc, 0]
        return n[0] * p[0] + n[1] * p[1] < 0

    def patch(self, rows, cols, t, mat, rule=rule_skirt, off=.0085, **kw):
        """rows: (phi a, z a, phi b, z b)."""
        rows = np.asarray(rows, float); u = np.linspace(0, 1, cols)
        PH = rows[:, 0:1] * (1 - u) + rows[:, 2:3] * u; Z = rows[:, 1:2] * (1 - u) + rows[:, 3:4] * u
        P = self.point(PH, Z, off); N = np.cross(self.point(PH + .01, Z, off) - self.point(PH - .01, Z, off), self.point(PH, Z + .004, off) - self.point(PH, Z - .004, off))
        N /= np.linalg.norm(N, axis=-1, keepdims=True); return cloth_grid(P, N, t, mat, rule, **kw)

    def button(self, ph, z, r, mat, off=.0085):
        P = self.point(ph, z, off); N = np.cross(self.point(ph + .01, z, off) - self.point(ph - .01, z, off), self.point(ph, z + .004, off) - self.point(ph, z - .004, off)); N /= np.linalg.norm(N)
        return lathe([(r, -.003), (r, .0025), (r * .78, .0045), (r * .62, .0036)], mat, aim(P, N), 10, rule_at(rule_skirt, P), 35)


def fall_collar(f, mat, rule, top=(1.548, 1.520), edge=((0, 1.470), (1.57, 1.496), (2.35, 1.462)), gap=.30, neck=(.064, .068), yc=.020, t=.005, n=29, puff=.010, free=None):
    """Turned-down collar. Angles run from the back (0) to the front (pi). edge: (angle, height) of the outer rim on the coat."""
    a = np.linspace(-(math.pi - gap), math.pi - gap, n); aa = np.abs(a)
    d = np.stack([np.sin(a), np.cos(a), 0 * a], 1)
    ed = np.asarray(edge, float); last = ed[-1, 0]
    amax = math.pi - gap; ze = spline(np.minimum(aa, amax), list(ed[:-1, 0]) + [amax], list(ed[:-1, 1]) + [ed[-1, 1]])
    ae = a * np.where(aa > .1, 1 - (1 - last / amax) * sstep(1.2, amax, aa), 1); de = np.stack([np.sin(ae), np.cos(ae), 0 * ae], 1)
    c = np.array([0, yc, 0]); zt = top[0] + (top[1] - top[0]) * sstep(.5, amax, aa)
    el = np.array([neck[0], neck[1], 0])
    P, N = cast(f, de * .45 + c + ze[:, None] * [0, 0, 1], -de); rim = P + N * .004
    if free:                                                              # small collar: rim hangs off the neck, only the points reach the chest
        k = sstep(free[1], amax, aa)[:, None]; q = c + d * (el + free[0]) + ze[:, None] * [0, 0, 1]; q[:, 2] = (1 - k[:, 0]) * (zt - free[2]) + k[:, 0] * ze
        rim = q * (1 - k) + rim * k; N = d * (1 - k) + N * k
    inn = c + d * el + zt[:, None] * [0, 0, 1]
    base = c + d * (el + .002) + (zt - .050)[:, None] * [0, 0, 1]
    rows = [base, inn, inn + d * .004 + [0, 0, .0035], inn + d * .010 + [0, 0, .0015]]
    st = rows[-1]
    for k in (.3, .55, .8, 1.0):
        q = st + (rim - st) * k; g, _ = grad(f, q, .002); q = q + d * puff * math.sin(math.pi * k) * .9
        dd = f(*q.T); q = q + g * np.maximum(0, .0055 + t * .5 - dd)[:, None]; rows.append(q)
    rows.append(rows[-1] - N * t * .9 + (st - rim) * .02); q = st + (rim - st) * .5; rows.append(rows[6 - 1] - d * t * 1.2)
    P = np.array(rows); g = grid(P, mat, closed=False, rule=rule, angle=55)
    R, k = P.shape[0], n
    for col, fl in ((0, False), (n - 1, True)):
        q = [i * n + col for i in range(2, R)]; g.f.append(tuple(q if not fl else q[::-1])); g.m.append(mat)
    fi = 5 * (n - 1) + n // 2; A, B, C = g.v[list(g.f[fi][:3])]
    if np.cross(B - A, C - A) @ d[n // 2] < 0: g.f = [w[::-1] for w in g.f]
    return g


def stand_collar(mat, rule, zb=(1.505, 1.470), zt=(1.602, 1.560), r0=(.067, .066), r1=(.088, .088), gap=.42, yc=.018, t=.0055, n=27, point=.020):
    """Turned-up coat collar, open at the front."""
    amax = math.pi - gap; a = np.linspace(-amax, amax, n); aa = np.abs(a); d = np.stack([np.sin(a), np.cos(a), 0 * a], 1); f = sstep(.6, amax, aa)
    lo, hi = zb[0] + (zb[1] - zb[0]) * f, zt[0] + (zt[1] - zt[0]) * f; rows = []
    for k, off in [(q, 0) for q in (0, .35, .7, 1)] + [(1.02, t * .5)] + [(q, t) for q in (1, .7, .35, 0)]:
        fl = k ** 1.5; rr = np.array([r0[0] + (r1[0] - r0[0]) * fl, r0[1] + (r1[1] - r0[1]) * fl, 0]) + off
        p = d * rr + [0, yc, 0]; p[:, 1] -= point * sstep(1.9, amax, aa) * k; p[:, 0] *= 1 + .10 * sstep(1.9, amax, aa) * k; p[:, 2] = lo + (hi - lo) * k; rows.append(p)
    P = np.array(rows); g = grid(P, mat, closed=False, rule=rule, angle=55); R = len(rows)
    for col, fl in ((0, False), (n - 1, True)):
        for i in range(3):
            q = (i * n + col, (i + 1) * n + col, (R - 2 - i) * n + col, (R - 1 - i) * n + col); g.f.append(q if not fl else q[::-1]); g.m.append(mat)
        q = (3 * n + col, 4 * n + col, 5 * n + col); g.f.append(q if not fl else q[::-1]); g.m.append(mat)
    A, B, C = g.v[list(g.f[6 * (n - 1) + n // 2][:3])]
    if np.cross(B - A, C - A) @ d[n // 2] < 0: g.f = [w[::-1] for w in g.f]
    return g


def rule_collar(v):
    k = sstep(1.50, 1.62, v[:, 2]) * .5
    return {"spine_03": 1 - k, "neck_01": k}


def shirt_and_tie(B, shirt, tie, rule):
    top, w, bot = B.v
    out = [front_panel(B, [(-w * k + .001, z, w * k - .001, z) for k, z in ((.06, bot), (.5, (top + bot) / 2), (1, top), (1.12, top + .02))], 9, .0018, shirt, rule)]
    out.append(front_panel(B, [(-.012, bot - .01, .012, bot - .01), (-.024, bot + .03, .024, bot + .03), (-.021, (top + bot) / 2, .021, (top + bot) / 2), (-.0125, top - .032, .0125, top - .032)], 5, [(0, .25, .5, 1), (.0032, .0036, .0070, .0080)], tie, rule))
    P, N = cast(B, [(0, -.45, top - .018)], (0, 1, 0)); c = P[0]
    def knot(x, y, z):                                                       # a four-in-hand: broad above, narrow below, one fold across it
        u, w = (y - c[1] + .0045), z - c[2]
        d = smax(np.abs(x) - (.0105 + .20 * (w + .004)), np.abs(w) - .0135, .004)
        d = smax(d, np.sqrt(u ** 2 + (x * .42) ** 2) - .0088, .004)
        return d + .0010 * np.exp(-((w - .35 * x + .002) / .0016) ** 2)
    out.append(sculpt(knot, (-.03, c[1] - .03, c[2] - .03), (.03, c[1] + .02, c[2] + .03), .0022, 260, tie, rule=rule))
    under = lambda x, y, z: B.solid(x, y, z) + .009                          # one level below the coat, so lapels cut it off cleanly
    out.append(fall_collar(under, shirt, rule_collar, top=(1.553, 1.522), edge=((0, 1.512), (1.57, 1.512), (2.62, 1.462)), gap=.20, neck=(.0630, .0650), yc=.021, t=.003, n=23, puff=.002, free=(.0085, 1.7, .034)))
    return out


LAPEL = [(.000, 1.335, .010, 1.327), (.016, 1.378, .066, 1.372), (.030, 1.418, .112, 1.408), (.0385, 1.445, .124, 1.446), (.047, 1.472, .086, 1.462)]


def lapels(f, rows, mat, rule, t=(.0065, .0085), over=True):
    a = front_panel(f, rows, 6, t, mat, rule); b = mirror(front_panel(f, rows, 6, tuple(q * .75 for q in t), mat, rule)); b.rule = rule
    return [a, b]


def wrist_frame(u):
    """Frame on the forearm axis, u metres before the end of the forearm bone."""
    return aim(tuple(V(WRI) - V(_a) * u), tuple(_a), (0, -1, 0))


def pair(p):
    return [p, mirror(p)]


def trench_coat(cloth, trim, lining, horn="Ch_Horn", plain=False):
    B = Body([(.99, .172, .122, .118), (1.05, .163, .116, .108), (1.16, .176, .128, .120), (1.28, .190, .139, .131), (1.38, .184, .124, .128), (1.44, .150, .100, .112), (1.50, .098, .072, .084), (1.535, .070, .058, .062)], vneck=(1.50, .052, 1.335), blouse=.010, sleeve=(.065, .056, .050), pad=.046)
    R = B.rule(); out = [B.mesh(cloth, 4600)]
    S = Skirt(B, 1.052, .405, (.196, .148, .152), (.250, .214, .226), seed=1, flare=.021)
    out.append(S.mesh(cloth, lining))
    out += shirt_and_tie(B, "Ch_Shirt", "Ch_TieDark", R)
    out.append(front_panel(B, [(-.078, 1.040, .05, 1.040), (-.078, 1.12, .05, 1.12), (-.074, 1.20, .05, 1.20), (-.055, 1.262, .05, 1.262), (.004, 1.330, .05, 1.330)], 7, (.0060, .0004), cloth, R, sub=2))
    out += lapels(B, LAPEL, cloth, R)
    out.append(fall_collar(B, trim, rule_collar, top=(1.545, 1.508), edge=((0, 1.480), (1.57, 1.496), (2.48, 1.458)), gap=.58, neck=(.0670, .0690), t=.004, n=25, puff=.007, free=(.028, 1.45, .050)) if plain else stand_collar(cloth, rule_collar))
    if plain:
        for z in (1.250, 1.150):
            for x in (-.050, .062): out.append(button(B, x, z, .0115, horn, R, lift=.006 if x < 0 else .001))
        M = Matrix.Translation((0, .012, 1.050)); bf = lambda x, y, z: B.torso(x, y, z) - .010
        out.append(girdle(bf, M, .0225, .0045, trim, R, 32)); P, N = cast(bf, [(.0, -.45, 1.050)], (0, 1, 0)); out += frame_buckle(P[0] + N[0] * .0045, N[0], .020, .029, horn, rule_at(R, P[0]))
        return out, B
    # gun flap over the right breast, epaulettes, buttons
    out.append(front_panel(B, [(-.060, 1.292, -.150, 1.285), (-.080, 1.345, -.170, 1.335), (-.100, 1.400, -.180, 1.390), (-.085, 1.448, -.170, 1.445)], 6, .0045, cloth, R))
    e = top_panel(B, [(x, .022 + .004 * k) for k, x in enumerate((.088, .105, .130, .160, .190, .212))], [.010, .034, .040, .044, .050, .052], .0048, cloth, R); out += pair(e)
    P, N = cast(B, [(.104, .023, 1.75)], (0, 0, -1)); out += pair(lathe([(.0080, 0), (.0080, .0062), (.006, .0085)], horn, aim(P[0], N[0]), 10, rule_at(R, P[0])))
    for z in (1.255, 1.150):
        for x in (-.058, .066): out.append(button(B, x, z, .0115, horn, R, lift=.006 if x < 0 else .001))
    for x in (-.115, .105): out.append(button(B, x, 1.350 if x < 0 else 1.330, .0115, horn, R, lift=.005 if x < 0 else .0088))
    for z in (.955, .850):
        for ph in (-.30, .36): out.append(S.button(ph, z, .0115, horn, off=.0088 if ph < 0 else .0088))
    out += [S.patch([(.62, .800, .82, .800), (.66, .860, .86, .860), (.70, .925, .90, .925)], 4, .0045, cloth, off=0), S.patch([(-.82, .800, -.62, .800), (-.86, .860, -.66, .860), (-.90, .925, -.70, .925)], 4, .0045, cloth, off=0)]
    # belt, buckle, loose end, loops
    bf = lambda x, y, z: B.torso(x, y, z) - .010
    M = Matrix.Translation((0, .012, 1.050)); out.append(girdle(bf, M, .0225, .0045, trim, R, 36))
    P, N = cast(bf, [(.012, -.45, 1.050)], (0, 1, 0)); out += frame_buckle(P[0] + N[0] * .0045, N[0], .020, .029, "Ch_Horn", rule_at(R, P[0]))
    P, N = cast(bf, [(.026, -.45, 1.050)], (0, 1, 0)); p = P[0] + N[0] * .009
    g = []
    for u, dx, dy, dz in ((0, 0, .0, 0), (.3, .030, -.006, -.018), (.65, .046, -.016, -.075), (1, .055, -.026, -.140)):
        g.append([(p[0] + dx + sx * (.021 * (.6 if u < .2 else .75)), p[1] + dy - e, p[2] + dz + sx * .021 * (1 - u) * .3) for sx, e in ((-1, 0), (1, 0), (1, -.004), (-1, -.004))])
    q = grid(g, trim, rule=rule_at(rule_skirt, (p[0] + .04, p[1], .99)), angle=40, cap0=trim, cap1=trim); q.f = [w[::-1] for w in q.f] ; out.append(fix_out(q))
    for a in (.95, 2.2): out += pair(loop_at(bf, a, 1.050, .034, trim, R))
    # sleeve straps
    F = wrist_frame(.035); s = girdle(B, F, .014, .0045, trim, R, 20, .12); out += pair(s)
    P, N = cast(B, [tuple(F @ V((.0, .12, 0)))], tuple(F.to_3x3() @ V((0, -1, 0)))); out += pair(lathe([(.0085, 0), (.0085, .007), (.006, .009)], horn, aim(P[0], N[0]), 9, rule_at(R, P[0])))
    return out, B


def fix_out(p):
    """Flip a small closed part whose signed volume is negative."""
    vol = sum(np.dot(p.v[q[0]], np.cross(p.v[q[i]], p.v[q[i + 1]])) for q in p.f for i in range(1, len(q) - 1))
    if vol < 0: p.f = [q[::-1] for q in p.f]
    return p


def loop_at(f, a, z, half, mat, rule, w=.008, t=.0085, yc=.012):
    """Belt loop at angle a from the front."""
    rows = []
    for zz in (z - half, z - half + .004, z + half - .004, z + half):
        rows.append([np.array([math.sin(a + e), -math.cos(a + e), 0]) * .45 + [0, yc, zz] for e in (-w / .16, w / .16)])
    O = np.array(rows).reshape(-1, 3); c = np.array([0, yc, 0]); D = c - O; D[:, 2] = 0
    P, N = cast(f, O, D); return cloth_grid(P.reshape(4, 2, 3), N.reshape(4, 2, 3), np.array([.001, t, t, .001])[:, None], mat, rule_at(rule, P.mean(0)), angle=35)


def cull(part, field, depth=.0025):
    """Drop triangles buried under another surface."""
    b = field(*part.v.T) < -depth; keep = [i for i, q in enumerate(part.f) if not all(b[k] for k in q)]
    part.f, part.m = [part.f[i] for i in keep], [part.m[i] for i in keep]


def person(P, skin, lip, hairmat, iris, hair, hat, coat, hands, legs, shoes, cuff=None, headtris=4400, **kw):
    hd = head(P, skin, lip, hairmat, iris, headtris, **kw); cull(hd[0], hair[0].field); out = hd + hair + hat + coat
    for q in hands + shoes + (shirt_cuff(cuff) if cuff else []): out += pair(q)
    return out + legs


def detective(crowd=False):
    P = DETECTIVE; hs = dict(side=.0095, top=.017) if crowd else {}
    return person(P, "Ch_Skin", "Ch_Lip", "Ch_HairDark", "Ch_IrisBrown", [hair_short(P, "Ch_HairDark", 1100, **hs)], fedora("Ch_Felt", "Ch_Ribbon", tilt=.05, roll=.05, brim=.067, snap_front=.028),
                  trench_coat("Ch_Trench", "Ch_TrenchTrim", "Ch_Lining")[0], hand("Ch_Skin", "Ch_Nail", 2000), trousers("Ch_Trouser"), oxford("Ch_LeatherBrown", 16), "Ch_Shirt")


def uniform_coat(cloth, trim, lining, metal="Ch_Brass"):
    B = Body([(.99, .182, .135, .124), (1.05, .176, .134, .116), (1.16, .188, .143, .126), (1.28, .200, .146, .136), (1.38, .194, .130, .132), (1.44, .158, .105, .116), (1.50, .104, .076, .088), (1.535, .074, .062, .066)],
             sleeve=(.069, .058, .052), pad=.049, blouse=.007, folds=.85, cuff=.0035)
    R = B.rule(); out = [B.mesh(cloth, 4600)]
    S = Skirt(B, 1.052, .520, (.206, .158, .158), (.252, .208, .222), overlap=.46, seed=2.4, nfold=8, flare=.016)
    out.append(S.mesh(cloth, lining, 44, 9))
    out.append(front_panel(B, [(-.086, 1.040, .05, 1.040), (-.090, 1.16, .05, 1.16), (-.096, 1.30, .05, 1.30), (-.098, 1.38, .05, 1.38), (-.060, 1.462, .03, 1.468)], 7, (.0060, .0004), cloth, R, sub=2))
    out.append(fall_collar(B, trim, rule_collar, top=(1.552, 1.522), edge=((0, 1.478), (1.57, 1.500), (2.60, 1.440)), gap=.10, neck=(.0640, .0660), t=.005, n=27, puff=.008, free=(.030, 1.35, .050)))
    for z, w in ((1.365, .070), (1.265, .066), (1.160, .062)):
        for x in (-w, w): out.append(button(B, x, z, .0118, metal, R, .0062, lift=.0055 if x < 0 else .0006))
    for z in (.955, .850):
        for ph in (-.32, .36): out.append(S.button(ph, z, .0118, metal))
    # breast pockets with buttoned flaps, badge, whistle chain, shoulder straps
    for sg in (-1, 1):
        rows = [(sg * .105, 1.292, sg * .152, 1.290), (sg * .098, 1.302, sg * .160, 1.300), (sg * .098, 1.330, sg * .162, 1.328)]
        out.append(front_panel(B, rows, 5, .0045, trim, R)); out.append(button(B, sg * .129, 1.304, .0075, metal, R, .004, lift=.0045))
        out.append(front_panel(B, [(sg * .101, 1.205, sg * .154, 1.205), (sg * .101, 1.300, sg * .159, 1.300)], 5, .0022, cloth, R))
    P, N = cast(B, [(.128, -.45, 1.385)], (0, 1, 0)); sh = []
    for k, d in ((1.0, 0), (1.0, .0022), (.86, .0040), (.80, .0030), (.42, .0062), (.30, .0050)):
        sh.append([(.024 * k * math.sin(a) * (1 - .30 * max(0, -math.cos(a)) ** 2), .029 * k * (math.cos(a) + (.10 if abs(math.cos(a)) > .95 and math.cos(a) > 0 else 0)), d) for a in (-2 * math.pi * q / 16 for q in range(16))])
    out.append(place(grid(sh, metal, cap0=metal, cap1="Ch_UniformTrim", rule=rule_at(R, P[0]), angle=28), aim(P[0], N[0])))
    ch = np.array([(.100 + .058 * t, -.45, 1.318 - .034 * math.sin(math.pi * t) - .004 * t) for t in np.linspace(0, 1, 9)]); P, N = cast(B, ch, (0, 1, 0)); out.append(tube((P + N * .0062).tolist(), .0022, "Ch_Steel", 5, R))
    e = top_panel(B, [(x, .022 + .004 * k) for k, x in enumerate((.092, .108, .132, .162, .192, .216))], [.012, .036, .042, .046, .052, .054], .0050, trim, R); out += pair(e)
    P, N = cast(B, [(.108, .023, 1.75)], (0, 0, -1)); out += pair(lathe([(.0085, 0), (.0085, .0070), (.006, .0095)], metal, aim(P[0], N[0]), 10, rule_at(R, P[0])))
    # duty belt
    bf = lambda x, y, z: B.torso(x, y, z) - .009; Z = 1.050
    out.append(girdle(bf, Matrix.Translation((0, .012, Z)), .0275, .0055, "Ch_Leather", R, 36))
    P, N = cast(bf, [(0, -.45, Z)], (0, 1, 0)); M = aim(P[0] + N[0] * .005, N[0])
    out.append(place(grid([[(.031 * k * math.copysign(abs(math.cos(a)) ** .35, math.cos(a)), .0255 * k * math.copysign(abs(math.sin(a)) ** .35, math.sin(a)), d) for a in (2 * math.pi * (q + .5) / 16 for q in range(16))] for k, d in ((1, 0), (1, .0035), (.92, .0050), (.74, .0050), (.70, .0036))], metal, cap0=metal, cap1=metal, rule=rule_at(R, P[0]), angle=30), M))
    out.append(lathe([(.010, .003), (.010, .0052), (.007, .0066)], metal, M, 12, rule_at(R, P[0])))
    # torch on the wearer's left hip, truncheon on the right, key pouch behind
    for a in (.95, 2.05): out += pair(loop_at(bf, a, Z, .036, "Ch_Leather", R))
    out += torch(bf, Z) + truncheon(bf, Z)
    P, N = cast(bf, [(.10, .45, Z)], (0, -1, 0)); Q = aim(P[0], N[0], (0, 0, 1)); rp = rule_at(R, P[0])
    bx = lambda w, h, d, dz, m: place(fix_out(grid([[(w * k * math.copysign(abs(math.cos(t)) ** .4, math.cos(t)), dz + h * k * math.copysign(abs(math.sin(t)) ** .4, math.sin(t)), e) for t in (2 * math.pi * (q + .5) / 12 for q in range(12))] for k, e in ((1, 0), (1, d * .7), (.86, d))], m, cap0=m, cap1=m, rule=rp, angle=35)), Q)
    out += [bx(.032, .036, .030, -.018, "Ch_Leather"), bx(.0335, .019, .034, .002, "Ch_Leather"), place(lathe([(.006, .033), (.006, .037), (.004, .0385)], metal, None, 8, rp), Q @ Matrix.Translation((0, -.008, 0)))]
    for u, t in ((.030, .0030), (.048, .0030)): out += pair(girdle(B, wrist_frame(u), .0035, t, metal, R, 18, .12))
    return out, B


def torch(bf, Z):
    P, N = cast(bf, [(.45, -.030, Z)], (-1, 0, 0)); p = V(P[0]) + V(N[0]) * .030; rule = rule_at(rule_skirt, (p.x, p.y, .955)); M = Matrix.Translation((p.x + .002, p.y, Z - .005)) @ Matrix.Rotation(.05, 4, "Y") @ Matrix.Rotation(math.pi, 4, "X")
    b = [(.012, -.060), (.0165, -.057), (.0170, -.050), (.0170, .070), (.0185, .072), (.0185, .080), (.0170, .082), (.0190, .092), (.0255, .112), (.0265, .114), (.0265, .124), (.0235, .1255), (.0225, .1215)]
    o = [lathe(b, ["Ch_Steel"] * 3 + ["Ch_Leather"] + ["Ch_Steel"] * 8, M, 16, rule, 38)]
    o[0].m[-1] = "Ch_Lens"
    h = lathe([(.0205, -.020), (.0212, -.018), (.0212, .018), (.0205, .020)], "Ch_Leather", M, 14, rule); o.append(h)
    q = V(P[0]); o.append(fix_out(box_between((q.x - .002, q.y - .012, Z - .034), (q.x + .022, q.y + .012, Z + .028), "Ch_Leather", rule))); return o


def truncheon(bf, Z):
    P, N = cast(bf, [(-.45, -.010, Z)], (1, 0, 0)); p = V(P[0]) + V(N[0]) * .027; rule = rule_at(rule_skirt, (p.x, p.y, .900)); M = Matrix.Translation((p.x - .004, p.y, Z - .010)) @ Matrix.Rotation(-.09, 4, "Y") @ Matrix.Rotation(math.pi + .06, 4, "X")
    b = [(.008, -.098), (.0145, -.094), (.0155, -.086), (.0125, -.076), (.0130, -.066), (.0118, -.056), (.0130, -.046), (.0118, -.036), (.0130, -.024), (.0165, -.012), (.0165, -.004), (.0140, .004), (.0165, .120), (.0180, .250), (.0172, .268), (.0110, .278)]
    o = [lathe(b, "Ch_Horn", M, 14, rule, 42)]
    ring = [M @ V((.0215 * math.cos(a), .0215 * math.sin(a), .008)) for a in np.linspace(0, 2 * math.pi, 15)]; o.append(tube(ring, .0032, "Ch_Steel", 6, rule))
    q = V(P[0]); o.append(fix_out(box_between((q.x - .012, q.y - .013, Z - .040), (q.x + .003, q.y + .013, Z + .030), "Ch_Leather", rule)))
    st = [M @ V((.004, 0, -.090)), M @ V((.018, .006, -.070)), M @ V((.021, .010, -.030)), M @ V((.018, .012, .030)), M @ V((.004, .017, .062)), M @ V((-.010, .014, .030)), M @ V((-.012, .010, -.030)), M @ V((-.004, 0, -.088))]
    o.append(tube(st, .0022, "Ch_Leather", 5, rule)); return o


def box_between(a, b, mat, rule):
    x0, y0, z0 = a; x1, y1, z1 = b; e = .003; rows = []
    for z, k in ((z0, e), (z0 + e, 0), (z1 - e, 0), (z1, e)):
        rows.append([(x0 + k, y0 + e + k, z), (x0 + e + k, y0 + k, z), (x1 - e - k, y0 + k, z), (x1 - k, y0 + e + k, z), (x1 - k, y1 - e - k, z), (x1 - e - k, y1 - k, z), (x0 + e + k, y1 - k, z), (x0 + k, y1 - e - k, z)])
    return grid(rows, mat, cap0=mat, cap1=mat, rule=rule, angle=30)


def guard():
    P = GUARD
    return person(P, "Ch_SkinRuddy", "Ch_Lip", "Ch_HairBrown", "Ch_IrisBlue", [hair_short(P, "Ch_HairBrown", 1000, top=.010)], peaked_cap("Ch_Uniform", "Ch_UniformTrim"),
                  uniform_coat("Ch_Uniform", "Ch_UniformTrim", "Ch_Lining")[0], hand("Ch_SkinRuddy", "Ch_Nail", 2000, 1.05), trousers("Ch_UniformTrim", 1.03), oxford("Ch_Leather", 16), None)


SUIT_LAPEL = [(-.004, 1.190, .006, 1.180), (.010, 1.250, .050, 1.262), (.022, 1.320, .086, 1.345), (.032, 1.385, .112, 1.408), (.0375, 1.415, .120, 1.436), (.0455, 1.455, .084, 1.448)]


def suit_jacket(cloth, trim, lining):
    cut = lambda x, y, z: np.maximum(np.maximum(np.abs(x) - (.006 + .085 * np.clip((.90 - z) / .14, 0, 1) ** 1.6), y), z - .955)
    B = Body([(.76, .192, .142, .150), (.88, .190, .138, .148), (.98, .180, .128, .132), (1.08, .170, .126, .116), (1.17, .176, .131, .121), (1.28, .188, .137, .130), (1.38, .182, .124, .128), (1.44, .150, .100, .112), (1.50, .098, .072, .084), (1.535, .070, .058, .062)],
             vneck=(1.50, .052, 1.190), pad=.044, sleeve=(.063, .053, .046), hem=.775, cut=cut, gather=1.10, folds=.75, end=.246)
    R = B.rule(.985); out = [B.mesh(cloth, 4500)]
    out += shirt_and_tie(B, "Ch_Shirt", "Ch_TieRed", R)
    out.append(front_panel(B, [(-.016, .885, .045, .885), (-.018, .960, .045, .960), (-.018, 1.08, .045, 1.08), (-.014, 1.150, .045, 1.150), (-.004, 1.188, .045, 1.188)], 6, (.0050, .0004), cloth, R, sub=2))
    out += lapels(B, SUIT_LAPEL, cloth, R)
    out.append(fall_collar(B, cloth, rule_collar, top=(1.541, 1.505), edge=((0, 1.488), (1.57, 1.503), (2.50, 1.452)), gap=.60, neck=(.0775, .0790), yc=.023, t=.004, n=25, puff=.005, free=(.020, 1.45, .042)))
    for z in (1.150, 1.050): out.append(button(B, .002, z, .0105, "Ch_Horn", R, lift=.0045))
    for sg in (-1, 1):
        out.append(front_panel(B, [(sg * .078, .925, sg * .158, .915), (sg * .078, .970, sg * .160, .962)], 6, .0050, cloth, R, sub=2))
    out.append(front_panel(B, [(.088, 1.312, .142, 1.320), (.087, 1.332, .141, 1.340)], 5, .0035, cloth, R, sub=1))
    h = front_panel(B, [(.094, 1.334, .136, 1.340), (.094, 1.349, .134, 1.349), (.101, 1.362, .124, 1.357)], 5, .0050, "Ch_Shirt", R, sub=1, sink=.002); out.append(h)
    return out, B


def citizen_man():
    P = CITIZEN
    coat, B = suit_jacket("Ch_Suit", "Ch_SuitTrim", "Ch_Lining")
    hat = fedora("Ch_FeltGrey", "Ch_Ribbon", crown=.104, brim=.056, snap_front=.006, up_back=.016, up_side=.018, pinch=.75, tilt=-.02, roll=-.03, band=.034)
    return person(P, "Ch_SkinPale", "Ch_Lip", "Ch_HairBrown", "Ch_IrisBlue", [hair_short(P, "Ch_HairBrown", 1200)], hat, coat + spectacles(P), hand("Ch_SkinPale", "Ch_Nail", 2000), trousers("Ch_Trouser"), oxford("Ch_Leather", 16), "Ch_Shirt", tache=True)


def spectacles(P):
    ex, ef, ez = eye_pos(P); o = []; Y = -(ef + .0235); zc = CHIN + ez - .001
    for s in (-1, 1):
        o.append(tube([(s * ex + .0195 * math.cos(a), Y + .010 * abs(math.cos(a)) * (1 if s * math.cos(a) > 0 else 0), zc + .0185 * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 19)], .0011, "Ch_Horn", 5, "head"))
        o.append(tube([(s * (ex + .0195), Y + .010, zc + .004), (s * .066, -.062, zc + .006), (s * .0755, -.020, zc + .007), (s * .0775, .004, zc + .001)], .0012, "Ch_Horn", 5, "head"))
    o.append(tube([(-(ex - .0195), Y, zc + .003), (-.006, Y - .0045, zc + .0065), (.006, Y - .0045, zc + .0065), (ex - .0195, Y, zc + .003)], .0012, "Ch_Horn", 5, "head")); return o


WOMAN_LAPEL = [(-.004, 1.225, .006, 1.216), (.012, 1.275, .070, 1.278), (.026, 1.340, .120, 1.352), (.036, 1.400, .148, 1.420), (.044, 1.440, .130, 1.462), (.050, 1.472, .092, 1.476)]


def lady_coat(cloth, trim, lining):
    B = Body([(.99, .160, .118, .124), (1.05, .137, .104, .098), (1.09, .134, .104, .096), (1.17, .150, .114, .108), (1.28, .168, .122, .120), (1.38, .164, .112, .118), (1.44, .132, .090, .104), (1.50, .086, .066, .078), (1.535, .062, .053, .057)],
             vneck=(1.50, .050, 1.222), pad=.041, sleeve=(.056, .047, .043), bust=1.0, gather=1.075, folds=.7, end=.225)
    R = B.rule(); out = [B.mesh(cloth, 4600)]
    S = Skirt(B, 1.078, .455, (.196, .148, .160), (.272, .232, .246), overlap=.30, seed=.7, nfold=7, flare=.026, bell=.30)
    out.append(S.mesh(cloth, lining, 46, 11))
    top, w, bot = B.v                                                           # silk scarf in the neck of the coat
    out.append(front_panel(B, [(-w * k + .001, z, w * k - .001, z) for k, z in ((.06, bot), (.5, (top + bot) / 2), (1, top), (1.12, top + .02))], 9, .0035, "Ch_RibbonRed", R))
    out.append(fall_collar(lambda x, y, z: B.solid(x, y, z) + .009, "Ch_RibbonRed", rule_collar, top=(1.545, 1.508), edge=((0, 1.512), (1.57, 1.512), (2.62, 1.450)), gap=.12, neck=(.0530, .0550), yc=.020, t=.004, n=23, puff=.006, free=(.010, 1.9, .030)))
    out.append(front_panel(B, [(-.020, 1.040, .05, 1.040), (-.020, 1.12, .05, 1.12), (-.016, 1.19, .05, 1.19), (-.004, 1.222, .05, 1.222)], 6, (.0050, .0004), cloth, R, sub=2))
    out += lapels(B, WOMAN_LAPEL, trim, R)
    out.append(fall_collar(B, trim, rule_collar, top=(1.540, 1.500), edge=((0, 1.468), (1.57, 1.490), (2.46, 1.462)), gap=.62, neck=(.0630, .0650), t=.004, n=25, puff=.007, free=(.030, 1.45, .050)))
    for z in (1.185, 1.125): out.append(button(B, .004, z, .0140, "Ch_Horn", R, .005, lift=.0045))
    for z in (.965, .850, .735): out.append(S.button(-.02, z, .0140, "Ch_Horn"))
    bf = lambda x, y, z: B.torso(x, y, z) - .009; Z = 1.076
    out.append(girdle(bf, Matrix.Translation((0, .012, Z)), .0205, .0045, trim, R, 40))
    P, N = cast(bf, [(.0, -.45, Z)], (0, 1, 0)); M = aim(P[0] + N[0] * .0045, N[0])
    out.append(place(grid([[(.026 * k * math.cos(a), .026 * k * math.sin(a), d) for a in (2 * math.pi * q / 18 for q in range(18))] for k, d in ((1, 0), (1, .004), (.88, .0056), (.70, .0050), (.62, .0030))], "Ch_Brass", cap0="Ch_Brass", cap1=trim, rule=rule_at(R, P[0]), angle=35), M))
    for sg in (-1, 1): out.append(S.patch([(sg * .62, .895, sg * 1.02, .905), (sg * .62, .945, sg * 1.00, .955)], 5, .0050, trim, off=0))
    out += pair(girdle(B, wrist_frame(.055), .024, .0045, trim, R, 20, .12))
    return out, B


def citizen_woman():
    P = WOMAN
    coat, B = lady_coat("Ch_WomanCoat", "Ch_WomanTrim", "Ch_Lining")
    hat = fedora("Ch_FeltDark", "Ch_RibbonRed", crown=.074, brim=.058, snap_front=.030, up_back=.026, up_side=.006, pinch=.55, tilt=.07, roll=-.17, asym=.030, band=.022, z=.202, size=1.02, y=.008)
    return person(P, "Ch_SkinPale", "Ch_Lipstick", "Ch_HairAuburn", "Ch_IrisBrown", [hair_waved(P, "Ch_HairAuburn", 4600)], hat, coat, hand("Ch_Glove", None, 2000, .88), stockings("Ch_Stocking"), pump("Ch_Leather", 16), None, browthick=.55)


def shirt_cuff(mat):
    p = lathe([(.0325, -.03), (.0335, .0), (.0340, .024), (.0310, .0245), (.0300, .0)], mat, wrist_frame(0), 16, None, 45); p.rule = rule_cuff; return [p]


def rule_cuff(v):
    s = "l" if v[:, 0].mean() > 0 else "r"; return {"lowerarm_" + s: np.full(len(v), .8), "hand_" + s: np.full(len(v), .2)}


# --------------------------------------------------------------------------------------------------- animation
FPS = 30
ORDER = list(JOINTS)
H0 = {b: V(p) for b, (_, p) in JOINTS.items()}
rx, ry, rz = (lambda a: Matrix.Rotation(a, 3, "X")), (lambda a: Matrix.Rotation(a, 3, "Y")), (lambda a: Matrix.Rotation(a, 3, "Z"))
DEG = math.pi / 180
BASE = dict(px=0, py=0, pz=0, pyaw=0, ppit=0, prol=0, cyaw=0, cpit=0, crol=0, hyaw=0, hpit=0, hrol=0)
for _s in "lr":
    BASE.update({f"af{_s}": 2, f"aa{_s}": 13, f"at{_s}": 6, f"el{_s}": 14, f"wp{_s}": 0, f"wr{_s}": 0, f"sh{_s}": 0, f"pr{_s}": 0, f"cu{_s}": 30, f"th{_s}": 12, f"kn{_s}": 4})
STAND = {"l": (.018, .012, .03), "r": (.018, .012, -.03)}                 # (outward, back, yaw) of the resting feet


def frame3(d, f):
    d = V(d).normalized(); f = V(f); f = (f - d * f.dot(d)).normalized(); return Matrix((d, f, d.cross(f))).transposed()


def arc(a, b):
    return V(a).normalized().rotation_difference(V(b).normalized()).to_matrix()


def blend(a, b, t):
    return a.to_quaternion().slerp(b.to_quaternion(), t).to_matrix()


HANG_U, HANG_F = arc(H0["lowerarm_l"] - H0["upperarm_l"], (0, 0, -1)), arc(H0["hand_l"] - H0["lowerarm_l"], (0, 0, -1))
SOLE = .092                                                             # ankle height
HEEL, BALL = V((0, .071, -SOLE)), H0["ball_l"] - H0["foot_l"]


def foot_flat(s, dx=0, dy=0, yaw=0):
    """Foot on the ground: ankle position, pitch, yaw, toe bend."""
    k = 1 if s == "l" else -1
    return dict(p=V((k * (H0["foot_l"].x + dx), H0["foot_l"].y + dy, SOLE)), pit=0.0, yaw=yaw, toe=0.0)


def foot_roll(s, base, pitch):
    """Pitch a planted foot: negative rocks on the heel, positive lifts the heel over the ball joint."""
    k = 1 if s == "l" else -1; Y = rz(base["yaw"]); R = Y @ rx(pitch)
    piv = V((BALL.x * k, BALL.y, BALL.z)) if pitch > 0 else HEEL
    return dict(p=base["p"] + Y @ piv - R @ piv, pit=pitch, yaw=base["yaw"], toe=-pitch if pitch > 0 else 0.0)


def solve(c, feet, hat=None):
    """Channels in degrees and metres -> world rotation of every bone relative to rest, and bone positions."""
    g = lambda k: c[k] * DEG
    D, P = {"root": Matrix.Identity(3)}, {"root": V((0, 0, 0))}
    D["pelvis"] = rz(g("pyaw")) @ rx(g("ppit")) @ ry(g("prol")); P["pelvis"] = H0["pelvis"] + V((c["px"], c["py"], c["pz"]))
    ch, hd = rz(g("cyaw")) @ rx(g("cpit")) @ ry(g("crol")), rz(g("hyaw")) @ rx(g("hpit")) @ ry(g("hrol"))
    for b, t in (("spine_01", .30), ("spine_02", .65), ("spine_03", 1.0)): D[b] = blend(D["pelvis"], ch, t)
    D["neck_01"], D["head"] = blend(ch, hd, .45), hd
    for s, k in (("l", 1), ("r", -1)):
        D["clavicle_" + s] = ch @ rz(-k * g("pr" + s)) @ ry(-k * g("sh" + s))
        flip = Matrix.Diagonal((k, 1, 1)); hu, hf = flip @ HANG_U @ flip, flip @ HANG_F @ flip
        U = ch @ rx(-g("af" + s)) @ ry(-k * g("aa" + s)) @ rz(-k * g("at" + s)); D["upperarm_" + s] = U @ hu
        F = U @ rx(-g("el" + s)); D["lowerarm_" + s] = F @ hf
        W = F @ rz(-k * g("wr" + s)) @ ry(k * g("wp" + s)); D["hand_" + s] = W @ hf
        X, Y, Z = (V((k * HAND[0][j], HAND[1][j], HAND[2][j])) for j in range(3))      # finger, thumb-side and back-of-hand directions
        bend = X.cross(-Z)
        for f, m in (("index", .90), ("middle", 1.0), ("ring", 1.06), ("pinky", 1.12)):
            a = g("cu" + s) * m; D[f + "_01_" + s] = D["hand_" + s] @ Matrix.Rotation(a * .95, 3, bend); D[f + "_02_" + s] = D["hand_" + s] @ Matrix.Rotation(a * 2.15, 3, bend)
        q = g("th" + s); d1, d2 = X * .64 + Y * .6 - Z * .2, X * .7 - Y * .25 - Z * .7; ta = d1.cross(d2)
        D["thumb_01_" + s] = D["hand_" + s] @ Matrix.Rotation(q * .75, 3, ta); D["thumb_02_" + s] = D["hand_" + s] @ Matrix.Rotation(q * 1.7, 3, ta)
        # leg
        f = feet[s]; hip = P["pelvis"] + D["pelvis"] @ (H0["thigh_" + s] - H0["pelvis"]); v = f["p"] - hip; L = v.length
        l1, l2 = (H0["calf_l"] - H0["thigh_l"]).length, (H0["foot_l"] - H0["calf_l"]).length
        c["_reach" + s] = L / (l1 + l2); L = min(max(L, .22), (l1 + l2) * .9995); d = v.normalized()
        yaw = f["yaw"] * .7 + g("pyaw") * .3 + k * g("kn" + s); pole = f.get("pole") or V((math.sin(yaw), -math.cos(yaw), 0)); pole = (pole - d * pole.dot(d)).normalized()
        ca = (l1 * l1 + L * L - l2 * l2) / (2 * l1 * L); knee = hip + d * l1 * ca + pole * l1 * math.sqrt(max(0, 1 - ca * ca)); ank = hip + d * L
        r1, r2 = H0["calf_" + s] - H0["thigh_" + s], H0["foot_" + s] - H0["calf_" + s]; fw = V((0, -1, 0))
        D["thigh_" + s] = frame3(knee - hip, pole) @ frame3(r1, fw).transposed()
        D["calf_" + s] = frame3(ank - knee, pole) @ frame3(r2, fw).transposed()
        D["foot_" + s] = f.get("rot") or rz(f["yaw"]) @ rx(f["pit"]); D["ball_" + s] = D["foot_" + s] @ rx(f["toe"])
        c["_knee" + s] = 180 - math.degrees(math.acos(max(-1, min(1, (l1 * l1 + l2 * l2 - L * L) / (2 * l1 * l2)))))
    D["hat"] = D["head"]
    for b in ORDER:
        p = JOINTS[b][0]
        if p and b != "pelvis" and p in P and p in D: P[b] = P[p] + D[p] @ (H0[b] - H0[p])
    if hat: P["hat"], D["hat"] = hat(P, D)
    return D, P


class Coat:
    """Position-based coat tails: eight hanging chains, pushed out by the legs, dragged by the air."""
    A = np.array([H0[f"coat_{k}_01"][:] for k in COAT]); M = np.array([H0[f"coat_{k}_02"][:] for k in COAT]); E = np.array([TAIL[f"coat_{k}_02"] for k in COAT])

    def __init__(self, floor=.032):
        self.p, self.floor = None, floor
        i, u, w = np.meshgrid(np.arange(8), [0, .25, .5, .75], [.55, .80, 1.0, 1.35, 1.7, 2.0], indexing="ij"); i, u, w = i.ravel(), u.ravel(), w.ravel()
        B = np.zeros((len(i), 16)); a = np.zeros((len(i), 8))
        for c, (j, t) in enumerate(((i, 1 - u), ((i + 1) % 8, u))):
            r = np.arange(len(i)); lo, hi = np.minimum(w, 1), np.maximum(w - 1, 0)
            a[r, j] += t * (1 - lo); B[r, j] += t * (lo - hi); B[r, 8 + j] += t * hi
        self.B, self.a, self.bb = B, a, (B ** 2).sum(1)
        an = (i + u) * math.pi / 4; self.front = np.clip((np.cos(an) + .1) / .5, 0, 1); self.bulge = np.stack([np.sin(an), -np.cos(an), 0 * an], 1) * (.018 * np.sin(math.pi * u) * np.minimum(w, 1))[:, None]

    def step(self, D, P, wind, dt=1 / 60):
        R = np.array(D["pelvis"]); o = np.array(P["pelvis"]); h = np.array(H0["pelvis"]); fwd = D["pelvis"] @ V((0, -1, 0)); up = (D["pelvis"] @ V((0, 0, 1))).z
        yaw = math.atan2(fwd.x, -fwd.y); lie = 1 - max(0, min(1, (up - .55) / .35))
        G = np.array(blend(rz(yaw) @ rx(0), D["pelvis"], .25 + .75 * lie)); A = o + (self.A - h) @ R.T
        fr = np.clip(-(self.A[:, 1] - .012) / .135, 0, 1)[:, None] * [0, 1, 0] * lie       # lying down, the front settles onto the thighs
        r1, r2 = self.M - self.A + fr * .09, self.E - self.M + fr * .10
        T = np.concatenate([A + r1 @ G.T, A + (r1 + r2) @ G.T])
        R0 = T.copy()
        if self.p is None: self.p, self.q = T.copy(), T.copy()
        vel = (self.p - self.q) * .90; self.q = self.p.copy()
        p = self.p + vel + np.array([0, wind * 2.6, -9.8 * .55]) * dt * dt
        k = np.concatenate([np.full(8, .16), np.full(8, .11)])[:, None] * (1 - lie) + .5 * lie
        T[8:] = T[8:] * .35 + (p[:8] + r2 @ G.T) * .65; p += (T - p) * k              # the hem hangs from wherever the knee has pushed the cloth
        l1, l2 = np.linalg.norm(self.M - self.A, axis=1), np.linalg.norm(self.E - self.M, axis=1)
        legs = [(P["thigh_" + s], P["calf_" + s], .088, .110) for s in "lr"] + [(P["calf_" + s], P["foot_" + s], .110, .095) for s in "lr"]
        for it in range(14):
            for lo in (0, 8):                                               # neighbouring chains keep the hoop
                c = p[lo:lo + 8] - R0[lo:lo + 8]; p[lo:lo + 8] += ((np.roll(c, 1, 0) + np.roll(c, -1, 0)) / 2 - c) * .10
            S = self.B @ p + self.a @ A + self.bulge @ G.T
            for a, b, ra, rb in legs:
                a, b = np.array(a), np.array(b); ab = b - a; t = np.clip((S - a) @ ab / (ab @ ab), 0, 1); n = S - a - t[:, None] * ab; L = np.linalg.norm(n, axis=1)
                rad = ra + (rb - ra) * t; pen = np.maximum(rad - L, 0) * (self.bb > .05)
                if lie > 0:                                                 # on her back or his: the front lies over the legs, never between or under them
                    ho = np.hypot(n[:, 0], n[:, 1] * .4); up = np.maximum(np.sqrt(np.maximum(rad ** 2 - ho ** 2, 0)) - n[:, 2], 0) * (ho < rad) * (self.bb > .05); f = (lie * self.front)[:, None]
                    n = n / np.maximum(L, 1e-5)[:, None] * pen[:, None] * (1 - f) + f * up[:, None] * [0, 0, 1]; L = np.linalg.norm(n, axis=1); pen = L
                if pen.any():
                    cor = n / np.maximum(L, 1e-5)[:, None] * pen[:, None]; W = self.B * (pen > 0)[:, None]
                    p += (W.T @ (cor / np.maximum(self.bb, .2)[:, None])) / np.maximum(W.sum(0), 1)[:, None]; S = self.B @ p + self.a @ A + self.bulge @ G.T
            p[:, 2] = np.maximum(p[:, 2], self.floor)
            d = p[:8] - A; p[:8] = A + d * (l1 / np.linalg.norm(d, axis=1))[:, None]
            d = p[8:] - p[:8]; p[8:] = p[:8] + d * (l2 / np.linalg.norm(d, axis=1))[:, None]
        self.p = p; self.G, self.anch = G, A
        return p.copy(), G, A

    def bones(self, p, G, A, D):
        Gm = Matrix(G.tolist())
        for i, k in enumerate(COAT):
            a = Gm @ V(self.M[i] - self.A[i]); b = Gm @ V(self.E[i] - self.M[i])
            D[f"coat_{k}_01"] = arc(a, p[i] - A[i]) @ Gm; D[f"coat_{k}_02"] = arc(b, p[8 + i] - p[i]) @ Gm


def key(t, *ks):
    """Smooth monotone curve through (frame, value) pairs."""
    return float(spline(np.array(float(t)), [k[0] for k in ks], [k[1] for k in ks]))


class Gait:
    """Feet on a treadmill: heel rocker, flat, ball rocker, swing. The contact point never slips by construction."""

    def __init__(self, v, N, stance, width, lead, strike, flat, rise, toeoff, clear, yaw=.05, heel_up=.0):
        self.v, self.N, self.st, self.w, self.lead, self.str, self.fl, self.ri, self.to, self.cl, self.yaw, self.hu = v, N, stance, width, lead, strike * DEG, flat, rise, toeoff * DEG, clear, yaw, heel_up

    def stance(self, s, u):
        """u: cycles since heel strike, inside or just outside the stance."""
        f = foot_flat(s, self.w, self.lead + self.v * self.N / FPS * u, (1 if s == "l" else -1) * self.yaw)
        a = -self.str * (1 - float(sstep(0, self.fl, u))) if u < self.fl else self.to * (max(0, (u - self.ri) / (self.st - self.ri)) ** 1.7)
        return foot_roll(s, f, a)

    def foot(self, s, u):
        u %= 1.0
        if u <= self.st: return self.stance(s, u)
        A, B, e = self.stance(s, self.st), self.stance(s, 0), .004; W = 1 - self.st; t = (u - self.st) / W
        va = (A["p"] - self.stance(s, self.st - e)["p"]) / e * W; vb = (self.stance(s, e)["p"] - B["p"]) / e * W
        h = ((1 + 2 * t) * (1 - t) ** 2, t * (1 - t) ** 2, t * t * (3 - 2 * t), -t * t * (1 - t)); p = A["p"] * h[0] + va * h[1] + B["p"] * h[2] + vb * h[3]
        p.z += self.cl * math.sin(math.pi * t) ** 2 + self.hu * math.sin(math.pi * min(1, t * 1.35)) ** 2
        pit = key(t, (0, A["pit"]), (.10, A["pit"] * 1.06), (.62, A["pit"] * .06 + B["pit"] * .3), (.88, B["pit"]), (1, B["pit"]))
        return dict(p=p, pit=pit, yaw=A["yaw"], toe=-max(pit, 0) * (1 - .4 * float(sstep(0, .45, t))))


def lagcos(t, lag=0.0):
    return math.cos(2 * math.pi * (t - lag))


def motions(fem):
    """name -> (frames, looping, wind, fn(frame) -> (channels, feet, hat))."""
    sw = 1.0 if not fem else 1.5; ar = 0 if not fem else -2.5
    def stand(c, lift=None, dx=0.0):
        return {s: foot_flat(s, STAND[s][0] - (.028 if fem else 0) + dx, STAND[s][1] * (1 if s == "l" else -1.2), STAND[s][2]) for s in "lr"}
    def relaxed(t, N, k=1.0):
        c = dict(BASE); w = lagcos(t / N); br = lagcos(2 * t / N, .1)
        c.update(px=.012 * w * k, pz=-.010 - .002 * w * w, prol=-1.0 * w * sw, pyaw=.8 * w, cpit=1.6 - .9 * br, crol=.9 * w, cyaw=-.6 * w, hpit=1.5 + .6 * br, hyaw=1.5 * lagcos(t / N, .2), hrol=.3 * w)
        for s, q in (("l", 1), ("r", -1)): c.update({"sh" + s: -5 + 1.3 * br, "af" + s: 3 + .8 * lagcos(t / N, .15 * q), "aa" + s: 10.5 + ar + .5 * br, "el" + s: 15 + 1.2 * lagcos(t / N, .3), "cu" + s: 30 + 2 * w * q})
        return c
    def idle(t): c = relaxed(t, 120); return c, stand(c), None

    def look(t):
        N = 150; c = relaxed(t, N, .0); a = key(t, (0, 0), (10, 0), (30, 46), (58, 50), (92, -46), (122, -50), (143, 0), (150, 0)); l = key(max(0, t - 4), (0, 0), (10, 0), (32, 46), (60, 50), (94, -46), (124, -50), (144, 0), (150, 0))
        c.update(hyaw=a * 1.25, hpit=c["hpit"] + 3 * math.sin(a * DEG) ** 2, hrol=-a * .06, cyaw=l * .36, pyaw=l * .12, px=.020 * l / 50, crol=l * .03, prol=-l * .03 * sw, afl=3 - l * .10, afr=3 + l * .10)
        return c, stand(c), None

    W = Gait(1.35, 32, .61, -.018, -.347, 16, .10, .27, 54, .050, .05, .018) if not fem else Gait(1.20, 32, .61, -.050, -.325, 11, .09, .27, 52, .045, .02, .018)
    def walk(t):
        u = t / W.N; f = {"l": W.foot("l", u), "r": W.foot("r", u + .5)}; c = dict(BASE); w = lagcos(u, 0)
        side = math.sin(2 * math.pi * (u - .06)); two = lagcos(2 * u, .66)
        c.update(px=.020 * side * (.7 if fem else 1), pz=-.042 + .020 * two, pyaw=-6 * w * (1.2 if fem else 1), prol=-2.4 * math.sin(2 * math.pi * (u - .03)) * sw, ppit=2, cyaw=6.5 * lagcos(u, .02), cpit=3.4 + .8 * lagcos(2 * u, .2), crol=.8 * side * sw, hyaw=.6 * w, hpit=2.0 - .6 * lagcos(2 * u, .1), hrol=.2 * side)
        for s, q in (("l", -1), ("r", 1)):
            a = q * lagcos(u, .03); e = q * lagcos(u, .09); c.update({"af" + s: 3 + 21 * a, "el" + s: 17 + 10 * e, "aa" + s: 11 + ar + 1.0 * abs(a), "at" + s: 9, "wp" + s: -2 + 3 * q * lagcos(u, .16), "pr" + s: 3 * a, "sh" + s: -4.5 + .6 * lagcos(2 * u, .2)})
        return c, f, None

    R = Gait(3.40, 22, .335, -.045, -.278, 6, .06, .12, 60, .060, .02, .14) if not fem else Gait(3.10, 22, .35, -.065, -.270, 4, .06, .12, 54, .055, .01, .14)
    def run(t):
        u = t / R.N; f = {"l": R.foot("l", u), "r": R.foot("r", u + .5)}; c = dict(BASE); w = lagcos(u, .02)
        c.update(px=.012 * math.sin(2 * math.pi * (u - .02)), pz=-.093 - .030 * lagcos(2 * u, .34), pyaw=-9 * w, prol=-3.2 * math.sin(2 * math.pi * (u + .01)) * sw, ppit=7, cyaw=12 * lagcos(u, .04), cpit=12 + 1.5 * lagcos(2 * u, .22), hyaw=1.0 * w, hpit=4 + 1.0 * lagcos(2 * u, .25), crol=1.0 * math.sin(2 * math.pi * u))
        for s, q in (("l", -1), ("r", 1)):
            a = q * lagcos(u, .04); c.update({"af" + s: 4 + 36 * a, "el" + s: 86 + 14 * q * lagcos(u, .08), "aa" + s: 15 + ar + 3 * a, "at" + s: 16, "cu" + s: 48, "th" + s: 18, "pr" + s: 5 * a, "sh" + s: -2, "wp" + s: 4})
        return c, f, None

    GUARD_FEET = {"l": foot_flat("l", .045, -.150, .06), "r": foot_flat("r", .045, .120, -.42)}
    READY = dict(pz=-.048, py=-.010, pyaw=-14, ppit=5, cyaw=-16, cpit=11, hpit=5, hyaw=-2, afl=46, ell=80, aal=13, atl=7, afr=20, elr=98, aar=16, atr=9, cul=30, cur=34, thl=10, thr=12, wpl=4, wpr=4, shl=3, shr=3, prl=6, prr=2)
    def alert(t):
        c = {**BASE, **READY}; u = t / 60; b = lagcos(2 * u)
        c["pz"] += .006 * b; c["px"] = .010 * lagcos(u, .1); c["cpit"] += .9 * b; c["crol"] = .7 * lagcos(u, .1); c["hyaw"] += 9 * math.sin(2 * math.pi * u); c["cyaw"] += 2.0 * math.sin(2 * math.pi * (u - .05)); c["shl"] += 1.6 * b; c["shr"] += 1.6 * b
        c["afl"] += 1.8 * lagcos(2 * u, .1); c["afr"] += 1.5 * lagcos(2 * u, .16); c["ell"] += 2 * lagcos(2 * u, .2); c["elr"] += 2 * lagcos(2 * u, .24)
        return c, GUARD_FEET, None

    I0 = idle(0)[0]
    def mix(t, poses):
        """poses: (frame, {channel: value}) over the idle pose."""
        c = dict(I0)
        for k in {k for _, p in poses for k in p}: c[k] = key(t, *[(f, p.get(k, I0[k])) for f, p in poses])
        return c
    def punch(t):
        A = dict(pz=-.045, py=.020, px=-.020, pyaw=-16, cyaw=-34, cpit=4, crol=-3, ppit=2, hyaw=-4, hpit=6, afr=12, elr=122, aar=26, atr=10, cur=82, thr=52, wpr=0, afl=52, ell=104, aal=12, atl=20, cul=74, thl=46, prr=-8, prl=6, shr=2, shl=4)
        S = dict(pz=-.055, py=-.105, px=.018, pyaw=26, cyaw=48, cpit=15, crol=4, ppit=6, hyaw=6, hpit=6, afr=84, elr=7, aar=-9, atr=62, cur=86, thr=56, wpr=0, afl=36, ell=118, aal=16, atl=20, cul=78, thl=46, prr=20, prl=-6, shr=9, shl=3)
        K = {**S, "elr": 24, "afr": 80, "py": -.092, "cyaw": 42}; B = dict(pz=-.036, py=-.02, pyaw=2, cyaw=0, cpit=6, afr=34, elr=88, aar=16, atr=18, cur=52, thr=26, afl=26, ell=66, aal=14, atl=14, cul=44, thl=22)
        c = mix(t, [(0, {}), (7, A), (11, S), (13, S), (17, K), (24, B), (34, {}), (36, {})]); f = stand(c); r = key(t, (0, 0), (6, 0), (11, 34), (15, 34), (25, 0), (36, 0))
        f["r"] = foot_roll("r", f["r"], r * DEG); return c, f, None

    def hit(t):
        A = dict(py=.050, pz=-.040, px=.020, pyaw=8, ppit=-4, cyaw=20, cpit=-13, crol=7, hyaw=44, hpit=-20, hrol=13, afr=16, elr=46, aar=24, afl=16, ell=48, aal=32, cul=40, cur=40, shl=7, shr=8)
        B = dict(py=.030, pz=-.060, px=.010, pyaw=3, ppit=3, cyaw=9, cpit=9, crol=3, hyaw=20, hpit=16, hrol=5, afr=46, elr=96, aar=14, atr=30, afl=14, ell=40, aal=20, cul=34, cur=30, shl=4, shr=5)
        c = mix(t, [(0, {}), (4, A), (6, A), (14, B), (18, B), (30, {}), (32, {})]); return c, stand(c), None

    def ko(t):
        L = dict(px=.02, py=.700, pz=-.824, ppit=-90, pyaw=4, prol=0, cpit=-91, cyaw=3, crol=0, hpit=-84, hyaw=20, hrol=20, afl=-9, aal=58, atl=-74, ell=26, afr=-9, aar=38, atr=-78, elr=38, cul=34, cur=38, wpl=0, wpr=0, shl=2, shr=4, knl=16, knr=26, prl=0, prr=0)
        T = [(0, {}), (4, dict(py=.02, pz=-.02, cpit=-10, cyaw=14, hpit=-30, hyaw=36, hrol=10, afl=10, afr=12, aal=20, aar=22)),
             (12, dict(py=.13, pz=-.10, ppit=-7, cpit=-17, cyaw=12, pyaw=5, hpit=-22, hyaw=26, hrol=12, afl=30, afr=36, aal=34, aar=30, ell=40, elr=48, knl=8, knr=10)),
             (19, dict(py=.34, pz=-.40, ppit=-22, cpit=-20, cyaw=9, pyaw=5, hpit=-4, hyaw=16, hrol=10, afl=52, afr=58, aal=34, aar=30, ell=44, elr=50, knl=12, knr=18)),
             (26, dict(py=.610, pz=-.808, ppit=-48, cpit=-42, cyaw=6, pyaw=5, hpit=-12, hyaw=12, hrol=8, afl=58, afr=56, aal=40, aar=36, ell=40, elr=44, atl=-20, atr=-20, knl=15, knr=24)),
             (32, dict(py=.690, pz=-.816, ppit=-80, cpit=-78, cyaw=4, pyaw=4, hpit=-52, hyaw=13, hrol=12, afl=30, afr=34, aal=54, aar=40, atl=-52, atr=-56, ell=34, elr=42, knl=16, knr=26)),
             (36, {**L, "hpit": -86, "afl": -4, "afr": 2, "ell": 30, "elr": 44, "atl": -68, "atr": -70}), (39, {**L, "hpit": -78, "hyaw": 21, "afl": -7}), (43, L), (60, L)]
        c = mix(t, T); f = stand(c)
        for s, q in (("l", 1), ("r", -1)):
            g = f[s]; a = key(t, (0, 0), (10, 0), (19, -8), (27, -26), (34, -62 if s == "l" else -40), (42, -70 if s == "l" else -44), (60, -70 if s == "l" else -44))
            y = key(t, (0, 0), (18, 0), (30, -.10 if s == "l" else -.02), (40, -.13 if s == "l" else -.06), (60, -.13 if s == "l" else -.06)); w = key(t, (0, 0), (18, 0), (40, 26 if s == "l" else 14), (60, 26 if s == "l" else 14)) * DEG * q
            e = dict(g); e["p"] = g["p"] + V((q * .02 * min(1, t / 40), y, 0)); e["yaw"] = g["yaw"] + w; f[s] = foot_roll(s, e, a * DEG)
            b = key(t, (0, 0), (16, 0), (30, 1), (60, 1)); yw = e["yaw"] * .7 + (c["pyaw"] * .3 + q * c["kn" + s]) * DEG       # on the floor the knees point up and fall a little outward
            f[s]["pole"] = V((math.sin(yw), -math.cos(yw), 0)) * (1 - b) + V((q * (.62 if s == "l" else .80), 0, .60)) * b
        def hat(P, D):
            t0, t1 = 5.0, 27.0; h = D["head"] @ (H0["hat"] - H0["head"]) + P["head"]
            if t <= t0: return h, D["head"]
            u = min(1, (t - t0) / (t1 - t0)); a, b = hat.start, V((.62, 1.42, .036)); p = a.lerp(b, u); p.z = a.z + (b.z - a.z) * u * u + .30 * u * (1 - u)
            rk = key(t, (t0, 0), (t1, 1), (34, 1), (60, 1)); wob = math.exp(-max(0, t - t1) / 4.5) * math.cos((t - t1) * .9) * (t > t1) * 9 * DEG
            p.z += abs(wob) * .13; return p, rz(rk * 2.1) @ rx(-math.sin(math.pi * u) * 1.25 + wob) @ ry(math.sin(math.pi * u) * .5) @ blend(hat.rot, rx(-.07), min(1, u * 1.5))
        if t > 5:
            c5, f5, _ = ko(5); D5, P5 = solve(c5, f5); hat.start = D5["head"] @ (H0["hat"] - H0["head"]) + P5["head"]; hat.rot = D5["head"]
        return c, f, hat
    return {"Idle": (120, True, 0, idle), "Walk": (W.N, True, W.v, walk), "Run": (R.N, True, R.v, run), "LookAround": (150, True, 0, look), "Alert": (60, True, 0, alert),
            "Punch": (36, False, 0, punch), "HitReact": (32, False, 0, hit), "KnockedOut": (60, False, 0, ko)}


def bake(fem):
    """name -> list of (rotations, positions) per frame, coat included; loops close exactly."""
    out, settle = {}, None
    for name, (N, loop, wind, fn) in motions(fem).items():
        sim = Coat(.062 if fem else .032); poses = [solve(*fn(t)) for t in range(N + 1)]
        warm = range(-3 * N if N < 90 else -N, 0) if loop else range(-50, 0)
        for t in warm:
            D, P = poses[t % N] if loop else poses[0]; sim.step(D, P, wind); sim.step(D, P, wind)
        rec = []
        for t in range(N + 1):
            D, P = poses[t]
            if t == 0: rec.append((sim.p.copy(),) + sim.step(D, P, wind)[1:]); sim.p = rec[0][0].copy(); continue
            D0, P0 = poses[t - 1]; mid = ({b: blend(D0[b], D[b], .5) for b in ("pelvis",)}, {b: (P0[b] + P[b]) / 2 for b in P}); sim.step(*mid, wind); rec.append(sim.step(D, P, wind))
        first = rec[0]
        for t in range(N + 1):
            p, G, A = rec[t]
            if loop or name in ("Punch", "HitReact"):
                k = float(sstep(N - (8 if loop else 12), N, t))
                e = (rec[N][0] - rec[N][2].repeat(1, 0)[list(range(8)) * 2]) - (first[0] - first[2][list(range(8)) * 2]); p = p - e * k
            sim.bones(p, G, A, poses[t][0])
        out[name] = (N, poses)
    return out


def make_actions(rig_rest, sets):
    """One action per motion; a slot for the male set and one for the female set. A marker property ties each slot to its rigs."""
    for name in ("Idle", "Walk", "Run", "LookAround", "Alert", "Punch", "HitReact", "KnockedOut"):
        old = bpy.data.actions.get(name)
        if old: bpy.data.actions.remove(old)
        act = bpy.data.actions.new(name); act.use_fake_user = True; strip = act.layers.new("Base").strips.new(type="KEYFRAME")
        for tag, scale, data in sets:
            N, poses = data[name]; bag = strip.channelbag(act.slots.new("OBJECT", tag), ensure=True); T = np.arange(N + 1, dtype=float)
            def curve(path, i, vals):
                fc = bag.fcurves.new(path, index=i); fc.keyframe_points.add(N + 1); fc.keyframe_points.foreach_set("co", np.stack([T, vals], 1).ravel()); fc.keyframe_points.foreach_set("interpolation", [1] * (N + 1)); fc.update()
            curve(f'["nr_{tag}"]', 0, np.ones(N + 1))
            for b in ORDER[1:]:
                p = JOINTS[b][0]; R = rig_rest[b]; Q, last = [], None
                for D, P in poses:
                    q = (R.transposed() @ D[p].transposed() @ D[b] @ R).to_quaternion()
                    if last and q.dot(last) < 0: q.negate()
                    last = q; Q.append(q[:])
                Q = np.array(Q)
                for i in range(4): curve(f'pose.bones["{b}"].rotation_quaternion', i, Q[:, i])
                if b in ("pelvis", "hat"):
                    X = np.array([(R.transposed() @ (D[p].transposed() @ (P[b] - P[p]) - (H0[b] - H0[p])))[:] for D, P in poses]) * scale
                    for i in range(3): curve(f'pose.bones["{b}"].location', i, X[:, i])
        act.frame_range = (0, N); act.use_frame_range = True; act.use_cyclic = name in ("Idle", "Walk", "Run", "LookAround", "Alert")


# --------------------------------------------------------------------------------------------------- assembling
def corner_normals(p):
    n = [None] * len(p.f); F = []
    for q in p.f:
        a = p.v[list(q)]; F.append(np.cross(a, np.roll(a, -1, 0)).sum(0))
    F = np.array(F); U = F / np.maximum(np.linalg.norm(F, axis=1, keepdims=True), 1e-12); at = {}
    for i, q in enumerate(p.f):
        for k in q: at.setdefault(k, []).append(i)
    ct = math.cos(math.radians(p.angle)); out = []
    for i, q in enumerate(p.f):
        for k in q:
            fs = at[k]; s = F[[j for j in fs if U[j] @ U[i] > ct] or [i]].sum(0); L = np.linalg.norm(s); out.append(s / L if L > 1e-12 else U[i])
    return out


def build_mesh(name, parts, scale=1.0):
    vs, fs, ms, ns, ws, base = [], [], [], [], [], 0
    for p in parts:
        keep = [i for i, q in enumerate(p.f) if len(set(q)) > 2 and np.linalg.norm(np.cross(p.v[list(q)], np.roll(p.v[list(q)], -1, 0)).sum(0)) > 1e-11]
        p.f, p.m = [p.f[i] for i in keep], [p.m[i] for i in keep]
        vs.append(p.v); fs += [tuple(i + base for i in q) for q in p.f]; ms += p.m
        ns += corner_normals(p) if p.n is None else [p.n[i] for q in p.f for i in q]
        r = RULES.get(p.rule, p.rule); ws.append((base, len(p.v), r(p.v))); base += len(p.v)
    v = np.concatenate(vs); mats = sorted(set(ms)); me = bpy.data.meshes.new(name); me.from_pydata((v * scale).tolist(), [], fs)
    for m in mats: me.materials.append(material(m))
    me.polygons.foreach_set("material_index", [mats.index(m) for m in ms]); me.shade_smooth()
    W = np.zeros((len(v), len(ORDER)))
    for b0, n, w in ws:
        for b, x in w.items(): W[b0:b0 + n, ORDER.index(b)] += x
    W[W < .004] = 0; cut = np.sort(W, 1)[:, -4][:, None]; W = np.where(W >= cut, W, 0)
    for r in np.flatnonzero((W > 0).sum(1) > 4): i = np.argsort(W[r])[:-4]; W[r, i] = 0
    W /= W.sum(1, keepdims=True)
    uv = me.uv_layers.new(name="UVMap").data; co, nn = v, np.array(ns); li = np.concatenate([np.array(q) for q in fs]); fn = np.repeat(np.array([np.cross(v[list(q)], np.roll(v[list(q)], -1, 0)).sum(0) for q in fs]), [len(q) for q in fs], axis=0)
    ax = np.argmax(np.abs(fn), 1); a = np.where(ax == 0, co[li, 1], co[li, 0]); b = np.where(ax == 2, co[li, 1], co[li, 2]); uv.foreach_set("uv", np.stack([a, b], 1).ravel())
    me.normals_split_custom_set(nn.tolist()); return me, W


def armature(name, scale, tag):
    ad = bpy.data.armatures.new(name); o = bpy.data.objects.new(name, ad); bpy.context.scene.collection.objects.link(o)
    bpy.context.view_layer.objects.active = o; bpy.ops.object.mode_set(mode="EDIT")
    for b in ORDER:
        e = ad.edit_bones.new(b); e.head, e.tail = V(JOINTS[b][1]) * scale, V(tail_of(b)) * scale
        e.align_roll((0, -1, 0) if abs((e.tail - e.head).normalized().y) < .8 else (0, 0, 1))
        if JOINTS[b][0]: e.parent = ad.edit_bones[JOINTS[b][0]]
    bpy.ops.object.mode_set(mode="OBJECT"); ad.display_type = "STICK"; o[f"nr_{tag}"] = 1.0; o.animation_data_create(); return o


def rigged(name, parts, scale=1.0, tag="male"):
    o = armature(name, scale, tag); me, W = build_mesh(name + "_Mesh", parts, scale); m = bpy.data.objects.new(name + "_Mesh", me); bpy.context.scene.collection.objects.link(m)
    for j, b in enumerate(ORDER):
        g = m.vertex_groups.new(name=b)
        for i in np.flatnonzero(W[:, j]): g.add([int(i)], float(W[i, j]), "REPLACE")
    m.parent = o; a = m.modifiers.new("Armature", "ARMATURE"); a.object = o; return o


CAST = {"SK_Guard": (guard, 1.0, "male"), "SK_Detective": (detective, 1.0, "male"), "SK_Citizen_Man": (citizen_man, 1.0, "male"), "SK_Citizen_Woman": (citizen_woman, .935, "female")}


def tidy(me):
    """After heavy decimation: turn the odd triangle left standing on end in a cloth fold, then back every triangle whose reverse can be seen."""
    bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.triangulate(bm, faces=bm.faces[:]); bm.normal_update()
    for _ in range(3):
        todo = []
        for f in bm.faces:
            nb = [g for e in f.edges for g in e.link_faces if g is not f]
            if len(nb) != 3 or f.calc_center_median().z > 1.46 or any(g.material_index != f.material_index for g in nb): continue
            m = sum((g.normal for g in nb), V()); e = max(f.edges, key=lambda e: e.calc_length())
            if m.length > 2.2 and f.normal.dot(m) / m.length < .35 and e not in todo: todo.append(e)
        if not todo: break
        for e in todo:
            if e.is_valid: bmesh.ops.rotate_edges(bm, edges=[e])
        bm.normal_update()
    bm.faces.ensure_lookup_table(); T = BVHTree.FromBMesh(bm); back = {}
    for a in np.linspace(0, 2 * math.pi, 48, endpoint=False):
        d = V((math.sin(a), -math.cos(a), 0)); s = V((math.cos(a), math.sin(a), 0))
        for z in np.arange(.02, 1.84, .010):
            for u in np.arange(-.5, .5, .010):
                h = T.ray_cast(d * 2 + s * u + V((0, 0, z)), -d)
                if h[0] is not None and h[1].dot(d) < 0: back[h[2]] = back.get(h[2], 0) + 1
    old = bm.faces[:]
    for i in sorted(back):
        if back[i] > 1 and old[i].calc_area() < 8e-4: f = old[i]; bm.faces.new([bm.verts.new(v.co) for v in reversed(f.verts[:])]).material_index = f.material_index
    bm.to_mesh(me); bm.free()


def crowd(name, parts, tris, c, face=.55):
    """Static, posed, decimated copy for far crowds: same sculpt, same face, about a quarter of the triangles."""
    for q in parts:                                                          # linings are never seen from across the street
        k = [i for i, m in enumerate(q.m) if m != "Ch_Lining"]; q.f, q.m = [q.f[i] for i in k], [q.m[i] for i in k]
    me, W = build_mesh("tmp", [q for q in parts if q.f]); D, P = solve(c, {s: foot_flat(s, *STAND[s]) for s in "lr"})
    sim = Coat()
    for _ in range(90): q = sim.step(D, P, 0)
    sim.bones(*q, D)
    for b in ORDER:
        p = JOINTS[b][0]
        if b.startswith("coat_"): P[b] = P[p] + D[p] @ (H0[b] - H0[p])
    v = np.array([k.co[:] for k in me.vertices]); out = np.zeros_like(v)
    for j, b in enumerate(ORDER):
        w = W[:, j]
        if w.any(): out += w[:, None] * ((v - np.array(H0[b])) @ np.array(D[b]).T + np.array(P[b]))
    me.vertices.foreach_set("co", out.ravel()); o = bpy.data.objects.new("tmp", me); bpy.context.scene.collection.objects.link(o)
    g = o.vertex_groups.new(name="d"); hd = np.maximum(sstep(1.55, 1.60, out[:, 2]) * (out[:, 1] < -.02) * (out[:, 2] < 1.72), (out[:, 2] > 1.44) * (out[:, 2] < 1.60) * (np.abs(out[:, 0]) < .115))
    keep = np.flatnonzero(hd > .5); g.add(np.setdiff1d(np.arange(len(v)), keep).tolist(), 1.0, "REPLACE"); g.add(keep.tolist(), 1 - face, "REPLACE"); g.add(np.flatnonzero(out[:, 2] < .11).tolist(), .7, "REPLACE")
    hn = [i for i, m in enumerate(me.materials) if m.name == "M_Ch_Horn"]; g.add(sorted({j for q in me.polygons if q.material_index in hn for j in q.vertices}), .35, "REPLACE")
    d = o.modifiers.new("d", "DECIMATE"); d.ratio = tris / sum(len(q.vertices) - 2 for q in me.polygons); d.vertex_group, d.vertex_group_factor = "d", 1.0
    new = bpy.data.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get())); new.name = name; bpy.data.objects.remove(o); bpy.data.meshes.remove(me)
    if new.has_custom_normals:
        bpy.context.view_layer.objects.active = None
        for a in [a for a in new.attributes if a.name == "custom_normal"]: new.attributes.remove(a)
    tidy(new); new.shade_smooth(); new.set_sharp_from_angle(angle=1.0)
    o = bpy.data.objects.new(name, new); bpy.context.scene.collection.objects.link(o); return o


def pedestrian_dark():
    P = {**CITIZEN, "jaw": 1.02, "fat": .4, "nose": 1.08, "age": .8}
    return person(P, "Ch_Skin", "Ch_Lip", "Ch_HairGrey", "Ch_IrisBrown", [hair_short(P, "Ch_HairGrey", 900, side=.0095, top=.017)], fedora("Ch_FeltDark", "Ch_Ribbon", crown=.108, brim=.060, snap_front=.022, tilt=.03, roll=.04),
                  trench_coat("Ch_Overcoat", "Ch_OvercoatTrim", "Ch_Lining", plain=True)[0], hand("Ch_Glove", None, 900), trousers("Ch_Trouser"), oxford("Ch_Leather", 12), None, headtris=4200)


def assets(only=None):
    out = []; bpy.context.scene.render.fps, bpy.context.scene.render.fps_base = FPS, 1.0      # the FBX exporter times keys by the scene rate
    for n, (fn, sc, tag) in CAST.items():
        if only and n not in only: continue
        o = rigged(n, fn(), sc, tag); out.append(o)
    if out:
        rest = {b.name: b.matrix_local.to_3x3() for b in out[0].data.bones}
        make_actions(rest, [("male", 1.0, bake(False)), ("female", .935, bake(True))])
    idle = motions(False)["Idle"][3](30)[0]
    if not only or "SM_Citizen_Trench" in only: out.append(crowd("SM_Citizen_Trench", detective(True), 6900, {**idle, "hyaw": 12, "hpit": 6, "afr": 22, "elr": 38}))
    if not only or "SM_Citizen_Dark" in only: out.append(crowd("SM_Citizen_Dark", pedestrian_dark(), 6900, {**idle, "hyaw": -8, "hpit": 9, "afl": 12, "ell": 30}))
    return out
