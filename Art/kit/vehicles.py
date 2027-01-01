"""Vehicles of Port Sorrow: sedans, taxi, prowl car, delivery truck and the elevated railway car.

Bodies are smooth parametric surfaces, trimmed in 2D (windows, doors, wheel arches) and meshed with analytic normals,
so reflections stay clean. Cars and train run along X with the nose at +X; the driver sits on the left (+Y).
No particular make is copied. All paint goes through named slots which each vehicle maps to its own colours."""
import math
import random
import bpy
import numpy as np
from mathutils import Vector
from mathutils.geometry import delaunay_2d_cdt
from nr_mesh import Mesh, MATS, material
from nr_textures import TILE

MATS.update({
    "VhBlack": (None, (0.006, 0.007, 0.010), 0.16, 0.0, 0), "VhMaroon": (None, (0.070, 0.006, 0.009), 0.17, 0.0, 0),
    "VhCream": (None, (0.42, 0.37, 0.27), 0.28, 0.0, 0), "VhAmber": (None, (0.46, 0.19, 0.018), 0.24, 0.0, 0),
    "VhHelm": (None, (0.035, 0.035, 0.038), 0.25, 0.4, 0),   # the still steering wheel: Unreal does not draw it for an eye right before it, there the hands hold a wheel that turns
    "VhPlateNo": (None, (0.006, 0.007, 0.010), 0.30, 0.0, 0),   # the digits of the number plate: all ten lie in every place, Unreal shows the one each car needs
    "VhGreen": (None, (0.012, 0.034, 0.030), 0.30, 0.0, 0), "VhWheel": (None, (0.014, 0.014, 0.017), 0.3, 0.0, 0),
    "VhChrome": (None, (0.58, 0.60, 0.62), 0.13, 1.0, 0), "VhSteel": (None, (0.16, 0.165, 0.17), 0.42, 0.9, 0),
    "VhGap": (None, (0.0025, 0.0025, 0.003), 0.95, 0.0, 0), "VhRubber": (None, (0.011, 0.011, 0.012), 0.72, 0.0, 0),
    "VhWall": (None, (0.46, 0.44, 0.39), 0.68, 0.0, 0), "VhChassis": (None, (0.012, 0.011, 0.010), 0.8, 0.1, 0),
    "VhGlass": (None, (0.012, 0.016, 0.020), 0.05, 0.0, 0),   # translucent in the engine; see _glass()
    "VhSeat": (None, (0.060, 0.036, 0.024), 0.72, 0.0, 0), "VhTrim": (None, (0.055, 0.050, 0.042), 0.92, 0.0, 0),
    "VhDial": (None, (0.42, 0.24, 0.10), 0.4, 0.0, 0.45), "VhLens": (None, (1.0, 0.80, 0.52), 0.08, 0.0, 0.45), "VhBeam": (None, (1.0, 0.84, 0.60), 0.12, 0.0, 14),
    "VhSign": (None, (1.0, 0.56, 0.17), 0.35, 0.0, 2.2), "VhBeacon": (None, (0.80, 0.010, 0.008), 0.12, 0.0, 5.0),
    "VhNavy": (None, (0.010, 0.016, 0.034), 0.35, 0.0, 0), "VhBrass": (None, (0.48, 0.30, 0.10), 0.30, 1.0, 0),
    "VhCar": (None, (0.013, 0.024, 0.026), 0.44, 0.0, 0), "VhCarDark": (None, (0.010, 0.012, 0.014), 0.6, 0.0, 0),
    "VhCarSash": (None, (0.050, 0.022, 0.012), 0.5, 0.0, 0), "VhIronwork": ("Metal", (0.50, 0.46, 0.42), 1, 0.6, 0), "VhWoodwork": ("Planks", (0.6, 0.5, 0.4), 1, 0, 0),
    "VhGilt": (None, (0.34, 0.24, 0.09), 0.5, 0.3, 0), "VhRail": (None, (0.32, 0.32, 0.33), 0.28, 1.0, 0),
    "VhGlassWarm": (None, (1.0, 0.56, 0.22), 0.08, 0.0, 0.10), "VhCarLit": (None, (1.0, 0.62, 0.30), 0.7, 0.0, 0.85), "VhCarLamp": (None, (1.0, 0.76, 0.46), 0.3, 0.0, 9.0),
    "VhPark": (None, (1.0, 0.40, 0.06), 0.2, 0.0, 1.5), "VhTail": (None, (0.75, 0.012, 0.008), 0.16, 0.0, 2.6),
})


# ------------------------------------------------------------------ mesh with analytic normals
class VMesh(Mesh):
    def __init__(self, name):
        super().__init__(name)
        self.nm, self.uvs = {}, {}   # by face: normals of its corners; one fixed point of the picture instead of the projection

    def add(self, P, N, F, mat, smooth=True):
        """Points, normals and faces; each face is wound to agree with its normals."""
        P, N = np.asarray(P, float), np.asarray(N, float)
        base = len(self.v)
        self.v += [tuple(p) for p in P]
        for k, f in enumerate(F):
            f = list(f)
            q = P[f]
            a = np.cross(q[2] - q[0], q[-1] - q[1] if len(f) > 3 else q[1] - q[0])
            if len(f) == 3:
                a = -a
            if np.dot(a, a) < 1e-18:
                continue
            if np.dot(a, N[f].sum(0)) < 0:
                f.reverse()
            self.nm[len(self.f)] = [N[i] for i in f]
            self._f([base + i for i in f], mat if isinstance(mat, str) else mat[k], smooth)

    def merge(self, o, at=(0, 0, 0), rz=0.0, remap=None, mirror=False):
        c, s, base = math.cos(rz), math.sin(rz), len(self.v)
        w = -1 if mirror else 1
        R = lambda p: (c * p[0] - s * w * p[1], s * p[0] + c * w * p[1], p[2])
        self.v += [tuple(a + b for a, b in zip(R(p), at)) for p in o.v]
        for i, f in enumerate(o.f):
            mat = o.mats[o.m[i]]
            f, n = [base + k for k in f], o.nm.get(i)
            if mirror:
                f = f[::-1]
            if n is not None:
                self.nm[len(self.f)] = [R(q) for q in (n[::-1] if mirror else n)]
            if i in getattr(o, "uvs", {}):
                self.uvs[len(self.f)] = o.uvs[i]
            self._f(f, (remap or {}).get(mat, mat), o.s[i])
        return self

    def mirror(self, mark):
        """Copy everything added since mark = (verts, faces) across the XZ plane."""
        v0, f0 = mark
        nv, nf = len(self.v), len(self.f)
        self.v += [(x, -y, z) for x, y, z in self.v[v0:nv]]
        for i in range(f0, nf):
            n = self.nm.get(i)
            if n is not None:
                self.nm[len(self.f)] = [(q[0], -q[1], q[2]) for q in n[::-1]]
            self._f([k - v0 + nv for k in self.f[i]][::-1], self.mats[self.m[i]], self.s[i])

    def mark(self):
        return len(self.v), len(self.f)

    def finish(self):
        _glass()
        me = bpy.data.meshes.new(self.name)
        me.from_pydata(self.v, [], self.f)
        for m in self.mats:
            me.materials.append(material(m))
        me.polygons.foreach_set("material_index", self.m)
        me.polygons.foreach_set("use_smooth", self.s)
        me.update()
        nl, npoly = len(me.loops), len(me.polygons)
        cn = np.empty(nl * 3, np.float32); me.corner_normals.foreach_get("vector", cn); cn = cn.reshape(-1, 3)
        st = np.empty(npoly, np.int32); me.polygons.foreach_get("loop_start", st)
        for i, n in self.nm.items():
            cn[st[i]:st[i] + len(n)] = n
        cn /= np.maximum(np.linalg.norm(cn, axis=1, keepdims=True), 1e-9)
        # box projection at real scale
        co = np.array(self.v, np.float32); li = np.empty(nl, np.int32); me.loops.foreach_get("vertex_index", li)
        fn = np.empty(npoly * 3, np.float32); me.polygons.foreach_get("normal", fn); fn = np.abs(fn.reshape(-1, 3))
        tot = np.empty(npoly, np.int32); me.polygons.foreach_get("loop_total", tot)
        ax = np.repeat(fn.argmax(1), tot)
        tile = np.repeat(np.array([TILE.get(MATS[self.mats[k]][0], 1.0) for k in self.m], np.float32), tot)
        c = co[li]
        U = np.where(ax == 0, c[:, 1], c[:, 0]) / tile; W = np.where(ax == 2, c[:, 1], c[:, 2]) / tile
        for i, p in self.uvs.items():
            U[st[i]:st[i] + tot[i]], W[st[i]:st[i] + tot[i]] = p
        me.uv_layers.new(name="UVMap").data.foreach_set("uv", np.stack([U, W], 1).ravel())
        me.normals_split_custom_set([tuple(map(float, n)) for n in cn])
        o = bpy.data.objects.new(self.name, me)
        bpy.context.scene.collection.objects.link(o)
        return o

    # ---- solids
    def rev(self, prof, mat, at=(0, 0, 0), axis=(0, 0, 1), n=20, sharp=38, wob=None):
        """Turned solid. prof = (radius, height along axis), traced from the bottom centre outwards and up."""
        at, ax = np.array(at, float), np.array(axis, float); ax /= np.linalg.norm(ax)
        u = np.cross(ax, (0, 0, 1) if abs(ax[2]) < .9 else (1, 0, 0)); u /= np.linalg.norm(u); w = np.cross(ax, u)
        t = np.arange(n) * 2 * math.pi / n
        D = np.outer(np.cos(t), u) + np.outer(np.sin(t), w)
        for run, nr in _split(prof, sharp, lambda d: np.array((d[1], -d[0]))):
            P = np.concatenate([at + D * r + ax * h for r, h in run])
            N = np.concatenate([D * a + ax * b for a, b in nr])
            F = [(i * n + k, i * n + (k + 1) % n, (i + 1) * n + (k + 1) % n, (i + 1) * n + k) for i in range(len(run) - 1) for k in range(n)]
            for i, f in enumerate(F):   # collapse the pole into triangles
                r0, r1 = run[i // n][0], run[i // n + 1][0]
                F[i] = (f[0], f[2], f[3]) if r0 < 1e-6 else (f[0], f[1], f[2]) if r1 < 1e-6 else f
            self.add(P, N, F, mat)

    def sweep(self, P, N, prof, mat, closed=False, caps=False, sharp=38, scale=None, t0=None):
        """Sweep a profile (a across, b along N) down a path. Trace it left to right over the outside."""
        P, N = np.asarray(P, float), np.asarray(N, float)
        if N.ndim == 1:
            N = np.repeat(N[None], len(P), 0)
        if closed:
            T = np.roll(P, -1, 0) - np.roll(P, 1, 0)
        else:
            d = np.diff(P, axis=0); d /= np.maximum(np.linalg.norm(d, axis=1, keepdims=True), 1e-9)
            T = np.vstack([d[:1], d[:-1] + d[1:], d[-1:]])
        T /= np.maximum(np.linalg.norm(T, axis=1, keepdims=True), 1e-9)
        if t0 is not None: T[0] = t0                # path starting on the mirror plane
        N = N - T * (N * T).sum(1, keepdims=True); N /= np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-9)
        B, n = np.cross(N, T), len(P)
        sc = np.ones(n) if scale is None else np.asarray(scale, float)
        for run, nr in _split(prof, sharp, lambda d: np.array((-d[1], d[0]))):
            Q = np.concatenate([P + B * (a * sc)[:, None] + N * (b * sc)[:, None] for a, b in run])
            M = np.concatenate([B * a + N * b for a, b in nr])
            F = [(i * n + k, i * n + (k + 1) % n, (i + 1) * n + (k + 1) % n, (i + 1) * n + k)
                 for i in range(len(run) - 1) for k in range(n if closed else n - 1)]
            self.add(Q, M, F, mat)
        if caps:
            for k, s in ((0, -1), (-1, 1)):
                q = [P[k] + B[k] * a * sc[k] + N[k] * b * sc[k] for a, b in (prof[:-1] if np.allclose(prof[0], prof[-1]) else prof)]
                self.add(q, [T[k] * s] * len(q), [range(len(q))], mat if isinstance(mat, str) else mat[0], False)

    def rod(self, P, r, mat, n=8, caps=True, scale=None):
        P = np.asarray(P, float)
        d = P[-1] - P[0]
        up = np.array((0, 0, 1.)) if abs(d[2]) < .8 * np.linalg.norm(d) or np.linalg.norm(d) < 1e-6 else np.array((0, 1., 0))
        prof = [(-r * math.cos(2 * math.pi * k / n), r * math.sin(2 * math.pi * k / n)) for k in range(n)]
        self.sweep(P, up, prof + prof[:1], mat, caps=caps, sharp=62 if n > 5 else 30, scale=scale)

    def rbox(self, x0, x1, y0, y1, z0, z1, mat, c=.008, rot=None, at=(0, 0, 0)):
        """Box with softened edges; optional 3x3 rotation about at."""
        lo, hi = np.array((x0, y0, z0), float), np.array((x1, y1, z1), float)
        c = min(c, *(abs(hi - lo) * .45))
        P, N, F, ix = [], [], [], {}
        for ax in range(3):
            for s in (0, 1):
                for a in (0, 1):
                    for b in (0, 1):
                        k = [0, 0, 0]; k[ax], k[(ax + 1) % 3], k[(ax + 2) % 3] = s, a, b
                        p = np.where(np.array(k) == 1, hi, lo).astype(float)
                        for q in ((ax + 1) % 3, (ax + 2) % 3):
                            p[q] += -c if k[q] else c
                        nn = [0, 0, 0]; nn[ax] = 2 * s - 1
                        ix[(ax, *k)] = len(P); P.append(p); N.append(nn)
                q = lambda a, b: ix[(ax, *[s if i == ax else a if i == (ax + 1) % 3 else b for i in range(3)])]
                F.append((q(0, 0), q(1, 0), q(1, 1), q(0, 1)))
        for ax in range(3):
            o1, o2 = (ax + 1) % 3, (ax + 2) % 3
            for a in (0, 1):
                for b in (0, 1):
                    def g(f, t):
                        k = [0, 0, 0]; k[ax], k[o1], k[o2] = t, a, b
                        return ix[(f, *k)]
                    F.append((g(o1, 0), g(o1, 1), g(o2, 1), g(o2, 0)))
        for k in np.ndindex(2, 2, 2):
            F.append(tuple(ix[(ax, *k)] for ax in range(3)))
        P, N = np.array(P), np.array(N, float)
        if rot is not None:
            R = np.array(rot, float); P, N = P @ R.T, N @ R.T
        self.add(P + np.array(at), N, F, mat)

    def skin(self, rings, mat, caps=True, smooth=True, closed=True):
        """Loft of convex rings, wound outwards."""
        R = [np.asarray(r, float) for r in rings]; n = len(R[0]); base = len(self.v)
        cen = [r.mean(0) for r in R]
        for r in R:
            self.v += [tuple(p) for p in r]
        for i in range(len(R) - 1):
            for k in range(n if closed else n - 1):
                j = (k + 1) % n
                q = [R[i][k], R[i][j], R[i + 1][j], R[i + 1][k]]
                nn = np.cross(q[2] - q[0], q[3] - q[1])
                f = [base + i * n + k, base + i * n + j, base + i * n + n + j, base + i * n + n + k]
                if np.dot(nn, (q[0] + q[1] + q[2] + q[3]) / 4 - (cen[i] + cen[i + 1]) / 2) < 0:
                    f.reverse()
                self._f(f, mat, smooth)
        if caps:
            for k, o in ((0, 1), (-1, -2)):
                d = cen[k] - cen[o]
                self.add(R[k], [d / np.linalg.norm(d)] * n, [range(n)], mat, False)


def _split(prof, sharp, nf):
    """Break a profile at sharp corners; yields (points, unit normals) runs."""
    p = [np.array(q, float) for q in prof]
    ds = [(b - a) / max(np.linalg.norm(b - a), 1e-9) for a, b in zip(p, p[1:])]
    ns, cl = [nf(d) for d in ds], np.allclose(p[0], p[-1])
    cs = math.cos(math.radians(sharp))
    run, nr = [p[0]], [ns[0] if not (cl and np.dot(ns[0], ns[-1]) > cs) else ns[0] + ns[-1]]
    for i in range(1, len(p)):
        if i == len(p) - 1:
            run.append(p[i]); nr.append(ns[-1] if not (cl and np.dot(ns[0], ns[-1]) > cs) else ns[0] + ns[-1])
        elif np.dot(ns[i - 1], ns[i]) > cs:
            run.append(p[i]); nr.append(ns[i - 1] + ns[i])
        else:
            run.append(p[i]); nr.append(ns[i - 1])
            yield run, [q / np.linalg.norm(q) for q in nr]
            run, nr = [p[i]], [ns[i]]
    yield run, [q / np.linalg.norm(q) for q in nr]


def _glass():
    """Preview stand-in for the engine's translucent glass: thin, dark, reflective, see-through."""
    for name, a in (("VhGlass", .30), ("VhGlassWarm", .22)):
        if not bpy.data.materials.get("M_" + name):
            p = next(n for n in material(name).node_tree.nodes if n.type == "BSDF_PRINCIPLED"); p.inputs["Alpha"].default_value = a


# ------------------------------------------------------------------ curves and trimmed surfaces
class Keys:
    """Smooth functions of one variable through key rows (x, a, b, ...)."""
    def __init__(self, rows, soft=.05):
        r = np.array(sorted(rows), float); x, Y = r[:, 0], r[:, 1:]
        self.t = np.arange(x[0] - .4, x[-1] + .4, .004); self.c = []
        for k in range(Y.shape[1]):
            y = Y[:, k]; h = np.diff(x); d = np.diff(y) / h
            g = np.zeros(len(x)); g[0], g[-1] = d[0], d[-1]
            for i in range(1, len(x) - 1):
                if d[i - 1] * d[i] > 0:
                    w1, w2 = 2 * h[i] + h[i - 1], h[i] + 2 * h[i - 1]
                    g[i] = (w1 + w2) / (w1 / d[i - 1] + w2 / d[i])
            i = np.clip(np.searchsorted(x, self.t) - 1, 0, len(x) - 2); s = (self.t - x[i]) / h[i]; q = np.clip(s, 0, 1)
            v = ((1 + 2 * q) * (1 - q) ** 2 * y[i] + q * (1 - q) ** 2 * h[i] * g[i] + q * q * (3 - 2 * q) * y[i + 1] + q * q * (q - 1) * h[i] * g[i + 1])
            v += np.where(s < 0, s * h[i] * g[0], np.where(s > 1, (s - 1) * h[i] * g[-1], 0))
            if soft:
                m = int(3 * soft / .004); k_ = np.exp(-.5 * (np.arange(-m, m + 1) * .004 / soft) ** 2); k_ /= k_.sum()
                e = np.concatenate([v[0] + (v[1] - v[0]) * np.arange(-m, 0), v, v[-1] + (v[-1] - v[-2]) * np.arange(1, m + 1)])
                v = np.convolve(e, k_, "valid")
            self.c.append(v)

    def __call__(self, x):
        r = [np.interp(x, self.t, c) for c in self.c]
        return r[0] if len(r) == 1 else r


def frame(S, uv, h=2e-3):
    """Point, unit normal and derivatives of a surface at uv (n, 2). Normal sign follows S.sign."""
    u, v = uv[:, 0], uv[:, 1]
    P = S(u, v)
    a, b = (S(u + h, v) - S(u - h, v)) / (2 * h), (S(u, v + h) - S(u, v - h)) / (2 * h)
    n = np.cross(a, b) * S.sign
    l = np.linalg.norm(n, axis=1, keepdims=True)
    return P, n / np.maximum(l, 1e-12), a, b


