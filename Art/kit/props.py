"""Street furniture, signs and alley dressing for Port Sorrow. Everything is drawn from numbers; seeds are fixed."""
import math
import random
from contextlib import contextmanager
import bpy
from mathutils import Euler, Matrix, Vector as V
from nr_mesh import MATS, Mesh, material
from nr_textures import TILE

MATS.update({
    "PR_Cast": ("Metal", (1.7, 2.5, 3.0), 1, .55, 0), "PR_Galv": ("Plaster", (1.5, 1.8, 2.45), 1, .7, 0), "PR_Rust": ("Metal", (2.1, 2.2, 2.1), 1, .4, 0),
    "PR_Post": ("Metal", (1.1, 4.1, 3.0), 1, .15, 0), "PR_Red": (None, (.19, .008, .007), .36, .05, 0), "PR_RedDeep": (None, (.075, .006, .006), .45, .05, 0),
    "PR_Black": (None, (.009, .010, .013), .27, .1, 0), "PR_Bakelite": (None, (.011, .009, .009), .2, 0, 0), "PR_Steel": (None, (.30, .31, .33), .3, 1, 0),
    "PR_Brass": (None, (.42, .25, .085), .34, 1, 0), "PR_Cream": (None, (.40, .34, .23), .5, 0, 0), "PR_Porcelain": (None, (.42, .39, .34), .22, 0, 0),
    "PR_Pine": ("Wood", (4.4, 9.0, 13), 1, 0, 0), "PR_Oak": ("Wood", (2.3, 2.7, 2.9), 1, 0, 0), "PR_WoodDark": ("Wood", (.95, 1.1, 1.3), 1, 0, 0),
    "PR_WoodGrey": ("Wood", (2.4, 7.4, 17), 1, 0, 0), "PR_WoodGreen": ("Wood", (.45, 4.6, 8.5), 1, 0, 0), "PR_Concrete": ("Plaster", (1.0, 1.15, 1.5), 1, 0, 0),
    "PR_Void": (None, (.003, .003, .004), .95, 0, 0), "PR_Twine": (None, (.17, .12, .065), .95, 0, 0),
    "PR_News": (None, (.36, .335, .27), .92, 0, 0), "PR_NewsEdge": ("Plaster", (2.9, 3.1, 3.4), 1, 0, 0), "PR_Ink": (None, (.012, .012, .014), .8, 0, 0), "PR_Half": (None, (.125, .118, .10), .9, 0, 0),
    "PR_PrRed": (None, (.27, .014, .010), .8, 0, 0), "PR_PrAmber": (None, (.46, .20, .035), .8, 0, 0), "PR_PrBlue": (None, (.014, .030, .058), .8, 0, 0),
    "PR_PrSea": (None, (.035, .115, .115), .8, 0, 0), "PR_PrSkin": (None, (.36, .19, .10), .8, 0, 0), "PR_PrCream": (None, (.46, .40, .28), .85, 0, 0),
    "PR_CanvasRed": (None, (.135, .010, .009), .95, 0, 0), "PR_CanvasCream": (None, (.27, .235, .165), .95, 0, 0), "PR_CanvasGreen": (None, (.014, .048, .036), .95, 0, 0),
    "PR_Linen": (None, (.36, .36, .345), .95, 0, 0), "PR_LinenBlue": (None, (.085, .115, .16), .95, 0, 0), "PR_LinenPink": (None, (.27, .13, .105), .95, 0, 0),
    "PR_Wool": (None, (.045, .04, .038), .98, 0, 0), "PR_Umbrella": (None, (.007, .0075, .010), .55, 0, 0),
    "PR_Globe": (None, (1, .56, .22), .3, 0, 5), "PR_Bulb": (None, (1, .54, .18), .3, 0, 8), "PR_SignLit": (None, (1, .66, .33), .4, 0, 2.2), "PR_Dial": (None, (1, .70, .38), .4, 0, .95),
    "PR_NSRed": (None, (1, .022, .015), .25, 0, 3.2), "PR_NSGreen": (None, (.010, .055, .03), .16, 0, 0), "PR_EWRed": (None, (.085, .006, .005), .16, 0, 0), "PR_EWGreen": (None, (.05, 1, .36), .25, 0, 1.8),
    "PR_NeonGreen": (None, (.10, .85, .16), .3, 0, 8),
    "PR_AlarmLamp": (None, (1, .03, .02), .25, 0, 3),
    "PR_Water": (None, (.004, .005, .007), .03, 0, 0), "PR_Damp": ("Asphalt", (.5, .52, .56), 1, 0, 0),
    "PR_Fur": (None, (.016, .015, .016), .88, 0, 0), "PR_FurPale": (None, (.30, .28, .25), .92, 0, 0), "PR_EarPink": (None, (.060, .030, .027), .9, 0, 0), "PR_CatEye": (None, (.62, .56, .06), .1, 0, .9),
    "PR_Feather": (None, (.115, .125, .145), .85, 0, 0), "PR_FeatherDark": (None, (.022, .024, .03), .8, 0, 0), "PR_FeatherNeck": (None, (.025, .085, .075), .35, .45, 0), "PR_Claw": (None, (.24, .06, .045), .6, 0, 0),
})
HUES = ["PR_PrRed", "PR_PrAmber", "PR_PrBlue", "PR_PrSea", "PR_PrCream", "PR_Ink"]
pi, cos, sin, rad = math.pi, math.cos, math.sin, math.radians


class PM(Mesh):
    """Mesh with local-space texture mapping (so a turned board keeps its grain) and nested transforms."""

    def __init__(self, name):
        super().__init__(name)
        self.uvs, self.fib, self.rnd = [], None, random.Random(name)

    def _f(self, idx, mat, smooth):
        idx = tuple(idx)
        super()._f(idx, mat, smooth)
        P = [self.v[i] for i in idx]
        n = [0, 0, 0]
        for p, q in zip(P, P[1:] + P[:1]):
            for k in range(3):
                n[k] += (p[k - 2] - q[k - 2]) * (p[k - 1] + q[k - 1])
        ax = max(range(3), key=lambda k: abs(n[k]))
        a, b = ((1, 2), (0, 2), (0, 1))[ax]
        t = TILE.get(MATS[mat][0], 1.0)
        if self.fib and MATS[mat][0] == "Wood":
            g, c, k, col, off = self.fib
            if g == b or g == ax: a, b = b, a
            self.uvs.append([(col + (p[a] - (c[g] if a == g else c[a])) * k, p[b] / t + off) for p in P])
        else:
            self.uvs.append([(p[a] / t, p[b] / t) for p in P])

    @contextmanager
    def wood(self, lo, hi, g=None):
        """Lay the fibres of the Wood set along one board. They run across the picture, between plank seams an eighth apart,
        so a board's whole length is fitted into a single plank and only its width is at real scale."""
        old, d = self.fib, [abs(b - a) for a, b in zip(lo, hi)]
        g = max(range(3), key=lambda k: d[k]) if g is None else g
        c = [(a + b) / 2 for a, b in zip(lo, hi)]
        w = max(d[k] for k in range(3) if k != g) / TILE["Wood"]
        self.fib = (g, c, min(1 / TILE["Wood"], .108 / max(d[g], .02)), (self.rnd.randrange(8) + .5) / 8, self.rnd.uniform(.03, max(.031, .97 - w)) - min((c[k] - d[k] / 2) / TILE["Wood"] for k in range(3) if k != g))
        yield
        self.fib = old

    def box(self, x0, x1, y0, y1, z0, z1, mat, skip=""):
        if MATS[mat][0] == "Wood" and not self.fib and max(x1 - x0, y1 - y0, z1 - z0) < 1:
            with self.wood((x0, y0, z0), (x1, y1, z1)): super().box(x0, x1, y0, y1, z0, z1, mat, skip)
        else:
            super().box(x0, x1, y0, y1, z0, z1, mat, skip)

    @contextmanager
    def at(self, x=0, y=0, z=0, rx=0, ry=0, rz=0, s=1):
        i = len(self.v)
        yield
        M = Matrix.Translation((x, y, z)) @ Euler((rad(rx), rad(ry), rad(rz))).to_matrix().to_4x4() @ Matrix.Diagonal((s, s, s, 1))
        self.v[i:] = [tuple(M @ V(p)) for p in self.v[i:]]

    def done(self):
        o = self.finish()
        if len(o.data.polygons) != len(self.f):
            print("WARNING", self.name, "lost faces in validate")
        else:
            uv = o.data.uv_layers[0].data
            for p, q in zip(o.data.polygons, self.uvs):
                for li, c in zip(p.loop_indices, q):
                    uv[li].uv = c
        return o


# ---- shapes -------------------------------------------------------------------------------------------------------

def cb(m, x0, x1, y0, y1, z0, z1, mat, b=.005):
    """Box with chamfered edges, so every edge catches light. Wood grain follows the longest side."""
    c, h = V(((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2)), V((abs(x1 - x0) / 2, abs(y1 - y0) / 2, abs(z1 - z0) / 2))
    b = min(b, *(k * .8 for k in h))
    if MATS[mat][0] == "Wood" and not m.fib:
        with m.wood(c - h, c + h): return cb(m, x0, x1, y0, y1, z0, z1, mat, b)
    S = (-1, 1)
    def P(ax, s):
        return c + V([s[k] * (h[k] - (0 if k == ax else b)) for k in range(3)])
    def add(pts):
        n = (pts[1] - pts[0]).cross(pts[2] - pts[0])
        m.face(pts if n.dot(sum(pts, V()) / len(pts) - c) > 0 else pts[::-1], mat)
    for ax in range(3):
        u, w = (ax + 1) % 3, (ax + 2) % 3
        for s in S:
            def q(a, d, face=ax):
                k = [0, 0, 0]; k[ax], k[u], k[w] = s, a, d
                return P(face, k)
            add([q(-1, -1), q(1, -1), q(1, 1), q(-1, 1)])
            for t in S:  # the edge shared with face u
                k0, k1 = [0, 0, 0], [0, 0, 0]
                k0[ax] = k1[ax] = s; k0[u] = k1[u] = t; k0[w], k1[w] = -1, 1
                add([P(ax, k0), P(ax, k1), P(u, k1), P(u, k0)])
    for a in S:
        for d in S:
            for e in S:
                add([P(k, (a, d, e)) for k in range(3)])


def turn(m, prof, mat, n=20, at=(0, 0, 0), crease=34, f=None, flat=False, caps=True):
    """Lathe that splits its shading at hard corners. f(angle, z) scales the radius, for flutes and dents."""
    def R(r, z):
        return [(at[0] + r * (f(a, z) if f else 1) * cos(a), at[1] + r * (f(a, z) if f else 1) * sin(a), at[2] + z) for a in (2 * pi * k / n for k in range(n))]
    runs = [[prof[0]]]
    for i in range(1, len(prof)):
        runs[-1].append(prof[i])
        if i < len(prof) - 1:
            a, b = (V(prof[i]) - V(prof[i - 1])), (V(prof[i + 1]) - V(prof[i]))
            if a.length > 1e-6 and b.length > 1e-6 and a.angle(b) > rad(crease):
                runs.append([prof[i]])
    for r in runs:
        m.loft([R(*p) for p in r], mat, False, not flat)
    if caps:
        if prof[0][0] > .002: m.face(R(*prof[0])[::-1], mat)
        if prof[-1][0] > .002: m.face(R(*prof[-1]), mat)


def ball(m, c, r, mat, n=12, k=8, sc=(1, 1, 1)):
    m.loft([[(c[0] + sc[0] * r * sin(t) * cos(a), c[1] + sc[1] * r * sin(t) * sin(a), c[2] - sc[2] * r * cos(t)) for a in (2 * pi * j / n for j in range(n))]
            for t in (max(.03, min(pi - .03, pi * i / k)) for i in range(k + 1))], mat, True)


def fillet(pts, d, seg=4):
    pts, out = [V(p) for p in pts], []
    for i, p in enumerate(pts):
        if i in (0, len(pts) - 1):
            out.append(p); continue
        a, b = pts[i - 1] - p, pts[i + 1] - p
        k = min(d, a.length * .49, b.length * .49)
        a, b = p + a.normalized() * k, p + b.normalized() * k
        out += [a.lerp(p, t).lerp(p.lerp(b, t), t) for t in (j / seg for j in range(seg + 1))]
    return out


def pipe(m, pts, r, mat, n=8, bend=0, seg=4, caps=True, closed=False):
    """Round (or square, n = 4) section swept without twisting. r may be a list."""
    pts = fillet(pts, bend, seg) if bend else [V(p) for p in pts]
    if MATS[mat][0] == "Wood" and not m.fib:
        q = max(r) if isinstance(r, (list, tuple)) else r
        with m.wood([min(p[k] for p in pts) - q for k in range(3)], [max(p[k] for p in pts) + q for k in range(3)]): return pipe(m, pts, r, mat, n, 0, seg, caps, closed)
    N = len(pts)
    R = r if isinstance(r, (list, tuple)) else [r] * N
    T = []
    for i, p in enumerate(pts):
        a = p - pts[i - 1] if i or closed else pts[1] - p
        b = pts[(i + 1) % N] - p if i < N - 1 or closed else p - pts[i - 1]
        T.append((a.normalized() + b.normalized()).normalized())
    s = V((1, 0, 0)) if abs(T[0].z) > .95 else T[0].cross(V((0, 0, 1))).normalized()
    s = (s - T[0] * s.dot(T[0])).normalized()
    rings, ph = [], pi / 4 if n == 4 else 0
    for i, (p, t) in enumerate(zip(pts, T)):
        if i:
            s = T[i - 1].rotation_difference(t) @ s
            s = (s - t * s.dot(t)).normalized()
        u = t.cross(s)
        a = (p - pts[i - 1]).normalized() if i else t
        k = min(1.5, 1 / max(.5, t.dot(a))) if n == 4 else 1
        rings.append([p + (s * cos(q) + u * sin(q)) * R[i] * k for q in (ph + 2 * pi * j / n for j in range(n))])
    if closed:
        rings.append(rings[0])
    m.loft(rings, mat, caps and not closed, n > 4)


def sq(m, a, b, w, mat):
    pipe(m, [a, b], w * .7071, mat, 4)


def bez(a, b, c, d, n=10):
    a, b, c, d = V(a), V(b), V(c), V(d)
    return [a * (1 - t) ** 3 + b * 3 * t * (1 - t) ** 2 + c * 3 * t * t * (1 - t) + d * t ** 3 for t in (i / n for i in range(n + 1))]


def spiral(cx, cz, r0, r1, a0, a1, n=18, y=0):
    return [(cx + (r0 + (r1 - r0) * i / n) * cos(rad(a0 + (a1 - a0) * i / n)), y, cz + (r0 + (r1 - r0) * i / n) * sin(rad(a0 + (a1 - a0) * i / n))) for i in range(n + 1)]


def area(p):
    return sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(p, p[1:] + p[:1])) / 2


def offset(poly, d):
    """Move a counter-clockwise outline inwards by d."""
    out, n = [], len(poly)
    for i in range(n):
        p, a, b = V(poly[i]), V(poly[i - 1]), V(poly[(i + 1) % n])
        u, w = (p - a).normalized(), (b - p).normalized()
        nu, nw = V((-u.y, u.x)), V((-w.y, w.x))
        k = nu + nw
        k = k / max(.35, k.dot(nu)) if k.length > 1e-5 else nu
        out.append(tuple(p + k * d))
    return out


def flat(m, poly, y, mat):
    """Flat shape in the XZ plane facing -Y."""
    p = poly if area(poly) > 0 else poly[::-1]
    m.face([(a, y, b) for a, b in p], mat)


def prism(m, poly, y0, y1, mat, b=0, back=True, smooth=False, side=None):
    """Outline (x, z) pulled from y0 (front) to y1, with a chamfered front edge if b is set."""
    p, side = list(poly if area(poly) > 0 else poly[::-1]), side or mat
    n = len(p)
    q = offset(p, b) if b else p
    m.face([(a, y0, c) for a, c in q], mat)
    if back:
        m.face([(a, y1, c) for a, c in p[::-1]], side)
    if b:
        for i in range(n):
            j = (i + 1) % n
            m.face([(*q[i][:1], y0, q[i][1]), (p[i][0], y0 + b, p[i][1]), (p[j][0], y0 + b, p[j][1]), (q[j][0], y0, q[j][1])], mat)
    i = len(m.v)
    if smooth:
        m.v += [(a, y0 + b, c) for a, c in p] + [(a, y1, c) for a, c in p]
        for k in range(n):
            j = (k + 1) % n
            m._f((i + k, i + n + k, i + n + j, i + j), side, True)
    else:
        for k in range(n):
            (a, c), (d, e) = p[k], p[(k + 1) % n]
            m.face([(a, y0 + b, c), (a, y1, c), (d, y1, e), (d, y0 + b, e)], side)


def arc(cx, cz, rx, a0, a1, n=12, rz=None):
    return [(cx + rx * cos(rad(a0 + (a1 - a0) * i / n)), cz + (rz or rx) * sin(rad(a0 + (a1 - a0) * i / n))) for i in range(n + 1)]


def circle(cx, cz, r, n=20, rz=None):
    return arc(cx, cz, r, 0, 360, n, rz)[:-1]


def rect(x0, x1, z0, z1, c=0):
    return [(x0, z0), (x1, z0), (x1, z1), (x0, z1)] if not c else [(x0 + c, z0), (x1 - c, z0), (x1, z0 + c), (x1, z1 - c), (x1 - c, z1), (x0 + c, z1), (x0, z1 - c), (x0, z0 + c)]


def rib(m, pts, w, y, mat, t=0, closed=False):
    """Mitred band of width w along an XZ path, facing -Y and standing t proud of y."""
    n, L, R = len(pts), [], []
    for i in range(n):
        p = V(pts[i])
        a = (p - V(pts[i - 1])).normalized() if i or closed else None
        b = (V(pts[(i + 1) % n]) - p).normalized() if i < n - 1 or closed else None
        a, b = a or b, b or a
        na, nb = V((-a.y, a.x)), V((-b.y, b.x))
        k = na + nb
        k = k / max(.55, k.dot(na)) if k.length > 1e-4 else na
        L.append(p + k * w / 2); R.append(p - k * w / 2)
    f = y - t
    for i in range(n if closed else n - 1):
        j = (i + 1) % n
        m.face([(R[i].x, f, R[i].y), (R[j].x, f, R[j].y), (L[j].x, f, L[j].y), (L[i].x, f, L[i].y)], mat)
        if t:
            m.face([(R[i].x, f, R[i].y), (R[i].x, y, R[i].y), (R[j].x, y, R[j].y), (R[j].x, f, R[j].y)], mat)
            m.face([(L[j].x, f, L[j].y), (L[j].x, y, L[j].y), (L[i].x, y, L[i].y), (L[i].x, f, L[i].y)], mat)
    if t and not closed:
        for i, s in ((0, 1), (n - 1, -1)):
            q = [(L[i].x, f, L[i].y), (L[i].x, y, L[i].y), (R[i].x, y, R[i].y), (R[i].x, f, R[i].y)]
            m.face(q[::s], mat)


def sheet(m, fn, nu, nv, mat, th=.004, mat2=None, pick=None):
    """Thin two-sided surface from fn(u, v). The front is the side du x dv points to. pick(u, v) may choose a material per cell."""
    G = [[V(fn(i / nu, j / nv)) for i in range(nu + 1)] for j in range(nv + 1)]
    Nn = []
    for j in range(nv + 1):
        for i in range(nu + 1):
            du = G[j][min(i + 1, nu)] - G[j][max(i - 1, 0)]; dv = G[min(j + 1, nv)][i] - G[max(j - 1, 0)][i]
            k = du.cross(dv)
            Nn.append(k.normalized() if k.length > 1e-9 else V((0, 0, 1)))
    a = len(m.v)
    m.v += [tuple(p) for r in G for p in r]
    b = len(m.v)
    m.v += [tuple(p - q * th) for p, q in zip((p for r in G for p in r), Nn)]
    W = nu + 1
    for j in range(nv):
        for i in range(nu):
            c = pick((i + .5) / nu, (j + .5) / nv) if pick else mat
            q = (j * W + i, j * W + i + 1, j * W + W + i + 1, j * W + W + i)
            m._f([a + k for k in q], c, True)
            m._f([b + k for k in q[::-1]], mat2 or c, True)
    for i in range(nu):
        for q in ((i, i + 1), (nv * W + i + 1, nv * W + i)):
            m._f((b + q[0], b + q[1], a + q[1], a + q[0]), mat, False)
    for j in range(nv):
        for q in ((j * W + W, j * W), (j * W + nu, j * W + W + nu)):
            m._f((b + q[0], b + q[1], a + q[1], a + q[0]), mat, False)


def rivet(m, x, y, z, r, mat, n=6):
    """Dome head on a surface facing -Y."""
    with m.at(x, y, z, rx=90):
        turn(m, [(r, -.001), (r * .8, r * .45), (r * .3, r * .7)] if n > 6 else [(r, -.001), (r * .55, r * .6)], mat, n, crease=180)


def hexnut(m, x, y, z, r, h, mat, n=6):
    with m.at(x, y, z, rx=90):
        turn(m, [(r, -.002), (r, h * .8), (r * .8, h)], mat, n, flat=True)


# ---- lettering: one-weight poster capitals drawn as bands ------------------------------------------------------------

def _se(a0, a1, n, cy=.5, ry=.5, rx=.5, p=2.7):
    out = []
    for i in range(n + 1):
        a = rad(a0 + (a1 - a0) * i / n)
        out.append((.5 + rx * math.copysign(abs(cos(a)) ** (2 / p), cos(a)), cy + ry * math.copysign(abs(sin(a)) ** (2 / p), sin(a))))
    return out


