"""Streets, junction, alley, sewer and roof tiles. Every tile meets its neighbours with identical edge vertices.

Road surfaces are drawn as flat plans (outlines, seams, paint, patches) and cut into one welded mesh, so nothing is
laid on top of anything else. Heights come from one shared road profile, which is why all tiles join."""
import math
import random
from mathutils import Vector as V
from mathutils.geometry import delaunay_2d_cdt
from nr_mesh import MATS, Mesh
from nr_kit import GLYPH
from nr_textures import TILE
from kit import _surfaces  # registers the Gnd* materials

HALF, KERB, EDGE, TOP, KTOP, BASE = 6.0, .22, 10.22, .165, .17, -.12
SEAM = .24                 # lengthwise paving joint beside the lane line
JOINTS = (6.22, 7.55, 8.88, 10.22)
MANHOLE, HATCH, DRAIN = (2.0, -2.0), (-1.5, 9.42), 3.0
MATS.update({"GndGutter": ("Paving", (.60, .62, .66), 1, 0, 0), "GndMud": (None, (.0085, .0085, .0075), .62, 0, 0),
             "GndTread": (None, (.045, .047, .052), .38, .85, 0), "GndBrickShaft": ("Brick", (.36, .38, .42), 1, 0, 0),
             "GndPipe": ("Metal", (.8, .8, .8), 1, .5, 0), "GndTimber": (None, (.030, .018, .010), .62, 0, 0)})


def ss(a, b, x):
    t = min(1, max(0, (x - a) / (b - a)))
    return t * t * (3 - 2 * t)


def wave(x, y, seed=0):
    """Gentle unevenness, about -1..1."""
    return (math.sin(1.9 * x + 1.1 * y + seed) + math.sin(-1.3 * x + 2.3 * y + 2.1 * seed + 1) + math.sin(3.1 * x - .7 * y + 3.7 * seed + 2)) / 3


class G(Mesh):
    """Mesh with optional exact texture coordinates per face."""
    def __init__(self, name):
        super().__init__(name)
        self.uv = {}

    def quad(self, pts, mat, uv=None, smooth=False):
        self.face(pts, mat, smooth)
        if uv:
            self.uv[len(self.f) - 1] = uv

    def tube(self, pts, r, mat, n=8):
        """The toolkit's tube comes out wound inwards; turn it round when that is the case."""
        f0 = len(self.f)
        super().tube(pts, r, mat, n)
        o = V(self.v[self.f[f0][0]])
        vol = sum((V(self.v[f[0]]) - o).dot((V(self.v[a]) - o).cross(V(self.v[b]) - o)) for f in self.f[f0:] for a, b in zip(f[1:], f[2:]))
        if vol < 0:
            self.f[f0:] = [f[::-1] for f in self.f[f0:]]

    def done(self, bevel=0):
        keep, v = {}, []
        for f in self.f:
            for i in f:
                if i not in keep:
                    keep[i] = len(v); v.append(self.v[i])
        self.v, self.f = v, [tuple(keep[i] for i in f) for f in self.f]
        n = len(self.f)
        o = self.finish(bevel)
        me = o.data
        assert len(me.polygons) == n, f"{self.name}: broken faces"
        lay = me.uv_layers["UVMap"].data
        for i, uv in self.uv.items():
            for li, q in zip(me.polygons[i].loop_indices, uv):
                lay[li].uv = q
        return o

    def pit(self, x0, x1, y0, y1, z0, z1, wall, floor=None):
        """An open-topped box seen from inside."""
        a, b, c, d = (x0, y0), (x1, y0), (x1, y1), (x0, y1)
        for p, q in ((a, b), (b, c), (c, d), (d, a)):
            self.face([(*q, z0), (*p, z0), (*p, z1), (*q, z1)], wall)
        if floor:
            self.face([(*a, z0), (*b, z0), (*c, z0), (*d, z0)], floor)

    def well(self, cx, cy, r0, r1, z0, z1, mat, n=32, tile=1.8, smooth=True):
        """Round shaft wall seen from inside, bottom radius r0 to top radius r1."""
        turn = max(1, round(2 * math.pi * r1 / tile))
        for k in range(n):
            a, b = 2 * math.pi * k / n, 2 * math.pi * (k + 1) / n
            P = lambda q, r, z: (cx + r * math.cos(q), cy + r * math.sin(q), z)
            self.quad([P(b, r0, z0), P(a, r0, z0), P(a, r1, z1), P(b, r1, z1)], mat,
                      [(turn * (k + 1) / n, z0 / tile), (turn * k / n, z0 / tile), (turn * k / n, z1 / tile), (turn * (k + 1) / n, z1 / tile)], smooth)

    def disc(self, cx, cy, z, r, mat, n=32, r0=0):
        for k in range(n):
            a, b = 2 * math.pi * k / n, 2 * math.pi * (k + 1) / n
            P = lambda q, s: (cx + s * math.cos(q), cy + s * math.sin(q), z)
            self.face([P(a, r0), P(a, r), P(b, r), P(b, r0)] if r0 else [(cx, cy, z), P(a, r), P(b, r)], mat)


# ---------------------------------------------------------------- plan cutting
def inside(poly, x, y):
    c = False
    for (x0, y0), (x1, y1) in zip(poly, poly[1:] + poly[:1]):
        if (y0 > y) != (y1 > y) and x < (x1 - x0) * (y - y0) / (y1 - y0) + x0:
            c = not c
    return c


def rect(x0, x1, y0, y1):
    return [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]


def circle(cx, cy, r, n=32):
    return [(cx + r * math.cos(2 * math.pi * k / n), cy + r * math.sin(2 * math.pi * k / n)) for k in range(n)]


def ragged(x0, x1, y0, y1, rnd, amp=.007, step=.22):
    """Hand-painted rectangle: edges wander a few millimetres."""
    out = []
    c = rect(x0, x1, y0, y1)
    for (ax, ay), (bx, by) in zip(c, c[1:] + c[:1]):
        n = max(1, round(math.hypot(bx - ax, by - ay) / step))
        out += [(ax + (bx - ax) * k / n + rnd.uniform(-amp, amp), ay + (by - ay) * k / n + rnd.uniform(-amp, amp)) for k in range(n)]
    return out


def turned(x, y, w, h, deg):
    c, s = math.cos(math.radians(deg)), math.sin(math.radians(deg))
    return [(x + a * c - b * s, y + a * s + b * c) for a, b in ((-w / 2, -h / 2), (w / 2, -h / 2), (w / 2, h / 2), (-w / 2, h / 2))]


def plan(m, outer, areas, z, base, lines=(), pts=(), uv=None, smooth=True, place=None, holes=(), skirt="GndJoint", drop=.09, border=None):
    """Cut `outer` along every outline and line, give each piece the material of the last area that holds it, lift to z(x, y).
    areas: [(outline, material)]. holes: outlines left open, with a cut edge. border(x, y): True on outer edges that get a side face."""
    vs, es = [], []
    def add(poly, closed=True):
        i = len(vs)
        vs.extend(V(p) for p in poly)
        es.extend((i + k, i + k + 1) for k in range(len(poly) - 1))
        if closed:
            es.append((i + len(poly) - 1, i))
    add(outer)
    for p, _ in areas:
        add(p)
    for p in holes:
        add(p)
    for p in lines:
        add(p, False)
    segs = [(vs[a], vs[b]) for a, b in es]
    for x, y in pts:   # filler points keep the triangles even; skip those that would make slivers
        if inside(outer, x, y):
            for a, b in segs:
                ex, ey = b.x - a.x, b.y - a.y
                t = min(1, max(0, ((x - a.x) * ex + (y - a.y) * ey) / (ex * ex + ey * ey + 1e-12)))
                if math.hypot(a.x + t * ex - x, a.y + t * ey - y) < .13:
                    break
            else:
                vs.append(V((x, y)))
    ov, _, of, *_ = delaunay_2d_cdt(vs, es, [], 0, 1e-5)
    boxes = [(min(q[0] for q in p), max(q[0] for q in p), min(q[1] for q in p), max(q[1] for q in p), p, mt) for p, mt in [*areas, *((h, None) for h in holes)]]
    place = place or (lambda x, y, h: (x, y, h))
    use, at = {}, {}
    def vert(i):   # only points that end up in a face
        if i not in at:
            at[i] = len(m.v)
            m.v.append(place(ov[i].x, ov[i].y, z(ov[i].x, ov[i].y)))
        return at[i]
    for f in of:
        cx, cy = sum(ov[i].x for i in f) / len(f), sum(ov[i].y for i in f) / len(f)
        a, b, c = (ov[i] for i in f[:3])
        area = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x)
        if abs(area) < 1e-8 or not inside(outer, cx, cy):
            continue
        mat = base
        for x0, x1, y0, y1, p, mt in boxes:
            if x0 <= cx <= x1 and y0 <= cy <= y1 and inside(p, cx, cy):
                mat = mt
        f = list(f) if area > 0 else list(f)[::-1]
        if callable(mat):
            mat = mat(cx, cy)
        if mat is None:
            continue
        m._f([vert(i) for i in f], mat, smooth)
        if uv:
            q = uv(mat, cx, cy)
            if q:
                m.uv[len(m.f) - 1] = [q(ov[i].x, ov[i].y) for i in f]
        for i, j in zip(f, f[1:] + f[:1]):
            use[(i, j)] = 1
    for i, j in use:   # open edges: sides of holes, and the outer sides asked for
        if (j, i) in use:
            continue
        a, b = ov[i], ov[j]
        mx, my = (a.x + b.x) / 2, (a.y + b.y) / 2
        out = border and border(mx, my)
        if out or any(x0 - .01 <= mx <= x1 + .01 and y0 - .01 <= my <= y1 + .01 for x0, x1, y0, y1, _, mt in boxes[len(areas):]):
            za, zb = z(a.x, a.y), z(b.x, b.y)
            la, lb = (BASE, BASE) if out else (za - drop, zb - drop)
            m.face([place(b.x, b.y, zb), place(a.x, a.y, za), place(a.x, a.y, la), place(b.x, b.y, lb)], out or skirt)