class Surf:
    def __init__(self, fn, sign, box, metric=1.0):
        self.fn, self.sign, self.box, self.metric = fn, sign, box, metric   # box: u0, u1, v0, v1

    def __call__(self, u, v):
        return self.fn(np.asarray(u, float), np.asarray(v, float))

    def inv(self, pts, axes, box=None):
        """uv of points given by two of their coordinates, for example axes (0, 2) for a side view."""
        T = np.asarray(pts, float); u0, u1, v0, v1 = box or self.box
        gu, gv = [g.ravel() for g in np.meshgrid(np.linspace(u0, u1, 90), np.linspace(v0, v1, 90))]
        G = self(gu, gv)[:, axes]
        k = ((T[:, None] - G[None]) ** 2).sum(2).argmin(1)
        uv = np.stack([gu[k], gv[k]], 1)
        for _ in range(14):
            P, _, a, b = frame(self, uv)
            r = T - P[:, axes]; a, b = a[:, axes], b[:, axes]
            det = a[:, 0] * b[:, 1] - a[:, 1] * b[:, 0]; det = np.where(np.abs(det) < 1e-7, 1e-7, det)
            d = np.stack([(r[:, 0] * b[:, 1] - r[:, 1] * b[:, 0]) / det, (a[:, 0] * r[:, 1] - a[:, 1] * r[:, 0]) / det], 1)
            uv += np.clip(d, -.12, .12); uv[:, 0] = np.clip(uv[:, 0], u0, u1); uv[:, 1] = np.clip(uv[:, 1], v0, v1)
        return uv

    def shift(self, uv, dist, closed=False):
        """Offset a path sideways on the surface by a distance in metres (positive = left of travel seen from outside)."""
        P, N, a, b = frame(self, uv)
        if closed:
            T = np.roll(P, -1, 0) - np.roll(P, 1, 0)
        else:
            T = np.vstack([P[1:2] - P[:1], P[2:] - P[:-2], P[-1:] - P[-2:-1]])
        T /= np.maximum(np.linalg.norm(T, axis=1, keepdims=True), 1e-9)
        B = np.cross(N, T) * dist
        aa, bb, ab, ra, rb = (a * a).sum(1), (b * b).sum(1), (a * b).sum(1), (B * a).sum(1), (B * b).sum(1)
        det = aa * bb - ab * ab
        return uv + np.stack([(ra * bb - rb * ab) / det, (rb * aa - ra * ab) / det], 1)


def rounded(pts, r, n=4):
    """Polygon with rounded corners (r: one radius or one for each corner)."""
    p = [np.array(q, float) for q in pts]; r = [r] * len(p) if np.isscalar(r) else r; out = []
    for i, q in enumerate(p):
        a, b = p[i - 1] - q, p[(i + 1) % len(p)] - q
        la, lb = np.linalg.norm(a), np.linalg.norm(b); d = min(r[i], la * .48, lb * .48)
        if d < 1e-4:
            out.append(q); continue
        s, e = q + a / la * d, q + b / lb * d
        out += [(1 - t) ** 2 * s + 2 * t * (1 - t) * (q * .82 + (s + e) * .09) + t * t * e for t in np.linspace(0, 1, n)]
    return np.array(out)


def dense(p, step, closed=True):
    p = np.asarray(p, float); q = np.vstack([p, p[:1]]) if closed else p; out = []
    for a, b in zip(q, q[1:]):
        n = max(1, int(math.ceil(np.linalg.norm(b - a) / step - .2)))
        out += [a + (b - a) * k / n for k in range(n)]
    return np.array(out if closed else out + [q[-1]])


def inside(p, poly):
    x, y = p[:, 0][:, None], p[:, 1][:, None]
    a, b = poly, np.roll(poly, -1, 0)
    with np.errstate(divide="ignore", invalid="ignore"):
        c = ((a[:, 1] > y) != (b[:, 1] > y)) & (x < (b[:, 0] - a[:, 0]) * (y - a[:, 1]) / (b[:, 1] - a[:, 1]) + a[:, 0])
    return c.sum(1) % 2 == 1


def trim(m, S, us, vs, mat, outer=None, holes=(), zones=(), grooves=(), off=0.0, flip=False):
    """Mesh the part of S inside outer and outside every hole. zones: (polygon, material). grooves: (path, width, closed)."""
    us, vs = np.asarray(us, float), np.asarray(vs, float)
    if outer is None:
        outer = np.array([(u, vs[0]) for u in us] + [(us[-1], v) for v in vs[1:]] + [(u, vs[-1]) for u in us[::-1][1:]] + [(us[0], v) for v in vs[::-1][1:-1]])
    loops, bands = [(outer, True)] + [(h, True) for h in holes] + [(z[0], True) for z in zones], []
    for path, w, closed in grooves:
        a, b = S.shift(path, w / 2, closed), S.shift(path, -w / 2, closed)
        bands.append((a, b) if closed else (np.vstack([a, b[::-1]]), None))
        loops += [(a, True), (b, True)] if closed else [(np.vstack([a, b[::-1]]), True)]
        (Pa, Na, *_), (Pb, Nb, *_), (Pc, Nc, *_) = frame(S, a), frame(S, b), frame(S, path)
        n = len(path); Pc = Pc - Nc * w * 1.5
        F = [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n if closed else n - 1)]
        m.add(np.vstack([Pa, Pc]), np.vstack([Nc, Nc]), F, "VhGap"); m.add(np.vstack([Pc, Pb]), np.vstack([Nc, Nc]), F, "VhGap")
    k = np.array((1.0, S.metric))
    pts, edges, segs = [], [], []
    for lp, _ in loops:
        q = lp * k; i = len(pts); pts += list(q); n = len(q)
        edges += [(i + j, i + (j + 1) % n) for j in range(n)]; segs.append((q, np.roll(q, -1, 0)))
    A, B = np.vstack([s[0] for s in segs]), np.vstack([s[1] for s in segs])
    gu, gv = [g.ravel() for g in np.meshgrid(us, vs)]
    du, dv = np.gradient(us), np.gradient(vs) * S.metric
    lim = np.minimum(*[g.ravel() for g in np.meshgrid(du, dv)]) * .42
    G = np.stack([gu, gv], 1) * k
    AB = B - A; L2 = np.maximum((AB ** 2).sum(1), 1e-14)
    t = np.clip(((G[:, None] - A) * AB).sum(2) / L2, 0, 1)
    D = np.sqrt((((A + AB * t[..., None]) - G[:, None]) ** 2).sum(2)).min(1)
    G = G[(D > lim) & inside(G / k, outer)]
    vv, _, ff, *_ = delaunay_2d_cdt([Vector(p) for p in pts + list(G)], edges, [], 0, 1e-6)
    uv = np.array([(p[0], p[1]) for p in vv]) / k; F = np.array(ff)
    c = uv[F].mean(1)
    keep = inside(c, outer)
    for h in holes:
        keep &= ~inside(c, h)
    for a, b in bands:
        keep &= ~(inside(c, a) if b is None else inside(c, a) ^ inside(c, b))
    F, c = F[keep], c[keep]
    mats = np.array([mat] * len(F), object)
    for z, zm in zones:
        mats[inside(c, z)] = zm
    P, N, *_ = frame(S, uv)
    m.add(P + N * off, -N if flip else N, F, list(mats))


def reveal(m, S, poly, d0, d1, mat, closed=True, cen=None):
    """Wall around a hole from offset d0 to d1, facing the middle of the hole."""
    P, N, *_ = frame(S, poly); n = len(P); cen = P.mean(0) if cen is None else np.array(cen)
    T = np.roll(P, -1, 0) - np.roll(P, 1, 0) if closed else np.gradient(P, axis=0)
    I = np.cross(N, T); I /= np.maximum(np.linalg.norm(I, axis=1, keepdims=True), 1e-9)
    if ((cen - P) * I).sum() < 0:
        I = -I
    F = [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n if closed else n - 1)]
    m.add(np.vstack([P + N * d0, P + N * d1]), np.vstack([I, I]), F, mat)


def bead(m, S, path, w, h, mat, closed=False, off=0.0, sink=.003, caps=False):
    P, N, *_ = frame(S, path)
    m.sweep(P + N * off, N, [(-w / 2, -sink), (-w * .30, h * .85), (w * .30, h * .85), (w / 2, -sink)], mat, closed, caps, 80)


def pane(m, S, poly, off, mat="VhGlass", step=.16, both=False):
    lo, hi = poly.min(0), poly.max(0)
    us = np.linspace(lo[0], hi[0], max(3, int((hi[0] - lo[0]) / step) + 2)); vs = np.linspace(lo[1], hi[1], 4)
    trim(m, S, us, vs, mat, poly, off=off)
    if both:
        trim(m, S, us, vs, mat, poly, off=off - .004, flip=True)


# ------------------------------------------------------------------ car parts
def nose(u, x0, xe, p=2.4):
    """Blunt end cap for a body: beyond x0 the section shrinks to nothing at xe. Returns x and the shrink factor."""
    s = np.clip((u - x0) / (xe - x0), 0, .9995) * math.pi / 2
    return np.where((u - x0) * np.sign(xe - x0) > 0, x0 + (xe - x0) * np.sin(s), u), np.cos(s) ** (2 / p)


def quarter(v, p):
    """Unit superellipse quarter for v 0..1: (rises 0->1, falls 1->0)."""
    s, c = np.abs(np.sin(v * math.pi / 2)), np.abs(np.cos(v * math.pi / 2))
    r = (s ** p + c ** p) ** (-1 / p)
    return s * r * np.sign(v + 1e-12), c * r


def hull(keys, tail, front, metric=.55):
    """Lower body. Rows: x, top, half width, height of widest point, sill width, sill height, roundness, nose centre height."""
    K = Keys(keys)
    def fn(u, v):
        x, e1 = nose(u, *tail); x2, e2 = nose(u, *front)
        x, e = np.where(u < 0, x, x2), np.where(u < 0, e1, e2)
        zt, wm, zm, wr, zr, p, zc = K(x)
        s, c = quarter(np.minimum(v, 1), p); S, C = quarter(np.maximum(v, 1) - 1, 14.0)
        y = np.where(v <= 1, wm * s, C * (wm - (wm - wr) * S ** 2)); z = np.where(v <= 1, zm + (zt - zm) * c, zm - (zm - zr) * S)
        return np.stack([x, y * e, zc + (z - zc) * e], -1)
    S = Surf(fn, 1, (tail[1], front[1], 0, 1.55), metric); S.K = K
    return S


def half_breadth(S, x, z):
    """Half width of a hull at height z (ignores the end caps)."""
    zt, wm, zm, wr, zr, p, _ = S.K(x)
    a = np.clip((z - zm) / (zt - zm), 0, 1); b = np.clip((zm - z) / (zm - zr), 0, 1)
    return np.where(z > zt, 0, np.where(z > zm, wm * (1 - a ** p) ** (1 / p), wm - (wm - wr) * b ** 2))


def greenhouse(keys, sweep_f, sweep_r, flare=.03):
    """Roof and pillars. Rows: x, top, base half width, base height, roundness, lean."""
    K = Keys(keys, .03)
    def fn(u, v):
        zt, W, zb, p, lean = K(u)
        s, c = quarter(v, p); h = np.maximum(zt - zb, .004)
        q = c * h
        y = W * s - lean * (np.abs(q) / .55) ** 1.4 * s + flare * np.exp(-q / .022) * s
        f = np.clip((u - .15) / .3, 0, 1); f = f * f * (3 - 2 * f); r = np.clip((-u - 1.0) / .5, 0, 1); r = r * r * (3 - 2 * r)
        return np.stack([u - f * sweep_f * np.abs(y) ** 1.35 + r * sweep_r * y ** 2, y, zb + q], -1)
    return Surf(fn, 1, (keys[-1][0], keys[0][0], 0, 1), .85)


def pontoon(keys, end, pod=None):
    """Fender in polar form about a moving axis. Rows: x, axis y, half width, axis z, rise, drop, roundness. v = angle in radians,
    0 outboard, pi/2 crown, pi inboard."""
    K = Keys(keys, .06)
    def polar(u, v):
        x, e = nose(u, *end)
        yc, w, za, ht, hb, p = K(x)
        w, h = w * e + 1e-4, np.where(np.sin(v) > 0, ht, hb) * e + 1e-4
        r = ((np.abs(np.cos(v)) / w) ** p + (np.abs(np.sin(v)) / h) ** p) ** (-1 / p)
        if pod:                                    # lamp housing melts into the fender
            x0, x1, rp, k = pod
            b = rp * np.sqrt(np.clip((x - x0) / (x1 - x0), 0, 1) * 1.0)
            r = .5 * (r + b + np.sqrt((r - b) ** 2 + (k * np.clip((x - x0) / .2, 0, 1)) ** 2 + 1e-8))
        return x, yc, za, r
    def fn(u, v):
        x, yc, za, r = polar(u, v)
        return np.stack([x, yc + r * np.cos(v), za + r * np.sin(v)], -1)
    lo, hi = min(keys[0][0], keys[-1][0], end[1]), max(keys[0][0], keys[-1][0], end[1])
    return Surf(fn, -1, (lo, hi, -1.7, 4.6), .27)


def seam(A, B, us):
    """Path on the roof surface B where it dives into the hull A."""
    va, jv = np.linspace(.45, 1, 220), []
    for u in us:
        P = B(np.full(220, u), va); d = P[:, 1] - half_breadth(A, P[:, 0], P[:, 2]); k = np.where((d[1:] < 0) & (d[:-1] >= 0))[0]
        jv.append(1.0 if not len(k) else va[k[0]] + (va[1] - va[0]) * d[k[0]] / (d[k[0]] - d[k[0] + 1]))
    jv = np.array(jv); jv[1:-1] = .25 * jv[:-2] + .5 * jv[1:-1] + .25 * jv[2:]
    return np.stack([us, jv], 1)


def fender(m, F, body, us, base, arch, paint, full=None, lamp_end=None, inner=.47, joint=True, cut_in=3.6):
    """Trim a pontoon to its body and wheel arch, then add the rolled lip, welt and wheel housing.
    base(x) = height of the lower edge; arch = (x, z, radius); full(u) true where the section closes on itself."""
    ax, az, R = arch
    d = R * np.cos(np.linspace(0, math.pi, 23)); extra = ax + d
    ua = np.unique(np.round(np.concatenate([us, extra]), 5))
    gap = np.diff(ua, prepend=ua[0] - 1); ua = ua[(gap > .012) | np.isin(ua, np.round(extra, 5))]
    ang = np.linspace(-1.75, 4.55, 640)
    low, top, keep = [], [], []
    for u in ua:
        P = F(np.full_like(ang, u), ang); x = P[0, 0]
        zl = base(x); q = R * R - (x - ax) ** 2
        if q > 0: zl = max(zl, az + math.sqrt(q))
        i0 = 178                                   # angle zero
        down = np.where(P[:i0, 2] < zl)[0]
        lo = ang[0] if len(down) == 0 else np.interp(zl, [P[down[-1], 2], P[down[-1] + 1, 2]], [ang[down[-1]], ang[down[-1] + 1]])
        if zl > P[i0, 2]:
            up = np.where(P[i0:, 2] > zl)[0]; lo = ang[i0 + up[0]] if len(up) else ang[0]
        if full and full(x):
            hi = -1.75 + 2 * math.pi
        else:
            ins = P[:, 1] < half_breadth(body, np.full_like(ang, x), P[:, 2])
            j = np.where(ins & (ang > max(lo, -.2)))[0]
            hi = ang[j[0]] if len(j) else cut_in
        low.append(lo); top.append(hi); keep.append(hi > lo + .02)
    low, top, keep = np.array(low), np.array(top), np.array(keep)
    ua, low, top = ua[keep], low[keep], top[keep]
    lo_path, hi_path = np.stack([ua, low], 1), np.stack([ua, top], 1)
    step = lambda p: np.array([q for a, b in zip(p, p[1:]) for q in (a + (b - a) * t for t in np.linspace(0, 1, 1 + max(1, int(abs(b[1] - a[1]) / .22)), endpoint=False))] + [p[-1]])
    e1 = step(np.array([lo_path[-1], hi_path[-1]])); e0 = step(np.array([hi_path[0], lo_path[0]]))
    outer = np.vstack([step(lo_path)[:-1], e1[:-1], step(hi_path)[::-1][:-1], e0[:-1]])
    trim(m, F, us, np.linspace(-1.75, 4.55, 28), paint, outer)
    P, N, *_ = frame(F, lo_path)
    rl = low > -1.74; m.sweep(P[rl], N[rl], [(-.007, -.012), (-.007, .001), (.004, .004), (.006, -.012)], paint, sharp=100)
    if joint:                                      # welt: the beaded strip clamped between fender and body
        k = [i for i in range(len(ua)) if not (full and full(F(ua[i:i + 1], top[i:i + 1])[0, 0]))]
        Pw, Nw, *_ = frame(F, hi_path[k]); m.sweep(Pw, Nw, [(-.006, -.004), (0, .005), (.006, -.004)], "VhRubber", sharp=100)
    sel = [i for i, p in enumerate(P) if (p[0] - ax) ** 2 <= R * R + 1e-6 and p[2] > az - .02]
    Q = P[sel]; n = len(Q); D = np.stack([ax - Q[:, 0], 0 * Q[:, 0], az - Q[:, 2]], 1); D /= np.linalg.norm(D, axis=1, keepdims=True)
    I = Q.copy(); I[:, 1] = inner
    m.add(np.vstack([Q, I]), np.vstack([D, D]), [(i, i + 1, n + i + 1, n + i) for i in range(n - 1)], "VhChassis")
    m.add(np.vstack([I, [[ax, inner, az - .03]]]), [(0, 1, 0)] * (n + 1), [(i, i + 1, n) for i in range(n - 1)], "VhChassis")