_O, _S = _se(0, 360, 14)[:-1], [(1, .8), (.88, .95), (.62, 1), (.35, 1), (.1, .94), (0, .77), (.08, .6), (.32, .53), (.7, .47), (.93, .39), (1, .23), (.9, .06), (.65, 0), (.36, 0), (.1, .06), (0, .21)]
FONT = {
    "A": [[(0, 0), (.5, 1)], [(.5, 1), (1, 0)], [(.17, .28), (.83, .28)]], "B": [[(0, 0), (0, 1)], [(0, 1), (.7, 1), (.94, .88), (.94, .66), (.7, .53), (0, .53)], [(.7, .53), (1, .39), (1, .15), (.74, 0), (0, 0)]],
    "C": [_se(38, 322, 11)], "D": [[(0, 0), (0, 1)], [(0, 1), (.6, 1), (1, .72), (1, .28), (.6, 0), (0, 0)]], "E": [[(1, 1), (0, 1), (0, 0), (1, 0)], [(0, .52), (.8, .52)]],
    "F": [[(1, 1), (0, 1), (0, 0)], [(0, .5), (.8, .5)]], "G": [_se(38, 340, 11) + [(1, .45), (.55, .45)]], "H": [[(0, 0), (0, 1)], [(1, 0), (1, 1)], [(0, .5), (1, .5)]],
    "I": [[(.5, 0), (.5, 1)]], "J": [[(1, 1), (1, .25), (.85, .05), (.55, 0), (.2, .05), (0, .25)]], "K": [[(0, 0), (0, 1)], [(1, 1), (.05, .45)], [(.35, .6), (1, 0)]],
    "L": [[(0, 1), (0, 0), (.95, 0)]], "M": [[(0, 0), (0, 1)], [(0, 1), (.5, .25)], [(.5, .25), (1, 1)], [(1, 0), (1, 1)]], "N": [[(0, 0), (0, 1)], [(0, .97), (1, .03)], [(1, 0), (1, 1)]], "O": [_O], "P": [[(0, 0), (0, 1)], [(0, 1), (.7, 1), (1, .85), (1, .57), (.7, .42), (0, .42)]],
    "Q": [_O, [(.6, .28), (1, -.04)]], "R": [[(0, 0), (0, 1)], [(0, 1), (.7, 1), (1, .86), (1, .60), (.7, .46), (0, .46)], [(.5, .46), (1, 0)]], "S": [_S], "T": [[(0, 1), (1, 1)], [(.5, 1), (.5, 0)]],
    "U": [[(0, 1), (0, .28), (.12, .06), (.38, 0), (.62, 0), (.88, .06), (1, .28), (1, 1)]], "V": [[(0, 1), (.5, 0)], [(.5, 0), (1, 1)]], "W": [[(0, 1), (.25, 0)], [(.25, 0), (.5, .8)], [(.5, .8), (.75, 0)], [(.75, 0), (1, 1)]],
    "X": [[(0, 0), (1, 1)], [(0, 1), (1, 0)]], "Y": [[(0, 1), (.5, .45), (1, 1)], [(.5, .45), (.5, 0)]], "Z": [[(0, 1), (1, 1), (0, 0), (1, 0)]], "0": [_O], "1": [[(.2, .8), (.5, 1), (.5, 0)]],
    "2": [[(0, .8), (.15, .95), (.5, 1), (.88, .93), (1, .72), (.9, .52), (0, 0), (1, 0)]], "3": [[(0, .9), (.3, 1), (.7, 1), (.95, .85), (.95, .65), (.7, .53), (.35, .53)], [(.7, .53), (1, .4), (1, .15), (.7, 0), (.3, 0), (0, .1)]],
    "4": [[(.75, 0), (.75, 1), (0, .3), (1, .3)]], "5": [[(.95, 1), (.05, 1), (.05, .57), (.6, .6), (.95, .47), (1, .25), (.85, .05), (.5, 0), (0, .08)]], "6": [[(.9, 1), (.35, .85), (.02, .45), (.05, .15), (.35, 0), (.7, 0), (.98, .15), (.98, .4), (.7, .53), (.1, .5)]],
    "7": [[(0, 1), (1, 1), (.35, 0)]], "8": [_se(0, 360, 10, .76, .24, .44)[:-1], _se(0, 360, 10, .26, .26)[:-1]], "9": [[(.1, 0), (.65, .15), (.98, .55), (.95, .85), (.65, 1), (.3, 1), (.02, .85), (.02, .6), (.3, .47), (.9, .5)]],
    "-": [[(.15, .48), (.85, .48)]], ".": [[(.4, .0), (.6, .0)]], "!": [[(.5, .3), (.5, 1)], [(.4, .0), (.6, .0)]], "'": [[(.5, .75), (.5, 1)]], "&": [[(1, 0), (.2, .75), (.3, .97), (.6, .97), (.7, .75), (.05, .3), (.15, .03), (.55, 0), (1, .45)]],
    "$": [_S, [(.5, -.1), (.5, 1.1)]], "+": [[(.5, .2), (.5, .8)], [(.2, .5), (.8, .5)]], ":": [[(.4, .2), (.6, .2)], [(.4, .75), (.6, .75)]],
}
NARROW = {"I": .3, "'": .3, ".": .32, "!": .32, " ": .62, ":": .32, "1": .6, "-": .8}


def advance(s, w, gap):
    return sum(w * NARROW.get(c, 1.25 if c in "MW" else 1) for c in s) + gap * (len(s) - 1)


def text(m, s, cx, z, h, mat, y=0, t=0, wt=.17, w=.62, gap=.2, fit=None, tube=None, lo=False):
    """Centred line of capitals of height h, baseline z. fit = widest allowed; tube = neon radius instead of bands."""
    w, gap, wt = w * h, gap * h, wt * h
    if fit and advance(s, w, gap) > fit:
        k = fit / advance(s, w, gap)
        w, gap, wt = w * k, gap * k, wt * max(k, .62)
    x = cx - advance(s, w, gap) / 2
    for ch in s:
        cw = w * NARROW.get(ch, 1.25 if ch in "MW" else 1)
        for j, line in enumerate(FONT.get(ch, [])):
            ring_ = line is _O or ch == "8"
            if lo and ch in "CGOQS":  # small print: every second point is plenty
                line = line[::2] + ([] if ring_ or len(line) % 2 else line[-1:])
            i = wt / 2
            P = [(x + i + a * (cw - wt), z + i + b * (h - wt)) for a, b in line]
            shut = ring_
            if ch in "I.!'1:" and len(line) == 2 and line[0][1] == line[1][1]:
                P = [(x + cw / 2 - i, P[0][1]), (x + cw / 2 + i, P[0][1])]
            elif not tube and not shut:  # open ends on the edge of the letter run right out to it
                for e, k in ((0, 1), (-1, -2)):
                    d = V(P[e]) - V(P[k])
                    if d.length > 1e-6 and (line[e][1] in (0, 1) and abs(d.y) > abs(d.x) or line[e][0] in (0, 1) and abs(d.x) > 3 * abs(d.y)):
                        P[e] = tuple(V(P[e]) + d.normalized() * i * (1 if min(abs(d.x), abs(d.y)) < 1e-6 else .45))
            if tube:
                pipe(m, [(a, y, b) for a, b in P], tube, mat, 6, bend=h * .09 if not shut and len(line) < 7 else 0, seg=2, closed=shut)
            else:
                rib(m, P, wt, y - j * .0002, mat, t, shut)
        x += cw + gap


# ---- shared cast-iron parts ----------------------------------------------------------------------------------------

def flutes(k, d):
    return lambda a, z: 1 - d * (.5 + .5 * cos(k * a)) ** 1.6


def octa_base(m, mat="PR_Cast", s=1.0, h=.62, door=True):
    """Square plinth, panelled eight-sided pedestal and leaf collar. Returns the height of the shaft seat."""
    q = .27 * s
    cb(m, -q, q, -q, q, 0, .07, mat, .012)
    cb(m, -q * .84, q * .84, -q * .84, q * .84, .068, .12, mat, .016)
    for a in (-1, 1):
        for b in (-1, 1):
            turn(m, [(.013 * s, .068), (.013 * s, .078), (.009 * s, .084)], "PR_Rust", 6, (a * q * .905, b * q * .905, 0), flat=True)
    r0, r1 = .205 * s, .165 * s
    with m.at(rz=22.5):
        turn(m, [(r0 * 1.07, .118), (r0 * 1.07, .15), (r0, .18), (r1, .18 + h * .8), (r1 * 1.16, .21 + h * .8), (r1 * 1.16, .235 + h * .8), (r1 * .85, .12 + h)], mat, 8, flat=True)
    tilt = math.degrees(math.atan((r0 - r1) * cos(pi / 8) / (h * .8)))
    for k in range(8):
        with m.at(rz=45 * k):
            with m.at(0, -(r0 + r1) / 2 * cos(pi / 8) + .001, .18 + h * .4, rx=-tilt):
                hw, hh = (r0 + r1) / 2 * sin(pi / 8) * .68, h * .31
                rib(m, rect(-hw, hw, -hh, hh, hw * .3), .009 * s, 0, mat, .008, True)
                if door and k == 0:
                    rivet(m, hw * .4, 0, 0, .008, "PR_Brass", 8)
                elif k % 2 == 0:
                    prism(m, [(0, -hh * .55), (hw * .45, 0), (0, hh * .55), (-hw * .45, 0)], -.007, 0, mat, .004, False)
    top = .12 + h
    turn(m, [(r1 * .8, top - .01), (r1 * .86, top + .012), (r1 * .8, top + .034), (r1 * .6, top + .045), (r1 * .56, top + .07)], mat, 24, crease=60)
    for k in range(8):  # leaves folded up round the foot of the shaft
        with m.at(rz=45 * k + 22.5):
            def leaf(u, v, r=r1):
                wd = .036 * s * sin(pi * min(1, .18 + v * .82)) ** .7
                return ((u - .5) * 2 * wd, -(r * .5 + .012 + .03 * s * v ** 2.5 + .008 * (1 - abs(2 * u - 1))), top + .04 + .15 * s * v)
            sheet(m, leaf, 2, 5, mat, .004)
    return top + .06


def shaft(m, z0, z1, r0, r1, mat="PR_Cast", k=12, n=48):
    e = .06
    turn(m, [(r0 * 1.15, z0), (r0 * 1.2, z0 + .02), (r0 * 1.15, z0 + .04), (r0, z0 + e)], mat, 20, crease=60)
    turn(m, [(r0, z0 + e), (r0 * .97 + r1 * .03, z0 + .14), (r0 * .5 + r1 * .5, (z0 + z1) / 2), (r1, z1 - .1)], mat, n, f=flutes(k, .13), caps=False)
    turn(m, [(r1, z1 - .102), (r1 * 1.02, z1 - .06), (r1 * 1.4, z1 - .045), (r1 * 1.4, z1 - .025), (r1 * 1.05, z1)], mat, 20, crease=50)


def ribbon3(m, pts, w, t, mat):
    """Flat wrought-iron strap following an XZ path, w deep in Y and t thick."""
    pts = [V(p) for p in pts]
    rings = []
    for i, p in enumerate(pts):
        d = (pts[min(i + 1, len(pts) - 1)] - pts[max(i - 1, 0)]).normalized()
        nrm = V((-d.z, 0, d.x))
        rings.append([p + nrm * a * t / 2 + V((0, b * w / 2, 0)) for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))])
    j = len(m.v)
    cr = (rings[0][1] - rings[0][0]).cross(rings[0][2] - rings[0][1])
    d = pts[1] - pts[0]
    if cr.dot(d) < 0:
        rings = [r[::-1] for r in rings]
    n = 4
    for k in range(n):  # each side keeps its own points, so straps stay crisp
        i = len(m.v)
        m.v += [tuple(q) for r in rings for q in (r[k], r[(k + 1) % n])]
        for a in range(len(rings) - 1):
            m._f((i + 2 * a, i + 2 * a + 1, i + 2 * a + 3, i + 2 * a + 2), mat, True)
    m.face(rings[0][::-1], mat); m.face(rings[-1], mat)


# ---- street furniture ------------------------------------------------------------------------------------------------

def street_lamp():
    m = PM("SM_StreetLamp")
    I = "PR_Cast"
    z = octa_base(m)
    shaft(m, z, 3.56, .088, .06)
    turn(m, [(.05, 3.55), (.05, 3.6), (.085, 3.63), (.095, 3.665), (.085, 3.70), (.055, 3.73), (.048, 3.86), (.07, 3.89), (.07, 3.91), (.05, 3.93), (.04, 4.1), (.06, 4.14), (.066, 4.17), (.05, 4.2), (.022, 4.24), (.016, 4.30), (.034, 4.34), (.036, 4.37), (.012, 4.45), (.004, 4.56)], I, 20, crease=50)
    pipe(m, [(0, -.33, 3.42), (0, .33, 3.42)], .013, I, 8)  # the lamplighter's ladder rest
    for s in (-1, 1): ball(m, (0, s * .335, 3.42), .024, I, 10, 6)
    turn(m, [(.062, 3.385), (.082, 3.4), (.082, 3.44), (.062, 3.455)], I, 20)
    for s in (-1, 1):
        X = lambda P: [(s * p[0], p[1], p[2]) for p in P]
        pipe(m, X(bez((.05, 0, 3.665), (.34, 0, 3.52), (.62, 0, 3.62), (.62, 0, 3.98), 14)), [.026 - .008 * i / 14 for i in range(15)], I, 10)
        ribbon3(m, X([tuple(p) for p in bez((.045, 0, 3.90), (.2, 0, 4.06), (.40, 0, 3.96), (.40, 0, 3.80), 10)] + spiral(.335, 3.80, .065, .012, 0, -520, 22)[1:]), .026, .011, I)
        ribbon3(m, X(spiral(.155, 3.735, .012, .068, 60, 500, 20)), .024, .010, I)
        ball(m, (s * .335, 0, 3.80), .018, I, 8, 6); ball(m, (s * .155, 0, 3.735), .018, I, 8, 6)
        c = (s * .62, 0, 0)
        turn(m, [(.02, 3.96), (.034, 3.975), (.034, 3.99), (.022, 4.01), (.022, 4.045), (.05, 4.075), (.105, 4.12), (.125, 4.16), (.132, 4.165), (.132, 4.185), (.12, 4.19), (.10, 4.19)], I, 24, c, crease=48)
        for k in range(6):
            a = pi / 3 * k + .3
            ball(m, (c[0] + .134 * cos(a), .134 * sin(a), 4.176), .009, "PR_Brass", 6, 4)
        g = [(max(.05, (.2 + .012 * cos(t)) * sin(t)), 4.384 - .205 * cos(t)) for t in (pi * (.17 + .76 * k / 13) for k in range(14))]
        turn(m, [(.092, 4.183)] + g, "PR_Globe", 24, c, crease=180)
        turn(m, [(.058, 4.565), (.088, 4.568), (.088, 4.58), (.062, 4.60), (.05, 4.625), (.05, 4.645), (.062, 4.652), (.03, 4.68), (.012, 4.70), (.018, 4.72), (.012, 4.738), (.003, 4.77)], I, 18, c, crease=45)
    return m.done()


def payphone(m):
    """Three-slot wall telephone, front at y = 0, back at y = +.17, bottom at z = 0."""
    B = "PR_Black"
    prism(m, [(-.095, .02), (-.085, 0), (.085, 0), (.095, .02), (.095, .27), (-.095, .27)], .012, .17, B, .012)
    prism(m, [(-.095, .275), (.095, .275), (.095, .435)] + arc(.065, .435, .03, 0, 90, 4)[1:] + arc(-.065, .435, .03, 90, 180, 4)[:-1] + [(-.095, .435)], .05, .17, B, .012)
    prism(m, rect(-.095, .095, .262, .285), .025, .17, "PR_Steel", .006)
    prism(m, rect(-.07, .07, .305, .445, .015), .046, .06, "PR_Steel", .003)
    for x, r in ((-.042, .017), (0, .02), (.042, .015)):  # the coin slots
        prism(m, circle(x, .405, r, 14), .040, .05, B, .002, False)
        flat(m, rect(x - .003, x + .003, .405 - r * .6, .405 + r * .6), .0392, "PR_Steel")
    text(m, "5  10  25", 0, .362, .012, "PR_Ink", .0455)
    prism(m, rect(-.05, .05, .318, .35), .044, .05, "PR_PrCream", 0, False)
    for i in range(3): flat(m, rect(-.042, .042 - .015 * (i == 2), .323 + i * .008, .326 + i * .008), .0435, "PR_Ink")
    with m.at(0, .012, .158, rx=90):  # dial, tipped flat to the front
        turn(m, [(.082, -.004), (.082, .006), (.074, .012), (.064, .012)], "PR_Steel", 28)
        turn(m, [(.066, 0), (.066, .009)], "PR_PrCream", 28)
        turn(m, [(.062, .012), (.062, .017), (.059, .018), (.034, .018)], "PR_Steel", 28, caps=False)
        turn(m, [(.036, .012), (.034, .0185), (.02, .021)], B, 20)
        turn(m, [(.018, .02), (.018, .0225)], "PR_PrCream", 16)
    for k in range(10):
        a = rad(62 + 28.5 * k)
        flat(m, circle(.048 * cos(a), .158 + .048 * sin(a), .0095, 10), -.0065, "PR_Ink")
        flat(m, rect(.048 * cos(a) - .002, .048 * cos(a) + .002, .158 + .048 * sin(a) - .004, .158 + .048 * sin(a) + .004), -.0069, "PR_PrCream")
    pipe(m, [(.05, -.003, .12), (.066, -.012, .108)], .004, "PR_Steel", 6)
    prism(m, rect(.03, .082, .012, .058, .008), .004, .014, "PR_Steel", .003)
    flat(m, rect(.038, .074, .018, .046), .0035, "PR_Void")
    prism(m, circle(-.055, .036, .016, 14), .006, .014, "PR_Steel", .003, False)
    # hook and handset on the left side
    pipe(m, [(-.09, .09, .33), (-.135, .09, .33), (-.16, .06, .335), (-.16, .02, .35)], .007, "PR_Steel", 8, .02)
    pipe(m, [(-.135, .09, .33), (-.16, .12, .335), (-.16, .15, .35)], .007, "PR_Steel", 8, .02)
    with m.at(-.158, .085, .245, rz=-14):
        pipe(m, bez((0, -.012, .095), (0, .034, .05), (0, .034, -.05), (0, -.012, -.095), 10), [.0155, .0145, .0135, .013, .0128, .0128, .0128, .013, .0135, .0145, .0155], "PR_Bakelite", 10)
        for s in (-1, 1):
            with m.at(0, -.008, s * .097, rx=90 - s * 12):
                turn(m, [(.012, -.02), (.026, -.012), (.031, .006), (.031, .016), (.025, .02)], "PR_Bakelite", 16, crease=50)
                turn(m, [(.02, .0195), (.02, .0205)], "PR_Ink", 12)
    pipe(m, bez((-.158, .09, .14), (-.17, .08, -.16), (-.06, .05, -.17), (-.03, .09, .01), 16), .0045, "PR_Ink", 6)


def phone_booth():
    m = PM("SM_PhoneBooth")
    W, w = "PR_Oak", .48
    m.box(-w + .02, w - .02, -w + .02, w - .02, 0, .035, "PR_Concrete")
    cb(m, -w, w, -w, w, .03, .09, W, .01)
    prism(m, rect(-.33, .33, .088, .1), -w + .03, w - .1, "PR_Cast", .004)
    for i in range(9): prism(m, rect(-.3 + i * .072, -.276 + i * .072, .099, .104), -w + .06, w - .13, "PR_Cast", .002, False)
    p = .075
    for x in (-w, w - p):
        for y in (-w, w - p): cb(m, x, x + p, y, y + p, .085, 2.16, W, .008)
    def wall(back):
        """One side in front view: raised lower panel, rails and glazing bars; faces -Y at y = 0 .. .045."""
        a = w - p + .004
        cb(m, -a, a, 0, .045, .085, .2, W, .005); cb(m, -a, a, 0, .045, .86, .96, W, .005); cb(m, -a, a, 0, .045, 2.06, 2.16, W, .005)
        m.box(-a, a, .016, .032, .19, .87, "PR_WoodDark")
        for f in (0, 1):
            y0, y1 = ((.004, .017), (.031, .043))[f]
            for x in (-1, 1):
                cb(m, min(x * .03, x * (a - .05)), max(x * .03, x * (a - .05)), y0, y1, .24, .82, W, .006)
        cb(m, -.02, .02, .002, .043, .19, .87, W, .004)
        if back:
            m.box(-a, a, .014, .034, .95, 2.07, W)
            for i in range(9):
                x = -a + (i + .5) * 2 * a / 9
                cb(m, x - a / 9 + .003, x + a / 9 - .003, .006, .042, .955, 2.065, W, .005)
        else:
            cb(m, -.014, .014, .006, .039, .95, 2.07, W, .004)
            for z in (1.32, 1.69): cb(m, -a, a, .008, .037, z - .013, z + .013, W, .004)
    with m.at(0, w - .055, rz=0): wall(True)
    for s in (-1, 1):
        with m.at(s * (w - .01), 0, 0, rz=s * 90): wall(False)
    # folding door, both leaves pushed back against the left side
    cb(m, -w + p, w - p, -w + .012, -w + .058, 2.08, 2.16, W, .005)
    m.box(-w + p, w - p, -w + .03, -w + .05, 2.06, 2.082, "PR_Steel")
    for x, r in ((-.375, 84), (-.315, 96)):
        with m.at(x, -w + .06, 0, rz=r):
            L = .36
            for a, b, c, d in ((0, .045, .11, 2.055), (L - .045, L, .11, 2.055)): cb(m, a, b, -.013, .013, c, d, W, .004)
            for c, d in ((.11, .23), (.88, .97), (1.99, 2.055), (1.43, 1.46)): cb(m, .044, L - .044, -.013, .013, c, d, W, .004)
            m.box(.04, L - .04, -.005, .005, .22, .89, "PR_WoodDark")
            cb(m, .075, L - .075, -.011, .011, .27, .84, W, .005)
    pipe(m, [(-.262, -w + .055, 1.02), (-.262, -w + .02, 1.02), (-.262, -w + .02, 1.24), (-.262, -w + .055, 1.24)], .008, "PR_Brass", 8, .015)
    # head: lit sign on three sides, cornice and stepped cap
    cb(m, -w - .012, w + .012, -w - .012, w + .012, 2.155, 2.2, W, .008)
    cb(m, -w + .01, w - .01, -w + .01, w - .01, 2.19, 2.44, W, .006)
    cb(m, -w - .045, w + .045, -w - .045, w + .045, 2.42, 2.465, W, .012)
    cb(m, -w - .02, w + .02, -w - .02, w + .02, 2.46, 2.505, W, .01)
    cb(m, -w + .08, w - .08, -w + .08, w - .08, 2.5, 2.55, "PR_Cast", .012)
    turn(m, [(.12, 2.545), (.12, 2.575), (.15, 2.58), (.15, 2.592), (.05, 2.625)], "PR_Cast", 20)
    for r in (0, 90, -90):
        with m.at(rz=r):
            y = -w + .006
            m.box(-.395, .395, y - .006, y + .01, 2.225, 2.405, "PR_SignLit", "b")
            rib(m, rect(-.402, .402, 2.218, 2.412), .02, y + .006, "PR_Black", .02, True)
            text(m, "TELEPHONE", 0, 2.264, .102, "PR_Ink", y - .0065, .003, .19, .58, .17, .72)
    # inside: ceiling lamp, phone, shelf with directories, notice
    turn(m, [(.03, 2.10), (.09, 2.115), (.105, 2.14), (.105, 2.15)], "PR_Bulb", 20)
    turn(m, [(.104, 2.135), (.122, 2.14), (.122, 2.16)], "PR_Brass", 20)
    m.box(-.40, .40, -.40, .41, 2.15, 2.157, "PR_Cream")
    cb(m, -.17, .17, .385, .428, 1.08, 1.75, "PR_WoodDark", .008)
    with m.at(0, .215, 1.2, s=1.0): payphone(m)
    cb(m, .12, .398, .16, .425, 1.0, 1.022, W, .005)
    for i, (h, c) in enumerate(((.045, "PR_PrBlue"), (.035, "PR_PrAmber"))):
        z = 1.022 + (0, .046)[i]
        with m.at(.262, .29, z, rz=(5, -7)[i]):
            m.box(-.1, .1, -.108, .108, .003, h - .003, "PR_NewsEdge"); m.box(-.103, .103, -.111, .111, h - .003, h, c); m.box(-.103, .103, -.111, .111, 0, .003, c); m.box(-.103, -.099, -.111, .111, .003, h - .003, c)
    pipe(m, bez((.36, .40, 1.07), (.37, .33, .8), (.40, .30, .92), (.34, .24, 1.02), 14), .003, "PR_Steel", 5)
    prism(m, rect(.215, .355, 1.42, 1.62), .4305 - .004, .43, "PR_PrCream", 0, False)
    with m.at(.285, .426, 0):
        text(m, "LONG", 0, 1.585, .02, "PR_PrRed", 0); text(m, "DISTANCE", 0, 1.555, .02, "PR_PrRed", 0, fit=.12)
        for i in range(8): flat(m, rect(-.055, .055 - .02 * (i % 3 == 2), 1.44 + i * .0125, 1.444 + i * .0125), 0, "PR_Half")
    return m.done()