# ---------------------------------------------------------------- shared heights
def road_z(d):
    """Road height by distance from the kerb face: crown, then a dished gutter in the last half metre."""
    if d >= .5:
        return .08 * (1 - ((HALF - min(d, HALF)) / HALF) ** 2)
    a = .08 * (1 - (5.5 / 6) ** 2)
    return a + (-.012 - a) * ss(0, 1, (.5 - d) / .34) if d > .16 else -.012


# ---------------------------------------------------------------- cast iron
def relief(m, line, w, h, frame, mat):
    """Raised stroke with mitred corners. frame(a, b, c) maps plan position and height to space."""
    n, L, R = len(line), [], []
    closed = line[0] == line[-1]
    for i, p in enumerate(line):
        a = line[i - 1] if i else (line[-2] if closed else None)
        b = line[i + 1] if i < n - 1 else (line[1] if closed else None)
        d0 = V((p[0] - a[0], p[1] - a[1])).normalized() if a else None
        d1 = V((b[0] - p[0], b[1] - p[1])).normalized() if b else None
        t = ((d0 or d1) + (d1 or d0))
        t = t.normalized() if t.length > .01 else d0
        k = w / 2 / max(.55, t.dot(d0 or d1))
        ext = 0 if (a and b) else (-w / 2 if not a else w / 2)
        q = (p[0] + t.x * ext, p[1] + t.y * ext)
        L.append((q[0] - t.y * k, q[1] + t.x * k)); R.append((q[0] + t.y * k, q[1] - t.x * k))
    mid = lambda p, q, f: (p[0] + (q[0] - p[0]) * f, p[1] + (q[1] - p[1]) * f)
    F = lambda p, c: frame(p[0], p[1], c)
    for i in range(n - 1):
        l0, l1, r0, r1 = L[i], L[i + 1], R[i], R[i + 1]
        tl0, tl1, tr0, tr1 = mid(l0, r0, .2), mid(l1, r1, .2), mid(r0, l0, .2), mid(r1, l1, .2)
        h1 = h + .00012 * i   # a letter whose stroke comes back on itself must not share a plane
        m.face([F(tr0, h1), F(tr1, h1), F(tl1, h1), F(tl0, h1)], mat)
        m.face([F(r0, 0), F(r1, 0), F(tr1, h), F(tr0, h)], mat)
        m.face([F(l1, 0), F(l0, 0), F(tl0, h), F(tl1, h)], mat)
    if not closed:
        m.face([F(L[0], 0), F(R[0], 0), F(mid(R[0], L[0], .2), h), F(mid(L[0], R[0], .2), h)], mat)
        m.face([F(R[-1], 0), F(L[-1], 0), F(mid(L[-1], R[-1], .2), h), F(mid(R[-1], L[-1], .2), h)], mat)


def lettering(m, text, size, frame, mat, h=.004, gap=.42):
    """Raised cast letters centred on frame's origin. Strokes that cross differ slightly in height, so tops never coincide."""
    w = size * .62
    total = len(text) * w * (1 + gap) - w * gap
    for i, ch in enumerate(text):
        for j, g in enumerate(GLYPH.get(ch, [])):
            relief(m, [(-total / 2 + i * w * (1 + gap) + a * w, b * size) for a, b in g], size * .17, h + .0005 * j, frame, mat)


def turn(m, cx, cy, z, prof, mat, n=40, smooth=True):
    """Welded surface of revolution. prof runs up the outside and inwards over the top: (radius, height)."""
    m.loft([[(cx + r * math.cos(2 * math.pi * k / n), cy + r * math.sin(2 * math.pi * k / n), z + h) for k in range(n)] for r, h in prof], mat, False, smooth)


def ring(m, cx, cy, z, r0, r1, h, mat, n=40):
    """Raised flat ring with small chamfers."""
    c = min(h, (r1 - r0) * .3)
    turn(m, cx, cy, z, [(r1, 0), (r1 - c, h), (r0 + c, h), (r0, 0)], mat, n)


CR, CT = .335, .046   # cover radius and thickness