def wheel(name, R=.35, rim=.212, w=.165, cap="VhChrome", paint="VhWheel", wall="VhWall", n=30, dual=False):
    """Tyre, pressed rim, trim ring and dished cap. Origin at the axle; the outer face looks to -Y."""
    m = VMesh(name); h = w / 2; Y = (0, -1, 0)
    side = [(rim + .002, .40 * w), (rim + .012, .455 * w), (rim + (R - rim) * .30, h * 1.03), (rim + (R - rim) * .52, h * 1.05), (rim + (R - rim) * .74, h * .97), (R - .014, h * .80)]
    g = .006; tread = [(R - .014, h * .80), (R - .005, h * .70), (R, h * .52)]
    for a in (.18, -.18):
        tread += [(R, h * (a + .045)), (R - g, h * a), (R, h * (a - .045))]
    tread += [(R, -h * .52), (R - .005, -h * .70), (R - .014, -h * .80)]
    m.rev([(r, -y) for r, y in (side[0], side[3], side[5])], "VhRubber", axis=Y, n=n, sharp=60)           # inner wall
    m.rev([(r, -y) for r, y in tread], "VhRubber", axis=Y, n=n, sharp=30)
    out = [(r, y) for r, y in side[::-1]]
    if wall:
        m.rev(out[:2], "VhRubber", axis=Y, n=n, sharp=60); m.rev(out[1:4], wall, axis=Y, n=n, sharp=60); m.rev(out[3:], "VhRubber", axis=Y, n=n, sharp=60)
    else:
        m.rev(out, "VhRubber", axis=Y, n=n, sharp=60)
    # shoulder lugs: short blocks that give the tyre a cut edge
    for k in range(n):
        a = 2 * math.pi * k / n; c, s = math.cos(a), math.sin(a)
        for sy in (-1,):
            u = np.array((c, 0, s)); t = np.array((-s, 0, c)); b = 2 * math.pi * R / n * .27; y0, y1 = sy * h * .56, sy * h * .815
            q = [u * (R + .0030) + t * b + (0, y0, 0), u * (R + .0030) - t * b + (0, y0, 0), u * (R - .0115) - t * b + (0, y1, 0), u * (R - .0115) + t * b + (0, y1, 0)]
            m.add(q, [u * .8 + np.array((0, sy * .6, 0))] * 4, [(0, 1, 2, 3)], "VhRubber", False)
    o = .40 * w
    m.rev([(rim + .010, o + .004), (rim + .008, o + .010), (rim - .004, o + .012), (rim - .014, o + .004), (rim - .020, o - .010)], "VhChrome", axis=Y, n=n)
    m.rev([(rim - .018, o - .008), (rim - .034, o - .030), (rim - .060, o - .034), (.142, o - .020), (.128, o - .006), (.112, o - .006)], paint, axis=Y, n=n)
    for k in range(5):                             # hand holes near the rim edge read as dark slots
        a = 2 * math.pi * (k + .5) / 5
        P = [np.array((math.cos(a + t) * (rim - .048), -(o - .0325), math.sin(a + t) * (rim - .048))) for t in np.linspace(-.17, .17, 5)]
        m.sweep(P, (0, -1, 0), [(-.010, .0005), (.010, .0005)], "VhGap")
    m.rev([(.122, o - .010), (.122, o + .002), (.114, o + .010), (.098, o + .017), (.090, o + .013), (.082, o + .017), (.055, o + .030), (.026, o + .037), (0, o + .042)], cap, axis=Y, n=20)
    m.rev([(0, -.40 * w - .004), (.15, -.40 * w - .004), (.165, -.30 * w), (rim - .012, -.30 * w), (rim + .006, -.41 * w)], "VhChassis", axis=Y, n=16)   # drum and rim back
    if dual:
        q = VMesh("tmp"); q.merge(m); m.merge(q, (0, w + .055, 0))
    return m


def torus(m, at, axis, R, r, mat, n=28, k=8, a0=0, a1=2 * math.pi):
    ax = np.array(axis, float); ax /= np.linalg.norm(ax); u = np.cross(ax, (0, 1, 0)); u /= np.linalg.norm(u); w = np.cross(ax, u)
    full = a1 - a0 > 6.28; t = np.linspace(a0, a1, n + (0 if full else 1), endpoint=not full)
    D = np.outer(np.cos(t), u) + np.outer(np.sin(t), w); prof = [(-r * math.cos(2 * math.pi * i / k), r * math.sin(2 * math.pi * i / k)) for i in range(k)]
    m.sweep(np.array(at) + D * R, D, prof + prof[:1], mat, closed=full, sharp=62)


def cushion(m, x0, x1, hw, z0, z1, mat, rake=0.0, bulge=.03, flutes=0, face=1, y0=0.0):
    """Upholstered block across the car: rounded, slightly crowned, with sewn flutes on its face (+x when face = 1, top when 0)."""
    rings = []; n = 14
    cx, cz, hx, hz = (x0 + x1) / 2, (z0 + z1) / 2, (x1 - x0) / 2, (z1 - z0) / 2
    ys = np.concatenate([[-1, -.985, -.95], np.linspace(-.9, .9, max(5, flutes * 2 + 1)), [.95, .985, 1]])
    for t in ys:
        e = (1 - min(1, max(0, (abs(t) - .9) / .1)) ** 2.5 * .45)
        fl = .008 * abs(math.cos((t + .9) / 1.8 * math.pi * flutes)) ** .6 if flutes and abs(t) <= .9 else 0
        r = []
        for k in range(n):
            a = 2 * math.pi * k / n; c, s = math.cos(a), math.sin(a); q = (abs(c) ** 4 + abs(s) ** 4) ** -.25
            px, pz = c * q * hx * e, s * q * hz * e
            if face == 1 and c > .3: px += (bulge * (1 - (pz / hz) ** 2) - fl)
            if face == 0 and s > .3: pz += (bulge * (1 - (px / hx) ** 2) - fl)
            r.append((cx + px - rake * pz, y0 + t * hw, cz + pz))
        rings.append(r)
    m.skin(rings, mat)


# ------------------------------------------------------------------ sedan
def lamp_unit(m, at, axis, r, mat="VhLens", ring="VhChrome"):
    """Headlamp: bright rim, fluted glass dome."""
    m.rev([(r * 1.10, -.05), (r * 1.13, -.012), (r * 1.10, .006), (r * 1.02, .014), (r * .95, .010), (r * .93, .002)], ring, at, axis, 28, 50)
    m.rev([(r * .94, .002), (r * .80, .014), (r * .50, .026)], mat, at, axis, 24); m.rev([(r * .50, .026), (r * .28, .032), (0, .034)], "VhBeam", at, axis, 16)
    # moulded flutes and the clamp screw make the glass read as glass
    ax = np.array(axis, float); ax /= np.linalg.norm(ax); sd = np.cross((0, 0, 1), ax)
    for t in np.linspace(-.7, .7, 7):
        hh = math.sqrt(1 - t * t) * .86; q = np.linspace(-hh, hh, 5); d = np.sqrt(q ** 2 + t * t)
        P = np.array(at) + np.outer(q * r, (0, 0, 1)) + sd * t * r + np.outer(np.interp(d, [0, .28, .5, .8, .94], [.034, .032, .026, .014, .002]) + .0004, ax)
        m.sweep(P, ax, [(-.003, 0), (0, .0025), (.003, 0)], mat, sharp=100)
    m.rev([(.006, 0), (.005, .008), (0, .009)], ring, np.array(at) + ax * .012 + np.array((0, 0, -r * 1.05)), ax, 6)


def sedan_shapes():
    A = hull([(-2.60, 1.00, .62, .76, .56, .42, 2.5, .74), (-2.15, 1.06, .705, .79, .64, .39, 2.6, .74), (-1.8, 1.13, .765, .84, .70, .35, 2.9, .74),
              (-1.3, 1.16, .810, .88, .745, .325, 3.2, .74), (-.4, 1.165, .828, .90, .762, .315, 3.6, .8), (.4, 1.165, .815, .90, .752, .315, 3.6, .84),
              (.9, 1.168, .745, .90, .70, .34, 3.2, .84), (1.4, 1.150, .610, .885, .58, .38, 2.8, .84), (1.9, 1.100, .470, .86, .46, .45, 2.5, .84),
              (2.40, 1.01, .405, .84, .40, .55, 2.4, .84)], (-2.14, -2.56, 2.5), (1.92, 2.385, 2.3))
    B = greenhouse([(.925, .97, .57, .94, 4.6, .10), (.885, 1.105, .60, .94, 4.8, .10), (.855, 1.166, .625, .96, 5.0, .10), (.74, 1.277, .672, 1.00, 5.0, .105), (.46, 1.553, .705, 1.04, 4.6, .115), (.24, 1.655, .722, 1.05, 3.7, .12),
                    (-.1, 1.705, .735, 1.05, 3.1, .12), (-.5, 1.715, .742, 1.05, 2.9, .12), (-.9, 1.695, .735, 1.05, 2.8, .12), (-1.3, 1.610, .702, 1.04, 2.7, .11),
                    (-1.6, 1.480, .650, 1.01, 2.6, .09), (-1.85, 1.300, .590, .98, 2.5, .07), (-2.03, 1.120, .54, .95, 2.5, .06), (-2.14, .98, .50, .92, 2.5, .05)], .20, .36, .010)
    F = pontoon([(2.46, .690, .245, .790, .150, .36, 2.4), (2.1, .692, .258, .785, .180, .40, 2.5), (1.62, .700, .264, .745, .240, .42, 2.6), (1.2, .702, .254, .690, .225, .36, 2.6),
                 (.9, .708, .215, .560, .175, .22, 2.4), (.66, .712, .150, .450, .110, .12, 2.3), (.46, .708, .105, .370, .045, .06, 2.2), (.3, .70, .07, .33, .02, .05, 2.2)], (1.86, 2.455, 2.7), (1.7, 2.40, .132, .05))
    R = pontoon([(-2.60, .680, .215, .690, .190, .28, 2.4), (-2.2, .700, .236, .715, .222, .34, 2.4), (-1.62, .712, .252, .715, .250, .37, 2.5), (-1.25, .712, .240, .665, .245, .33, 2.5),
                 (-.98, .712, .190, .540, .185, .20, 2.4), (-.78, .710, .140, .430, .105, .10, 2.3), (-.60, .705, .100, .360, .045, .06, 2.2), (-.45, .70, .07, .33, .02, .05, 2.2)], (-2.0, -2.545, 2.5))
    return A, B, F, R


WX, WY, WZ = 1.62, .805, .35


def sedan_body(name="SM_Sedan_Body", lamps=True, bay=None):  # bay: a hole in the hood, Art/chance.py
    m = VMesh(name); A, B, F, R = sedan_shapes(); mk = m.mark()
    lin = lambda a, b, s: np.linspace(a, b, max(2, int(round(abs(b - a) / s)) + 1))
    side = lambda S, pts, box=None: S.inv(pts, (0, 2), box)
    # ---- lower body
    us = np.concatenate([[-2.555, -2.54, -2.51, -2.47, -2.42, -2.36, -2.29, -2.21], lin(-2.13, 1.90, .135), [1.98, 2.06, 2.13, 2.19, 2.24, 2.28, 2.31, 2.335, 2.355, 2.37, 2.38]])
    vs = np.array([0, .16, .32, .44, .53, .61, .69, .78, .88, 1.0, 1.12, 1.24, 1.34, 1.385, 1.42, 1.495, 1.53, 1.62, 1.8, 2.0])
    hole = [(.64, -.02), (.62, .30), (.52, .60), (.2, .668), (-.5, .69), (-1.1, .655), (-1.4, .58), (-1.62, .40), (-1.70, .2), (-1.72, -.02)]
    hole = dense(hole, .09); hu = A.inv(hole, (0, 1), (-2.1, 1.5, -.1, .9))
    arch = np.array([(-WX + .435 * math.cos(t), WZ + .435 * math.sin(t)) for t in np.linspace(-.35, math.pi + .35, 25)])
    au = side(A, arch, (-2.3, -.8, .8, 2.0)); au = np.vstack([[(au[0, 0], 2.05)], au, [(au[-1, 0], 2.05)]])
    fr = np.array([(1.18, 2.05), (1.26, 1.03), (2.2, 1.0), (2.5, 1.0), (2.5, 2.05)]); fr = dense(fr, .1)
    drop = lambda x, z0, z1: side(A, np.stack([np.full(9, x), np.linspace(z0, z1, 9)], 1), (-1.5, 1.0, .3, 1.6))
    sx = np.concatenate([[.62], us[(us < .60) & (us > -.82)][::-1], [-.84]]); sill = side(A, np.stack([sx, np.full(len(sx), .392)], 1), (-1.5, 1.0, .9, 1.7))   # on the mesh lines
    lid = np.vstack([A.inv(dense(rounded([(-2.06, 0), (-2.06, .43), (-2.32, .455)], [0, .09, 0]), .06, False), (0, 1), (-2.45, -1.7, 0, 1.0)),
                     A.inv(dense(rounded([(.455, .90), (.44, .60), (0, .585)], [0, .10, 0]), .06, False), (1, 2), (-2.555, -2.2, .3, 2.0))])
    lid[0, 1] = 0
    hood = np.array([(u, .90) for u in lin(.96, 2.384, .1)]); cowl = np.array([(.96, v) for v in np.linspace(0, .90, 8)])
    trim(m, A, us, vs, "body", holes=[hu, au, fr] + ([] if bay is None else [bay]), zones=[(dense(np.vstack([(drop(.62, 1.085, .392)), drop(-.33, 1.085, .392)[::-1]]), .2), "door"), (np.array([(-2.6, 1.62), (2.5, 1.62), (2.5, 2.1), (-2.6, 2.1)]), "VhChassis")],
         grooves=[(drop(.62, 1.085, .392), .006, False), (drop(-.33, 1.085, .392), .006, False), (drop(-1.09, 1.085, .80), .006, False), (sill, .006, False),
                  (lid, .006, False), (hood, .006, False), (cowl, .006, False)])
    # ---- greenhouse
    ub = np.concatenate([[.92, .90, .88, .86, .82, .74, .66, .58, .50, .44, .38, .32, .26, .19], lin(.10, -1.0, .13), lin(-1.09, -2.13, .09)])
    vb = np.array([0, .12, .24, .35, .43, .49, .54, .59, .65, .72, .80, .87, .92, .955, .98, 1.0])
    front = dense(rounded([(.55, 1.20), (.27, 1.515), (-.262, 1.553), (-.262, 1.20)], [.035, .07, .035, .03]), .07)
    rear = dense(rounded([(-.40, 1.20), (-.40, 1.553), (-.86, 1.530), (-1.015, 1.40), (-1.015, 1.20)], [.03, .035, .10, .08, .03]), .07)
    quar = dense(rounded([(-1.17, 1.205), (-1.17, 1.455), (-1.36, 1.41), (-1.52, 1.205)], [.03, .045, .09, .05]), .06)
    sb = (-1.75, .92, .35, .97)
    W = [side(B, p, sb) for p in (front, rear, quar)]
    scr = B.inv(dense(rounded([(.020, 1.205), (.020, 1.525), (.49, 1.505), (.555, 1.36), (.565, 1.205)], [.02, .02, .07, .05, .04]), .06), (1, 2), (.40, .92, -.05, .75))
    bk = B.inv(dense(rounded([(.018, 1.36), (.018, 1.555), (.25, 1.535), (.33, 1.44), (.30, 1.36)], [.012, .012, .06, .05, .04]), .05), (1, 2), (-2.1, -1.2, -.05, .8))
    gaps = [side(B, dense(rounded([(.62, 1.07), (.605, 1.19), (.315, 1.545), (-.05, 1.592), (-.33, 1.598)], [0, .05, .09, .2, 0]), .07, False), sb),
            side(B, dense([(-.33, 1.598), (-.33, 1.075)], .07, False), sb),
            side(B, dense(rounded([(-.33, 1.598), (-.80, 1.585), (-1.09, 1.44), (-1.09, 1.07)], [0, .15, .16, 0]), .07, False), sb)]
    trim(m, B, ub, vb, "roof", holes=W + [scr, bk], grooves=[(g, .005, False) for g in gaps])
    for w in W + [scr, bk]:
        reveal(m, B, w, 0, -.030, "roof")
        ins = B.shift(w, .006 if _ccw(B, w) else -.006, True)
        P, N, *_ = frame(B, ins); m.sweep(P - N * .014, N, [(-.008, -.006), (0, .009), (.008, -.006)], "VhRubber", True, sharp=100)
        pane(m, B, w, -.018)
    for w in W[:3]:
        out = B.shift(w, -.007 if _ccw(B, w) else .007, True); P, N, *_ = frame(B, out); m.sweep(P, N, [(-.0055, -.003), (0, .005), (.0055, -.003)], "VhChrome", True, sharp=120)
    for w in (scr, bk):
        out = B.shift(w, -.007 if _ccw(B, w) else .007, True); P, N, *_ = frame(B, out); m.sweep(P, N, [(-.0065, -.003), (0, .006), (.0065, -.003)], "VhChrome", True, sharp=120)
    drip = side(B, dense(rounded([(.40, 1.49), (.30, 1.572), (-.05, 1.622), (-.5, 1.630), (-.86, 1.614), (-1.16, 1.50)], [0, .1, .2, .3, .2, 0]), .07, False), (-1.75, .92, .3, .97))
    bead(m, B, drip, .013, .011, "roof", caps=True)
    # headliner and pillar trim
    trim(m, B, ub[::2], np.array([0, .24, .43, .54, .65, .80, .92, .985]), "VhTrim", dense([(.872, 0), (.872, .985), (-1.97, .985), (-1.97, 0)], .12),
         holes=W + [scr, bk], off=-.030, flip=True)
    lining(m, B, W, scr, bk)
    # painted moulding that hides the joint of roof and body
    joint = seam(A, B, lin(.80, -1.93, .11)); bead(m, B, joint, .020, .012, "body", sink=.008, caps=True)
    # ---- belt moulding, hood spear and side louvres
    belt = side(A, np.stack([lin(1.02, -1.86, .15), np.interp(lin(1.02, -1.86, .15), [-1.86, -1.3, .6, 1.02], [.985, 1.02, 1.035, 1.03])], 1), (-2.1, 1.3, .2, 1.0))
    bead(m, A, belt, .016, .009, "VhChrome", caps=True)
    spear = side(A, np.stack([lin(1.06, 2.22, .1), np.interp(lin(1.06, 2.22, .1), [1.06, 2.22], [1.028, .985])], 1), (.9, 2.36, .1, 1.0))
    bead(m, A, spear, .016, .009, "VhChrome", caps=True)
    for z in (.958, .977, .996):
        q = side(A, np.stack([lin(1.16, 1.52, .09), np.full(5, z)], 1), (.9, 2.2, .1, 1.0)); bead(m, A, q, .010, .008, "VhChrome", caps=True)
    # ---- grille shell across the front
    def gfn(u, v):
        x = 2.300 - .34 * (np.abs(u) / .6) ** 2.3
        t = np.clip(v, 0, 1); a = np.clip(v - 1, 0, 1) * math.pi / 2; b = np.clip(v - 2, 0, 1)
        d = .05 * (1 - t) ** 3 + .12 * (1 - np.cos(a)) + .38 * b
        return np.stack([x - d, u, .43 + .28 * t + .125 * np.sin(a) + .05 * b], -1)
    G = Surf(gfn, 1, (0, .72, 0, 3), .3)
    op = np.array([(-.02, .49), (.26, .492), (.44, .52), (.515, .60), (.50, .69), (.40, .755), (.22, .79), (-.02, .80)])
    op = G.inv(dense(rounded(op, [0, .06, .08, .07, .06, .06, .06, 0]), .05), (1, 2), (-.05, .72, 0, 2))
    trim(m, G, lin(0, .70, .07), [0, .2, .45, .7, .9, 1.0, 1.2, 1.4, 1.6, 1.8, 2] + ([2.4, 3] if bay is None else []), "body", holes=[op])
    trim(m, G, lin(0, .56, .14), [.1, .5, 1, 1.5, 1.95], "VhGap", off=-.055)
    oh = op[op[:, 0] > .004]; k = int(np.argmax(np.linalg.norm(np.diff(np.vstack([oh, oh[:1]]), axis=0) * (1, .3), axis=1))); oh = np.roll(oh, -k - 1, 0); oh = np.vstack([[(0, oh[0, 1])], oh, [(0, oh[-1, 1])]])
    reveal(m, G, oh, 0, -.055, "body", closed=False); bead(m, G, oh, .018, .010, "VhChrome")
    for z in np.linspace(.525, .765, 7):
        y1 = np.interp(z, [.49, .52, .60, .69, .755, .79, .80], [.25, .43, .508, .495, .395, .22, .1]); ys = np.linspace(0, y1, 9)
        q = G.inv(np.stack([ys, np.full(9, z)], 1), (1, 2), (-.01, .72, 0, 2)); q[0, 0] = 0
        P, N, *_ = frame(G, q); N[0, 1] = 0
        m.sweep(P - N * .010, N, [(-.009, -.012), (-.0075, .006), (.0075, .006), (.009, -.012)], "VhChrome", sharp=95, t0=(0, 1, 0))
    # ---- fenders
    uf = np.concatenate([lin(.32, 1.9, .10), [1.97, 2.04, 2.11, 2.17, 2.23, 2.28, 2.33, 2.37, 2.405, 2.43]])
    fender(m, F, A, uf, lambda x: np.interp(x, [.4, 1.1, 2.0, 2.5], [.350, .355, .42, .42]), (WX, WZ, .415), "fender", full=lambda x: x > 2.03, inner=.50)
    ur = np.concatenate([[-2.544, -2.535, -2.515, -2.485, -2.45, -2.40, -2.34, -2.27, -2.19, -2.10], lin(-2.01, -.47, .10)])
    fender(m, R, A, ur, lambda x: np.interp(x, [-2.6, -2.1, -1.2, -.6], [.44, .42, .355, .350]), (-WX, WZ, .415), "fender", full=lambda x: x < -2.20, inner=.47)
    # ---- lamps
    Pl = F(np.full(1, 2.43), np.zeros(1))[0]
    m.rev([(.150, -.05), (.147, -.02), (.141, .0)], "fender", (Pl[0] - .005, .690, .790), (1, .03, 0), 28)
    lamp_unit(m, (Pl[0] + .004, .690, .790), (1, .03, 0), .116)
    pk = F(np.array([2.02]), np.array([math.pi / 2]))[0]                                # parking lamp rides the fender crown
    for x0, r in ((0, 1),):
        ts = np.linspace(0, 1, 7); m.skin([[(pk[0] - .11 + .20 * t, pk[1] + .020 * math.sin(math.pi * min(.985, t * .82 + .015)) ** .7 * math.cos(a), pk[2] + .008 + .020 * math.sin(math.pi * min(.985, t * .82 + .015)) ** .7 * math.sin(a)) for a in np.arange(12) * math.pi / 6] for t in ts], "VhChrome")
    m.rev([(.0125, -.006), (.012, .004), (.007, .010), (0, .012)], "VhPark", (pk[0] + .090, pk[1], pk[2] + .008), (1, 0, 0), 12)
    # tail lamp: a chrome teardrop let into the end of the fender
    q = R.inv([(.80, .775)], (1, 2), (-2.544, -2.2, -.5, 1.5)); (Pt,), (Nt,), *_ = frame(R, q)
    ax = np.array((-1, .16, .10)); ax /= np.linalg.norm(ax)
    m.rev([(.050, -.07), (.056, -.01), (.053, .010), (.046, .014), (.043, .010)], "VhChrome", Pt + ax * .012, ax, 20, 50)
    m.rev([(.044, .010), (.036, .024), (.020, .033), (0, .036)], "VhTail", Pt + ax * .012, ax, 18)
    # ---- running board: ribbed rubber over a pressed step
    xs = lin(1.02, -1.12, .12)
    yo = np.interp(xs, [-1.12, -.95, .8, 1.02], [.925, .925, .925, .925])
    m.rbox(-1.12, 1.02, .58, .925, .325, .362, "fender", .012)
    m.rbox(-1.00, .95, .70, .781, .35, .3865, "fender", .006)
    m.rbox(-1.08, .98, .802, .908, .355, .367, "VhRubber", .003)
    for k in range(5):
        y = .813 + k * .0212; m.sweep([(-1.07, y, .3665), (.97, y, .3665)], (0, 0, 1), [(-.006, 0), (-.0035, .0045), (.0035, .0045), (.006, 0)], "VhRubber", sharp=20)
    m.sweep([(-1.115, .926, .344), (1.015, .926, .344)], (0, 1, 0), [(-.011, -.004), (-.007, .005), (.007, .005), (.011, -.004)], "VhChrome", caps=True)
    # ---- handles, hinges
    for x0 in (-.20, -.97):
        z = .985; y = half_breadth(A, np.array([x0]), np.array([z]))[0]
        m.rev([(.017, -.004), (.016, .004), (.009, .008), (.0085, .034)], "VhChrome", (x0, y, z), (0, 1, 0), 12)
        m.rod([(x0 - .022, y + .034, z), (x0 - .005, y + .036, z), (x0 + .06, y + .037, z + .001), (x0 + .112, y + .030, z - .003), (x0 + .120, y + .024, z - .004)], .0085, "VhChrome", 8, scale=[.75, 1, .95, .75, .5])
    for x0 in (.632, -.318):
        for z in (.55, .93):
            y = half_breadth(A, np.array([x0]), np.array([z]))[0]; m.rod([(x0 - .012, y + .001, z - .028), (x0 - .012, y + .001, z + .028)], .0075, "body", 6)
    # ---- wipers
    for y0 in (.16, .47):
        b0 = B.inv([(y0, 1.165 + .015)], (1, 2), (.40, .92, 0, .8))
        P = B.inv(np.stack([np.linspace(y0, y0 - .085, 4), np.linspace(1.182, 1.37, 4)], 1), (1, 2), (.40, .92, 0, .8)); Q, N, *_ = frame(B, P)
        m.rev([(.013, -.01), (.012, .012), (.006, .018), (0, .019)], "VhChrome", Q[0], N[0], 10); m.rod(Q + N * np.array([[.014], [.013], [.010], [.004]]), .0032, "VhChrome", 5)
        q = B.inv(np.stack([np.linspace(y0 - .055, y0 - .115, 5), np.linspace(1.235, 1.495, 5)], 1), (1, 2), (.40, .92, 0, .8)); q[:, 1] = np.maximum(q[:, 1], .03)
        Q, N, *_ = frame(B, q); m.sweep(Q, N, [(-.0035, -.016), (-.003, .004), (.003, .004), (.0035, -.016)], "VhRubber", caps=True)
    # ---- bumpers
    for s, x0 in ((1, 2.585), (-1, -2.665)):
        ys = np.array([0, .12, .25, .38, .5, .62, .72, .80, .86, .905, .93, .938]); xx = x0 - s * np.array([0, .003, .010, .024, .045, .074, .108, .145, .185, .235, .30, .36])
        P = np.stack([xx, ys, np.full(12, .475)], 1); T = np.gradient(P, axis=0); N = np.stack([T[:, 1] * s, -T[:, 0] * s, 0 * ys], 1); N[0] = (s, 0, 0)
        pr = [(-.052, -.012), (-.056, .002), (-.044, .014), (-.014, .012), (-.008, .017), (.008, .017), (.014, .012), (.044, .014), (.056, .002), (.052, -.012), (-.052, -.012)]
        m.sweep(P, N, pr, "VhChrome", sharp=62, t0=(0, 1, 0)); T_ = np.array((-s, .1, 0)); m.add([P[-1] + N[-1] / np.linalg.norm(N[-1]) * b + np.array((0, 0, a)) for a, b in pr[:-1]], [T_] * 10, [range(10)], "VhChrome", False)
        n = np.array((s, .06 * 1, 0)); y = .335; xb = np.interp(y, ys, xx)
        m.skin([[(xb + s * (dx + rx * math.cos(a)), y + ry * math.sin(a), .475 + h) for a in np.arange(9) * math.pi / 4.5] for h, dx, rx, ry in ((-.105, .004, .012, .012), (-.095, .008, .024, .021), (-.05, .012, .032, .026), (.02, .014, .035, .028), (.09, .008, .031, .026), (.125, .0, .022, .02), (.138, -.006, .010, .010))], "VhChrome")
        m.rbox(min(xb - s * .015, xb - s * .42), max(xb - s * .015, xb - s * .42), .31, .36, .455, .50, "VhChassis", .006)
    under(m)
    cabin(m, A, B, hole)
    m.mirror(mk)
    # ---- single parts on the centre line
    cen = lambda pts: np.array(pts, float)
    us_ = np.concatenate([lin(.98, 1.9, .12), [2.0, 2.1, 2.2, 2.28, 2.33, 2.36, 2.375]]); P, N, *_ = frame(A, np.stack([us_, np.full(len(us_), 0.0)], 1)); N[:, 1] = 0
    if bay is None: m.sweep(P, N, [(-.011, -.004), (-.008, .008), (0, .013), (.008, .008), (.011, -.004)], "VhChrome", sharp=60)
    z = np.linspace(.80, .475, 8); m.sweep(np.stack([2.300 + .008 - np.where(z > .71, .12 * (1 - np.sqrt(np.clip(1 - ((z - .71) / .125) ** 2, 0, 1))), .05 * np.clip((.71 - z) / .28, 0, 1) ** 3), 0 * z, z], 1), (1, 0, 0),
                                           [(-.020, -.02), (-.016, .008), (0, .016), (.016, .008), (.020, -.02)], "VhChrome", sharp=60)
    if bay is None: ornament(m, A)
    for s, S, uu, vc in ((1, B, np.array([.875, .82, .74, .66, .58, .50, .465]), 0), (-1, B, np.array([-1.40, -1.5, -1.6, -1.7, -1.80]), 0)):   # screen centre posts
        P, N, *_ = frame(S, np.stack([uu, 0 * uu + 1e-6], 1)); N[:, 1] = 0; m.sweep(P, N, [(-.017, -.02), (-.012, .008), (.012, .008), (.017, -.02)], "VhChrome" if s > 0 else "roof", sharp=60)
    plate(m, (-2.585, 0, .665), -1); plate(m, (2.635, .0, .475), 1)
    m.rod([(-2.44, 0, .845), (-2.565, 0, .845)], .010, "VhChrome", 8); m.rod([(-2.565, -.055, .845), (-2.565, .055, .845)], .009, "VhChrome", 8)
    # door mirror and radio aerial on the driver's side
    y = half_breadth(A, np.array([.50]), np.array([1.05]))[0]
    m.rod([(.50, y - .01, 1.05), (.52, y + .05, 1.10), (.515, y + .12, 1.165)], .007, "VhChrome", 7)
    m.rev([(.0, .028), (.030, .024), (.050, .010), (.054, -.002), (.050, -.008)][::-1], "VhChrome", (.515, y + .12, 1.185), (1, -.18, 0), 18); m.rev([(.050, .007), (0, .009)], "VhRail", (.515, y + .12, 1.185), (-1, .18, 0), 18)
    m.rod([(.90, .655, 1.05), (.86, .672, 1.35), (.80, .690, 1.72)], .0032, "VhChrome", 5); m.rev([(.012, 0), (.010, .02), (0, .03)], "VhChrome", (.905, .652, 1.03), (-.1, .3, 1), 8)
    wheelwork(m)
    return m