def mailbox():
    m = PM("SM_Mailbox")
    G, D = "PR_Post", "PR_Cast"
    r, zc, hw = .22, .985, .25
    body = lambda k, d=0: [(-r - d, .33 - d), (r + d, .33 - d)] + [(p, q) for p, q in arc(0, zc, r + d, 0, 180, k)]
    with m.at(rz=90): prism(m, body(16), -hw, hw, G, 0, True, True)
    for s in (-1, 1):  # rolled rim round each end and a pressed panel inside it
        with m.at(rz=s * 90):
            o = body(16, .012)
            i_ = body(16, -.022)
            for a, b in zip(range(len(o)), list(range(1, len(o))) + [0]):
                y0, y1 = -hw - .012, -hw + .02
                P = lambda q, y: (q[0], y, q[1])
                m.face([P(o[a], y0), P(o[b], y0), P(i_[b], y0), P(i_[a], y0)], G); m.face([P(o[a], y0), P(o[a], y1), P(o[b], y1), P(o[b], y0)], G, True)
                m.face([P(i_[b], y0), P(i_[b], y1), P(i_[a], y1), P(i_[a], y0)], G); m.face([P(o[b], y1), P(o[a], y1), P(i_[a], y1), P(i_[b], y1)], G)
            prism(m, rect(-.12, .12, .62, .86, .02), -hw - .006, -hw + .001, G, .004, False)
            text(m, "CITY", 0, .765, .055, "PR_Cream", -hw - .0055, .003); text(m, "POST", 0, .665, .055, "PR_Cream", -hw - .0055, .003)
            for z in (.40, .5): rivet(m, .16, -hw, z, .009, G); rivet(m, -.16, -hw, z, .009, G)
    for x in (-1, 1):
        for y in (-1, 1):
            with m.at(x * .222, y * .188, 0):
                cb(m, -.024, .024, -.024, .024, .03, .37, D, .006); cb(m, -.045, .045, -.045, .045, 0, .018, D, .005); cb(m, -.034, .034, -.034, .034, .016, .04, D, .006)
                hexnut_up(m, x * .03, y * .03, .017, .009, .008)
    for y in (-1, 1): cb(m, -.2, .2, y * .188 - .01, y * .188 + .01, .22, .25, D, .004)
    # drop door set in the curve, under a rain hood
    a0, a1 = 158, 116
    def skin(d, a): return (-(r + d) * cos(rad(180 - a)), zc + (r + d) * sin(rad(180 - a)))
    sheet(m, lambda u, v: (-.195 + .39 * u, *skin(.012, 180 + 6 + (a1 + 6 - 186) * v)), 1, 8, G, .013)
    sheet(m, lambda u, v: (-.225 + .45 * u, *skin(.010 + .05 * (1 - v) ** 1.2, 132 - 44 * v)), 1, 6, G, .006)
    for s in (-1, 1):  # hood cheeks close the ends
        P = [skin(.010 + .05 * (1 - v) ** 1.2, 132 - 44 * v) for v in (0, .33, .66, 1)] + [skin(-.004, 90), skin(-.004, 132)]
        q = [(s * .222, *p) for p in P]
        m.face(q if s < 0 else q[::-1], G); m.face(q[::-1] if s < 0 else q, G)
    y = -r - .012
    pipe(m, [(-.10, y + .008, 1.015), (-.10, y - .035, 1.012), (.10, y - .035, 1.012), (.10, y + .008, 1.015)], .0085, "PR_Steel", 8, .02)
    text(m, "PULL DOWN", 0, .966, .03, "PR_Cream", y - .0005, .002, fit=.3)
    # front: big letters, hours card, collection door
    text(m, "LETTERS", 0, .885, .05, "PR_Cream", -r, .0035, fit=.37)
    cb(m, -.185, .185, -r - .010, -r + .01, .37, .855, G, .006)
    for z in (.46, .77):
        pipe(m, [(-.192, -r - .006, z - .032), (-.192, -r - .006, z + .032)], .009, D, 8)
    prism(m, circle(.145, .6, .021, 16), -r - .018, -r, "PR_Brass", .004, False); flat(m, rect(.1425, .1475, .592, .608), -r - .0184, "PR_Ink")
    prism(m, rect(-.09, .09, .645, .80), -r - .017, -r, "PR_Brass", .003, False); flat(m, rect(-.08, .08, .655, .79), -r - .0174, "PR_PrCream")
    text(m, "HOURS OF", 0, .768, .014, "PR_Ink", -r - .018); text(m, "COLLECTION", 0, .748, .014, "PR_Ink", -r - .018, fit=.14)
    for i in range(6):
        for x in (-.07, -.005): flat(m, rect(x, x + (.05 if x < -.05 else .07), .665 + i * .0125, .670 + i * .0125), -r - .018, "PR_Half" if i % 2 else "PR_PrRed")
    return m.done()


def hexnut_up(m, x, y, z, r, h, mat="PR_Rust"):
    turn(m, [(r, z - .002), (r, z + h * .8), (r * .75, z + h)], mat, 6, (x, y, 0), flat=True)


def hydrant():
    m = PM("SM_Hydrant")
    R = "PR_Red"
    turn(m, [(.165, 0), (.165, .028), (.155, .035), (.118, .04), (.108, .06), (.103, .09)], R, 28, caps=True)
    turn(m, [(.103, .088), (.098, .2), (.098, .47)], R, 48, f=flutes(12, .05), caps=False)
    turn(m, [(.098, .465), (.112, .48), (.112, .492), (.142, .498), (.142, .518)], R, 28)
    turn(m, [(.139, .519), (.139, .539), (.12, .547), (.118, .575), (.112, .615), (.095, .66), (.066, .695), (.036, .712), (.036, .722)], R, 28)
    for k in range(8):  # bonnet ribs and flange bolts
        with m.at(rz=45 * k + 22.5):
            sheet(m, lambda u, v: ((u - .5) * .014, -.004 - [.119, .117, .111, .094, .065][round(v * 4)], [.55, .575, .615, .66, .695][round(v * 4)]), 1, 4, R, .012)
        a = pi / 4 * k
        hexnut_up(m, .1285 * cos(a), .1285 * sin(a), .538, .0105, .012); hexnut_up(m, .139 * cos(a), .139 * sin(a), .032, .012, .013)
        turn(m, [(.0095, .485), (.0095, .4985)], "PR_Rust", 6, (.1285 * cos(a), .1285 * sin(a), 0), flat=True)
    turn(m, [(.036, .72), (.044, .726), (.044, .738), (.026, .748)], "PR_Cast", 20); turn(m, [(.023, .746), (.018, .79), (.014, .794)], "PR_Cast", 5, flat=True)
    text_ring = "PORT SORROW"
    for i, ch in enumerate(text_ring):
        with m.at(rz=(i - 5) * 9): text(m, ch, 0, .1, .028, R, -.0985, .006, w=.55)
    def outlet(r, L, z):
        with m.at(0, 0, z, rx=90):
            turn(m, [(r * .98, .08), (r * .98, L - .02), (r * 1.25, L - .018), (r * 1.25, L)], R, 24, caps=False)
            turn(m, [(r * 1.16, L - .001), (r * 1.16, L + .03), (r * 1.05, L + .04), (r * .5, L + .046)], "PR_Cast", 32)
            turn(m, [(r * .38, L + .044), (r * .32, L + .078)], "PR_Cast", 5, flat=True)
    outlet(.066, .135, .36)
    for s in (-1, 1):
        with m.at(rz=s * 90): outlet(.046, .13, .40)
        P = [V((s * .15, -.052, .40)), V((s * .13, -.075, .30)), V((s * .07, -.09, .265)), V((s * .04, -.098, .29))]
        chain(m, bez(*P, 24), .0085, "PR_Rust")
    chain(m, bez((.06, -.15, .33), (.075, -.15, .22), (.06, -.10, .20), (.045, -.09, .25), 20), .0085, "PR_Rust")
    return m.done()


def chain(m, pts, r, mat):
    """Oval links along a path, every second one turned."""
    pts, d = [V(p) for p in pts], 0
    L = [pts[0]]
    for p in pts[1:]:
        while (p - L[-1]).length > r * 2.3: L.append(L[-1] + (p - L[-1]).normalized() * r * 2.3)
    for i, (a, b) in enumerate(zip(L, L[1:])):
        t = (b - a).normalized(); s = t.cross(V((.3, 1, .2))).normalized(); u = t.cross(s)
        k = s if i % 2 else u
        c = (a + b) / 2
        pipe(m, [c + t * cos(q) * r * 1.6 + k * sin(q) * r for q in (2 * pi * j / 6 for j in range(6))], r * .32, mat, 4, closed=True)


def ash_can(m, seed=0, lid=1, r=.235, h=.72, k=24):
    """Galvanised can with pressed flutes. lid: 1 = on, askew; 0 = none (ash inside)."""
    G = "PR_Galv"
    q = random.Random(seed); d0, d1, dz = q.uniform(0, 6.28), .06, q.uniform(.3, .55)
    def f(a, z):
        dent = max(0, cos(a - d0)) ** 14 * math.exp(-((z - dz * h) / .11) ** 2) * .11
        inner = min(1, max(0, (z - .10) / .03)) * min(1, max(0, (h - .10 - z) / .03))
        return 1 - dent + .05 * inner * (cos(k * a) > -.1)
    turn(m, [(r * .86, .012), (r * .875, 0), (r * .9, .004), (r * .9, .03), (r * .87, .038), (r * .875, .09)], G, 24 if k < 24 else 32, f=None, crease=50)
    turn(m, [(r * .875, .088), (r * .88, .13), (r * .91, h * .4), (r * .94, h * .6), (r * .97, h - .13), (r * .98, h - .09)], G, 3 * k, f=f, caps=False)
    turn(m, [(r * .98, h - .092), (r * 1.0, h - .07), (r * .985, h - .05), (r * .99, h - .012), (r * 1.035, h - .008), (r * 1.05, h), (r * 1.035, h + .008), (r * .985, h + .004), (r * .965, h - .02), (r * .90, h - .2)], G, 24 if k < 24 else 32, crease=60, caps=False)
    for s in (-1, 1):  # drop handles on riveted ears
        with m.at(rz=s * 90 + 8):
            y = -r * .965
            for x in (-.055, .055): prism(m, rect(x - .016, x + .016, h - .2, h - .15, .005), y - .016, y + .012, G, .004); rivet(m, x, y - .016, h - .175, .006, "PR_Steel")
            pipe(m, [(-.055, y - .02, h - .175), (-.055, y - .035, h - .225), (.055, y - .035, h - .225), (.055, y - .02, h - .175)], .0065, "PR_Steel", 6, .025)
    if lid:
        with m.at(.012, 0, h + .012, rx=q.uniform(-4, 4), ry=q.uniform(2, 5), rz=q.uniform(0, 360)): can_lid(m, r, 24 if k < 24 else 32)
    else:
        turn(m, [(r * .92, h - .19), (r * .75, h - .15), (r * .4, h - .09), (.01, h - .08)], "PR_Concrete", 20, f=lambda a, z: 1 + .05 * sin(5 * a + 9 * z), crease=180, caps=False)


def can_lid(m, r, n=32):
    G = "PR_Galv"
    turn(m, [(r * 1.07, -.032), (r * 1.09, -.03), (r * 1.10, .004), (r * 1.06, .012), (r * .98, .013), (r * .94, .024), (r * .62, .046), (r * .6, .056), (r * .3, .066), (.01, .069)], G, n, crease=40)
    for x in (-.05, .05): prism(m, rect(x - .014, x + .014, .058, .078, .004), -.012, .012, G, .003)
    pipe(m, [(-.05, 0, .07), (-.045, 0, .105), (.045, 0, .105), (.05, 0, .07)], .0065, "PR_Steel", 6, .025)


def trash_can():
    m = PM("SM_TrashCan")
    ash_can(m, 3, 1, .27, .76)
    return m.done()


def nails(m, pts, mat="PR_Steel", r=.004):
    for x, y, z in pts: rivet(m, x, y, z, r, mat, 5)


def crate():
    m = PM("SM_Crate")
    W, H, z1 = "PR_Pine", .38, .72
    m.box(-H + .03, H - .03, -H + .03, H - .03, .05, z1 - .03, "PR_Void")
    q = random.Random(5)
    for x in (-.29, 0, .29): cb(m, x - .045, x + .045, -.38, .38, 0, .035, W, .006)
    def boards(n, lo, hi, a0, a1, y):
        """Horizontal boards on a face that looks to -Y."""
        s = (hi - lo) / n
        for i in range(n):
            j = q.uniform(-.001, .001)
            cb(m, a0 + q.uniform(-.003, .003), a1 + q.uniform(-.003, .003), y + j, y + .022 + j, lo + i * s + .004, lo + i * s + s - .003, W, .004)
    for k in range(4):
        with m.at(rz=90 * k):
            e = H - (.0 if k % 2 == 0 else .023)
            boards(5, .036, z1 - .024, -e, e, -H)
            for s in (-1, 1):
                x = s * (H - .042)
                cb(m, x - .045, x + .045, -H - .022, -H - .002, .036, z1 - .024, W, .005)
                nails(m, [(x + dx, -H - .022, z) for z in [.036 + (i + .5) * .132 for i in range(5)] for dx in (-.022, .022)])
            if k % 2 == 0:
                with m.at(0, -H - .013, .37, ry=-42.5): cb(m, -.405, .405, -.009, .009, -.042, .042, W, .005)
    with m.at(0, 0, z1 - .0, rx=-90):
        for i in range(6):
            a = -.39 + i * .13
            cb(m, -.4, .4, q.uniform(-.001, .001), .024, a + .003, a + .127, W, .004)
        for x in (-.31, .31):
            cb(m, x - .045, x + .045, -.02, .001, -.385, .385, W, .005)
            nails(m, [(x + dx, -.02, -.325 + i * .13) for i in range(6) for dx in (-.02, .02)])
    for k, (a, b) in ((1, ("PORT", "SORROW")), (3, ("PIER", "9"))):  # stencil on the two open faces
        with m.at(rz=90 * k):
            text(m, a, 0, .44, .10, "PR_Ink", -H - .0016, 0, .2, .55, .2); text(m, b, 0, .30, .10, "PR_Ink", -H - .0016, 0, .2, .55, .2, .5)
            text(m, "HANDLE WITH CARE", 0, .20, .035, "PR_PrRed", -H - .0016, 0, .2, .55, .2, .52)
    with m.at(0, 0, z1 + .0016, rx=-90):
        text(m, "FRAGILE", 0, -.05, .1, "PR_Ink", 0, 0, .2, .55, .2, .46)
    return m.done()


def water_tower():
    m = PM("SM_WaterTower")
    S, W, q = "PR_Rust", "PR_WoodGrey", random.Random(8)
    C = [(1, 1), (-1, 1), (-1, -1), (1, -1)]
    lo, hi = 1.44, 1.22
    at_ = lambda c, z: (c[0] * (lo + (hi - lo) * z / 2.86), c[1] * (lo + (hi - lo) * z / 2.86), z)
    for i, c in enumerate(C):
        d = C[(i + 1) % 4]
        cb(m, c[0] * lo - .2, c[0] * lo + .2, c[1] * lo - .2, c[1] * lo + .2, 0, .12, "PR_Concrete", .02)
        x, y = c[0] * lo, c[1] * lo
        cb(m, x - .13, x + .13, y - .13, y + .13, .118, .14, S, .004)
        for a in (-1, 1):
            for b in (-1, 1): hexnut_up(m, x + a * .1, y + b * .1, .139, .014, .018)
        A, B = V(at_(c, .13)), V(at_(c, 2.86))  # angle-iron leg: two plates meeting at the outer corner
        for ax in (0, 1):
            t = V((0, 0, 0)); t[ax] = -c[ax] * .15
            n = V((0, 0, 0)); n[1 - ax] = -c[1 - ax] * .016
            R = [[P, P + t, P + t + n, P + n] for P in (A, B)]
            if (R[0][1] - R[0][0]).cross(R[0][2] - R[0][1]).z < 0: R = [r[::-1] for r in R]
            m.loft(R, S, True, False)
        for z in (.75, 2.05):
            a, b = V(at_(c, z)), V(at_(d, z)); v = (b - a).normalized() * .02; inn = V((-(a + b).x, -(a + b).y, 0)).normalized() * .035
            sq(m, a + v + inn, b - v + inn, .06, S)
        for za, zb in ((.75, 2.05), (2.05, .75)):
            a, b = V(at_(c, za)), V(at_(d, zb)); inn = V((-(a + b).x, -(a + b).y, 0)).normalized() * (.05 if za < zb else .025)
            pipe(m, [a + inn, b + inn], .014, S, 6)
        mid = (V(at_(c, 1.4)) + V(at_(d, 1.4))) / 2; mid += V((-mid.x, -mid.y, 0)).normalized() * .0375
        with m.at(*mid, rz=math.degrees(math.atan2(mid.y, mid.x)) + 90): turn_y(m, .075, .055, S, 14)
    for s in (-1, 1): ibeam(m, (-1.62, s * 1.18, 2.86), (1.62, s * 1.18, 2.86), .17, .11, S)
    for i in range(7): cb(m, -1.5 + i * .5 - .045, -1.5 + i * .5 + .045, -1.62, 1.62, 3.03, 3.17, W, .01)
    for i in range(17):
        a = -1.62 + i * .2025
        hw = 1.66 if abs(a) < 1.3 else 1.66 - (abs(a) - 1.3) * 1.2
        cb(m, -hw + q.uniform(-.03, .03), hw + q.uniform(-.03, .03), a - .097, a + .097, 3.168, 3.21, W, .007)
    n, z0, z1 = 44, 3.208, 6.12
    for k in range(n):  # cedar staves
        a, r = 2 * pi * k / n, 1.555 + q.uniform(-.004, .008)
        w = pi * r / n - .004
        with m.at(rz=math.degrees(a)):
            y1, wi = -r + .05, w * (r - .05) / r
            e0, e1 = z0, z1 + q.uniform(-.015, .015)
            c = .012
            P = [(-wi, y1), (-w, -r + c), (-w + c, -r), (w - c, -r), (w, -r + c), (wi, y1)]
            with m.wood((-w, -r, e0), (w, y1, e1), 2): m.loft([[(x, y, e0) for x, y in P], [(x, y, e1) for x, y in P]], W, True, False)
    turn(m, [(1.51, z0), (1.51, z1 - .05)], "PR_Void", 44)
    for i, z in enumerate((3.34, 3.52, 3.72, 3.95, 4.21, 4.5, 4.83, 5.2, 5.6, 5.98)):  # hoops crowd towards the bottom
        pipe(m, [(1.572 * cos(2 * pi * k / 44), 1.572 * sin(2 * pi * k / 44), z) for k in range(44)], .014, S, 4, closed=True)
        a = i * 70 % 360
        with m.at(rz=a):
            cb(m, -.06, .06, -1.615, -1.56, z - .024, z + .024, S, .006); pipe(m, [(-.10, -1.59, z), (.10, -1.59, z)], .012, S, 6)
    N = 20
    for k in range(N):  # board roof: narrow tapering leaves with battens over the joints
        a = 2 * pi * k / N
        with m.at(rz=math.degrees(a)):
            R0, R1, h0, h1 = 1.80, .10, 6.08, 7.28
            t = pi / N
            P = lambda r, z, s: (s * r * math.tan(t), -r, z)
            up = [P(R0, h0, -1), P(R0, h0, 1), P(R1, h1, 1), P(R1, h1, -1)]; dn = [(x, y, z - .035) for x, y, z in up]
            with m.wood((-.29, -R0, h0), (.29, -R1, h0 + .01), 1): m.face(up, W); m.face(dn[::-1], W); m.face([dn[0], dn[1], up[1], up[0]], W)
        with m.at(rz=math.degrees(a + pi / N)):
            c = 1 / cos(pi / N)
            pipe(m, [(0, -1.83 * c, 6.08), (0, -.12 * c, 7.29)], .022, "PR_WoodDark", 4)
    turn(m, [(.2, 7.2), (.17, 7.32), (.05, 7.40), (.022, 7.44), (.018, 7.6), (.04, 7.63), (.03, 7.67), (.004, 7.72)], "PR_Cast", 16, crease=45)
    with m.at(0, -.98, 6.665, rx=35.2):  # roof hatch lies on the slope
        cb(m, -.3, .3, -.3, .3, -.02, .06, W, .01); cb(m, -.33, .33, -.33, .33, .058, .09, W, .01); pipe(m, [(-.08, -.22, .088), (-.08, -.22, .13), (.08, -.22, .13), (.08, -.22, .088)], .01, S, 6, .02)
    # ladder up the front, feed pipe in lagging down the middle
    y = -1.93
    for x in (-.19, .19): cb(m, x - .022, x + .022, y - .008, y + .008, .0, 6.3, S, .003)
    for i in range(20): pipe(m, [(-.19, y, .3 + i * .3), (.19, y, .3 + i * .3)], .011, S, 6)
    for z in (3.95, 5.2, 5.98):
        for x in (-.19, .19): sq(m, (x, y, z + .03), (x, -1.56, z + .03), .025, S)
    turn(m, [(.13, 0), (.13, 3.05)], "PR_Concrete", 16)
    for z in (.4, 1.1, 1.8, 2.5): turn(m, [(.136, z), (.136, z + .05)], "PR_Galv", 16)
    turn(m, [(.24, 0), (.24, .06), (.15, .16)], "PR_Cast", 16)
    pipe(m, [(.7, .7, 3.05), (.7, .7, 2.3), (.16, .16, 1.9), (.10, .10, 1.9)], .05, S, 8, .15)
    return m.done()