def cover(m, cx=0, cy=0, z=0, under=True, turn_by=0.0):
    """Cast-iron sewer cover, bottom at z. Studded for tyres, lettered by the city foundry."""
    iron, worn = "GndIron", "GndIronWorn"
    n = 56
    P = lambda q, r, zz: (cx + r * math.cos(q), cy + r * math.sin(q), z + zz)
    top = CT - .007
    turn(m, cx, cy, z, [(CR - .006, 0), (CR - .001, .006), (CR, top), (CR - .001, top + .001)], iron, n)
    for k in range(n):
        a, b = 2 * math.pi * k / n, 2 * math.pi * (k + 1) / n
        m.face([P(a, 0, top), P(a, CR - .001, top), P(b, CR - .001, top)], iron)
        if under:
            m.face([P(b, CR - .006, 0), P(a, CR - .006, 0), P(a, CR - .03, 0), P(b, CR - .03, 0)], iron)
            m.face([P(b, CR - .03, 0), P(a, CR - .03, 0), P(a, CR - .036, .026), P(b, CR - .036, .026)], iron)
            m.face([P(0, 0, .026), P(b, CR - .036, .026), P(a, CR - .036, .026)], "GndRust")
    ring(m, cx, cy, z + top, CR - .022, CR - .002, .007, worn, n)
    ring(m, cx, cy, z + top, .212, .226, .006, worn, n)
    def bend(a0, r, sg):
        def f(a, b, c):
            q = a0 - sg * a / r
            s = r + sg * (b - .022)
            return (cx + s * math.cos(q), cy + s * math.sin(q), z + top + c)
        return f
    lettering(m, "PORT SORROW", .044, bend(math.pi / 2 + turn_by, .268, 1), worn, .006)
    lettering(m, "SEWER", .044, bend(-math.pi / 2 + turn_by, .268, -1), worn, .006)
    for q0, q1 in ((-.62, -.24), (.24, .62)):   # cast arcs fill the band between the words
        for side in (0, math.pi):
            q = [side + turn_by + q0 + (q1 - q0) * k / 6 for k in range(7)]
            relief(m, [(cx + .268 * math.cos(v), cy + .268 * math.sin(v)) for v in q], .012, .005, lambda a, b, c: (a, b, z + top + c), worn)
    for sg in (0, math.pi):   # small lozenges between the words
        q = sg + turn_by
        c0 = P(q, .268, top)
        m.face([(c0[0] + .014, c0[1], c0[2] + .005), (c0[0], c0[1] + .014, c0[2] + .005), (c0[0] - .014, c0[1], c0[2] + .005), (c0[0], c0[1] - .014, c0[2] + .005)], worn)
        for (dx, dy), (ex, ey) in (((.014, 0), (0, .014)), ((0, .014), (-.014, 0)), ((-.014, 0), (0, -.014)), ((0, -.014), (.014, 0))):
            m.face([(c0[0] + dx * 1.3, c0[1] + dy * 1.3, c0[2]), (c0[0] + ex * 1.3, c0[1] + ey * 1.3, c0[2]), (c0[0] + ex, c0[1] + ey, c0[2] + .005), (c0[0] + dx, c0[1] + dy, c0[2] + .005)], worn)
    p, s = .052, .0165
    for i in range(-4, 5):
        for j in range(-4, 5):
            x, y = i * p + (p / 2 if j % 2 else 0), j * p * .92
            if math.hypot(x, y) > .188 or (abs(x) > .12 and abs(y) < .03):
                continue
            m.face([(cx + x + a * s, cy + y + b * s, z + CT - .001) for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))], worn)
            for (a, b), (c, d) in (((-1, -1), (1, -1)), ((1, -1), (1, 1)), ((1, 1), (-1, 1)), ((-1, 1), (-1, -1))):
                m.face([(cx + x + a * s * 1.3, cy + y + b * s * 1.3, z + top), (cx + x + c * s * 1.3, cy + y + d * s * 1.3, z + top),
                        (cx + x + c * s, cy + y + d * s, z + CT - .001), (cx + x + a * s, cy + y + b * s, z + CT - .001)], worn)
    for sx in (-1, 1):   # lifting slots: raised collar round a dark keyhole
        x = cx + sx * .16
        ring(m, x, cy, z + top, .017, .028, .005, worn, 12)
        m.disc(x, cy, z + top + .0012, .0175, "GndVoid", 12)
    if under:
        for k in range(4):   # stiffening ribs underneath
            q = math.pi * k / 4
            dx, dy = math.cos(q), math.sin(q)
            ex, ey = -dy * .007, dx * .007
            A = [(cx + dx * t * .297 + ex * u, cy + dy * t * .297 + ey * u) for t, u in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
            zl = z + .006 + .0008 * k
            m.face([(*p, zl) for p in A[::-1]], iron)
            m.face([(*A[1], zl), (*A[0], zl), (*A[0], z + .026), (*A[1], z + .026)][::-1], iron)
            m.face([(*A[3], zl), (*A[2], zl), (*A[2], z + .026), (*A[3], z + .026)][::-1], iron)


def manhole_frame(m, cx, cy, z):
    """Iron seat for the cover; z is the road surface. The cover's bottom rests at z - CT."""
    n = 56
    turn(m, cx, cy, z, [(CR + .055, -.05), (CR + .053, -.002)], "GndIron", n)
    turn(m, cx, cy, z, [(CR + .053, -.002), (CR + .047, .003), (CR + .012, .003), (CR + .006, -.004)], "GndIronWorn", n)
    turn(m, cx, cy, z, [(CR + .006, -.004), (CR + .006, -CT)], "GndIron", n)
    turn(m, cx, cy, z, [(CR + .006, -CT), (.295, -CT)], "GndIron", n)
    turn(m, cx, cy, z, [(.295, -CT), (.295, -.16)], "GndIron", n)


def rungs(m, cx, cy, r, z0, z1, side=math.pi / 2, step=.3):
    """Iron steps set into a round shaft wall."""
    n = int((z1 - z0) / step)
    c, s = math.cos(side), math.sin(side)
    for k in range(n):
        z = z1 - .28 - k * step
        if z < z0 + .05:
            break
        q = lambda a, d: (cx + c * d - s * a, cy + s * d + c * a, z)
        m.tube([q(-.17, r + .03), q(-.17, r - .13), q(-.13, r - .155), q(.13, r - .155), q(.17, r - .13), q(.17, r + .03)], .0125, "GndRust", 6)


def drain(m, x, s):
    """Gutter grating with a cast kerb inlet behind it. s = +1 or -1: which kerb."""
    Y = lambda a, b: (min(s * a, s * b), max(s * a, s * b))
    z = -.036
    x0, x1, y0, y1 = x - .46, x + .46, 5.52, 5.96
    for a, b, c, d in ((x0, x1, y0, y0 + .035), (x0, x1, y1 - .03, y1), (x0, x0 + .035, y0 + .035, y1 - .03), (x1 - .035, x1, y0 + .035, y1 - .03)):
        m.box(a, b, *Y(c, d), z - .08, z, "GndIron")
    n = 15
    for k in range(n):   # bars run across the flow, so a cycle wheel cannot drop in
        c = x0 + .035 + (x1 - x0 - .07) * (k + .5) / n
        a, b = Y(y0 + .035, y1 - .03)
        hw, zt, zb = .0125, z - .004, z - .045
        m.face([(c - hw, a, zt), (c + hw, a, zt), (c + hw, b, zt), (c - hw, b, zt)], "GndIronWorn")
        m.face([(c - hw, b, zb), (c - hw, a, zb), (c - hw, a, zt), (c - hw, b, zt)], "GndIron")
        m.face([(c + hw, a, zb), (c + hw, b, zb), (c + hw, b, zt), (c + hw, a, zt)], "GndIron")
    for y in (y0 + .15, y1 - .145):
        m.box(x0 + .035, x1 - .035, *Y(y - .011, y + .011), z - .04, z - .0085, "GndIronWorn", "d")
    m.pit(x0 + .02, x1 - .02, *Y(y0 + .02, y1 - .015), -.62, z - .06, "GndBrickShaft", "GndWater")
    # kerb inlet: iron lintel on two cheeks, black throat behind
    a, b = x - .6, x + .6
    lo, hi = Y(6.0, 6.22)
    f = s * 6.0
    F = lambda px, d, pz: (px, s * (6.0 + d), pz)
    def quad(p, mt):
        m.face(p if s > 0 else p[::-1], mt)
    for u0, u1 in ((a, a + .09), (b - .09, b)):
        quad([F(u0, 0, BASE), F(u1, 0, BASE), F(u1, 0, .108), F(u0, 0, .108)], "GndIron")
    quad([F(a, 0, .108), F(b, 0, .108), F(b, .004, .158), F(a, .004, .158)], "GndIron")
    quad([F(a, .004, .158), F(b, .004, .158), F(b, .016, KTOP), F(a, .016, KTOP)], "GndIronWorn")
    quad([F(a, .016, KTOP), F(b, .016, KTOP), F(b, .22, KTOP), F(a, .22, KTOP)], "GndIron")
    quad([F(a, .22, KTOP), F(b, .22, KTOP), F(b, .22, TOP - .03), F(a, .22, TOP - .03)], "GndIron")
    for k in range(9):   # tread bars on the lid
        c = a + (b - a) * (k + .5) / 9
        m.box(c - .018, c + .018, *Y(6.05, 6.19), KTOP - .001, KTOP + .005, "GndIronWorn", "d")
    i0, i1 = a + .09, b - .09
    quad([F(i0, .20, BASE), F(i1, .20, BASE), F(i1, .20, .108), F(i0, .20, .108)], "GndVoid")
    quad([F(i0, 0, .108), F(i0, .20, .108), F(i1, .20, .108), F(i1, 0, .108)], "GndIron")
    quad([F(i0, .20, BASE), F(i0, .20, .108), F(i0, 0, .108), F(i0, 0, BASE)], "GndIron")
    quad([F(i1, 0, BASE), F(i1, 0, .108), F(i1, .20, .108), F(i1, .20, BASE)], "GndIron")
    quad([F(i0, 0, -.045), F(i1, 0, -.045), F(i1, .20, -.03), F(i0, .20, -.03)], "GndMud")
    for c in (x - .17, x + .17):   # guard bars in the throat
        m.box(c - .011, c + .011, *Y(6.012, 6.034), -.05, .108, "GndIron", "td")
    lettering(m, "PORT SORROW", .030, lambda u, v, c: F(x + s * u, -c + .0005 + .004 * (.012 + v) / .05, .119 + v), "GndIronWorn", .0035)
    return [rect(x0, x1, *Y(y0, y1))]


# ---------------------------------------------------------------- kerbs and paving
PROFILE = ((0, BASE), (.006, .145), (.011, .160), (.024, .1685), (.045, KTOP), (.212, KTOP), (KERB, .163), (KERB, .12))


def kerb(m, at, stones, rnd, dip=lambda s: 0, step=9.0, mat="GndKerb", knots=()):
    """Granite kerb along at(s) -> (x, y, nx, ny), n pointing to the pavement. stones: list of (s0, s1)."""
    rows = []
    for s0, s1 in stones:
        dz, dn = rnd.uniform(-.0025, .0015), rnd.uniform(-.002, .003)
        k = max(1, math.ceil((s1 - s0 - .016) / step))
        mid = sorted([s0 + .008 + (s1 - s0 - .016) * i / k for i in range(k + 1)] + [q for q in knots if s0 + .02 < q < s1 - .02])
        for s, tight in [(s0, True)] + [(q, False) for q in mid] + ([(s1, True)] if s1 == stones[-1][1] else []):
            x, y, nx, ny = at(s)
            low = 1 - dip(s) * (1 - .028 / KTOP)
            r = []
            for d, z in PROFILE:
                if z > 0:
                    z *= low
                if tight:
                    d, z = d + (.006 if d < .1 else 0), z - (.007 if z > .02 else 0)
                elif d < .2 and z > .02:
                    d, z = d + dn, z + dz
                r.append((x + nx * d, y + ny * d, z))
            rows.append((s, r))
    x, y, nx, ny = at(stones[0][0]); x1, y1, *_ = at(stones[0][0] + .01)
    left = (x1 - x) * ny - (y1 - y) * nx > 0
    t = TILE["Paving"]
    run = [0]
    for (d0, z0), (d1, z1) in zip(PROFILE, PROFILE[1:]):
        run.append(run[-1] + math.hypot(d1 - d0, z1 - z0))
    for (sa, a), (sb, b) in zip(rows, rows[1:]):
        for i in range(len(PROFILE) - 1):
            p, u = [a[i], b[i], b[i + 1], a[i + 1]], [(sa / t, run[i] / t), (sb / t, run[i] / t), (sb / t, run[i + 1] / t), (sa / t, run[i + 1] / t)]
            m.quad(p if left else p[::-1], mat, u if left else u[::-1])


def ramp_dip(v, back, flat, flare):
    """Dropped kerb made of three planes. v: distance along the kerb from the middle, back: 0 at the kerb to 1 at the first joint."""
    return max(0, min(1, 1 - back - max(0, abs(v) - flat) / flare))


def ramp_folds(c, flat, flare, place):
    """Fold lines between those planes."""
    return [[place(c + s * flat, 6.2), place(c + s * flat, 7.55)] for s in (-1, 1)] + [[place(c + s * (flat + flare), 6.22), place(c + s * flat, 7.55)] for s in (-1, 1)]


def near(v, marks):
    return min(abs(v - k) for k in marks)


def paving(m, outer, xs, ys, seed, holes=(), dip=lambda x, y: 0, border=None, broken=(), lines=(), extra=()):
    """Concrete flags with real joints. xs, ys: joint positions."""
    g, x0, x1, y0, y1 = .008, min(p[0] for p in outer), max(p[0] for p in outer), min(p[1] for p in outer), max(p[1] for p in outer)
    ln = []
    for v in xs:
        ln += [[(q, y0 - .5), (q, y1 + .5)] for q in (v - g, v, v + g)]
    for v in ys:
        ln += [[(x0 - .5, q), (x1 + .5, q)] for q in (v - g, v, v + g)]
    # keep joint lines inside the outline: CDT works on the hull, pieces outside are dropped
    def z(x, y):
        base = TOP - (TOP - .031) * dip(x, y)
        d = min(near(x, xs), near(y, ys))
        if d < g * .5:
            return base - .010
        i, j = sum(v < x for v in xs), sum(v < y for v in ys)
        r = random.Random(seed * 1000 + i * 37 + j)
        a, b, c = (r.uniform(-1, 1) for _ in range(3))
        return base + (0 if dip(x, y) > 0 else .0022 * (a * math.sin(x * 2) + b * math.sin(y * 2))) + .0012 * c
    def mat(cx, cy):
        if min(near(cx, xs), near(cy, ys)) < g:
            return "GndJoint"
        i, j = sum(v < cx for v in xs), sum(v < cy for v in ys)
        return "GndPavingB" if random.Random(seed * 77 + i * 13 + j * 5).random() < .34 else "GndPaving"
    cracks = []
    for line in broken:
        a = [(x, y) for x, y in line]
        cracks.append((a + [(x + .004, y + .005) for x, y in a[::-1]], "GndJoint"))
    plan(m, outer, [(outer, mat), *cracks, *extra], z, "GndPaving", lines=ln + list(lines), smooth=False, holes=holes, border=border, drop=.2, skirt="GndConcreteDark")


def crack(x0, y0, x1, y1, seed, n=9, amp=.05):
    r = random.Random(seed)
    return [(x0 + (x1 - x0) * k / n + (r.uniform(-amp, amp) if 0 < k < n else 0), y0 + (y1 - y0) * k / n + (r.uniform(-amp, amp) if 0 < k < n else 0)) for k in range(n + 1)]


def trickle(s0, s1, seed):
    """Width of the running water along the kerb; always 0.10 m at both ends of a tile."""
    def f(s):
        e = min(1, min(s - s0, s1 - s) / .8)
        return .10 + e * (.030 * math.sin(2.3 * s + seed) + .018 * math.sin(5.1 * s + 2 * seed))
    return f


def coal_plate(m, x, y, z):
    """Small round coal-chute lid let into the pavement."""
    ring(m, x, y, z, .125, .165, .006, "GndIronWorn", 28)
    m.disc(x, y, z + .001, .127, "GndIron", 28)
    ring(m, x, y, z + .001, .075, .087, .005, "GndIronWorn", 24)
    for k in range(8):
        q = 2 * math.pi * k / 8
        relief(m, [(x + .022 * math.cos(q), y + .022 * math.sin(q)), (x + .068 * math.cos(q), y + .068 * math.sin(q))], .012, .005, lambda a, b, c: (a, b, z + .001 + c), "GndIronWorn")


# ---------------------------------------------------------------- street tiles
def street(name, L=12.0, crossing=False, access=False, seed=1):
    m, rnd = G(name), random.Random(seed)
    h = L / 2
    mx, my = MANHOLE
    mz = road_z(HALF - abs(my))
    drains = [(-DRAIN - (.6 if crossing else 0), 1), (DRAIN + (.6 if crossing else 0), -1)]
    def z(x, y):
        d = HALF - abs(y)
        w = ss(0, .9, h - abs(x))
        v = road_z(d) + .0055 * w * ss(.55, 1.2, d) * wave(x, y, seed)
        for gx, s in drains:
            q = math.hypot(max(0, abs(x - gx) - .46), max(0, 5.52 - s * y))
            v -= .030 * (1 - ss(0, .55, q))
        if not crossing:
            t = 1 - ss(.44, .95, math.hypot(x - mx, y - my))
            v = v * (1 - t) + mz * t
        for (px, py, pw, ph, _) in cuts:
            if abs(x - px) < pw / 2 - .03 and abs(y - py) < ph / 2 - .03:
                v -= .005
        return v
    cuts = [(-3.4, 2.95, 2.3, 1.05, 1.2), (4.1, 4.35, 1.3, 1.7, -1.5), (-4.4, -3.9, 1.1, 2.2, .8)] if not crossing else [(4.3, 2.6, 1.7, .95, -1.0), (-4.6, -3.2, .9, 2.4, 1.0)]
    areas = []
    for px, py, pw, ph, deg in cuts:
        areas += [(turned(px, py, pw, ph, deg), "GndTar"), (turned(px, py, pw - .07, ph - .07, deg), "GndRoadPatch")]
    if not crossing:   # one long trench scar across the road, from the manhole to the kerb
        areas += [(rect(mx - .36, mx + .36, -5.5, my), "GndTar"), (rect(mx - .325, mx + .325, -5.5, my), "GndRoadPatch")]
    areas.append((rect(-h, h, SEAM - .012, SEAM + .012), "GndTar"))
    if crossing:
        for x in (-1.75, 1.75):
            areas.append((ragged(x - .15, x + .15, -5.42, 5.42, rnd), "GndRoadPaint"))
        for k in range(-5, 6):
            areas.append((ragged(-1.38, 1.38, k * .96 - .2, k * .96 + .2, rnd), "GndRoadPaint"))
        dashes = [(-4.4, 1.9), (4.4, 1.9)]
    else:
        dashes = [(-4, 1.9), (0, 1.9), (4, 1.9)]
    for c, l in dashes:
        areas.append((ragged(c - l / 2, c + l / 2, -.06, .06, rnd), "GndRoadPaint"))
    ks = [-h + .25 * i for i in range(int(L / .25) + 1)]
    for s in (-1, 1):
        O = lambda pts: pts if s > 0 else pts[::-1]
        areas.append((O([(-h, s * 5.5), (h, s * 5.5), (h, s * 6), (-h, s * 6)]), "GndGutter"))
        areas.append((O([(-h, s * 5.488), (h, s * 5.488), (h, s * 5.504), (-h, s * 5.504)]), "GndTar"))
        for x in (-h, -3, 0, 3, h):
            areas.append((rect(max(-h, x - .006), min(h, x + .006), min(s * 5.504, s * 6), max(s * 5.504, s * 6)), "GndJoint"))
        f = trickle(-h, h, seed + s)
        areas.append((O([(x, s * (6 - f(x))) for x in ks] + [(h, s * 6), (-h, s * 6)]), "GndWater"))
    holes = []
    for gx, s in drains:
        holes += drain(m, gx, s)
    if not crossing:
        areas.append((circle(mx, my, .44, 40), "GndTar"))
        holes.append(circle(mx, my, CR + .052, 40))
        manhole_frame(m, mx, my, mz)
        if access:
            m.well(mx, my, .40, .295, -.42, mz - .16, "GndBrickShaft")
            m.well(mx, my, .40, .40, -1.2, -.42, "GndBrickShaft")
            rungs(m, mx, my, .37, -1.2, -.05)
        else:
            cover(m, mx, my, mz - CT, False, .5)
    outer = [(-h, -6), *[(x, -6) for x in ks[1:-1]], (h, -6), (h, 6), *[(x, 6) for x in ks[1:-1][::-1]], (-h, 6)]
    side = sorted([round(-5 + i * .5, 3) for i in range(21)] + [q * (SEAM + e) for q in (-1, 1) for e in (-.012, .012)])
    outer = [(-h, -6), (h, -6), *[(h, y) for y in side], (h, 6), (-h, 6), *[(-h, y) for y in side[::-1]]]
    grid = [(-h + .5 * i, -5.25 + .5 * j) for i in range(1, int(L * 2)) for j in range(22)]
    t = TILE["Road"]
    def uv(mat, cx, cy):
        if mat == "GndRoadPatch":
            return lambda x, y: (x / t + .37 + .21 * round(cx), y / t + .55)
        if mat.startswith("GndRoad"):
            return (lambda x, y: (x / t, y / t)) if cy > SEAM else (lambda x, y: (-x / t, -y / t))   # the two halves never show the same stretch side by side
    plan(m, outer, areas, z, "GndRoad", pts=grid, uv=uv, holes=holes, skirt="GndIron", border=lambda x, y: "GndConcreteDark" if abs(x) > h - .001 else None)
    # pavements
    xs = [-h + 1.5 * i for i in range(int(L / 1.5) + 1)]
    for s in (-1, 1):
        gx = next(x for x, q in drains if q == s)
        dip = (lambda v: ramp_dip(v, 0, .75, .65)) if crossing else (lambda v: 0)
        for a, b in ((-h, gx - .6), (gx + .6, h)):
            cut = [a] + [v for v in xs if a + .4 < v < b - .4] + [b]
            if crossing:
                cut = [v for v in cut if abs(v) > .1]
            kerb(m, lambda q: (q, s * 6.0, 0, s), list(zip(cut, cut[1:])), rnd, dip, 9, knots=(-1.4, -.75, .75, 1.4) if crossing else ())
        ramp = (lambda x, y: ramp_dip(x, max(0, (abs(y) - 6.22) / 1.33), .75, .65)) if crossing else (lambda x, y: 0)
        ys = [s * v for v in JOINTS]
        a, b = sorted((s * 6.22, s * EDGE))
        hole = []
        if access and s > 0:
            hx, hy = HATCH
            hole = [rect(hx - HW - .05, hx + HW + .05, hy - HD - .05, hy + HD + .05)]
        broken = [crack(-h + 3.05, s * 6.23, -h + 4.45, s * 7.54, seed + s)] if s > 0 else [crack(1.53, s * 8.87, 2.7, s * 7.56, seed + 5), crack(4.52, s * 9.3, 5.98, s * 9.9, seed + 6)]
        fold = ramp_folds(0, .75, .65, lambda x, y: (x, s * y)) if crossing else []
        paving(m, rect(-h, h, a, b), xs, ys, seed + s, hole, ramp, lambda x, y: "GndConcreteDark" if abs(y) > EDGE - .001 or abs(x) > h - .001 else None, broken, fold)
        if not access and not crossing and s < 0:
            coal_plate(m, -2.2, s * 9.55, TOP + .001)
    if crossing:   # iron traffic buttons outside the painted lines
        for x in (-2.15, 2.15):
            for k in range(-4, 5):
                y = k * 1.2 + (.0 if k else -.0)
                b = z(x, y)
                prof = [(.062, -.004), (.060, .004), (.048, .013), (.026, .018), (.004, .019)]
                m.loft([[(x + r * math.cos(2 * math.pi * i / 12), y + r * math.sin(2 * math.pi * i / 12), b + q) for i in range(12)] for r, q in prof], "GndIronWorn")
    return m.done()


def intersection():
    """Four 12 m streets meet here: centres of the joining tiles lie 16.22 m from the middle."""
    m, rnd = G("SM_Intersection"), random.Random(7)
    R, C = 2.4, 8.4
    n = 14
    def corner(d, sx, sy):   # line at distance d from the kerb face (minus = pavement side), from the x arm round to the y arm
        r = R + d
        return [(sx * EDGE, sy * (HALF - d))] + [(sx * (C - r * math.sin(q)), sy * (C - r * math.cos(q))) for q in (math.pi / 2 * k / n for k in range(n + 1))] + [(sx * (HALF - d), sy * EDGE)]
    def dist(x, y):
        x, y = abs(x), abs(y)
        if x < C and y < C:
            return math.hypot(C - x, C - y) - R
        return max(HALF - y if x >= C else -9, HALF - x if y >= C else -9)
    hub = (3.1, -2.6)
    hz = road_z(dist(*hub)) + .0
    def z(x, y):
        d = dist(x, y)
        w = ss(0, .9, EDGE - max(abs(x), abs(y)))
        v = road_z(d) + .008 * w * ss(.55, 1.4, d) * wave(x * .8, y * .8, 3)
        t = 1 - ss(.44, .95, math.hypot(x - hub[0], y - hub[1]))
        return v * (1 - t) + hz * t
    rim = []
    for sx, sy in ((1, 1), (-1, 1), (-1, -1), (1, -1)):
        c = corner(0, sx, sy)
        rim += c if sx * sy > 0 else c[::-1]
    # arm ends need the same points as the street tiles, so the edges are identical
    side = sorted([round(-5 + i * .5, 3) for i in range(21)] + [q * (SEAM + e) for q in (-1, 1) for e in (-.012, .012)])
    full = []
    for p, q in zip(rim, rim[1:] + rim[:1]):
        full.append(p)
        if abs(p[0]) == EDGE and p[0] == q[0]:
            full += [(p[0], y) for y in (side if q[1] > p[1] else side[::-1])]
        elif abs(p[1]) == EDGE and p[1] == q[1]:
            full += [(x, p[1]) for x in (side if q[0] > p[0] else side[::-1])]
    areas = []
    for px, py, pw, ph, deg in ((-3.4, 3.1, 2.6, 1.3, 2), (4.6, 2.9, 1.2, 2.3, -1), (-2.6, -4.3, 1.5, 1.1, 1.5)):
        areas += [(turned(px, py, pw, ph, deg), "GndTar"), (turned(px, py, pw - .07, ph - .07, deg), "GndRoadPatch")]
    for s in (-1, 1):   # construction joints: across each arm, and at each arm end
        areas.append((rect(-5.5, 5.5, s * 6.55 - .014, s * 6.55 + .014), "GndTar"))
        a, b = sorted((s * (EDGE - .03), s * EDGE))
        areas += [(rect(-5.5, 5.5, a, b), "GndTar"), (rect(a, b, -5.5, 5.5), "GndTar")]
        for k in (7.75, 9.85):
            a, b = sorted((s * (k - .12), s * (k + .12)))
            areas += [(ragged(a, b, -5.4, 5.4, rnd), "GndRoadPaint"), (ragged(-5.4, 5.4, a, b, rnd), "GndRoadPaint")]
    for sx, sy in ((1, 1), (-1, 1), (-1, -1), (1, -1)):
        band = lambda d0, d1: corner(d0, sx, sy) + corner(d1, sx, sy)[::-1]
        areas += [(band(.5, 0), "GndGutter"), (band(.512, .496), "GndTar")]
        for q in (0, .5, 1):
            e = math.pi / 2 * q
            ux, uy = math.sin(e), math.cos(e)
            areas.append(([(sx * (C - ux * r + o * uy), sy * (C - uy * r - o * ux)) for r, o in ((R + .496, -.006), (R, -.006), (R, .006), (R + .496, .006))], "GndJoint"))
        for k in (0, 1):   # pan joints exactly at the tile border
            j = [(EDGE - .006, HALF), (EDGE, HALF), (EDGE, 5.504), (EDGE - .006, 5.504)]
            areas.append(([(sx * (b if k else a), sy * (a if k else b)) for a, b in j], "GndJoint"))
        c0, c1 = corner(0, sx, sy), corner(.10, sx, sy)
        fine = []
        for i, (p, q) in enumerate(zip(c1, c1[1:])):
            fine.append(p)
            if 0 < i < len(c1) - 2:
                w = .10 + .028 * math.sin(i * 1.7 + sx + 2 * sy)
                ux, uy = sx * C - p[0], sy * C - p[1]
                l = math.hypot(ux, uy)
                fine[-1] = (sx * C - ux / l * (R + w), sy * C - uy / l * (R + w))
        areas.append((fine + [c1[-1]] + c0[::-1], "GndWater"))
    areas.append((circle(*hub, .44, 40), "GndTar"))
    grid = [(-10 + .55 * i, -10 + .55 * j) for i in range(37) for j in range(37)]
    t = TILE["Road"]
    def uv(mat, cx, cy):
        if mat == "GndRoadPatch":
            return lambda x, y: (x / t + .37, y / t + .55 + .3 * round(cx))
        if mat.startswith("GndRoad"):
            return (lambda x, y: (y / t, x / t + .5)) if abs(cy) > 6.55 else (lambda x, y: (x / t, y / t))   # wheel paths follow each arm
    onrim = lambda x, y: "GndConcreteDark" if max(abs(x), abs(y)) > EDGE - .001 else None
    plan(m, full, areas, z, "GndRoad", pts=grid, uv=uv, holes=[circle(*hub, CR + .052, 40)], skirt="GndIron", border=onrim)
    manhole_frame(m, *hub, hz)
    cover(m, *hub, hz - CT, False, 1.1)
    # cast button at the centre: turning traffic keeps outside it
    cz = z(0, 0)
    prof = [(.205, -.01), (.20, .008), (.19, .014), (.165, .016), (.15, .030), (.11, .046), (.06, .054), (.005, .056)]
    m.loft([[(r * math.cos(2 * math.pi * i / 28), r * math.sin(2 * math.pi * i / 28), cz + q) for i in range(28)] for r, q in prof], "GndIronWorn")
    # kerbs and pavement corners
    arc, st = R * math.pi / 2, EDGE - C
    RAMP = 8.98
    marks = [v for v in JOINTS]
    for sx, sy in ((1, 1), (-1, 1), (-1, -1), (1, -1)):
        def at(s):
            if s <= st:
                return sx * (EDGE - s), sy * HALF, 0, sy
            if s >= st + arc:
                return sx * HALF, sy * (C + s - st - arc), sx, 0
            q = (s - st) / R
            return sx * (C - R * math.sin(q)), sy * (C - R * math.cos(q)), sx * math.sin(q), sy * math.cos(q)
        FL, FR = .36, .62
        fall = lambda v: ramp_dip(v - RAMP, 0, FL, FR)
        def dip(s):
            x, y, *_ = at(s)
            return fall(abs(x)) if s < st + arc / 2 else fall(abs(y))
        T = 2 * st + arc
        cut = [0, .24, 2.10, st + arc * .36, st + arc * .64, T - 2.10, T - .24, T]
        k = [EDGE - RAMP + q for q in (-FL - FR, -FL, FL)]
        kerb(m, at, list(zip(cut, cut[1:])), rnd, dip, .17, knots=k + [T - q for q in k])
        def slope(x, y):
            x, y = abs(x), abs(y)
            return ramp_dip(x - RAMP, max(0, (y - 6.22) / 1.33), FL, FR) if x > y else ramp_dip(y - RAMP, max(0, (x - 6.22) / 1.33), FL, FR)
        c = corner(-KERB, sx, sy)
        c = c + [(sx * EDGE, sy * EDGE)]
        if sx * sy < 0:
            c = c[::-1]
        fold = ramp_folds(RAMP, FL, FR, lambda a, b: (sx * a, sy * b)) + ramp_folds(RAMP, FL, FR, lambda a, b: (sx * b, sy * a))
        paving(m, c, [sx * v for v in marks], [sy * v for v in marks], 20 + sx + 3 * sy, (), slope, onrim, [crack(sx * 8.9, sy * 8.9, sx * 10.2, sy * 9.7, 3)] if sx > 0 else [], fold)
    return m.done()


# ---------------------------------------------------------------- alley
def alley(name="SM_Alley_6m", L=6.0, mouth=False, seed=3):
    """Runs along X between two walls 4 m apart. Side edges at z = 0, falling to a dished granite channel."""
    m, rnd = G(name), random.Random(seed)
    h, CH = L / 2, .25
    level = (lambda x: ss(-h, h - .1, x)) if mouth else (lambda x: 1)
    def z(x, y):
        a = abs(y)
        e = 0 if mouth else min(1, (h - abs(x)) / .7)
        fall = -.028 * (2 - max(a, CH)) / 1.75 - (.014 * (1 - (a / CH) ** 2) if a < CH else 0)   # shallow: the rules walk on a level floor
        return fall * level(x) + .013 * max(0, e) * wave(x * 1.3, y * 1.6, seed) * ss(0, .5, 2 - a) * ss(CH, .6, a)
    U = lambda x, y: (y / 2, x / 2)
    gate = None if mouth else (-.225, .225)
    def sett(x0, x1, y0, y1, U, k=1):
        """One hand-dressed stone, lined up with the stones of the Cobble texture."""
        up, tx, ty = k * rnd.uniform(-.007, .006), k * rnd.uniform(-.045, .045), k * rnd.uniform(-.03, .03)
        if rnd.random() < .04:
            up -= .012
        cx, cy, j, i0 = (x0 + x1) / 2, (y0 + y1) / 2, lambda: rnd.uniform(-.0028, .0028), len(m.v)
        for ins, dz in ((.0075, -.045), (.0105, -.007), (.021, 0)):
            m.v += [(px, py, z(px, py) + dz + up + tx * (px - cx) + ty * (py - cy)) for px, py in
                    ((x0 + ins + j(), y0 + ins + j()), (x1 - ins + j(), y0 + ins + j()), (x1 - ins + j(), y1 - ins + j()), (x0 + ins + j(), y1 - ins + j()))]
        for q in [(4 * r + e, 4 * r + (e + 1) % 4, 4 * r + 4 + (e + 1) % 4, 4 * r + 4 + e) for r in (0, 1) for e in range(4)] + [(8, 9, 10, 11)]:
            m._f([i0 + v for v in q], "GndMud" if q[0] < 4 else "GndCobble", q != (8, 9, 10, 11))
            m.uv[len(m.f) - 1] = [U(*m.v[v][:2]) for v in m.f[-1]]
    # bedding seen in the joints
    xs = sorted({-h + L * i / round(L / .25) for i in range(round(L / .25) + 1)} | set(gate or ()))
    for x0, x1 in zip(xs, xs[1:]):
        for y0, y1 in zip(*(lambda q: (q, q[1:]))([-2, -1.5, -1, -.6, -CH, 0, CH, .6, 1, 1.5, 2])):
            if gate and y0 >= -CH and y1 <= CH and x1 > gate[0] and x0 < gate[1]:
                continue
            m.face([(x, y, z(x, y) - .024) for x, y in ((x0, y0), (x1, y0), (x1, y1), (x0, y1))], "GndMud", True)
    rows = round(L / .125)
    for i in range(rows):
        x0, x1 = -h + .125 * i, -h + .125 * (i + 1)
        off = 0 if math.floor((x0 + .06) / .125) % 2 else .125
        y = -2 - off
        while y < 2 - 1e-6:
            a, b = max(-2, y), min(2, y + .25)
            y += .25
            spans = [(a, b)] if b <= -CH or a >= CH else ([(a, -CH)] if a < -CH - .02 else []) + ([(CH, b)] if b > CH + .02 else [])
            if mouth and i < 3:
                spans = []
            for a1, b1 in spans:
                if b1 - a1 < .05:
                    continue
                sett(x0, x1, a1, b1, U)
    # channel: four courses of setts laid lengthwise in a dish, with water standing between them
    if not mouth:
        W = lambda x, y: (x / 2, y / 2)
        for j in range(4):
            y0 = -CH + .125 * j
            off = 0 if math.floor((y0 + .06) / .125) % 2 else .125
            x = -h - off
            while x < h - 1e-6:
                a, b = max(-h, x), min(h, x + .25)
                x += .25
                for c, d in ((a, min(b, gate[0])), (max(a, gate[1]), b)):
                    if d - c > .03:
                        sett(c, d, y0, y0 + .125, W, .45)
        for s0, s1 in ((-h, gate[0]), (gate[1], h)):
            n = max(2, round((s1 - s0) / .25))
            for i in range(n):
                xa, xb = s0 + (s1 - s0) * i / n, s0 + (s1 - s0) * (i + 1) / n
                for ya, yb in ((-CH, -.125), (-.125, 0), (0, .125), (.125, CH)):
                    m.face([(xa, ya, z(xa, .1) - .0045), (xb, ya, z(xb, .1) - .0045), (xb, yb, z(xb, .1) - .0045), (xa, yb, z(xa, .1) - .0045)], "GndWater", True)
    else:
        for j in range(4):
            y0 = -CH + .125 * j
            for c, d in ((-h + .375, -h + .625), (-h + .625, -h + .875), (-h + .875, h)):
                sett(c, d, y0, y0 + .125, lambda x, y: (x / 2, y / 2), .45)
    if gate:
        a, b = gate
        t = z(0, .2) - .022
        for q in ((a, b, -.225, -.19), (a, b, .19, .225), (a, a + .035, -.19, .19), (b - .035, b, -.19, .19)):
            m.box(*q, t - .10, t, "GndIron")
        for k in range(9):
            c = a + .035 + (b - a - .07) * (k + .5) / 9
            m.box(c - .011, c + .011, -.19, .19, t - .045, t - .004, "GndIronWorn", "dfb")
        m.box(a + .035, b - .035, -.012, .012, t - .04, t - .009, "GndIronWorn", "dlr")
        m.pit(a + .02, b - .02, -.205, .205, t - .55, t - .08, "GndBrickShaft", "GndWater")
        for sx in (a, b):   # cut ends of the channel stones round the grate
            for ya, yb in ((-CH, 0), (0, CH)):
                p = [(sx, ya, z(sx, ya) - .25), (sx, yb, z(sx, yb) - .25), (sx, yb, z(sx, yb) - .02), (sx, ya, z(sx, ya) - .02)]
                m.face(p if sx < 0 else p[::-1], "GndConcreteDark")
        for sy in (-1, 1):   # stone cheeks beside the grate
            y0, y1 = sorted((sy * .225, sy * CH))
            m.box(a, b, y0, y1, t - .06, z(0, CH) - .012, "GndKerb", "d")
    if mouth:   # flat granite threshold against the pavement
        for k in range(4):
            y0, y1 = -2 + k, -1 + k
            e, g = .007, .010
            x0, x1 = -h, -h + .375
            A = [(x0, y0, -g), (x1, y0, z(x1, y0) - g), (x1, y1, z(x1, y1) - g), (x0, y1, -g)]
            B = [(x0 + e, y0 + e), (x1 - e, y0 + e), (x1 - e, y1 - e), (x0 + e, y1 - e)]
            lift = rnd.uniform(-.001, .002)
            B = [(x, y, z(x, y) * .6 + lift) for x, y in B]
            m.face(B, "GndKerb")
            for i in range(4):
                j = (i + 1) % 4
                m.face([A[i], A[j], B[j], B[i]], "GndKerb")
    return m.done()


# ---------------------------------------------------------------- pavement hatch
HW, HD = .76, .66     # half width and half depth of the clear opening


def hatch():
    """Cellar doors in the pavement: iron frame, brick well and steep steps. z = 0 is the pavement surface."""
    m = G("SM_Sidewalk_Hatch")
    w, d, D = HW, HD, 2.35
    for a, b, c, e in ((-w - .05, w + .05, -d - .05, -d), (-w - .05, w + .05, d, d + .05), (-w - .05, -w, -d, d), (w, w + .05, -d, d)):
        m.box(a, b, c, e, -.10, .012, "GndIron", "d")
    for a, b, c, e in ((-w, w, -d, -d + .03), (-w, w, d - .03, d), (-w, -w + .03, -d + .03, d - .03), (w - .03, w, -d + .03, d - .03)):
        m.box(a, b, c, e, -.05, -.030, "GndIronWorn")   # ledge the doors land on
    for x in (-w - .025, w + .025):
        for y in (-.5, 0, .5):
            m.lathe([(.013, 0), (.012, .004), (.006, .007)], "GndIronWorn", (x, y, .012), 8)
    m.pit(-w, w, -d, d, -D, -.10, "GndBrickShaft", "GndConcreteDark")
    # steps fall towards the building
    n = 10
    for k in range(n):
        z, y = -.28 - k * .2, -d + .02 + k * .088
        m.box(-.55, .55, y, y + .20, z - .035, z, "GndTimber")
        m.box(-.549, .549, y - .006, y + .02, z - .012, z + .004, "GndIronWorn")
    for x in (-.585, .55):
        a, b = (-d + .012, -.12), (-d + 1.02, -D)
        for p in [[(x, a[0], a[1] - .25), (x, b[0] - .0, b[1]), (x, b[0] + .16, b[1]), (x, a[0] + .16 + .02, a[1] - .05), (x, a[0], a[1] - .05)]]:
            q = [(v[0] + .035, *v[1:]) for v in p]
            m.face(p[::-1], "GndTimber"); m.face(q, "GndTimber")
            for i in range(len(p)):
                j = (i + 1) % len(p)
                m.face([p[i], p[j], q[j], q[i]], "GndTimber")
    for x in (-w + .06, ):   # handrail
        m.tube([(x + .02, -d + .25, -.42), (x + .06, -d + .32, -.5), (x + .06, d - .22, -1.52), (x + .02, d - .16, -1.6)], .016, "GndIronWorn", 8)
        for y, z in ((-d + .40, -.595), (d - .3, -1.41)):
            m.tube([(-w, y, z - .04), (x + .06, y, z - .02)], .009, "GndIron", 6)
    # sheeted iron door at the foot, into the cellar
    y = d
    m.box(-.40, .40, y - .045, y, -D, -D + 1.62, "GndIron", "bd")
    m.box(-.35, .35, y - .06, y - .045, -D + .03, -D + 1.57, "GndRust", "b")
    for z in (-D + .25, -D + .8, -D + 1.35):
        m.box(-.35, .35, y - .069, y - .06, z - .03, z + .03, "GndIron", "b")
        for x in (-.29, -.1, .1, .29):
            m.lathe([(.011, 0), (.009, .006), (.004, .008)], "GndIronWorn", (0, 0, 0), 6)
            r = [(vx, vy, vz) for vx, vy, vz in m.v[-(6 * 3 + 12):]]
            m.v[-(6 * 3 + 12):] = [(x + vx, y - .069 - vz, z + vy) for vx, vy, vz in r]
    m.tube([(.27, y - .115, -D + .78), (.27, y - .115, -D + .97)], .010, "GndIronWorn", 8)   # pull handle on two posts
    for z in (-D + .80, -D + .95):
        m.tube([(.27, y - .06, z), (.27, y - .115, z)], .008, "GndIronWorn", 8)
    m.disc(0, -.0, -D + .004, .13, "GndIron", 16)
    return m.done()


def leaf(side):
    """One steel door. Origin on its hinge pin, 1 cm above the pavement; side -1 = left (-X), +1 = right."""
    m = G("SM_Sidewalk_Hatch_Leaf_" + ("L" if side < 0 else "R"))
    s = -side   # direction from the hinge to the free edge
    W, D, t = HW - .006, HD - .006, .008
    X = lambda a, b: tuple(sorted((s * a, s * b)))
    z = .006
    m.box(*X(.004, W), -D, D, z - t, z, "GndTread")
    for a, b, c, e in ((.02, W - .003, -D + .005, -D + .035), (.02, W - .003, D - .035, D - .005), (W - .035, W - .004, -D + .035, D - .035), (.02, .05, -D + .035, D - .035), (W * .5 - .015, W * .5 + .015, -D + .035, D - .035)):
        m.box(*X(a, b), c, e, z - .032, z - t + .0005, "GndIron", "t")   # angle-iron stiffeners below
    if side > 0:   # cover strip closes the gap between the doors
        m.box(*X(W - .03, W + .028), -D, D, z, z + .006, "GndIronWorn")
    # raised lozenge tread
    p, q = .058, .0185
    ni, nj = int((W - .13) / p), int((2 * D - .1) / p)
    for i in range(ni):
        for j in range(nj):
            cx, cy = .07 + (i + .5) * (W - .125) / ni, -D + .05 + (j + .5) * (2 * D - .1) / nj
            if abs(cx - (W - .17)) < .075 and abs(cy) < .10:
                continue
            u = (i + j) % 2
            a, b = (q, .0065) if u else (.0065, q)
            c = [(s * cx + a, cy, z), (s * cx, cy + b, z), (s * cx - a, cy, z), (s * cx, cy - b, z)]
            r = (.5 * a, 0) if u else (0, .5 * b)
            e0, e1 = (s * cx - r[0], cy - r[1], z + .0032), (s * cx + r[0], cy + r[1], z + .0032)
            if u:
                m.face([c[3], c[0], e1, e0], "GndIronWorn"); m.face([c[1], c[2], e0, e1], "GndIronWorn")
                m.face([c[0], c[1], e1], "GndIronWorn"); m.face([c[2], c[3], e0], "GndIronWorn")
            else:
                m.face([c[0], c[1], e1, e0], "GndIronWorn"); m.face([c[2], c[3], e0, e1], "GndIronWorn")
                m.face([c[1], c[2], e1], "GndIronWorn"); m.face([c[3], c[0], e0], "GndIronWorn")
    for y in (-.45, .45):   # strap hinges and knuckles
        m.box(*X(.0, .20), y - .028, y + .028, z, z + .006, "GndIron")
        m.tube([(0, y - .05, z + .004), (0, y + .05, z + .004)], .012, "GndIronWorn", 8)
        for x in (.07, .165):
            m.lathe([(.010, 0), (.008, .004), (.003, .006)], "GndIronWorn", (s * x, y, z + .006), 8)
    # drop ring in a shallow plate
    x = W - .17
    m.box(*X(x - .055, x + .055), -.075, .075, z, z + .004, "GndIron")
    r = .042
    m.tube([(s * x + r * math.cos(2 * math.pi * k / 14), .008 + r * math.sin(2 * math.pi * k / 14), z + .0115) for k in range(15)], .0058, "GndIronWorn", 6)
    m.box(*X(x - .016, x + .016), .040, .064, z + .004, z + .021, "GndIronWorn", "d")
    m.v = [(a, b, c - .010) for a, b, c in m.v]
    return m.done()


# ---------------------------------------------------------------- sewer
def sewer(name="SM_Sewer_6m", shaft=False, seed=5):
    """Brick main along X. z = 0 is the top of the walkways, clear height 2.75 m, tunnel 3.6 m wide."""
    m, rnd = G(name), random.Random(seed)
    L, h, W, R, S, CH, BED, WL = 6.0, 3.0, 1.8, 1.8, .95, .85, -.80, -.34
    T, out = 2.0, .32
    SY, SR = -1.25, .40      # access shaft
    arc = math.pi * R
    # side walls, course by course, with a ragged tide line of slime
    course = T / 24
    rows, cols = 12, 24
    zs = [0] + [min(S, course * (k + .4)) for k in range(rows)]
    zs = sorted(set([round(v, 5) for v in zs if v < S - .02] + [S]))
    for s in (-1, 1):
        for i in range(cols):
            x0, x1 = -h + L * i / cols, -h + L * (i + 1) / cols
            tide = .28 + .13 * math.sin(i * math.pi * 2 / 24 * 3 + s) + rnd.uniform(-.09, .09)
            for a, b in zip(zs, zs[1:]):
                mt = "GndBrickSlime" if b < tide else "GndBrickWet"
                p = [(x0, s * W, a), (x1, s * W, a), (x1, s * W, b), (x0, s * W, b)]
                u = [(x0 / T, a / T), (x1 / T, a / T), (x1 / T, b / T), (x0 / T, b / T)]
                m.quad(p if s > 0 else p[::-1], mt, u if s > 0 else u[::-1])
    # vault, as a flat plan of length x arc and then bent
    n = 28
    bend = lambda x, q, k: (x, -math.cos(q / R) * (R + k), S + math.sin(q / R) * (R + k))
    hole = []
    if shaft:
        hole = [[(SR * math.cos(a), R * math.acos(-(SY + SR * math.sin(a)) / R)) for a in (2 * math.pi * k / 32 for k in range(32))]]
    def uv(mat, cx, cy):
        return lambda x, q: (x / T, (S + q) / T)
    lines = [[(-h, arc * k / n), (h, arc * k / n)] for k in range(1, n)]
    v0 = len(m.v)
    f0 = len(m.f)
    edge = [(-h, arc * k / n) for k in range(n, -1, -1)] + [(h, arc * k / n) for k in range(n + 1)]
    plan(m, edge, [], lambda x, q: 0, "GndBrickWet", lines=lines, pts=[], uv=uv, place=lambda x, q, k: bend(x, q, k), holes=hole, drop=-.02, skirt="GndConcreteDark")
    # plan faces point outwards after bending; turn them to face the tunnel
    for i in range(f0, len(m.f)):
        a, b, c = (V(m.v[k]) for k in m.f[i][:3])
        nrm, mid = (b - a).cross(c - a), (a + b + c) / 3
        inward = V((0, -mid.y, S - mid.z))
        if not hole or m.m[i] == m.mats.index("GndBrickWet"):
            if nrm.dot(inward) < 0:
                m.f[i] = m.f[i][::-1]
                if i in m.uv:
                    m.uv[i] = m.uv[i][::-1]
    # brick ribs every 3 m, on stone springers
    for cx in (-1.5, 1.5):
        for x0, x1, t, mt in ((cx - .22, cx + .22, .10, "GndBrickWet"),):
            prof = [(-W, 0)] + [(-W, S)] + [(-W * math.cos(math.pi * k / n), S + R * math.sin(math.pi * k / n)) for k in range(1, n)] + [(W, S), (W, 0)]
            inn = [(-W + t, 0), (-W + t, S)] + [(-(R - t) * math.cos(math.pi * k / n), S + (R - t) * math.sin(math.pi * k / n)) for k in range(1, n)] + [(W - t, S), (W - t, 0)]
            run = 0
            for k in range(len(inn) - 1):
                a, b, c, d = inn[k], inn[k + 1], prof[k], prof[k + 1]
                l = math.hypot(b[0] - a[0], b[1] - a[1])
                u0, u1 = run / T, (run + l) / T
                run += l
                e = .02
                a2, b2 = [(p[0] + (q[0] - p[0]) * .2, p[1] + (q[1] - p[1]) * .2) for p, q in ((a, c), (b, d))]
                sm = k not in (0, len(inn) - 2)
                def side(pts, v0, v1):   # courses lie flat on the piers and fan out as voussoirs over the arch
                    m.quad(pts, mt, [(v0, u0), (v0, u1), (v1, u1), (v1, u0)], sm)
                side([(x0 + e, *a), (x0 + e, *b), (x1 - e, *b), (x1 - e, *a)], 0, .2)
                side([(x0, *a2), (x0, *b2), (x0 + e, *b), (x0 + e, *a)], -.012, 0)
                side([(x1 - e, *a), (x1 - e, *b), (x1, *b2), (x1, *a2)], .2, .212)
                side([(x0, *c), (x0, *d), (x0, *b2), (x0, *a2)], -.052, -.012)
                side([(x1, *a2), (x1, *b2), (x1, *d), (x1, *c)], .212, .252)
        for s in (-1, 1):   # springer blocks and plinths
            for z0, z1, o in ((0, .26, .16), (S - .11, S + .05, .15)):
                a, b = sorted((s * (W + .02), s * (W - o)))
                m.box(cx - .27, cx + .27, a, b, z0, z1, "GndConcrete", "d" if z0 == 0 else "")
    # walkways: slab with a worn stone edge
    for s in (-1, 1):
        O = lambda p: p if s > 0 else p[::-1]
        for k in range(4):
            x0, x1 = -h + 1.5 * k, -h + 1.5 * (k + 1)
            e = .006
            ln = [(x0, -.010), (x0 + e, 0), (x1 - e, 0), (x1, -.010)]
            for (xa, za), (xb, zb) in zip(ln, ln[1:]):
                pf = [(CH + .30, 0), (CH + .02, 0), (CH - .025, -.008), (CH - .045, -.03), (CH - .045, -.17), (CH, -.19)]
                for (ya, pa), (yb, pb) in zip(pf, pf[1:]):
                    q = lambda x, y, p, d: (x, s * (y + (0 if p > -.02 else -d * .6)), p + (d if p > -.02 else 0))
                    m.face(O([q(xa, yb, pb, za), q(xb, yb, pb, zb), q(xb, ya, pa, zb), q(xa, ya, pa, za)]), "GndKerb")
            y0, y1 = sorted((s * (CH + .30), s * W))
            nx = 3
            for i in range(nx):
                xa, xb = x0 + 1.5 * i / nx, x0 + 1.5 * (i + 1) / nx
                m.face([(xa, y0, 0), (xb, y0, 0), (xb, y1, 0), (xa, y1, 0)], "GndConcreteDark")
        # channel side
        for i in range(12):
            x0, x1 = -h + .5 * i, -h + .5 * (i + 1)
            p = [(x0, s * CH, WL - .06), (x1, s * CH, WL - .06), (x1, s * CH, -.18), (x0, s * CH, -.18)]
            u = [(a / T, c / T) for a, _, c in p]
            m.quad(p if s > 0 else p[::-1], "GndBrickSlime", u if s > 0 else u[::-1])
    # water: slow ripples, still at the joining ends
    nx, ny = 40, 9
    def wz(i, j):
        x, y = -h + L * i / nx, -CH + 2 * CH * j / ny
        e = min(1, (h - abs(x)) / .5)
        return (x, y, WL + .007 * e * (math.sin(5.2 * x + 2.5 * math.cos(3.1 * y)) + .7 * math.sin(9 * y - 4 * x) + .5 * math.sin(13 * x + 7 * y)) / 2)
    i0 = len(m.v)
    m.v += [wz(i, j) for i in range(nx + 1) for j in range(ny + 1)]
    for i in range(nx):
        for j in range(ny):
            a = i0 + i * (ny + 1) + j
            m._f((a, a + ny + 1, a + ny + 2, a + 1), "GndWater", True)
    # cast main on the north wall, conduit on the south wall
    v0, f0 = len(m.v), len(m.f)
    pipe(m, h, -W + .26, 1.42, .115)      # drawn on the south wall, then mirrored to the north
    m.v[v0:] = [(a, -b, c) for a, b, c in m.v[v0:]]
    m.f[f0:] = [f[::-1] for f in m.f[f0:]]
    m.tube([(-h, -W + .035, 1.62), (h, -W + .035, 1.62)], .018, "GndIron", 8)
    for k in range(6):
        x = -h + .5 + k
        if abs(abs(x) - 1.5) > .3:
            m.box(x - .018, x + .018, -W, -W + .062, 1.595, 1.645, "GndRust", "f")
    # end faces and outer shell, so the piece is solid from outside and joins cleanly
    outer = [(-W - out, -1.0), (W + out, -1.0), (W + out, S)] + [((R + out) * math.cos(math.pi * k / 16), S + (R + out) * math.sin(math.pi * k / 16)) for k in range(1, 16)] + [(-W - out, S)]
    loop = [(-CH, WL - .06), (-CH, 0), (-W, 0), (-W, S)] + [(-R * math.cos(math.pi * k / n), S + R * math.sin(math.pi * k / n)) for k in range(1, n)] + [(W, S), (W, 0), (CH, 0), (CH, WL - .06)]
    for s in (-1, 1):
        f1 = len(m.f)
        plan(m, outer, [], lambda a, b: s * h, "GndConcreteDark", place=lambda a, b, k: (k, a, b), smooth=False, holes=[loop], drop=0)
        # drop the zero-depth hole edges that plan() adds, keep flat faces and orient them outwards
        for i in range(len(m.f) - 1, f1 - 1, -1):
            p = [V(m.v[k]) for k in m.f[i]]
            if (p[1] - p[0]).cross(p[2] - p[0]).length < 1e-9 or len(p) == 4:
                del m.f[i], m.m[i], m.s[i]
        for i in range(f1, len(m.f)):
            p = [V(m.v[k]) for k in m.f[i][:3]]
            if (p[1] - p[0]).cross(p[2] - p[0]).x * s < 0:
                m.f[i] = m.f[i][::-1]
    K = 16
    for a, b in zip([outer[-1], *outer[:2]], outer[:3]):
        m.face([(-h, *a), (-h, *b), (h, *b), (h, *a)][::-1], "GndConcreteDark")
    ro = R + out
    vent = [[(SR * 1.35 * math.cos(a), ro * math.acos(-(SY + SR * 1.35 * math.sin(a)) / ro)) for a in (2 * math.pi * k / 32 for k in range(32))]] if shaft else []
    f1 = len(m.f)
    q = math.pi * ro
    plan(m, [(-h, q * k / K) for k in range(K, -1, -1)] + [(h, q * k / K) for k in range(K + 1)], [], lambda x, y: 0, "GndConcreteDark", lines=[[(-h, q * k / K), (h, q * k / K)] for k in range(1, K)],
         place=lambda x, y, k: (x, -math.cos(y / ro) * ro, S + math.sin(y / ro) * ro), smooth=False, holes=vent, drop=0)
    for i in range(len(m.f) - 1, f1 - 1, -1):
        p = [V(m.v[k]) for k in m.f[i][:3]]
        nrm = (p[1] - p[0]).cross(p[2] - p[0])
        if nrm.length < 1e-9 or len(m.f[i]) == 4:
            del m.f[i], m.m[i], m.s[i]
        elif nrm.dot(V((0, p[0].y, p[0].z - S))) < 0:
            m.f[i] = m.f[i][::-1]
    if shaft:
        top = 4.0
        lip = lambda q: S + math.sqrt(R * R - (SY + SR * math.sin(q)) ** 2)
        for k in range(32):
            a, b = 2 * math.pi * k / 32, 2 * math.pi * (k + 1) / 32
            P = lambda q, z: (SR * math.cos(q), SY + SR * math.sin(q), z)
            u = [(3 * (k + 1) / 32 * .7, lip(b) / T), (3 * k / 32 * .7, lip(a) / T), (3 * k / 32 * .7, top / T), (3 * (k + 1) / 32 * .7, top / T)]
            m.quad([P(b, lip(b)), P(a, lip(a)), P(a, top), P(b, top)], "GndBrickShaft", u, True)
            foot = lambda q: S + math.sqrt(R * R - (SY + SR * 1.35 * math.sin(q)) ** 2) + .08   # stays inside the brickwork
            m.face([(P(a, 0)[0] * 1.35, SY + SR * 1.35 * math.sin(a), foot(a)), (P(b, 0)[0] * 1.35, SY + SR * 1.35 * math.sin(b), foot(b)), (P(b, 0)[0] * 1.35, SY + SR * 1.35 * math.sin(b), top), (P(a, 0)[0] * 1.35, SY + SR * 1.35 * math.sin(a), top)], "GndConcreteDark")
            m.face([P(a, top), (SR * 1.35 * math.cos(a), SY + SR * 1.35 * math.sin(a), top), (SR * 1.35 * math.cos(b), SY + SR * 1.35 * math.sin(b), top), P(b, top)], "GndConcreteDark")
        # ladder: stringers from the walkway up into the shaft, fixed on the wall side
        yl = SY - .22
        for x in (-.19, .19):
            m.box(x - .006, x + .006, yl - .025, yl + .025, 0, 3.86, "GndRust", "d")
            for z in (.7, 2.0):
                wall = -W if z < S else -math.sqrt(R * R - (z - S) ** 2)
                m.box(x - .012, x + .012, wall - .01, yl - .02, z - .02, z + .02, "GndIron")
            m.box(x - .012, x + .012, SY - SR + .02 - .02, yl - .02, 3.55, 3.59, "GndIron")
        for k in range(13):
            m.tube([(-.195, yl, .3 + k * .285), (.195, yl, .3 + k * .285)], .0125, "GndIronWorn", 8)
        # iron footbridge across the channel
        for x in (.62, 1.2):
            m.box(x - .012, x + .012, -CH - .1, CH + .1, -.055 + .062, .035, "GndIron")
        for k in range(29):
            y = -CH - .08 + (2 * CH + .16) * k / 28
            m.box(.62, 1.2, y - .012, y + .012, .014, .032, "GndIronWorn")
    else:
        house_drain(m, CH, WL)
    return m.done()


def pipe(m, h, y, z, r):
    n = 20
    R = lambda x, rr: [(x, y + rr * math.cos(2 * math.pi * k / n), z + rr * math.sin(2 * math.pi * k / n)) for k in range(n)]
    m.loft([R(-h, r), R(h, r)], "GndPipe", False)
    for cx in (-2.4, .45):   # bolted flanges
        m.loft([R(cx - .028, r), R(cx - .028, r + .05), R(cx - .002, r + .05), R(cx - .002, r + .044), R(cx + .002, r + .044), R(cx + .002, r + .05), R(cx + .028, r + .05), R(cx + .028, r)], "GndPipe", False, False)
        for k in range(8):
            q = 2 * math.pi * (k + .5) / 8
            a, b = y + (r + .028) * math.cos(q), z + (r + .028) * math.sin(q)
            m.tube([(cx - .042, a, b), (cx + .042, a, b)], .0095, "GndRust", 6)
    for cx in (-1.0, 2.2):   # wall brackets with a strap
        m.box(cx - .03, cx + .03, -1.81, y + .03, z - r - .035, z - r - .001, "GndRust")
        m.box(cx - .027, cx + .027, -1.80, -1.785, z - r - .30, z + r + .05, "GndRust")
        m.bar((cx, -1.79, z - r - .26), (cx, y, z - r - .03), .022, "GndRust")
        A = [(y + (r + .004) * math.cos(q), z + (r + .004) * math.sin(q)) for q in (math.pi * 2 * k / 20 for k in range(21))]
        for (a, b), (c, d) in zip(A, A[1:]):
            m.face([(cx + .022, a, b), (cx + .022, c, d), (cx - .022, c, d), (cx - .022, a, b)], "GndIron", True)


def house_drain(m, CH, WL):
    """Stoneware pipe end above the water, dribbling."""
    x, z, n = .55, -.255, 20
    # stands proud of the channel side, below the walkway edge
    P = lambda rr, y: [(x + rr * math.cos(2 * math.pi * k / n), y, z + .72 * rr * math.sin(2 * math.pi * k / n)) for k in range(n)]
    for s in (1,):
        for (r0, y0), (r1, y1), mt in (((.095, CH + .02), (.095, CH - .10), "GndRust"), ((.095, CH - .10), (.075, CH - .10), "GndRust"), ((.075, CH - .10), (.075, CH - .002), "GndIron")):
            A, B = P(r0, y0), P(r1, y1)
            for k in range(n):
                j = (k + 1) % n
                m.face([A[k], A[j], B[j], B[k]], mt, True)
        m.face(P(.076, CH - .003), "GndVoid")


# ---------------------------------------------------------------- roof
def roof():
    """Flat roof square: tar and gravel with lapped felt seams and one hand-mopped repair. Edges are level at z = 0."""
    m, rnd = G("SM_Roof_Tile_4m"), random.Random(9)
    def z(x, y):
        e = ss(0, .6, 2 - max(abs(x), abs(y)))
        v = .014 * e * wave(x * 1.4, y * 1.4, 5)
        return v + (.007 * ss(0, .3, 2 - abs(x)) if abs(y - .7) < .061 or abs(y + 1.25) < .061 else 0) + (.006 if inside(patch2, x, y) else 0)
    q = random.Random(4)
    blob = [(-.75 + (.62 + q.uniform(-.09, .09)) * math.cos(a), -.35 + (.38 + q.uniform(-.06, .06)) * math.sin(a)) for a in (2 * math.pi * k / 26 for k in range(26))]
    patch, patch2 = turned(-.75, -.34, .74, .46, 4), turned(-.75, -.34, .72, .44, 4)
    areas = []
    for y in (.7, -1.25):   # felt laps show as bare tarred bands with wandering edges
        k = [(-2 + .2 * i) for i in range(21)]
        edge = lambda s, w: [(x, y + s * (w + (q.uniform(-.018, .018) if 0 < i < 20 else 0))) for i, x in enumerate(k)]
        areas += [(edge(-1, .11) + edge(1, .10)[::-1], "GndTar"), (rect(-2, 2, y - .06, y + .06), "GndFelt")]
    areas += [(blob, "GndTar"), (patch, "GndTar"), (patch2, "GndFelt")]
    side = [-1.6 + .4 * i for i in range(9)]
    outer = [(-2, -2), *[(x, -2) for x in side], (2, -2), *[(2, y) for y in side], (2, 2), *[(x, 2) for x in side[::-1]], (-2, 2), *[(-2, y) for y in side[::-1]]]
    grid = [(-1.75 + .25 * i, -1.75 + .25 * j) for i in range(15) for j in range(15)]
    plan(m, outer, areas, z, "GndRoof", pts=grid, border=lambda x, y: "GndConcreteDark" if max(abs(x), abs(y)) > 1.999 else None)
    c, s = math.cos(math.radians(4)), math.sin(math.radians(4))
    for i in range(8):   # clout nails round the patch
        for a, b in ((-.32 + .64 * i / 7, -.19), (-.32 + .64 * i / 7, .19)):
            x, y = -.75 + a * c - b * s, -.34 + a * s + b * c
            m.lathe([(.008, 0), (.006, .003), (.001, .0035)], "GndIronWorn", (x, y, z(x, y) - .0005), 6)
    return m.done()


def manhole_cover():
    m = G("SM_Manhole_Cover")
    cover(m)
    return m.done()


def assets():
    return [street("SM_Street_12m"), street("SM_Street_12m_Access", access=True, seed=2), street("SM_Street_Crossing", crossing=True, seed=4), intersection(),
            alley(), alley("SM_Alley_Mouth_1m", 1.0, True, 4), hatch(), leaf(-1), leaf(1), manhole_cover(), sewer(), sewer("SM_Sewer_Shaft_6m", True, 6), roof()]
