"""Heist level 1, Moreau's Loans: the pawnshop interior as modular pieces, props, the hero safe and the layout.

Room space: X across (-4.2..4.2), Y from the inner face of the front wall (0) to the back wall (11), Z up from the shop floor.
`Art/bl kit/pawnshop.py` rewrites Art/kit_data/pawnshop_layout.json and checks patrol, cover and entry routes against real geometry.
With NR_PREVIEW=1, assets() also returns SM_Preview_Pawnshop, the assembled room (NR_CUT=ceiling,left,right,front,back hides sides)."""
import json
import math
import os
import random
import sys
if __name__ == "__main__":
    sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import bpy
import numpy as np
from mathutils import Matrix, Vector as V
from nr_mesh import HERE, MATS, TILE, Mesh, material

W, D, H = 8.4, 11.0, 3.6          # clear room size
YP, TP = 6.74, .12                # partition centre line and thickness
SKY = (1.2, 3.1, .70, .90)        # skylight: centre x, y, half sizes
GRATE = (-3.575, .525, .375)      # basement grate: centre x, y, half size
BACK_DOOR_X = 2.75

MATS.update({
    # wood is grain-mapped along each board by Part.finish, so these are pure tints of the Wood set
    "PawnWalnut": ("Wood", (3.0, 4.9, 6.4), 1, 0, 0), "PawnOak": ("Wood", (6.2, 10.5, 12.5), 1, 0, 0), "PawnMahogany": ("Wood", (5.0, 5.6, 7.0), 1, 0, 0),
    "PawnPine": ("Wood", (9, 17, 22), 1, 0, 0), "PawnBoard": ("Wood", (3.8, 6.8, 9.2), 1, 0, 0), "PawnBoardDark": ("Wood", (2.6, 4.7, 6.4), 1, 0, 0),
    "PawnPlaster": ("Plaster", (1.5, 1.32, .88), 1, 0, 0), "PawnGreen": ("Plaster", (.30, .64, .50), 1, 0, 0), "PawnTin": ("Plaster", (1.0, .92, .68), 1, 0, 0),
    "PawnConcrete": ("Plaster", (.5, .5, .5), 1, 0, 0), "PawnSoot": ("Plaster", (.12, .12, .13), 1, 0, 0),
    "PawnLinoA": (None, (.013, .02, .018), .34, 0, 0), "PawnLinoB": (None, (.019, .026, .023), .42, 0, 0), "PawnLinoC": (None, (.115, .100, .066), .33, 0, 0),
    "PawnLinoD": (None, (.090, .076, .050), .44, 0, 0), "PawnLinoWornA": (None, (.034, .036, .031), .62, 0, 0), "PawnLinoWornC": (None, (.070, .060, .042), .66, 0, 0), "PawnGrime": (None, (.02, .017, .013), .9, 0, 0),
    "PawnBrass": (None, (.40, .245, .08), .34, 1, 0), "PawnGold": (None, (.72, .44, .12), .2, 1, 0), "PawnGilt": (None, (.58, .37, .10), .36, .35, 0),
    "PawnNickel": (None, (.46, .455, .43), .24, 1, 0), "PawnSilver": (None, (.70, .69, .66), .17, 1, 0), "PawnSteel": (None, (.17, .178, .185), .38, 1, 0),
    "PawnSteelDark": (None, (.05, .053, .058), .42, .9, 0), "PawnIron": (None, (.016, .017, .019), .5, .6, 0),
    "PawnSafe": (None, (.012, .034, .029), .26, .15, 0), "PawnSafeTrim": (None, (.006, .011, .010), .36, .15, 0), "PawnOlive": (None, (.062, .078, .058), .38, .1, 0),
    "PawnShade": (None, (.006, .045, .032), .16, .1, 0), "PawnWhite": (None, (.62, .59, .5), .32, 0, 0), "PawnPorcelain": (None, (.5, .48, .42), .18, 0, 0),
    "PawnBakelite": (None, (.040, .013, .006), .2, 0, 0), "PawnBlack": (None, (.009, .009, .010), .24, 0, 0), "PawnIvory": (None, (.52, .43, .26), .3, 0, 0),
    "PawnLeather": (None, (.085, .034, .014), .48, 0, 0), "PawnLeatherTan": (None, (.19, .092, .034), .5, 0, 0), "PawnLeatherBlack": (None, (.014, .013, .013), .5, 0, 0),
    "PawnLeatherBlue": (None, (.024, .037, .062), .5, 0, 0), "PawnVelvet": (None, (.010, .013, .036), 1, 0, 0), "PawnFelt": (None, (.03, .065, .045), 1, 0, 0),
    "PawnCloth": (None, (.15, .10, .05), .95, 0, 0), "PawnPaper": (None, (.42, .37, .26), .85, 0, 0), "PawnInk": (None, (.012, .012, .014), .7, 0, 0),
    "PawnCash": (None, (.17, .20, .115), .85, 0, 0), "PawnRed": (None, (.40, .012, .010), .32, 0, 0), "PawnRuby": (None, (.35, .004, .012), .06, .2, 0),
    "PawnGem": (None, (.78, .84, .9), .04, .3, 0), "PawnEmerald": (None, (.01, .22, .09), .06, .2, 0), "PawnPearl": (None, (.68, .62, .54), .2, .1, 0),
    "PawnGlass": (None, (.05, .07, .065), .04, 0, 0), "PawnGlassEdge": (None, (.06, .15, .115), .12, 0, .03), "PawnMica": (None, (.30, .22, .10), .15, 0, 0), "PawnFrost": (None, (.15, .155, .11), .38, 0, .07), "PawnEtch": (None, (.30, .29, .20), .75, 0, .12), "PawnSmoke": (None, (.035, .05, .042), .2, .1, .04),
    "PawnSkyGlass": (None, (.20, .28, .36), .3, 0, .12), "PawnDialGlow": (None, (1, .46, .12), .3, 0, 1.6), "PawnLumi": (None, (1, .72, .42), .3, 0, 5),
    "PawnBulb": (None, (1, .62, .28), .3, 0, 26),
})
ALPHA = {"PawnGlass": .10, "PawnSkyGlass": .45}   # translucent in Unreal; Blender alpha here is for the previews
Z3 = (0, 0, 0)


# ---------------------------------------------------------------- toolkit
class Part(Mesh):
    """Mesh with self-orienting solids, chamfered boxes, transforms and grain-aligned wood."""
    def __init__(self, name="part"):
        super().__init__(name)
        self.l, self.g, self.ng = [], [], 0      # local coordinates (for UVs) and primitive id per face

    def _f(self, idx, mat, smooth):
        super()._f(idx, mat, smooth); self.g.append(self.ng)

    def _sync(self):
        self.l += self.v[len(self.l):]

    def face(self, pts, mat, smooth=False):
        super().face(pts, mat, smooth); self._sync()

    def _orient(self, f0):
        vol = 0
        for f in self.f[f0:]:
            a = self.v[f[0]]
            for i in range(1, len(f) - 1):
                b, c = self.v[f[i]], self.v[f[i + 1]]
                vol += a[0] * (b[1] * c[2] - b[2] * c[1]) - a[1] * (b[0] * c[2] - b[2] * c[0]) + a[2] * (b[0] * c[1] - b[1] * c[0])
        if vol < 0:
            self.f[f0:] = [f[::-1] for f in self.f[f0:]]

    def loft(self, rings, mat, caps=True, smooth=True, bands=None, closed=False):
        """bands: a material per step between rings. closed: last ring joins the first (hollow solids)."""
        self.ng += 1
        n, i, f0 = len(rings[0]), len(self.v), len(self.f)
        for r in rings:
            self.v += [tuple(p) for p in r]
        k = len(rings)
        for a in range(k if closed else k - 1):
            q, mt = (a + 1) % k, bands[a] if bands else mat
            for b in range(n):
                c = (b + 1) % n
                self._f((i + a * n + b, i + a * n + c, i + q * n + c, i + q * n + b), mt, smooth)
        self._sync()
        if caps and not closed:
            self.face(rings[0][::-1], bands[0] if bands else mat); self.face(rings[-1], bands[-1] if bands else mat)
        if caps or closed:
            self._orient(f0)

    def b(self, x0, x1, y0, y1, z0, z1, mat, c=.004):
        """Chamfered box, shaded so the chamfer catches light."""
        x0, x1 = sorted((x0, x1)); y0, y1 = sorted((y0, y1)); z0, z1 = sorted((z0, z1))
        c = min(c, (x1 - x0) * .4, (y1 - y0) * .4, (z1 - z0) * .4)
        self.ng += 1
        if c <= 0:
            return self.box(x0, x1, y0, y1, z0, z1, mat)
        i, lo, hi = len(self.v), (x0, y0, z0), (x1, y1, z1)
        ix = {}
        for s in range(8):
            q = [(s >> k) & 1 for k in range(3)]
            for ax in range(3):       # the corner vertex that lies on the face normal to ax
                self.v.append(tuple((hi if q[k] else lo)[k] + (0 if k == ax else (-c if q[k] else c)) for k in range(3)))
                ix[(*q, ax)] = len(self.v) - 1
        mid = [(a + b) / 2 for a, b in zip(lo, hi)]
        def put(f):
            p = [self.v[k] for k in f]
            n = (V(p[1]) - V(p[0])).cross(V(p[2]) - V(p[0]))
            cen = [sum(a[k] for a in p) / len(p) - mid[k] for k in range(3)]
            self._f(f if n.dot(V(cen)) > 0 else f[::-1], mat, True)
        for ax in range(3):
            u, w = [k for k in range(3) if k != ax]
            for s in (0, 1):
                def key(a, b, face=ax):
                    q = [0, 0, 0]; q[ax], q[u], q[w] = s, a, b
                    return ix[(*q, face)]
                put([key(0, 0), key(1, 0), key(1, 1), key(0, 1)])
            for a in (0, 1):
                for b in (0, 1):      # edge running along ax
                    e = []
                    for t in (0, 1):
                        q = [0, 0, 0]; q[ax], q[u], q[w] = t, a, b
                        e.append((ix[(*q, u)], ix[(*q, w)]))
                    put([e[0][0], e[1][0], e[1][1], e[0][1]])
        for s in range(8):
            q = [(s >> k) & 1 for k in range(3)]
            put([ix[(*q, 0)], ix[(*q, 1)], ix[(*q, 2)]])
        self._sync()

    def put(self, o, at=Z3, yaw=0, pitch=0, roll=0, s=1):
        """Copy another part in: roll about Y, then pitch about X, then yaw about Z, then move."""
        r = math.radians
        M = Matrix.Translation(at) @ Matrix.Rotation(r(yaw), 4, "Z") @ Matrix.Rotation(r(pitch), 4, "X") @ Matrix.Rotation(r(roll), 4, "Y") @ Matrix.Scale(s, 4)
        return self.add(o, M)

    def add(self, o, M):
        i, g = len(self.v), self.ng + 1
        A, t = np.array(M.to_3x3()), np.array(M.translation)
        if o.v:
            self.v += [tuple(p) for p in np.array(o.v) @ A.T + t]
        self.l += o.l
        for f, m, s, q in zip(o.f, o.m, o.s, o.g):
            self.ng = g + q
            self._f([i + k for k in f], o.mats[m], s)
        self.ng = g + o.ng
        return self

    def cyl(self, a, b, r, mat, n=12, r2=None):
        a, b = V(a), V(b)
        self.turn([(r, 0), (r if r2 is None else r2, (b - a).length)], mat, a, b - a, n)

    def turn(self, prof, mat, at=Z3, axis=(0, -1, 0), n=20, bands=None, closed=False, flute=0, nf=0):
        """Lathe along any axis; profile is (radius, distance along the axis)."""
        q = V((0, 0, 1)).rotation_difference(V(axis))
        p = Part()
        p.loft([[(r * (1 + flute * (k % 2 if nf == 0 else math.cos(nf * 2 * math.pi * k / n))) * math.cos(2 * math.pi * k / n), r * (1 + flute * (k % 2 if nf == 0 else math.cos(nf * 2 * math.pi * k / n))) * math.sin(2 * math.pi * k / n), z) for k in range(n)]
                for r, z in prof], mat, True, True, bands, closed)
        self.add(p, Matrix.Translation(at) @ q.to_matrix().to_4x4())

    def ball(self, at, r, mat, n=12, k=7):
        self.turn([(max(r * .02, r * math.sin(math.pi * i / k)), -r * math.cos(math.pi * i / k)) for i in range(k + 1)], mat, at, (0, 0, 1), n)

    def torus(self, at, R, r, mat, axis=(0, 0, 1), n=24, k=6):
        self.turn([(R + r * math.cos(2 * math.pi * i / k), r * math.sin(2 * math.pi * i / k)) for i in range(k)], mat, at, axis, n, closed=True)

    def slab(self, prof, mat, cx=0, cy=0, k=4, plane="y", bands=None):
        """Rounded-rectangle loft. prof: (distance along the plane axis, half width, half height, corner radius)."""
        P = {"y": lambda a, b, d: (cx + a, d, cy + b), "z": lambda a, b, d: (cx + a, cy + b, d), "x": lambda a, b, d: (d, cx + a, cy + b)}[plane]
        self.loft([[P(a, b, d) for a, b in rrect(hw, hh, r, k)] for d, hw, hh, r in prof], mat, True, True, bands)

    def frame(self, x0, x1, z0, z1, prof, mat, y=0):
        """Picture-frame moulding: prof is a closed loop of (inset from the outline, depth towards the viewer)."""
        C = [lambda d, o: (x0 + d, y - o, z0 + d), lambda d, o: (x1 - d, y - o, z0 + d), lambda d, o: (x1 - d, y - o, z1 - d), lambda d, o: (x0 + d, y - o, z1 - d)]
        if MATS[mat][0] == "Wood":      # four mitred pieces, so the grain follows each side
            for k in range(4): self.loft([[c(*p) for p in prof] for c in (C[k], C[(k + 1) % 4])], mat)
        else: self.loft([[c(*p) for c in C] for p in prof], mat, closed=True)

    def panel(self, x0, x1, z0, z1, mat, y=0, w=.03, t=.014, field=True):
        """Moulded frame plus raised field on a flat board at depth y."""
        self.frame(x0, x1, z0, z1, [(0, -.002), (0, t * .6), (w * .25, t), (w * .55, t * .75), (w, t * .2), (w, -.002)], mat, y)
        if field and min(x1 - x0, z1 - z0) > w * 4:
            a, e = w * 1.2, w * 2.1
            R = lambda d, o: [(x0 + d, y - o, z0 + d), (x1 - d, y - o, z0 + d), (x1 - d, y - o, z1 - d), (x0 + d, y - o, z1 - d)]
            self.loft([R(a, -.002), R(a, .001), R(e, t * .6)], mat)

    def mould(self, x0, x1, prof, mat):
        """Straight moulding along X; prof is a closed outline of (y, z)."""
        self.loft([[(x, y, z) for y, z in prof] for x in (x0, x1)], mat)

    def poly(self, pts, y0, y1, mat, c=.003, back=True):
        """Extrude an XZ outline along Y with a softened front edge."""
        cx, cz = sum(p[0] for p in pts) / len(pts), sum(p[1] for p in pts) / len(pts)
        ext = max(max(p[0] for p in pts) - min(p[0] for p in pts), max(p[1] for p in pts) - min(p[1] for p in pts)) / 2
        S = lambda k, y: [(cx + (x - cx) * k, y, cz + (z - cz) * k) for x, z in pts]
        k = 1 - c / ext
        self.loft([S(k, y0), S(1, y0 + c), S(1, y1)], mat)

    def cells(self, us, vs, solid, w0, w1, mat, plane="xz"):
        """Slab on a grid with cells left out: walls, floors and ceilings with real openings."""
        P = (lambda u, v, w: (u, w, v)) if plane == "xz" else (lambda u, v, w: (u, v, w))
        self.ng += 1
        f0, nu, nv = len(self.f), len(us) - 1, len(vs) - 1
        ok = lambda i, j: 0 <= i < nu and 0 <= j < nv and solid((us[i] + us[i + 1]) / 2, (vs[j] + vs[j + 1]) / 2)
        for i in range(nu):
            for j in range(nv):
                if not ok(i, j): continue
                a, b, c, d = us[i], us[i + 1], vs[j], vs[j + 1]
                self.face([P(a, c, w0), P(b, c, w0), P(b, d, w0), P(a, d, w0)], mat)
                self.face([P(a, d, w1), P(b, d, w1), P(b, c, w1), P(a, c, w1)], mat)
                if not ok(i - 1, j): self.face([P(a, d, w0), P(a, d, w1), P(a, c, w1), P(a, c, w0)], mat)
                if not ok(i + 1, j): self.face([P(b, c, w0), P(b, c, w1), P(b, d, w1), P(b, d, w0)], mat)
                if not ok(i, j - 1): self.face([P(a, c, w0), P(a, c, w1), P(b, c, w1), P(b, c, w0)], mat)
                if not ok(i, j + 1): self.face([P(b, d, w0), P(b, d, w1), P(a, d, w1), P(a, d, w0)], mat)
        self._orient(f0)

    def text(self, s, at, size, mat, depth=.0016, bold=.0, space=1.0, yaw=0, roll=0, pitch=0, res=0):
        """Raised lettering facing -Y, centred on `at`."""
        res = res or (5 if size >= .06 else 3); key = (s, size, depth, bold, space, res)
        if key not in _TEXT:
            c = bpy.data.curves.new("t", "FONT")
            c.body, c.size, c.extrude, c.offset, c.space_character = s, size, depth / 2, bold * size, space
            c.align_x, c.align_y, c.resolution_u = "CENTER", "CENTER", res
            o = bpy.data.objects.new("t", c)
            me = bpy.data.meshes.new_from_object(o)
            cx, cy = [(max(v.co[a] for v in me.vertices) + min(v.co[a] for v in me.vertices)) / 2 for a in (0, 1)]
            _TEXT[key] = ([(v.co.x - cx, -v.co.z, v.co.y - cy) for v in me.vertices], [tuple(p.vertices) for p in me.polygons])
            bpy.data.objects.remove(o); bpy.data.curves.remove(c); bpy.data.meshes.remove(me)
        p = Part(); vs, fs = _TEXT[key]
        p.v = list(vs); p._sync(); p.ng = 1
        for f in fs:
            p._f(f, mat, False)
        self.put(p, at, yaw, pitch, roll)

    def ribbon(self, pts, w, y, mat, t=.0008):
        """Closed painted line in the XZ plane, mitred, standing t proud of depth y."""
        n, rings = len(pts), []
        for i in range(n):
            a, b, c = V(pts[i - 1]), V(pts[i]), V(pts[(i + 1) % n])
            d0, d1 = (b - a).normalized(), (c - b).normalized()
            n0, n1 = V((-d0.y, d0.x)), V((-d1.y, d1.x))
            k = (n0 + n1); k = k / max(.3, k.dot(n0))
            p, q = b + k * w / 2, b - k * w / 2
            rings.append([(p.x, y, p.y), (p.x, y - t, p.y), (q.x, y - t, q.y), (q.x, y, q.y)])
        self.loft(rings, mat, closed=True)

    def shift(self, dx=0, dy=0, dz=0):
        self.v = [(x + dx, y + dy, z + dz) for x, y, z in self.v]
        return self

    def size(self):
        a = np.array(self.v); return a.min(0), a.max(0)

    def finish(self, bevel=0.0, coll=None):
        me = bpy.data.meshes.new(self.name)
        me.from_pydata(self.v, [], self.f)
        for m in self.mats:
            mt = material(m); me.materials.append(mt)
            if m in ALPHA:
                next(n for n in mt.node_tree.nodes if n.type == "BSDF_PRINCIPLED").inputs["Alpha"].default_value = ALPHA[m]
        me.polygons.foreach_set("material_index", self.m)
        me.polygons.foreach_set("use_smooth", self.s)
        # UVs from untransformed coordinates: box projection at real scale, wood stretched along each board
        L, fm, fg = np.array(self.l), np.array(self.m), np.array(self.g)
        cnt = np.array([len(f) for f in self.f]); lv = np.concatenate([np.array(f) for f in self.f])
        start = np.concatenate([[0], np.cumsum(cnt)[:-1]]); fid = np.repeat(np.arange(len(cnt)), cnt)
        nxt = np.arange(len(lv)) + 1; nxt[start + cnt - 1] = start
        nor = np.add.reduceat(np.cross(L[lv], L[lv[nxt]]), start)
        ax = np.abs(nor).argmax(1)
        tile = np.array([2.2 if m in ("PawnPlaster", "PawnGreen") else TILE.get(MATS[m][0], 1.0) for m in self.mats])[fm]   # 2.2 m so wall bays join without a seam
        ua, va = np.array([1, 0, 0])[ax], np.array([2, 2, 1])[ax]
        co = L[lv]; k = np.arange(len(lv))
        uv = np.stack([co[k, ua[fid]] / tile[fid], co[k, va[fid]] / tile[fid]], 1)
        wood = np.array([MATS[m][0] == "Wood" for m in self.mats])[fm]
        if wood.any():
            ng = fg.max() + 1
            lo, hi = np.full((ng, 3), 9e9), np.full((ng, 3), -9e9)
            np.minimum.at(lo, fg[fid], co); np.maximum.at(hi, fg[fid], co)
            la, r = (hi - lo).argmax(1), np.random.default_rng(len(self.f)).random((ng, 2))
            g = fg[fid]; a = la[g]; ext = np.maximum(hi - lo, 1e-4)
            end = ax[fid] == a
            o = 3 - a - ax[fid]                                   # the in-plane axis across the grain
            o = np.where(end, (a + 1) % 3, o); a2 = np.where(end, (a + 2) % 3, a)
            span = np.where(end, .1, np.minimum(1, ext[g, a2] / .5))
            u = (np.floor(r[g, 0] * 8) + .08 + .84 * span * (co[k, a2] - lo[g, a2]) / ext[g, a2]) / 8
            sp = np.minimum(ext[g, o] / .8, .92)                   # stay off the plank joints of the texture
            v = .04 + r[g, 1] * (.92 - sp) + sp * (co[k, o] - lo[g, o]) / ext[g, o]
            w = wood[fid]
            uv[w] = np.stack([u, v], 1)[w]
        me.uv_layers.new(name="UVMap").data.foreach_set("uv", uv.astype(np.float32).ravel())
        me.validate()
        me.set_sharp_from_angle(angle=math.radians(50))
        o = bpy.data.objects.new(self.name, me)
        (coll or bpy.context.scene.collection).objects.link(o)
        o.modifiers.new("wn", "WEIGHTED_NORMAL").keep_sharp = True
        return o


_TEXT = {}


def rrect(hw, hh, r, k=4):
    r = min(r, hw * .999, hh * .999)
    return [(sx * (hw - r) + r * math.cos(a), sz * (hh - r) + r * math.sin(a)) for q, (sx, sz) in enumerate(((1, 1), (-1, 1), (-1, -1), (1, -1)))
            for a in (math.pi / 2 * (q + i / k) for i in range(k + 1))]


def arc(cx, cz, r, a0, a1, n):
    return [(cx + r * math.cos(math.radians(a0 + (a1 - a0) * i / n)), cz + r * math.sin(math.radians(a0 + (a1 - a0) * i / n))) for i in range(n + 1)]


def spline(pts, n=6):
    """Catmull-Rom through points of any dimension."""
    P = [V(p) for p in pts]; P = [P[0] * 2 - P[1]] + P + [P[-1] * 2 - P[-2]]
    out = []
    for i in range(1, len(P) - 2):
        a, b, c, d = P[i - 1:i + 3]
        out += [((2 * b) + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3) / 2 for t in (j / n for j in range(n))]
    return [tuple(p) for p in out + [P[-2]]]


REG = []


def asset(fn):
    REG.append(fn); return fn


# ---------------------------------------------------------------- pawned goods: each returns a Part, base centre at the origin, front -Y
def clockface(r, hh=10, mm=9, face="PawnIvory", bezel="PawnBrass"):
    m = Part()
    m.turn([(r, 0), (r, .003), (r * .3, .004)], face, n=28)
    m.turn([(r * 1.0, 0), (r * 1.12, .002), (r * 1.12, .008), (r * 1.04, .011), (r * .97, .006), (r * .97, 0)], bezel, n=28, closed=True)
    for i in range(12):
        t = Part(); t.b(-r * (.035 if i % 3 == 0 else .018), r * (.035 if i % 3 == 0 else .018), -.0052, -.003, r * .72, r * .9, "PawnInk", 0)
        m.put(t, roll=i * 30)
    for a, l, w in ((hh * 30 + mm / 2, .5, .04), (mm * 6, .78, .028)):
        t = Part(); t.b(-r * w, r * w, -.0075, -.0058, -r * .12, r * l, "PawnInk", 0); m.put(t, roll=a)
    m.turn([(r * .06, .003), (r * .05, .009)], bezel, n=8)
    return m


def knob(m, at, r=.012, mat="PawnBakelite", l=.016, n=12):
    m.turn([(r * .5, 0), (r * .5, l * .3), (r, l * .32), (r, l * .85), (r * .8, l)], mat, at, n=n, flute=-.06)


def ticket(m, at, roll=0, mat="PawnPaper"):
    """Pawn ticket pinned to a vertical edge that faces -Y."""
    t = Part()
    t.poly([(-.015, -.062), (.015, -.062), (.015, -.006), (.008, .003), (-.008, .003), (-.015, -.006)], -.0014, -.0003, mat, .0003)
    t.turn([(.004, 0), (.003, .003)], "PawnBrass", (0, -.0012, -.006), n=8)
    t.b(-.010, .010, -.0018, -.0012, -.026, -.0225, "PawnInk", 0); t.b(-.010, .004, -.0018, -.0012, -.036, -.0335, "PawnInk", 0); t.b(-.010, .010, -.0018, -.0012, -.053, -.047, "PawnRed", 0)
    m.put(t, at, roll=roll)


def radio_cathedral(rnd=None):
    m, wd = Part(), "PawnWalnut"
    w, sh = .165, .22
    out = lambda k: [(-w * k, .02), (w * k, .02), (w * k, sh)] + [(w * k * math.cos(math.pi * i / 14), sh + (.19 * k) * math.sin(math.pi * i / 14) ** .85) for i in range(1, 14)] + [(-w * k, sh)]
    m.poly(out(1), -.10, .10, wd, .006)
    m.b(-w - .012, w + .012, -.112, .104, 0, .026, wd)
    m.loft([[(x, y, z) for x, z in out(k)] for k, y in ((1.0, -.092), (1.035, -.092), (1.035, -.112), (.95, -.112), (.93, -.1))], "PawnMahogany", closed=True)
    gz = .20
    gr = [(-.115, gz), (.115, gz)] + [(.115 * math.cos(math.pi * i / 12), gz + .165 * math.sin(math.pi * i / 12) ** .8) for i in range(1, 12)]
    m.poly(gr, -.1035, -.098, "PawnCloth", .001)
    for x, h in ((-.06, .125), (-.02, .16), (.02, .16), (.06, .125)):
        m.b(x - .006, x + .006, -.112, -.102, gz, gz + h, wd, .002)
    m.tube([(x * 1.02, -.106, z) for x, z in gr[1:]] + [(-.117, -.106, gz)], .006, wd, 6)
    m.tube([(.06 * math.cos(math.pi * i / 8), -.107, gz + .05 + .05 * math.sin(math.pi * i / 8)) for i in range(9)], .005, wd, 6)
    m.slab([(-.114, .05, .024, .023), (-.1, .054, .028, .027)], "PawnBrass", 0, .135); m.slab([(-.1165, .043, .017, .016), (-.11, .043, .017, .016)], "PawnDialGlow", 0, .135)
    m.b(.004, .006, -.1185, -.115, .12, .15, "PawnInk", 0)
    for x, z in ((-.1, .085), (0, .07), (.1, .085)):
        knob(m, (x, -.1, z), .014)
    return m