def turn_y(m, r, h, mat, n=14):
    """Short cylinder along Y, centred on the origin."""
    with m.at(0, h / 2, 0, rx=90): turn(m, [(r - .003, 0), (r, .003), (r, h - .003), (r - .003, h)], mat, n)


def ibeam(m, a, b, h, w, mat, t=.014):
    """Rolled steel beam along X from a to b, bottom at a.z."""
    x0, x1, y, z = a[0], b[0], a[1], a[2]
    m.box(x0, x1, y - w / 2, y + w / 2, z, z + t, mat); m.box(x0, x1, y - w / 2, y + w / 2, z + h - t, z + h, mat); m.box(x0, x1, y - t / 2, y + t / 2, z + t, z + h - t, mat, "td")


def hotel_sign():
    m = PM("SM_Sign_Hotel")
    E, c = "PR_Black", .8
    side = [(-.55, .28), (-.27, 0), (.30, 0), (.55, .25), (.55, 4.72), (.42, 4.72), (.42, 4.90), (.27, 4.90), (.27, 5.06), (.12, 5.06), (.12, 5.2), (-.12, 5.2), (-.12, 5.06), (-.27, 5.06), (-.27, 4.90), (-.42, 4.90), (-.42, 4.72), (-.55, 4.72)]
    with m.at(0, -c, 0, rz=90): prism(m, side, -.115, .115, "PR_RedDeep", .0, True, side="PR_Cast")
    for s in (-1, 1):
        with m.at(0, -c, 0, rz=s * 90):
            P = side if s > 0 else [(-a, b) for a, b in side][::-1]
            F = -.115
            rib(m, offset(P, .012), .035, F + .004, "PR_Brass", .016, True)
            rib(m, rect(-.40, .40, .22, 4.62, .06), .012, F, "PR_Cream", .004, True)
            for i, ch in enumerate("HOTEL"):  # channel letters: dark tray, pale lip, tube standing in front
                z = 3.80 - i * .84
                text(m, ch, 0, z, .70, "PR_Cream", F, .022, .26, .82); text(m, ch, 0, z + .018, .664, E, F - .0215, .0012, .205, .80)
                text(m, ch, 0, z + .045, .61, "NeonRed", F - .052, tube=.0135, wt=.17, w=.78)
            for off in (.075,):
                pipe(m, [(a, F - .034, b) for a, b in offset(P, off)], .0095, "NeonAmber", 6, .04, 2, closed=False)
            for a, b in ((0, 4.80), (0, 4.93)): rib(m, [(-.2 + (b > 4.9) * .1, b), (.2 - (b > 4.9) * .1, b)], .02, F, "PR_Cream", .005)
            for a in (-.41, .41):
                for z in (.6, 1.6, 2.6, 3.6, 4.4): rivet(m, a * 1.12, F, z, .009, "PR_Steel")
    for i in range(23):  # running lamps down the leading edge
        z = .40 + i * .19
        with m.at(0, -c - .55, z, rx=90):
            turn(m, [(.036, -.002), (.036, .008), (.026, .014)], "PR_Brass", 10); turn(m, [(.014, .012), (.025, .026), (.026, .038), (.017, .054), (.006, .059)], "PR_Bulb", 8, crease=180)
    for z in (.62, 4.5):  # wall brackets
        cb(m, -.045, .045, -.262, .0, z - .045, z + .045, "PR_Cast", .008); cb(m, -.13, .13, -.022, 0, z - .16, z + .16, "PR_Cast", .006)
        for a in (-.09, .09):
            for b in (-.115, .115): hexnut(m, a, -.022, z + b, .016, .014, "PR_Rust")
        pipe(m, [(0, -.02, z - .13), (0, -.12, z - .10), (0, -.26, z - .03)], .014, "PR_Cast", 6, .04)
    for s in (-1, 1):
        pipe(m, [(0, -c, 5.18), (s * .62, -.012, 5.75)], .006, "PR_Steel", 5); cb(m, s * .62 - .04, s * .62 + .04, -.016, 0, 5.71, 5.79, "PR_Cast", .004)
    cb(m, -.085, .085, -.23, -.02, 2.3, 2.72, "PR_Cast", .012); pipe(m, [(0, -.12, 2.7), (0, -.12, 3.0), (0, -.26, 3.0)], .014, "PR_Cast", 6, .05)
    return m.done()



# ---- paper goods -------------------------------------------------------------------------------------------------------

PAPERS = [("HERALD", "ARMORED CAR", "VANISHES"), ("STAR", "RAIN ENTERS", "NINTH DAY"), ("LEDGER", "MAYOR DENIES", "EVERYTHING"), ("EVENING CALL", "WHO HAS THE", "RUBY?"), ("HERALD", "HARBOR SHUT", "BY FOG"), ("STAR", "SAFE EMPTY", "GUARD GONE")]
MAGS = ["VIGIL", "HUSH", "DIME", "ORBIT", "MASK", "REEL", "GLOBE", "ALIBI", "SPARK", "RIVET"]


def front_page(m, w, h, k, q):
    """Printed top half of a newspaper; lower edge centred on the origin, facing -Y, ink .4 mm proud."""
    name, a, b = PAPERS[k % len(PAPERS)]
    y = -.0004
    text(m, name, 0, h * .84, h * .12, "PR_Ink", y, 0, .2, .62, .22, w * .6, lo=True)
    for z in (.815, .795): flat(m, rect(-w * .46, w * .46, h * z - .0007, h * z + .0007), y, "PR_Ink")
    text(m, a, 0, h * .63, h * .145, "PR_Ink", y, 0, .19, .5, .16, w * .92, lo=True); text(m, b, 0, h * .455, h * .145, "PR_Ink", y, 0, .19, .5, .16, w * .92, lo=True)
    px = -.46 if k % 2 else .06  # picture on one side, columns on the other
    flat(m, rect(w * px, w * (px + .4), h * .05, h * .41), y, "PR_Half")
    flat(m, [(w * px, h * .05), (w * (px + .4), h * .05), (w * (px + .4), h * .13), (w * (px + .27), h * .16), (w * (px + .24), h * .3), (w * (px + .19), h * .34), (w * (px + .14), h * .3), (w * (px + .12), h * .17), (w * px, h * .12)], y * 2, "PR_Ink")
    x0 = -.46 if px > 0 else -.02
    for c in range(2):
        for r in range(6):
            x = w * (x0 + c * .25)
            flat(m, rect(x, x + w * (.225 if r % 4 != 3 else .13), h * (.05 + r * .062), h * (.075 + r * .062)), y, "PR_Half")


def paper_stack(m, x, y, z, k, q, w=.37, d=.29, h=.1, rz=0, tied=False):
    with m.at(x, y, z, rz=rz):
        n = max(2, int(h / .022))
        for i in range(n):
            a, b = q.uniform(-.006, .006), q.uniform(-.006, .006)
            m.box(-w / 2 + a, w / 2 + a, -d / 2 + b, d / 2 + b, h * i / n, h * (i + 1) / n - .001, "PR_NewsEdge" if i < n - 1 else "PR_News", "")
        with m.at(a, -d / 2 + b, h - .001, rx=-90): front_page(m, w, d, k, q)
        if tied:
            for r in (0, 90):
                with m.at(rz=r):
                    a, b = (w, d) if not r else (d, w)
                    P = [(0, -b / 2 - .009, .0), (0, -b / 2 - .009, h + .003), (0, b / 2 + .009, h + .003), (0, b / 2 + .009, 0)]
                    pipe(m, P, .003, "PR_Twine", 4)
            ball(m, (0, 0, h + .006), .009, "PR_Twine", 6, 4)