def _ccw(S, uv):
    """True when a closed path runs so that shift(+) moves inwards."""
    P, N, *_ = frame(S, uv); T = np.roll(P, -1, 0) - np.roll(P, 1, 0)
    return ((P.mean(0) - P) * np.cross(N, T)).sum() > 0


def ornament(m, S):
    """Hood mascot: a gull's wing swept into a streamline, original to Port Sorrow."""
    (P,), (N,), *_ = frame(S, np.array([[2.05, 0]]))
    t = np.linspace(0, 1, 11); r = .019 * np.sin(math.pi * np.clip(t * .96 + .02, 0, 1)) ** .7 * (1.25 - .7 * t)
    c = np.stack([P[0] + .10 - .36 * t, 0 * t, P[2] + .030 + .070 * t ** 1.3], 1)
    m.skin([[(q[0], q[1] + a * math.cos(k), q[2] + 1.25 * a * math.sin(k)) for k in np.arange(10) * math.pi / 5] for q, a in zip(c, r)], "VhChrome")
    m.skin([[(P[0] + dx + rx * math.cos(k), .010 * math.sin(k), P[2] + h) for k in np.arange(10) * math.pi / 5] for dx, rx, h in ((0, .06, -.012), (-.01, .042, .012), (-.03, .035, .035))], "VhChrome")


def plate(m, at, s):
    x, y, z = at
    m.rbox(x - .004, x + .004, y - .155, y + .155, z - .072, z + .072, "VhSteel", .003); f = x + s * .0046
    m.rbox(f - .001, f + .001, y - .147, y + .147, z - .064, z + .064, "VhCream", .001)
    text(m, "SM", (f + s * .0016, y - s * .084, z - .028), .078, "VhBlack", (s, 0, 0), .078)
    for k in range(4):   # k: 0 the ones .. 3 the thousands
        for d in range(10):
            a = len(m.f); text(m, str(d), (f + s * .0016, y + s * (.104 - .037 * k), z - .028), .078, "VhPlateNo", (s, 0, 0), .0085 if d == 1 else .030)
            m.uvs.update({i: (d + .5, k + .5) for i in range(a, len(m.f))})
    if s < 0:
        m.rbox(x - .02, x + .045, -.05, .05, z + .075, z + .098, "VhChrome", .008); m.rbox(x + .001, x + .10, -.03, .03, z - .02, z + .02, "VhChassis", .004)   # the holder ends behind the plate


_TXT = {}
def text(m, s, at, h, mat, n, width=None, res=3):
    """Flat lettering of height h centred on at (bottom), facing direction n."""
    if s not in _TXT:
        c = bpy.data.curves.new("t", "FONT"); c.body, c.align_x, c.resolution_u = s, "CENTER", res
        o = bpy.data.objects.new("t", c); bpy.context.scene.collection.objects.link(o)
        me = o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh()
        me.calc_loop_triangles()
        _TXT[s] = np.array([v.co[:2] for v in me.vertices]), [tuple(t.vertices) for t in me.loop_triangles]
        o.to_mesh_clear(); bpy.data.objects.remove(o); bpy.data.curves.remove(c)
    V, F = _TXT[s]; k = h / .70; kx = k if width is None else width / (V[:, 0].max() - V[:, 0].min())
    n = np.array(n, float); n /= np.linalg.norm(n); up = np.array((0, 0, 1.)); r = np.cross(up, n); up = np.cross(n, r)
    m.add(np.array(at) + np.outer(V[:, 0] * kx, r) + np.outer(V[:, 1] * k, up), np.repeat(n[None], len(V), 0), F, mat, False)


def under(m):
    """Half of the chassis: rail, springs, silencer side parts. Mirrored with the body."""
    D = "VhChassis"
    m.rod([(-2.35, .42, .40), (-1.95, .42, .43), (-1.62, .42, .47), (-1.2, .42, .36), (-.8, .44, .30), (.9, .44, .30), (1.3, .40, .36), (2.25, .36, .44)], .042, D, 4)
    for x0, r in ((-1.62, .62), (1.62, .5)):
        t = np.linspace(-1, 1, 7)
        for k in range(2):
            m.sweep(np.stack([x0 + t * r * (1 - .22 * k), 0 * t + .56, WZ - .055 - .012 * k + .075 * t * t * (1 - .22 * k) ** 2], 1), (0, 0, -1), [(-.025, -.005), (-.025, .005), (.025, .005), (.025, -.005)], D, caps=True)


def wheelwork(m):
    """Axles, engine sump, gearbox, shaft, exhaust and tank below the floor."""
    D = "VhChassis"
    m.rod([(-1.62, -.70, WZ), (-1.62, .70, WZ)], .038, D, 10); m.rod([(1.62, -.70, WZ - .02), (1.62, .70, WZ - .02)], .028, D, 8)
    m.rev([(.03, -.13), (.11, -.09), (.14, 0), (.11, .09), (.03, .13)], D, (-1.62, 0, WZ), (1, 0, 0), 14)
    m.rod([(-1.5, 0, WZ), (.45, 0, .33)], .036, D, 10); m.skin([[(x, w * math.cos(a), .36 + h * math.sin(a)) for a in np.arange(10) * math.pi / 5] for x, w, h in ((.40, .06, .06), (.55, .12, .11), (.9, .15, .14), (1.0, .19, .17))], D)
    m.rbox(1.0, 1.95, -.17, .17, .235, .45, D, .04)
    m.rod([(1.3, -.24, .36), (.9, -.25, .29), (.3, -.25, .275), (-1.1, -.27, .275), (-1.45, -.29, .40), (-1.8, -.33, .40), (-2.1, -.36, .335), (-2.60, -.37, .325)], .021, "VhSteel", 8)
    m.rod([(-.25, -.255, .275), (-.28, -.255, .275), (-.85, -.265, .275), (-.88, -.265, .275)], .062, "VhSteel", 10, scale=[.5, 1, 1, .5])
    m.rbox(-2.36, -1.88, -.30, .42, .33, .44, D, .03)


def lining(m, B, W, scr, bk):
    """What the driver sees above and around him: seams of the cloth, painted mouldings round the glass, a sun visor. Mirrored with the body."""
    for u in (.20, -.06, -.36, -.68, -1.02):                             # sewn seams from side to side
        P, N, *_ = frame(B, np.stack([np.full(11, u), np.linspace(0, .52, 11)], 1)); m.sweep(P - N * .031, -N, [(-.009, -.008), (-.0045, .0035), (0, .0055), (.0045, .0035), (.009, -.008)], "VhTrim", sharp=80, t0=(0, 1, 0))
    for w, mat in [(w, "dash") for w in W] + [(scr, "dash"), (bk, "dash")]:
        out = B.shift(w, -.010 if _ccw(B, w) else .010, True); P, N, *_ = frame(B, out)
        m.sweep(P - N * .029, -N, [(-.017, -.003), (-.015, .005), (-.006, .009), (.006, .009), (.015, .005), (.017, -.003)], mat, True, sharp=70)
    # the visor: a padded board that hangs from two arms under the edge of the roof
    ys = np.array([.105, .110, .125, .19, .26, .33, .41, .475, .490, .495]); f = np.array([.35, .7, 1, 1, 1, 1, 1, 1, .7, .35]); rings = []
    a, b = (B.inv(np.stack([np.full(10, x) - .10 * np.maximum(ys - .2, 0) ** 1.35, ys], 1), (0, 1), (-.4, .60, 0, .75)) for x in (.335, .175))
    (Pa, Na, *_), (Pb, Nb, *_) = frame(B, a), frame(B, b)
    for pa, na, pb, nb, k in zip(Pa, Na, Pb, Nb, f):
        p, q, n = pa - na * .058, pb - nb * .046, -(na + nb) / np.linalg.norm(na + nb); mid, half = (p + q) / 2, (p - q) / 2
        rings.append([mid + half * (abs(math.cos(t)) ** .35 * math.copysign(1, math.cos(t))) * (.90 + .10 * k) + n * math.sin(t) * .0075 * k for t in np.arange(12) * math.pi / 6])
    m.skin(rings, "VhSeat")
    for y in (.17, .43): (p,), (n,), *_ = frame(B, B.inv([(.17 - .10 * max(y - .2, 0) ** 1.35, y)], (0, 1), (-.4, .60, 0, .75))); m.rod([p - n * .026, p - n * .046], .0055, "VhChrome", 8)