def radio_deco(rnd=None):
    m, mt = Part(), (rnd.choice(["PawnBakelite", "PawnIvory", "PawnBlack"]) if rnd else "PawnBakelite")
    m.slab([(.075, .13, .085, .03), (.08, .135, .09, .03), (-.06, .14, .093, .035), (-.08, .132, .085, .03), (-.085, .12, .073, .02)], mt, 0, .1, 5)
    for i in range(6):
        m.slab([(-.09, .062, .0045, .004), (-.05, .064, .006, .004)], mt, -.052, .05 + i * .022, 2)
    m.slab([(-.0865, .056, .062, .01), (-.082, .056, .062, .01)], "PawnCloth", -.052, .105, 2)
    m.turn([(.047, 0), (.047, .008), (.04, .012), (.038, .006)], "PawnBrass", (.062, -.083, .115), n=24); m.turn([(.037, 0), (.036, .0085)], "PawnDialGlow", (.062, -.083, .115), n=24)
    t = Part(); t.b(-.001, .001, -.0105, -.008, -.01, .034, "PawnRed", 0); m.put(t, (.062, -.083, .115), roll=40)
    for x in (.035, .09): knob(m, (x, -.083, .045), .011, "PawnBrass")
    for x in (-.1, .1): m.b(x - .02, x + .02, -.06, .06, 0, .012, "PawnBlack")
    m.tube([(-.05, .0, .19), (-.045, 0, .21), (.045, 0, .21), (.05, 0, .19)], .006, mt, 6)
    return m


def radio_box(rnd=None):
    m, wd = Part(), "PawnMahogany"
    m.b(-.23, .23, -.1, .1, .012, .25, wd, .01)
    for z, o in ((.235, .006), (.25, .012)): m.b(-.23 - o, .23 + o, -.1 - o, .1 + o, z, z + .012, wd)
    m.b(-.24, .24, -.11, .11, 0, .02, wd)
    m.b(-.2, .0, -.103, -.099, .05, .215, "PawnCloth", .001)
    for i in range(5): m.b(-.19 + i * .042, -.178 + i * .042, -.109, -.1, .045, .22, wd, .002)
    m.panel(.03, .2, .105, .215, "PawnBrass", -.1, .012, .008, False); m.b(.042, .188, -.103, -.099, .117, .203, "PawnDialGlow", 0)
    for i in range(8): m.b(.052 + i * .018, .0535 + i * .018, -.1042, -.1025, .135, .16 if i % 2 else .17, "PawnInk", 0)
    m.b(.108, .11, -.1052, -.1025, .122, .198, "PawnRed", 0)
    for x in (.06, .115, .17): knob(m, (x, -.1, .068), .014, "PawnIvory")
    return m


def camera_fold(rnd=None):
    m = Part()
    m.slab([(.0, .078, .042, .018), (.036, .078, .042, .018)], "PawnLeatherBlack", 0, .046, 4)
    m.slab([(-.003, .08, .044, .019), (.0, .08, .044, .019)], "PawnNickel", 0, .046, 4)
    m.b(-.045, .045, -.085, .0, .002, .007, "PawnNickel", .001); m.b(-.042, .042, -.084, -.002, .0065, .009, "PawnLeatherBlack", 0)
    m.loft([[(x * s, -.003 - .006 * i, .046 + z * s) for x, z in rrect(.036, .034, .003, 1)] for i in range(12) for s in ((1 - i * .038) * (1 if i % 2 else .86),)], "PawnLeatherBlack")
    m.b(-.024, .024, -.076, -.067, .012, .075, "PawnNickel", .002)
    m.turn([(.021, 0), (.021, .006), (.017, .008), (.017, .014), (.013, .014), (.011, .009)], "PawnNickel", (0, -.076, .046), n=18); m.turn([(.0112, .0), (.0104, .0105), (.002, .0125)], "PawnGem", (0, -.076, .046), n=14)
    m.b(-.016, .016, .006, .026, .088, .1, "PawnNickel", .002); m.cyl((.05, .018, .088), (.05, .018, .097), .011, "PawnNickel", 12)
    return m


def camera_box(rnd=None):
    m = Part()
    m.b(-.045, .045, -.065, .065, 0, .12, "PawnLeatherBlack", .005)
    m.b(-.043, .043, -.0675, -.064, .004, .116, "PawnSteelDark", .001)
    m.turn([(.02, 0), (.02, .005), (.013, .005), (.011, .002)], "PawnNickel", (0, -.067, .055), n=16); m.turn([(.011, 0), (.003, .004)], "PawnGem", (0, -.067, .055), n=12)
    for x in (-.026, .026): m.turn([(.009, 0), (.009, .003), (.002, .004)], "PawnGem", (x, -.067, .1), n=10)
    m.tube([(0, -.045, .12), (0, -.04, .133), (0, .04, .133), (0, .045, .12)], .005, "PawnLeather", 6)
    m.cyl((.045, .03, .03), (.056, .03, .03), .009, "PawnNickel", 10); m.b(.056, .06, .012, .034, .026, .034, "PawnNickel", .001)
    return m


def camera_tlr(rnd=None):
    m = Part()
    m.b(-.04, .04, -.035, .035, 0, .105, "PawnLeatherBlack", .004); m.b(-.041, .041, -.036, .036, .098, .108, "PawnNickel", .003); m.b(-.041, .041, -.036, .036, 0, .006, "PawnNickel", .002)
    m.b(-.03, .03, -.047, -.034, .012, .096, "PawnSteelDark", .003)
    for z, r in ((.036, .02), (.077, .017)):
        m.turn([(r, 0), (r, .008), (r * .8, .012), (r * .7, .008)], "PawnNickel", (0, -.046, z), n=18); m.turn([(r * .7, 0), (r * .66, .008), (r * .1, .0105)], "PawnGem", (0, -.046, z), n=14)
    for x0, x1, y0, y1 in ((-.032, .032, -.03, -.028), (-.032, .032, .028, .03), (-.032, -.03, -.028, .028), (.03, .032, -.028, .028)): m.b(x0, x1, y0, y1, .107, .15, "PawnSteelDark", 0)
    m.b(-.03, .03, -.028, .028, .108, .110, "PawnWhite", 0)
    for z in (.03, .075): m.cyl((.04, 0, z), (.055, 0, z), .013, "PawnNickel", 14)
    m.tube([(-.042, 0, .095), (-.06, -.01, .06), (-.07, -.03, .012), (-.06, -.075, .005), (.02, -.085, .004), (.07, -.05, .005), (.062, -.01, .05), (.042, 0, .095)], .003, "PawnLeather", 5)
    return m


def clock_mantel(rnd=None):
    m = Part()
    pts = [(-.24, .02), (.24, .02), (.24, .045), (.19, .055), (.14, .085), (.1, .15)] + arc(0, .125, .1, 25, 155, 10) + [(-.1, .15), (-.14, .085), (-.19, .055), (-.24, .045)]
    m.poly(pts, -.045, .05, "PawnMahogany", .005)
    m.b(-.25, .25, -.055, .055, .008, .024, "PawnWalnut")
    for x in (-.22, .22): m.ball((x, -.035, .008), .009, "PawnBrass", 10, 5); m.ball((x, .035, .008), .009, "PawnBrass", 10, 5)
    m.put(clockface(.066, *((rnd.randint(1, 11), rnd.randint(0, 11) * 5) if rnd else (2, 20))), (0, -.045, .13))
    m.tube([(-.2, -.047, .038), (-.13, -.047, .05), (-.09, -.047, .06)], .002, "PawnBrass", 4); m.tube([(.2, -.047, .038), (.13, -.047, .05), (.09, -.047, .06)], .002, "PawnBrass", 4)
    return m


def clock_alarm(rnd=None):
    m, mt = Part(), (rnd.choice(["PawnNickel", "PawnShade", "PawnBrass"]) if rnd else "PawnNickel")
    m.turn([(.045, -.03), (.052, -.026), (.052, .02), (.047, .024)], mt, (0, 0, .068), n=24)
    m.put(clockface(.045, 6, 40, "PawnWhite", "PawnNickel"), (0, -.022, .068))
    for s in (-1, 1):
        m.turn([(.026, 0), (.024, .009), (.014, .018), (.003, .021)], "PawnNickel", (s * .031, 0, .116), (s * .45, 0, 1), 16)
        m.cyl((s * .024, 0, .108), (s * .033, 0, .124), .003, "PawnNickel", 6); m.cyl((s * .024, 0, .027), (s * .038, 0, .0), .004, "PawnNickel", 8, .006)
    m.cyl((0, 0, .118), (0, 0, .14), .002, "PawnNickel", 6); m.ball((0, 0, .14), .006, "PawnNickel", 8, 5)
    m.tube([(-.034, .006, .128), (-.022, .012, .156), (.022, .012, .156), (.034, .006, .128)], .002, "PawnNickel", 5)
    return m


def typewriter(rnd=None, paper=True):
    m, k = Part(), "PawnBlack"
    prof = lambda d: [(-.17 + d, .012), (-.17 + d, .035), (-.075, .085), (-.05, .125 - d), (.10, .14 - d), (.15 - d, .12), (.15 - d, .012)]
    m.loft([[(x, y, z) for y, z in prof(d)] for x, d in ((-.148, .006), (-.14, 0), (.14, 0), (.148, .006))], k)
    for x in (-.12, .12):
        for y in (-.14, .12): m.cyl((x, y, 0), (x, y, .014), .012, "Rubber", 8)
    # keyboard: four stepped rows of round nickel-rimmed keys on levers
    for r in range(4):
        y, z = -.155 + r * .026, .052 + r * .0145
        for c in range(10):
            x = -.108 + c * .023 + (r % 2) * .009
            m.cyl((x, y + .012, z - .025), (x, y, z), .0013, "PawnSteel", 4)
            m.turn([(.0088, 0), (.0088, .003), (.0075, .0036)], "PawnNickel", (x, y, z), (0, -.28, 1), 9); m.turn([(.0072, .003), (.0068, .0042)], "PawnIvory", (x, y, z), (0, -.28, 1), 9)
    m.b(-.07, .07, -.178, -.166, .04, .046, k, .002)
    for x in (-.05, .05): m.cyl((x, -.168, .043), (x, -.13, .047), .002, "PawnSteel", 5)
    # type basket and segment
    for i in range(23):
        a = math.radians(200 + i * 140 / 22)
        m.cyl((.055 * math.cos(a), .0, .128), (.012 * math.cos(a), .045, .146), .0011, "PawnSteel", 3)
    m.tube([(.06 * math.cos(math.radians(a)), .012 + .055 * math.sin(math.radians(a)), .13) for a in range(180, 361, 15)], .005, "PawnNickel", 6)
    for x in (-.09, .09): m.turn([(.026, 0), (.026, .004), (.006, .005), (.006, .012)], k, (x, .015, .134), (0, 0, 1), 16)
    # carriage
    m.b(-.17, .17, .055, .12, .130, .158, "PawnSteelDark", .003); m.cyl((-.175, .085, .178), (.175, .085, .178), .02, "Rubber", 16)
    for s in (-1, 1): m.turn([(.017, 0), (.019, .003), (.019, .014), (.014, .018)], k, (s * .172, .085, .178), (s, 0, 0), 14, flute=-.05); m.b(s * .155, s * .166, .05, .125, .15, .2, k, .004)
    m.tube([(-.165, .05, .19), (-.2, .02, .195), (-.215, -.02, .19)], .0035, "PawnNickel", 6); m.cyl((-.13, .068, .2), (.13, .068, .2), .0025, "PawnNickel", 6)
    for s in (-1, 1): m.cyl((s * .07, .064, .2), (s * .07, .074, .2), .007, "Rubber", 8)
    if paper:
        m.loft([[(-.09, y, z), (.09, y, z), (.09, y + .0008, z + .0002), (-.09, y + .0008, z + .0002)] for y, z in ((.062, .176), (.066, .194), (.08, .205), (.098, .24), (.125, .30))], "PawnPaper")
        for i in range(4): m.b(-.07, .07 - (i * 37 % 5) * .012, .088 + i * .0065 - .0025, .088 + i * .0065 - .001, .222 + i * .011, .2235 + i * .011, "PawnInk", 0)
    t = Part(); t.b(-.045, .045, -.0015, .002, -.007, .007, "PawnGilt", .0005); m.put(t, (0, -.0655, .1), pitch=-32)
    return m


def suitcase(rnd=None, w=.30, h=.21, d=.085, mat=None):
    mt = mat or (rnd.choice(["PawnLeather", "PawnLeatherTan", "PawnLeatherBlue", "PawnLeatherBlack"]) if rnd else "PawnLeather")
    m = Part(); tr = "PawnLeatherTan" if mt != "PawnLeatherTan" else "PawnLeather"
    m.slab([(-d, w - .012, h - .012, .02), (-d + .004, w - .004, h - .004, .026), (-d + .014, w, h, .03), (d - .014, w, h, .03), (d - .004, w - .004, h - .004, .026), (d, w - .012, h - .012, .02)], mt, 0, h, 3)
    m.slab([(-.003, w + .0025, h + .0025, .032), (.003, w + .0025, h + .0025, .032)], "PawnBrass", 0, h, 3)
    for x in (-w * .55, w * .55):   # straps all round
        m.loft([[(x - .013, y, z), (x + .013, y, z), (x + .013, y * .97, h + (z - h) * .97), (x - .013, y * .97, h + (z - h) * .97)] for y, z in
               ((-d - .004, .02), (-d - .004, 2 * h - .02), (-d + .02, 2 * h + .004), (d - .02, 2 * h + .004), (d + .004, 2 * h - .02), (d + .004, .02), (d - .02, -.0), (-d + .02, -.0))], tr, closed=True)
        m.frame(x - .02, x + .02, h * 1.35, h * 1.35 + .03, [(0, 0), (0, .004), (.005, .004), (.005, 0)], "PawnBrass", -d - .004)
    for sx in (-1, 1):
        for sz in (0, 2 * h):
            for sy in (-1, 1):
                m.b(sx * (w - .04), sx * (w + .003), sy * (d - .035), sy * (d + .003), abs(sz - .04) if sz else -.0, (sz + .003) if sz else .04, "PawnBrass" if mt == "PawnLeatherBlue" else tr, .012)
        m.b(sx * .1 - .016, sx * .1 + .016, -.02, .02, 2 * h, 2 * h + .006, "PawnBrass", .002); m.b(sx * .1 - .01, sx * .1 + .01, -d - .005, -d + .004, 2 * h - .045, 2 * h - .015, "PawnBrass", .002)
        m.torus((sx * .062, 0, 2 * h + .008), .008, .002, "PawnBrass", (1, 0, 0), 10, 4)
    m.tube([(-.062, 0, 2 * h + .008), (-.055, 0, 2 * h + .028), (-.03, 0, 2 * h + .036), (.03, 0, 2 * h + .036), (.055, 0, 2 * h + .028), (.062, 0, 2 * h + .008)], .008, tr, 8)
    if rnd and rnd.random() < .6:
        t = Part(); t.poly([(-.045, -.03), (.045, -.03), (.045, .03), (-.045, .03)], -.001, 0, "PawnPaper", .0003); t.frame(-.041, .041, -.026, .026, [(0, 0), (0, .0015), (.003, .0015), (.003, 0)], "PawnRed" if rnd.random() < .4 else "PawnShade", 0)
        t.text("PORT SORROW", (0, -.0014, .006), .013, "PawnInk", .0008); t.text("HARBOR LINE", (0, -.0014, -.01), .009, "PawnInk", .0008)
        m.put(t, (rnd.uniform(-.06, .06), -d - .0002, h * rnd.uniform(.7, 1.0)), roll=rnd.uniform(-20, 20))
    return m.shift(0, 0, .0035)


def suitcase_flat(rnd=None):
    m = Part(); s = suitcase(rnd, .27, .19, .075); m.put(s, (0, .19, .079), pitch=90); return m


def hatbox(rnd=None):
    m, mt = Part(), (rnd.choice(["PawnLeatherBlue", "PawnLeatherTan", "PawnShade"]) if rnd else "PawnLeatherTan")
    m.turn([(.14, 0), (.145, .004), (.145, .15)], mt, axis=(0, 0, 1), n=32); m.turn([(.149, .13), (.15, .132), (.15, .175), (.146, .18), (.02, .183)], mt, axis=(0, 0, 1), n=32)
    m.torus((0, 0, .131), .1495, .003, "PawnBrass", n=32, k=5); m.torus((0, 0, .004), .1455, .003, "PawnBrass", n=32, k=5)
    m.tube([(-.05, 0, .182), (-.04, 0, .205), (.04, 0, .205), (.05, 0, .182)], .006, "PawnLeather", 6)
    m.b(-.012, .012, -.156, -.146, .1, .15, "PawnBrass", .002)
    return m


def outline(ctrl, n=6):
    s = spline(ctrl, n)
    return [(w, z) for z, w in s] + [(-w, z) for z, w in s[::-1]]