def magazine(m, k, q, w=.2, h=.275, title=True):
    """Cover facing -Y, spine and back included; lower edge on the origin."""
    bg, fg = HUES[k % 6], HUES[(k * 5 + 3 + k // 6) % 6]
    if fg == bg: fg = HUES[(k + 1) % 6]
    ink = "PR_PrCream" if bg in ("PR_PrBlue", "PR_Ink", "PR_PrRed", "PR_PrSea") else "PR_Ink"
    m.box(-w / 2, w / 2, 0, .006, 0, h, bg)
    y = -.0005
    if title: text(m, MAGS[(k * 7) % 10], 0, h * .79, h * .155, ink, y, 0, .24, .62, .16, w * .88, lo=True)
    s = k % 4
    if s == 0:  # hat and shoulders
        if fg == "PR_Ink": fg = "PR_PrAmber" if bg != "PR_PrAmber" else "PR_PrCream"
        flat(m, circle(0, h * .36, h * .34, 14, h * .32), y, fg)
        flat(m, [(-w * .34, h * .03), (w * .34, h * .03), (w * .27, h * .2), (w * .09, h * .27), (w * .1, h * .42), (w * .3, h * .455), (w * .3, h * .48), (w * .14, h * .5), (w * .1, h * .6), (-w * .1, h * .6), (-w * .14, h * .5), (-w * .3, h * .5), (-w * .3, h * .475), (-w * .1, h * .44), (-w * .09, h * .27), (-w * .27, h * .2)], y * 2, "PR_Ink")
    elif s == 1:  # skyline and moon
        flat(m, circle(w * .12, h * .52, h * .15, 14), y, fg)
        flat(m, [(-w * .5, 0), (w * .5, 0), (w * .5, h * .25), (w * .3, h * .25), (w * .3, h * .42), (w * .1, h * .42), (w * .1, h * .3), (-w * .1, h * .3), (-w * .1, h * .55), (-w * .2, h * .62), (-w * .3, h * .55), (-w * .3, h * .35), (-w * .5, h * .35)], y * 2, "PR_Ink" if bg != "PR_Ink" else "PR_PrBlue")
    elif s == 2:  # face with a red mouth
        flat(m, [(-w * .24, h * .5), (-w * .2, h * .26), (0, h * .1), (w * .2, h * .26), (w * .24, h * .5), (w * .16, h * .68), (-w * .16, h * .68)], y, "PR_PrSkin")
        flat(m, [(-w * .4, h * .04), (-w * .22, h * .3), (-w * .22, h * .56), (w * .1, h * .62), (w * .24, h * .52), (w * .34, h * .1), (w * .44, h * .4), (w * .3, h * .72), (-w * .2, h * .73), (-w * .42, h * .5)], y * 2, "PR_Ink" if bg != "PR_Ink" else "PR_PrAmber")
        flat(m, [(-w * .08, h * .22), (0, h * .195), (w * .08, h * .22), (0, h * .245)], y * 2, "PR_PrRed")
    else:  # burst
        flat(m, [((.42 if i % 2 else .2) * w * cos(2 * pi * i / 18), h * .4 + (.42 if i % 2 else .2) * w * 1.15 * sin(2 * pi * i / 18)) for i in range(18)], y, fg)
        flat(m, circle(0, h * .4, w * .12, 10), y * 2, bg)
    flat(m, rect(-w * .44, w * .1, h * .03, h * .055), y * 3, ink)


def canvas(m, w, y0, z0, y1, z1, n, c1, c2, drop=.17, sag=.02, x=0):
    """Striped awning cloth with a scalloped valance, from the wall edge (y0, z0) to the front bar (y1, z1)."""
    pick = lambda u, v: c1 if int(u * n) % 2 == 0 else c2
    def top(u, v):
        s = sin(pi * v) * sag * (1 + .35 * cos(2 * pi * u * 3))
        return (x + w / 2 - w * u, y0 + (y1 - y0) * v, z0 + (z1 - z0) * v - s)
    sheet(m, top, n, 6, c1, .005, pick=pick)
    def val(u, v):
        t = (u * n) % 1 if u < 1 else 0
        e = drop + .055 * (abs(sin(pi * u * n)) ** .7)
        return (x + w / 2 - w * u, y1 - .004 - .012 * sin(pi * v) * (1 + .5 * cos(u * 17)), z1 + .002 - e * v)
    K = n * 5
    sheet(m, val, K, 1, c1, .004, pick=pick)
    pts = [(p[0], p[1] - .002, p[2]) for p in (val(i / K, 1) for i in range(K + 1))]
    pipe(m, pts, .0055, c2, 3)
    pipe(m, [(x - w / 2 + .01, y1 + .02, z1 - .014), (x + w / 2 - .01, y1 + .02, z1 - .014)], .013, "PR_Cast", 6)


def newsstand():
    m = PM("SM_Newsstand")
    W, O, D, q = "PR_WoodGreen", "PR_Oak", "PR_WoodDark", random.Random(12)
    cb(m, -1.32, 1.32, -.52, .52, 0, .1, D, .01)
    m.box(-1.27, 1.27, .455, .48, .1, 2.36, W)
    for s in (-1, 1):
        for i in range(7):
            y = -.42 + i * .125
            cb(m, s * 1.27 - .014, s * 1.27 + .014, y - .06, y + .06, .1, 2.34, W, .006)
        cb(m, s * 1.265 - .045, s * 1.265 + .045, -.525, -.435, .095, 2.36, W, .01); cb(m, s * 1.265 - .045, s * 1.265 + .045, .435, .525, .095, 2.36, W, .01)
        cb(m, s * 1.285 - .025, s * 1.285 + .025, -.44, .44, .93, 1.0, W, .006)
    # counter front with raised panels, then the counter
    m.box(-1.22, 1.22, -.47, -.445, .1, .95, D)
    for i in range(4):
        x = -.915 + i * .61
        cb(m, x - .26, x + .26, -.49, -.465, .2, .85, W, .012)
        rib(m, rect(x - .285, x + .285, .165, .885), .035, -.47, W, .028, True)
    cb(m, -1.34, 1.34, -.60, -.05, .955, 1.0, O, .012)
    cb(m, -1.2, 1.2, -.58, -.47, .905, .957, W, .012)
    # roof and name board
    with m.at(0, 0, 2.52, rx=-5): 
        cb(m, -1.46, 1.46, -.50, .62, -.02, .02, D, .008)
        m.box(-1.47, 1.47, -.505, .63, .019, .03, "PR_Galv")
        for i in range(9): cb(m, -1.44 + i * .36 - .012, -1.44 + i * .36 + .012, -.505, .63, .028, .052, "PR_Galv", .005)
    for s in (-1, 1): prism_x(m, [(-.5, 2.33), (.5, 2.33), (.5, 2.50 - .044), (-.5, 2.50 + .040)], s * 1.29 - .02, s * 1.29 + .02, W)
    m.box(-1.27, 1.27, .455, .50, 2.35, 2.455, W)
    cb(m, -1.4, 1.4, -.585, -.525, 2.30, 2.72, W, .01)
    rib(m, rect(-1.375, 1.375, 2.325, 2.695), .035, -.585, "PR_Brass", .012, True)
    text(m, "NEWS", 0, 2.385, .25, "PR_PrCream", -.585, .018, .24, .8, .26)
    for s in (-1, 1):
        text(m, "PAPERS" if s < 0 else "CIGARS", s * .93, 2.455, .11, "PR_PrAmber", -.5856, 0, .2, .62, .22)
        text(m, "5 CENTS" if s < 0 else "CANDY", s * .93, 2.36, .055, "PR_PrCream", -.5856, 0)
    canvas(m, 2.74, -.60, 2.29, -1.30, 2.02, 14, "PR_CanvasRed", "PR_CanvasCream", .13, .03)
    for x in (-1.33, 1.33):
        pipe(m, [(x, -.53, 1.72), (x, -1.28, 2.0)], .011, "PR_Cast", 6); pipe(m, [(x, -.56, 2.19), (x, -1.28, 1.99)], .009, "PR_Cast", 6)
    for x in (-.62, .62):  # shaded bulbs inside
        pipe(m, [(x, -.12, 2.5), (x, -.12, 2.34)], .008, "PR_Ink", 6)
        shade(m, x, -.12, 2.34, W)
        ball(m, (x, -.12, 2.262), .034, "PR_Bulb", 10, 7, (1, 1, 1.25))
    # magazine racks on the back wall
    k = 0
    for r, z in enumerate((1.12, 1.44, 1.76)):
        y = .30 + r * .035
        cb(m, -1.22, 1.22, y - .012, .46, z - .02, z, D, .005); cb(m, -1.22, 1.22, y - .03, y - .016, z - .02, z + .05, O, .004)
        for i in range(10):
            with m.at(-1.045 + i * .232 + q.uniform(-.008, .008), y + .012, z + .001, rx=-12, ry=q.uniform(-2, 2)): magazine(m, k, q, title=r > 0)
            k += 1
    pipe(m, [(-1.2, -.505, 2.262), (1.2, -.505, 2.262)], .004, "PR_Steel", 5)
    for i in range(6):  # comics pegged on a wire
        x = (-1.05, -.82, -.59, .59, .82, 1.05)[i]
        with m.at(x, -.512, 1.99, ry=q.uniform(-3, 3)): magazine(m, k + i, q, .19, .265)
        cb(m, x - .008, x + .008, -.522, -.496, 2.235, 2.275, O, .002)
    k += 6
    for i, x in enumerate((-1.02, -.56, .56, 1.02)): paper_stack(m, x, -.40, 1.0, i, q, h=(.10, .07, .13, .05)[i], rz=q.uniform(-4, 4))
    for i in range(3):  # cigar boxes, one open
        z = 1.0 + i * .052
        cb(m, -.24, -.02, -.30, -.12, z, z + .05, ("PR_Oak", "PR_PrRed", "PR_Oak")[i], .003)
    with m.at(-.13, -.12, 1.156, rx=-68): m.box(-.11, .11, -.002, .004, 0, .17, "PR_PrCream"); text(m, "PELICAN", 0, .06, .035, "PR_PrRed", -.0025, 0, fit=.19)
    for i in range(8): pipe(m, [(-.225 + i * .0265, -.29, 1.160), (-.225 + i * .0265, -.13, 1.160)], .009, "PR_WoodDark", 6)
    for i in range(3):  # sweet jars
        x = .10 + i * .115
        turn(m, [(.045, 1.0), (.05, 1.01), (.05, 1.10), (.036, 1.12), (.036, 1.13)], ("PR_PrRed", "PR_PrAmber", "PR_PrCream")[i], 12, (x, -.2, 0)); turn(m, [(.04, 1.128), (.04, 1.145), (.012, 1.152), (.014, 1.168)], "PR_Steel", 12, (x, -.2, 0))
    # low bench with today's bundles
    cb(m, -1.15, .66, -.97, -.62, .38, .415, O, .008)
    for x in (-1.05, -.25, .56): cb(m, x - .03, x + .03, -.93, -.66, 0, .382, D, .008)
    cb(m, -1.05, .56, -.81, -.78, .12, .18, D, .006)
    for i in range(4): paper_stack(m, -.92 + i * .45, -.795, .415, (i * 2 + 1) % 6, q, h=(.16, .10, .20, .08, .14)[i], rz=q.uniform(-4, 4))
    paper_stack(m, -.55, -.80, 0, 2, q, h=.2, rz=12, tied=True)
    # hinged shutters thrown open, each with its own rack
    for s in (-1, 1):
        with m.at(s * 1.30, -.50, 0, rz=-s * 28):
            with m.at(s * .34, 0, 0):
                cb(m, -.31, .31, -.004, .03, 1.02, 2.24, W, .008); rib(m, rect(-.29, .29, 1.04, 2.22), .04, -.004, W, .012, True)
                for r, z in enumerate((1.09, 1.46, 1.83)):
                    cb(m, -.27, .27, -.065, -.004, z - .018, z, O, .004); cb(m, -.27, .27, -.078, -.064, z - .018, z + .045, O, .004)
                    for i in (-1, 1):
                        with m.at(i * .13, -.05, z + .001, rx=-8): magazine(m, k, q, .22, .30)
                        k += 1
            for z in (1.15, 2.1): turn(m, [(.012, z - .05), (.012, z + .05)], "PR_Brass", 8, (0, -.004, 0))
    # headline board leaning on the bench
    with m.at(.98, -1.0, 0, rx=-14):
        cb(m, -.24, .24, -.012, .012, 0, .74, D, .006); flat(m, rect(-.215, .215, .03, .71), -.0128, "PR_PrCream")
        text(m, "EXTRA", 0, .575, .11, "PR_PrRed", -.0134, 0, .24, fit=.39)
        for i, t in enumerate(("BANK", "GUARD", "TALKS")): text(m, t, 0, .405 - i * .15, .125, "PR_Ink", -.0134, 0, .24, fit=.39)
    return m.done()


def shade(m, x, y, z, mat):
    """Enamelled reflector hanging from z, white inside."""
    turn(m, [(.118, z - .0875), (.125, z - .087), (.12, z - .075), (.032, z - .022), (.02, z)], mat, 16, (x, y, 0), crease=60, caps=False)
    turn(m, [(.03, z - .036), (.118, z - .0875)], "PR_Porcelain", 16, (x, y, 0), caps=False)


def prism_x(m, poly, x0, x1, mat, b=0, side=None, smooth=False):
    """Outline in (y, z) pulled along X."""
    with m.at(rz=90): prism(m, poly, -x1, -x0, mat, b, True, smooth, side)


def refuse():
    m = PM("SM_Dumpster_Period")
    S, q = "PR_Cast", random.Random(21)
    # riveted sheet-iron refuse chest on cast wheels
    with m.at(-.55, 0, 0):
        w, z0, zf, zb, yf, yb = .66, .13, .86, 1.12, -.40, .38
        side = [(yf, z0 + .05), (yf + .06, z0), (yb, z0), (yb, zb), (yb - .12, zb), (yf, zf)]
        prism_x(m, side, -w, w, "PR_Rust")
        for s in (-1, 1):
            with m.at(rz=s * 90):
                P = side if s > 0 else [(-a, b) for a, b in side][::-1]
                rib(m, offset(P, .022), .045, -w, S, .008, True)
                a, b = (P[0], P[4]) if s > 0 else (P[-1], P[1])
                cx = .02 * s
                rib(m, [(cx, z0 + .02), (cx, .98)], .045, -w, S, .008)
                for i in range(7): rivet(m, cx, -w - .008, z0 + .09 + i * .125, .009, S)
                for i in range(5): rivet(m, (yf + .10 + i * .14) * s, -w - .008, z0 + .022, .009, S)
                for i in range(6): rivet(m, (yb - .022) * s, -w - .008, z0 + .1 + i * .155, .009, S)
                pipe(m, [(.16 * s - .07, -w, .72), (.16 * s - .07, -w - .05, .70), (.16 * s + .07, -w - .05, .70), (.16 * s + .07, -w, .72)], .011, S, 6, .025)
        for x in (-w + .02, 0, w - .02): cb(m, x - .025, x + .025, yf - .009, yf + .004, z0 + .06, zf - .005, S, .003); [rivet(m, x, yf - .009, z0 + .11 + i * .11, .009, S) for i in range(6)]
        for z in (z0 + .08, zf - .03): cb(m, -w + .046, -.026, yf - .008, yf + .004, z - .022, z + .022, S, .003); cb(m, .026, w - .046, yf - .008, yf + .004, z - .022, z + .022, S, .003)
        text(m, "SANITATION", -.33, .55, .075, "PR_PrCream", yf - .0006, 0, .2, .6, .22, .52); text(m, "DISTRICT 7", -.33, .44, .06, "PR_PrCream", yf - .0006, 0, .2, .6, .22, .46)
        text(m, "NO HOT ASHES", .33, .50, .05, "PR_PrCream", yf - .0006, 0, .2, .6, .22, .52)
        # two sloping lids, one propped open on a stick
        sl = math.degrees(math.atan2(zb - zf, yb - .12 - yf)); L = math.hypot(zb - zf, yb - .12 - yf)
        for i, op in enumerate((0, 24)):
            x = (-.335, .335)[i]
            with m.at(x, yb - .12, zb + .006, rx=sl - op):
                cb(m, -.322, .322, -L - .035, .0, 0, .012, "PR_Rust", .003)
                for a in (-.27, .27): cb(m, a - .02, a + .02, -L - .01, -.02, .011, .024, S, .003)
                cb(m, -.322, .322, -L - .037, -L - .027, -.03, .012, "PR_Rust", .003)
                pipe(m, [(-.07, -L + .06, .012), (-.07, -L + .06, .05), (.07, -L + .06, .05), (.07, -L + .06, .012)], .009, S, 6, .02)
                for a in (-.2, .2): pipe(m, [(a - .05, .004, .006), (a + .05, .004, .006)], .014, S, 8)
        flat_top = [(.03, yf + .02, zf - .01), (w - .02, yf + .02, zf - .01), (w - .02, yb - .13, zb - .02), (.03, yb - .13, zb - .02)]
        m.face([(x, y, z + .022) for x, y, z in flat_top], "PR_Void")
        for a, b, r, c in ((.18, -.24, .085, "PR_News"), (.36, -.16, .10, "PR_Twine"), (.52, -.25, .08, "PR_NewsEdge"), (.30, -.31, .055, "PR_Half"), (.47, -.05, .09, "PR_News")):
            crumple(m, a, b, zf + (b - yf) * (zb - zf) / (yb - .12 - yf) + .02, r, c, q)
        pipe(m, [(.60, -.30, .88), (.60, -.37, 1.12)], .012, "PR_Pine", 6)
        for x in (-.5, .5):
            for y in (-.27, .27):
                with m.at(x, y, .075, rz=90): turn_y(m, .075, .045, S, 16); turn_y(m, .025, .07, "PR_Rust", 8)
                for s in (-1, 1): cb(m, x + s * .032 - .006, x + s * .032 + .006, y - .035, y + .035, .055, .14, S, .002)
    with m.at(.42, .06, 0, rz=20): ash_can(m, 5, 1, .235, .70, 16)
    with m.at(.95, .14, 0, rz=70): ash_can(m, 9, 0, .235, .70, 16)
    with m.at(1.30, .26, .262, rx=-90 + 14, ry=0, rz=8): can_lid(m, .235, 24)
    # slatted wood bin with bottles
    with m.at(1.32, -.24, 0, rz=-9):
        for i in range(3):
            for s in (-1, 1): cb(m, -.21, .21, s * .15 - .008, s * .15 + .008, .02 + i * .095, .10 + i * .095, "PR_Pine", .003); cb(m, s * .202 - .008, s * .202 + .008, -.142, .142, .02 + i * .095, .10 + i * .095, "PR_Pine", .003)
        m.box(-.195, .195, -.143, .143, .015, .03, "PR_WoodDark")
        for i, (x, y, a, b) in enumerate(((-.13, -.07, 6, 4), (-.03, .05, -8, 9), (.07, -.05, 5, -10), (.14, .06, -6, -8), (-.12, .07, 9, 0))):
            with m.at(x, y, .032, rx=a, ry=b): turn(m, [(.034, 0), (.036, .005), (.036, .16), (.03, .19), (.014, .235), (.013, .28), (.016, .283), (.016, .295)], ("PR_PrSea", "PR_WoodDark", "GlassDark", "PR_PrSea", "GlassDark")[i], 9)
    paper_stack(m, .72, -.36, 0, 4, q, .42, .30, .17, 24, True)
    for i in range(3): crumple(m, (.30, 1.02, .05)[i], (-.42, -.32, -.52)[i], (.05, .035, .03)[i], (.055, .042, .035)[i], ("PR_News", "PR_Half", "PR_News")[i], q)
    return m.done()


def crumple(m, x, y, z, r, mat, q):
    """Balled paper or rag: a sphere with hard random dents."""
    n, k = 11, 7
    R = [[r * q.uniform(.78, 1.06) for _ in range(n)] for _ in range(k + 1)]
    m.loft([[(x + R[i][j] * sin(t) * cos(a), y + R[i][j] * sin(t) * sin(a), z - R[i][0 if i in (0, k) else j] * .85 * cos(t)) for j, a in enumerate(2 * pi * j / n + .3 * (i % 2) for j in range(n))]
            for i, t in enumerate(max(.12, min(pi - .12, pi * i / k)) for i in range(k + 1))], mat, True, False)


def bench():
    m = PM("SM_Bench")
    I = "PR_Cast"
    back = bez((.27, 0, .012), (.13, 0, .18), (.12, 0, .33), (.195, 0, .44), 9) + bez((.195, 0, .44), (.25, 0, .54), (.27, 0, .70), (.345, 0, .88), 8)[1:]
    for x in (-.78, 0, .78):
        with m.at(x, 0, 0, rz=90):
            ribbon3(m, back, .045, .026, I)
            ribbon3(m, bez((-.31, 0, .012), (-.15, 0, .16), (-.33, 0, .28), (-.225, 0, .43), 10), .045, .026, I)
            ribbon3(m, bez((-.245, 0, .425), (-.1, 0, .455), (.05, 0, .40), (.19, 0, .425), 8), .045, .026, I)
            ribbon3(m, bez((-.225, 0, .16), (-.1, 0, .30), (.08, 0, .30), (.175, 0, .16), 10), .03, .014, I)
            ribbon3(m, spiral(-.02, .335, .068, .014, 90, 540, 18), .028, .011, I)
            for a in (-.31, .27): cb(m, a - .045, a + .045, -.035, .035, 0, .018, I, .005)
            if x:
                ribbon3(m, bez((.275, 0, .665), (.1, 0, .70), (-.1, 0, .66), (-.2, 0, .675), 9) + spiral(-.2, .625, .05, .014, 90, 470, 16)[1:], .05, .014, I)
                ribbon3(m, bez((-.236, 0, .595), (-.285, 0, .52), (-.27, 0, .47), (-.232, 0, .43), 6), .04, .014, I)
    def slat(y, z, a, w=.062):
        with m.at(0, y, z, rx=a): cb(m, -.88, .88, -w / 2, w / 2, 0, .024, "PR_WoodGreen", .007)
        for x in (-.78, 0, .78):
            with m.at(x, y, z, rx=a): turn(m, [(.010, .022), (.009, .027), (.004, .029)], "PR_Steel", 8, crease=180)
    for i in range(6):
        y = -.225 + i * .0755
        slat(y, .4375 + (.007, .011, .008, .001, -.004, -.004)[i], (5, 0, -4, -6, -3, 4)[i])
    for i in range(5):
        t = (.15, .34, .53, .72, .91)[i]
        P = bez((.195, 0, .44), (.25, 0, .54), (.27, 0, .70), (.345, 0, .88), 100)
        p, d = P[int(t * 100)], (P[int(t * 100) + 1] - P[int(t * 100) - 1]).normalized()
        a = math.degrees(math.atan2(d.z, d.x))  # lies on the front of the back rail
        n = V((-d.z, 0, d.x))
        slat(p.x + n.x * .013, p.z + n.z * .013, a, .068)
    return m.done()


def fire_alarm():
    m = PM("SM_FireAlarmBox")
    R, I = "PR_PrBlue", "PR_Cast"
    z = octa_base(m, I, .72, .40, False)
    shaft(m, z, 1.06, .062, .05, I, 10, 40)
    turn(m, [(.05, 1.055), (.06, 1.07), (.11, 1.10), (.125, 1.115), (.125, 1.13)], I, 20)
    Z = 1.125
    house = [(-.15, Z), (.15, Z), (.15, Z + .37), (0, Z + .50), (-.15, Z + .37)]
    prism(m, house, -.095, .095, R, .008)
    roof = [(-.185, Z + .345), (0, Z + .505), (.185, Z + .345), (.185, Z + .375), (0, Z + .54), (-.185, Z + .375)]
    prism(m, roof, -.125, .125, R, .006)
    cb(m, -.17, .17, -.115, .115, Z - .012, Z + .025, R, .008)
    for s in (0, 180):  # both faces carry the name, the street side has the pull
        with m.at(rz=s):
            rib(m, [(-.128, Z + .04), (.128, Z + .04), (.128, Z + .352), (0, Z + .462), (-.128, Z + .352)], .014, -.095, R, .009, True)
            text(m, "POLICE", 0, Z + .285, .066, "PR_Cream", -.095, .006, .22, .66, fit=.225)
            if s:
                text(m, "PORT", 0, Z + .17, .05, "PR_Cream", -.095, .005); text(m, "SORROW", 0, Z + .10, .05, "PR_Cream", -.095, .005, fit=.21)
                continue
            text(m, "BOX 317", 0, Z + .252, .02, "PR_Cream", -.095, .004)
            prism(m, rect(-.088, .088, Z + .07, Z + .238, .012), -.108, -.09, R, .004, False)
            prism(m, rect(-.066, .066, Z + .118, Z + .222, .006), -.1125, -.107, "PR_PrCream", 0, False)
            text(m, "CALL BOX", 0, Z + .200, .0125, "PR_PrRed", -.1129, 0, fit=.115); text(m, "OFFICERS ONLY", 0, Z + .182, .0115, "PR_Ink", -.1129, 0, fit=.12)
            rib(m, rect(-.066, .066, Z + .118, Z + .222), .007, -.1125, "PR_Brass", .004, True)
            pipe(m, [(-.026, -.112, Z + .158), (-.026, -.128, Z + .150), (-.026, -.128, Z + .128), (.026, -.128, Z + .128), (.026, -.128, Z + .150), (.026, -.112, Z + .158)], .0055, "PR_Porcelain", 8, .008)
            flat(m, rect(-.006, .006, Z + .124, Z + .172), -.1131, "PR_Ink")
            for x in (-.05, .05): rivet(m, x, -.108, Z + .092, .006, "PR_Brass", 8)
            turn_key(m, 0, -.108, Z + .092)
            for h in (Z + .10, Z + .21): pipe(m, [(-.0905, -.104, h - .02), (-.0905, -.104, h + .02)], .006, I, 8)
    turn(m, [(.03, Z + .515), (.03, Z + .555), (.022, Z + .57), (.022, Z + .60), (.05, Z + .625), (.056, Z + .64), (.056, Z + .652)], I, 20)
    turn(m, [(.048, Z + .65), (.06, Z + .68), (.063, Z + .71), (.056, Z + .745), (.038, Z + .77), (.03, Z + .777)], "PR_AlarmLamp", 20, crease=180)
    turn(m, [(.04, Z + .772), (.04, Z + .78), (.016, Z + .795), (.01, Z + .81), (.013, Z + .82), (.003, Z + .84)], I, 16)
    for k in range(4):  # lamp guard
        a = pi / 2 * k + pi / 4
        pipe(m, [(r * cos(a), r * sin(a), Z + h) for r, h in ((.054, .648), (.069, .69), (.069, .73), (.052, .768), (.036, .781))], .0035, I, 6)
    pipe(m, [(.071 * cos(2 * pi * k / 20), .071 * sin(2 * pi * k / 20), Z + .71) for k in range(20)], .0035, I, 5, closed=True)
    return m.done()


def turn_key(m, x, y, z):
    prism(m, circle(x, z, .013, 14), y - .005, y + .001, "PR_Brass", .002, False); flat(m, rect(x - .0018, x + .0018, z - .006, z + .006), y - .0054, "PR_Ink")


def traffic_signal():
    m = PM("SM_TrafficSignal")
    I, G = "PR_Cast", "PR_Post"
    z = octa_base(m, I, .9, .5)
    shaft(m, z, 2.62, .075, .055, I)
    turn(m, [(.055, 2.61), (.075, 2.64), (.13, 2.67), (.14, 2.685), (.14, 2.70)], I, 24)
    Z, H, w = 2.70, .74, .165
    cb(m, -w - .02, w + .02, -w - .02, w + .02, Z - .005, Z + .045, G, .012); cb(m, -w, w, -w, w, Z + .04, Z + H, G, .018)
    cb(m, -w - .035, w + .035, -w - .035, w + .035, Z + H - .012, Z + H + .03, G, .012); cb(m, -w - .01, w + .01, -w - .01, w + .01, Z + H + .028, Z + H + .055, G, .012)
    turn(m, [(.13, Z + H + .05), (.12, Z + H + .075), (.07, Z + H + .115), (.03, Z + H + .13), (.022, Z + H + .15), (.034, Z + H + .165), (.038, Z + H + .185), (.028, Z + H + .205), (.012, Z + H + .22), (.01, Z + H + .27), (.003, Z + H + .33)], G, 20, crease=50)
    for k in range(4):
        with m.at(rz=90 * k):
            ax = "NS" if k % 2 == 0 else "EW"
            rib(m, rect(-w + .022, w - .022, Z + .062, Z + H - .024), .012, -w, G, .008, True)
            rib(m, [(-w + .03, Z + .385), (w - .03, Z + .385)], .012, -w, G, .008)
            for zc, col, word in ((Z + .555, "Red", "STOP"), (Z + .215, "Green", "GO")):
                with m.at(0, -w, zc, rx=90):
                    turn(m, [(.126, -.002), (.126, .012), (.118, .018), (.108, .018), (.108, .004)], G, 28, caps=False)
                    turn(m, [(.109, .004), (.104, .012), (.08, .022), (.04, .029), (.01, .031)], f"PR_{ax}{col}", 28, crease=180)
                text(m, word, 0, zc - .029, .058, "PR_Ink", -w - .0325, 0, .2, .62, .2, .135)
                a = lambda u: rad(200 - 220 * u)
                sheet(m, lambda u, v: (.122 * cos(a(u)), -w - .004 - v * (.055 + .135 * max(0, sin(a(u)) * .75 + .25)), zc + .122 * sin(a(u))), 16, 2, G, .005, "PR_Ink")
            for x in (-.125, .125):
                for zc in (Z + .085, Z + H - .05): rivet(m, x, -w, zc, .007, "PR_Brass", 8)
    return m.done()


def street_clock():
    m = PM("SM_StreetClock")
    I, B = "PR_Cast", "PR_Brass"
    z = octa_base(m, I, 1.05, .78)
    shaft(m, z, 2.72, .098, .072, I)
    turn(m, [(.072, 2.71), (.078, 2.74), (.105, 2.77), (.12, 2.80), (.12, 2.82), (.075, 2.84), (.06, 2.88), (.06, 3.16)], I, 24)
    Z, r, d = 3.60, .46, .145
    for s in (-1, 1):  # scrolls carrying the drum, and the jeweller's board
        X = lambda P: [(s * p[0], p[1], p[2]) for p in P]
        ribbon3(m, X([tuple(p) for p in bez((.055, 0, 2.90), (.16, 0, 2.88), (.44, 0, 2.98), (.40, 0, 3.22), 12)] + spiral(.335, 3.22, .065, .014, 0, 460, 18)[1:]), .05, .018, I)
        ball(m, (s * .335, 0, 3.22), .022, B, 8, 6)
    cb(m, -.44, .44, -.08, .08, 2.965, 3.085, "PR_Black", .008)
    for k in (0, 180):
        with m.at(rz=k):
            rib(m, rect(-.43, .43, 2.975, 3.075), .008, -.08, B, .005, True); text(m, "VOSS JEWELER", 0, 2.999, .052, B, -.08, .004, .2, .62, .24, .8)
    turn(m, [(.06, 3.1), (.10, 3.12), (.13, 3.16)], I, 20)
    with m.at(0, 0, Z, rx=90):
        turn(m, [(r, -d + .02), (r + .012, -d + .03), (r + .012, -.03), (r + .028, -.022), (r + .028, .022), (r + .012, .03), (r + .012, d - .03), (r, d - .02)], I, 48, caps=False)
        for e in (1, -1):
            P = [(r - .001, d - .022), (r + .022, d - .018), (r + .028, d), (r + .012, d + .016), (r - .025, d + .012), (r - .035, d - .008), (r - .035, d - .02)]
            with m.at(rx=0 if e > 0 else 180): turn(m, P, I, 48, caps=False)
    for k in (0, 180):
        with m.at(0, 0, Z, rz=k):
            y = -d + .012
            flat(m, circle(0, 0, r - .032, 48), y, "PR_Dial")
            rib(m, circle(0, 0, r - .062, 48), .005, y - .001, "PR_Ink", 0, True); rib(m, circle(0, 0, r - .155, 36), .003, y - .001, "PR_Ink", 0, True)
            for i in range(60):
                with m.at(ry=6 * i): flat(m, rect(-.0045 if i % 5 == 0 else -.0018, .0045 if i % 5 == 0 else .0018, r - .062, r - .042), y - .001, "PR_Ink")
            for i, t in enumerate(("XII", "I", "II", "III", "IIII", "V", "VI", "VII", "VIII", "IX", "X", "XI")):
                with m.at(ry=30 * i): text(m, t, 0, r - .146, .074, "PR_Ink", y - .001, 0, .17, .62, .12, .125)
            for ang, L, w, yy in ((68.5, .215, .026, .008), (102, .335, .018, .013)):  # 2:17
                with m.at(ry=ang): prism(m, [(-w * .35, -.07), (w * .35, -.07), (w * .3, L * .5), (w, L * .66), (w * .35, L * .84), (0, L), (-w * .35, L * .84), (-w, L * .66), (-w * .3, L * .5)], y - yy - .003, y - yy, "PR_Ink", 0)
            prism(m, circle(0, 0, .022, 16), y - .02, y, B, .004, False)
    turn(m, [(.10, Z + r + .005), (.12, Z + r + .02), (.12, Z + r + .035), (.07, Z + r + .05), (.05, Z + r + .09), (.06, Z + r + .105), (.075, Z + r + .15), (.055, Z + r + .19), (.02, Z + r + .205), (.014, Z + r + .26), (.03, Z + r + .28), (.022, Z + r + .305), (.004, Z + r + .37)], I, 20, crease=50)
    for s in (-1, 1): ribbon3(m, [(s * p[0], p[1], p[2]) for p in spiral(.19, Z + r + .0, .075, .014, 200, -240, 18)], .04, .014, I); ball(m, (s * .19, 0, Z + r), .018, B, 8, 6)
    return m.done()


def awning():
    m = PM("SM_Awning")
    I = "PR_Cast"
    cb(m, -1.55, 1.55, -.13, -.0, 3.12, 3.24, "PR_WoodGreen", .012); cb(m, -1.57, 1.57, -.16, -.0, 3.232, 3.262, "PR_WoodGreen", .008)
    canvas(m, 3.0, -.075, 3.12, -1.22, 2.50, 15, "PR_CanvasGreen", "PR_CanvasCream", .2, .03)
    for x in (-1.47, 0, 1.47):
        pipe(m, [(x, -.02, 2.42), (x, -1.2, 2.482)], .013, I, 8); cb(m, x - .03, x + .03, -.02, 0, 2.33, 2.5, I, .004)
        for z in (2.36, 2.47): hexnut(m, x, -.02, z, .010, .008, "PR_Rust")
    for x in (-1.47, 1.47): pipe(m, [(x, -.05, 3.03), (x, -1.19, 2.47)], .010, I, 6)
    pipe(m, [(-1.5, -.075, 3.115), (1.5, -.075, 3.115)], .028, "PR_WoodDark", 10)
    cb(m, 1.30, 1.40, -.05, 0, 1.25, 1.42, I, .008); pipe(m, [(1.35, -.03, 1.4), (1.35, -.03, 3.12)], .009, I, 6)  # winding gear
    pipe(m, [(1.35, -.05, 1.33), (1.35, -.09, 1.33), (1.35, -.09, 1.2), (1.35, -.15, 1.2)], .008, "PR_Steel", 6, .01); turn_yat(m, 1.35, -.17, 1.2, .016, .07, "PR_WoodDark")
    return m.done()


def turn_yat(m, x, y, z, r, h, mat, n=10):
    with m.at(x, y, z): turn_y(m, r, h, mat, n)



# ---- posters -----------------------------------------------------------------------------------------------------------

def mirror(half):
    return half + [(-x, z) for x, z in half[::-1] if abs(x) > 1e-6]


def move(poly, x, z, s=1, sx=None, a=0):
    c, d = cos(rad(a)), sin(rad(a))
    return [(x + (p * c * (sx or 1) - q * d) * s, z + (p * d * (sx or 1) + q * c) * s) for p, q in poly]


TRENCH = mirror([(0, 1.0), (.03, .985), (.05, .99), (.062, .95), (.066, .925), (.125, .905), (.12, .892), (.05, .888), (.046, .85), (.07, .835), (.075, .80), (.155, .77), (.18, .70), (.19, .55), (.175, .43), (.14, .43), (.135, .52), (.128, .46), (.165, .20), (.10, .195), (.095, .04), (.125, 0), (.035, 0), (.025, .19), (0, .19)])


class Print:
    """Paper on a wall with inks laid over it, each layer a hair in front of the last."""

    def __init__(self, m, w, h, mat, torn=0):
        self.m, self.n, self.w, self.h = m, 1, w, h
        a = w / 2
        P = rect(-a, a, 0, h)
        if torn:  # lower right corner has lifted and curled
            P = [(-a, 0), (a - torn, 0), (a, torn * .8), (a, h), (-a, h)]
            back = [(a - torn, -.003, 0), (a, -.003, torn * .8), (a - torn * .35, -.022, torn * .95), (a - torn * .95, -.020, torn * .42)]
            m.face(back, "PR_NewsEdge"); m.face([(x, y + .0012, z) for x, y, z in back[::-1]], "PR_NewsEdge")
        prism(m, P, -.003, 0, mat, 0, False, side="PR_NewsEdge")

    def ink(self, poly, mat):
        self.n += 1
        flat(self.m, poly, -.003 - self.n * .00026, mat)

    def line(self, pts, w, mat, closed=False):
        self.n += 1
        rib(self.m, pts, w, -.003 - self.n * .00026, mat, 0, closed)

    def say(self, s, z, h, mat, x=0, fit=None, **k):
        self.n += 1
        text(self.m, s, x, z, h, mat, -.003 - self.n * .00026, 0, k.get("wt", .2), k.get("w", .55), .18, fit or self.w * .9)
        self.n += .5


def poster_rain(m, torn=0):
    """Film: The Long Wet Night."""
    p = Print(m, .70, 1.04, "PR_PrBlue", torn)
    p.ink([(-.30, .235), (.30, .235), (.12, .86), (.04, .86)], "PR_PrSea")
    p.ink([(-.215, .235), (.20, .235), (.105, .86), (.055, .86)], "PR_PrAmber")
    p.ink(circle(-.005, .255, .29, 28, .062), "PR_PrAmber"); p.ink(circle(-.005, .255, .20, 24, .040), "PR_PrCream")
    p.ink([(-.10, .262), (.09, .262), (.30, .178), (-.03, .150)], "PR_Ink")
    p.ink(move(TRENCH, -.005, .255, .50), "PR_Ink")
    p.line([(.08, 1.04), (.08, .905)], .012, "PR_Ink"); p.ink([(.02, .862), (.14, .862), (.115, .895), (.095, .915), (.065, .915), (.045, .895)], "PR_Ink")
    q = random.Random(2)
    p.n += 1
    for i in range(38):
        x, z, l = q.uniform(-.33, .33), q.uniform(.27, .98), q.uniform(.03, .08)
        if abs(x) > .105 or z > .78:
            x1 = max(-.345, x - l * .22)
            flat(m, [(x1, z - l), (x1 + .0028, z - l), (x + .0028, z), (x, z)], -.003 - p.n * .00026, "PR_PrCream")
    p.ink(rect(-.35, .35, .0, .215), "PR_PrCream")
    p.say("THE LONG", .148, .046, "PR_Ink", wt=.22); p.say("WET NIGHT", .052, .088, "PR_PrRed", wt=.24)
    p.say("VERA LANE - JACK MORROW", .018, .021, "PR_Ink", wt=.18)
    p.say("NOBODY WALKS HOME DRY", .985, .024, "PR_PrCream", x=-.13, fit=.38)


def poster_lied(m, torn=0):
    """Film: She Lied Twice."""
    p = Print(m, .70, 1.04, "PR_PrRed", torn)
    for i in range(9): p.n = 2; p.ink([(-.35, .30 + i * .082), (.35, min(1.03, .37 + i * .082)), (.35, min(1.04, .40 + i * .082)), (-.35, .33 + i * .082)], "PR_PrAmber")
    p.n = 4
    p.ink([(-.33, .235), (.35, .235), (.35, .27), (.27, .345), (.12, .385), (-.10, .385), (-.24, .345), (-.33, .28)], "PR_Ink")
    p.ink([(-.075, .30), (.085, .30), (.07, .47), (-.055, .47)], "PR_PrSkin")
    hair = [(-.115, .72), (-.165, .66), (-.175, .57), (-.21, .50), (-.185, .43), (-.12, .395), (-.075, .44), (-.09, .52), (0, .60), (.10, .52), (.085, .44), (.13, .39), (.20, .43), (.215, .51), (.175, .58), (.175, .66), (.12, .73)]
    p.ink(hair, "PR_Ink")
    p.ink([(-.122, .66), (-.125, .57), (-.108, .50), (-.065, .435), (-.012, .405), (.022, .405), (.075, .44), (.115, .505), (.130, .575), (.125, .66)], "PR_PrSkin")
    p.ink([(.012, .66), (.016, .60), (.038, .545), (.018, .528), (.030, .505), (.022, .47), (.030, .405), (.075, .44), (.115, .505), (.130, .575), (.125, .66)], "PR_PrBlue")
    p.ink([(-.045, .478), (-.012, .493), (.005, .487), (.022, .493), (.055, .478), (.022, .455), (-.012, .455)], "PR_PrRed"); p.line([(-.044, .478), (.005, .474), (.054, .478)], .004, "PR_Ink")
    p.line([(-.100, .592), (-.078, .604), (-.045, .602), (-.022, .588)], .010, "PR_Ink"); p.line([(-.090, .580), (-.062, .574), (-.032, .580)], .004, "PR_Ink"); p.line([(-.108, .600), (-.120, .612)], .005, "PR_Ink")
    p.line([(-.108, .628), (-.07, .643), (-.025, .632)], .006, "PR_Ink"); p.line([(.045, .592), (.07, .600), (.105, .590)], .008, "PR_Ink")
    p.ink(move(circle(0, 0, .30, 30, .066), .0, .678, a=9), "PR_Ink"); p.ink(move([(-.125, 0), (.125, 0), (.115, .10), (.05, .125), (0, .108), (-.06, .13), (-.115, .09)], .0, .69, a=9), "PR_Ink")
    p.ink(move([(-.128, .012), (.128, .012), (.126, .04), (-.126, .04)], 0, .69, a=9), "PR_PrCream")
    for i in range(11): a = rad(200 + 14 * i); p.n = 18; p.ink(circle(.01 + .088 * cos(a), .372 + .045 * sin(a), .0085, 8), "PR_PrCream")
    p.n = 19
    p.line([(q[0], q[2]) for q in bez((.215, 0, .44), (.33, 0, .60), (.10, 0, .66), (.235, 0, .78), 9) + bez((.235, 0, .78), (.31, 0, .85), (.20, 0, .90), (.265, 0, .97), 6)[1:]], .007, "PR_PrCream"); p.line([(.175, .405), (.215, .44)], .010, "PR_PrCream")
    p.ink(rect(-.35, .35, 0, .235), "PR_Ink"); p.say("SHE LIED", .135, .078, "PR_PrAmber", wt=.22); p.say("TWICE", .040, .078, "PR_PrCream", wt=.24, w=.8)
    p.say("A MERIDIAN PICTURE", .013, .017, "PR_PrAmber", fit=.4)
    p.say("LOLA VANCE", .955, .042, "PR_PrCream", x=-.05); p.say("IN", .925, .018, "PR_PrCream")


def boxer(p, x, s, z, h, trunks, skin):
    """Guard-up figure built from bands and ovals; s = 1 leads to the right."""
    X = lambda P: [(x + s * a * h, z + b * h) for a, b in P]
    p.line(X([(-.03, .47), (-.14, .27), (-.20, .04)]), .072 * h, skin); p.line(X([(.03, .47), (.13, .28), (.085, .04)]), .076 * h, skin)
    p.ink(X([(-.25, 0), (-.10, 0), (-.105, .035), (-.165, .11), (-.235, .10)]), "PR_Ink"); p.ink(X([(.03, 0), (.19, 0), (.18, .03), (.125, .11), (.05, .11)]), "PR_Ink")
    p.line(X([(-.07, .74), (-.17, .60), (-.05, .60)]), .058 * h, skin)
    p.ink(X([(-.075, .46), (.075, .46), (.10, .58), (.125, .74), (.09, .805), (-.02, .82), (-.10, .77), (-.115, .68)]), skin)
    p.ink(X([(-.10, .51), (.092, .51), (.12, .30), (.045, .285), (.0, .40), (-.06, .285), (-.165, .315)]), trunks); p.ink(X([(-.10, .50), (.092, .50), (.092, .53), (-.10, .53)]), "PR_PrCream")
    p.line(X([(.04, .84), (.02, .78)]), .06 * h, skin)
    p.ink([(x + s * a * h, z + b * h) for a, b in circle(.052, .885, .055, 16, .068)], skin)
    p.ink(X([(.095, .925), (.085, .955), (.03, .965), (-.012, .93), (-.01, .87), (.02, .90), (.035, .925)]), "PR_Ink")
    p.line(X([(.09, .74), (.19, .64), (.235, .80)]), .058 * h, skin)
    for a, b in ((-.02, .635), (.24, .83)): p.ink([(x + s * u * h, z + v * h) for u, v in circle(a, b, .056, 14, .062)], "PR_PrRed"); p.line(X([(a - .045, b - .052), (a + .035, b - .056)]), .018 * h, "PR_PrCream")


def poster_fight(m, torn=0):
    """Boxing bill: Malloy against Tomasi."""
    p = Print(m, .70, 1.04, "PR_PrCream", torn)
    p.ink(rect(-.35, .35, .895, 1.04), "PR_PrRed"); p.say("HARBOR ARENA", .965, .055, "PR_PrCream", wt=.22); p.say("SATURDAY NOV 9 - 8 PM", .912, .032, "PR_PrCream")
    p.ink(circle(0, .665, .205, 32), "PR_PrAmber")
    p.ink([(-.33, .43), (.33, .43), (.33, .475), (-.33, .475)], "PR_PrSea")
    n = p.n; boxer(p, -.155, 1, .455, .43, "PR_PrBlue", "PR_PrSkin"); p.n = n; boxer(p, .155, -1, .455, .43, "PR_Ink", "PR_PrSkin")
    for z in (.50, .575, .65): p.line([(-.33, z), (-.262, z)], .006, "PR_Ink"); p.line([(.262, z), (.33, z)], .006, "PR_Ink")
    for x in (-.332, .332): p.line([(x, .44), (x, .70)], .018, "PR_PrRed")
    p.n = 4
    p.say("KID MALLOY", .328, .082, "PR_Ink", wt=.24); p.say("VS", .284, .032, "PR_PrRed"); p.line([(-.30, .30), (-.05, .30)], .005, "PR_Ink"); p.line([(.05, .30), (.30, .30)], .005, "PR_Ink")
    p.say("IRON TOMASI", .184, .082, "PR_Ink", wt=.24)
    p.ink(rect(-.35, .35, .045, .160), "PR_Ink"); p.say("15 ROUNDS", .070, .066, "PR_PrAmber", wt=.24, w=.62)
    p.say("RINGSIDE $3 - BLEACHERS 75 CENTS", .015, .019, "PR_Ink")


def poster_glove(m, torn=0):
    """Boxing bill: Friday fights, one big glove."""
    p = Print(m, .70, 1.04, "PR_PrAmber", torn)
    p.ink([(.02 + (.42 if i % 2 else .245) * cos(2 * pi * i / 26 + .1) * .8, .62 + (.42 if i % 2 else .245) * sin(2 * pi * i / 26 + .1)) for i in range(26)], "PR_PrCream")
    p.ink([(-.35, .29), (-.35, .44), (-.155, .60), (-.055, .48), (-.20, .29)], "PR_PrSkin"); p.ink([(-.35, .29), (-.20, .29), (-.055, .48), (-.075, .505), (-.25, .33), (-.35, .335)], "PR_Ink")
    glove = [(-.155, .60), (-.06, .485), (-.01, .515), (.075, .505), (.155, .54), (.215, .615), (.225, .705), (.18, .785), (.09, .82), (0, .80), (-.065, .745), (-.10, .67)]
    p.ink(offset(glove, -.010), "PR_Ink"); p.ink(glove, "PR_PrRed")
    p.ink([(-.06, .735), (-.075, .79), (-.035, .84), (.03, .835), (.085, .79), (.10, .73), (.06, .70), (.03, .745), (-.01, .755)], "PR_Ink"); p.ink([(-.045, .745), (-.055, .785), (-.028, .822), (.026, .818), (.072, .78), (.085, .735), (.062, .722), (.035, .765), (-.01, .775)], "PR_PrRed")
    p.line([(.14, .60), (.178, .65), (.180, .71)], .014, "PR_PrCream"); p.line([(-.02, .565), (.06, .56), (.11, .585)], .008, "PR_Ink")
    p.ink([(-.180, .578), (-.075, .455), (-.030, .492), (-.135, .620)], "PR_PrCream")
    for i in range(3): p.line([(-.150 + i * .030, .588 - i * .036), (-.122 + i * .030, .612 - i * .036)], .006, "PR_Ink")
    p.say("FRIDAY", .925, .085, "PR_Ink", wt=.24, w=.7); p.ink(rect(-.35, .35, 0, .265), "PR_PrBlue")
    p.say("FIGHT NIGHT", .155, .085, "PR_PrCream", wt=.24); p.say("DOCKSIDE ATHLETIC CLUB", .095, .032, "PR_PrAmber"); p.say("SIX BOUTS - LADIES FREE", .038, .030, "PR_PrCream", fit=.5)


def poster_nickel(m, torn=0):
    """Film: A Nickel for a Ghost."""
    p = Print(m, .70, 1.04, "PR_PrSea", torn)
    for i in range(12):
        a, b = 30 * i, 30 * i + 14
        P = [(0 + .30 * cos(rad(a)), .60 + .30 * sin(rad(a))), (.35 * max(-1, min(1, 1.5 * cos(rad(a)))), .60 + .43 * sin(rad(a))), (.35 * max(-1, min(1, 1.5 * cos(rad(b)))), .60 + .43 * sin(rad(b))), (.30 * cos(rad(b)), .60 + .30 * sin(rad(b)))]
        p.n = 2; p.ink(P, "PR_PrBlue")
    p.n = 4
    p.ink(circle(.012, .588, .285, 40), "PR_Ink"); p.ink(circle(0, .60, .285, 40), "PR_PrCream"); p.line(circle(0, .60, .262, 40), .006, "PR_Half", True)
    # hat and profile looking left, struck on the coin
    p.ink([(-.02, .355), (.14, .375), (.20, .44), (.165, .50), (.095, .53), (.085, .60), (.125, .66), (.215, .665), (.20, .685), (.115, .70), (.095, .79), (.04, .815), (-.01, .79), (-.06, .80), (-.085, .705), (-.195, .665), (-.19, .65), (-.095, .655), (-.098, .625), (-.135, .575), (-.108, .565), (-.115, .545), (-.105, .535), (-.112, .515), (-.09, .49), (-.03, .485), (-.02, .45), (-.12, .42)], "PR_Ink")
    p.line([(-.085, .708), (.115, .703)], .014, "PR_PrRed")
    p.ink(circle(-.082, .612, .006, 8), "PR_PrCream")
    p.say("5", .56, .10, "PR_PrRed", x=.175, wt=.22, w=.7); p.n += 1
    p.say("A NICKEL FOR", .955, .048, "PR_PrCream"); p.ink(rect(-.35, .35, .06, .265), "PR_PrRed"); p.say("A GHOST", .10, .125, "PR_PrCream", wt=.24)
    p.say("DEX HALLORAN - MAE TULLY - OTTO CRANE", .024, .020, "PR_PrCream")


def bill(m, words, w, h, bg, fg, cat=False):
    p = Print(m, w, h, bg)
    p.line(rect(-w * .45, w * .45, h * .04, h * .96), .004, fg, True)
    n = len(words); H = h * (.80 if not cat else .36)
    for i, t in enumerate(words): p.say(t, h * .11 + H * (n - 1 - i) / n, H / n * .74, fg, wt=.22, fit=w * .8)
    if cat:
        p.ink(move([(-.32, 0), (.30, 0), (.42, .06), (.62, .02), (.66, .10), (.44, .16), (.30, .14), (.33, .38), (.16, .66), (.17, .84), (.22, 1.06), (.08, .97), (-.08, .97), (-.22, 1.06), (-.17, .84), (-.15, .66), (-.26, .36)], -.01, h * .52, h * .36), fg)


POSTERS = [poster_rain, poster_lied, poster_fight, poster_glove, poster_nickel]


def poster(i):
    m = PM("SM_Poster_" + ("LongWetNight", "SheLiedTwice", "FightMalloy", "FridayFights", "NickelGhost")[i])
    POSTERS[i](m, (0, .07, .05, 0, .06)[i])
    return m.done()


def poster_set():
    """A builder's hoarding pasted with films and fights."""
    m = PM("SM_PosterSet")
    q = random.Random(6)
    n, w = 22, 4.3
    for i in range(n):
        x = -w / 2 + w * (i + .5) / n
        cb(m, x - w / n / 2 + .002, x + w / n / 2 - .002, q.uniform(-.0015, .0015), .026, q.uniform(.02, .05), 2.30 + q.uniform(-.03, .03), "PR_WoodGrey", .003)
    for z in (.35, 1.95): cb(m, -w / 2, w / 2, .026, .075, z - .05, z + .05, "PR_WoodDark", .005)
    for x in (-1.9, 0, 1.9):
        cb(m, x - .05, x + .05, .072, .17, 0, 2.25, "PR_WoodDark", .008); sq(m, (x, .16, 1.6), (x, .95, .04), .07, "PR_WoodDark")
    cb(m, -w / 2 - .03, w / 2 + .03, -.03, .06, 2.29, 2.335, "PR_WoodDark", .008)
    for i, (x, z, r) in enumerate(((-1.62, .92, -1.2), (-.84, .86, .8), (0.0, .95, -.5), (.80, .88, 1.4), (1.60, .93, -.7))):
        with m.at(x, -.0032, z, ry=r): POSTERS[(2, 0, 1, 3, 4)[i]](m, (.05, 0, .07, 0, .06)[i])
    for x, z, r, a in ((-1.22, .42, 3, (("ROOMS", "BY THE", "WEEK"), .26, .34, "PR_PrAmber", "PR_Ink")), (-.40, .36, -4, (("LOST", "ANSWERS TO", "DUKE"), .27, .40, "PR_NewsEdge", "PR_Ink", True)), (.42, .44, 2, (("DANCE", "TONIGHT"), .30, .26, "PR_PrSea", "PR_PrCream")), (1.22, .40, -3, (("CASH", "FOR OLD", "GOLD"), .26, .34, "PR_PrRed", "PR_PrCream"))):
        with m.at(x, -.0032, z, ry=r): bill(m, *a)
    text(m, "POST NO BILLS", 0, 2.10, .085, "PR_PrCream", -.0022, 0, .2, .6, .22)
    for i in range(3):  # scraps of older paper
        x, z = (-1.95, 1.93, -1.96)[i], (.60, .58, 2.10)[i]
        flat(m, [(x + .11 * cos(a) * k, z + .13 * sin(a) * k) for a, k in ((2 * pi * n_ / 9, q.uniform(.6, 1.15)) for n_ in range(9))], -.0024, ("PR_NewsEdge", "PR_PrAmber", "PR_PrRed")[i])
    return m.done()


# ---- alley, roof and wires ------------------------------------------------------------------------------------------------

def steam_vent():
    m = PM("SM_SteamVent")
    I = "PR_Cast"
    # pavement grating in an iron frame
    for a in ((-.62, .62, -.36, -.30), (-.62, .62, .30, .36), (-.62, -.56, -.302, .302), (.56, .62, -.302, .302)): cb(m, *a, 0, .03, I, .006)
    m.box(-.56, .56, -.30, .30, .001, .004, "PR_Void", "d")
    for i in range(27): m.box(-.546 + i * .042 - .006, -.546 + i * .042 + .006, -.302, .302, .004, .024, I, "d")
    for y in (-.15, 0, .15): m.box(-.56, .56, y - .008, y + .008, .008, .0225, I, "d")
    for x in (-.59, .59):
        for y in (-.33, .33): hexnut_up(m, x, y, .029, .012, .008)
    # riveted stack stands over the back half
    with m.at(.26, .02, 0):
        turn(m, [(.215, .024), (.215, .04), (.17, .05), (.165, .10)], I, 28)
        turn(m, [(.150, .09), (.150, .66), (.156, .665), (.156, .70), (.150, .705), (.150, 1.18), (.158, 1.185), (.158, 1.215), (.150, 1.22), (.150, 1.40)], "PR_Rust", 28)
        for z0, z1 in ((.30, .52), (.86, 1.08)): turn(m, [(.1515, z0), (.1515, z1)], "PR_CanvasCream", 28, caps=False)
        turn(m, [(.1525, .355), (.1525, .465)], "PR_RedDeep", 28, caps=False); turn(m, [(.1525, .915), (.1525, 1.025)], "PR_RedDeep", 28, caps=False)
        for z in (.682, 1.20):
            for k in range(14):
                with m.at(rz=360 / 14 * k): rivet(m, 0, -.157, z, .007, I)
        with m.at(0, 0, 0, rz=200): cb(m, -.016, .016, -.156, -.145, .06, 1.38, "PR_Rust", .003)
        turn(m, [(.150, 1.398), (.168, 1.40), (.168, 1.425), (.140, 1.425), (.140, 1.36)], I, 28, caps=False); turn(m, [(.14, 1.33), (.14, 1.365)], "PR_Void", 28)
        for k in range(4):
            a = pi / 2 * k + .4
            pipe(m, [(.160 * cos(a), .160 * sin(a), 1.36), (.160 * cos(a), .160 * sin(a), 1.56)], .009, I, 6)
        turn(m, [(.10, 1.542), (.235, 1.535), (.24, 1.545), (.235, 1.555), (.06, 1.66), (.02, 1.67), (.015, 1.70), (.004, 1.71)], "PR_Rust", 28, crease=40)
    return m.done()


def puddle(m, seed, rx, ry, rim=True):
    q = random.Random(seed)
    ph = [(k, q.uniform(0, 6.28), q.uniform(.4, 1) / k ** 1.15) for k in (2, 3, 4, 5, 7, 9)]
    def edge(a, s, z, j=0):
        r = 1 + .26 * sum(w * sin(k * a + p) for k, p, w in ph) + j
        return (rx * r * s * cos(a), ry * r * s * sin(a), z)
    n = 72
    w = [edge(2 * pi * i / n, 1, .0035) for i in range(n)]; inner = [edge(2 * pi * i / n, .965, .0050) for i in range(n)]
    i0 = len(m.v); m.v += w + inner
    for i in range(n): m._f((i0 + i, i0 + (i + 1) % n, i0 + n + (i + 1) % n, i0 + n + i), "PR_Water", True)
    m.face(inner, "PR_Water", True)
    if rim:
        out = [edge(2 * pi * i / n, 1.17 + .06 * sin(5 * 2 * pi * i / n + 1) + .03 * sin(11 * 2 * pi * i / n), .0012) for i in range(n)]
        for i in range(n):
            k = (i + 1) % n
            m.face([out[i], out[k], (*w[k][:2], .0034), (*w[i][:2], .0034)], "PR_Damp", True)


def puddle_decal():
    m = PM("SM_PuddleDecal")
    puddle(m, 4, .78, .46)
    with m.at(1.12, -.36, 0): puddle(m, 9, .20, .11)
    with m.at(-.98, .46, 0): puddle(m, 13, .13, .09)
    # a ticket and a cigarette end afloat
    with m.at(.20, .10, .0056, rz=28): m.box(-.034, .034, -.018, .018, 0, .0008, "PR_PrAmber"); text_flat(m, "ADMIT 1", 0, -.006, .012, "PR_Ink", .0011)
    with m.at(-.24, -.12, .0085, rz=-40): pipe(m, [(-.012, 0, 0), (.014, 0, 0)], .004, "PR_Linen", 8); pipe(m, [(.014, 0, 0), (.026, 0, 0)], .0041, "PR_PrAmber", 8)
    return m.done()


def text_flat(m, s, x, y, h, mat, z):
    with m.at(0, 0, z, rx=-90): text(m, s, x, y, h, mat, 0)


def valve(m, x, y, z, r, mat="PR_Red"):
    """Hand wheel facing -Y on a gate valve."""
    turn_yat(m, x, y + .05, z, .035, .10, "PR_Brass", 12)
    pipe(m, [(x, y + .0, z), (x, y - .05, z)], .011, "PR_Steel", 6)
    pipe(m, [(x + r * cos(2 * pi * k / 20), y - .045, z + r * sin(2 * pi * k / 20)) for k in range(20)], r * .11, mat, 6, closed=True)
    for k in range(5): a = 2 * pi * k / 5 + .3; pipe(m, [(x, y - .035, z), (x + r * cos(a), y - .045, z + r * sin(a))], r * .075, mat, 5)
    turn_yat(m, x, y - .045, z, r * .22, .03, mat, 10)


def clamp(m, x, z, r, y, mat="PR_Cast"):
    """Pipe bracket: strap round a vertical pipe whose centre is y in front of the wall (y < 0)."""
    turn(m, [(r + .006, z - .016), (r + .006, z + .016)], mat, 14, (x, y, 0)); cb(m, x - r - .05, x + r + .05, -.014, 0, z - .02, z + .02, mat, .003); cb(m, x - .012, x + .012, y, -.01, z - .014, z + .014, mat, .003)
    for s in (-1, 1): hexnut(m, x + s * (r + .032), -.014, z, .009, .008, "PR_Rust")


def alley_pipes():
    m = PM("SM_AlleyPipes")
    I, R = "PR_Cast", "PR_Rust"
    # rain-water pipe with hopper head and shoe
    x, y, r = -1.25, -.10, .055
    pipe(m, [(x, y, 3.42), (x, y, .24), (x, y - .10, .08), (x, y - .15, .05)], r, I, 14, .06)
    for z in (.42, 1.45, 2.48): turn(m, [(r + .001, z - .07), (r + .014, z - .065), (r + .014, z - .045), (r + .010, z - .04), (r + .010, z + .03), (r + .016, z + .035), (r + .016, z + .06), (r, z + .062)], I, 16, (x, y, 0), caps=False)
    for z in (.62, 1.65, 2.68, 3.25): clamp(m, x, z, r, y)
    P = [(-.06, 3.40), (.06, 3.40), (.09, 3.48), (.165, 3.58), (.165, 3.76), (.185, 3.77), (.185, 3.81), (-.185, 3.81), (-.185, 3.77), (-.165, 3.76), (-.165, 3.58), (-.09, 3.48)]
    with m.at(x): prism(m, P, -.24, -.005, I, .012); prism(m, [(0, 3.60), (.05, 3.665), (0, 3.73), (-.05, 3.665)], -.25, -.238, I, .006, False); m.box(-.165, .165, -.225, -.02, 3.80, 3.812, "PR_Void", "d")
    pipe(m, [(x - .05, -.10, 4.0), (x - .05, -.10, 3.80)], .04, R, 10)
    # lagged steam main with a valve
    x, y = -.72, -.13
    pipe(m, [(x, y, 4.0), (x, y, 1.62)], .075, "PR_Concrete", 14); pipe(m, [(x, y, 1.16), (x, y, .55), (x + .55, y, .55), (x + .55, y, 0)], .075, "PR_Concrete", 14, .16, 5)
    for z in (3.6, 3.0, 2.4, 1.8, .95): turn(m, [(.0765, z - .012), (.0765, z + .012)], "PR_Galv", 14, (x, y, 0), caps=False)
    pipe(m, [(x, y, 1.64), (x, y, 1.14)], .038, R, 12)
    for z in (1.58, 1.20): turn(m, [(.075, z - .018), (.08, z - .014), (.08, z + .014), (.075, z + .018)], R, 16, (x, y, 0)); [hexnut_up(m, x + .063 * cos(pi / 3 * k), y + .063 * sin(pi / 3 * k), z + .017, .010, .01) for k in range(6)]
    turn(m, [(.04, 1.28), (.062, 1.32), (.068, 1.39), (.062, 1.46), (.04, 1.50)], R, 14, (x, y, 0), crease=180); valve(m, x, y - .085, 1.39, .10)
    for z in (3.3, 2.1): clamp(m, x, z, .075, y)
    with m.at(x + .55, y, 0): turn(m, [(.13, 0), (.13, .02), (.085, .035)], I, 16)
    # conduits running to a fuse box
    for i, (x, r) in enumerate(((.62, .017), (.70, .017), (.79, .024))):
        pipe(m, [(x, -.04, 1.86), (x, -.04, 2.75 + i * .09), (1.5, -.04, 2.75 + i * .09)], r, I, 8, .10)
        for z in (2.15, 2.55): cb(m, x - r - .022, x + r + .022, -.012, 0, z - .012, z + .012, "PR_Galv", .002); turn(m, [(r + .003, z - .010), (r + .003, z + .010)], "PR_Galv", 10, (x, -.04, 0))
        for a in (1.15,): cb(m, a - .012 + i * .05, a + .012 + i * .05, -.012, 0, 2.75 + i * .09 - r - .022, 2.75 + i * .09 + r + .022, "PR_Galv", .002)
    cb(m, .50, .90, -.17, 0, 1.34, 1.86, "PR_Post", .010); cb(m, .515, .885, -.188, -.168, 1.36, 1.84, "PR_Post", .008)
    prism(m, rect(.62, .78, 1.66, 1.75), -.1915, -.187, "PR_PrCream", 0, False); text(m, "DANGER", .70, 1.690, .032, "PR_PrRed", -.192, 0, fit=.14)
    cb(m, .845, .87, -.21, -.185, 1.55, 1.64, "PR_Steel", .003)
    for z in (1.42, 1.78): pipe(m, [(.512, -.182, z - .03), (.512, -.182, z + .03)], .009, I, 6)
    pipe(m, [(.62, -.05, 1.35), (.62, -.05, 0)], .017, I, 8)
    # gas meter with its swan necks
    with m.at(1.18, 0, .52):
        cb(m, -.17, .17, -.24, -.05, 0, .34, "PR_Galv", .02); cb(m, -.18, .18, -.25, -.04, .15, .17, "PR_Galv", .004); cb(m, -.20, .20, -.25, 0, -.035, -.005, I, .004)
        for s in (-1, 1): sq(m, (s * .17, -.22, -.02), (s * .17, -.005, -.20), .022, I)
        turn_yat(m, 0, -.245, .24, .062, .03, "PR_Brass", 20); flat(m, circle(0, .24, .054, 20), -.2605, "PR_PrCream")
        for k in range(3): c = ((-.024, .252), (.024, .252), (0, .216))[k]; rib(m, circle(*c, .016, 12), .002, -.2609, "PR_Ink", 0, True); rib(m, [c, (c[0] + .013 * cos(k * 2), c[1] + .013 * sin(k * 2))], .003, -.2612, "PR_PrRed")
        pipe(m, [(-.10, -.145, .335), (-.10, -.145, .50), (-.10, -.05, .50), (-.10, -.05, .62), (-.32, -.05, .62), (-.32, -.05, -.52)], .02, R, 8, .06); pipe(m, [(.10, -.145, .335), (.10, -.145, .52), (.10, -.05, .52), (.10, -.05, 1.0), (.10, .02, 1.0)], .02, R, 8, .06)
        for s in (-1, 1): turn(m, [(.032, .335), (.032, .365), (.026, .37)], "PR_Brass", 6, (s * .10, -.145, 0), flat=True)
    return m.done()


def cloth(m, x0, x1, top, L, mat, seed=0, n=14, k=8, w1=None, sag=None, amp=.03, y=0, hem=True):
    """Hanging sheet pegged at its upper edge. top(x) gives the line height; w1 scales the width at the bottom."""
    q = random.Random(seed); a, b, c = q.uniform(0, 6), q.uniform(2.2, 3.4), q.uniform(0, 6)
    def f(u, v):
        x = x0 + (x1 - x0) * u
        xc = (x0 + x1) / 2
        x = xc + (x - xc) * (1 + ((w1 or 1) - 1) * v)
        s = (.2 + .8 * v)
        return (x + .012 * sin(7 * v + a) * v, y + amp * s * (sin(b * 2 * pi * u + a) + .4 * sin(11 * u + c + 2 * v)) + .06 * v * v * sin(a), top(x0 + (x1 - x0) * u) - L * v - .012 * abs(sin(pi * u * 2)) * (1 - v) + .012 * sin(5 * u + c) * v)
    sheet(m, f, n, k, mat, .004)
    return f


def limb(t, pts, w, th=.017, n=14):
    """Flattened empty tube through pts, half widths w."""
    R = []
    for (x, y, z), a in zip([V(p) for p in pts], w):
        R.append([(x + a * math.copysign(abs(cos(q)) ** .8, cos(q)), y + th * sin(q), z) for q in (2 * pi * j / n for j in range(n))][::-1])
    t.loft(R, "PR_Linen")


def garment(m, cx, z, parts, mat, tris, seed, amp=.016, voxel=.0095):
    """Fuse limbs into one hanging piece of clothing, then let folds fall through it."""
    q = random.Random(seed); a, b, c = q.uniform(0, 6), q.uniform(16, 22), q.uniform(0, 6)
    V_, F = skin_over(parts, voxel, tris, 2)
    out = []
    for x, y, h in V_:
        k = min(1, .25 - h * .9)
        d = amp * k * (sin(b * x + a + 1.5 * h) + .5 * sin(2.1 * b * x + c - 3 * h)) + .030 * h * h * sin(a) + .006 * sin(13 * h + c)
        out.append((cx + x + .012 * sin(6 * h + c) * -h, y * (1 + .25 * sin(19 * h + c)) + d, z + h))
    add_skin(m, (out, F), lambda *_: mat)


def peg(m, x, z, y=0):
    for s in (-1, 1): cb(m, x - .006, x + .006, y + s * .008 - .005, y + s * .008 + .005, z - .055, z + .022, "PR_Pine", .002)


def laundry():
    m = PM("SM_Laundry")
    W = 5.0
    def line(sag, y, z):
        f = lambda x: z - sag * (1 - (2 * x / W) ** 2)
        pipe(m, [(-W / 2 + W * i / 24, y, f(-W / 2 + W * i / 24)) for i in range(25)], .004, "PR_Twine", 5)
        return f
    T = line(.16, 0, 0)
    f = cloth(m, -2.2, -1.05, T, 1.18, "PR_Linen", 3, 18, 9, amp=.045)
    for x in (-2.17, -1.62, -1.08): peg(m, x, T(x))
    def hang(cx, parts, mat, tris, seed, pegs, **k):
        garment(m, cx, T(cx), parts, mat, tris, seed, **k)
        for x in pegs: peg(m, cx + x, T(cx + x))
    def shirt(t):
        limb(t, [(0, 0, .004), (0, 0, -.05), (0, 0, -.25), (0, 0, -.50), (0, 0, -.68), (0, 0, -.74)], [.165, .215, .205, .203, .215, .175], .020)
        for s in (-1, 1): limb(t, [(s * .15, 0, .0), (s * .225, 0, -.09), (s * .275, 0, -.32), (s * .295, 0, -.54), (s * .295, 0, -.545), (s * .297, 0, -.61)], [.03, .068, .060, .052, .043, .046])
    hang(-.60, shirt, "PR_LinenBlue", 1100, 5, (-.14, .14))
    z = T(-.60)
    for s in (-1, 1): prism(m, [(-.60 + s * a, z + b) for a, b in ((.004, -.052), (.030, .010), (.082, .014), (.078, -.085))][::s], -.040, -.026, "PR_LinenBlue", .003)
    for i in range(6): ball(m, (-.60, -.037 - .002 * i, z - .08 - i * .095), .007, "PR_Porcelain", 6, 4)
    def trousers(t):
        limb(t, [(0, 0, .004), (0, 0, -.045), (0, 0, -.20), (0, 0, -.29)], [.185, .188, .215, .205], .020)
        for s in (-1, 1): limb(t, [(s * .098, 0, -.20), (s * .110, 0, -.45), (s * .122, 0, -.80), (s * .126, 0, -1.02), (s * .126, 0, -1.022), (s * .126, 0, -1.07)], [.110, .108, .098, .094, .101, .101])
    hang(.05, trousers, "PR_Wool", 1000, 9, (-.15, .15))
    def union(t):
        limb(t, [(0, 0, .004), (0, 0, -.06), (0, 0, -.22), (0, 0, -.42), (0, 0, -.60)], [.175, .20, .175, .165, .19], .020)
        for s in (-1, 1):
            limb(t, [(s * .15, 0, .0), (s * .215, 0, -.08), (s * .255, 0, -.30), (s * .275, 0, -.50), (s * .275, 0, -.56)], [.03, .058, .050, .038, .034])
            limb(t, [(s * .090, 0, -.50), (s * .098, 0, -.72), (s * .115, 0, -.98), (s * .118, 0, -1.03), (s * .118, 0, -1.11)], [.095, .085, .062, .045, .043])
    hang(.72, union, "PR_LinenPink", 1200, 4, (-.15, .15))
    for i in range(6): ball(m, (.72, -.040 - .002 * i, T(.72) - .05 - i * .085), .0075, "PR_Porcelain", 6, 4)
    for i, x in enumerate((1.12, 1.25, 1.40, 1.53)):
        def sock(t): limb(t, [(0, 0, .004), (0, 0, -.05), (-.004, 0, -.22), (.004, 0, -.27), (.022, 0, -.305), (.045, 0, -.335), (.06, 0, -.352)], [.040, .041, .034, .040, .054, .044, .020], .014)
        hang(x, sock, "PR_Wool" if i < 2 else "PR_CanvasRed", 190, i, (0,), amp=.004)
    cloth(m, 1.68, 2.22, T, .80, "PR_Linen", 12, 12, 8, amp=.03)
    for x in (1.71, 2.19): peg(m, x, T(x))
    for s in (-1, 1):  # pulleys on wall hooks
        with m.at(s * (W / 2 + .035), 0, 0): turn_y(m, .045, .018, "PR_Rust", 16); turn_y(m, .012, .04, "PR_Steel", 8)
        for y in (-.016, .016): sq(m, (s * (W / 2 + .035), y, 0), (s * (W / 2 + .13), y, .0), .012, "PR_Cast")
        cb(m, s * (W / 2 + .15) - .03, s * (W / 2 + .15) + .0, -.04, .04, -.05, .05, "PR_Cast", .004) if s > 0 else cb(m, -(W / 2 + .15), -(W / 2 + .12), -.04, .04, -.05, .05, "PR_Cast", .004)
    return m.done()


def cables():
    m = PM("SM_CablesSpan")
    L = 8.0
    def run(y0, z0, y1, z1, sag, r, n=24, mat="PR_Ink"):
        P = [(-L / 2 + .14 + (L - .28) * i / n, y0 + (y1 - y0) * i / n, z0 + (z1 - z0) * i / n - sag * (1 - (2 * i / n - 1) ** 2)) for i in range(n + 1)]
        pipe(m, P, r, mat, 5)
        return P
    H = [(-.28, 0), (0, 0), (.28, 0)]
    for i, (y, z) in enumerate(H): run(y, z + .012, y, z + .012, (.36, .42, .33)[i], .009)
    A = run(.10, -.24, -.10, -.24, .22, .016)
    B = run(.10, -.17, -.10, -.17, .17, .006, mat="PR_Steel")
    for i in range(1, 24):  # hangers tie the heavy cable to its messenger wire
        a, b = V(A[i]), V(B[i]); pipe(m, [a - V((0, 0, .02)), b + V((0, 0, .008))], .004, "PR_Steel", 4)
    for s in (-1, 1):
        with m.at(s * L / 2, 0, 0, rz=-90 * s):  # local -Y points into the span... wall plate at y = 0
            cb(m, -.36, .36, -.10, -.03, -.09, -.02, "PR_WoodDark", .008)
            for x in (-.30, .30): cb(m, x - .03, x + .03, -.03, 0, -.22, .06, "PR_Cast", .005); [hexnut(m, x, -.03, z, .013, .012, "PR_Rust") for z in (-.19, .03)]
            for y, z in H:
                turn(m, [(.012, -.03), (.012, .0)], "PR_Steel", 6, (y, -.065, 0), caps=False)
            for x in (-.28, 0, .28):
                turn(m, [(.030, -.02), (.034, -.01), (.026, .0), (.018, .006), (.018, .018), (.030, .026), (.026, .05), (.010, .060)], "PR_Porcelain", 14, (x, -.065, 0), crease=70)
                pipe(m, [(x, -.065, .012), (x, -.145, .012)], .009, "PR_Ink", 6)
            cb(m, -.16, .16, -.03, 0, -.30, -.12, "PR_Cast", .006)
            for x, z, r in ((.10, -.24, .016), (.10, -.17, .006)): pipe(m, [(x, -.145, z), (x, -.02, z)], r, "PR_Ink" if r > .01 else "PR_Steel", 6); turn_yat(m, x, -.035, z, r + .012, .03, "PR_Porcelain", 12)
    return m.done()


def bulb(m, x, y, z, mat="PR_Bulb"):
    """Small sign lamp facing -Y on a surface at y."""
    with m.at(x, y, z, rx=90): turn(m, [(.026, -.002), (.026, .010)], "PR_Brass", 8); turn(m, [(.013, .009), (.021, .022), (.020, .034), (.006, .046)], mat, 8, crease=180)


def tray(m, P, y, back, face, side="PR_Cast", rim="PR_Brass"):
    """Sheet-metal sign box cut to the outline P with a raised lip."""
    prism(m, P, y, back, face, 0, True, side=side)
    rib(m, offset(P if area(P) > 0 else P[::-1], .010), .022, y + .002, rim, .016, True)


def neon_arrow():
    m = PM("SM_NeonArrow")
    y, b = -.20, -.08
    w = .17
    # hook-shaped arrow: along the wall, round the bend and down to the door
    outer = [(-.95, 1.62 - w), (-.95, 1.62 + w), (.20, 1.62 + w)] + [(x, z) for x, z in arc(.20, 1.32, .30 + w, 90, 0, 12)] + [(.50 + w, .56), (.50 + w + .19, .56), (.50, 0), (.50 - w - .19, .56), (.50 - w, .56), (.50 - w, 1.32)] + [(x, z) for x, z in arc(.20, 1.32, .30 - w, 0, 90, 6)]
    P = [p for i, p in enumerate(outer[::-1] if area(outer) < 0 else outer) if i == 0 or (V(p) - V((outer[::-1] if area(outer) < 0 else outer)[i - 1])).length > .004]
    tray(m, P, y, b, "PR_RedDeep")
    pipe(m, [(a, y - .036, c) for a, c in offset(P, .045)], .0105, "NeonAmber", 6, closed=True)
    text(m, "OPEN LATE", -.38, 1.535, .17, "NeonRed", y - .040, tube=.0100, wt=.12, w=.62, gap=.30, fit=.90)
    path = [(x, z) for x, z in arc(.20, 1.32, .30, 78, 0, 5)] + [(.50, 1.32 - .11 * i) for i in range(1, 11)]
    for x, z in path: bulb(m, x, y, z)
    for x, z in ((.36, .47), (.64, .47), (.43, .34), (.57, .34)): bulb(m, x, y, z)
    for x, z in ((-.8, 1.62), (.05, 1.62), (.50, 1.05), (.50, .45)):
        cb(m, x - .025, x + .025, b - .002, 0, z - .025, z + .025, "PR_Cast", .003); cb(m, x - .06, x + .06, -.012, 0, z - .06, z + .06, "PR_Cast", .003)
    for x, z in ((-.88, 1.70), (-.88, 1.54)): pipe(m, [(x, y, z), (x, y - .036, z)], .008, "PR_Porcelain", 6)
    cb(m, -.40, -.18, -.09, 0, 1.18, 1.42, "PR_Cast", .010); pipe(m, [(-.29, -.05, 1.41), (-.29, -.05, 1.50), (-.29, -.09, 1.52)], .012, "PR_Cast", 6)
    return m.done()


def neon_cocktail():
    m = PM("SM_NeonCocktail")
    y, b = -.20, -.09
    P = [(-.78, .10), (-.68, 0), (.68, 0), (.78, .10), (.78, .42), (.66, .50)] + arc(0, 1.32, .84, -45, 225, 32)[1:-1] + [(-.66, .50), (-.78, .42)]
    P = [p for i, p in enumerate(P) if i == 0 or (V(p) - V(P[i - 1])).length > .02]
    tray(m, P, y, b, "PR_PrBlue")
    rib(m, [(-.70, .47), (.70, .47)], .014, y, "PR_Brass", .008)
    pipe(m, [(p, y - .034, q) for p, q in arc(0, 1.32, .745, -40, 220, 34)], .010, "NeonRed", 6)
    for d, r in ((0, .0125),):  # the glass, tipped a little
        with m.at(-.02, y - .040, .62, ry=9):
            pipe(m, [(-.40, 0, 1.03), (.40, 0, 1.03), (0, 0, .50), (-.40, 0, 1.03)], r, "NeonTeal", 8, .03, 3, closed=False)
            pipe(m, [(0, 0, .49), (0, 0, .09)], r, "NeonTeal", 8); pipe(m, [(-.21, 0, .035), (-.17, 0, .065), (0, 0, .085), (.17, 0, .065), (.21, 0, .035), (-.21, 0, .035)], r, "NeonTeal", 8, .02)
            pipe(m, [(-.285, -.004, .915), (-.14, -.004, .93), (0, -.004, .91), (.14, -.004, .925), (.285, -.004, .915)], .009, "NeonAmber", 6, .05)
            pipe(m, [(.33, -.026, 1.24), (-.03, -.026, .72)], .0075, "NeonAmber", 6)
            pipe(m, [(.055 + .066 * cos(2 * pi * k / 18), -.030, .845 + .054 * sin(2 * pi * k / 18)) for k in range(18)], .0105, "PR_NeonGreen", 6, closed=True)
            pipe(m, [(.095 + .018 * cos(2 * pi * k / 10), -.032, .85 + .018 * sin(2 * pi * k / 10)) for k in range(10)], .008, "NeonRed", 6, closed=True)
            flat(m, [(-.43, 1.055), (.43, 1.055), (.0, .47)], .0385, "PR_Black")
    for (x, z, r) in ((-.36, 1.80, .030), (-.25, 1.90, .022), (-.44, 1.68, .020)): pipe(m, [(x + r * cos(2 * pi * k / 12), y - .036, z + r * sin(2 * pi * k / 12)) for k in range(12)], .007, "NeonAmber", 6, closed=True)
    text(m, "COCKTAILS", 0, .150, .22, "NeonRed", y - .046, tube=.0105, wt=.12, w=.62, gap=.3, fit=1.33)
    for x in (-.55, .55):
        for z in (.3, 1.55): cb(m, x - .025, x + .025, b - .002, 0, z - .025, z + .025, "PR_Cast", .003); cb(m, x - .06, x + .06, -.012, 0, z - .06, z + .06, "PR_Cast", .003)
    for x, z in ((-.60, .86), (.60, .86), (0, 2.065)): pipe(m, [(x, y, z), (x, y - .034, z)], .008, "PR_Porcelain", 6)
    return m.done()


def rooftop_vent():
    m = PM("SM_RooftopVent")
    G, q = "PR_Galv", random.Random(2)
    cb(m, -.42, .42, -.42, .42, 0, .22, "PR_Concrete", .015); cb(m, -.46, .46, -.46, .46, .215, .245, G, .005)
    n = 32
    def sqr(r, z, t):  # square easing into a circle
        out = []
        for k in range(n):
            a = 2 * pi * k / n
            c, s = cos(a), sin(a); e = r / max(abs(c), abs(s))
            out.append(((e * (1 - t) + r * t) * c, (e * (1 - t) + r * t) * s, z))
        return out
    m.loft([sqr(.36, .24, 0), sqr(.355, .40, 0)], G, False, False); m.loft([sqr(.355, .40, 0), sqr(.31, .55, .55), sqr(.27, .70, 1)], G, False)
    turn(m, [(.27, .698), (.278, .70), (.278, .73), (.27, .735), (.27, .92), (.285, .925), (.285, .955), (.24, .957)], G, 32, caps=False)
    turn(m, [(.24, .90), (.24, .958)], "PR_Void", 32)
    for k in range(16):  # louvred ball that spins in the wind
        with m.at(rz=22.5 * k):
            def vane(u, v):
                t = pi * (.17 + .66 * v); a = rad(-90 + (u - .5) * 30 + 20 * sin(pi * v)); r = .335 * sin(t) ** .8 - .035 * u
                return (r * cos(a), r * sin(a), 1.20 - .27 * cos(t))
            sheet(m, vane, 3, 7, G, .004, "PR_Rust")
    turn(m, [(.20, .962), (.20, .985), (.17, .99)], G, 24, caps=True); turn(m, [(.215, 1.395), (.222, 1.405), (.215, 1.42), (.08, 1.462), (.03, 1.468), (.022, 1.49), (.008, 1.497)], G, 24)
    turn(m, [(.03, .95), (.03, 1.42)], "PR_Void", 8)
    for k in range(4):
        with m.at(rz=90 * k):
            for x in (-.3, 0, .3): rivet(m, x, -.3585, .30, .008, "PR_Steel")
    # goose-neck and soil pipe share the curb line
    with m.at(.78, .10, 0):
        turn(m, [(.20, 0), (.20, .012), (.105, .05), (.10, .12)], "PR_Concrete", 18)
        pipe(m, [(0, 0, .05), (0, 0, .92), (0, -.34, .92), (0, -.34, .66)], .085, G, 14, .165, 6, caps=False)
        for z in (.32, .70): turn(m, [(.086, z - .012), (.092, z - .008), (.092, z + .008), (.086, z + .012)], G, 14, caps=False)
        with m.at(0, -.34, 0): turn(m, [(.082, .672), (.092, .655), (.096, .655), (.096, .69), (.086, .70)], G, 14, caps=False); m.face([(.084 * cos(-a), .084 * sin(-a), .675) for a in (2 * pi * k / 14 for k in range(14))], "PR_Void")
    with m.at(-.68, .22, 0): turn(m, [(.15, 0), (.15, .010), (.07, .04), (.066, .10)], "PR_Concrete", 14); turn(m, [(.052, .04), (.052, .50), (.062, .505), (.062, .56), (.044, .56), (.044, .48)], "PR_Cast", 14, caps=False); turn(m, [(.044, .46), (.044, .485)], "PR_Void", 14)
    return m.done()


def ladder():
    m = PM("SM_Ladder_3m")
    S, y = "PR_Rust", -.20
    for x in (-.21, .21):
        cb(m, x - .006, x + .006, y - .026, y + .026, 0, 3.0, S, .003)
        for z in (.45, 1.65, 2.85):
            s = 1 if x > 0 else -1
            pipe(m, [(x + s * .012, y, z), (x + s * .012, -.012, z)], .016, S, 4); cb(m, x + s * .012 - .035, x + s * .012 + .035, -.012, 0, z - .055, z + .055, S, .003)
            for d in (-.037, .037): hexnut(m, x + s * .012, -.012, z + d, .010, .010, "PR_Cast")
    for i in range(10):
        z = .15 + i * .30
        pipe(m, [(-.224, y, z), (.224, y, z)], .0125, S, 10)
        for s in (-1, 1):
            with m.at(s * .206, y, z, ry=90): turn(m, [(.020, -.005), (.013, .003)] if s < 0 else [(.013, -.003), (.020, .005)], S, 10, caps=False)
    return m.done()


# ---- living things and things they carry -------------------------------------------------------------------------------------

def skin_over(parts, voxel, tris, smooth=4):
    """Fuse closed blobs into one surface: voxel remesh, relax, reduce. Returns vertices and faces."""
    t = Mesh("tmp_fuse"); parts(t)
    me = bpy.data.meshes.new("tmp_fuse"); me.from_pydata(t.v, [], t.f)
    o = bpy.data.objects.new("tmp_fuse", me); bpy.context.scene.collection.objects.link(o)
    r = o.modifiers.new("r", "REMESH"); r.mode, r.voxel_size = "VOXEL", voxel
    s = o.modifiers.new("s", "SMOOTH"); s.factor, s.iterations = .5, smooth
    dg = bpy.context.evaluated_depsgraph_get()
    n = len(o.evaluated_get(dg).data.polygons) * 2
    d = o.modifiers.new("d", "DECIMATE"); d.ratio = min(1, tris / n)
    dg = bpy.context.evaluated_depsgraph_get()
    e = o.evaluated_get(dg).data
    V_, F = [tuple(v.co) for v in e.vertices], [tuple(p.vertices) for p in e.polygons]
    bpy.data.objects.remove(o); bpy.data.meshes.remove(me)
    return V_, F


def add_skin(m, vf, pick):
    V_, F = vf
    i = len(m.v); m.v += V_
    for f in F:
        c = [sum(V_[k][a] for k in f) / len(f) for a in range(3)]
        m._f([i + k for k in f], pick(*c), True)


def cat():
    m = PM("SM_AlleyCat")
    turned = lambda P: [tuple(Matrix.Rotation(rad(24), 3, "Z") @ (V(p) - V((0, -.02, 0))) + V((0, -.02, 0))) for p in P]
    def parts(t):
        pipe(t, bez((0, .115, .05), (0, .125, .13), (0, .06, .20), (0, .0, .262), 9), [.060, .070, .073, .071, .066, .059, .052, .046, .042, .038], "PR_Fur", 14)
        for s in (-1, 1):
            ball(t, (s * .052, .058, .056), .056, "PR_Fur", 14, 10, (.72, 1.25, 1.0))
            pipe(t, [(s * .062, .06, .018), (s * .066, -.01, .015), (s * .060, -.040, .014)], [.018, .017, .015], "PR_Fur", 10)
            pipe(t, bez((s * .016, .010, .215), (s * .034, -.030, .15), (s * .028, -.040, .07), (s * .025, -.045, .018), 7), [.012, .028, .027, .021, .018, .0155, .015, .0165], "PR_Fur", 12)
            ball(t, (s * .025, -.058, .014), .0165, "PR_Fur", 10, 8, (1, 1.35, .82))
        for s in (-1, 1): ball(t, (s * .024, .000, .172), .031, "PR_Fur", 12, 8, (.85, 1.1, 1.35))
        ball(t, (0, -.008, .185), .046, "PR_Fur", 14, 10, (.95, .95, 1.35))
        i = len(t.v)
        ball(t, (0, -.028, .298), .044, "PR_Fur", 16, 12, (1.06, 1.02, .90))
        for s in (-1, 1):
            ball(t, (s * .020, -.050, .287), .021, "PR_Fur", 12, 8, (1, .9, .85)); ball(t, (s * .009, -.071, .282), .0125, "PR_Fur", 10, 8, (1, .9, .8))
            t.loft([[(s * .027 + s * k[0] * r * .021 + s * h * .012, -.026 + k[1] * r * .0095 + h * .003, .318 + h * .047 + k[0] * r * -.008) for k in ((cos(q), sin(q)) for q in (2 * pi * j / 10 for j in range(10)))][::1 if s > 0 else -1] for h, r in ((0, 1.1), (.4, .85), (.75, .5), (1, .14))], "PR_Fur")
        ball(t, (0, -.062, .293), .012, "PR_Fur", 10, 8, (.8, 1.2, .9))
        t.v[i:] = turned(t.v[i:])
        pipe(t, bez((.0, .165, .028), (.10, .20, .022), (.150, .09, .018), (.112, .0, .017), 9) + bez((.112, 0, .017), (.09, -.055, .017), (.05, -.082, .016), (.0, -.088, .016), 8)[1:], [.021, .0205, .020, .0195, .019, .0185, .018, .018, .0175, .017, .017, .0165, .016, .016, .0155, .015, .014, .010], "PR_Fur", 10)
    add_skin(m, skin_over(parts, .0042, 5200, 3), lambda x, y, z: "PR_Fur")
    i = len(m.v)
    for s in (-1, 1):
        with m.at(s * .0195, -.0655, .3035, rz=s * 16):
            ball(m, (0, .001, 0), .0080, "PR_CatEye", 12, 8, (1, .72, .74)); m.face([(a, -.0052, c) for a, c in ((0, -.0050), (.0016, 0), (0, .0050), (-.0016, 0))], "PR_Ink")
        for k in range(3): pipe(m, bez((s * .013, -.078, .281 - k * .003), (s * .03, -.084, .285 - k * .006), (s * .048, -.082, .283 - k * .010), (s * .066, -.074, .274 - k * .014), 5), [.0007, .0006, .0005, .0004, .0003, .0002], "PR_FurPale", 3)
        ear = [(s * (.027 + k * r * .013 + h * .012), -.0275 - .0095 * r + h * .003 + abs(k) * .004, .319 + h * .047 - k * r * .006) for h, r, k in ((.12, 1.0, -.8), (.12, 1.0, .8), (.55, .62, .7), (.86, .3, 0), (.55, .62, -.7))]
        m.face(ear[::s], "PR_EarPink", True)
    prism(m, [(-.0042, .2895), (0, .2850), (.0042, .2895), (0, .2908)], -.0845, -.076, "PR_Claw", .001)
    m.v[i:] = turned(m.v[i:])
    return m.done()


def pigeon():
    m = PM("SM_Pigeon")
    def parts(t):
        pipe(t, bez((0, .105, .098), (0, .04, .100), (0, -.045, .105), (0, -.062, .160), 10) + [(0, -.066, .185), (0, -.070, .205)], [.014, .025, .036, .044, .049, .051, .049, .044, .037, .030, .025, .021, .018], "PR_Feather", 16)
        ball(t, (0, -.074, .215), .0195, "PR_Feather", 14, 10, (.92, 1.12, .98)); ball(t, (0, -.052, .118), .040, "PR_Feather", 14, 10, (.98, .95, 1.05))
        for s in (-1, 1): pipe(t, [(s * .021, .006, .085), (s * .021, .0, .058), (s * .020, -.002, .045)], [.018, .011, .006], "PR_Feather", 10)
    add_skin(m, skin_over(parts, .0036, 2600, 4), lambda x, y, z: "PR_FeatherNeck" if z > .152 and y < -.028 and z < .197 else "PR_FeatherDark" if z >= .196 else "PR_Feather")
    girth = ((-.080, .030), (-.055, .043), (-.030, .0505), (0, .0505), (.030, .0465), (.060, .038), (.090, .025), (.125, .010))
    def body(y):
        for (a, p), (b, q) in zip(girth, girth[1:]):
            if y <= b: return p + (q - p) * (y - a) / (b - a)
        return .010
    for s in (-1, 1):  # folded wing: shoulder shell, two dark bars, long primaries over the tail
        def wing(u, v):
            y = -.058 + .172 * v
            b = body(y); ease = sin(pi * min(1, .10 + v * 1.6) / 2)
            dz = b * (-.50 * ease + (1.30 * ease) * u) - .004 * v
            x = math.sqrt(max(.00001, b * b - dz * dz)) + .0045 + .0022 * sin(pi * u) - .003 * (1 - ease)
            return (s * x, y, .1035 + dz - .004 * v)
        f = wing if s < 0 else (lambda u, v: wing(1 - u, v))
        sheet(m, f, 6, 12, "PR_Feather", .003, pick=lambda u, v: "PR_FeatherDark" if .60 < v < .68 or .76 < v < .84 or v > .93 else "PR_Feather")
        for k in range(3):
            P = [(s * (.024 + .003 * k), .080, .115 - k * .008), (s * (.015 + .002 * k), .125, .106 - k * .006), (s * (.005 + .002 * k), .160 - k * .010, .098 - k * .004)]
            ribs = [[(x + a * w, y, z + b * t) for a, b in ((-1, 0), (0, -1), (1, 0), (0, 1))] for (x, y, z), w, t in zip(P, (.007, .006, .002), (.006, .004, .0015))]
            m.loft(ribs[::1] if (V(ribs[0][1]) - V(ribs[0][0])).cross(V(ribs[0][2]) - V(ribs[0][1])).y > 0 else [r[::-1] for r in ribs], "PR_FeatherDark", True, False)
        with m.at(s * .0150, -.082, .2175, rz=s * 90): turn_y(m, .0040, .003, "PR_PrAmber", 10); flat(m, circle(0, 0, .0021, 8), -.0018, "PR_Ink")
        x = s * .020
        pipe(m, [(x, -.002, .060), (x, .004, .028), (x, -.004, .006)], .0032, "PR_Claw", 6, .008)
        for a in (-32, 0, 32, 180): L = .026 if a != 180 else .015; pipe(m, [(x, -.004, .006), (x + L * .6 * sin(rad(a)), -.004 - L * .6 * cos(rad(a)), .0055), (x + L * sin(rad(a)), -.004 - L * cos(rad(a)), .0018)], [.0028, .0023, .0010], "PR_Claw", 5)
    def tail(u, v):
        return ((.5 - u) * (.030 + .034 * v), .085 + .095 * v - .012 * (2 * u - 1) ** 2 * v, .104 - .022 * v - .006 * (2 * u - 1) ** 2)
    sheet(m, lambda u, v: tail(1 - u, v), 6, 4, "PR_Feather", .003, pick=lambda u, v: "PR_FeatherDark" if v > .75 else "PR_Feather")
    m.loft([[(r * cos(a) * 1.0, y, z + r * .8 * sin(a)) for a in (-2 * pi * k / 8 for k in range(8))][::-1] for y, z, r in ((-.090, .2130, .0062), (-.098, .2125, .0050), (-.107, .2105, .0032), (-.1125, .2070, .0010))][::1], "PR_Ink")
    ball(m, (0, -.0965, .2165), .0042, "PR_FurPale", 8, 6, (1.1, 1.1, .7))
    return m.done()


def umbrella():
    """Open umbrella, upright. The crook rests on z = 0; hands go at about z = 0.10."""
    m = PM("SM_Umbrella")
    N, R, H = 8, .52, .86
    def can(u, v):
        a = 2 * pi * (1 - u); k = (u * N) % 1
        s = sin(pi * k)  # cloth pulls in and up between the ribs
        r = R * (v ** .96) * (1 - .10 * s * v ** 1.5) + .012
        z = H - .225 * v ** 2.1 + .026 * s * v * v * 1.2 - .012 * s * sin(pi * v)
        return (r * cos(a), r * sin(a), z)
    sheet(m, can, N * 6, 8, "PR_Umbrella", .002)
    turn(m, [(.030, H - .012), (.032, H + .001), (.012, H + .008), (.010, H + .012), (.008, H + .055), (.0055, H + .060), (.0045, H + .085)], "PR_Black", 12)
    for i in range(N):
        a = 2 * pi * i / N
        P = [can(1 - i / N if i else 0, v / 8) for v in range(9)]
        P = [(x, y, z - .006) for x, y, z in P]
        pipe(m, P, .0022, "PR_Steel", 4)
        e = V(P[-1]); d = V((cos(a), sin(a), -.35)).normalized()
        pipe(m, [e - d * .004, e + d * .016], [.0036, .0028], "PR_Steel", 6)
        q = V(P[4]); pipe(m, [(.013 * cos(a), .013 * sin(a), H - .25), tuple(q)], .0020, "PR_Steel", 4)
    pipe(m, [(0, 0, .10), (0, 0, H + .002)], .0060, "PR_Steel", 10)
    turn(m, [(.011, H - .30), (.011, H - .255), (.016, H - .252), (.016, H - .243), (.009, H - .24)], "PR_Steel", 12)
    hook = [(0, 0, .235), (0, 0, .15), (0, 0, .055)] + [(0, -.042 + .042 * cos(rad(b)), .055 + .042 * sin(rad(b)) - .0) for b in range(-20, -181, -20)] + [(0, -.084, .070)]
    dz = -min(p[2] for p in hook) + .0115
    pipe(m, [(x, y, z + dz) for x, y, z in hook], [.0095] + [.0112] * (len(hook) - 2) + [.0095], "PR_Oak", 10)
    turn(m, [(.0118, .222 + dz), (.0118, .240 + dz)], "PR_Brass", 12)
    pipe(m, [(0, -.084, .066 + dz), (0, -.084, .074 + dz)], .0105, "PR_Brass", 10)
    return m.done()


def assets():
    return [street_lamp(), phone_booth(), mailbox(), hydrant(), trash_can(), crate(), water_tower(), hotel_sign(), newsstand(), refuse(), bench(), fire_alarm(), traffic_signal(), street_clock(), awning(),
            poster_set(), *(poster(i) for i in range(5)), steam_vent(), puddle_decal(), alley_pipes(), laundry(), cables(), neon_arrow(), neon_cocktail(), rooftop_vent(), ladder(), pigeon(), cat(), umbrella()]