def cabin(m, A, B, hole):
    """Half of the interior: door cards, floor, benches, dash. Mirrored with the body."""
    lin = np.linspace
    W = dense(np.array([(.60, .98), (-1.10, .98)]), .15, False)
    # door cards hang just inside the skin
    xs = lin(.66, -1.18, 12); zs = [1.085, 1.0, .8, .6, .36]
    P = np.array([[(x, half_breadth(A, np.array([x]), np.array([min(z, 1.06)]))[0] - {1.085: .10, 1.0: .035, .8: .035, .6: .05, .36: .20}[z], z) for x in xs] for z in zs]); n = len(xs)
    m.add(P.reshape(-1, 3), [(0, -1, 0)] * (n * 5), [(i * n + k, i * n + k + 1, i * n + n + k + 1, i * n + n + k) for i in range(4) for k in range(n - 1)], "VhTrim")
    top = [(p[0], p[1], p[2]) for p in P[0]]; wall = [(x, half_breadth(A, np.array([x]), np.array([1.09]))[0] - .035, 1.075) for x in xs]
    m.add(top + wall, [(0, -.3, 1)] * (2 * n), [(k, k + 1, n + k + 1, n + k) for k in range(n - 1)], "VhSeat")
    for x in (.18, -.72):
        y = half_breadth(A, np.array([x]), np.array([.86]))[0] - .04
        m.rbox(x - .16, x + .16, y - .05, y, .80, .84, "VhSeat", .012); m.rod([(x + .22, y - .005, .95), (x + .22, y - .03, .95), (x + .27, y - .035, .93)], .008, "VhChrome", 6)
    m.rbox(-1.18, .85, -.001, .60, .335, .365, "VhTrim", .004)
    m.add([(.84, 0, .36), (.84, .60, .36), (.84, .66, 1.06), (.84, 0, 1.12)], [(-1, 0, 0)] * 4, [(0, 1, 2, 3)], "VhTrim", False)
    m.add([(-1.42, 0, .36), (-1.42, .455, .36), (-1.42, .455, .80), (-1.42, .64, .84), (-1.42, .66, 1.04), (-1.42, 0, 1.10)], [(1, 0, 0)] * 6, [(0, 1, 2, 5), (5, 2, 3, 4)], "VhTrim", False)
    m.add([(-1.42, 0, 1.10), (-1.42, .60, 1.10), (-1.84, .42, 1.115), (-1.92, 0, 1.12)], [(.1, 0, 1)] * 4, [(0, 1, 2, 3)], "VhTrim", False)


def fittings(m, rear=True):
    """Seats, dash and wheel, added once (not mirrored)."""
    cushion(m, -.36, .20, .64, .44, .66, "VhSeat", .0, .02, 8, 0); cushion(m, -.44, -.28, .64, .60, 1.20, "VhSeat", .22, .03, 8, 1)
    if rear: cushion(m, -1.26, -.74, .60, .42, .65, "VhSeat", .0, .02, 8, 0); cushion(m, -1.40, -1.22, .57, .60, 1.19, "VhSeat", .20, .03, 8, 1)
    ys = np.linspace(-.66, .66, 9)
    prof = [(.10, .84), (-.02, .845), (.0, .90), (-.005, 1.03), (.03, 1.105), (.10, 1.118), (.27, 1.124)]; wd = [1, 1, 1, 1, .96, .86, .74]
    for i, (a, b) in enumerate(zip(prof, prof[1:])):
        t = np.array((b[1] - a[1], 0, -(b[0] - a[0]))); nn = -t if t[0] > 0 else t
        if i == 5: nn = np.array((0, 0, 1.))
        P = [(.58 + q[0], y * k_, q[1]) for q, k_ in ((a, wd[i]), (b, wd[i + 1])) for y in ys]
        nn = np.array((-.95, 0, .3)) if i in (2, 3) else np.array((-.4, 0, .9)) if i >= 4 else np.array((-.95, 0, .2)) if i == 1 else np.array((0, 0, -1.))
        m.add(P, [nn] * 18, [(k, k + 1, 10 + k, 9 + k) for k in range(8)], "dash")
    for sd in (-1, 1):                             # close the ends of the dash
        P = [(.58 + q[0], sd * .66 * k_, q[1]) for q, k_ in zip(prof, wd)] + [(.85, sd * .62, .85)]; m.add(P, [(0, sd, 0)] * len(P), [(len(P) - 1, i, i + 1) for i in range(len(P) - 2)], "dash", False)
    for y, r in ((.36, .062), (.215, .036), (.505, .036)):   # the big one stands a little proud, or the board covers its upper edge
        m.rev([(r * 1.14, -.01), (r * 1.14, .006), (r, .008)], "VhChrome", (.578 - .005 * (r > .05), y, .975), (-1, 0, .05), 20); m.rev([(r, .004), (0, .005)], "VhDial", (.578 - .005 * (r > .05), y, .975), (-1, 0, .05), 20)
        face = lambda a, d, x=None: ((.5705 - .005 * (r > .05) if x is None else x), y + math.sin(a) * d * r, .975 + math.cos(a) * d * r); big = r > .05
        for k in range(21 if big else 9):                                  # marks round the dial, every other one long
            a = math.radians(130 - 260 * k / (20 if big else 8)); long = k % 2 == 0; m.rod([face(a, .92), face(a, .74 if long else .83)], .0011 if long else .0007, "VhGap", 4)
        a = math.radians(118 if big else 40); m.rod([face(a + math.pi, .20), face(a, .70)], .0013 if big else .001, "VhHelm" if big else "VhGap", 4);  # VhHelm: gone for the driver, for whom NRHandsMirror.cpp moves a needle
        m.rev([(r * .10, 0), (r * .09, .003), (0, .004)], "VhGap", face(0, 0, .5715 - .005 * big), (-1, 0, .05), 12)
        m.rev([(r * 1.22, -.006), (r * 1.20, .004), (r * 1.10, .011), (r * 1.02, .009), (r, .002)], "VhChrome", (.578 - .005 * (r > .05), y, .975), (-1, 0, .05), 28)
    m.rbox(.572, .582, -.12, .10, .90, 1.02, "VhChrome", .004)
    for z in (.872, 1.052): m.sweep([(.5785 if z < 1 else .5795, y, z) for y in np.linspace(-.63, .63, 7)], (-1, 0, .1), [(-.004, -.003), (-.003, .003), (0, .0045), (.003, .003), (.004, -.003)], "VhChrome", caps=True)   # two bright lines along the board
    for y, g in ((.135, 0), (-.150, 1), (.595, 0)): m.rev([(.013, -.004), (.013, .002), (.008, .004), (.0075, .014), (.0125, .018), (.0125, .027), (.009, .031), (0, .032)], "VhCream" if g else "VhBlack", (.576, y, .915), (-1, 0, 0), 14)
    for k in range(5): m.rbox(.569, .574, -.10, .08, .912 + k * .021, .922 + k * .021, "VhGap", .001)
    m.rbox(.572, .582, -.50, -.22, .90, 1.02, "dash", .004); [m.rod(p, .0016, "VhGap", 4) for p in ([(.5715, -.505, .895), (.5715, -.215, .895)], [(.5715, -.505, 1.025), (.5715, -.215, 1.025)], [(.5715, -.505, .895), (.5715, -.505, 1.025)], [(.5715, -.215, .895), (.5715, -.215, 1.025)])]; m.rev([(.012, 0), (.010, .014), (0, .016)], "VhChrome", (.572, -.36, 1.0), (-1, 0, 0), 10)
    c, ax = np.array((.315, .36, 1.025)), np.array((-.82, 0, .57))
    torus(m, c, ax, .208, .0115, "VhHelm", 32, 8); torus(m, c - ax * .012, ax, .120, .0045, "VhHelm", 24, 6)
    m.rev([(.030, -.05), (.040, -.02), (.034, .006), (0, .012)], "VhHelm", c - ax * .03, ax, 16)
    u, w = np.cross(ax, (0, 1, 0)), np.array((0, 1., 0)); u /= np.linalg.norm(u)
    for a in (math.radians(90), math.radians(210), math.radians(330)):
        d = u * math.sin(a) * -1 + w * math.cos(a)
        for o in (-.008, .008):
            t = np.cross(ax, d) / np.linalg.norm(ax); m.rod([c - ax * .03 + d * .03 + t * o, c + d * .203 + t * o], .0032, "VhHelm", 5)
    m.rod([c - ax * .05, c - ax * .55], .022, "VhBlack", 10); m.rod([c - ax * .11, c - ax * .10 + (0, -.09, .04), c - ax * .09 + (0, -.17, .07)], .005, "VhChrome", 6); m.rev([(0, -.014), (.010, -.009), (.0135, 0), (.010, .009), (0, .014)], "VhCream", c - ax * .09 + (0, -.17, .07), n=12)   # gear lever with its knob
    m.rod([(.44, .03, .40), (.36, .03, .74)], .008, "VhChrome", 6); m.rev([(0, -.02), (.018, -.012), (.022, 0), (.018, .012), (0, .02)], "VhBlack", (.355, .03, .755), n=12)
    g = VMesh("mirror")   # the lorry has a higher window, so its mirror hangs higher
    g.rod([(.432, 0, 1.54), (.46, 0, 1.47)], .006, "VhChrome", 6); g.rev([(.022, 0), (.020, .006), (.010, .010), (0, .011)], "VhChrome", (.438, 0, 1.546), (-.3, 0, -1), 14)
    g.skin([[(.4585 + dx, .108 * w * math.copysign(abs(math.cos(t)) ** .55, math.cos(t)), 1.4475 + .031 * w * math.copysign(abs(math.sin(t)) ** .7, math.sin(t))) for t in np.arange(24) * math.pi / 12] for dx, w in ((.016, .55), (.012, .82), (.002, .97), (-.010, 1.0), (-.0135, .975), (-.0135, .93))], "VhBlack")
    g.add([(.4448, .1005 * math.copysign(abs(math.cos(t)) ** .55, math.cos(t)), 1.4475 + .0285 * math.copysign(abs(math.sin(t)) ** .7, math.sin(t))) for t in np.arange(24) * math.pi / 12], [(-1, 0, 0)] * 24, [tuple(range(24))], "VhRail", False)
    m.merge(g, (0, 0, 0) if rear else (-.015, 0, .065))


def decal(m, S, pts, F, mat, side=1, off=.0014, box=None):
    """Lay flat art given in side view (x, z) onto a body side. side = 1 for +Y, -1 for -Y."""
    P, N, *_ = frame(S, S.inv(np.asarray(pts, float), (0, 2), box)); P = P + N * off
    P[:, 1] *= side; N[:, 1] *= side; m.add(P, N, F, mat)


def lettering(m, S, s, x, z, h, mat, width=None, box=None, off=.0014):
    """Painted words on both sides of a body, reading forwards on each."""
    t = VMesh("t"); text(t, s, (0, 0, 0), h, mat, (0, -1, 0), width); V = np.array(t.v)
    for sd in (-1, 1):
        decal(m, S, np.stack([x - sd * V[:, 0], z + V[:, 2]], 1), t.f, mat, sd, off, box)


def taxi_kit(m, A, B):
    bx = (-1.9, 1.3, .3, 1.5)
    for a, b in ((-1.52, -1.095), (-1.085, -.335), (-.325, .615), (.625, .955)):    # checker band, broken at the door gaps
        n = max(2, round((b - a) / .042)); xs = np.linspace(a, b, n + 1); zs = [.862, .902, .942]
        G = [(x, z) for z in zs for x in xs]; c0 = round(a / .042)
        for mat, k in (("VhCream", 0), ("VhBlack", 1)):
            F = [(r * (n + 1) + i, r * (n + 1) + i + 1, (r + 1) * (n + 1) + i + 1, (r + 1) * (n + 1) + i) for r in (0, 1) for i in range(n) if (r + i + c0) % 2 == k]
            for sd in (-1, 1): decal(m, A, G, F, mat, sd, .0014, bx)
        for z in (.8565, .9475):
            G2 = [(x, z + d) for d in (-.0035, .0035) for x in xs]
            for sd in (-1, 1): decal(m, A, G2, [(i, i + 1, n + 2 + i, n + 1 + i) for i in range(n)], "VhBlack", sd, .0014, bx)
    lettering(m, A, "HARBOR CAB CO.", .14, .745, .070, "VhBlack", .62, bx); lettering(m, A, "27", -.71, .68, .115, "VhBlack", None, bx)
    # roof light: a lit loaf on a chrome cradle
    (P,), *_ = frame(B, np.array([[.02, 0]])); x, z = P[0], P[2] - .004
    for y in (-.20, .20):
        m.rbox(x - .06, x + .06, y - .02, y + .02, z - .03, z + .034, "VhChrome", .008)
    def loaf(g, h0, h1, sc=1): return [[(x + g_ * .062 * math.copysign(abs(math.cos(a)) ** .6, math.cos(a)), y, z + h0 + (h1 - h0) * (.5 + .5 * math.copysign(abs(math.sin(a)) ** .6, math.sin(a)))) for a in (np.arange(20) + .5) * math.pi / 10] for y, g_ in g]
    m.skin(loaf([(-.315, .55), (-.305, .86), (-.285, 1), (.285, 1), (.305, .86), (.315, .55)], .040, .165), "VhSign")
    m.skin(loaf([(-.325, 1.05), (-.322, 1.13), (.322, 1.13), (.325, 1.05)], .024, .046), "VhChrome")
    for y in (-.30, .30): m.skin(loaf([(y - .009, 1.02), (y - .007, 1.10), (y + .007, 1.10), (y + .009, 1.02)], .036, .172), "VhChrome")
    for s in (-1, 1): text(m, "TAXI", (x + s * .0635, 0, z + .066), .078, "VhGap", (s, 0, 0), .38)
    # fare meter with its flag, seen through the windscreen
    m.rbox(.50, .60, -.09, .05, 1.10, 1.21, "VhBlack", .012); m.rbox(.496, .502, -.07, .03, 1.15, 1.19, "VhDial", .002)
    m.rod([(.55, -.02, 1.20), (.55, -.02, 1.27)], .004, "VhChrome", 6); m.rbox(.546, .554, -.055, .015, 1.25, 1.30, "VhBeacon", .003)


def star(m, S, x, z, r, sd, box):
    """Prowl car badge: faceted five-point star over a ringed shield, with a raindrop at the heart. No lettering."""
    ring_ = lambda a, b, n, m_, o: decal(m, S, [(x + q * math.cos(t), z + q * math.sin(t)) for q in (a, b) for t in np.arange(n) * 2 * math.pi / n], [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)], m_, sd, o, box)
    disc = lambda q, n, m_, o: decal(m, S, [(x, z)] + [(x + q * math.cos(t), z + q * math.sin(t)) for t in np.arange(n) * 2 * math.pi / n], [(0, 1 + i, 1 + (i + 1) % n) for i in range(n)], m_, sd, o, box)
    disc(r * 1.06, 40, "VhNavy", .0014); ring_(r * 1.06, r * 1.17, 40, "VhGilt", .0014); ring_(r * .985, r * 1.01, 40, "VhGilt", .0024)
    q = [(x + (r * .95 if k % 2 == 0 else r * .40) * math.sin(k * math.pi / 5), z + (r * .95 if k % 2 == 0 else r * .40) * math.cos(k * math.pi / 5)) for k in range(10)]
    P, N, *_ = frame(S, S.inv(np.array(q + [(x, z)]), (0, 2), box)); P += N * np.array([.003] * 10 + [.016])[:, None]; P[:, 1] *= sd; N[:, 1] *= sd
    for k in range(10):
        T = P[[k, (k + 1) % 10, 10]]; n = np.cross(T[1] - T[0], T[2] - T[0]); n *= np.sign(np.dot(n, N[10])); m.add(T, [n / np.linalg.norm(n)] * 3, [(0, 1, 2)], "VhBrass", False)
    c, n = P[10] - N[10] * .0045, N[10]; up = np.array((0, 0, 1.)); up -= n * np.dot(up, n); up /= np.linalg.norm(up); rt = np.cross(up, n)
    m.rev([(r * .25, -.006), (r * .25, .002), (r * .21, .004), (0, .004)], "VhNavy", c, n, 20)
    d = [(math.sin(t) * .085 * (1 if math.cos(t) < 0 else 1 - math.cos(t) * .75), -.035 + (math.cos(t) * .085 if math.cos(t) < 0 else math.cos(t) * .19)) for t in np.arange(14) * math.pi / 7]
    m.add([c + n * .0052 + rt * a * r + up * b * r for a, b in d], [n] * 14, [range(14)], "VhGilt", False)


def police_kit(m, A, B):
    for sd in (-1, 1): star(m, A, .145, .735, .150, sd, (-1.0, 1.0, .5, 1.5))
    # mechanical siren: rotor drum behind a slotted horn, red beacon on its back
    (P,), *_ = frame(B, np.array([[-.02, 0]])); x, z = P[0], P[2]; c = (x, 0, z + .115)
    m.rbox(x - .11, x + .10, -.055, .055, z - .02, z + .035, "VhChrome", .014); m.rbox(x - .17, x + .15, -.085, .085, z - .025, z + .010, "VhBlack", .008)
    m.rev([(0, -.205), (.030, -.200), (.058, -.175), (.076, -.135), (.082, -.085), (.082, -.020), (.090, -.012), (.090, .066), (.082, .074), (.078, .090), (.088, .120), (.092, .128), (.090, .136), (.080, .138), (.070, .120), (.060, .085), (0, .080)], "VhChrome", c, (1, 0, 0), 24)
    for k in range(12):
        a = 2 * math.pi * k / 12; r = np.array((0, math.cos(a), math.sin(a))); t = np.array((0, -math.sin(a), math.cos(a))); o = np.array(c) + (.027, 0, 0)
        m.sweep([o + r * .0905 - (.028, 0, 0), o + r * .0905 + (.028, 0, 0)], r, [(-.013, 0), (.013, 0)], "VhGap")
    m.rev([(.012, .080), (.018, .092), (0, .104)], "VhChrome", c, (1, 0, 0), 12)
    for k in range(6):
        a = math.pi * k / 3; d = np.array((0, math.cos(a), math.sin(a))); m.rod([np.array(c) + (.112, 0, 0) + d * .012, np.array(c) + (.118, 0, 0) + d * .074], .0035, "VhChrome", 5)
    b = (x - .03, 0, z + .19)
    m.rev([(.058, 0), (.060, .014), (.052, .022)], "VhChrome", b, n=20); m.rev([(.050, .018), (.050, .062), (.044, .086), (.030, .102), (0, .108)], "VhBeacon", b, n=20)
    m.rev([(.012, .106), (.010, .114), (0, .118)], "VhChrome", b, n=8); torus(m, (b[0], 0, b[2] + .060), (0, 0, 1), .0515, .0028, "VhChrome", 20, 5)
    # pillar spotlight on the driver's side
    q = B.inv([(.60, 1.27)], (1, 2), (.40, .92, .5, .95)); (P,), (N,), *_ = frame(B, q); c = P + np.array((.05, .085, .045))
    m.rod([P - N * .01, P + N * .03, c - (.03, 0, .01)], .009, "VhChrome", 7); m.rev([(.0, -.085), (.030, -.078), (.056, -.045), (.068, -.004), (.072, .002), (.070, .012), (.062, .014)], "VhChrome", c, (1, .10, -.03), 20); m.rev([(.063, .010), (.035, .020), (0, .023)], "VhLens", c, (1, .10, -.03), 20)
    # whip aerial at the rear
    (P,), (N,), *_ = frame(A, A.inv([(-2.0, .52)], (0, 1), (-2.3, -1.5, .2, 1.0)))
    m.rev([(.018, -.01), (.018, .008), (.010, .020), (.007, .055), (0, .056)], "VhChrome", P, (0, 0, 1), 10); m.rod([P, P + (-.02, 0, .45), P + (-.08, 0, .95)], .003, "VhChrome", 5)