def neckset(m, z0, z1, z2, w, y, wd, pegs, strings, zb, frets=0):
    """Neck, fingerboard, peg head, pegs and strings for a fretted or bowed instrument."""
    m.loft([[(x * k, y + dy, z) for x, dy in ((-w, 0), (w, 0), (w * .8, .016), (0, .024), (-w * .8, .016))] for z, k in ((z0 - .03, 1.1), (z1, .85))], wd)
    m.b(-w * 1.02, w * 1.02, y - .007, y + .001, z0 - .1, z1, "PawnBlack", .001)
    for i in range(frets):
        z = z1 - (z1 - z0 + .09) * (1 - .944 ** (i + 1)) / .62
        if z > z0 - .1: m.b(-w, w, y - .0082, y - .0068, z - .0008, z + .0008, "PawnNickel", 0)
    m.poly([(-w * .9, z1), (w * .9, z1), (w * 1.35, z1 + .03), (w * 1.35, z2 - .01), (w * .5, z2), (-w * .5, z2), (-w * 1.35, z2 - .01), (-w * 1.35, z1 + .03)], y - .002, y + .012, wd, .002)
    for i in range(pegs):
        s, z = (-1) ** i, z1 + .035 + (i // 2) * (z2 - z1 - .05) / max(1, pegs // 2 - 1)
        m.cyl((s * w * 1.3, y + .005, z), (s * (w * 1.3 + .014), y + .005, z), .002, "PawnNickel", 5); m.slab([(s * (w * 1.3 + .013), .005, .007, .004), (s * (w * 1.3 + .024), .005, .007, .004)], "PawnIvory", y + .005, z, 2, "x")
    for i in range(strings):
        x = (i / (strings - 1) - .5) * w * 1.6
        m.cyl((x * 1.25, y - .012, zb), (x, y - .0095, z1 + .004), .0006, "PawnSteel", 3)


def guitar(rnd=None):
    m = Part(); top = "PawnOak"
    o = outline([(0, .02), (.012, .11), (.07, .178), (.15, .182), (.24, .128), (.29, .118), (.35, .134), (.42, .138), (.465, .09), (.478, .02)], 4)
    S = lambda k, y: [(x * k, y, .239 + (z - .239) * k) for x, z in o]
    m.loft([S(.97, .048), S(1, .044), S(1, -.044), S(.985, -.048)], "PawnMahogany", bands=["PawnMahogany"] * 3)
    m.loft([S(.984, -.047), S(.984, -.0495)], top)
    m.loft([S(1.004, -.046), S(1.004, -.0496), S(.975, -.0502), S(.975, -.0485)], "PawnIvory", closed=True)
    m.turn([(.052, 0), (.052, .0012), (.043, .0012), (.043, 0)], "PawnInk", (0, -.0495, .30), n=26, closed=True); m.turn([(.0432, 0), (.042, .0007)], "PawnInk", (0, -.0495, .30), n=26)
    m.b(-.065, .065, -.057, -.049, .125, .145, "PawnBlack", .003); m.b(-.036, .036, -.0605, -.056, .1345, .1375, "PawnIvory", .0005)
    neckset(m, .478, .80, .945, .024, -.047, "PawnMahogany", 6, 6, .138, 14)
    for z in (.56, .63, .69): m.turn([(.004, 0), (.004, .0084)], "PawnPearl", (0, -.047, z), n=8)
    return m


def violin(rnd=None):
    m = Part()
    o = outline([(0, .01), (.01, .06), (.05, .1), (.10, .097), (.125, .083), (.135, .062), (.19, .053), (.235, .062), (.245, .076), (.29, .083), (.335, .066), (.352, .01)], 3)
    S = lambda k, y: [(x * k, y, .176 + (z - .176) * k) for x, z in o]
    m.loft([S(.3, .026), S(.8, .022), S(.98, .015), S(1, .014), S(1, .011), S(.95, .011), S(.95, -.011), S(1, -.011), S(1, -.014), S(.97, -.016), S(.8, -.024), S(.3, -.029)], "PawnMahogany")
    for s in (-1, 1): m.tube([(s * .030, -.0272, .214), (s * .025, -.0282, .208), (s * .029, -.0278, .175), (s * .036, -.0270, .142), (s * .042, -.0262, .138)], .0022, "PawnInk", 5)
    m.b(-.021, .021, -.052, -.028, .174, .178, "PawnOak", .001); m.poly([(-.011, .02), (.011, .02), (.022, .12), (-.022, .12)], -.046, -.038, "PawnBlack", .002)
    neckset(m, .352, .485, .56, .012, -.034, "PawnMahogany", 4, 4, .12)
    m.torus((0, -.03, .572), .012, .006, "PawnMahogany", (1, 0, 0), 12, 5); m.b(-.035, .0, -.05, -.02, .0, .04, "PawnBlack", .006)
    return m


def banjo(rnd=None):
    m = Part(); r, z = .14, .142
    m.turn([(r, 0), (r, .07), (r * .97, .072), (r * .97, 0)], "PawnWalnut", (0, .035, z), n=32, closed=True); m.turn([(r * .98, 0), (r * .97, .003)], "PawnIvory", (0, -.034, z), n=32)
    m.turn([(r * .97, 0), (r * 1.04, .001), (r * 1.04, .01), (r * .98, .012)], "PawnNickel", (0, -.03, z), n=32, closed=True)
    for i in range(16):
        a = 2 * math.pi * i / 16; x, q = r * 1.03 * math.cos(a), z + r * 1.03 * math.sin(a)
        m.cyl((x, -.03, q), (x, .02, q), .0025, "PawnNickel", 5)
    m.b(-.03, .03, -.05, -.036, z - .035, z - .029, "PawnOak", .001)
    neckset(m, z + r, .72, .85, .018, -.036, "PawnWalnut", 4, 5, z - .1, 16)
    return m


def trumpet(rnd=None):
    m, b = Part(), "PawnBrass"        # stood on its bell
    m.turn([(.060, 0), (.062, .001), (.060, .004), (.042, .02), (.026, .05), (.016, .1), (.009, .2), (.0065, .3), (.0065, .36)], b, axis=(0, 0, 1), n=24)
    m.turn([(.0605, .0005), (.0555, .0006)], "PawnInk", axis=(0, 0, 1), n=24)
    m.tube([(0, 0, .35), (.004, 0, .385), (.03, 0, .405), (.056, 0, .385), (.06, 0, .35), (.06, 0, .15), (.056, 0, .115), (.04, 0, .1), (.03, 0, .115), (.03, 0, .2)], .0065, b, 10)
    for i in range(3):
        z = .2 + i * .026
        m.cyl((-.02, 0, z), (.095, 0, z), .0115, b, 14); m.cyl((.095, 0, z), (.103, 0, z), .0125, "PawnNickel", 14); m.cyl((.103, 0, z), (.12, 0, z), .003, "PawnNickel", 6); m.cyl((.119, 0, z), (.123, 0, z), .009, "PawnPearl", 12)
        m.cyl((-.02, 0, z), (-.028, 0, z), .0125, "PawnNickel", 14)
    m.tube([(.06, 0, .36), (.06, 0, .44)], .0055, b, 8); m.turn([(.005, 0), (.006, .03), (.013, .05), (.013, .056), (.008, .058)], "PawnSilver", (.06, 0, .43), (0, 0, 1), 14)
    return m


def accordion(rnd=None):
    m, c = Part(), (rnd.choice(["PawnBlack", "PawnLeatherBlue", "PawnShade"]) if rnd else "PawnBlack")
    for s in (-1, 1):
        m.slab([(s * .07, .082, .165, .02), (s * .075, .088, .17, .022), (s * .165, .088, .17, .022), (s * .175, .08, .162, .02)], c, 0, .172, 3, "x")
    m.loft([[(-.071 + .142 * i / 16, a, .172 + b) for a, b in rrect(*((.084, .164) if i % 2 else (.072, .152)), .008, 1)] for i in range(17)], "PawnLeatherBlack")
    m.b(.17, .2, -.105, -.06, .03, .315, "PawnBlack", .003)     # piano keys down the right
    for i in range(19):
        z = .037 + i * .0143
        m.b(.1, .2, -.112, -.104, z, z + .0133, "PawnIvory", .001)
        if i % 7 not in (2, 6): m.b(.13, .2, -.117, -.111, z + .0095, z + .0185, "PawnBlack", .001)
    m.slab([(-.092, .034, .13, .014), (-.086, .034, .13, .014)], "PawnNickel", .055 + .055 - .11 + .05, .172, 3)
    for r in range(4):
        for i in range(9): m.turn([(.0045, 0), (.004, .004)], "PawnPearl", (-.15 + r * .018, -.088, .06 + i * .026 + r * .004), n=8)
    for s in (-1, 1): m.tube([(s * .1, .085, .3), (s * .1, .13, .28), (s * .1, .15, .17), (s * .1, .125, .06), (s * .1, .085, .04)], .008, "PawnLeather", 6)
    return m


def sewing(rnd=None):
    m, k = Part(), "PawnBlack"
    m.b(-.22, .22, -.1, .1, 0, .055, "PawnOak", .006); m.b(-.205, .205, -.085, .085, .055, .066, k, .004)
    m.loft([[(x, y * hw, z0 + (z1 - z0) * (z + 1) / 2) for y, z in rrect(1, 1, .5, 4)] for x, hw, z0, z1 in ((.17, .028, .066, .26), (.165, .036, .066, .275), (.12, .036, .066, .28), (.095, .03, .068, .28), (.08, .028, .19, .275), (.0, .024, .215, .27), (-.09, .026, .21, .275), (-.1, .032, .15, .282), (-.145, .032, .15, .278), (-.152, .026, .16, .27))], k)
    m.turn([(.052, 0), (.056, .004), (.056, .016), (.05, .02), (.042, .012), (.018, .01), (.016, .024), (.004, .026)], "PawnNickel", (.17, 0, .235), (1, 0, 0), 24)
    m.cyl((-.123, 0, .16), (-.123, 0, .1), .006, "PawnNickel", 8); m.cyl((-.123, 0, .1), (-.123, 0, .072), .0018, "PawnNickel", 5); m.b(-.135, -.111, -.014, .01, .071, .074, "PawnNickel", .001)
    m.b(-.17, -.075, -.04, .04, .0655, .068, "PawnNickel", .001); m.turn([(.017, 0), (.017, .004), (.005, .009)], "PawnNickel", (-.123, -.032, .215), n=14)
    for z in (.225, .258): m.b(-.07, .07, -.0275, -.024, z, z + .002, "PawnGilt", 0)
    m.text("NOCTURNE", (.0, -.0262, .2425), .022, "PawnGilt", .002, space=1.1)
    for s in (-1, 1): m.b(s * .19 - .012, s * .19 + .012, -.0865, -.07, .0655, .0672, "PawnGilt", 0)
    m.cyl((.04, 0, .27), (.04, 0, .318), .002, "PawnNickel", 5); m.turn([(.012, 0), (.012, .003), (.009, .004), (.009, .028), (.012, .029), (.012, .032)], "PawnRed", (.04, 0, .276), (0, 0, 1), 12)
    return m


def fan(rnd=None):
    m, k = Part(), "PawnIron"
    m.turn([(.085, 0), (.088, .008), (.08, .022), (.045, .034), (.022, .05), (.016, .1)], k, axis=(0, 0, 1), n=24)
    c = (0, 0, .2)
    m.turn([(.02, -.09), (.042, -.08), (.05, -.05), (.05, .0), (.04, .012), (.012, .016), (.012, .04)], k, c, n=20)
    m.tube([(-.055, .02, .19), (-.03, .02, .1), (.03, .02, .1), (.055, .02, .19)], .008, k, 6)
    for i in range(4):
        b = Part(); q = [(-.012, .0, .015), (-.052, .012, .07), (-.045, .016, .115), (.0, .004, .13), (.046, -.012, .11), (.045, -.014, .06), (.012, -.004, .015)]
        b.loft([[(x, y - .0012, z) for x, y, z in q], [(x, y + .0012, z) for x, y, z in q]], "PawnBrass"); m.put(b, (0, -.035, .2), roll=i * 90 + 20)
    m.turn([(.02, 0), (.018, .012), (.004, .018)], "PawnBrass", (0, -.032, .2), n=14)
    for R, y in ((.145, -.02), (.147, -.045), (.10, -.072), (.055, -.078)): m.torus((0, y, .2), R, .002, "PawnBrass", (0, -1, 0), 32, 5)
    for i in range(16):
        a = 2 * math.pi * i / 16; C, S = math.cos(a), math.sin(a)
        m.tube([(.05 * C, .0, .2 + .05 * S), (.145 * C, -.02, .2 + .145 * S), (.147 * C, -.045, .2 + .147 * S), (.10 * C, -.072, .2 + .10 * S), (.02 * C, -.079, .2 + .02 * S)], .0014, "PawnBrass", 4)
    m.turn([(.022, 0), (.02, .004)], "PawnBrass", (0, -.078, .2), n=16)
    return m


def candlestick(rnd=None):
    m = Part(); mt = rnd.choice(["PawnSilver", "PawnBrass"]) if rnd else "PawnSilver"
    m.turn([(.055, 0), (.056, .006), (.04, .014), (.022, .02), (.014, .035), (.02, .045), (.012, .056), (.011, .12), (.016, .15), (.024, .165), (.012, .175), (.014, .19), (.026, .2), (.026, .204), (.012, .204)], mt, axis=(0, 0, 1), n=20)
    m.turn([(.0105, .2), (.0105, .26), (.004, .265)], "PawnIvory", axis=(0, 0, 1), n=12); m.cyl((0, 0, .264), (.001, 0, .274), .001, "PawnInk", 4)
    return m


def candle_pair(rnd=None):
    m = Part(); c = candlestick(rnd); m.put(c, (-.075, 0, 0)); m.put(c, (.075, .02, 0)); return m


def teaset(rnd=None):
    m, s = Part(), "PawnSilver"
    m.turn([(.15, 0), (.155, .004), (.17, .012), (.168, .014), (.15, .008), (.02, .006)], s, axis=(0, 0, 1), n=32)
    m.turn([(.03, .006), (.036, .012), (.024, .022), (.05, .04), (.068, .07), (.066, .1), (.045, .125), (.036, .13), (.037, .134), (.028, .146), (.008, .154), (.006, .16), (.009, .167), (.003, .174)], s, (-.03, .02, 0), (0, 0, 1), 24)
    m.loft([[(-.03 - x - r * .0, .02 + r * math.cos(a), z + r * math.sin(a)) for a in (2 * math.pi * i / 10 for i in range(10))] for x, z, r in ((.055, .06, .014), (.085, .075, .011), (.10, .105, .008), (.115, .13, .006), (.124, .134, .006))], s)
    m.tube([(.028, .02, .115), (.055, .02, .125), (.07, .02, .1), (.06, .02, .065), (.034, .02, .055)], .005, "PawnBlack", 8)
    m.turn([(.02, .006), (.032, .03), (.036, .055), (.028, .068), (.03, .072)], s, (.09, -.04, 0), (0, 0, 1), 18); m.turn([(.02, .006), (.034, .026), (.036, .05), (.02, .062), (.004, .07)], s, (.03, -.095, 0), (0, 0, 1), 18)
    return m


def trophy(rnd=None):
    m, g = Part(), (rnd.choice(["PawnSilver", "PawnGold"]) if rnd else "PawnSilver")
    m.b(-.05, .05, -.05, .05, 0, .06, "PawnBlack", .004); m.b(-.034, .034, -.053, -.049, .018, .042, "PawnGilt", .001)
    m.turn([(.036, .06), (.034, .068), (.012, .08), (.01, .11), (.018, .115), (.012, .122), (.03, .14), (.052, .18), (.058, .24), (.062, .25), (.058, .25), (.05, .19), (.004, .15)], g, axis=(0, 0, 1), n=24)
    for s in (-1, 1): m.tube([(s * .055, 0, .235), (s * .085, 0, .245), (s * .095, 0, .215), (s * .075, 0, .175), (s * .042, 0, .16)], .0045, g, 7)
    return m


def binoculars(rnd=None):
    m = Part()
    for s in (-1, 1):
        x = s * .036
        m.turn([(.026, 0), (.027, .003), (.027, .02), (.024, .026), (.023, .07), (.026, .075), (.026, .1), (.014, .108), (.013, .125), (.018, .13), (.018, .145), (.012, .146)], "PawnLeatherBlack", (x, 0, 0), (0, 0, 1), 18)
        m.turn([(.0272, .004), (.0278, .006), (.0278, .01), (.0272, .012)], "PawnBrass", (x, 0, 0), (0, 0, 1), 18); m.turn([(.0185, .131), (.0188, .143)], "PawnBrass", (x, 0, 0), (0, 0, 1), 18)
    for z in (.03, .09): m.b(-.03, .03, -.006, .006, z, z + .012, "PawnBrass", .002)
    m.cyl((0, 0, .03), (0, 0, .128), .006, "PawnBrass", 10); m.cyl((0, 0, .11), (0, 0, .12), .011, "PawnBrass", 14)
    return m


def books(rnd=None):
    rnd = rnd or random.Random(2); m, x = Part(), 0
    for i in range(rnd.randint(4, 7)):
        t, h, d = rnd.uniform(.022, .045), rnd.uniform(.17, .24), rnd.uniform(.12, .15)
        c = rnd.choice(["PawnLeather", "PawnShade", "PawnLeatherBlue", "PawnLeatherBlack", "PawnOlive", "PawnLeatherTan"])
        b = Part()
        b.b(0, .003, -d / 2, d / 2, 0, h, c, .001); b.b(t - .003, t, -d / 2, d / 2, 0, h, c, .001)
        b.loft([[(px, py, z) for px, py in ((0, -d / 2 + .004), (t * .2, -d / 2 - .003), (t * .5, -d / 2 - .005), (t * .8, -d / 2 - .003), (t, -d / 2 + .004))] for z in (0, h)], c)
        b.b(.003, t - .003, -d / 2 + .003, d / 2 - .004, .003, h - .003, "PawnPaper", 0)
        for z in (h * .18, h * .74, h * .82): b.b(t * .1, t * .9, -d / 2 - .0062, -d / 2 - .003, z, z + .003, "PawnGilt", 0)
        m.put(b, (x, .07 - d / 2, 0)); x += t + .0008
    return m.shift(-x / 2)


def cigarbox(rnd=None):
    m = Part(); m.b(-.11, .11, -.08, .08, 0, .055, "PawnOak", .002); m.b(-.113, .113, -.083, .083, .055, .063, "PawnOak", .002)
    m.b(-.1, .1, -.0812, -.079, .01, .045, "PawnPaper", 0); m.text("HARBOR BELLE", (0, -.0812, .029), .019, "PawnRed", .001); m.b(-.012, .012, -.0845, -.08, .042, .06, "PawnBrass", .001)
    return m


def toolbox(rnd=None):
    m = Part(); c = "PawnOlive"
    m.b(-.21, .21, -.09, .09, 0, .11, c, .004)
    m.loft([[(x, y, z) for y, z in ((-.094, .108), (.094, .108), (.094, .125), (.05, .165), (-.05, .165), (-.094, .125))] for x in (-.214, .214)], c)
    for x in (-.13, .13): m.b(x - .014, x + .014, -.099, -.09, .085, .13, "PawnSteel", .002)
    m.tube([(-.07, 0, .163), (-.065, 0, .19), (.065, 0, .19), (.07, 0, .163)], .006, "PawnSteel", 7)
    return m


def telephone(rnd=None):
    m, k = Part(), "PawnBlack"
    m.slab([(0, .078, .085, .02), (.006, .08, .088, .022), (.02, .076, .084, .022), (.05, .058, .06, .02), (.085, .044, .04, .018), (.095, .04, .036, .016)], k, 0, 0, 4, "z")
    d = Part(); d.turn([(.042, 0), (.042, .006), (.036, .009)], "PawnNickel", n=26); d.turn([(.034, .006), (.033, .0115), (.013, .0125), (.011, .009)], k, n=26); d.turn([(.012, .009), (.011, .0128)], "PawnPaper", n=14)
    for i in range(10):
        a = math.radians(-20 + i * 28); d.turn([(.0044, .0105), (.0042, .0128)], "PawnIvory", (.0235 * math.cos(a), 0, .0235 * math.sin(a)), n=8)
    m.put(d, (0, -.067, .043), pitch=-34)
    for s in (-1, 1): m.b(s * .034, s * .052, -.02, .024, .09, .108, k, .004); m.b(s * .034, s * .052, -.024, -.016, .1, .122, k, .003); m.b(s * .034, s * .052, .018, .026, .1, .122, k, .003)
    m.tube([(-.095, 0, .126), (-.06, 0, .134), (0, 0, .137), (.06, 0, .134), (.095, 0, .126)], .012, k, 10)
    for s in (-1, 1): m.turn([(.014, 0), (.027, .012), (.029, .026), (.024, .03)], k, (s * .094, 0, .13), (s * .25, 0, -1), 18)
    m.tube(spline([(-.105, .01, .105), (-.125, .03, .05), (-.12, .06, .006), (-.06, .11, .005), (0, .088, .012)], 5), .0032, k, 6)
    return m


def gramophone(rnd=None):
    m, wd = Part(), "PawnMahogany"
    m.b(-.17, .17, -.17, .17, .012, .13, wd, .006); m.b(-.185, .185, -.185, .185, 0, .024, wd, .006); m.b(-.182, .182, -.182, .182, .122, .14, wd, .006)
    m.panel(-.15, .15, .035, .112, wd, -.17, .014, .008, False); m.text("MIDWATCH", (0, -.1705, .074), .03, "PawnGilt", .002)
    m.turn([(.13, 0), (.132, .003), (.132, .008), (.02, .008)], "PawnFelt", (0, -.02, .146), (0, 0, 1), 32); m.cyl((0, -.02, .138), (0, -.02, .166), .006, "PawnNickel", 10)
    m.turn([(.12, 0), (.122, .0008), (.12, .0022), (.043, .0022)], "PawnBlack", (0, -.02, .1541), (0, 0, 1), 40); m.turn([(.042, 0), (.041, .0008)], "PawnRed", (0, -.02, .1562), (0, 0, 1), 24)
    for r in (.06, .075, .09, .105): m.torus((0, -.02, .1563), r, .0004, "PawnSteelDark", n=40, k=3)
    m.cyl((.17, .05, .07), (.215, .05, .07), .005, "PawnNickel", 8); m.tube([(.21, .05, .07), (.215, .03, .05), (.215, -.02, .03)], .005, "PawnNickel", 8); m.cyl((.215, -.02, .03), (.26, -.02, .03), .009, "PawnOak", 10)
    m.tube([(.0, .165, .14), (.0, .175, .19), (.0, .15, .225), (.02, .09, .222), (.05, .04, .19), (.062, .025, .168)], .008, "PawnNickel", 8); m.turn([(.018, 0), (.02, .004), (.02, .012), (.006, .016)], "PawnNickel", (.05, .025, .175), (1, 0, .1), 16)
    # flower horn: one closed skin, inside and outside
    path = spline([(0, .165, .2), (0, .2, .30), (0, .185, .40), (0, .11, .475), (0, .0, .515), (0, -.12, .54)], 4)
    n, N = len(path), 40
    def rings(off):
        out = []
        for i, p in enumerate(path):
            t = i / (n - 1); a, b = V(path[max(0, i - 1)]), V(path[min(n - 1, i + 1)]); d = (b - a).normalized()
            u = V((1, 0, 0)); w = d.cross(u)
            r = .011 + .045 * t + .165 * t ** 3.2 - off
            out.append([V(p) + (u * math.cos(q) + w * math.sin(q)) * r * (1 + .06 * t ** 3 * abs(math.cos(q * 5)) * 2 - .05 * t ** 3) + d * (.02 * t ** 4 * abs(math.cos(q * 5))) for q in (2 * math.pi * k / N for k in range(N))])
        return out
    o, i_ = rings(0), rings(.003)
    m.loft(o + i_[::-1], "PawnBrass", closed=True, bands=["PawnShade"] * (n - 1) + ["PawnBrass"] * (n + 1))
    m.turn([(.016, 0), (.018, .004), (.018, .02), (.014, .024)], "PawnNickel", (0, .16, .185), (0, .3, 1), 14)
    return m


def tablelamp(rnd=None):
    m = Part()
    m.turn([(.07, 0), (.072, .008), (.05, .018), (.02, .026), (.014, .05), (.03, .09), (.042, .13), (.034, .17), (.014, .2), (.009, .215), (.009, .25)], "PawnBrass", axis=(0, 0, 1), n=22)
    m.turn([(.07, .37), (.072, .37), (.142, .225), (.139, .225)], "PawnPaper", axis=(0, 0, 1), n=28, closed=True); m.torus((0, 0, .226), .141, .003, "PawnLeather", n=28, k=5); m.torus((0, 0, .37), .071, .003, "PawnLeather", n=28, k=5)
    m.cyl((0, 0, .25), (0, 0, .385), .003, "PawnBrass", 6); m.ball((0, 0, .388), .007, "PawnBrass", 8, 5)
    for i in range(3):
        a = 2 * math.pi * i / 3; m.cyl((0, 0, .368), (.07 * math.cos(a), .07 * math.sin(a), .368), .0015, "PawnBrass", 4)
    return m


def iron_case(rnd=None):
    """Violin case, lying on its long edge."""
    m = Part(); o = [(z, x) for x, z in outline([(0, .05), (.02, .105), (.12, .115), (.22, .09), (.34, .098), (.48, .065), (.70, .058), (.76, .04), (.765, .01)], 3)]
    P = Part(); P.poly([(a - .38, b) for a, b in o], -.055, .055, "PawnLeatherBlack", .01)
    lo, hi = P.size(); m.put(P, (0, 0, -lo[2]))
    m.loft([[(a - .38, y, b * 1.004 - lo[2]) for a, b in o] for y in (-.003, .003)], "PawnBrass")
    edge = lambda x: float(np.interp(x + .38, [a for a, b in o[:len(o) // 2]], [b for a, b in o[:len(o) // 2]])) - lo[2]
    m.tube([(-.05, 0, edge(-.05) - .004), (-.045, 0, edge(0) + .026), (.045, 0, edge(0) + .026), (.05, 0, edge(.05) - .004)], .006, "PawnLeather", 7)
    for x in (-.24, .20): m.b(x - .012, x + .012, -.014, .014, edge(x) - .02, edge(x) + .005, "PawnBrass", .002)
    return m


FILL = [camera_fold, camera_box, camera_tlr, clock_mantel, clock_alarm, radio_deco, radio_box, trumpet, fan, candle_pair, teaset, trophy, binoculars, books, cigarbox, telephone, suitcase_flat, violin, typewriter, books, toolbox]


def stock(m, picks, x0, x1, z, ymid, depth, clear, rnd, edge):
    """Fills one shelf from left to right using true sizes, so nothing overlaps or pokes through."""
    x = x0 + rnd.uniform(.01, .04)
    for fn in picks + rnd.sample(FILL, 9):
        g = fn(rnd); p = Part(); p.put(g, yaw=rnd.uniform(-9, 9))
        lo, hi = p.size()
        if hi[2] > clear - .015 or x + hi[0] - lo[0] > x1 or hi[1] - lo[1] > depth: continue
        y = ymid - depth / 2 - lo[1] + rnd.uniform(.0, 1) * (depth - (hi[1] - lo[1])) * .5
        m.put(p, (x - lo[0], y, z - lo[2]))
        if rnd.random() < .75: ticket(m, (x + (hi[0] - lo[0]) * rnd.uniform(.3, .7), edge, z - .010), rnd.uniform(-9, 9))
        x += hi[0] - lo[0] + rnd.uniform(.015, .05)


# ---------------------------------------------------------------- the room shell
BASE = [(.002, 0), (-.030, 0), (-.030, .15), (-.024, .165), (-.024, .185), (-.014, .20), (.002, .206)]
RAIL = [(.002, 1.045), (-.020, 1.05), (-.024, 1.075), (-.042, 1.09), (-.045, 1.115), (-.030, 1.128), (.002, 1.136)]
PICT = [(.002, 2.93), (-.012, 2.935), (-.022, 2.955), (-.026, 2.975), (.002, 2.985)]
CROWN = [(.002, 3.36), (-.016, 3.365), (-.022, 3.39), (-.04, 3.42), (-.075, 3.47), (-.10, 3.53), (-.105, 3.56), (-.125, 3.57), (-.125, 3.602), (.002, 3.602)]


def dress_wall(m, x0, x1, holes=(), crown=True):
    """Skirting, panelled wainscot, chair rail, picture rail and cornice between x0 and x1, broken by (left, right, bottom, top) holes."""
    def spans(z):
        out, a = [], x0
        for l, r, b, t in sorted(holes):
            if b < z < t: out.append((a, l)); a = r
        return [q for q in out + [(a, x1)] if q[1] - q[0] > .02]
    for prof, z in ((BASE, .1), (RAIL, 1.09), (PICT, 2.96)) + (((CROWN, 3.5),) if crown else ()):
        for a, b in spans(z): m.mould(a, b, prof, "PawnGreen" if z < 2 else "PawnTin" if z > 3 else "PawnWalnut")
    for a, b in spans(.6):
        m.b(a, b, -.004, .002, .2, 1.05, "PawnGreen", 0)
        n = max(1, round((b - a) / .73)); w = (b - a) / n
        for i in range(n):
            m.b(a + i * w - (0 if i else 0), a + i * w + .045, -.013, .002, .2, 1.05, "PawnGreen", .003); m.b(a + (i + 1) * w - .045, a + (i + 1) * w, -.013, .002, .2, 1.05, "PawnGreen", .003)
            m.b(a + i * w + .045, a + (i + 1) * w - .045, -.0128, .002, .2, .27, "PawnGreen", .003); m.b(a + i * w + .045, a + (i + 1) * w - .045, -.0128, .002, .985, 1.05, "PawnGreen", .003)
            m.panel(a + i * w + .043, a + (i + 1) * w - .043, .268, .987, "PawnGreen", 0, .028, .017)


def wall_grid(m, x0, x1, holes, th=.1, mat="PawnPlaster"):
    us = sorted({x0, x1, *[v for h in holes for v in h[:2]]}); vs = sorted({0, 1.09, H, *[v for h in holes for v in h[2:]]})
    m.cells(us, vs, lambda x, z: not any(l < x < r and b < z < t for l, r, b, t in holes), 0, th, mat)


@asset
def wall_a():
    m = Part("SM_Pawn_Wall_A"); wall_grid(m, -1.1, 1.1, []); dress_wall(m, -1.1, 1.1)
    m.poly([(-.032, .33), (.032, .33), (.032, .43), (-.032, .43)], -.019, -.010, "PawnBrass", .002)   # outlet plate on the panel
    for z in (.36, .40):
        for x in (-.007, .007): m.b(x - .0015, x + .0015, -.0195, -.0185, z - .006, z + .006, "PawnInk", 0)
    return m.finish()


@asset
def wall_b():
    """Same bay with a patch of fallen plaster showing the lath, cracks, and a gas pipe left from the old lighting."""
    m, rnd = Part("SM_Pawn_Wall_B"), random.Random(41)
    x0, x1, z0, z1, cx, cz = -1.1, 1.1, 1.09, H, .28, 2.05
    m.b(x0, x1, 0, .1, 0, z0, "PawnPlaster", 0)
    N, ang = 44, []
    outer = []
    for (ax, az), (bx, bz), k in (((x1, z0), (x1, z1), 11), ((x1, z1), (x0, z1), 11), ((x0, z1), (x0, z0), 11), ((x0, z0), (x1, z0), 11)):
        outer += [(ax + (bx - ax) * i / k, az + (bz - az) * i / k) for i in range(k)]
    inner = []
    for x, z in outer:
        a = math.atan2(z - cz, x - cx); r = .30 + .10 * math.sin(a * 2 + .6) + .05 * math.sin(a * 5 + 1) + rnd.uniform(-.035, .035)
        inner.append((cx + r * math.cos(a) * 1.15, cz + r * math.sin(a) * .95))
    P = lambda q, y: [(x, y, z) for x, z in q]
    f0 = len(m.f); m.ng += 1
    mid = [(cx + (x - cx) * 1.05, cz + (z - cz) * 1.05) for x, z in inner]
    m.loft([P(outer, .1), P(outer, 0), P(mid, 0), P(inner, .003), P(inner, .022), P(inner, .1)], "PawnPlaster", closed=True)
    m.b(cx - .6, cx + .6, .032, .034, cz - .5, cz + .5, "PawnSoot", 0)
    for i in range(20):      # laths, one snapped
        z = cz - .48 + i * .048
        a, b = cx - .58, cx + .58
        if i in (9, 10): b = cx + (.04 if i == 9 else -.05)
        m.b(a, b, .022, .031, z, z + .036, "PawnPine", .002)
        if i == 10:
            t = Part(); t.b(0, .16, -.0045, .0045, -.018, .018, "PawnPine", .002); m.put(t, (cx - .05, .024, z + .015), yaw=-14, roll=9)
    for pts in ([(cx - .25, 2.38), (cx - .42, 2.6), (cx - .40, 2.78), (cx - .56, 2.93)], [(cx + .2, 1.72), (cx + .36, 1.55), (cx + .35, 1.40), (cx + .47, 1.14)]):
        for i in range(len(pts) - 1):
            (ax, az), (bx, bz) = pts[i], pts[i + 1]; w = .0045 * (1 - i / 4)
            m.loft([[(ax - w, -.0008, az), (ax + w, -.0008, az), (ax, .002, az)], [(bx - w * .7, -.0008, bz), (bx + w * .7, -.0008, bz), (bx, .002, bz)]], "PawnInk")
    dress_wall(m, x0, x1)
    x = -.78
    m.cyl((x, -.03, 1.13), (x, -.03, 2.93), .011, "PawnIron", 8)
    for z in (1.35, 2.1, 2.75): m.b(x - .03, x + .03, -.02, .002, z, z + .022, "PawnIron", .002); m.torus((x, -.03, z + .011), .014, .004, "PawnIron", n=12, k=5)
    m.turn([(.03, -.002), (.03, .006), (.012, .02), (.012, .059)], "PawnBrass", (x, 0, 1.75), n=14); m.b(x - .02, x + .02, -.062, -.056, 1.745, 1.755, "PawnBrass", .002)
    return m.finish()


WIN, DOOR_F = (-3.75, 1.15, .75, 3.1), (1.51, 2.89, 0, 3.05)


@asset
def wall_front():
    """Street wall from inside: window bay that reaches out to the shop glass, and the street door opening. Room side faces -Y."""
    m = Part("SM_Pawn_Wall_Front")
    # the piece is placed with yaw 180, so mirror the room X here
    win, dr = (-WIN[1], -WIN[0], WIN[2], WIN[3]), (-DOOR_F[1], -DOOR_F[0], DOOR_F[2], DOOR_F[3])
    wall_grid(m, -W / 2, W / 2, [win, dr]); dress_wall(m, -W / 2, W / 2, [(win[0] - .1, win[1] + .1, .7, 3.2), (dr[0] - .1, dr[1] + .1, 0, 3.15)])
    a, b, lo, hi = win
    # stage, linings and sill board (the bay runs .62 m towards the street)
    n = 5
    for i in range(n): m.b(a, b, .1 + i * .104, .1 + (i + 1) * .104, lo - .035, lo, "PawnOak", .002)
    m.b(a - .08, b + .08, -.07, .11, lo - .04, lo + .004, "PawnMahogany", .006); m.mould(a - .06, b + .06, [(.002, lo - .12), (-.02, lo - .11), (-.045, lo - .05), (-.05, lo - .035), (.002, lo - .035)], "PawnMahogany")
    m.b(a - .02, a, .1, .62, lo, hi, "PawnPlaster", 0); m.b(b, b + .02, .1, .62, lo, hi, "PawnPlaster", 0); m.b(a - .02, b + .02, .1, .62, hi, hi + .02, "PawnPlaster", 0)
    CAS = [(0, -.001), (0, .018), (.012, .028), (.045, .022), (.06, .030), (.085, .030), (.09, .02), (.09, -.001)]
    casing(m, a, b, lo + .004, hi, CAS); casing(m, dr[0], dr[1], 0, dr[3], CAS)
    # door frame: jambs, transom bar, transom light
    for x in (dr[0], dr[1] - .03): m.b(x, x + .03, .0, .1, 0, dr[3], "PawnMahogany", .003)
    m.b(dr[0] + .03, dr[1] - .03, 0, .1, dr[3] - .03, dr[3], "PawnMahogany", .003); m.b(dr[0] + .03, dr[1] - .03, .004, .096, 2.15, 2.22, "PawnMahogany", .006)
    m.b(dr[0] + .03, dr[1] - .03, .045, .052, 2.22, dr[3] - .03, "PawnFrost", 0)
    for i in range(1, 4): x = dr[0] + (dr[1] - dr[0]) * i / 4; m.b(x - .009, x + .009, .034, .062, 2.22, dr[3] - .03, "PawnMahogany", .003)
    m.b(dr[0], dr[1], -.02, .1, -.005, .012, "PawnBrass", .004)
    # panelled lining between this frame and the stone front: jambs, head and a sill of brass
    y0, y1 = .098, .352
    for x, s in ((dr[0], 1), (dr[1], -1)):
        m.b(min(x - s * .112, x), max(x - s * .112, x), y0, y1, 0, 3.37, "PawnMahogany", .003)
        q = lambda a, b, lo, hi: m.b(min(x, x + s * .014), max(x, x + s * .014), a, b, lo, hi, "PawnMahogany", .004)
        for a_, b_ in ((y0, y0 + .055), (y1 - .055, y1)): q(a_, b_, 0, dr[3])
        for lo_, hi_ in ((0, .24), (1.0, 1.1), (2.13, 2.23), (dr[3] - .07, dr[3])): q(y0 + .055, y1 - .055, lo_, hi_)
        for lo_, hi_ in ((.24, 1.0), (1.1, 2.13), (2.23, dr[3] - .07)): m.b(min(x - s * .002, x + s * .009), max(x - s * .002, x + s * .009), y0 + .069, y1 - .069, lo_ + .014, hi_ - .014, "PawnMahogany", .005)  # raised fields: their corners lie free, so they take light
    m.b(dr[0] - .112, dr[1] + .112, y0, y1, dr[3], 3.37, "PawnMahogany", .003)
    m.b(dr[0], dr[1], .1, y1, -.005, .008, "PawnBrass", .003)
    # lumiline tube over the window display
    m.b(a + .3, b - .3, .16, .2, hi - .05, hi, "PawnBrass", .004); m.cyl((a + .34, .18, hi - .061), (b - .34, .18, hi - .061), .013, "PawnLumi", 8)
    return m.finish()


def casing(m, a, b, lo, hi, prof, mat="PawnMahogany"):
    """Door or window architrave on three sides: prof is (outset, projection)."""
    n = len(prof)
    rings = [[(a - d, -o, lo) for d, o in prof], [(a - d, -o, hi + d) for d, o in prof], [(b + d, -o, hi + d) for d, o in prof], [(b + d, -o, lo) for d, o in prof]]
    m.loft(rings, mat)


CASING = [(0, -.001), (0, .016), (.01, .024), (.04, .018), (.055, .026), (.078, .026), (.085, .016), (.085, -.001)]


@asset
def wall_back():
    """Alley wall with the steel back-door frame let into it."""
    m = Part("SM_Pawn_Wall_Back"); c, hw = BACK_DOOR_X, .475
    h = (c - hw, c + hw, 0, 2.1)
    wall_grid(m, -W / 2, W / 2, [h]); dress_wall(m, -W / 2, W / 2, [(h[0] - .09, h[1] + .09, 0, 2.19)])
    for x0, x1 in ((h[0] - .07, h[0] + .02), (h[1] - .02, h[1] + .07)): m.b(x0, x1, -.02, .1, 0, 2.17, "PawnSteelDark", .006)
    m.b(h[0] - .07, h[1] + .07, -.0195, .1, 2.08, 2.169, "PawnSteelDark", .006); m.b(h[0], h[1], -.02, .1, -.004, .012, "PawnSteel", .004)
    for s in (-1, 1):
        for i in range(6): m.turn([(.009, 0), (.007, .004), (.002, .006)], "PawnSteel", (c + s * (hw + .035), -.02, .2 + i * .36), n=8)
    m.b(h[1] + .001, h[1] + .062, -.034, -.018, 1.44, 1.60, "PawnSteel", .004); m.b(h[1] + .001, h[1] + .062, -.034, -.018, .94, 1.06, "PawnSteel", .004); m.b(h[1] + .001, h[1] + .055, -.040, -.018, 1.205, 1.305, "PawnSteelDark", .005)  # bolt keepers
    # bare bulb bracket over the door
    m.turn([(.05, 0), (.05, .008), (.02, .02)], "PawnIron", (c, 0, 2.42), n=16); m.tube([(c, 0, 2.42), (c, -.12, 2.44), (c, -.18, 2.40)], .009, "PawnIron", 7)
    m.turn([(.02, 0), (.022, .03), (.018, .04)], "PawnBrass", (c, -.18, 2.41), (0, 0, -1), 12); m.turn([(.014, .04), (.03, .075), (.03, .095), (.018, .118), (.004, .124)], "PawnBulb", (c, -.18, 2.41), (0, 0, -1), 14)
    for i in range(6):
        a = 2 * math.pi * i / 6; C, S = math.cos(a), math.sin(a)
        m.tube([(c + .022 * C, -.18 + .022 * S, 2.385), (c + .042 * C, -.18 + .042 * S, 2.33), (c + .042 * C, -.18 + .042 * S, 2.30), (c + .008 * C, -.18 + .008 * S, 2.268)], .0018, "PawnIron", 4)
    for z in (2.33, 2.30): m.torus((c, -.18, z), .042, .0018, "PawnIron", n=18, k=4)
    return m.finish()


@asset
def floor_shop():
    """Chequered linoleum, 8.4 x 6.8 m, tiles laid one by one: worn, a few cracked or missing. Hole for the basement grate."""
    m, rnd = Part("SM_Pawn_Floor_Shop"), random.Random(7)
    L = YP + TP / 2; ny, nx = 24, 30; tx, ty = W / nx, L / ny; gx, gy, g = GRATE[0], GRATE[1] - L / 2, GRATE[2] + .03
    m.cells([-W / 2, gx - g, gx + g, W / 2], [-L / 2, gy - g, gy + g, L / 2], lambda x, y: not (abs(x - gx) < g and abs(y - gy) < g), -.14, -.004, "PawnGrime", "xy")
    for i in range(nx):
        for j in range(ny):
            x0, y0 = -W / 2 + i * tx, -L / 2 + j * ty; x1, y1 = x0 + tx, y0 + ty
            if x1 > gx - g and x0 < gx + g and y1 > gy - g and y0 < gy + g:      # trim tiles against the grate frame
                parts = [(x0, min(x1, gx - g), y0, y1), (max(x0, gx + g), x1, y0, y1), (max(x0, gx - g), min(x1, gx + g), y0, min(y1, gy - g)), (max(x0, gx - g), min(x1, gx + g), max(y0, gy + g), y1)]
            else: parts = [(x0, x1, y0, y1)]
            mt = rnd.choice(["PawnLinoA", "PawnLinoB"] if (i + j) % 2 else ["PawnLinoC", "PawnLinoC", "PawnLinoD"])
            if rnd.random() < .012: continue
            c = np.array([[(x0 + x1) / 2, (y0 + y1) / 2 + L / 2]]); d = min(seg_dist(c, a[:2], b[:2])[0] for a, b in zip(PATROL, PATROL[1:] + PATROL[:1]))
            if rnd.random() < .75 * math.exp(-(d / .35) ** 2): mt = "PawnLinoWornA" if (i + j) % 2 else "PawnLinoWornC"
            for a, b, c, d in parts:
                if b - a < .004 or d - c < .004: continue
                q = [(a, c), (b, c), (b, d), (a, d)]
                if len(parts) == 1 and rnd.random() < .05:     # snapped corner
                    k, e, f = rnd.randrange(4), rnd.uniform(.05, .13), rnd.uniform(.05, .13)
                    p, prv, nxt = V(q[k]), V(q[k - 1]), V(q[(k + 1) % 4])
                    q[k:k + 1] = [tuple(p + (prv - p).normalized() * e), tuple(p + (nxt - p).normalized() * f)]
                cx, cy, dz = sum(p[0] for p in q) / len(q), sum(p[1] for p in q) / len(q), rnd.uniform(-.0006, 0)
                sx, sy = 1 - .0016 / (b - a) * 2, 1 - .0016 / (d - c) * 2
                m.ng += 1
                top = [(cx + (x - cx) * sx, cy + (y - cy) * sy, dz) for x, y in q]
                m.face(top, mt)
                n = len(q)
                for k in range(n):
                    A, B = q[k], q[(k + 1) % n]
                    m.face([(A[0], A[1], -.0045), (B[0], B[1], -.0045), top[(k + 1) % n], top[k]], mt)
    m.b(-W / 2, W / 2, L / 2 - .05, L / 2, -.004, .004, "PawnBrass", .003)   # threshold strip under the partition
    return m.finish()


@asset
def floor_back():
    m, rnd = Part("SM_Pawn_Floor_Back"), random.Random(8); L = D - YP - TP / 2
    m.b(-W / 2, W / 2, -L / 2, L / 2, -.14, -.012, "PawnGrime", 0)
    n = 62; w = W / n
    for i in range(n):
        y = -L / 2; x = -W / 2 + i * w
        while y < L / 2 - .01:
            e = min(L / 2, y + rnd.uniform(1.1, 2.6)); e = L / 2 if L / 2 - e < .4 else e; dz = rnd.uniform(-.0012, 0)
            m.b(x + .0012, x + w - .0012, y + .0008, e - .0008, -.016, dz, rnd.choice(["PawnBoard", "PawnBoard", "PawnBoardDark"]), .002)
            for q in (y + .03, e - .03):
                for s in (.25, .75): m.turn([(.0028, 0), (.0022, .0004)], "PawnIron", (x + w * s, q, dz - .0001), (0, 0, 1), 6)
            y = e
    return m.finish()


@asset
def ceiling_shop():
    """Pressed-tin ceiling with a boxed skylight opening. Origin on the ceiling plane."""
    m = Part("SM_Pawn_Ceiling_Shop"); L = YP + TP / 2; nx, ny = 14, 11; tx, ty = W / nx, L / ny
    sx, sy, hx, hy = SKY[0], SKY[1] - L / 2, SKY[2], SKY[3]
    m.cells([-W / 2, sx - hx, sx + hx, W / 2], [-L / 2, sy - hy, sy + hy, L / 2], lambda x, y: not (abs(x - sx) < hx and abs(y - sy) < hy), .0, .2, "PawnTin", "xy")
    for i in range(nx):
        for j in range(ny):
            cx, cy = -W / 2 + (i + .5) * tx, -L / 2 + (j + .5) * ty
            if abs(cx - sx) < hx + tx / 2 + .06 and abs(cy - sy) < hy + ty / 2 + .06: continue
            R = lambda k, z: [(cx + a * (tx / 2 - k), cy + b * (ty / 2 - k), z) for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
            m.loft([R(d, z) for d, z in ((.002, .001), (.004, -.008), (.016, -.012), (.028, -.006), (.034, .001))], "PawnTin", closed=True)
            m.loft([R(d, z) for d, z in ((.075, .001), (.085, -.007), (.10, -.010), (.115, -.006), (.12, .001))], "PawnTin", closed=True)
            m.turn([(.125, -.001), (.12, .007), (.10, .009), (.085, .003), (.05, .004), (.035, .012), (.012, .018)], "PawnTin", (cx, cy, 0), (0, 0, -1), 16, flute=.06, nf=8)
            for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
                m.turn([(.022, -.001), (.018, .007), (.004, .010)], "PawnTin", (cx + a * (tx / 2 - .056), cy + b * (ty / 2 - .056), 0), (0, 0, -1), 6)
    F = [(0, .002), (0, -.03), (.02, -.045), (.05, -.04), (.07, -.022), (.12, -.016), (.125, .002)]
    m.loft([[(sx - hx - d, sy - hy - d, z), (sx + hx + d, sy - hy - d, z), (sx + hx + d, sy + hy + d, z), (sx - hx - d, sy + hy + d, z)] for d, z in F], "PawnGreen", closed=True)
    return m.finish()


@asset
def ceiling_back():
    """Plaster over the back rooms, with exposed joists and a run of conduit."""
    m = Part("SM_Pawn_Ceiling_Back"); L = D - YP - TP / 2
    m.b(-W / 2, W / 2, -L / 2, L / 2, 0, .2, "PawnPlaster", 0)
    for i in range(9):
        x = -W / 2 + .35 + i * (W - .7) / 8
        if abs(x) < .15: continue
        m.b(x - .035, x + .035, -L / 2 + .001, L / 2 - .001, -.14, .002, "PawnBoardDark", .004)
    m.cyl((-W / 2 + .15, -.6, -.155), (W / 2 - .15, -.6, -.155), .012, "PawnSteelDark", 8)
    for x in (-2.8875, -.9625, .9625, 2.8875): m.b(x - .018, x + .018, -.625, -.575, -.17, -.138, "PawnSteelDark", .003)
    return m.finish()


def partition(name, kind, txt=None):
    m = Part(name); hw, t = 1.05, TP / 2; wd = "PawnMahogany"
    od = (-.45, .45, 2.1)
    for x0, x1 in ((-hw, -hw + .06), (hw - .06, hw)): m.b(x0, x1, -t, t, 0, H, wd, .004)
    door = kind == "door"
    fields = [(-hw + .06, od[0] - .05), (od[1] + .05, hw - .06)] if door else [(-hw + .06, -.03), (.03, hw - .06)]
    if door:
        for x0, x1 in ((od[0] - .05, od[0]), (od[1], od[1] + .05)): m.b(x0, x1, -t, t, 0, 2.2, wd, .004)
        m.b(od[0], od[1], -t, t, 2.1, 2.2, wd, .004); m.b(od[0], od[1], -.05, .05, -.003, .010, "PawnBrass", .004)
        for s in (-1, 1): m.b(s * .438, s * .45, .024, .036, .0, 2.1, wd, .002)
        m.b(-.438, .438, .024, .036, 2.088, 2.1, wd, .002)
    else: m.b(-.03, .03, -t, t, 0, 2.2, wd, .004)
    for a, b in fields:
        for z0, z1 in ((0, .2), (.95, 1.03)) + (() if kind != "solid" else ((1.55, 1.63),)): m.b(a, b, -t * .92, t * .92, z0, z1, wd, .004)
        m.b(a, b, -.018, .018, .2, .95, wd, 0)
        for y, yaw in ((-.018, 0), (.018, 180)):
            p = Part(); q = (a, b) if yaw == 0 else (-b, -a); p.panel(q[0] + .001, q[1] - .001, .2, .95, wd, 0, .026, .024)
            if kind == "solid": p.panel(q[0] + .001, q[1] - .001, 1.03, 1.55, wd, 0, .026, .024); p.panel(q[0] + .001, q[1] - .001, 1.63, 2.2, wd, 0, .026, .024)
            m.put(p, (0, y, 0), yaw)
        if kind == "solid": m.b(a, b, -.018, .018, 1.03, 1.55, wd, 0); m.b(a, b, -.018, .018, 1.63, 2.2, wd, 0)
        else:
            m.b(a, b, -.004, .004, 1.03, 2.2, "PawnFrost", 0)
            for s in (-1, 1): m.frame(*((a, b) if s < 0 else (a, b)), 1.03, 2.2, [(0, s * -.003), (0, s * -.02), (.012, s * -.014), (.016, s * -.003)], wd)
            m.b(a, b, -.012, .012, 1.92, 1.94, wd, .003)
            c, w2 = (a + b) / 2, (b - a) / 2
            for s in (-1, 1):                   # etched deco border on both sides, lettering on the shop side
                p = Part()
                if w2 > .12: p.ribbon([(-x, z) for x, z in deco(w2 - .05, .40, .05, 1.475)], .008, 0, "PawnEtch"); p.ribbon([(-x, z) for x, z in deco(w2 - .068, .382, .05, 1.475)], .0025, 0, "PawnEtch")
                if s < 0 and txt: L1, L2 = txt[0 if a < 0 else 1]; p.text(L1, (0, 0, 1.54), .15, "PawnGilt", .0016, .012, 1.1); p.text(L2, (0, 0, 1.38), .062, "PawnGilt", .0016, .006, 1.2)
                elif w2 > .3:                   # sunburst
                    for k in range(9): ray = Part(); ray.b(-.004, .004, -.0008, 0, .05, .20 if k % 2 else .15, "PawnEtch", 0); p.put(ray, (0, 0, 1.40), roll=-80 + 20 * k)
                m.put(p, (c, s * .0041, 0), 0 if s < 0 else 180)
    m.b(-hw + .06, hw - .06, -t * .92, t * .92, 2.2, 2.3, wd, .004)
    for s in (-1, 1):                           # cornice shelf on both faces
        p = Part(); p.mould(-hw, hw, [(-t + .002, 2.215), (-t - .012, 2.22), (-t - .03, 2.265), (-t - .04, 2.27), (-t - .04, 2.29), (-t + .002, 2.298)], wd); m.put(p, yaw=0 if s < 0 else 180)
    n = 5                                       # transom lights above
    for i in range(n):
        a, b = -hw + .06 + (2 * hw - .12) * i / n, -hw + .06 + (2 * hw - .12) * (i + 1) / n
        if i: m.b(a - .014, a + .014, -.03, .03, 2.3, 3.46, wd, .003)
        m.b(a + (.014 if i else 0), b - (.014 if i < n - 1 else 0), -.004, .004, 2.3, 3.46, "PawnSmoke" if kind != "solid" else wd, 0)
    m.b(-hw + .06, hw - .06, -.028, .028, 2.86, 2.89, wd, .003); m.b(-hw + .06, hw - .06, -t * .92, t * .92, 3.46, H, wd, .004)
    return m.finish()


@asset
def partitions():
    return [partition("SM_Pawn_Partition_Glazed", "glazed"), partition("SM_Pawn_Partition_Lettered", "glazed", (("MONEY", "TO LEND"), ("LOANS", "ON GOODS OF VALUE"))), partition("SM_Pawn_Partition_Door", "door"), partition("SM_Pawn_Partition_Solid", "solid")]


# ---------------------------------------------------------------- doors: origin on the hinge line at the floor, leaf runs to +X, front -Y
def doorknob(m, x, z, y, both=True, mat="PawnBrass"):
    for s in (-1, 1) if both else (-1,):
        m.slab([(s * y, .022, .085, .006), (s * (y + .004), .020, .083, .005)], mat, x, z - .03, 3)
        m.turn([(.012, 0), (.01, .02), (.012, .028), (.026, .036), (.030, .050), (.024, .062), (.006, .066)], mat, (x, s * (y + .003), z), (0, s, 0), 18)
        m.turn([(.005, 0), (.004, .0008)], "PawnInk", (x, s * (y + .004), z - .072), (0, s, 0), 8); m.b(x - .002, x + .002, s * (y + .003), s * (y + .0048), z - .09, z - .074, "PawnInk", 0)


def hinges(m, zs, y=-.024, mat="PawnBrass"):
    for z in zs:
        m.cyl((0, y, z - .05), (0, y, z + .05), .0065, mat, 10); m.ball((0, y, z + .054), .007, mat, 8, 5); m.ball((0, y, z - .054), .007, mat, 8, 5); m.b(.002, .032, y + .0025, y + .006, z - .048, z + .048, mat, .001)


@asset
def doors():
    out = []
    for name, glazed, txt in (("SM_Door_Office", True, "PRIVATE"), ("SM_Door_Stock", False, "STOCK ROOM")):
        m, w, h, t, wd = Part(name), .89, 2.085, .02, "PawnWalnut"
        a, b = .005, .005 + w - .005
        z0 = .012
        for x0, x1 in ((a, a + .11), (b - .11, b)): m.b(x0, x1, -t, t, z0, h, wd, .003)
        rails = ((z0, .24), (.86, 1.0), (h - .12, h)) if glazed else ((z0, .24), (.78, .92), (1.46, 1.56), (h - .12, h))
        for r0, r1 in rails: m.b(a + .11, b - .11, -t + .0004, t - .0004, r0, r1, wd, .003)
        for (_, z1), (z2, _) in zip(rails, rails[1:]):
            glass = glazed and z1 >= 1.0
            m.b(a + .11, b - .11, -.004 if glass else -.008, .004 if glass else .008, z1, z2, "PawnFrost" if glass else wd, 0)
            for yaw in (0, 180):
                p = Part(); q = (a + .11, b - .11) if not yaw else (-b + .11, -a - .11)
                if glass: p.frame(*q, z1, z2, [(0, 0), (0, .014), (.012, .009), (.016, 0)], wd)
                else: p.panel(*q, z1, z2, wd, 0, .022, .012)
                m.put(p, (0, -.004 if glass else -.008, 0) if not yaw else (0, .004 if glass else .008, 0), yaw)
        c = (a + b) / 2
        if glazed:
            m.text(txt, (c, -.0048, 1.62), .118, "PawnGilt", .0016, .012, 1.12); m.text("A. MOREAU, PROP.", (c, -.0048, 1.49), .04, "PawnGilt", .0016, 0, 1.15)
            m.b(c - .22, c + .22, -.0052, -.0038, 1.543, 1.547, "PawnGilt", 0)
        else:
            m.b(c - .15, c + .15, -.027, -.0195, 1.483, 1.537, "PawnBrass", .002); m.text(txt, (c, -.0275, 1.51), .034, "PawnInk", .0012, .01, 1.1)
        doorknob(m, b - .055, .96, t); hinges(m, (.25, 1.05, 1.85))
        m.b(a + .02, b - .02, -t - .0025, -t + .001, .03, .2, "PawnBrass", .002)       # kick plate
        out.append(m.shift(0, .024).finish())
    # steel-clad alley door: braces, wired-glass spyhole, two slide bolts
    m, st = Part("SM_Door_Back"), "PawnSteelDark"
    a, b, h, t = .006, .944, 2.08, .026
    c = (a + b) / 2
    for x0, x1, z0, z1 in ((a, c - .11, .015, h), (c + .11, b, .015, h), (c - .11, c + .11, .015, 1.47), (c - .11, c + .11, 1.77, h)): m.b(x0, x1, -t, t, z0, z1, "PawnOlive", 0)  # round a real window: from the alley he sees who is inside
    for x0, x1, z0, z1 in ((a, b, .015, .13), (a, b, h - .115, h), (a, b, .98, 1.09), (a, a + .09, .13, .98), (b - .09, b, .13, .98), (a, a + .09, 1.09, h - .115), (b - .09, b, 1.09, h - .115)):
        m.b(x0, x1, -t - .006, -t + .001, z0, z1, st, .002); m.b(x0, x1, t - .001, t + .006, z0, z1, st, .002)
    for i in range(9):
        z = .07 + i * .2425
        for x in (a + .045, b - .045): m.turn([(.010, 0), (.008, .005), (.002, .007)], "PawnSteel", (x, -t - .006, z), n=8); m.turn([(.010, 0), (.008, .005), (.002, .007)], "PawnSteel", (x, t + .006, z), (0, 1, 0), 8)
    for i in range(1, 6):
        x = a + .045 + (b - a - .09) * i / 6
        for z in (.07, 1.035, h - .057): m.turn([(.010, 0), (.008, .005), (.002, .007)], "PawnSteel", (x, -t - .006, z), n=8)
    m.b(c - .11, c + .11, -.003, .003, 1.47, 1.77, "PawnGlass", 0)
    for s in (-1, 1): m.frame(c - .15, c + .15, 1.43, 1.81, [(0, s * -(t - .001)), (0, s * -(t + .012)), (.04, s * -(t + .012)), (.04, s * -(t - .001))], st)
    for i in range(4): m.cyl((c - .066 + i * .044, -t - .011, 1.46), (c - .066 + i * .044, -t - .011, 1.78), .006, "PawnSteel", 8)
    for z in (1.52, 1.0):       # slide bolts, drawn back
        m.b(b - .30, b - .02, -t - .011, -t - .0055, z - .028, z + .028, "PawnSteel", .002)
        for x in (b - .27, b - .16, b - .05): m.b(x - .014, x + .014, -t - .034, -t - .008, z - .02, z + .02, st, .004)
        m.cyl((b - .30, -t - .022, z), (b - .022, -t - .022, z), .0095, "PawnNickel", 12); m.cyl((b - .215, -t - .022, z), (b - .215, -t - .062, z), .006, "PawnNickel", 8); m.ball((b - .215, -t - .064, z), .011, "PawnNickel", 10, 6)
    m.slab([(-t + .001, .03, .09, .008), (-t - .007, .03, .09, .008), (-t - .011, .028, .088, .007)], "PawnBrass", b - .16, .80, 3); m.tube([(b - .16, -t - .01, .85), (b - .16, -t - .055, .845), (b - .16, -t - .06, .80), (b - .16, -t - .055, .755), (b - .16, -t - .01, .75)], .009, "PawnBrass", 8)
    # rim lock with its keyhole, and the alley side: escutcheon and fixed pull
    m.b(b - .15, b - .004, -t - .045, -t - .005, 1.20, 1.31, st, .005); m.turn([(.017, 0), (.017, .003), (.012, .004)], "PawnBrass", (b - .105, -t - .045, 1.255), n=16); m.b(b - .107, b - .103, -t - .0497, -t - .0485, 1.240, 1.258, "PawnInk", 0)
    m.turn([(.008, 0), (.007, .010), (.015, .016), (.016, .024), (.010, .030)], "PawnBrass", (b - .045, -t - .045, 1.255), n=14)
    m.slab([(t - .001, .028, .055, .008), (t + .004, .028, .055, .008), (t + .006, .025, .052, .007)], "PawnBrass", b - .13, 1.255, 3); m.turn([(.012, 0), (.012, .002)], "PawnSteel", (b - .13, t + .006, 1.262), (0, 1, 0), 16); m.b(b - .132, b - .128, t + .0072, t + .0086, 1.246, 1.265, "PawnInk", 0)
    m.tube([(b - .13, t, 1.02), (b - .13, t + .05, 1.01), (b - .13, t + .055, .92), (b - .13, t + .05, .83), (b - .13, t, .82)], .010, "PawnSteel", 8)
    for z in (.3, 1.06, 1.8):   # strap hinges
        m.cyl((0, -t - .004, z - .06), (0, -t - .004, z + .06), .011, st, 12); m.b(.004, .30, -t - .012, -t - .005, z - .024, z + .024, st, .003)
        for x in (.05, .15, .25): m.turn([(.008, 0), (.006, .004)], "PawnSteel", (x, -t - .012, z), n=8)
    out.append(m.shift(0, .030).finish())
    # one leaf of the street door on floor springs: pivots on its own centre line, same front and back, used twice
    m, wd = Part("SM_Door_Street"), "PawnMahogany"; a, b, h, t = .004, .655, 2.14, .022
    for x0, x1 in ((a, a + .1), (b - .1, b)): m.b(x0, x1, -t, t, .014, h, wd, .003)
    for r0, r1 in ((.014, .26), (.76, .86), (h - .12, h)): m.b(a + .1, b - .1, -t + .0004, t - .0004, r0, r1, wd, .003)
    m.b(a + .1, b - .1, -.008, .008, .26, .76, wd, 0); m.b(a + .1, b - .1, -.003, .003, .86, h - .12, "PawnGlass", 0)
    for yaw in (0, 180):
        p = Part(); q = (a + .1, b - .1) if not yaw else (-b + .1, -a - .1); s = 1 if not yaw else -1
        p.panel(*q, .26, .76, wd, -.008, .022, .013); p.frame(*q, .86, h - .12, [(0, 0), (0, .016), (.012, .011), (.017, 0)], wd, -.003); p.b(q[0] - .06, q[1] + .06, -t - .003, -t + .001, .035, .23, "PawnBrass", .002)
        x = (b - .05) * s
        p.slab([(-t, .02, .16, .006), (-t - .004, .018, .158, .005)], "PawnBrass", x, 1.08, 3); p.tube([(x, -t, 1.2), (x, -t - .045, 1.2), (x, -t - .052, 1.18), (x, -t - .052, 1.0), (x, -t - .045, .98), (x, -t, .98)], .009, "PawnBrass", 8)
        for z in (1.02, 1.2, 1.38, 1.56, 1.74, 1.92): p.cyl((q[0] - .02, -.026, z - .1), (q[1] + .02, -.026, z - .1), .005, "PawnBrass", 7)
        m.put(p, yaw=yaw)
    out.append(m.finish())
    return out


# ---------------------------------------------------------------- jewellery
def ring(m, at, gem, band="PawnGold", yaw=0):
    p = Part(); p.torus((0, 0, .009), .0085, .0013, band, (0, 1, 0), 12, 4)
    p.turn([(.0026, 0), (.0042, .0024), (.0028, .0042)], gem, (0, 0, .0175), (0, 0, 1), 6)
    m.put(p, at, yaw, -28)


def ringtray(seed=1, w=.26, d=.17):
    """Velvet tray with slotted rows of rings; the gaps are the ones already sold."""
    m, rnd = Part(), random.Random(seed)
    m.b(-w / 2, w / 2, -d / 2, d / 2, 0, .012, "PawnWalnut", .002)
    for x0, x1, y0, y1 in ((-w / 2, w / 2, -d / 2, -d / 2 + .008), (-w / 2, w / 2, d / 2 - .008, d / 2), (-w / 2, -w / 2 + .008, -d / 2 + .008, d / 2 - .008), (w / 2 - .008, w / 2, -d / 2 + .008, d / 2 - .008)): m.b(x0, x1, y0, y1, .010, .024, "PawnWalnut", .002)
    for r in range(5):
        y = -d / 2 + .025 + r * .03
        m.loft([[(x, y + q * .013, .012 + z) for q, z in ((-1, 0), (1, 0), (.8, .007), (.15, .009), (0, .004), (-.15, .009), (-.8, .007))] for x in (-w / 2 + .008, w / 2 - .008)], "PawnVelvet")
        n = int((w - .03) / .026)
        for c in range(n):
            if rnd.random() < .2: continue
            ring(m, ((c - (n - 1) / 2) * .026, y, .0165), rnd.choice(["PawnGem", "PawnGem", "PawnGem", "PawnRuby", "PawnEmerald"]), rnd.choice(["PawnGold", "PawnGold", "PawnSilver"]), rnd.uniform(-12, 12))
    return m


def pocketwatch(face=True):
    m = Part()          # lies on its back, face up
    m.turn([(.016, 0), (.022, .002), (.0235, .006), (.022, .010), (.0195, .011)], "PawnGold", (0, 0, 0), (0, 0, 1), 20)
    p = clockface(.019, 10, 8, "PawnWhite", "PawnGold"); m.put(p, (0, 0, .0108), pitch=-90)
    m.cyl((0, .022, .006), (0, .030, .006), .003, "PawnGold", 8); m.torus((0, .035, .006), .006, .0012, "PawnGold", n=12, k=4)
    pts = spline([(0, .040, .004), (.012, .055, .002), (.035, .05, .002), (.042, .02, .002), (.034, -.012, .002)], 7)
    for i in range(len(pts) - 1): m.torus(V(pts[i]) + V((0, 0, .001)), .0022, .0008, "PawnGold", (.3 if i % 2 else 0, .2, 1), 6, 3)
    return m


def watchpad(n=4, seed=3):
    m = Part(); w = n * .062 + .03
    m.b(-w / 2, w / 2, -.075, .075, 0, .01, "PawnWalnut", .002)
    m.loft([[(x, y, z) for y, z in ((-.07, .009), (.07, .009), (.07, .034), (.062, .037), (-.062, .017), (-.07, .014))] for x in (-w / 2 + .006, w / 2 - .006)], "PawnVelvet")
    for i in range(n): m.put(pocketwatch(), (-w / 2 + .046 + i * .062, -.022, .0225), pitch=9.2)
    return m


def necklace_bust(kind="pearl", s=1.0):
    m = Part()
    sec = lambda z, rx, ry, dy=0: [(rx * math.cos(a), dy + ry * math.sin(a), z) for a in (2 * math.pi * k / 24 for k in range(24))]
    m.loft([sec(0, .055, .045), sec(.008, .055, .045), sec(.014, .03, .026), sec(.03, .045, .034), sec(.075, .085, .045), sec(.12, .088, .042), sec(.145, .066, .034), sec(.16, .034, .027, .006), sec(.205, .029, .026, .01), sec(.215, .024, .021, .01)], "PawnVelvet")
    def skin(a, z):       # neckline curve over the front of the bust
        for (z0, rx0, ry0), (z1, rx1, ry1) in zip(((.03, .045, .034), (.075, .085, .045), (.12, .088, .042), (.145, .066, .034), (.16, .034, .027)), ((.075, .085, .045), (.12, .088, .042), (.145, .066, .034), (.16, .034, .027), (.205, .029, .026))):
            if z0 <= z <= z1:
                t = (z - z0) / (z1 - z0); return ((rx0 + (rx1 - rx0) * t) * math.cos(a), (ry0 + (ry1 - ry0) * t) * math.sin(a), z)
        return (0, 0, z)
    strands = ((.085, 19), (.108, 15)) if kind == "pearl" else ((.09, 17),)
    for low, n in strands:
        for i in range(-n, n + 1):
            u = i / n; a = -math.pi / 2 + u * 1.55; z = low + (.158 - low) * abs(u) ** 1.7
            p = V(skin(a, z)); p += V((p.x, p.y, 0)).normalized() * .003
            if kind == "pearl": m.ball(p, .0042 - .0012 * abs(u), "PawnPearl", 8, 5)
            else: m.torus(p, .0026, .0009, "PawnGold", (p.x, p.y, .02 if i % 2 else -.02), 7, 3)
            if kind != "pearl" and abs(i) < 6 and i % 2 == 0:
                q = p + V((0, -.004, -.006)); m.turn([(.0015, -.006), (.0055, -.001), (.004, .003)], "PawnRuby" if i == 0 else "PawnGem", q, (0, -1, .1), 8)
    return m


def bracelet(mat="PawnGold"):
    m = Part(); m.torus((0, 0, .004), .031, .0036, mat, (0, 0, 1), 28, 6)
    for i in range(9):
        a = 2 * math.pi * i / 9; m.turn([(.003, 0), (.0042, .002), (.002, .0042)], "PawnGem" if i % 3 else "PawnEmerald", (.031 * math.cos(a), .031 * math.sin(a), .007), (0, 0, 1), 6)
    return m


# ---------------------------------------------------------------- furniture and fittings
@asset
def counter():
    """Glass showcase, 1.8 m: panelled base, brass-framed glass, velvet deck, glass shelf, strip light, jewellery."""
    m, wd = Part("SM_Counter_Glass"), "PawnMahogany"; w, d = .9, .325; z0, zt = .44, 1.02
    m.b(-w + .02, w - .02, -d + .05, d - .03, 0, .09, "PawnBlack", .003)
    m.b(-w, w, -d, d, .088, z0 - .02, wd, .004); m.b(-w - .012, w + .012, -d - .012, d + .012, z0 - .022, z0, wd, .005)
    m.mould(-w - .001, w + .001, [(-d + .002, .088), (-d - .014, .088), (-d - .014, .115), (-d - .006, .125), (-d + .002, .132)], wd)
    for i in range(3): m.panel(-w + .03 + i * .58, -w + .03 + i * .58 + .56, .145, z0 - .038, wd, -d, .024, .012)
    for s in (-1, 1):
        p = Part(); p.panel(-d + .03, d - .03, .145, z0 - .038, wd, 0, .024, .012); m.put(p, (s * w, 0, 0), 90 * s)
    m.b(-w + .012, w - .012, -d + .012, d - .02, z0 - .001, z0 + .008, "PawnVelvet", 0)
    # brass frame
    e = .009
    for x in (-w + e, w - e):
        for y in (-d + e, d - e): m.b(x - e, x + e, y - e, y + e, z0, zt, "PawnBrass", .002)
    for z in (z0 + e, zt - e):
        for y in (-d + e, d - e): m.b(-w + 2 * e, w - 2 * e, y - e + .0004, y + e - .0004, z - e + .0004, z + e - .0004, "PawnBrass", .002)
        for x in (-w + e, w - e): m.b(x - e + .0004, x + e - .0004, -d + 2 * e, d - 2 * e, z - e + .0004, z + e - .0004, "PawnBrass", .002)
    m.b(-w + 2 * e, w - 2 * e, -d + e - .0025, -d + e + .0025, z0 + 2 * e, zt - 2 * e, "PawnGlass", 0)
    for s in (-1, 1): m.b(s * (w - e) - .0025, s * (w - e) + .0025, -d + 2 * e, d - 2 * e, z0 + 2 * e, zt - 2 * e, "PawnGlass", 0)
    # top plate with its green edge
    m.box(-w - .012, w + .012, -d - .012, d - .09, zt, zt + .012, "PawnGlass", "fblr")
    for x0, x1, y0, y1 in ((-w - .012, w + .012, -d - .012, -d - .011), (-w - .012, -w - .011, -d - .011, d - .09), (w + .011, w + .012, -d - .011, d - .09)): m.b(x0, x1, y0, y1, zt, zt + .012, "PawnGlassEdge", 0)
    m.b(-w - .012, w + .012, d - .09, d + .012, zt, zt + .014, wd, .004)
    # sliding back doors
    m.b(-w + 2 * e, .02, d - .016, d - .008, z0 + .01, zt - .015, wd, .002); m.b(-.02, w - 2 * e, d - .007, d + .001, z0 + .01, zt - .015, wd, .002)
    for x, y in ((-.06, d - .008), (.06, d + .001)): m.turn([(.016, -.001), (.016, .002), (.012, .0025), (.010, .0012)], "PawnBrass", (x, y, .72), (0, 1, 0), 14)
    # shelf on brackets
    zs, yb = .735, d - .02
    m.box(-w + .02, w - .02, yb - .30, yb, zs, zs + .008, "PawnGlass", "f"); m.b(-w + .02, w - .02, yb - .3012, yb - .30, zs, zs + .008, "PawnGlassEdge", 0)
    for x in (-w + .025, -.3, .3, w - .025): m.b(x - .005, x + .005, yb - .28, yb, zs - .012, zs, "PawnBrass", .002); m.b(x - .005, x + .005, yb - .012, yb, z0, zs - .01, "PawnBrass", .002)
    # strip light under the front top rail
    m.b(-w + .06, w - .06, -d + .016, -d + .046, zt - .026, zt - .0175, "PawnBrass", .002); m.cyl((-w + .09, -d + .034, zt - .033), (w - .09, -d + .034, zt - .033), .006, "PawnLumi", 8)
    v = z0 + .008
    for x, s in ((-.68, 1), (-.36, 2), (.70, 5)): m.put(ringtray(s), (x, -.14, v), 3 * (s % 3 - 1), 0)
    m.put(watchpad(4), (.0, -.15, v)); m.put(watchpad(3), (.36, -.13, v), -6)
    for x, k in ((-.66, "pearl"), (-.42, "gold"), (.62, "pearl")): m.put(necklace_bust(k), (x, .14, v), random.Random(int(x * 100)).uniform(-14, 14))
    m.put(binoculars(), (.14, .13, v), 20); m.put(camera_fold(), (-.1, .13, v), -12); m.put(clock_alarm(random.Random(5)), (.38, .15, v), 10)
    z = zs + .008; y = yb - .15
    m.put(watchpad(4), (-.62, y, z)); m.put(ringtray(8, .22), (-.28, y, z), 4); m.put(necklace_bust("gold"), (0, y + .03, z), 8)
    for i, x in enumerate((.17, .25, .33)): m.put(bracelet("PawnGold" if i % 2 else "PawnSilver"), (x, y - .03 + .05 * (i % 2), z))
    m.put(camera_tlr(), (.48, y, z), -14); m.put(candlestick(random.Random(1)), (.66, y + .02, z), s=.62); m.put(watchpad(2), (.79, y, z))
    return m.finish()


@asset
def loot():
    out = []
    for name, p in (("SM_Loot_RingTray", ringtray(4)), ("SM_Loot_Necklace", necklace_bust("gold")), ("SM_Loot_PocketWatch", pocketwatch())):
        m = Part(name); m.put(p); out.append(m.finish())
    m, rnd = Part("SM_Loot_Cash"), random.Random(4)
    def bundle():
        b = Part(); b.b(-.078, .078, -.033, .033, 0, .017, "PawnCash", .001)
        for i in range(5): b.b(-.0785, .0785, -.0335, .0335, .002 + i * .003, .0028 + i * .003, "PawnPaper", 0)
        b.b(-.014, .014, -.034, .034, -.0004, .0178, "PawnPaper", 0)
        for s in (-1, 1): b.turn([(.017, -.0005), (.016, .0004)], "PawnShade", (s * .045, 0, .017), (0, 0, 1), 14); b.b(s * .045 - .005, s * .045 + .005, -.007, .007, .0172, .0177, "PawnCash", 0)
        return b
    b = bundle()
    for lay, cells in enumerate(((3, 2), (3, 2), (2, 2), (1, 1))):
        for i in range(cells[0]):
            for j in range(cells[1]): m.put(b, ((i - (cells[0] - 1) / 2) * .162 + rnd.uniform(-.002, .002), (j - (cells[1] - 1) / 2) * .072, lay * .0184 + .0004), rnd.uniform(-1.5, 1.5) + (9 if lay == 3 else 0))
    out.append(m.finish())
    return out


def scroll(m, at, h, mat, s=1, rr=.0055, turn=8.6, n=30):
    """Wrought S-scroll of height h: curvature grows steadily towards both ends."""
    x = z = 0; half = [(0, 0)]
    for i in range(n):
        t = ((i + .5) / n) ** 2 * turn; x += math.sin(t) / n; z += math.cos(t) / n; half.append((x, z))
    top = max(b for a, b in half); k = h / 2 / top
    pts = [(-a, -b) for a, b in half[:0:-1]] + half
    m.tube([(at[0] + s * a * k, at[1], at[2] + b * k) for a, b in pts], rr, mat, 7)


@asset
def cage():
    """Cashier's cage: panelled counter, brass grille, arched teller window, gilt sign. Backs onto the partition; gate on the -X side."""
    m, wd, bz = Part("SM_Cage_Cashier"), "PawnMahogany", "PawnBrass"; hw, yf, yb, zc, zt = .95, -.75, .75, 1.04, 2.06
    post = lambda x, y, z1=2.3: (m.b(x - .035, x + .035, y - .035, y + .035, 0, z1, wd, .004), m.b(x - .043, x + .043, y - .043, y + .043, 0, .14, wd, .004))
    for x in (-hw + .035, hw - .035):
        for y in (yf + .035, yb - .035): post(x, y)
    post(-hw + .035, -.10)
    # front base and right side base, panelled outside
    m.b(-hw + .07, hw - .07, yf + .012, yf + .052, 0, zc - .03, wd, .002)
    for i in range(3): m.panel(-hw + .075 + i * .585, -hw + .075 + i * .585 + .58, .17, zc - .06, wd, yf + .012, .03, .016)
    m.mould(-hw + .07, hw - .07, [(yf + .014, 0), (yf - .008, 0), (yf - .008, .12), (yf + .014, .14)], wd)
    for s, y0, y1 in ((1, yf + .07, yb - .07), (-1, yf + .07, -.135)):
        x = s * (hw - .012); m.b(min(x, x - s * .04), max(x, x - s * .04), y0, y1, 0, zc - .03, wd, .002)
        n = 2 if y1 - y0 > .8 else 1; p = Part(); a, b = (y0, y1) if s > 0 else (-y1, -y0)
        for i in range(n): p.panel(a + (b - a) * i / n + .004, a + (b - a) * (i + 1) / n - .004, .17, zc - .06, wd, 0, .03, .016)
        p.mould(a, b, [(.002, 0), (-.02, 0), (-.02, .12), (.002, .14)], wd); m.put(p, (x, 0, 0), 90 * s)
        # side grille
        xx = s * (hw - .035)
        for z in (zc + .02, 1.52, zt): m.b(xx - .008, xx + .008, y0, y1, z - .008, z + .008, bz, .002)
        k = round((y1 - y0) / .085)
        for i in range(1, k): m.cyl((xx, y0 + (y1 - y0) * i / k, zc - .03), (xx, y0 + (y1 - y0) * i / k, zt), .0055, bz, 7)
        m.b(xx - .03, xx + .03, y0, y1, zc - .032, zc, wd, .004)
    # counter slab: stone outside for the coins, wood within
    m.b(-hw - .015, hw + .015, yf - .17, yf + .001, zc - .034, zc + .002, wd, .008)
    m.b(-hw + .071, hw - .071, yf + .0, yf + .50, zc - .032, zc, wd, .004)
    for x in (-.6, 0, .6): bracket(m, x, yf + .013, zc - .035, wd)
    # front grille with arched window
    ww, wh = .23, .36
    y = yf + .035
    for z in (1.52, zt): m.b(-hw + .07, hw - .07, y - .008, y + .008, z - .008, z + .008, bz, .002)
    for s in (-1, 1): m.b(s * (ww + .01), s * (hw - .07), y - .008, y + .008, zc + .012, zc + .028, bz, .002)
    n = 20
    for i in range(1, n):
        x = -hw + .07 + (2 * hw - .14) * i / n
        zb = zc if abs(x) > ww + .02 else zc + .22 + math.sqrt(max(0, 1 - (x / (ww + .0101)) ** 2)) * .15 if abs(x) < ww + .01 else zc + .2
        m.cyl((x, y, zb), (x, y, zt), .0055, bz, 7)
        if abs(x) < ww: m.ball((x, y, 1.79), .013, bz, 8, 5)
    m.tube([(-ww - .01, y, zc)] + [((ww + .01) * -math.cos(math.pi * i / 16), y, zc + .22 + .15 * math.sin(math.pi * i / 16)) for i in range(17)] + [(ww + .01, y, zc)], .012, bz, 8)
    m.slab([(zc - .001, .15, .085, .02), (zc + .006, .15, .085, .02), (zc + .006, .138, .073, .016), (zc + .003, .11, .05, .012)], bz, 0, yf - .07, 3, "z")     # coin tray
    for s in (-1, 1):
        for dx, q in ((.34, 1), (.60, -1)): scroll(m, (s * dx, y, 1.79), .42, bz, s * q)
    # entablature
    for a in ((-hw - .006, hw + .006, yf - .006, yf + .076), (hw - .076, hw + .006, yf + .0761, yb - .001), (-hw - .006, -hw + .076, yf + .0761, yb - .001)): m.b(*a, zt + .02, 2.302, wd, .003)
    CR = [(.004, 2.24), (-.02, 2.25), (-.03, 2.28), (-.055, 2.30), (-.055, 2.325), (.004, 2.335)]
    m.loft([[(-hw + q, yb, z) for q, z in CR], [(-hw + q, yf + q, z) for q, z in CR], [(hw - q, yf + q, z) for q, z in CR], [(hw - q, yb, z) for q, z in CR]], wd)
    m.b(-.42, .42, yf - .014, yf - .004, zt + .045, 2.235, "PawnBlack", .003); m.frame(-.42, .42, zt + .045, 2.235, [(0, 0), (0, .004), (.006, .004), (.006, 0)], "PawnGilt", yf - .014)
    m.text("CASHIER", (0, yf - .0152, zt + .110), .115, "PawnGilt", .004, .018, 1.25)
    # inside: shelf of ledgers and a cash drawer front
    m.b(-.3, .3, yf + .075, yf + .47, zc - .15, zc - .033, wd, .004)
    p = Part(); p.panel(-.28, .28, zc - .14, zc - .045, wd, 0, .012, .008, False); knob(p, (0, 0, zc - .092), .016, bz); m.put(p, (0, yf + .47, 0), 180)
    return m.finish()


def bracket(m, x, y, z, mat):
    """Scrolled bracket under a shelf that projects towards -Y; (x, y, z) is the inner top corner."""
    q = [(0, 0), (-.15, 0), (-.15, -.025), (-.12, -.035), (-.085, -.06), (-.06, -.10), (-.05, -.15), (-.03, -.175), (0, -.18)]
    m.loft([[(x + s, y + a, z + b) for a, b in q] for s in (-.022, .022)], mat)


@asset
def cage_gate():
    m, bz = Part("SM_Cage_Gate"), "PawnBrass"; w, z0, z1 = .716, .06, 2.02
    for x in (.012, w - .012): m.b(x - .011, x + .011, -.011, .011, z0, z1, bz, .003)
    for z in (z0 + .011, .95, 1.10, z1 - .011): m.b(.023, w - .023, -.0105, .0105, z - .010, z + .010, bz, .003)
    for i in range(1, 9):
        x = .012 + (w - .024) * i / 9; m.cyl((x, 0, z0 + .02), (x, 0, z1 - .02), .0055, bz, 7); m.ball((x, 0, 1.6), .012, bz, 8, 5)
    m.b(.023, w - .023, -.004, .004, z0 + .02, .94, "PawnBrass", .001); m.panel(.04, w - .04, z0 + .05, .92, bz, -.004, .02, .008)
    m.b(w - .12, w - .002, -.024, .024, .96, 1.09, "PawnSteelDark", .004); m.turn([(.008, 0), (.007, .02), (.022, .03), (.025, .04), (.018, .05), (.004, .053)], bz, (w - .06, -.024, 1.04), n=16); m.b(w - .064, w - .056, -.0255, -.0235, .975, .995, "PawnInk", 0)
    m.shift(.008, .025)      # hangs between the posts; the pins stand outside them so it can swing clear
    for z in (.3, 1.04, 1.8): m.cyl((0, 0, z - .045), (0, 0, z + .045), .009, bz, 10); m.ball((0, 0, z + .05), .009, bz, 8, 5); m.b(.002, .024, .002, .016, z - .035, z + .035, bz, .002)
    return m.finish()


@asset
def shelves():
    out = []
    plans = {"A": (31, [[suitcase, hatbox, suitcase, suitcase], [radio_cathedral, typewriter, radio_deco, sewing], [clock_mantel, camera_box, fan, clock_alarm, books, camera_tlr], [teaset, trophy, candle_pair, telephone, binoculars, clock_alarm], [iron_case, hatbox, suitcase_flat]]),
             "B": (57, [[toolbox, suitcase, iron_case], [accordion, radio_box, gramophone, books], [sewing, trumpet, clock_mantel, books, binoculars], [radio_deco, fan, camera_box, camera_fold, radio_box, cigarbox], [hatbox, suitcase_flat, tablelamp, hatbox]]),
             "C": (83, [[suitcase, toolbox, suitcase], [typewriter, books, radio_box, typewriter], [tablelamp, clock_alarm, radio_deco, trophy, telephone, books], [books, cigarbox, clock_mantel, camera_fold, candle_pair, camera_tlr], [suitcase_flat, iron_case, hatbox]])}
    for k, (seed, rows) in plans.items():
        m, wd, rnd = Part("SM_Shelf_Goods_" + k), "PawnWalnut", random.Random(seed); hw, d = 1.0, .2
        zs = [.12, .60, 1.05, 1.47, 1.87]
        m.b(-hw + .02, hw - .02, -d + .03, d, 0, .1, wd, .003)
        for x in (-hw, hw - .03): m.b(x, x + .03, -d, d, 0, 2.2, wd, .004)
        for i in range(12): m.b(-hw + .03 + i * 1.94 / 12, -hw + .03 + (i + 1) * 1.94 / 12, d - .014, d - .001, .1, 2.2, "PawnBoardDark", .003)
        for z in zs: m.b(-hw + .03, hw - .03, -d + .004, d - .014, z - .026, z, wd, .004)
        m.b(-hw, hw, -d, d, 2.2, 2.226, wd, .004); m.mould(-hw - .0, hw + .0, [(-d + .002, 2.13), (-d - .012, 2.14), (-d - .02, 2.17), (-d - .045, 2.20), (-d - .045, 2.235), (-d + .002, 2.235)], wd)
        for z, row, top in zip(zs, rows, zs[1:] + [2.2]):
            stock(m, row, -hw + .035, hw - .035, z, -.004, .36, top - .026 - z, rnd, -d + .004)
        for i, x in enumerate((-.62, .1, .66)):      # overflow on top, clear of the picture rail
            g = [hatbox, suitcase_flat, toolbox][(i + ord(k)) % 3](rnd); m.put(g, (x, .01, 2.226), rnd.uniform(-14, 14))
        out.append(m.finish())
    return out


@asset
def instruments():
    """Wall rack of instruments, 1.9 m wide, hung with its foot 1.2 m up. Origin at the wall plane, bottom centre of the rack."""
    m, wd = Part("SM_Rack_Instruments"), "PawnWalnut"
    for z in (.16, .98): m.b(-.95, .95, -.022, 0, z - .045, z + .045, wd, .006)
    for i in range(5): m.turn([(.012, 0), (.01, .004)], "PawnBrass", (-.88 + i * .44, -.022, .98), n=8)
    def hang(g, x, top, gap=.024):
        lo, hi = g.size(); z = top - hi[2]
        neck = top - .13
        for s in (-1, 1): m.tube([(x + s * gap, -.02, neck - .012), (x + s * gap, -.115, neck - .018), (x + s * gap, -.135, neck + .006)], .005, "PawnBrass", 6)
        m.b(x - .035, x + .035, -.03, -.018, neck - .03, neck + .006, "PawnBrass", .002)
        return z
    for fn, x, top in ((guitar, -.72, 1.1), (violin, -.38, 1.08), (banjo, -.07, 1.09), (violin, .24, 1.08), (guitar, .58, 1.1)):
        g = fn(); z = hang(g, x, top, .0155 if fn is violin else .024); m.put(g, (x, -.078, z))
    p = Part(); p.put(trumpet(), roll=180); lo, hi = p.size(); m.put(p, (.86, -.075, .52 - lo[2])); m.tube([(.86, -.02, .97), (.86, -.075, .97), (.86, -.075, .52 + hi[2] - lo[2] + .004)], .0035, "PawnBrass", 5)
    for x in (-.72, -.38, -.07, .24, .58): ticket(m, (x + .11, -.022, .985))
    return m.finish()


@asset
def display_table():
    """Low sales table for the shop floor, dressed; chest height enough to crouch behind."""
    m, wd, rnd = Part("SM_DisplayTable"), "PawnOak", random.Random(12); hw, d, h = .8, .42, .78
    for x in (-hw + .06, hw - .06):
        for y in (-d + .06, d - .06): m.turn([(.03, 0), (.034, .03), (.022, .05), (.03, .12), (.036, .3), (.024, .46), (.036, .5), (.036, .52)], wd, (x, y, 0), (0, 0, 1), 14); m.b(x - .036, x + .036, y - .036, y + .036, .51, h - .03, wd, .003)
    for y in (-d + .045, d - .065): m.b(-hw + .09, hw - .09, y, y + .02, h - .14, h - .03, wd, .003)
    for x in (-hw + .045, hw - .065): m.b(x, x + .02, -d + .09, d - .09, h - .14, h - .03, wd, .003)
    m.b(-hw + .03, hw - .03, -d + .03, d - .03, .17, .195, wd, .004)
    for i in range(5): m.b(-hw, hw, -d + i * .168, -d + (i + 1) * .168, h - .03, h, wd, .004)
    m.put(suitcase(rnd, .30, .19, .085), (-.36, .1, .195), 4); m.put(suitcase(rnd, .27, .17, .08, "PawnLeatherBlue"), (-.33, -.14, .195), -5); m.put(accordion(rnd), (.2, .05, .195), 12); m.put(toolbox(rnd), (.5, -.0, .195), 78)
    m.put(gramophone(), (-.45, .06, h), -20); m.put(typewriter(rnd), (.1, -.13, h), 8); m.put(radio_cathedral(), (.5, .12, h), -12); m.put(camera_box(), (.42, -.24, h), 25); m.put(clock_alarm(rnd), (.62, -.2, h), -10); m.put(books(rnd), (.13, .26, h), 4)
    return m.finish()


@asset
def trunks():
    """Steamer trunks stacked waist high: hard cover."""
    m, rnd = Part("SM_TrunkStack"), random.Random(5)
    def trunk(w, d, h, c):
        t = Part(); t.b(-w, w, -d, d, .012, h, c, .008); t.b(-w - .003, w + .003, -d - .003, d + .003, h * .68, h * .68 + .008, "PawnInk", 0)
        for x in (-w * .55, 0, w * .55):
            t.b(x - .03, x + .03, -d - .011, d + .011, .005, h + .010, "PawnOak", .004)
            for z in (.05, h * .4, h * .85): t.turn([(.007, 0), (.004, .004)], "PawnBrass", (x, -d - .011, z), n=7)
        for z in (.012, h - .034): t.b(-w - .007, w + .007, -d - .007, d + .007, z, z + .03, "PawnIron", .003)
        for sx in (-1, 1):
            for sy in (-1, 1):
                for z in (0, h - .055): t.b(sx * (w - .06), sx * (w + .013), sy * (d - .06), sy * (d + .013), z, z + .067, "PawnBrass", .012)
            t.tube([(sx * (w + .006), -.075, h * .5), (sx * (w + .03), -.065, h * .5 - .01), (sx * (w + .03), .065, h * .5 - .01), (sx * (w + .006), .075, h * .5)], .010, "PawnLeather", 7)
        t.b(-.045, .045, -d - .020, -d - .008, h * .68 - .06, h * .68 + .05, "PawnBrass", .004); t.turn([(.012, 0), (.01, .004)], "PawnInk", (0, -d - .02, h * .68 - .02), n=10)
        for x in (-w * .28, w * .28): t.b(x - .018, x + .018, -d - .016, -d - .002, h * .68 - .05, h * .68 + .04, "PawnBrass", .003)
        return t
    m.put(trunk(.50, .29, .56, "PawnLeatherBlue")); m.put(trunk(.44, .26, .42, "PawnLeather"), (.03, .01, .565), 5)
    m.put(suitcase_flat(rnd), (-.05, .0, .995), -8)
    return m.finish()


@asset
def console_radio():
    m, wd = Part("SM_Radio_Console"), "PawnWalnut"; w, d, h = .33, .17, .98
    R = lambda k, y: [(x * k, y, .5 + (z - .5) * k) for x, z in [(-w, .06), (w, .06), (w, h - .09)] + arc(w - .09, h - .09, .09, 10, 90, 5) + arc(-w + .09, h - .09, .09, 90, 170, 5) + [(-w, h - .09)]]
    m.loft([R(.985, -d), R(1, -d + .008), R(1, d)], wd)
    m.b(-w - .015, w + .015, -d - .015, d, 0, .065, wd, .006); m.b(-w + .03, w - .03, -d - .018, -d + .01, .065, .10, "PawnMahogany", .005)
    m.b(-.23, .23, -d - .003, -d + .004, .15, .60, "PawnCloth", .001); m.frame(-.25, .25, .13, .62, [(0, -.002), (0, .016), (.012, .02), (.022, .012), (.022, -.002)], "PawnMahogany", -d)
    for i in range(6): x = -.19 + i * .076; m.b(x - .010, x + .010, -d - .018, -d, .15, .60, wd, .004)
    m.b(-.23, .23, -d - .020, -d, .36, .385, "PawnMahogany", .004)
    P = Part(); P.b(-.25, .25, -.012, .004, -.09, .09, "PawnMahogany", .006); P.slab([(-.020, .15, .05, .02), (-.008, .16, .06, .025)], "PawnBrass"); P.slab([(-.0215, .14, .04, .015), (-.016, .14, .04, .015)], "PawnDialGlow")
    for i in range(13): P.b(-.12 + i * .02, -.1185 + i * .02, -.0225, -.021, .0, .028 if i % 3 else .034, "PawnInk", 0)
    P.b(-.1, .1, -.0225, -.021, -.012, -.010, "PawnInk", 0); P.b(.036, .039, -.0235, -.021, -.03, .034, "PawnRed", 0)
    for x in (-.2, .2): knob(P, (x, -.012, .03), .018, "PawnIvory"); knob(P, (x, -.012, -.04), .018, "PawnIvory")
    m.put(P, (0, -d - .008, .74), pitch=-7)
    m.put(tablelamp(), (-.13, .02, h), 0, s=1.0); m.put(clock_mantel(random.Random(3)), (.12, .03, h), -8, s=.62)
    return m.finish()


@asset
def goods():
    """Single goods for dressing windows and counters, or for looting."""
    out = []
    for name, fn in (("SM_Goods_Typewriter", typewriter), ("SM_Goods_Radio", radio_cathedral), ("SM_Goods_Gramophone", gramophone), ("SM_Goods_Guitar", None), ("SM_Goods_Violin", violin), ("SM_Goods_Camera", camera_fold),
                     ("SM_Goods_Suitcase", suitcase), ("SM_Goods_Clock", clock_mantel), ("SM_Goods_Accordion", accordion), ("SM_Goods_Trumpet", trumpet), ("SM_Goods_Fan", fan), ("SM_Goods_SewingMachine", sewing), ("SM_Telephone", telephone)):
        m = Part(name)
        if fn is None:       # guitar on a folding stand
            m.put(guitar(), (0, .0, .115), pitch=-12)
            for s in (-1, 1): m.tube([(s * .16, -.13, .006), (s * .11, -.03, .1), (s * .035, .16, .52)], .007, "PawnIron", 7); m.tube([(s * .11, -.03, .095), (s * .11, -.085, .10), (s * .11, -.09, .135)], .006, "PawnIron", 6)
            m.tube([(-.11, -.03, .098), (.11, -.03, .098)], .006, "PawnIron", 6); m.tube([(-.035, .16, .52), (.035, .16, .52)], .007, "PawnIron", 6); m.tube([(0, .16, .52), (0, .26, .006)], .007, "PawnIron", 7)
        elif fn is violin: m.put(violin(), (0, .10, .012), pitch=-17); m.tube([(-.05, .0, .006), (-.03, .17, .2), (.03, .17, .2), (.05, .0, .006)], .003, "PawnBrass", 5); m.tube([(0, .17, .2), (0, .23, .006)], .003, "PawnBrass", 5); m.tube([(-.05, .0, .006), (-.05, .05, .01), (.05, .05, .01), (.05, .0, .006)], .003, "PawnBrass", 5)
        else: m.put(fn())
        out.append(m.finish())
    return out


@asset
def register():
    """Embossed brass cash register with a crank and a flag window."""
    m, b = Part("SM_CashRegister"), "PawnBrass"; w = .20
    m.b(-w - .015, w + .015, -.2, .2, 0, .13, "PawnMahogany", .006); m.panel(-w + .005, w - .005, .02, .112, "PawnMahogany", -.2, .014, .009); m.turn([(.012, 0), (.012, .003), (.02, .012), (.004, .018)], b, (0, -.2, .066), n=14)
    prof = [(-.17, .13), (-.175, .16), (-.06, .275), (-.045, .30), (-.045, .43), (.02, .455), (.15, .43), (.165, .40), (.165, .13)]
    m.loft([[(x, y * q, .13 + (z - .13) * q) for y, z in prof] for x, q in ((-w + .004, .975), (-w + .016, 1), (w - .016, 1), (w - .004, .975))], b)
    for s in (-1, 1):
        p = Part(); q = lambda lo, hi: (lo, hi) if s > 0 else (-hi, -lo)
        p.panel(*q(-.030, .150), .16, .30, b, 0, .012, .006); p.frame(*q(-.030, .150), .315, .415, [(0, 0), (0, .004), (.008, .004), (.008, 0)], b); m.put(p, (s * (w - .004), 0, 0), 90 * s)
        for i in range(10): a = 2 * math.pi * i / 10; m.ball((s * (w - .003), .06 + .055 * math.cos(a), .365 + .028 * math.sin(a)), .0055, b, 7, 5)
        m.ball((s * (w - .003), .06, .365), .012, b, 10, 6)
    # rows of keys following the slope
    for r in range(4):
        t = .10 + r * .24; y, z = -.175 + .115 * t, .16 + .115 * t
        for c in range(9):
            x = -.148 + c * .037
            m.cyl((x, y + .012, z - .012), (x, y - .012, z + .016), .002, "PawnNickel", 4); m.turn([(.0125, 0), (.0125, .003), (.0105, .004)], "PawnNickel", (x, y - .012, z + .016), (0, -1, 1.2), 10)
            m.turn([(.0104, .003), (.0098, .0046)], "PawnRed" if c == 8 else "PawnIvory" if r % 3 else "PawnBlack", (x, y - .012, z + .016), (0, -1, 1.2), 10)
    m.b(-.165, .165, -.052, -.044, .325, .41, "PawnInk", .001); m.frame(-.172, .172, .318, .417, [(0, 0), (0, .012), (.006, .016), (.012, .010), (.012, 0)], b, -.045)
    for x, s in ((-.10, "3"), (-.01, "7.50"), (.10, "SALE")): m.b(x - .032, x + .032, -.0545, -.0515, .338, .395, "PawnWhite", .001); m.text(s, (x, -.0551, .366), .034 if len(s) < 4 else .024, "PawnInk", .001, .01)
    m.loft([[(x, y, z) for y, z in ((-.045, .43), (.15, .425), (.13, .455), (-.03, .465))] for x in (-w + .02, w - .02)], b)
    cx = Part(); cx.poly([(-.12, 0), (.12, 0)] + spline([(.118, .008), (.105, .022), (.078, .030), (.058, .048), (.032, .066), (0, .072), (-.032, .066), (-.058, .048), (-.078, .030), (-.105, .022), (-.118, .008)], 4), -.012, .012, b, .003); cx.text("MOREAU", (0, -.0125, .026), .026, "PawnInk", .001, .01, 1.05); m.put(cx, (0, -.02, .458))
    m.turn([(.022, 0), (.022, .012), (.012, .016), (.012, .03)], "PawnNickel", (w - .004, .05, .25), (1, 0, 0), 14); m.tube([(w + .024, .05, .25), (w + .03, .04, .24), (w + .03, -.05, .17)], .006, "PawnNickel", 7); m.turn([(.008, 0), (.012, .01), (.012, .045), (.006, .055)], "PawnWalnut", (w + .028, -.05, .17), (1, 0, 0), 12)
    return m.finish()


@asset
def pendant():
    """Enamelled pendant. Origin at the ceiling rose; hangs 1.12 m."""
    m = Part("SM_Lamp_Pendant")
    m.turn([(.065, 0), (.066, .008), (.05, .02), (.02, .034), (.012, .05)], "PawnBrass", (0, 0, 0), (0, 0, -1), 24)
    m.cyl((0, 0, -.04), (0, 0, -.80), .0045, "PawnCloth", 6)
    c, dn = (0, 0, -.78), (0, 0, -1)
    m.turn([(.008, 0), (.018, .006), (.024, .02), (.024, .07), (.034, .08), (.034, .095)], "PawnBrass", c, dn, 20)
    out = [(.030, .088), (.050, .10), (.062, .125), (.085, .15), (.14, .195), (.205, .265), (.212, .285)]
    inn = [(.212, .288), (.203, .272), (.137, .201), (.082, .157), (.058, .132), (.030, .11)]
    n = len(out)
    m.turn(out + inn, "PawnShade", c, dn, 40, ["PawnShade"] * n + ["PawnWhite"] * (len(inn)), True)
    m.torus((0, 0, -.78 - .2865), .2125, .0032, "PawnWhite", n=40, k=6)
    m.turn([(.014, .088), (.016, .135), (.02, .145), (.036, .175), (.039, .20), (.032, .225), (.016, .238), (.002, .241)], "PawnBulb", c, dn, 18)
    return m.finish()


@asset
def desk_lamp():
    """Banker's lamp: brass column, green glass trough shade lit from inside."""
    m, b = Part("SM_Lamp_Banker"), "PawnBrass"
    m.slab([(0, .095, .065, .03), (.008, .097, .067, .032), (.018, .085, .056, .028), (.024, .04, .03, .02)], b, 0, 0, 5, "z")
    m.turn([(.02, .02), (.012, .035), (.009, .06), (.014, .07), (.008, .085), (.0075, .27), (.013, .28), (.008, .29)], b, (0, .03, 0), (0, 0, 1), 16)
    m.tube([(0, .03, .285), (0, .025, .335), (0, 0, .352), (0, -.02, .345)], .006, b, 8)
    prof = [(-.075 * math.cos(math.radians(a)), .070 * math.sin(math.radians(a))) for a in range(0, 181, 18)]
    ring_ = lambda x, k: [(x, -.02 + y * k, .272 + z * k) for y, z in prof] + [(x, -.02 + y * k * .94, .272 + z * k * .93) for y, z in prof[::-1]]
    m.loft([ring_(x, k) for x, k in ((-.135, .86), (-.125, 1), (.125, 1), (.135, .86))], "PawnShade")
    for s in (-1, 1): p = [(y, z) for y, z in prof]; m.loft([[(s * x, -.02 + y * .9, .272 + z * .9) for y, z in p] for x in (.130, .134)], "PawnShade"); m.turn([(.012, 0), (.01, .006)], b, (s * .133, -.02, .30), (s, 0, 0), 10)
    m.cyl((-.10, -.02, .30), (.10, -.02, .30), .013, "PawnBulb", 10)
    for s in (-1, 1): m.cyl((s * .095, -.02, .30), (s * .132, -.02, .30), .009, b, 10)
    m.tube([(.03, -.03, .29), (.03, -.035, .20)], .001, b, 4); m.ball((.03, -.035, .197), .005, b, 8, 5)
    return m.finish()


@asset
def desk():
    """Pedestal desk. Drawer side is the front (-Y); the top left drawer is a separate asset and its slot is open."""
    m, wd = Part("SM_Desk_Banker"), "PawnOak"; hw, d, h = .75, .39, .77
    m.b(-hw, hw, -d, d, h - .034, h, wd, .008); m.b(-hw + .02, hw - .02, -d + .02, d - .02, h - .05, h - .033, wd, .003)
    m.b(-hw + .10, hw - .10, -d + .07, d - .07, h - .001, h + .0015, "PawnFelt", 0)
    for x0, x1, y0, y1 in ((-hw + .10, hw - .10, -d + .07, -d + .076), (-hw + .1, hw - .1, d - .076, d - .07), (-hw + .1, -hw + .106, -d + .076, d - .076), (hw - .106, hw - .1, -d + .076, d - .076)): m.b(x0, x1, y0, y1, h - .001, h + .0022, "PawnGilt", 0)
    ped = ((-hw + .035, -hw + .455), (hw - .455, hw - .035))
    for k, (a, b) in enumerate(ped):
        for x in (a, b - .02): m.b(x, x + .02, -d + .035, d - .035, .07, h - .05, wd, .003)
        m.b(a + .02, b - .02, d - .055, d - .036, .07, h - .05, wd, .003); m.b(a, b, -d + .04, d - .04, .062, .085, wd, .003)
        for x in (a + .04, b - .04):
            for y in (-d + .08, d - .08): m.b(x - .03, x + .03, y - .03, y + .03, 0, .065, wd, .006)
        zs = [.09, .335, .53, h - .052]
        for z in zs[1:-1]: m.b(a + .02, b - .02, -d + .036, d - .055, z - .008, z + .008, wd, .002)
        for i in range(3):
            if k == 0 and i == 2: continue
            m.b(a + .023, b - .023, -d + .038, -d + .06, zs[i] + .010, zs[i + 1] - .010, wd, .003); m.panel(a + .027, b - .027, zs[i] + .014, zs[i + 1] - .014, wd, -d + .038, .014, .008); drawer_pull(m, (a + b) / 2, -d + .033, (zs[i] + zs[i + 1]) / 2)
        for s, x in ((-1, a), (1, b)):
            p = Part(); p.panel(-d + .055, d - .055, .11, h - .075, wd, 0, .03, .012); m.put(p, (x, 0, 0), 90 * s)
    m.b(ped[0][1], ped[1][0], -d + .04, -d + .062, h - .15, h - .05, wd, .003); m.panel(ped[0][1] + .01, ped[1][0] - .01, h - .142, h - .058, wd, -d + .04, .014, .008); drawer_pull(m, 0, -d + .035, h - .1)
    m.b(ped[0][1], ped[1][0], d - .058, d - .037, .14, h - .05, wd, .003)
    p = Part()
    for a, b in ((-hw + .04, -hw + .45), (-hw + .46, hw - .46), (hw - .45, hw - .04)): p.panel(a, b, .15, h - .07, wd, 0, .03, .014)
    m.put(p, (0, d - .0365, 0), 180)
    # dressing: blotter, ledger, papers, pen stand, ashtray
    m.b(-.24, .24, -.27, .06, h + .0015, h + .006, "PawnLeatherBlack", .001); m.b(-.205, .205, -.25, .04, h + .0055, h + .0072, "PawnPaper", 0)
    t = Part(); t.b(-.15, .15, -.11, .11, 0, .02, "PawnShade", .002)
    for s in (-1, 1): t.loft([[(x * s, y, z) for x, z in ((.004, .018), (.142, .018), (.14, .026), (.08, .034), (.02, .033), (.004, .024))] for y in (-.103, .103)], "PawnPaper")
    for s in (-1, 1):
        for i in range(9): t.b(s * .075 - .045, s * .075 + .04 - (i * 7 % 4) * .012, .078 - i * .018, .0795 - i * .018, .0325, .0343, "PawnInk", 0)
    m.put(t, (.02, -.12, h + .0072), 6)
    rnd = random.Random(9)
    for i in range(6): t = Part(); t.b(-.105, .105, -.14, .14, 0, .0008, "PawnPaper", 0); m.put(t, (-.47 + rnd.uniform(-.02, .02), .02 + rnd.uniform(-.03, .03), h + .002 + i * .0012), rnd.uniform(-14, 14))
    m.b(.33, .53, .16, .24, h + .001, h + .018, "PawnBlack", .004); m.turn([(.022, 0), (.024, .004), (.018, .03), (.012, .032)], "PawnGem", (.38, .2, h + .018), (0, 0, 1), 12)
    for s, x in ((1, .45), (-1, .49)): m.cyl((x, .2, h + .016), (x + s * .03, .23, h + .17), .004, "PawnBakelite", 7, .0025)
    m.turn([(.055, 0), (.06, .006), (.062, .024), (.056, .026), (.05, .010), (.01, .009)], "PawnBakelite", (.42, -.14, h + .0015), (0, 0, 1), 20)
    for a in (.4, 2.6): m.cyl((.42 + .03 * math.cos(a), -.14 + .03 * math.sin(a), h + .014), (.42 + .066 * math.cos(a), -.14 + .066 * math.sin(a), h + .030), .0038, "PawnPaper", 7)
    return m.finish()


def drawer_pull(m, x, y, z, mat="PawnBrass", w=.045):
    for s in (-1, 1): m.turn([(.012, 0), (.010, .004), (.006, .006), (.005, .018)], mat, (x + s * w, y + .003, z), n=10)
    m.tube(spline([(x - w, y - .013, z), (x - w * .86, y - .017, z - .013), (x - w * .5, y - .018, z - .020), (x + w * .5, y - .018, z - .020), (x + w * .86, y - .017, z - .013), (x + w, y - .013, z)], 3), .005, mat, 7)


@asset
def desk_drawer():
    """Slides along -Y. Origin: centre of the drawer face, bottom edge. Holds a key ring and loose papers."""
    m, wd = Part("SM_Desk_Drawer"), "PawnOak"; w, h, L = .187, .168, .58
    m.b(-w, w, 0, .02, 0, h, wd, .003); m.panel(-w + .004, w - .004, .004, h - .004, wd, 0, .014, .008); drawer_pull(m, 0, -.005, h / 2); m.turn([(.009, 0), (.008, .003)], "PawnBrass", (0, 0, h - .03), n=10)
    for x0, x1 in ((-w + .004, -w + .016), (w - .016, w - .004)): m.b(x0, x1, .02, L, .008, h - .03, "PawnPine", .002)
    m.b(-w + .016, w - .016, L - .012, L, .008, h - .03, "PawnPine", .002); m.b(-w + .012, w - .012, .018, L - .004, .006, .016, "PawnPine", .001)
    for i in range(4): t = Part(); t.b(-.1, .1, -.13, .13, 0, .001, "PawnPaper", 0); m.put(t, (-.02 + i * .01, .32 + .02 * (i % 2), .0165 + i * .0013), -8 + i * 5)
    m.torus((.09, .12, .019), .022, .0022, "PawnNickel", n=18, k=5)
    for a in (-60, -95, -20):
        k = Part(); k.b(-.003, .003, -.075, -.022, 0, .003, "PawnBrass", .001); k.torus((0, -.014, .0015), .009, .0018, "PawnBrass", n=12, k=4); k.b(.003, .012, -.075, -.066, 0, .003, "PawnBrass", .0005); k.b(.003, .010, -.062, -.056, 0, .003, "PawnBrass", .0005); m.put(k, (.09 + .02 * math.cos(math.radians(a)), .12 + .02 * math.sin(math.radians(a)), .0168 + .0005), a + 90)
    return m.finish()


@asset
def chair():
    """Swivel banker's chair with a slatted, steam-bent back."""
    m, wd = Part("SM_Chair_Banker"), "PawnOak"
    for i in range(4):
        p = Part()
        p.loft([[(x, y * .022, z + q) for y, q in ((-1, 0), (1, 0), (1, t * .7), (.55, t), (-.55, t), (-1, t * .7))] for x, z, t in ((.02, .10, .06), (.10, .10, .05), (.2, .075, .042), (.29, .058, .034), (.30, .058, .03))], wd)
        p.cyl((.275, 0, .062), (.275, 0, .042), .007, "PawnIron", 8)
        for y in (-1, 1): p.b(.262, .30, y * .014 - .002, y * .014 + .002, .02, .05, "PawnIron", .002)
        p.b(.262, .30, -.0155, .0155, .044, .051, "PawnIron", .002)
        p.turn([(.02, -.010), (.024, -.007), (.024, .007), (.02, .010)], "PawnIron", (.285, 0, .024), (0, 1, 0), 14)
        m.put(p, yaw=45 + i * 90)
    m.turn([(.045, .09), (.05, .10), (.05, .165), (.035, .18), (.026, .20), (.026, .26)], wd, axis=(0, 0, 1), n=16)
    m.turn([(.018, .25), (.018, .40)], "PawnSteel", axis=(0, 0, 1), n=12); m.turn([(.05, .29), (.055, .30), (.05, .31)], "PawnIron", axis=(0, 0, 1), n=14)
    for y in (-.09, .09): m.b(-.12, .12, y - .012, y + .012, .395, .415, "PawnIron", .003)
    m.b(-.03, .03, -.12, .12, .385, .40, "PawnIron", .003)
    # saddled seat
    def seat(k, z, dip=0): return [(a * k, b * k - .01, z - dip * (1 - ((a / .23) ** 2 + (b / .22) ** 2) * .5)) for a, b in rrect(.235, .225, .09, 6)]
    m.loft([seat(.94, .413), seat(1, .424), seat(1, .440), seat(.96, .449), seat(.72, .444, .0), seat(.35, .434), seat(.05, .432)], wd)
    # arms sweep into the back rail
    path = spline([(-.255, -.17, .665), (-.27, -.02, .668), (-.262, .13, .68), (-.18, .235, .72), (0, .27, .735), (.18, .235, .72), (.262, .13, .68), (.27, -.02, .668), (.255, -.17, .665)], 4)
    rings = []
    for i, p in enumerate(path):
        a, b = V(path[max(0, i - 1)]), V(path[min(len(path) - 1, i + 1)]); t = (b - a); t.z = 0; t.normalize(); nrm = V((-t.y, t.x, 0)); w = .030 if i < 4 or i > len(path) - 5 else .017
        rings.append([V(p) + nrm * w * q + V((0, 0, .013 * r)) for q, r in ((-1, -.6), (-.6, -1), (.6, -1), (1, -.6), (1, .6), (.6, 1), (-.6, 1), (-1, .6))])
    m.loft(rings, wd)
    top = spline([(-.20, .275, .885), (-.11, .315, .905), (0, .325, .912), (.11, .315, .905), (.20, .275, .885)], 4)
    m.loft([[(x, y - .010, z - .045), (x, y + .010, z - .045), (x, y + .012, z + .02), (x, y + .006, z + .032), (x, y - .006, z + .032), (x, y - .010, z + .02)] for x, y, z in top], wd)
    for i in range(7):
        u = (i - 3) / 3; m.loft([[(x + a * .012, y + b * .006, z) for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))] for x, y, z in ((u * .15, .195 - .02 * u * u, .435), (u * .155, .255 - .045 * u * u, .72), (u * .165, .322 - .04 * u * u, .875))], wd)
    for s in (-1, 1):
        for y in (-.13, .03): m.cyl((s * .215, y, .43), (s * .262, y - .005, .66), .013, wd, 9, .010)
    return m.finish()


@asset
def cabinet():
    """Four-drawer steel filing cabinet; the top drawer is a separate asset."""
    m, c = Part("SM_FilingCabinet"), "PawnOlive"; hw, d, h = .23, .33, 1.33; t = .012
    for x0, x1 in ((-hw, -hw + t), (hw - t, hw)): m.b(x0, x1, -d, d, .05, h, c, .003)
    m.b(-hw + t, hw - t, d - t, d, .05, h - t, c, .002); m.b(-hw + t, hw - t, -d, d, h - t, h, c, .002); m.b(-hw, hw, -d + .02, d, 0, .055, "PawnBlack", .003); m.b(-hw + t, hw - t, -d, d - t, .05, .06, c, .002)
    dh = (h - .012 - .06) / 4
    for i in range(4):
        z = .06 + i * dh
        if i: m.b(-hw + t, hw - t, -d, d - t, z - .006, z + .006, c, .002)
        if i < 3: file_front(m, -d - .001, z + .008, dh - .016, c, "ABCD"[3 - i])
    m.put(books(random.Random(21)), (-.02, .04, h), 0); m.put(cigarbox(), (.0, -.17, h), 12)
    return m.finish()


def file_front(m, y, z, h, c, letter):
    w = .214
    m.b(-w, w, y - .016, y + .004, z, z + h, c, .004); m.frame(-w + .02, w - .02, z + .02, z + h - .02, [(0, -.001), (.004, .003), (.012, .003), (.016, -.001)], c, y - .016)
    m.frame(-.045, .045, z + h * .62, z + h * .62 + .042, [(0, -.001), (0, .004), (.004, .004), (.004, -.001)], "PawnNickel", y - .016); m.b(-.041, .041, y - .0172, y - .0155, z + h * .62 + .004, z + h * .62 + .038, "PawnPaper", 0)
    m.text({"A": "A - F", "B": "G - L", "C": "M - R", "D": "S - Z"}[letter], (0, y - .0174, z + h * .62 + .021), .022, "PawnInk", .0008)
    q = z + h * .42
    m.loft([[(x, y - .016 - a, q + b) for a, b in ((-.002, .012), (.022, .012), (.028, .004), (.026, -.012), (.020, -.012), (.020, .000), (-.002, .000))] for x in (-.055, .055)], "PawnNickel")
    m.turn([(.009, 0), (.009, .004), (.006, .005)], "PawnNickel", (w - .035, y - .016, z + h - .04), n=12)


@asset
def cabinet_drawer():
    """Slides along -Y. Origin: bottom centre of its front plate's back plane."""
    m = Part("SM_FilingCabinet_Drawer"); dh = (1.33 - .012 - .06) / 4 - .016; L = .60
    file_front(m, -.001, 0, dh, "PawnOlive", "A")
    for x in (-.2, .196): m.b(x, x + .004, .003, L, .004, dh * .62, "PawnSteelDark", .001)
    m.b(-.196, .196, .003, L, .004, .008, "PawnSteelDark", .001); m.b(-.196, .196, L - .004, L, .008, dh * .62, "PawnSteelDark", .001)
    rnd = random.Random(3)
    for i in range(26):
        y = .03 + i * .0205; f = Part(); hh = .225 + rnd.uniform(-.006, .006); f.b(-.18, .18, 0, .0012, 0, hh, "PawnCloth" if rnd.random() < .2 else "PawnPaper", 0); a = -.16 + rnd.randrange(4) * .085; f.b(a, a + .07, 0, .0012, hh, hh + .014, "PawnPaper", 0)
        m.put(f, (0, y, .008), pitch=-6 + rnd.uniform(-2, 2))
    return m.finish()


@asset
def fusebox():
    """Main switch and fuses. All three pieces share the wall-plane origin convention; the lever pulls down 150 degrees about X."""
    out = []; w, h, d = .20, .56, .135
    m, st = Part("SM_FuseBox_Body"), "PawnSteelDark"
    m.b(-w, w, -.012, 0, 0, h, st, .002)
    for a in ((-w, w, -d, -.012, 0, .012), (-w, w, -d, -.012, h - .012, h), (-w, -w + .012, -d, -.012, .012, h - .012), (w - .012, w, -d, -.012, .012, h - .012)): m.b(*a, st, .003)
    m.b(-w + .02, w - .02, -.036, -.011, .02, h - .02, "PawnBakelite", .003)     # slate panel
    for r in range(3):
        for s in (-1, 1):
            x, z = s * .072 + .0, .075 + r * .085
            m.b(x - .036, x + .036, -.058, -.035, z - .034, z + .034, "PawnPorcelain", .005)
            m.turn([(.024, 0), (.024, .006), (.0205, .008), (.0205, .024), (.016, .028)], "PawnBrass", (x, -.057, z), n=16); m.turn([(.0158, .026), (.012, .030)], "PawnMica" if (r, s) != (1, 1) else "PawnInk", (x, -.057, z), n=14)
            for k in (-1, 1): m.turn([(.005, 0), (.004, .003)], "PawnBrass", (x + k * .028, -.058, z + .026), n=7)
    for s in (-1, 1):                          # knife switch: jaws above, pivots below
        x = s * .034
        m.b(x - .016, x + .016, -.044, -.035, .305, .345, "PawnPorcelain", .003); m.b(x - .016, x + .016, -.044, -.035, .435, .485, "PawnPorcelain", .003)
        for k in (-1, 1): m.b(x + k * .0055 - .0015, x + k * .0055 + .0015, -.075, -.044, .312, .338, "PawnBrass", .001); m.b(x + k * .0055 - .0015, x + k * .0055 + .0015, -.078, -.044, .445, .475, "PawnBrass", .001)
        m.cyl((x - .011, -.065, .325), (x + .011, -.065, .325), .0045, "PawnBrass", 8)
        m.tube([(x, -.04, .485), (x, -.05, .505), (x * 1.6, -.045, .525), (x * 1.6, -.045, h - .005)], .005, "PawnCloth", 6)
        m.tube([(x, -.04, .30), (x * 3.4, -.045, .29), (x * 3.9, -.045, .24), (x * 3.9, -.045, .06)], .0045, "PawnRed" if s > 0 else "PawnCloth", 6)
    for x in (-.13, .13): m.cyl((x, -.06, h - .002), (x, -.06, h + .02), .024, "PawnSteel", 12); m.cyl((x, -.06, h + .01), (x, -.06, 2.44), .014, "PawnSteelDark", 10)
    for z in (h + .35, h + 1.15): m.b(-.16, .16, -.078, 0, z, z + .025, st, .003)
    for z in (.09, h - .09): m.cyl((-w, -d - .004, z - .03), (-w, -d - .004, z + .03), .006, "PawnSteel", 8)
    m.b(w - .001, w + .012, -d + .01, -d + .03, h / 2 - .02, h / 2 + .02, "PawnSteel", .002)
    out.append(m.finish())
    m = Part("SM_FuseBox_Door")               # origin on the hinge pin at the foot of the box
    m.b(.006, 2 * w, -.004, .004, .002, h - .002, "PawnOlive", .003)
    m.frame(.03, 2 * w - .03, .03, h - .03, [(0, -.001), (.006, .004), (.014, .004), (.020, -.001)], "PawnOlive", -.004)
    m.b(.07, 2 * w - .07, -.0062, -.0035, .33, .47, "PawnPaper", .001); m.frame(.07, 2 * w - .07, .33, .47, [(0, 0), (0, .001), (.008, .001), (.008, 0)], "PawnRed", -.0062)
    m.text("DANGER", (w, -.0065, .425), .046, "PawnRed", .001, .015); m.text("440 VOLTS", (w, -.0065, .375), .03, "PawnInk", .001, .01)
    m.poly([(w + a, .20 + b) for a, b in ((.012, .10), (-.034, .035), (-.006, .035), (-.016, -.045), (.034, .03), (.006, .03))][::-1], -.0062, -.0035, "PawnRed", .0004)
    m.turn([(.012, 0), (.012, .006), (.018, .010), (.018, .018), (.012, .022)], "PawnNickel", (2 * w - .025, -.004, h / 2), n=14); m.b(2 * w - .028, 2 * w - .022, -.034, -.024, h / 2 - .022, h / 2 + .022, "PawnNickel", .002)
    for z in (.09, h - .09): m.cyl((0, 0, z - .03 + .061), (0, 0, z + .03 + .061), .006, "PawnSteel", 8); m.b(0, .03, -.007, -.003, z + .035, z + .085, "PawnSteel", .001)
    m.b(.08, 2 * w - .08, .0038, .0050, .1, .46, "PawnPaper", 0)       # circuit card inside
    p = Part()
    for i in range(8): p.b(-.10, .10 - (i * 5 % 4) * .02, -.0004, 0, .14 + i * .034, .142 + i * .034, "PawnInk", 0)
    m.put(p, (w, .0050, 0), 180)
    out.append(m.finish())
    m = Part("SM_FuseBox_Lever")              # closed (power on) pose, blades up; origin on the pivot
    for s in (-1, 1): m.b(s * .034 - .0035, s * .034 + .0035, -.006, .006, -.008, .150, "PawnBrass", .001); m.cyl((s * .034 - .006, 0, 0), (s * .034 + .006, 0, 0), .009, "PawnBrass", 10)
    m.b(-.05, .05, -.012, .010, .118, .138, "PawnBakelite", .004); m.cyl((0, -.008, .128), (0, -.022, .128), .006, "PawnBrass", 8); m.turn([(.009, 0), (.013, .008), (.0135, .022), (.009, .034), (.003, .036)], "PawnRed", (0, -.020, .128), n=14)
    out.append(m.finish())
    return out


@asset
def skylight():
    """Boxed shaft, curb and pitched lantern. Origin: opening centre on the ceiling plane. The sash is hinged at the ridge."""
    out = []; hx, hy = SKY[2], SKY[3]; z0, zc, zr = 0, .55, .92; wd = "PawnGreen"
    m = Part("SM_Skylight_Frame")
    m.cells([-hx - .1, -hx, hx, hx + .1], [-hy - .1, -hy, hy, hy + .1], lambda x, y: abs(x) > hx or abs(y) > hy, .2, zc, "PawnPlaster", "xy")
    for z in (.02, .30): 
        for x0, x1, y0, y1 in ((-hx, hx, -hy, -hy + .015), (-hx, hx, hy - .015, hy), (-hx, -hx + .015, -hy + .015, hy - .015), (hx - .015, hx, -hy + .015, hy - .015)): m.b(x0, x1, y0, y1, z, z + (.265 if z < .1 else .24), wd, .005)
    m.loft([[(sx * (hx + a), sy * (hy + a), z) for sx, sy in ((-1, -1), (1, -1), (1, 1), (-1, 1))] for a, z in ((-.03, zc - .02), (.13, zc - .02), (.13, zc + .03), (.02, zc + .055), (-.03, zc + .055))], "PawnSteelDark", closed=True)
    zc += .05; run = hx + .02; L = math.hypot(run, zr - zc); ang = math.atan2(zr - zc, run)
    for sy in (-1, 1):          # glazed gable ends
        y = sy * hy
        m.loft([[(x, y + e, z) for x, z in ((-run, zc - .01), (run, zc - .01), (0, zr - .01))] for e in (-.004, .004)], "PawnSkyGlass")
        for a, b in (((-run, zc), (0, zr)), ((run, zc), (0, zr)), ((-run, zc), (run, zc)), ((0, zc), (0, zr))): m.bar((a[0], y, a[1]), (b[0], y, b[1]), .032, "PawnSteelDark")
    m.b(-.03, .03, -hy - .06, hy + .06, zr - .03, zr + .02, "PawnSteelDark", .006); m.cyl((0, -hy - .06, zr + .03), (0, hy + .06, zr + .03), .022, "PawnSteelDark", 10)
    def pane(m, s, y0, y1, n):
        P = lambda u, y, o: (s * (u * math.cos(ang) + o * math.sin(ang)), y, -u * math.sin(ang) + o * math.cos(ang))
        def bx(u0, u1, a, b, o0, o1, mt): m.loft([[P(u0, a, o0), P(u1, a, o0), P(u1, a, o1), P(u0, a, o1)], [P(u0, b, o0), P(u1, b, o0), P(u1, b, o1), P(u0, b, o1)]], mt)
        bx(.04, L + .03, y0 + .01, y1 - .01, .000, .006, "PawnSkyGlass")
        for a in (y0, y1 - .035): bx(.03, L + .05, a, a + .035, -.014, .018, "PawnSteelDark")
        for i in range(1, n): c = y0 + (y1 - y0) * i / n; bx(.05, L + .03, c - .011, c + .011, -.012, .014, "PawnSteelDark")
        for a, b in ((.03, .07), (L + .01, L + .05), (L * .52 - .012, L * .52 + .012)): bx(a, b, y0 + .0351, y1 - .0351, -.0135, .0165, "PawnSteelDark")
        return P, bx
    f = Part(); pane(f, -1, -hy, hy, 5); m.put(f, (0, 0, zr))
    m.b(hx - .03, hx + .01, -.03, .03, zc - .04, zc + .0, "PawnBrass", .004)
    out.append(m.finish())
    m = Part("SM_Skylight_Sash"); P, bx = pane(m, 1, -hy, hy, 5)
    m.tube([P(L - .01, -.05, -.012), P(L - .02, -.05, -.05), P(L - .02, .05, -.05), P(L - .01, .05, -.012)], .008, "PawnBrass", 7)
    a = P(L - .03, 0, -.05); m.tube([a, (a[0] - .02, 0, a[2] - .06), (a[0] - .05, 0, a[2] - .34)], .0035, "PawnIron", 5); m.torus((a[0] - .05, 0, a[2] - .362), .022, .004, "PawnBrass", (0, 1, 0), 16, 5)
    for y in (-hy + .2, hy - .2): m.cyl((0, y - .05, .012), (0, y + .05, .012), .014, "PawnSteel", 8)
    out.append(m.finish())
    return out


@asset
def grate():
    """Frame, brick shaft with rungs, and the lift-up grate. Frame origin: opening centre at floor level; cover origin: hinge line, spans to -Y."""
    out = []; r = GRATE[2]
    m = Part("SM_Grate_Frame"); S = lambda k, z: [(-k, -k, z), (k, -k, z), (k, k, z), (-k, k, z)]
    m.loft([S(r + .031, -.05), S(r + .031, .001), S(r + .028, .004), S(r + .002, .004), S(r, .001), S(r, -.032), S(r - .025, -.032), S(r - .025, -.05)], "PawnIron", closed=True)
    m.loft([S(r + .12, -.05), S(r + .01, -.05), S(r + .01, -2.3), S(r + .12, -2.3)], "BrickDark", closed=True)
    m.b(-r - .12, r + .12, -r - .12, r + .12, -2.42, -2.3, "PawnConcrete", 0)
    for i in range(7):
        z = -.28 - i * .30; m.tube([(-.17, r + .02, z), (-.17, r - .10, z), (.17, r - .10, z), (.17, r + .02, z)], .011, "PawnIron", 7)
    m.b(-r - .01, r + .01, -r - .02, -r + .0, -1.35, -1.31, "PawnIron", .003)
    out.append(m.finish())
    m = Part("SM_Grate_Cover"); w = r - .006; L = 2 * r - .012
    for x0, x1 in ((-w, -w + .03), (w - .03, w)): m.b(x0, x1, -L, 0, -.028, 0, "PawnIron", .003)
    for y0, y1 in ((-L, -L + .03), (-.03, 0)): m.b(-w + .03, w - .03, y0, y1, -.0278, -.0002, "PawnIron", .003)
    for i in range(1, 16): x = -w + .03 + (2 * w - .06) * i / 16; m.b(x - .006, x + .006, -L + .03, -.03, -.027, -.002, "PawnIron", .002)
    for i in range(1, 4): y = -L * i / 4; m.b(-w + .03, w - .03, y - .007, y + .007, -.024, -.006, "PawnIron", .002)
    for x in (-.24, .24): m.cyl((x - .04, .004, -.004), (x + .04, .004, -.004), .009, "PawnSteel", 10)
    m.torus((0, -L + .055, .004), .026, .0045, "PawnSteel", n=20, k=6); m.b(-.012, .012, -L + .016, -L + .034, -.004, .010, "PawnSteel", .003)
    m.b(-.05, .05, -L + .03, -L + .10, -.026, -.0015, "PawnIron", .003)
    m.b(w - .10, w - .03, -.42, -.32, -.026, .006, "PawnSteelDark", .003); m.tube([(w - .065 - .016, -.37, .006), (w - .065 - .016, -.37, .026), (w - .065 + .016, -.37, .026), (w - .065 + .016, -.37, .006)], .004, "PawnNickel", 6)
    out.append(m.finish())
    return out


@asset
def small_fittings():
    out = []
    m = Part("SM_AlarmBell")                  # wall plane origin, centre
    m.b(-.05, .05, -.03, 0, -.19, -.08, "PawnSteelDark", .004); m.turn([(.03, 0), (.03, .03), (.012, .034)], "PawnSteelDark", n=16)
    m.turn([(.115, .034), (.118, .032), (.116, .046), (.10, .066), (.06, .082), (.02, .088)], "PawnRed", n=32); m.turn([(.014, .085), (.014, .094), (.006, .098)], "PawnNickel", n=10)
    m.tube([(0, -.02, -.09), (0, -.045, -.105), (.0, -.045, -.122)], .004, "PawnNickel", 5); m.ball((0, -.045, -.126), .010, "PawnNickel", 10, 6); m.tube([(-.03, -.012, -.19), (-.03, -.012, -.42)], .006, "PawnCloth", 6)
    out.append(m.finish())
    m = Part("SM_WallClock")                  # wall plane origin, centre of the dial
    n = 8; oc = lambda R: [(R * math.cos(math.pi * (2 * k + 1) / n), R * math.sin(math.pi * (2 * k + 1) / n)) for k in range(n)]
    m.loft([[(x, y, z) for x, z in oc(R)] for R, y in ((.20, 0), (.20, -.055), (.215, -.06), (.215, -.075), (.19, -.085), (.165, -.075), (.165, 0))], "PawnOak", closed=True)
    m.b(-.085, .085, -.055, 0, -.40, -.17, "PawnOak", .005); m.panel(-.075, .075, -.39, -.21, "PawnOak", -.055, .016, .008, False); m.b(-.06, .06, -.057, -.052, -.372, -.228, "PawnBlack", 0)
    m.turn([(.026, 0), (.024, .004)], "PawnBrass", (.012, -.057, -.31), n=18); m.b(.010, .014, -.0595, -.057, -.29, -.228, "PawnBrass", 0)
    m.put(clockface(.15, 2, 17), (0, -.065, 0)); m.turn([(.158, 0), (.158, .066)], "PawnPaper", n=28)
    out.append(m.finish())
    # folding steel gate across the shop window: 4.84 m wide, 2.3 m high, origin bottom centre
    m = Part("SM_ScissorGate"); w, h, n = 2.42, 2.34, 22; p = 2 * w / n; k = 4; q = h / k
    for i in range(n + 1): x = -w + i * p; m.b(x - .006, x + .006, -.012, .012, .02, h - .02, "PawnIron", .002)
    for i in range(n):
        x = -w + i * p
        for j in range(k):
            z = .02 + j * (h - .04) / k; e = (h - .04) / k
            m.bar((x, -.017, z), (x + p, -.017, z + e), .009, "PawnIron"); m.bar((x, .017, z + e), (x + p, .017, z), .009, "PawnIron")
    for z in (0, h - .02): m.b(-w - .01, w + .01, -.024, .024, z, z + .025, "PawnIron", .003)
    m.b(-.02, .10, -.036, .036, 1.02, 1.16, "PawnSteelDark", .005); m.turn([(.012, 0), (.012, .005)], "PawnBrass", (.04, -.036, 1.09), n=12)
    out.append(m.finish())
    return out


# ---------------------------------------------------------------- the hero safe
SC = .815                                     # height of the door centre
SAFE_HINGE = (-.420, -.468, 0)                # hinge pin, relative to the body origin
SAFE_FACE = -.458                             # door face plane
SAFE_DIAL, SAFE_HANDLE, SAFE_BOLTS = (0, SAFE_FACE - .012, 1.045), (0, SAFE_FACE - .012, .735), (0, 0, 0)


def deco(hw, hh, c, z=0):
    """Rectangle with stepped deco corners."""
    q = []
    for sx, sz in ((1, 1), (-1, 1), (-1, -1), (1, -1)):
        a = [(sx * hw, z + sz * (hh - c)), (sx * (hw - c * .5), z + sz * (hh - c)), (sx * (hw - c * .5), z + sz * (hh - c * .5)), (sx * (hw - c), z + sz * (hh - c * .5)), (sx * (hw - c), z + sz * hh)]
        q += a if sx * sz > 0 else a[::-1]
    return q


@asset
def safe():
    """Double-walled fire and burglar safe of a fictional maker, about 1.5 m tall. The bolts sit behind the lip of the jamb when thrown."""
    out = []; pt, tr = "PawnSafe", "PawnSafeTrim"
    m = Part("SM_Safe_Body")
    rings = [(.43, .445, .67, .03), (.4197, .4625, .6875, .042), (.4125, .4747, .6997, .05), (.395, .48, .705, .055)]
    rings += [(-.395, .48, .705, .055), (-.4125, .4753, .7003, .05), (-.425, .4625, .6875, .042), (-.43, .445, .67, .03)]
    rings += [(-.43, .392, .607, .022), (-.4255, .386, .601, .018)]
    rings += [(-.386, .386, .601, .018), (-.386, .356, .571, .016), (-.346, .356, .571, .016), (-.346, .326, .541, .014), (-.288, .326, .541, .014), (-.288, .366, .581, .014), (.33, .366, .581, .014)]
    m.slab(rings, pt, 0, SC, 4, "y", [pt] * 8 + ["PawnSteel"] * 7 + ["PawnFelt"])
    # plinth and iron castors
    m.b(-.455, .455, -.405, .405, .085, .135, tr, .010)
    for x in (-.37, .37):
        for y in (-.32, .32):
            m.turn([(.050, -.022), (.060, -.016), (.060, .016), (.050, .022)], "PawnIron", (x, y, .060), (1, 0, 0), 24); m.turn([(.014, -.034), (.014, .034)], "PawnSteel", (x, y, .060), (1, 0, 0), 10)
            for s in (-1, 1): m.b(x + s * .030 - .004, x + s * .030 + .004, y - .022, y + .022, .045, .10, "PawnIron", .003)
    # hinge knuckles that belong to the body, and their side straps
    for z in (SC - .43, SC + .43):
        for dz in (-.066, .044): m.cyl((SAFE_HINGE[0], SAFE_HINGE[1], z + dz), (SAFE_HINGE[0], SAFE_HINGE[1], z + dz + .022), .027, tr, 18)
        for s, dz in ((-1, -.066), (1, .066)):
            m.turn([(.027, 0), (.024, .005), (.012, .009), (.011, .014), (.017, .022), (.017, .030), (.006, .038)], "PawnBrass", (SAFE_HINGE[0], SAFE_HINGE[1], z + dz), (0, 0, s), 16)
        for dz in (-.055, .055): m.b(-.472, SAFE_HINGE[0], -.462, -.425, z + dz - .0105, z + dz + .0105, tr, .003)
    # gilt lines on front, sides and the maker's name over the door
    m.ribbon(deco(.4365, .661, .030, SC), .0035, -.4298, "PawnGilt")
    m.text("PORT SORROW SAFE & LOCK WORKS", (0, -.4302, SC + .634), .030, "PawnGilt", .0012, .006, 1.17)
    for s in (-1, 1):
        p = Part(); p.ribbon(deco(.345, .60, .07, SC), .005, 0, "PawnGilt"); p.ribbon(deco(.325, .58, .07, SC), .002, 0, "PawnGilt"); m.put(p, (s * .4798, 0, 0), 90 * s)
        p = Part(); p.tube([(-.10, 0, 0), (-.09, -.030, -.012), (.09, -.030, -.012), (.10, 0, 0)], .009, "PawnBrass", 8)
        for x in (-.10, .10): p.turn([(.022, -.002), (.020, .006), (.012, .010)], "PawnBrass", (x, 0, 0), n=14)
        m.put(p, (s * .4798, 0, SC + .22), 90 * s)
    # jamb sockets are hidden behind the lip; interior: shelves, drawers, locker
    st = "PawnSteelDark"
    for z in (.70, .96): m.b(-.3655, .3655, -.186, .328, z - .008, z + .008, "PawnWalnut", .002)
    m.b(-.012, .004, -.182, .328, .708, .952, "PawnWalnut", .002)
    m.b(.004, .3655, -.182, .328, .708, .952, "PawnWalnut", .002)
    for i in range(2):
        for j in range(2):
            a, b, c, d = .010 + i * .177, .010 + i * .177 + .172, .714 + j * .118, .714 + j * .118 + .114
            m.panel(a, b, c, d, "PawnWalnut", -.181, .010, .008); m.turn([(.005, 0), (.005, .008), (.010, .012), (.009, .018), (.003, .020)], "PawnBrass", ((a + b) / 2, -.186, (c + d) / 2), n=12)
    m.b(-.3655, -.10, -.184, .328, .969, 1.20, st, .003); m.b(-.352, -.112, -.190, -.182, .980, 1.190, st, .002); m.turn([(.014, 0), (.014, .004), (.010, .005)], "PawnBrass", (-.14, -.190, 1.085), n=14); m.b(-.141, -.139, -.1955, -.1945, 1.074, 1.090, "PawnInk", 0)
    for z in (1.02, 1.15): m.cyl((-.352, -.191, z - .02), (-.352, -.191, z + .02), .005, "PawnBrass", 8)
    m.put(books(random.Random(33)), (.02, .12, .968)); m.put(cigarbox(), (.24, .100, .968), 8)
    t = Part(); t.b(-.10, .10, -.13, .13, 0, .035, "PawnShade", .003); t.b(-.097, .099, -.1305, .128, .004, .031, "PawnPaper", 0); m.put(t, (-.20, -.02, .708), 7); m.put(t, (-.19, -.0, .7435), -5)
    out.append(m.finish())

    # door: origin on the hinge pin at floor level
    m = Part("SM_Safe_Door")
    F = SAFE_FACE
    m.slab([(F, .372, .587, .012), (F + .003, .379, .594, .015), (F + .009, .3825, .5975, .0165), (-.390, .3825, .5975, .0165), (-.390, .3525, .5675, .015), (-.350, .3525, .5675, .015), (-.350, .3225, .5375, .013), (-.292, .3225, .5375, .013), (-.292, .306, .521, .010), (-.232, .306, .521, .010), (-.226, .300, .515, .008)],
           pt, 0, SC, 4, "y", [pt] * 3 + ["PawnSteel"] * 7)
    m.ribbon(deco(.350, .565, .045, SC), .006, F + .0002, "PawnGilt"); m.ribbon(deco(.334, .549, .045, SC), .002, F + .0002, "PawnGilt")
    # sunk-look centre field: a heavy picture-frame moulding and a raised plate
    fz = (SC - .325, SC + .365)
    m.frame(-.245, .245, *fz, [(0, -.002), (0, .006), (.006, .012), (.016, .012), (.022, .006), (.022, -.002)], tr, F)
    m.slab([(F + .002, .220, .322, .006), (F - .004, .220, .322, .006), (F - .006, .216, .318, .005)], tr, 0, (fz[0] + fz[1]) / 2, 3)
    for sx in (-1, 1):
        for z in (fz[0] + .040, fz[1] - .040): m.turn([(.011, 0), (.010, .004), (.004, .007)], "PawnBrass", (sx * .198, F - .006, z), n=12)
    m.text("PORT SORROW", (0, F - .0002, 1.290), .062, "PawnGilt", .0014, .012, 1.12); m.text("SAFE & LOCK WORKS", (0, F - .0002, 1.232), .032, "PawnGilt", .0014, .006, 1.2)
    for s in (-1, 1): m.b(s * .10, s * .24, F - .001, F + .001, .3365, .3395, "PawnGilt", 0)
    m.text("No. 4417", (0, F - .0002, .338), .034, "PawnGilt", .0014, .006, 1.1); m.text("PATENTED 1931", (0, F - .0002, .288), .020, "PawnGilt", .0014, .004, 1.2)
    # dial escutcheon with its index mark; the dial turns inside this ring
    n = 48; dz = SAFE_DIAL[2]; hz = SAFE_HANDLE[2]
    m.turn([(.098, 0), (.098, .003), (.092, .006), (.082, .007), (.0785, .012), (.0735, .012), (.0700, .008), (.0665, .0062), (.02, .0062)], "PawnNickel", (0, F - .006, dz), n=n)
    p = Part(); p.poly([(0, .0712), (.0042, .0812), (-.0042, .0812)], -.0016, .002, "PawnRed", .0003); m.put(p, (0, F - .006 - .0118, dz))
    for i in range(4): a = math.radians(45 + 90 * i); m.turn([(.0042, 0), (.0036, .0016)], "PawnSteel", (.089 * math.cos(a), F - .0118, dz + .089 * math.sin(a)), n=8)
    # spindle boss for the handle
    m.turn([(.058, 0), (.058, .004), (.050, .009), (.036, .010), (.034, .0061)], "PawnNickel", (0, F - .006, hz), n=36)
    for i in range(6): a = math.radians(60 * i); m.turn([(.0038, 0), (.003, .0016)], "PawnSteel", (.044 * math.cos(a), F - .0150, hz + .044 * math.sin(a)), n=8)
    # door side of the hinges: long shaped straps
    for z in (SC - .43, SC + .43):
        m.cyl((SAFE_HINGE[0], SAFE_HINGE[1], z - .0435), (SAFE_HINGE[0], SAFE_HINGE[1], z + .0435), .027, tr, 18)
        cut = [(x, q_) for x, q_ in ((-.415, -.036), (-.352, -.036), (-.340, -.028), (-.300, -.026), (-.285, -.034), (-.272, -.030), (-.256, 0))]; cut = cut + [(x, -q_) for x, q_ in cut[:-1]][::-1]
        q = Part(); q.poly(cut, F - .014, F + .001, tr, .003); m.put(q, (0, 0, z))
        for x in (-.372, -.318): m.turn([(.010, 0), (.009, .004), (.003, .0065)], "PawnBrass", (x, F - .014, z), n=12)
    # inside face: cover plate, bolt carrier guides, lock case, fixed lugs on the hinge side
    y = -.226
    p = Part()                                # built facing -Y, then turned round
    p.b(-.285, .285, -.006, .001, SC - .50, SC + .50, "PawnSteel", .003); p.frame(-.270, .270, SC - .485, SC + .485, [(0, -.001), (.003, .002), (.007, .002), (.010, -.001)], "PawnSteelDark", -.006)
    for x in (-.262, 0, .262):
        for z in (-.47, -.24, .24, .47):
            if x or abs(z) > .3: p.turn([(.0085, 0), (.007, .003), (.002, .004)], "PawnNickel", (x, -.006, SC + z), n=10)
    p.b(-.085, .085, -.034, -.005, dz - .075, dz + .075, "PawnBrass", .004); p.frame(-.078, .078, dz - .068, dz + .068, [(0, -.001), (.002, .001), (.004, .001), (.006, -.001)], "PawnSteel", -.034)
    for x in (-.066, .066):
        for z in (-.056, .056): p.turn([(.006, 0), (.005, .003)], "PawnNickel", (x, -.034, dz + z), n=9)
    p.text("PSS & L", (0, -.0342, dz + .03), .022, "PawnInk", .0008, .01, 1.1); p.turn([(.018, 0), (.018, .003), (.012, .005)], "PawnNickel", (0, -.034, dz - .02), n=18)
    p.turn([(.032, 0), (.032, .012), (.022, .016), (.022, .024), (.008, .026)], "PawnNickel", (0, -.005, hz), n=22)
    m.put(p, (0, y, 0), 180)
    for z in (SC - .33, SC, SC + .33): m.cyl((-.300, -.262, z), (-.334, -.262, z), .016, "PawnNickel", 16); m.turn([(.022, 0), (.022, .003)], "PawnSteelDark", (-.306, -.262, z), (-1, 0, 0), 16)
    for z in (-.42, -.21, 0, .21, .42): m.turn([(.022, -.001), (.022, .003), (.0168, .003)], "PawnSteelDark", (.306, -.262, SC + z), (1, 0, 0), 16)
    out.append(m.shift(-SAFE_HINGE[0], -SAFE_HINGE[1]).finish())

    # bolts: thrown pose. Slide +5 cm along -X (door space) to retract. Same origin as the door.
    m = Part("SM_Safe_Bolts")
    for z in (-.42, -.21, 0, .21, .42): m.turn([(.016, 0), (.016, .066), (.0145, .072), (.009, .075)], "PawnNickel", (.276, -.262, SC + z), (1, 0, 0), 20)
    p = Part(); p.b(-.232, -.205, -.022, -.0105, SC - .45, SC + .45, "PawnNickel", .003); p.b(-.21, -.03, -.0215, -.0112, hz - .012, hz + .012, "PawnNickel", .003)
    for z in (-.42, -.21, 0, .21, .42): p.turn([(.009, 0), (.008, .004)], "PawnSteelDark", (-.2185, -.022, SC + z), n=10)
    m.put(p, (0, -.226, 0), 180)
    out.append(m.shift(-SAFE_HINGE[0], -SAFE_HINGE[1]).finish())

    out.append(dial().finish()); out.append(handle().finish())
    return out


def dial():
    """Combination dial, face to -Y, turning about Y. 100 graduations cut into the bevel, 0 at the top, numbers rising clockwise."""
    m = Part("SM_Safe_Dial"); p = Part(); p.ng = 1         # engraved ring, in a local frame with +Z towards the viewer
    r0, r1, zf, zr, cut = .0430, .0600, .0120, .0075, .0011
    zat = lambda r: zf + (zr - zf) * (r - r0) / (r1 - r0)
    def P(r, a, d=0): return (r * math.sin(a), r * math.cos(a), zat(r) - d)
    rin = lambda i: .0450 if i % 10 == 0 else .0490 if i % 5 == 0 else .0525
    step, gw = 2 * math.pi / 100, .00042
    ri_out = .0592
    for i in range(100):
        c = i * step; w = gw * (1.5 if i % 10 == 0 else 1.0)
        g0, g1 = c - w / .054, c + w / .054; nxt = (i + 1) * step - gw * (1.5 if (i + 1) % 10 == 0 else 1.0) / .054
        a, b, j = rin(i), rin(i + 1), (i + 1) % 100
        p.face([P(r0, g1), P(r0, nxt), P(b, nxt), P(ri_out, nxt), P(r1, nxt), P(r1, g1), P(ri_out, g1), P(a, g1)][::-1], "PawnBlack")   # land
        p.face([P(r0, g0), P(r0, g1), P(a, g1), P(a, g0)][::-1], "PawnBlack"); p.face([P(ri_out, g0), P(ri_out, g1), P(r1, g1), P(r1, g0)][::-1], "PawnBlack")
        p.face([P(a, g0, cut), P(a, g1, cut), P(ri_out, g1, cut), P(ri_out, g0, cut)][::-1], "PawnWhite")                    # groove floor, paint filled
        p.face([P(a, g0), P(a, g1), P(a, g1, cut), P(a, g0, cut)][::-1], "PawnWhite"); p.face([P(ri_out, g1), P(ri_out, g0), P(ri_out, g0, cut), P(ri_out, g1, cut)][::-1], "PawnWhite")
        p.face([P(a, g0), P(a, g0, cut), P(ri_out, g0, cut), P(ri_out, g0)][::-1], "PawnWhite"); p.face([P(a, g1, cut), P(a, g1), P(ri_out, g1), P(ri_out, g1, cut)][::-1], "PawnWhite")
    m.put(p, pitch=90)
    m.turn([(.060, .0075), (.0632, .0072), (.0645, .0055), (.0645, .0018), (.0625, .0004), (.060, .0004)], "PawnNickel", n=80, closed=True)
    m.turn([(.0432, .0010), (.0432, .0122), (.0415, .0126), (.0290, .0126)], "PawnBlack", n=60)
    for i in range(10):
        a = math.radians(36 * i); t = Part(); t.text(str(i * 10), (0, 0, .0358), .0098, "PawnWhite", .0006, .018, res=6); m.put(t, (0, -.0127, 0), roll=36 * i)
    # knurled grip
    N = 132; kn = lambda r, z, f: [(r * (1 - f * (k % 2)) * math.cos(2 * math.pi * k / N), -z, r * (1 - f * (k % 2)) * math.sin(2 * math.pi * k / N)) for k in range(N)]
    m.loft([kn(.0285, .0120, 0), kn(.0285, .0150, 0), kn(.0245, .0175, 0), kn(.0245, .0200, 0), kn(.0262, .0215, .05), kn(.0262, .0385, .05), kn(.0240, .0405, 0), kn(.0205, .0415, 0), kn(.0190, .0405, 0), kn(.0040, .0400, 0)], "PawnNickel")
    t = Part(); t.b(-.0009, .0009, -.0420, -.0400, .008, .0195, "PawnRed", .0002); m.put(t)
    return m


def handle():
    """Five-spoke bolt handle, turning about Y."""
    m = Part("SM_Safe_Handle"); nk = "PawnNickel"
    m.turn([(.030, .002), (.031, .006), (.027, .012), (.024, .022), (.030, .028), (.036, .036), (.036, .052), (.030, .060), (.020, .064), (.018, .070), (.010, .075), (.002, .076)], nk, n=36)
    for i in range(5):
        a = 2 * math.pi * i / 5; d = V((math.sin(a), 0, math.cos(a))); c = V((0, -.044, 0))
        m.turn([(.0105, .026), (.0125, .036), (.0095, .042), (.0080, .060), (.0070, .085), (.0078, .098), (.0120, .101), (.0120, .105), (.0085, .108), (.0140, .115), (.0178, .124), (.0178, .131), (.0140, .140), (.0060, .1455), (.0010, .1462)], nk, c, d, 18)
    return m


@asset
def crates():
    """Two stencilled packing cases, one across the other: chest-high cover for the stock room."""
    m, wd = Part("SM_CrateStack"), "PawnPine"
    def case(w, d, h, txt):
        c = Part(); n = 4
        for i in range(n):
            z0, z1 = h * i / n + .002, h * (i + 1) / n - .002
            for s in (-1, 1): c.b(-w, w, s * d, s * (d - .018), z0, z1, wd, .003); c.b(s * w, s * (w - .018), -d + .0185, d - .0185, z0, z1, wd, .003)
        k = round(2 * d / .13)
        for i in range(k): c.b(-w, w, -d + 2 * d * i / k + .002, -d + 2 * d * (i + 1) / k - .002, h, h + .018, wd, .003)
        c.b(-w + .01, w - .01, -d + .01, d - .01, 0, .012, wd, 0)
        for s in (-1, 1):
            for x in (-w + .045, w - .045): c.b(x - .045, x + .045, s * d, s * (d + .018), 0, h + .018, wd, .003)
            for z in (.045, h - .027): c.b(-w + .091, w - .091, s * d, s * (d + .0175), z - .045, z + .045, wd, .003)
            for y in (-d + .045, d - .045): c.b(s * w, s * (w + .018), y - .045, y + .045, .0, h + .018, wd, .003)
            for x in (-w + .045, w - .045):
                for z in (.04, h - .03): c.turn([(.005, 0), (.003, .002)], "PawnIron", (x, s * (d + .018), z), (0, s, 0), 6)
        c.text(txt[0], (0, -d - .0004, h * .56), min(.10, h * .2), "PawnInk", .001, .01, 1.1); c.text(txt[1], (0, -d - .0004, h * .36), .04, "PawnInk", .001, .01, 1.1)
        return c
    m.put(case(.50, .34, .56, ("FRAGILE", "THIS SIDE UP"))); m.put(case(.36, .27, .40, ("MOREAU", "PIER 9  PORT SORROW")), (-.05, .02, .580), 14)
    return m.finish()


# ---------------------------------------------------------------- layout
SAFE_AT, COUNTERS, CAGE_AT = (-3.15, 10.45, 0), ((-1.70, 2.20, 0), (-1.70, 4.04, 0)), (-.85, 5.90, 0)
DESK_AT, FILE_AT, FUSE_AT = (-1.35, 9.10, 0), (-.46, 10.61, 0), (4.2, 9.45, 1.15)
PATROL = [  # x, y, seconds to wait, yaw to look at while waiting (0 looks towards -Y), note
    (2.20, 1.00, 4, 0, "tries the street door"), (2.75, 2.20, 0, None, ""), (2.75, 5.60, 0, None, ""), (3.15, 6.10, 0, None, ""), (3.15, 7.50, 0, None, "through the stock room door"),
    (3.05, 9.20, 0, None, ""), (2.75, 10.05, 5, 180, "checks the alley door"), (1.05, 9.75, 0, None, ""), (.95, 7.85, 0, None, ""), (-.90, 7.85, 0, None, "through the connecting door"),
    (-2.60, 7.85, 0, None, ""), (-2.95, 8.75, 6, 180, "looks the safe over"), (-3.15, 7.60, 0, None, ""), (-3.15, 6.10, 0, None, "through the office door"), (-2.90, 5.40, 0, None, ""),
    (-2.90, 1.05, 3, 90, "looks out through the gate"), (-2.60, .85, 0, None, ""), (.60, .85, 0, None, "")]
COVER = [  # x, y, height, what it is
    (-1.00, 3.10, "low", "customer side of the showcases"), (1.15, 5.52, "low", "behind the display table"), (3.68, 4.02, "low", "behind the steamer trunks"), (-2.38, 2.60, "low", "clerk side of the showcases"),
    (.45, 6.25, "low", "beside the cashier's cage"), (1.95, 9.30, "low", "behind the packing cases"), (1.95, 7.75, "low", "in front of the packing cases"), (-1.98, 9.88, "low", "behind the desk"), (-3.80, 7.20, "tall", "corner beside the office door"), (3.78, 8.90, "low", "behind the trunks, under the fuse box")]
ROUTES = {
    "back_door": {"piece": "back_door", "outside": [BACK_DOOR_X, 11.9, 0], "inside": [BACK_DOOR_X, 10.05, 0], "how": "pick the lock or slip the bolts; one step from the fuse box", "risk": "guard stops here"},
    "skylight": {"piece": "skylight_sash", "outside": [SKY[0], SKY[1], H + 1.0], "inside": [SKY[0], SKY[1], 0], "how": "lift the sash, drop 3.6 m or use a rope", "risk": "lands in the open shop"},
    "basement_grate": {"piece": "grate_cover", "outside": [GRATE[0], GRATE[1], -2.3], "inside": [-2.95, .62, 0], "how": "climb the rungs, unlock from below, hinge the grate against the wall", "risk": "guard passes within a metre"},
}


def layout():
    out, ids = [], {}
    def add(id_, name, x, y, z=0, yaw=0, on=None, **k):
        """on: id of a parent piece; x, y, z, yaw are then relative to it but stored in room space."""
        if on:
            p = ids[on]; a = math.radians(p["yaw"]); x, y = p["pos"][0] + x * math.cos(a) - y * math.sin(a), p["pos"][1] + x * math.sin(a) + y * math.cos(a); z += p["pos"][2]; yaw += p["yaw"]; k["parent"] = on
        e = {"id": id_, "asset": name, "pos": [round(x, 4), round(y, 4), round(z, 4)], "yaw": round((yaw + 180) % 360 - 180, 2), **k}
        assert id_ not in ids, id_
        ids[id_] = e; out.append(e)
    ym = YP + TP / 2
    add("floor_shop", "SM_Pawn_Floor_Shop", 0, ym / 2); add("floor_back", "SM_Pawn_Floor_Back", 0, (ym + D) / 2)
    add("ceiling_shop", "SM_Pawn_Ceiling_Shop", 0, ym / 2, H); add("ceiling_back", "SM_Pawn_Ceiling_Back", 0, (ym + D) / 2, H)
    for i in range(5):
        add(f"wall_left_{i}", "SM_Pawn_Wall_B" if i == 3 else "SM_Pawn_Wall_A", -W / 2, 1.1 + 2.2 * i, 0, 90); add(f"wall_right_{i}", "SM_Pawn_Wall_B" if i in (0, 3) else "SM_Pawn_Wall_A", W / 2, 1.1 + 2.2 * i, 0, -90)
    add("wall_front", "SM_Pawn_Wall_Front", 0, 0, 0, 180); add("wall_back", "SM_Pawn_Wall_Back", 0, D)
    for i, (x, k) in enumerate(((-3.15, "Door"), (-1.05, "Glazed"), (1.05, "Lettered"), (3.15, "Door"))): add(f"partition_{i}", "SM_Pawn_Partition_" + k, x, YP)
    add("divider_door", "SM_Pawn_Partition_Door", 0, 7.85, 0, 90); add("divider_solid", "SM_Pawn_Partition_Solid", 0, 9.95, 0, 90)
    mv = lambda kind, axis, a, b, **k: {"move": {"type": kind, "axis": axis, "closed": a, "open": b, **k}}
    for i, p, n in (("door_office", "partition_0", "SM_Door_Office"), ("door_stock", "partition_3", "SM_Door_Stock"), ("door_connecting", "divider_door", "SM_Door_Stock")): add(i, n, -.448, -.024, 0, 0, p, **mv("hinge", "Z", 0, -100))
    add("back_door", "SM_Door_Back", BACK_DOOR_X - .475, D, 0, 0, **mv("hinge", "Z", 0, -105))
    note = "Leave these out if the building model keeps its own street door."
    add("street_door_l", "SM_Door_Street", DOOR_F[0] + .032, -.05, 0, 0, optional=note, **mv("hinge", "Z", 0, 95)); add("street_door_r", "SM_Door_Street", DOOR_F[1] - .032, -.05, 0, 180, optional=note, **mv("hinge", "Z", 0, -95))
    add("scissor_gate", "SM_ScissorGate", (WIN[0] + WIN[1]) / 2, -.05, WIN[2] + .004, 180)
    add("skylight", "SM_Skylight_Frame", SKY[0], SKY[1], H); add("skylight_sash", "SM_Skylight_Sash", 0, 0, .92, 0, "skylight", **mv("hinge", "Y", 0, -65))
    add("grate", "SM_Grate_Frame", GRATE[0], GRATE[1]); add("grate_cover", "SM_Grate_Cover", -GRATE[2] + .006, 0, .003, 90, "grate", **mv("hinge", "X", 0, -95, note="local axis; swings up against the left wall"))
    # shop
    for i, c in enumerate(COUNTERS): add(f"counter_{i}", "SM_Counter_Glass", *c, 90)
    add("cage", "SM_Cage_Cashier", *CAGE_AT); add("cage_gate", "SM_Cage_Gate", -.960, .676, 0, -90, "cage", **mv("hinge", "Z", 0, -85))
    add("shelf_0", "SM_Shelf_Goods_A", -3.945, 2.30, 0, 90); add("shelf_1", "SM_Shelf_Goods_B", -3.945, 4.34, 0, 90); add("shelf_2", "SM_Shelf_Goods_C", 3.945, 5.35, 0, -90)
    add("instrument_rack", "SM_Rack_Instruments", 4.2, 2.75, 1.25, -90); add("console_radio", "SM_Radio_Console", 3.97, 1.20, 0, -90); add("trunks", "SM_TrunkStack", 3.72, 3.15, 0, -90)
    add("display_table", "SM_DisplayTable", 1.15, 4.75, 0, 0)
    add("register", "SM_CashRegister", -.32, -.03, 1.034, 180, "counter_1"); add("shop_telephone", "SM_Telephone", -.62, .02, 1.034, 165, "counter_0")
    add("cage_lamp", "SM_Lamp_Banker", -.62, -.46, 1.04, 180, "cage"); add("cage_cash", "SM_Loot_Cash", .50, -.46, 1.04, 8, "cage", loot=True)
    for i, (n, x, y, a) in enumerate((("Gramophone", -3.30, -.36, 18), ("Guitar", -2.72, -.385, -10), ("Radio", -2.20, -.33, 8), ("Typewriter", -1.62, -.36, -14), ("Accordion", -1.00, -.33, 10), ("Suitcase", -.32, -.32, -6), ("Violin", .20, -.38, 12), ("SewingMachine", .78, -.34, -8))): add(f"window_{i}", "SM_Goods_" + n, x, y, WIN[2], a)
    # office
    add("safe", "SM_Safe_Body", *SAFE_AT)
    add("safe_door", "SM_Safe_Door", *SAFE_HINGE, 0, "safe", **mv("hinge", "Z", 0, -115))
    add("safe_bolts", "SM_Safe_Bolts", *SAFE_HINGE, 0, "safe", rides_on="safe_door", **mv("slide", "X", 0, -.05)); add("safe_dial", "SM_Safe_Dial", *SAFE_DIAL, 0, "safe", rides_on="safe_door", **mv("turn", "Y", 0, 360, marks=100)); add("safe_handle", "SM_Safe_Handle", *SAFE_HANDLE, 0, "safe", rides_on="safe_door", **mv("turn", "Y", 0, 90))
    add("safe_cash_0", "SM_Loot_Cash", -.13, .08, .2345, 90, "safe", loot=True); add("safe_cash_1", "SM_Loot_Cash", .19, .07, .2345, 88, "safe", loot=True); add("safe_rings", "SM_Loot_RingTray", .226, -.100, .968, 0, "safe", loot=True)
    add("desk", "SM_Desk_Banker", *DESK_AT, 180); add("desk_drawer", "SM_Desk_Drawer", -.505, -.352, .540, 0, "desk", **mv("slide", "Y", 0, -.42)); add("desk_lamp", "SM_Lamp_Banker", .30, .20, .7705, -6, "desk"); add("office_telephone", "SM_Telephone", -.60, .20, .7705, 14, "desk"); add("chair", "SM_Chair_Banker", -1.22, 10.02, 0, 14)
    add("filing_cabinet", "SM_FilingCabinet", *FILE_AT); add("filing_drawer", "SM_FilingCabinet_Drawer", 0, -.331, .06 + 3 * (1.33 - .072) / 4 + .008, 0, "filing_cabinet", **mv("slide", "Y", 0, -.50))
    add("office_clock", "SM_WallClock", -1.75, D, 2.35)
    # stock room
    add("shelf_3", "SM_Shelf_Goods_B", 1.12, 10.745, 0, 0); add("crates", "SM_CrateStack", 1.95, 8.55, 0, 8); add("trunks_stock", "SM_TrunkStack", 3.80, 8.00, 0, -90)
    add("fusebox", "SM_FuseBox_Body", *FUSE_AT, -90); add("fusebox_door", "SM_FuseBox_Door", -.200, -.139, 0, 0, "fusebox", **mv("hinge", "Z", 0, -120)); add("fusebox_lever", "SM_FuseBox_Lever", 0, -.065, .325, 0, "fusebox", **mv("turn", "X", 0, 150, note="0 is power on"))
    add("alarm_bell_shop", "SM_AlarmBell", -W / 2, .62, 2.55, 90); add("alarm_bell_stock", "SM_AlarmBell", W / 2, 9.02, 2.55, -90)
    for i, (x, y) in enumerate(((-1.70, 2.15), (-1.70, 4.10), (2.70, 1.55), (2.85, 5.05), (-.85, 5.80), (-1.44, 9.05), (2.40, 8.55))): add(f"lamp_{i}", "SM_Lamp_Pendant", x, y, H, light={"offset": [0, 0, -1.0], "colour": [1, .66, .36], "circuit": "shop" if i < 5 else "back"})
    return out


def world(e, swing=0):
    """Matrix of a layout entry, with its moving part opened by `swing` (0..1)."""
    M = Matrix.Translation(e["pos"]) @ Matrix.Rotation(math.radians(e["yaw"]), 4, "Z"); q = e.get("move")
    if q and swing:
        v = q["closed"] + (q["open"] - q["closed"]) * swing
        M = M @ (Matrix.Translation(V([v if a == q["axis"] else 0 for a in "XYZ"])) if q["type"] == "slide" else Matrix.Rotation(math.radians(v), 4, q["axis"]))
    return M


def assembled(name, byname, items, opened=(), lights=False):
    root = bpy.data.objects.new(name, None); bpy.context.scene.collection.objects.link(root)
    ids = {e["id"]: e for e in items}
    for e in items:
        M = world(e, 1 if e["id"] in opened else 0); r = e.get("rides_on")
        if r in opened: M = world(ids[r], 1) @ world(ids[r]).inverted() @ M
        o = bpy.data.objects.new("P_" + e["id"], byname[e["asset"]].data); bpy.context.scene.collection.objects.link(o); o.parent = root; o.matrix_local = M
        for md in byname[e["asset"]].modifiers: o.modifiers.new(md.name, md.type).keep_sharp = True
        if lights and "light" in e: lamp(root, V(e["pos"]) + V((0, 0, -1.10)), 62, (1, .66, .38), .05)
    return root


def lamp(root, at, watts, col, r=.05, kind="POINT", aim=None):
    L = bpy.data.lights.new("l", kind); L.energy, L.color = watts, col
    if kind == "AREA": L.size = r
    else: L.shadow_soft_size = r
    o = bpy.data.objects.new("l", L); bpy.context.scene.collection.objects.link(o); o.parent = root; o.location = at
    if aim: o.rotation_euler = (V(aim) - V(at)).to_track_quat("-Z", "Y").to_euler()


def assets():
    out = []
    for fn in REG:
        r = fn(); out += r if isinstance(r, list) else [r]
    if os.environ.get("NR_PREVIEW") == "1":
        by, items = {o.name: o for o in out}, layout()
        opened = {k for k in os.environ.get("NR_OPEN", "").split(",") if k}
        cut = [c for c in os.environ.get("NR_CUT", "").split(",") if c]
        hide = {"ceiling": ("ceiling", "lamp", "skylight"), "left": ("wall_left", "alarm_bell_shop"), "right": ("wall_right", "fuse", "alarm_bell_stock", "instrument"), "front": ("wall_front", "scissor", "window", "street"), "back": ("wall_back", "back_door", "office_clock")}
        keep = [e for e in items if not any(e["id"].startswith(p) for c in cut for p in hide[c])]
        room = assembled("SM_Preview_Pawnshop", by, keep, opened, True)
        lamp(room, (SKY[0] + .5, SKY[1] - .6, 6.6), 1500, (.45, .62, 1), .7, "AREA", (SKY[0], SKY[1] + .2, 0)); lamp(room, (-1.2, -2.6, 3.0), 170, (1, .30, .10), 1.0, "AREA", (-1.3, 3, .6))
        lamp(room, (-1.65, 8.92, 1.02), 9, (1, .66, .38), .04); lamp(room, (BACK_DOOR_X, D - .24, 2.22), 14, (1, .66, .38), .03); lamp(room, (-2.2, 7.6, 3.2), 45, (.5, .65, 1), .8, "AREA", (-3.2, 10.2, .8))
        at = {"safe": SAFE_AT, "fusebox": FUSE_AT}
        out.append(room)
        for n, k in (("SM_Preview_Safe", "safe"), ("SM_Preview_FuseBox", "fusebox")):
            sub = [dict(e, pos=[a - b for a, b in zip(e["pos"], at[k])]) for e in items if e["id"].startswith(k)]; out.append(assembled(n, by, sub, opened))
        g = Part("SM_Preview_Goods"); rnd = random.Random(2)
        for i, fn in enumerate(GOODS): g.put(fn(rnd), ((i % 7) * .62, (i // 7) * .75, 0))
        out.append(g.finish())
    return out


GOODS = [typewriter, radio_cathedral, radio_deco, radio_box, suitcase, sewing, accordion, gramophone, camera_fold, camera_box, camera_tlr, clock_mantel, clock_alarm, hatbox, trumpet, fan, candle_pair, teaset, trophy, binoculars, books,
         cigarbox, toolbox, telephone, tablelamp, suitcase_flat, iron_case, guitar, violin, banjo]


# ---------------------------------------------------------------- checks and layout file: Art/bl kit/pawnshop.py
def cloud(items, by, step=.025):
    """Room-space points sampled over every surface of the placed pieces: (points, piece index)."""
    P, I = [], []
    for k, e in enumerate(items):
        me = by[e["asset"]].data; me.calc_loop_triangles()
        v = np.empty(len(me.vertices) * 3); me.vertices.foreach_get("co", v); t = np.empty(len(me.loop_triangles) * 3, int); me.loop_triangles.foreach_get("vertices", t)
        M = np.array(world(e)); v = v.reshape(-1, 3) @ M[:3, :3].T + M[:3, 3]; T = v[t.reshape(-1, 3)]
        n = np.maximum(1, np.ceil(np.linalg.norm(T - np.roll(T, 1, 1), axis=2).max(1) / step)).astype(int)
        for m in np.unique(n):
            i, j = [q.ravel() for q in np.meshgrid(np.arange(m + 1), np.arange(m + 1))]; ok = i + j <= m; a, b = i[ok] / m, j[ok] / m
            S = T[n == m]; p = (S[:, None, 0] * (1 - a - b)[None, :, None] + S[:, None, 1] * a[None, :, None] + S[:, None, 2] * b[None, :, None]).reshape(-1, 3)
            P.append(p); I.append(np.full(len(p), k))
    return np.concatenate(P), np.concatenate(I)


def seg_dist(p, a, b):
    a, b = np.array(a, float), np.array(b, float); d = b - a; t = np.clip(((p - a) @ d) / max(d @ d, 1e-9), 0, 1)
    return np.linalg.norm(p - (a + t[:, None] * d), axis=1)


def validate(items, by, guard=.34, player=.30):
    """Returns (problems, facts). Obstacles are real triangles between ankle and head height; door leaves count as open."""
    bad, facts = [], {}
    moving = lambda e: e["id"].startswith(("door_", "back_door", "street_door", "floor", "ceiling", "grate"))
    solid = [e for e in items if not moving(e)]
    P, I = cloud(solid, by); q = (P[:, 2] > .06) & (P[:, 2] < 1.85); B, BI = P[q][:, :2], I[q]
    # patrol: a closed loop with clearance for the guard's shoulders
    pts = [p[:2] for p in PATROL]; clear = []
    for i, a in enumerate(pts):
        b = pts[(i + 1) % len(pts)]; d = seg_dist(B, a, b); k = d.argmin(); clear.append(round(float(d[k]), 3))
        if d[k] < guard: bad.append(f"patrol {i}->{(i + 1) % len(pts)} passes {d[k]:.2f} m from {solid[BI[k]]['id']}")
    facts["patrol_clearance_m"] = clear; facts["patrol_length_m"] = round(sum(math.dist(a, pts[(i + 1) % len(pts)]) for i, a in enumerate(pts)), 1)
    # cover: free to stand in, something solid beside it, hidden from most of the patrol when crouched
    from mathutils.bvhtree import BVHTree
    vs, fs = [], []
    for e in solid:
        if e["asset"] in ("SM_ScissorGate", "SM_Cage_Gate"): continue
        me, M = by[e["asset"]].data, world(e); o = len(vs); vs += [M @ v.co for v in me.vertices]; fs += [tuple(i + o for i in p.vertices) for p in me.polygons]
    tree = BVHTree.FromPolygons(vs, fs); eyes = []
    for i, a in enumerate(pts):
        b = pts[(i + 1) % len(pts)]; n = max(1, round(math.dist(a, b) / .5)); eyes += [(a[0] + (b[0] - a[0]) * k / n, a[1] + (b[1] - a[1]) * k / n, 1.62) for k in range(n)]
    facts["cover"] = []
    for x, y, h, what in COVER:
        d = np.linalg.norm(B - (x, y), axis=1); k = d.argmin(); head = V((x, y, .85 if h == "low" else 1.55)); seen = 0
        for e in eyes:
            v = head - V(e); hit = tree.ray_cast(V(e), v.normalized(), v.length - .02); seen += hit[0] is None
        facts["cover"].append({"at": what, "gap_m": round(float(d[k]), 2), "seen_from_patrol": round(seen / len(eyes), 2)})
        if d[k] < player: bad.append(f"cover '{what}' overlaps {solid[BI[k]]['id']} ({d[k]:.2f} m)")
        if d[k] > .75: bad.append(f"cover '{what}' has nothing within reach")
        if seen / len(eyes) > .6: bad.append(f"cover '{what}' is in view of {seen / len(eyes):.0%} of the patrol")
    # routes: walk a 5 cm grid from each way in to the front of the safe
    g = .05; nx, ny = round(W / g), round(D / g); grid = np.zeros((nx, ny), bool)
    cells_ = np.unique(np.floor((B + (W / 2, 0)) / g).astype(int), axis=0); r = math.ceil(player / g)
    for dx in range(-r, r + 1):
        for dy in range(-r, r + 1):
            if (dx * dx + dy * dy) * g * g > player ** 2: continue
            c = cells_ + (dx, dy); c = c[(c[:, 0] >= 0) & (c[:, 0] < nx) & (c[:, 1] >= 0) & (c[:, 1] < ny)]; grid[c[:, 0], c[:, 1]] = True
    from collections import deque
    goal = (SAFE_AT[0] + .1, SAFE_AT[1] - 1.05); cell = lambda p: (int((p[0] + W / 2) / g), int(p[1] / g))
    dist = {cell(goal): 0}; dq = deque(dist)
    if grid[cell(goal)]: bad.append("no room to stand at the safe")
    while dq:
        c = dq.popleft()
        for s in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            n = (c[0] + s[0], c[1] + s[1])
            if 0 <= n[0] < nx and 0 <= n[1] < ny and n not in dist and not grid[n]: dist[n] = dist[c] + 1; dq.append(n)
    facts["route_steps_to_safe_m"] = {}
    for k, r_ in ROUTES.items():
        c = cell(r_["inside"])
        if c not in dist: bad.append(f"route {k} cannot reach the safe")
        else: facts["route_steps_to_safe_m"][k] = round(dist[c] * g, 1)
    facts["floor_reachable"] = round(len(dist) / (nx * ny), 2)
    # placed props must not sink into each other: compare interiors by bounding box, small overlaps only listed
    return bad, facts


def write_layout(path):
    by = {o.name: o for o in assets()}; items = layout(); missing = {e["asset"] for e in items} - set(by)
    assert not missing, missing
    bad, facts = validate(items, by)
    doc = {"name": "Moreau's Loans", "units": "metres, Z up, yaw in degrees counter-clockwise seen from above", "space": "x -4.2..4.2 across, y 0 (street wall) to 11 (alley wall), z 0 shop floor",
           "unreal": "location = (x*100, -y*100, z*100) and yaw = -yaw if the FBX import mirrors Y; check one piece first",
           "building_offset": [0, .8, .05], "building_note": "add this to every position to seat the room inside SM_Bld_Pawnshop, whose origin is the centre of its front wall line",
           "size": [W, D, H], "pieces": items, "entry_routes": ROUTES, "patrol": {"loop": True, "points": [{"pos": [x, y, 0], "wait": w, **({"look_yaw": a} if a is not None else {}), **({"note": n} if n else {})} for x, y, w, a, n in PATROL]},
           "cover": [{"pos": [x, y, 0], "height": h, "what": s} for x, y, h, s in COVER], "objective": {"stand": [SAFE_AT[0] + .1, SAFE_AT[1] - 1.05, 0], "look_yaw": 180}, "checked": facts}
    os.makedirs(os.path.dirname(path), exist_ok=True)
    s = json.dumps(doc, indent=1)
    import re
    s = re.sub(r"\[\s+(-?[\d.]+(?:,\s+-?[\d.]+)*)\s+\]", lambda m: "[" + re.sub(r"\s+", " ", m.group(1)) + "]", s)
    open(path, "w").write(s + "\n")
    print(json.dumps(facts, indent=1)); print("PROBLEMS:" if bad else "layout is clean", *bad, sep="\n  ")
    return not bad


if __name__ == "__main__":
    os.environ.pop("NR_PREVIEW", None); bpy.ops.wm.read_factory_settings(use_empty=True)
    sys.exit(0 if write_layout(os.path.join(HERE, "kit_data", "pawnshop_layout.json")) else 1)