# ------------------------------------------------------------------ delivery truck
def trucks():
    m = VMesh("SM_DeliveryTruck_Body"); mk = m.mark(); FX, RX, WR, TY = 1.80, -1.72, .40, .80
    lin = lambda a, b, s: np.linspace(a, b, max(2, int(round(abs(b - a) / s)) + 1))
    A = hull([(-.6, 1.42, .82, 1.10, .77, .62, 3.6, 1.10), (.55, 1.42, .82, 1.10, .77, .62, 3.6, 1.10), (.95, 1.43, .765, 1.10, .72, .62, 3.3, 1.12), (1.35, 1.42, .610, 1.10, .60, .64, 3.0, 1.12),
              (1.85, 1.38, .475, 1.10, .47, .68, 2.7, 1.12), (2.55, 1.32, .39, 1.12, .39, .74, 2.6, 1.12)], (-5, -6), (2.10, 2.50, 2.6), .6)
    B = greenhouse([(.965, 1.25, .56, 1.16, 4.4, .06), (.925, 1.385, .62, 1.18, 4.6, .06), (.88, 1.452, .67, 1.20, 5.0, .06), (.60, 1.90, .735, 1.26, 5.2, .07), (.46, 2.055, .745, 1.27, 4.4, .07), (.25, 2.135, .75, 1.27, 3.7, .07), (-.05, 2.155, .75, 1.27, 3.5, .07), (-.5, 2.15, .75, 1.27, 3.5, .07)], .17, 0, .010)
    A.box, B.box = (-.24, 2.5, 0, 1.55), (-.24, .965, 0, 1); B0 = -.215
    side = lambda S, pts, box=None: S.inv(pts, (0, 2), box)
    # ---- cab and hood
    us = np.concatenate([lin(B0, 2.05, .13), [2.13, 2.21, 2.28, 2.34, 2.39, 2.43, 2.46, 2.48, 2.493]]); vs = [0, .2, .38, .5, .59, .68, .78, .88, 1, 1.14, 1.28, 1.36, 1.40, 1.495, 1.53, 1.62, 1.8, 2]
    hole = dense([(.66, -.02), (.64, .40), (.55, .62), (.3, .69), (-.3, .69), (-.3, -.02)], .1); hu = A.inv(hole, (0, 1), (-.24, 1.2, -.1, .95)); hu[hole[:, 0] < -.25, 0] = -.3
    fr = dense([(1.28, 2.05), (1.36, 1.27), (2.02, 1.27), (2.12, 1.0), (2.6, 1.0), (2.6, 2.05)], .1)
    drop = lambda x, z0, z1: side(A, np.stack([np.full(9, x), np.linspace(z0, z1, 9)], 1), (-.24, 1.2, .3, 1.6))
    sill = side(A, np.stack([lin(.70, -.12, .1), np.full(len(lin(.70, -.12, .1)), .70)], 1), (-.24, 1.2, .9, 1.7))
    trim(m, A, us, vs, "body", holes=[hu, fr], zones=[(np.array([(-.5, 1.6), (2.6, 1.6), (2.6, 2.1), (-.5, 2.1)]), "VhChassis")],
         grooves=[(drop(.70, 1.335, .70), .006, False), (drop(-.12, 1.335, .70), .006, False), (sill, .006, False), (np.array([(u, .92) for u in lin(1.02, 2.495, .1)]), .006, False), (np.array([(1.02, v) for v in np.linspace(0, .92, 8)]), .006, False)])
    ub = np.concatenate([[.96, .945, .925, .90, .85, .78, .70, .62, .56, .50, .44, .38, .31, .24, .16], lin(.05, B0, .13)]); vb = [0, .15, .29, .40, .47, .53, .58, .64, .72, .81, .88, .93, .965, 1.0]
    bx = (-.24, .96, .3, .97)
    win = side(B, dense(rounded([(.62, 1.50), (.40, 1.905), (-.05, 1.925), (-.05, 1.50)], [.04, .09, .05, .04]), .08), bx)
    scr = B.inv(dense(rounded([(.022, 1.515), (.022, 1.905), (.55, 1.885), (.60, 1.72), (.605, 1.515)], [.02, .02, .08, .06, .05]), .08), (1, 2), (.42, .96, -.05, .75))
    gaps = [side(B, dense(rounded([(.70, 1.30), (.69, 1.46), (.44, 1.955), (-.12, 1.982), (-.12, 1.30)], [0, .05, .11, .07, 0]), .09, False), bx)]
    trim(m, B, ub, vb, "roof", holes=[win, scr], grooves=[(g, .005, False) for g in gaps])
    for w in (win, scr):
        s = 1 if _ccw(B, w) else -1
        reveal(m, B, w, 0, -.030, "roof"); bead(m, B, B.shift(w, .007 * s, True), .018, .010, "VhRubber", True, -.014, .006); pane(m, B, w, -.018)
        bead(m, B, B.shift(w, -.007 * s, True), .013, .005, "VhChrome", True)
    drip = side(B, dense(rounded([(.52, 1.86), (.40, 2.0), (.1, 2.03), (B0, 2.03)], [0, .12, .2, 0]), .08, False), bx); bead(m, B, drip, .014, .012, "roof", caps=True)
    trim(m, B, ub[::2], [0, .29, .47, .58, .72, .88, .985], "VhTrim", dense([(.905, 0), (.905, .985), (B0, .985), (B0, 0)], .12), holes=[win, scr], off=-.030, flip=True)
    bead(m, B, seam(A, B, lin(.86, B0, .11)), .020, .012, "body", sink=.008, caps=True)
    spear = side(A, np.stack([lin(1.10, 2.28, .12), np.interp(lin(1.10, 2.28, .12), [1.1, 2.28], [1.265, 1.225])], 1), (.9, 2.4, .1, 1.0)); bead(m, A, spear, .018, .010, "VhChrome", caps=True)
    for k in range(7):                             # stamped hood louvres
        x = 1.20 + k * .062; q = side(A, np.stack([[x + .012, x + .006, x, x - .006], np.linspace(1.215, 1.125, 4)], 1), (.9, 2.4, .1, 1.05)); P, N, *_ = frame(A, q)
        m.sweep(P, N, [(-.020, -.002), (.006, .012), (.012, .008), (.012, -.002)], "body", caps=True, sharp=40, scale=[.7, 1, 1, .7])
    # ---- tall slatted grille
    def gfn(u, v):
        t = np.clip(v, 0, 1); a = np.clip(v - 1, 0, 1) * math.pi / 2; b = np.clip(v - 2, 0, 1)
        return np.stack([2.43 - .36 * (np.abs(u) / .6) ** 2.2 - .05 * (1 - t) ** 3 - .10 * (1 - np.cos(a)) - .10 * b, u, .66 + .36 * t + .09 * np.sin(a) + .05 * b], -1)
    G = Surf(gfn, 1, (0, .72, 0, 3), .4)
    op = G.inv(dense(rounded([(-.02, .715), (.24, .715), (.33, .80), (.345, .98), (.27, 1.06), (-.02, 1.075)], [0, .08, .08, .07, .07, 0]), .06), (1, 2), (-.05, .72, 0, 2))
    trim(m, G, lin(0, .60, .09), [0, .3, .6, .9, 1.1, 1.4, 1.7, 2, 2.4, 3], "body", holes=[op]); trim(m, G, lin(0, .4, .13), [.05, .5, 1, 1.5, 1.95], "VhGap", off=-.055)
    oh = op[op[:, 0] > .004]; k = int(np.argmax(np.linalg.norm(np.diff(np.vstack([oh, oh[:1]]), axis=0) * (1, .4), axis=1))); oh = np.roll(oh, -k - 1, 0); oh = np.vstack([[(0, oh[0, 1])], oh, [(0, oh[-1, 1])]])
    reveal(m, G, oh, 0, -.055, "body", closed=False); bead(m, G, oh, .020, .012, "VhChrome")
    for y in np.linspace(.052, .312, 6):
        z0, z1 = np.interp(y, [.24, .30, .335], [.715, .755, .83]), np.interp(y, [0, .22, .30, .345], [1.075, 1.065, 1.035, .98]); q = G.inv(np.stack([np.full(7, y), np.linspace(z0, z1, 7)], 1), (1, 2), (0, .72, 0, 2)); P, N, *_ = frame(G, q)
        m.sweep(P - N * .008, N, [(-.009, -.012), (-.008, .003), (0, .010), (.008, .003), (.009, -.012)], "VhChrome", sharp=70)
    # ---- fenders, lamps, step
    F = pontoon([(2.75, .70, .245, .86, .19, .34, 2.5), (2.3, .715, .262, .87, .22, .40, 2.6), (FX, .720, .272, .85, .275, .46, 2.7), (1.35, .720, .262, .79, .27, .40, 2.7), (1.05, .722, .235, .66, .22, .26, 2.5), (.80, .725, .19, .54, .14, .14, 2.3), (.60, .72, .13, .47, .05, .07, 2.2), (.4, .71, .08, .42, .02, .05, 2.2)], (2.10, 2.62, 2.7))
    fender(m, F, A, np.concatenate([lin(.45, 2.1, .11), [2.18, 2.27, 2.35, 2.42, 2.48, 2.53, 2.57, 2.595, 2.612]]), lambda x: np.interp(x, [.4, 1.3, 2.2, 2.7], [.44, .44, .52, .52]), (FX, WR, .475), "fender", full=lambda x: x > 2.2, inner=.55)
    c = np.array((2.30, .665, 1.215)); m.rev([(0, -.24), (.040, -.225), (.080, -.17), (.108, -.09), (.120, -.02), (.122, 0)], "fender", c, (1, .02, 0), 24); lamp_unit(m, c + (.004, 0, 0), (1, .02, 0), .114)
    m.skin([[(2.22 + dx + rx * math.cos(a), .672 + ry * math.sin(a), z) for a in np.arange(12) * math.pi / 6] for z, dx, rx, ry in ((1.03, -.02, .085, .045), (1.08, -.005, .055, .034), (1.13, 0, .06, .036))], "fender", False)
    c = F(np.array([2.611]), np.zeros(1))[0]; c[1:] = .70, .86; m.rev([(.060, -.030), (.056, .004), (.046, .014), (.040, .010)], "VhChrome", c, (1, 0, 0), 18); m.rev([(.041, .010), (.026, .022), (0, .026)], "VhPark", c, (1, 0, 0), 16)
    m.rbox(-.24, .98, .62, .955, .415, .455, "fender", .012); m.rbox(-.22, .84, .80, .935, .448, .461, "VhRubber", .003)
    for k in range(5): m.sweep([(-.21, .818 + k * .025, .4605), (.83, .818 + k * .025, .4605)], (0, 0, 1), [(-.007, 0), (-.004, .005), (.004, .005), (.007, 0)], "VhRubber", sharp=20)
    m.add([(-.22, .76, .455), (.95, .76, .455), (.95, .76, .66), (-.22, .76, .66)], [(0, 1, 0)] * 4, [(0, 1, 2, 3)], "fender", False)
    y = half_breadth(A, np.array([-.02]), np.array([1.24]))[0]; m.rev([(.018, -.004), (.017, .004), (.009, .036)], "VhChrome", (-.02, y, 1.24), (0, 1, 0), 12)
    m.rod([(-.04, y + .036, 1.24), (.04, y + .038, 1.24), (.105, y + .028, 1.236)], .009, "VhChrome", 8, scale=[.8, 1, .55])
    for z in (.82, 1.27): yy = half_breadth(A, np.array([.71]), np.array([z]))[0]; m.rod([(.715, yy + .002, z - .035), (.715, yy + .002, z + .035)], .009, "body", 6)
    y = half_breadth(A, np.array([.66]), np.array([1.34]))[0]; m.rod([(.66, y - .01, 1.34), (.70, y + .10, 1.42), (.69, y + .20, 1.50)], .008, "VhChrome", 6)
    m.rev([(0, -.022), (.045, -.018), (.068, -.004), (.066, .004)], "VhBlack", (.69, y + .20, 1.53), (-1, .12, 0), 18); m.rev([(.066, .003), (0, .004)], "VhRail", (.69, y + .20, 1.53), (-1, .12, 0), 18)
    for y0 in (.17,):
        P = B.inv(np.stack([np.linspace(y0, y0 + .10, 4), np.linspace(1.485, 1.68, 4)], 1), (1, 2), (.42, .96, 0, .8)); Q, N, *_ = frame(B, P); m.rev([(.013, -.01), (.012, .012), (0, .019)], "VhChrome", Q[0], N[0], 10); m.rod(Q + N * np.array([[.014], [.012], [.009], [.003]]), .0034, "VhChrome", 5)
        q = B.inv(np.stack([np.linspace(y0 + .055, y0 + .145, 5), np.linspace(1.545, 1.81, 5)], 1), (1, 2), (.42, .96, 0, .8)); Q, N, *_ = frame(B, q); m.sweep(Q, N, [(-.0035, -.016), (-.003, .004), (.003, .004), (.0035, -.016)], "VhRubber", caps=True)
    # ---- panel body: flat sides, big radii
    X0, X1, HW, Z0, Z1, r, re = -.20, -3.02, 1.03, .66, 2.52, .20, .13
    def sec(v):                                    # roof centre to sill
        L = np.array([HW - r, r * math.pi / 2, Z1 - r - Z0]); d = v * L.sum(); a = np.clip((d - L[0]) / r, 0, math.pi / 2)
        return np.where(d < L[0], d, HW - r + r * np.sin(a)), np.where(d < L[0], Z1, np.where(d < L[0] + L[1], Z1 - r + r * np.cos(a), Z1 - r - (d - L[0] - L[1]))) - .045 * np.clip(d / L[0], 0, 1) ** 2 + .045 * np.clip((d - L[0]) / .5, 0, 1) ** 2 * (3 - 2 * np.clip((d - L[0]) / .5, 0, 1))
    def bfn(u, v):
        y, z = sec(v); a = np.clip((u - (X0 - re)) / re, 0, 1) * math.pi / 2; b = np.clip(((X1 + re) - u) / re, 0, 1) * math.pi / 2; c = np.maximum(a, b); ins = re * (1 - np.cos(c))
        x = np.where(a > 0, X0 - re + re * np.sin(a), np.where(b > 0, X1 + re - re * np.sin(b), u)); k = np.clip((z - Z0) / .3, 0, 1)
        return np.stack([x, y * (1 - ins / HW), z - ins * k * np.clip((z - 1.9) / .4, 0, 1)], -1)
    BX = Surf(bfn, 1, (X1, X0, 0, 1), 2.9)
    arch = np.array([(RX + .50 * math.cos(t), WR + .02 + .50 * math.sin(t)) for t in np.linspace(-.2, math.pi + .2, 23)]); au = side(BX, arch, (X1, X0, .5, 1.0)); inn = arch[:, 1] > Z0
    au = np.vstack([[(RX + math.sqrt(.25 - (Z0 - WR - .02) ** 2), 1.02)], au[inn], [(RX - math.sqrt(.25 - (Z0 - WR - .02) ** 2), 1.02)]])
    end = lambda a, b: a + (b - a) * np.linspace(0, 1, 5)
    trim(m, BX, np.concatenate([end(X1, X1 + re), lin(X1 + re, X0 - re, .30)[1:-1], end(X0 - re, X0)]), np.concatenate([np.linspace(0, .28, 4), np.linspace(.31, .47, 7), [.60, .75, .88, 1.0]]), "body", holes=[au])
    P, N, *_ = frame(BX, au[1:-1]); P = np.vstack([[(au[0, 0], HW, Z0)], P, [(au[-1, 0], HW, Z0)]]); N = np.repeat([[0, 1., 0]], len(P), 0)
    m.sweep(P, N, [(-.055, -.004), (-.050, .030), (-.020, .052), (.015, .045), (.030, .020), (.030, -.10)] if ((P[0] - P[-1])[0] > 0) else [(-.030, -.10), (-.030, .020), (-.015, .045), (.020, .052), (.050, .030), (.055, -.004)], "fender", sharp=60, caps=True)
    D = np.stack([RX - P[:, 0], 0 * P[:, 0], WR - P[:, 2]], 1); Q = P.copy(); Q[:, 1] = HW - .02; I = P.copy(); I[:, 1] = .45; n = len(P)
    m.add(np.vstack([Q, I]), np.vstack([D, D]), [(i, i + 1, n + i + 1, n + i) for i in range(n - 1)], "VhChassis"); m.add(np.vstack([I, [[RX, .45, Z0]]]), [(0, 1, 0)] * (n + 1), [(i, i + 1, n) for i in range(n - 1)], "VhChassis")
    # front wall, floor, rear frame
    ring_ = lambda u: np.vstack([BX(np.full(15, u), np.concatenate([np.linspace(0, .28, 3), np.linspace(.31, .47, 7), np.linspace(.6, 1, 5)])), [[bfn(np.array([u]), np.array([0]))[0, 0], 0, Z0]]])
    q = ring_(X0); m.add(q, [(1, 0, 0)] * 16, [range(16)], "body", False)
    for xa, xb in ((X0 - .02, au[0, 0]), (au[-1, 0], X1 + .02)): m.add([(xa, 0, Z0 + .002), (xb, 0, Z0 + .002), (xb, HW - .02, Z0 + .002), (xa, HW - .02, Z0 + .002)], [(0, 0, -1)] * 4, [(0, 1, 2, 3)], "VhChassis", False)
    m.add([(au[0, 0], 0, Z0 + .002), (au[-1, 0], 0, Z0 + .002), (au[-1, 0], .46, Z0 + .002), (au[0, 0], .46, Z0 + .002)], [(0, 0, -1)] * 4, [(0, 1, 2, 3)], "VhChassis", False)
    E = Surf(lambda u, v: np.stack([0 * u + X1, u, v], -1), 1, (0, 1.2, .5, 2.6)); E.sign = -1
    q = ring_(X1)[:, 1:]; q = np.vstack([q[:1] * (0, 1), q[1:-1], [[0, Z0]]]); door = dense(rounded([(.004, .80), (.80, .80), (.80, 2.26), (.004, 2.26)], [0, .05, .12, 0]), .2, False)
    pw = dense(rounded([(.16, 1.60), (.58, 1.60), (.58, 2.05), (.16, 2.05)], .07), .12)
    trim(m, E, [0, .4, .8, 1.0], [.7, 1.2, 1.6, 2.0, 2.4], "body", q, holes=[pw], grooves=[(door, .009, False), (np.array([(.004, .80), (.004, 2.26)]), .008, False)])
    reveal(m, E, pw, 0, -.03, "body"); bead(m, E, pw, .022, .008, "VhRubber", True, 0); pane(m, E, pw, -.012); m.add([(X1 + .05, .1, 1.5), (X1 + .05, .65, 1.5), (X1 + .05, .65, 2.12), (X1 + .05, .1, 2.12)], [(-1, 0, 0)] * 4, [(0, 1, 2, 3)], "VhGap", False)
    for z in (.98, 1.50, 2.12):
        m.rbox(X1 - .012, X1 + .002, .62, .86, z - .020, z + .020, "body", .005); m.rod([(X1 - .012, .81, z - .034), (X1 - .012, .81, z + .034)], .011, "body", 8)
    bead(m, E, dense(rounded([(.12, .90), (.68, .90), (.68, 1.48), (.12, 1.48)], .05), .2), .016, .007, "body", True)
    # side mouldings and rub rails
    fr_ = dense(rounded([(-.52, 1.30), (-2.72, 1.30), (-2.72, 2.12), (-.52, 2.12)], .10), .5); bead(m, BX, side(BX, fr_, (X1, X0, .4, 1.0)), .026, .010, "VhGilt", True)
    for z in (1.20, 1.155, 1.11): bead(m, BX, side(BX, np.stack([lin(-.33, X1 + .13, .6), np.full(len(lin(-.33, X1 + .13, .6)), z)], 1), (X1, X0, .4, 1.0)), .018, .012, "VhChrome" if z == 1.155 else "body", caps=True)
    gut = side(BX, np.stack([lin(X0 - .04, X1 + .04, .5), np.full(len(lin(X0 - .04, X1 + .04, .5)), 2.315)], 1), (X1, X0, .3, .8)); bead(m, BX, gut, .022, .020, "body", caps=True)
    # chassis, springs, lamps, bumper
    m.rod([(-2.98, .42, .60), (-1.0, .42, .56), (.9, .42, .52), (2.2, .38, .54), (2.60, .38, .54)], .055, "VhChassis", 4)
    for x0, L in ((RX, .68), (FX, .55)):
        t = np.linspace(-1, 1, 9)
        for k in range(4): m.sweep(np.stack([x0 + t * L * (1 - .2 * k), 0 * t + .50, WR - .01 - .014 * k + .10 * t * t * (1 - .2 * k) ** 2], 1), (0, 0, -1), [(-.03, -.006), (-.03, .006), (.03, .006), (.03, -.006)], "VhChassis", caps=True)
    m.rev([(.052, -.05), (.056, 0), (.050, .014), (.044, .012)], "VhChrome", (X1 - .012, .915, .80), (-1, 0, 0), 18); m.rev([(.045, .010), (.026, .026), (0, .030)], "VhTail", (X1 - .012, .915, .80), (-1, 0, 0), 18)
    m.rev([(.020, -.02), (.020, .012), (0, .020)], "VhPark", (X0 - .03, .72, 2.415), (.8, 0, .6), 10)
    ys = np.array([0, .3, .55, .75, .88, .97, 1.0]); xx = 2.80 - np.array([0, .012, .04, .085, .14, .22, .30]); P = np.stack([xx, ys, np.full(7, .60)], 1); T = np.gradient(P, axis=0); N = np.stack([T[:, 1], -T[:, 0], 0 * ys], 1); N[0] = (1, 0, 0)
    m.sweep(P, N, [(-.075, -.03), (-.080, 0), (-.070, .014), (-.02, .018), (.02, .018), (.070, .014), (.080, 0), (.075, -.03), (.06, -.012), (-.06, -.012), (-.075, -.03)], "fender", caps=True, sharp=50, t0=(0, 1, 0))
    m.rbox(2.45, 2.79, .35, .41, .56, .63, "VhChassis", .006); m.rbox(X1 - .16, X1 + .02, .0, .98, .60, .66, "VhIronwork", .008); m.rbox(X1 - .17, X1 - .10, .55, .75, .52, .62, "VhRubber", .012)
    # cab lining
    m.add([(.72, 0, .70), (.72, .70, .70), (.72, .70, 1.34), (.72, 0, 1.40)], [(-1, 0, 0)] * 4, [(0, 1, 2, 3)], "VhTrim", False); m.rbox(-.22, .80, 0, .72, .66, .69, "VhTrim", .004)
    m.add([(-.205, 0, .68), (-.205, .74, .68), (-.205, .74, 1.6), (-.205, .60, 2.06), (-.205, 0, 2.10)], [(1, 0, 0)] * 5, [range(5)], "VhTrim", False)
    xs = [.72, .4, .1, -.21]; dz = [1.33, 1.1, .72]; P = [(x, half_breadth(A, np.array([x]), np.array([z]))[0] - (.10 if z > 1.3 else .04 if z > .9 else .08), z) for z in dz for x in xs]; m.add(P, [(0, -1, 0)] * 12, [(i * 4 + k, i * 4 + k + 1, i * 4 + k + 5, i * 4 + k + 4) for i in (0, 1) for k in range(3)], "VhTrim")
    m.add(P[:4] + [(x, .70 if x > .5 else .72, 1.318) for x in xs], [(0, -.2, 1)] * 8, [(k, k + 1, k + 5, k + 4) for k in range(3)], "VhSeat")
    m.mirror(mk)
    # ---- centre line parts
    u = np.concatenate([lin(1.05, 2.1, .15), [2.2, 2.3, 2.38, 2.44, 2.48, 2.494]]); P, N, *_ = frame(A, np.stack([u, 0 * u], 1)); N[:, 1] = 0; m.sweep(P, N, [(-.012, -.004), (-.008, .009), (.008, .009), (.012, -.004)], "VhChrome", sharp=80)
    v = np.linspace(1.9, .08, 9); P, N, *_ = frame(G, np.stack([0 * v, v], 1)); N[:, 1] = 0; m.sweep(P, N, [(-.022, -.02), (-.016, .010), (.016, .010), (.022, -.02)], "VhChrome", sharp=80)
    u = np.array([.875, .82, .74, .66, .60, .555]); P, N, *_ = frame(B, np.stack([u, 0 * u], 1)); N[:, 1] = 0; m.sweep(P, N, [(-.018, -.02), (-.012, .008), (.012, .008), (.018, -.02)], "roof", sharp=60)
    ff = VMesh("t"); fittings(ff, rear=False); ff.v = [(x, y * 1.12, z) for x, y, z in ff.v]; m.merge(ff, (.07, .02, .262), remap={"dash": "VhWheel"})
    m.rod([(RX, -.75, WR), (RX, .75, WR)], .05, "VhChassis", 10); m.rev([(.04, -.16), (.14, -.1), (.17, 0), (.14, .1), (.04, .16)], "VhChassis", (RX, 0, WR), (1, 0, 0), 14); m.rod([(FX, -.72, WR - .03), (FX, .72, WR - .03)], .035, "VhChassis", 8)
    m.rod([(RX, 0, WR), (.6, 0, .55)], .04, "VhChassis", 8); m.rbox(1.0, 2.1, -.2, .2, .38, .72, "VhChassis", .05); m.rod([(1.0, -.28, .50), (-.8, -.30, .46), (-1.1, -.62, .46), (-1.1, -.98, .46)], .024, "VhSteel", 8)
    m.rbox(-1.0, -.3, .50, .86, .40, .62, "VhChassis", .05)
    m.rod([(X1 - .02, -.03, 1.36), (X1 - .05, -.03, 1.36), (X1 - .05, -.16, 1.35)], .010, "VhChrome", 7); m.rod([(X1 - .010, .028, .84), (X1 - .010, .028, 2.22)], .008, "VhSteel", 6)
    plate(m, (X1 - .02, -.62, .86 + .06), -1)
    box = (X1, X0, .4, 1.0)
    lettering(m, BX, "GULL LAUNDRY", -1.62, 1.60, .27, "VhCream", 1.90, box, .0018); lettering(m, BX, "PORT SORROW   HARBOR 0417", -1.62, 1.415, .085, "VhGilt", 1.55, box, .0018)
    for sd in (-1, 1):                             # flying gull mark over the name
        w = [(-.21, .035), (-.12, .085), (-.045, .065), (0, .025), (.045, .065), (.12, .085), (.21, .035)]; lo = [(-.21, .032), (-.12, .062), (-.05, .035), (0, -.020), (.05, .035), (.12, .062), (.21, .032)]
        decal(m, BX, [(-1.62 + a, 1.935 + b) for a, b in w + lo], [(k, k + 1, 8 + k, 7 + k) for k in range(6)], "VhCream", sd, .0018, box)
    s = dict(body="VhGreen", door="VhGreen", roof="VhGreen", fender="VhBlack")
    f, d = wheel("SM_Wheel_Truck", .40, .235, .185, "VhBlack", "VhMaroon", None), wheel("SM_Wheel_TruckDual", .40, .235, .185, "VhBlack", "VhMaroon", None, dual=True)
    full = VMesh("SM_DeliveryTruck").merge(m, remap=s)
    for k, sd in ((0, -1), (math.pi, 1)): full.merge(f, (FX, sd * TY, WR), k); full.merge(d, (RX, sd * .88, WR), k)
    return [full.finish(), VMesh("SM_DeliveryTruck_Body").merge(m, remap=s).finish(), f.finish(), d.finish()]


def remapped(name, base, slots, extra=None, wheels=None):
    m = VMesh(name).merge(base, remap=slots)
    if extra: extra(m)
    if wheels:
        for x in (WX, -WX):
            m.merge(wheels, (x, -WY, WZ)); m.merge(wheels, (x, WY, WZ), math.pi)
    return m.finish()


# ------------------------------------------------------------------ elevated railway car
def rivets(m, P, n, r=.011, mat="VhCar"):
    """Button-head rivets: tiny pyramids with rounded shading."""
    n = np.array(n, float); a = np.cross(n, (0, 0, 1) if abs(n[2]) < .9 else (1, 0, 0)); a /= np.linalg.norm(a); b = np.cross(n, a)
    for p in np.asarray(P, float):
        V = [p + (a * c + b * s) * r - n * .001 for c, s in ((1, 0), (0, 1), (-1, 0), (0, -1))] + [p + n * r * .62]
        N = [n * .5 + a * c + b * s for c, s in ((1, 0), (0, 1), (-1, 0), (0, -1))] + [n]
        m.add(V, np.array(N) / np.linalg.norm(N, axis=1, keepdims=True), [(0, 1, 4), (1, 2, 4), (2, 3, 4), (3, 0, 4)], mat)


def wheelset():
    """Two flanged wheels on their axle. Origin at the middle of the axle, which runs along Y."""
    m = VMesh("SM_TrainWheelset"); D, W = "VhIronwork", .41; mk = m.mark()
    prof = [(0, -.075), (.30, -.075), (.30, -.045), (.372, -.045), (W, -.030), (W + .004, .055), (W + .030, .062), (W + .030, .080), (.375, .085), (.345, .060), (.13, .045), (0, .062)]
    m.rev([(r, -h) for r, h in prof][::-1], D, (0, .755, 0), (0, 1, 0), 20, 30)       # flange on the inner side
    m.rev([(W + .0015, -.044), (W + .0040, .024)], "VhRail", (0, .755, 0), (0, 1, 0), 20)
    for k in range(4):                             # lightening bosses, so the spin can be seen
        a = math.pi / 4 + k * math.pi / 2; m.rev([(.050, 0), (.050, .004), (.036, .012), (0, .012)], "VhCarDark", (.21 * math.cos(a), .829, .21 * math.sin(a)), (0, 1, 0), 6)
    m.mirror(mk); m.rod([(0, -1.05, 0), (0, 1.05, 0)], .065, D, 8)
    return m


def bogie(name="SM_TrainBogie", wheels=False):
    """Motor truck: side frames, equaliser bars, coil springs, axle boxes, third-rail beam. Origin on the rail top, centre."""
    m = VMesh(name); D, W, HB = "VhIronwork", .41, .875
    if wheels:
        for x in (-HB, HB): m.merge(wheelset(), (x, 0, W))
    mk = m.mark()
    for x in (-HB, HB):
        # axle box and pedestal
        m.rbox(x - .105, x + .105, .93, 1.10, W - .13, W + .12, D, .02); m.rbox(x - .085, x + .085, 1.10, 1.118, W - .10, W + .07, D, .008); m.rev([(.030, 0), (.026, .014), (0, .016)], D, (x, 1.117, W - .015), (0, 1, 0), 10)
        for s in (-1, 1): m.rbox(x + s * .150 - .04, x + s * .150 + .04, .955, 1.045, W - .17, W + .21, D, .010)
        m.rbox(x - .19, x + .19, .97, 1.03, W - .205, W - .165, D, .006)
        for s in (-1, 1): m.rbox(x + s * .47 - .035, x + s * .47 + .035, .70, .80, W - .15, W + .13, D, .015)      # brake shoes
        rivets(m, [(x + s * .150, 1.046, W + h) for s in (-1, 1) for h in (-.12, -.04, .04, .16)], (0, 1, 0), .013, D)
    # side frame: cast top chord with dropped middle, equaliser bar and springs
    P = [(-1.32, 1.0, W + .20), (-1.05, 1.0, W + .235), (-.55, 1.0, W + .235), (-.34, 1.0, W + .15), (.34, 1.0, W + .15), (.55, 1.0, W + .235), (1.05, 1.0, W + .235), (1.32, 1.0, W + .20)]
    m.sweep(P, (0, 0, 1), [(-.045, -.05), (-.045, .05), (.045, .05), (.045, -.05), (-.045, -.05)], D, caps=True, sharp=20)
    m.sweep([(-HB, 1.075, W + .125), (-.62, 1.075, W + .10), (-.42, 1.075, W - .10), (.42, 1.075, W - .10), (.62, 1.075, W + .10), (HB, 1.075, W + .125)], (0, 0, 1), [(-.020, -.045), (-.020, .045), (.020, .045), (.020, -.045), (-.020, -.045)], D, caps=True, sharp=20)
    for x in (-.24, .24):
        t = np.linspace(0, 1, 4 * 7 + 1); m.rod(np.stack([x + .058 * np.cos(t * 8 * math.pi), .995 + .050 * np.sin(t * 8 * math.pi), W - .045 + .15 * t], 1), .013, D, 3)
        m.rbox(x - .08, x + .08, .92, 1.07, W - .075, W - .050, D, .006)
    # third-rail beam and shoe
    m.rbox(-.70, .70, 1.13, 1.20, W - .20, W - .06, "VhWoodwork", .008)
    for x in (-.55, .55): m.rbox(x - .04, x + .04, 1.03, 1.14, W - .16, W - .10, D, .005)
    m.rbox(-.10, .10, 1.195, 1.225, W - .19, W - .07, D, .006); m.rod([(-.05, 1.21, W - .15), (-.05, 1.25, W - .24), (.12, 1.25, W - .27)], .012, "VhSteel", 6); m.rbox(-.09, .15, 1.215, 1.30, W - .295, W - .270, "VhSteel", .006)
    m.rod([(.10, 1.19, W - .10), (.30, 1.15, W + .02), (.40, 1.02, W + .30)], .014, "VhRubber", 6)
    m.mirror(mk)
    m.rbox(-.20, .20, -1.02, 1.02, W + .02, W + .20, D, .02); m.rev([(.26, .19), (.26, .28), (0, .28)], D, (0, 0, W), n=16)
    for x in (-1.32, 1.32): m.rbox(x - .04, x + .04, -1.05, 1.05, W + .13, W + .24, D, .01)
    m.rbox(.27, .74, -.52, .52, W - .24, W + .14, "VhCarDark", .06); m.rbox(-.74, -.27, -.52, .52, W - .24, W + .14, "VhCarDark", .06)
    return m


def train():
    """Steel elevated car, 1920s stock still running. Origin at the rail top in the middle of the car; the same at both ends."""
    q = VMesh("quarter"); HX, HY, RC, C = 5.42, 1.33, .20, "VhCar"; mk = q.mark()
    lin = lambda a, b, s: np.linspace(a, b, max(2, int(round(abs(b - a) / s)) + 1))
    Z0, ZE = .98, 3.04
    L1, La = HX - RC, RC * math.pi / 2
    def plan(u):
        a = np.clip((u - L1) / RC, 0, math.pi / 2); y3 = u - L1 - La
        return np.where(u < L1, u, L1 + RC * np.sin(a) + .06 * np.sin(np.clip(y3 / (HY - RC), 0, 1) * math.pi / 2)), np.where(u < L1, HY, np.where(y3 < 0, HY - RC + RC * np.cos(a), HY - RC - y3))
    UE = L1 + La + HY - RC
    def wf(u, v): x, y = plan(u); return np.stack([x, y, v], -1)
    S = Surf(wf, -1, (0, UE, Z0, ZE + .06), 1.0)
    e = lambda y: L1 + La + HY - RC - y            # u on the end wall from its y
    rect = lambda x0, x1, z0, z1, r=.05, st=.9: dense(rounded([(x0, z0), (x1, z0), (x1, z1), (x0, z1)], r, 3), st)
    side_w = [rect(x - .31, x + .31, 1.98, 2.76, .06) for x in (.43, 1.27, 2.11, 4.72)]
    door = rect(2.66, 4.06, 1.10, 2.90, .03)
    end_w = rect(e(1.02), e(.50), 1.95, 2.70, .06); end_d = rect(e(.36), e(-.02), 1.12, 2.86, .001)
    end_d[:, 0] = np.where(end_d[:, 0] > UE - .001, UE + .02, end_d[:, 0])
    us = np.concatenate([lin(0, L1, .9), L1 + La * np.linspace(.17, 1, 6), L1 + La + (HY - RC) * np.linspace(.25, 1, 4)]); vs = [Z0, 1.5, 1.93, 2.4, 2.85, ZE + .06]
    holes = side_w + [door, end_w, end_d]
    trim(q, S, us, vs, C, holes=holes)
    trim(q, S, lin(0, L1 + La, .9), [1.15, 1.9, 2.4, 3.0], "VhCarLit", holes=side_w + [door], off=-.075, flip=True)
    trim(q, S, L1 + La + (HY - RC) * np.linspace(0, 1, 4), [1.15, 1.9, 2.4, 3.0], "VhCarLit", holes=[end_w, end_d], off=-.075, flip=True)
    for w in side_w + [end_w]:
        reveal(q, S, w, 0, -.075, C)
        s = 1 if _ccw(S, w) else -1
        P, N, *_ = frame(S, S.shift(w, .019 * s, True)); q.sweep(P - N * .030, N, [(-.022, -.02), (-.020, .010), (.020, .010), (.022, -.02), (-.022, -.02)], "VhCarSash", True, sharp=30)
        P, N, *_ = frame(S, S.shift(w, -.022 * s, True)); q.sweep(P, N, [(-.020, .006), (.018, .006), (.020, -.002)], C, True, sharp=60)
        lo, hi = w.min(0), w.max(0); zm = lo[1] + (hi[1] - lo[1]) * .60; P, N, *_ = frame(S, np.array([(lo[0] + .02, zm), ((lo[0] + hi[0]) / 2, zm), (hi[0] - .02, zm)])); q.sweep(P - N * .026, (0, 0, 1), [(-.018, -.018), (-.018, .018), (.018, .018), (.018, -.018), (-.018, -.018)], "VhCarSash", sharp=20)
        pane(q, S, w, -.036, "VhGlassWarm", 1.0)
        P, N, *_ = frame(S, np.array([(lo[0] - .03, lo[1] - .035), (hi[0] + .03, lo[1] - .035)])); q.sweep(P, N, [(-.022, -.002), (-.016, .022), (.006, .026), (.018, -.002)], C, caps=True, sharp=30)   # rain sill
    # ---- plates, posts and rivets
    path = np.concatenate([lin(0, L1, 1.0), L1 + La * np.linspace(.17, 1, 6), [L1 + La + .3, UE - .38]]); full = np.concatenate([path[:-1], [L1 + La + .6, UE]])
    def band(p, z, h, t=.009, sp=.13, rows=2):
        for a, b in ((p[p < 2.62], None), (p[p > 4.10], None)) if z < 2.9 else ((p, None),):
            a = np.concatenate([a, [2.62]]) if a[0] < 1 and z < 2.9 else np.concatenate([[4.10], a]) if z < 2.9 else a
            P, N, *_ = frame(S, np.stack([a, np.full(len(a), z)], 1)); q.sweep(P, N, [(-h / 2, -.002), (-h / 2, t), (h / 2, t), (h / 2, -.002)], C, sharp=20, caps=True)
            uu = np.arange(a[0] + sp / 2, a[-1], sp)
            for r in ((-h * .32, h * .32) if rows == 2 else (0,)):
                P, N, *_ = frame(S, np.stack([uu, np.full(len(uu), z + r)], 1))
                for k in range(len(uu)): rivets(q, [P[k] + N[k] * t], N[k], .0105, C)
    band(path, 1.865, .11); band(full, 2.945, .11, sp=.14); band(path, 1.045, .10, sp=.14)
    for x in (.0, .85, 1.69, 2.52, 4.20, 5.12):
        a, b = 1.095, 1.81; w = .032 if x else .032
        for z0, z1 in ((a, b), (1.92, 2.89)):
            q.sweep([(x, HY, z0), (x, HY, z1)], (0, 1, 0), [(-w, -.002), (-w, .008), (w, .008), (w, -.002)] if x else [(0, .008), (w, .008), (w, -.002)], C, sharp=20)
        rivets(q, [(x if x else .0, HY + .008, z) for z in np.concatenate([np.arange(1.14, 1.80, .11), np.arange(1.97, 2.87, .11)])], (0, 1, 0), .010, C) if x else None
    for z in np.arange(1.14, 2.87, .11):
        if not 1.80 < z < 1.95: rivets(q, [(.018, HY + .008, z)], (0, 1, 0), .010, C)
    # ---- sliding doors: two leaves in a recess with their own glass
    reveal(q, S, door, 0, -.075, C); y = HY - .062
    for x0, x1 in ((2.630, 3.356), (3.364, 4.090)):
        xa, xb = max(x0, 2.665), min(x1, 4.055); L = Surf(lambda u, v, y=y: np.stack([u, 0 * u + y, v], -1), -1, (x0, x1, 1.05, 2.95), 1.0); g = rect(xa + .13, xb - .13, 1.80, 2.72, .06)
        trim(q, L, [x0, x1], [1.075, 1.6, 2.925], C, holes=[g]); s = 1 if _ccw(L, g) else -1; reveal(q, L, g, 0, -.03, C)
        P, N, *_ = frame(L, L.shift(g, .004 * s, True)); q.sweep(P, N, [(-.016, -.004), (-.010, .010), (.010, .010), (.016, -.004)], "VhCarSash", True, sharp=60); pane(q, L, g, -.016, "VhGlassWarm", 1)
        P, N, *_ = frame(L, rect(xa + .13, xb - .13, 1.22, 1.68, .03)); q.sweep(P, N, [(-.012, -.001), (0, .008), (.012, -.001)], C, True, sharp=60)
        xe = x1 if x0 < 3 else x0; q.rbox(xe - .014, xe + .014, y - .004, y + .012, 1.11, 2.89, "VhRubber", .005)
        q.rbox(x0 + .055 if x0 > 3 else x1 - .085, x0 + .085 if x0 > 3 else x1 - .055, y - .002, y + .022, 1.75, 1.98, "VhBrass", .008)
        trim(q, L, [x0, x1], [1.105, 2.895], "VhCarLit", holes=[g], off=-.034, flip=True)
    q.rbox(2.62, 4.10, HY - .08, HY + .095, 1.055, 1.10, "VhIronwork", .008); q.rbox(2.60, 4.12, HY - .01, HY + .035, 2.905, 2.945, C, .010)
    q.rev([(.055, -.01), (.055, .012), (.048, .016), (.040, .012)], C, (3.36, HY, 2.995), (0, 1, 0), 14); q.rev([(.041, .012), (.024, .022), (0, .025)], "VhBeacon", (3.36, HY, 2.995), (0, 1, 0), 12)
    for x in (2.575, 4.145): q.rod([(x, HY - .005, 1.45), (x, HY + .045, 1.47), (x, HY + .045, 2.23), (x, HY - .005, 2.25)], .013, "VhBrass", 7)
    # ---- end: door, sign box, headlamp, markers, anticlimber, coupler
    XE = HX + .06; E = Surf(lambda u, v: np.stack([0 * u + XE - .055, u, v], -1), 1, (0, .5, 1.05, 2.95), 1.0); g = rect(-.02, .24, 1.85, 2.66, .001)
    reveal(q, S, dense([(UE, 1.12), (e(.36), 1.12), (e(.36), 2.86), (UE, 2.86)], .3, False), 0, -.075, C, False, (XE, 0, 2.0))
    trim(q, E, [0, .42], [1.08, 1.7, 2.3, 2.92], C, holes=[g]); q.rbox(XE - .06, XE - .045, .235, .265, 1.83, 2.68, "VhCarSash", .004); q.rbox(XE - .06, XE - .045, 0, .265, 1.82, 1.85, "VhCarSash", .004); q.rbox(XE - .06, XE - .045, 0, .265, 2.655, 2.685, "VhCarSash", .004)
    q.add([(XE - .07, 0, 1.84), (XE - .07, .25, 1.84), (XE - .07, .25, 2.67), (XE - .07, 0, 2.67)], [(1, 0, 0)] * 4, [(0, 1, 2, 3)], "VhGlassWarm", False)
    trim(q, E, [0, .42], [1.08, 2.92], "VhCarLit", holes=[g], off=-.034, flip=True)
    q.sweep([(XE - .054, .10, 1.24), (XE - .054, .28, 1.24), (XE - .054, .28, 1.70), (XE - .054, .10, 1.70), (XE - .054, .10, 1.24)], (1, 0, 0), [(-.010, -.001), (0, .008), (.010, -.001)], C, sharp=60)
    for y in (.44,): q.rod([(XE - .02, y, 1.30), (XE + .05, y, 1.33), (XE + .05, y, 2.60), (XE - .02, y, 2.63)], .014, "VhBrass", 7)
    lamp = np.array((XE - .035, .76, 1.50)); q.rev([(.115, -.02), (.125, .03), (.128, .09), (.120, .105), (.108, .100)], C, lamp, (1, .03, 0), 22); lamp_unit(q, lamp + (.094, .003, 0), (1, .03, 0), .100)
    mrk = (XE - .16, 1.10, 2.86); q.rev([(.0, -.075), (.055, -.07), (.060, .060), (.066, .064), (.066, .078), (.050, .080)], C, mrk, (1, .25, 0), 14); q.rev([(.052, .076), (.030, .090), (0, .095)], "VhBeacon", mrk, (1, .25, 0), 14)
    yy = np.array([0, .4, .8, 1.05, 1.20, 1.27]); xx = np.array([.17, .165, .14, .10, .04, -.06]) + HX
    for k in range(3): q.sweep(np.stack([xx, yy, np.full(6, .955 + .045 * k)], 1), (0, 0, 1), [(-.115, 0), (-.10, .012), (.10, .012), (.10, -.012), (-.10, -.012), (-.115, 0)], "VhIronwork", sharp=50, t0=(0, 1, 0))
    q.sweep(np.stack([xx - .05, yy, np.full(6, 1.0)], 1), (0, 0, 1), [(-.02, -.09), (-.02, .11), (.05, .11), (.05, -.09), (-.02, -.09)], C, sharp=20, t0=(0, 1, 0))
    q.rod([(HX + .10, .30, .90), (HX + .16, .30, .72), (HX + .12, .16, .60)], .012, "VhIronwork", 6)
    # ---- underframe and gear between the bogies
    q.rbox(0, HX - .02, HY - .16, HY - .04, .82, 1.0, "VhCarDark", .01); q.rbox(0, HX, 0, HY - .05, .955, 1.0, "VhCarDark", .003)
    q.rbox(0, HX - .1, .16, .28, .72, .96, "VhCarDark", .01)
    # ---- interior: floor, lengthwise benches, poles, straps, ceiling lamps
    q.add([(0, 0, 1.12), (HX - .05, 0, 1.12), (HX - .05, HY - .08, 1.12), (0, HY - .08, 1.12)], [(0, 0, 1)] * 4, [(0, 1, 2, 3)], "VhWoodwork", False)
    for a, b in ((0, 2.50), (4.22, 5.25)):
        q.rbox(a, b, HY - .56, HY - .09, 1.42, 1.56, "VhSeat", .03); q.rbox(a, b, HY - .19, HY - .085, 1.56, 1.955, "VhSeat", .03); q.rbox(a + (.02 if a else 0), b - .02, HY - .46, HY - .12, 1.12, 1.42, "VhCarDark", .01)
        q.rod([(a, .62, 2.80), (b, .62, 2.80)], .012, "VhBrass", 6)
        for x in np.arange(a + .21, b, .56):
            q.rod([(x, .62, 2.80), (x, .62, 2.62)], .008, "VhGap", 4); torus(q, (x, .62, 2.56), (1, 0, 0), .055, .008, "VhGap", 9, 3)
    for x in (2.56, 4.16): q.rod([(x, .62, 1.12), (x, .62, 3.12)], .017, "VhBrass", 7)
    # ---- roof: lower deck curving to a clerestory
    CX, CY = 4.55, .70
    def dome(ex, ey, z0, rise, run, p, r=0.0):    # height grows with the distance from a rounded outline
        def f(u, v):
            a, b = (ex - np.abs(u)) / run, (ey - np.abs(v)) / run; q = r / run
            d0 = q - np.where((a < q) & (b < q), np.hypot(q - a, q - b), q - np.minimum(a, b)); k = .16 * np.clip(d0 / .25, 1e-4, 1)
            d = np.clip(np.minimum(d0, .5 * (a + b - np.sqrt((a - b) ** 2 + k * k)) + k * .10), 0, 1)
            return np.stack([u, v, z0 + rise * (1 - (1 - d) ** p) ** (1 / p)], -1)
        return Surf(f, 1, (0, ex, 0, ey), 1.0)
    lat = lambda e_: e_ - np.array([0, .012, .035, .075, .13, .21, .31, .43, .57])
    def outline(us, vs, r):                        # outline whose points sit on the mesh lines, so the deck stays smooth
        ex, ey = us[-1], vs[-1]; t = np.linspace(0, math.pi / 2, 6); arc = np.stack([ex - r + r * np.cos(t), ey - r + r * np.sin(t)], 1) if r else np.array([(ex, ey)])
        return np.vstack([[(0, 0)], [(u, 0) for u in us[1:]], [(ex, v) for v in vs[1:-1] if v < ey - r - .01], arc, [(u, ey) for u in us[-2:0:-1] if u < ex - r - .01], [(0, ey)], [(0, v) for v in vs[-2:0:-1]]])
    R1 = dome(HX + .055, HY + .035, ZE + .03, .29, .60, 2.3, RC + .03)
    us = np.unique(np.concatenate([np.linspace(0, CX, 6), lat(HX + .055)[:7]])); vs = np.unique(np.concatenate([[0, .35, CY], lat(HY + .035)[:8]])); o1 = outline(us, vs, RC + .03)
    hole = np.vstack([[(u, -.05) for u in us[us <= CX + 1e-6]], [(CX, v) for v in vs[vs <= CY + 1e-6]], [(u, CY) for u in us[us < CX - 1e-6][::-1]], [(-.05, CY), (-.05, -.05)]])
    trim(q, R1, us, vs, "VhCarDark", o1, holes=[hole])
    edge = o1[(o1[:, 0] > .001) | (o1[:, 1] > .5)]; edge = edge[(edge[:, 0] > .001) | (edge[:, 1] > HY)]; edge = edge[edge[:, 0] + edge[:, 1] > 1.0]; edge = np.vstack([[(HX + .055, 0)], edge[edge[:, 1] > .001]])
    P = R1(edge[:, 0], edge[:, 1]); q.sweep(P, np.stack([np.gradient(P[:, 1]), -np.gradient(P[:, 0]), 0 * P[:, 0]], 1), [(-.028, -.05), (-.028, .006), (-.018, .014), (.018, .014), (.026, .004), (.026, -.02)], C, sharp=40)
    P2 = P.copy(); P2[:, 2] -= .024; I = P2.copy(); I[:, 0] = np.minimum(I[:, 0], HX - .03); I[:, 1] = np.minimum(I[:, 1], HY - .03); n = len(P); q.add(np.vstack([P2, I]), [(0, 0, -1)] * (2 * n), [(i, i + 1, n + i + 1, n + i) for i in range(n - 1)], C)
    zc = 3.58; cw = lambda a, b, y=CY: Surf(lambda u, v: np.stack([u, 0 * u + y, v], -1), -1, (a, b, 3.2, 3.6), 1.0)
    W = cw(0, CX); lights = [rect(x - .23, x + .23, 3.405, 3.535, .03) for x in np.arange(.42, 4.4, .82)]; trim(q, W, [0, CX], [3.30, zc], C, holes=lights)
    for w in lights: reveal(q, W, w, 0, -.02, C); pane(q, W, w, -.012, "VhCarLit", 1)
    q.add([(CX, 0, 3.30), (CX, CY, 3.30), (CX, CY, zc), (CX, 0, zc)], [(1, 0, 0)] * 4, [(0, 1, 2, 3)], C, False)
    R2 = dome(CX + .07, CY + .07, zc, .12, .50, 2.2); q_ = lambda e_: e_ - np.array([0, .015, .05, .12, .24, .42])
    us, vs = np.concatenate([np.linspace(0, 4.0, 5), q_(CX + .07)[::-1]]), np.concatenate([[0, .2], q_(CY + .07)[::-1]]); trim(q, R2, us, vs, "VhCarDark", outline(us, vs, 0))
    for x in np.arange(.82, 4.4, .82):             # soldered seams in the roof sheet
        P, N, *_ = frame(R2, np.stack([0 * vs + x, vs], 1)); q.sweep(P, N, [(-.012, -.002), (-.005, .010), (.005, .010), (.012, -.002)], "VhCarDark", sharp=80)
    q.sweep([(0, CY + .07, zc - .012), (CX + .07, CY + .07, zc - .012)], (0, 1, 0), [(-.022, -.05), (-.022, .006), (.014, .010), (.018, -.02)], C, caps=True, sharp=40); q.sweep([(CX + .07, CY + .075, zc - .012), (CX + .07, 0, zc - .012)], (1, 0, 0), [(-.022, -.05), (-.022, .006), (.014, .010), (.018, -.02)], C, caps=True, sharp=40)
    q.add([(0, CY - .01, zc - .022), (CX, CY - .01, zc - .022), (CX + .06, CY + .06, zc - .022), (0, CY + .06, zc - .022)], [(0, 0, -1)] * 4, [(0, 1, 2, 3)], C, False)
    # ceiling, seen from the street through the windows
    q.add([(0, CY, 3.10), (HX - .08, CY, 3.10), (HX - .08, HY - .07, 2.98), (0, HY - .07, 2.98)], [(0, -.2, -1)] * 4, [(0, 1, 2, 3)], "VhCarLit", False); q.add([(0, 0, 3.16), (HX - .08, 0, 3.16), (HX - .08, CY, 3.10), (0, CY, 3.10)], [(0, 0, -1)] * 4, [(0, 1, 2, 3)], "VhCarLit", False)
    for x in (.45, 1.65, 2.85, 4.05, 5.0): q.rev([(0, -.10), (.05, -.09), (.082, -.05), (.075, 0)], "VhCarLamp", (x, .62, 3.10), n=8); q.rev([(.05, 0), (.085, .002), (.085, .02)], "VhBrass", (x, .62, 3.09), n=8)
    for x in (1.15, 2.80, 4.10):                   # roof ventilators
        q.rbox(x - .13, x + .13, .16, .42, 3.68, 3.74, "VhCarDark", .012); q.skin([[(x + sx * w, .29 + sy * d, z) for sx, sy in ((-1, -1), (1, -1), (1, 1), (-1, 1))] for z, w, d in ((3.735, .10, .10), (3.775, .10, .10), (3.79, .16, .16), (3.815, .16, .16), (3.85, .08, .08))], "VhCarDark", smooth=False)
    q.mirror(mk)
    m = VMesh("SM_TrainCar").merge(q); m.merge(q, rz=math.pi)
    # ---- one-off gear under the floor
    I = "VhIronwork"
    m.rev([(0, -.62), (.14, -.60), (.20, -.55), (.20, .55), (.14, .60), (0, .62)], "VhCarDark", (.25, -.72, .60), (1, 0, 0), 16); m.rev([(0, -.40), (.11, -.38), (.15, -.34), (.15, .34), (.11, .38), (0, .40)], "VhCarDark", (-1.20, -.76, .62), (1, 0, 0), 14)
    for x in (-.15, .65, -1.42, -.98): m.rbox(x - .02, x + .02, -.93, -.52, .60, .96, I, .005)
    m.rbox(-.95, .25, .55, 1.05, .42, .95, "VhCarDark", .03); m.rbox(.45, 1.45, .58, 1.10, .46, .95, "VhCarDark", .02); m.rbox(-1.75, -1.10, .60, 1.02, .50, .95, "VhCarDark", .02)
    for k in range(9): m.rbox(.50 + k * .105, .55 + k * .105, 1.095, 1.112, .50, .90, I, .004)
    for x in (-.65, -.05): m.rev([(.05, 0), (.05, .02), (.03, .03), (0, .03)], I, (x, 1.05, .70), (0, 1, 0), 10)
    m.rod([(-2.3, -.45, .80), (2.3, -.45, .80)], .022, I, 6); m.rod([(-2.3, .42, .86), (2.3, .42, .86)], .028, I, 6)
    for s in (-1, 1):                              # couplers, destination signs, numbers
        t = VMesh("t"); X = HX + .06
        t.rbox(HX - .30, HX + .22, -.07, .07, .70, .84, I, .015); t.skin([[(HX + .20 + dx, sy * w, .77 + sz * h) for sy, sz in ((-1, -1), (1, -1), (1, 1), (-1, 1))] for dx, w, h in ((0, .09, .09), (.05, .15, .14), (.17, .15, .14), (.20, .12, .12))], I, smooth=False)
        t.rev([(.045, 0), (.030, .035), (0, .055)], "VhSteel", (HX + .40, .06, .77), (1, 0, 0), 10); t.rev([(.05, 0), (.045, .003), (0, -.02 + .023)], "VhGap", (HX + .4005, -.065, .77), (1, 0, 0), 10)
        t.rod([(HX - .1, -.28, .86), (HX + .22, -.26, .80), (HX + .30, -.20, .52), (HX + .26, -.12, .42)], .022, "VhRubber", 7)
        t.rbox(X - .03, X + .055, -.52, .52, 2.885, 3.045, C, .012); t.rbox(X + .050, X + .058, -.47, .47, 2.915, 3.015, "VhCarLit", .002); text(t, "HARBOR LOOP", (X + .0595, 0, 2.930), .072, "VhGap", (1, 0, 0), .84, 2)
        text(t, "417", (X + .0012, -.78, 1.70), .10, "VhGilt", (1, 0, 0), None, 2)
        m.merge(t, rz=0 if s > 0 else math.pi)
    t = VMesh("t")
    text(t, "PORT SORROW ELEVATED", (0, -HY - .0102, 2.914), .062, "VhGilt", (0, -1, 0), 1.75, 1)
    for x in (-2.11, 2.11): text(t, "417", (x, -HY - .0016, 1.42), .20, "VhGilt", (0, -1, 0), None, 2)
    m.merge(t); m.merge(t, rz=math.pi)
    b = bogie("t", True); w = VMesh("SM_TrainCar_Body").merge(m)
    for x, rz in ((3.55, 0), (-3.55, math.pi)): m.merge(b, (x, 0, 0), rz)
    return [m.finish(), w.finish(), bogie().finish(), wheelset().finish()]


def assets():
    b = sedan_body(); fittings(b)
    w = wheel("SM_Wheel_Sedan")
    A, B, *_ = sedan_shapes()
    black = dict(body="VhBlack", door="VhBlack", roof="VhBlack", fender="VhBlack", dash="VhWheel")
    maroon = dict(body="VhMaroon", door="VhMaroon", roof="VhMaroon", fender="VhMaroon", dash="VhMaroon")
    out = [remapped("SM_Sedan_Body", b, black), remapped("SM_Sedan", b, black, None, w), remapped("SM_Sedan_Maroon", b, maroon, None, w), w.finish()]
    taxi = dict(body="VhAmber", door="VhAmber", roof="VhAmber", fender="VhBlack", dash="VhWheel")
    out += [remapped("SM_Taxi_Body", b, taxi, lambda m: taxi_kit(m, A, B)), remapped("SM_Taxi", b, taxi, lambda m: taxi_kit(m, A, B), w)]
    cop = dict(body="VhBlack", door="VhCream", roof="VhCream", fender="VhBlack", dash="VhWheel")
    out += [remapped("SM_PoliceCar_Body", b, cop, lambda m: police_kit(m, A, B)), remapped("SM_PoliceCar", b, cop, lambda m: police_kit(m, A, B), w)]
    out += trucks() + train()
    return out
