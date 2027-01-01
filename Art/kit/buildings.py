"""The five street buildings, with dressed shop windows, lived-in upper floors and roofs worth breaking into.

Fronts face -Y with the origin at the centre of the front wall line. Moving roof parts (skylight leaf, hatch lid) are
separate assets whose origin is the hinge; ROOF_ENTRIES lists where they sit on each building."""
import math
import random
from mathutils import Matrix, Vector
from mathutils.geometry import tessellate_polygon
import nr_mesh
from nr_mesh import MATS
from nr_kit import GLYPH

MATS.update({
    # masonry and roofs
    "BldTar": ("Asphalt", (.55, .55, .6), 1, 0, 0), "BldLime": ("Stone", (.95, .86, .70), 1, 0, 0), "BldLimeDark": ("Stone", (.42, .39, .36), 1, 0, 0),
    "BldBrownstone": ("Stone", (.66, .46, .36), 1, 0, 0), "BldBrickSoot": ("Brick", (.5, .47, .5), 1, 0, 0), "BldBrickNew": ("Brick", (.95, .62, .5), 1, 0, 0),
    "BldRender": ("Plaster", (.27, .27, .33), 1, 0, 0), "BldClay": (None, (.17, .065, .035), .75, 0, 0), "BldCopper": (None, (.045, .10, .08), .6, .3, 0),
    "BldGalv": (None, (.11, .12, .13), .5, .7, 0), "BldGhost": (None, (.17, .155, .13), .95, 0, 0),
    # joinery, paint, shop surfaces
    "BldCast": (None, (.012, .035, .028), .38, .1, 0), "BldSash": (None, (.022, .026, .028), .5, 0, 0), "BldCoat": (None, (.105, .066, .034), .95, 0, 0), "BldCoatTrim": (None, (.045, .028, .016), .9, 0, 0), "BldSashCream": (None, (.20, .175, .125), .55, 0, 0),
    "BldOak": ("Planks", (.62, .55, .5), 1, 0, 0), "BldWalnut": (None, (.075, .026, .012), .3, 0, 0), "BldVitro": (None, (.007, .008, .011), .14, .1, 0),
    "BldVitroRed": (None, (.10, .006, .008), .09, .1, 0), "BldTile": (None, (.33, .31, .25), .25, 0, 0), "BldTileDark": (None, (.02, .022, .026), .25, 0, 0),
    "BldGold": (None, (.55, .33, .09), .42, .35, 0), "BldFelt": (None, (.012, .045, .026), .95, 0, 0), "BldVelvet": (None, (.12, .005, .009), .8, 0, 0),
    "BldRoom": (None, (.30, .19, .10), .9, 0, 0), "BldBake": (None, (.03, .012, .008), .18, 0, 0), "BldHide": (None, (.16, .062, .022), .45, 0, 0), "BldChina": (None, (.5, .48, .42), .2, 0, 0),
    "BldSunburst": (None, (.24, .065, .012), .14, 0, 0), "BldSpruce": (None, (.38, .20, .07), .2, 0, 0), "BldRedSeat": (None, (.20, .010, .010), .3, 0, 0),
    "BldLeaf": (None, (.012, .045, .016), .5, 0, 0), "BldAwning": (None, (.27, .235, .165), .9, 0, 0), "BldLinen": (None, (.25, .25, .24), .95, 0, 0), "BldDenim": (None, (.03, .045, .08), .95, 0, 0),
    "BldCurtain": (None, (.075, .062, .05), .95, 0, 0),
    "BldPlasterWarm": ("Plaster", (.95, .74, .48), 1, 0, 0), "BldBronze": (None, (.055, .045, .030), .5, .5, 0), "BldSashWorn": (None, (.055, .07, .062), .8, 0, 0), "BldDoorWorn": (None, (.022, .045, .042), .55, 0, 0),
    "BldRust": ("Metal", (1.1, .6, .42), 1, .3, 0), "BldTin": ("Metal", (1.9, 2.2, 2.1), 1, .2, 0), "BldInk": (None, (.014, .018, .035), .5, 0, 0), "BldCreamInk": (None, (.46, .40, .28), .6, 0, 0), "BldDoorBrass": (None, (.42, .24, .07), .40, .4, 0),
    # things that glow: fixtures bright, lit cloth and walls only just
    "BldBulb": (None, (1, .62, .30), .3, 0, 60), "BldTube": (None, (1, .66, .34), .3, 0, 30), "BldGlobe": (None, (1, .70, .42), .3, 0, 7), "BldFoot": (None, (1, .60, .28), .3, 0, 9), "BldShadeGlow": (None, (1, .55, .22), .5, 0, 3.2), "BldBlindLit": (None, (.80, .42, .15), .8, 0, .56),
    "BldDrapeLit": (None, (.62, .26, .085), .9, 0, .32), "BldWallLit": (None, (.80, .42, .16), .9, 0, .5), "BldWallCool": (None, (.34, .48, .50), .9, 0, .5),
    "BldDayPane": (None, (.66, .74, .82), .3, 0, 1.0), "BldShadow": (None, (.10, .035, .012), .9, 0, .12), "BldPrism": (None, (.60, .33, .12), .22, 0, .42), "BldPrismDim": (None, (.54, .29, .10), .22, 0, .38), "BldBlock": (None, (.75, .33, .11), .12, 0, .55),
    "BldDial": (None, (.85, .30, .05), .3, 0, .9), "BldSky": (None, (.62, .40, .20), .15, 0, .35), "BldNeonDim": (None, (.9, .03, .03), .3, 0, 7), "BldBoard": (None, (1, .78, .50), .4, 0, 1.6),
})

# Extra single-stroke letters, so signs are not limited to the base alphabet.
G = dict(GLYPH)
G.update({
    "B": [[(0, 0), (0, 1), (.7, 1), (.95, .86), (.95, .66), (.7, .53), (0, .53)], [(.7, .53), (1, .38), (1, .16), (.7, 0), (0, 0)]],
    "D": [[(0, 0), (0, 1), (.6, 1), (1, .7), (1, .3), (.6, 0), (0, 0)]], "F": [[(1, 1), (0, 1), (0, 0)], [(0, .52), (.75, .52)]],
    "G": [[(1, .85), (.75, 1), (.3, 1), (0, .75), (0, .25), (.3, 0), (.75, 0), (1, .2), (1, .48), (.6, .48)]], "I": [[(.5, 0), (.5, 1)]],
    "K": [[(0, 0), (0, 1)], [(1, 1), (.06, .45)], [(.3, .6), (1, 0)]], "M": [[(0, 0), (0, 1), (.5, .35), (1, 1), (1, 0)]], "X": [[(0, 0), (1, 1)], [(0, 1), (1, 0)]],
    "Y": [[(0, 1), (.5, .5), (1, 1)], [(.5, .5), (.5, 0)]], "J": [[(1, 1), (1, .25), (.7, 0), (.3, 0), (0, .25)]], "&": [[(1, 0), (.2, .7), (.25, .95), (.55, .95), (.6, .7), (0, .3), (.15, 0), (.6, 0), (1, .45)]],
    "5": [[(.95, 1), (.1, 1), (.05, .58), (.7, .6), (1, .4), (.95, .12), (.65, 0), (0, .06)]], "1": [[(.2, .8), (.55, 1), (.55, 0)]], "0": GLYPH["O"], ".": [[(.4, 0), (.6, 0)]], "-": [[(.2, .5), (.8, .5)]],
    "'": [[(.5, 1), (.42, .72)]], "2": [[(0, .85), (.3, 1), (.75, 1), (1, .8), (.95, .55), (0, 0), (1, 0)]], "4": [[(.75, 0), (.75, 1), (0, .3), (1, .3)]], "6": [[(.9, .95), (.5, 1), (.1, .7), (0, .3), (.25, 0), (.75, 0), (1, .25), (.8, .52), (.3, .52), (.04, .35)]],
    "7": [[(0, 1), (1, 1), (.35, 0)]], "8": [[(.5, .54), (.1, .72), (.2, .97), (.8, .97), (.9, .72), (.5, .54), (0, .28), (.2, 0), (.8, 0), (1, .28), (.5, .54)]], "9": [[(.1, .05), (.5, 0), (.9, .3), (1, .7), (.75, 1), (.25, 1), (0, .75), (.2, .48), (.7, .48), (.96, .65)]],
    "3": [[(0, .9), (.4, 1), (.9, .85), (.85, .6), (.4, .53)], [(.4, .53), (1, .4), (.95, .12), (.5, 0), (0, .1)]],
})
PI = math.pi


# ---------------------------------------------------------------- small modelling helpers
class Mesh(nr_mesh.Mesh):
    """Same toolkit, with tubes and bars skinned so that their normals point outwards."""

    def tube(self, pts, r, mat, n=8):
        pts, rings = [Vector(p) for p in pts], []
        for i, p in enumerate(pts):
            a = (p - pts[i - 1]).normalized() if i else None
            b = (pts[i + 1] - p).normalized() if i < len(pts) - 1 else None
            t = (a or b) + (b or a)
            t = t.normalized() if t.length > 1e-4 else (a or b)
            up = Vector((0, 0, 1)) if abs(t.z) < .9 else Vector((0, 1, 0))
            s = t.cross(up).normalized(); u = s.cross(t); k = r / max(.6, t.dot(b or a))
            rings.append([p + (s * math.cos(2 * PI * j / n) - u * math.sin(2 * PI * j / n)) * k for j in range(n)])
        self.loft(rings, mat)


def T(x=0, y=0, z=0, rz=0, rx=0, ry=0, s=1.0):
    return Matrix.Translation((x, y, z)) @ Matrix.Rotation(math.radians(rz), 4, "Z") @ Matrix.Rotation(math.radians(rx), 4, "X") @ Matrix.Rotation(math.radians(ry), 4, "Y") @ Matrix.Scale(s, 4)


def put(m, s, M):
    """Merge sub-mesh s into m through a rigid transform."""
    i = len(m.v)
    m.v += [tuple(M @ Vector(p)) for p in s.v]
    for f, k, sm in zip(s.f, s.m, s.s):
        m._f([i + a for a in f], s.mats[k], sm)


def poly(m, pts, y, mat):
    """Flat polygon in the XZ plane, always facing -Y."""
    pts = [p for k, p in enumerate(pts) if math.dist(p, pts[k - 1]) > 1e-5]
    i = len(m.v)
    m.v += [(x, y, z) for x, z in pts]
    for t in tessellate_polygon([[Vector((x, z, 0)) for x, z in pts]]):
        (ax, az), (bx, bz), (cx, cz) = (pts[k] for k in t)
        c = (bx - ax) * (cz - az) - (bz - az) * (cx - ax)
        if abs(c) > 1e-9:
            m._f([i + k for k in (t if c > 0 else t[::-1])], mat, False)


def slab(m, pts, y0, y1, mat, side=None, back=False, smooth=False):
    """Extruded polygon: front at y0, back at y1."""
    if sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(pts, pts[1:] + pts[:1])) < 0:
        pts = pts[::-1]
    poly(m, pts, y0, mat)
    i, n = len(m.v), len(pts)
    m.v += [(x, y0, z) for x, z in pts] + [(x, y1, z) for x, z in pts]
    for k in range(n):
        q = (k + 1) % n
        m._f((i + k, i + k + n, i + q + n, i + q), side or mat, smooth)
    if back:
        s = Mesh("b"); poly(s, [(-x, z) for x, z in pts], 0, mat); put(m, s, T(0, y1, 0, 180))


def turn(m, prof, mat, at=(0, 0, 0), n=12, M=None, top=True):
    """Lathe with crisp edges where the profile turns sharply. Radius 0 closes to a point; open ends are capped (top=False leaves a rim open)."""
    s = Mesh("t") if M else m
    P = [Vector(p) for p in prof]
    runs, cur = [], [P[0]]
    for k in range(1, len(P)):
        cur.append(P[k])
        if k < len(P) - 1 and (P[k] - P[k - 1]).angle(P[k + 1] - P[k], 0) > .6:
            runs.append(cur); cur = [P[k]]
    runs.append(cur)
    ring = lambda r, z: [(at[0] + r * math.cos(2 * PI * k / n), at[1] + r * math.sin(2 * PI * k / n), at[2] + z) for k in range(n)]
    for run in runs:
        idx = []
        for r, z in run:
            i = len(s.v)
            s.v += [(at[0], at[1], at[2] + z)] if r < 1e-4 else ring(r, z)
            idx.append([i] * n if r < 1e-4 else list(range(i, i + n)))
        for a, b in zip(idx, idx[1:]):
            for k in range(n):
                q = (k + 1) % n
                f = [a[k], a[q], b[q], b[k]]
                f = [v for j, v in enumerate(f) if v != f[j - 1]]
                if len(f) > 2:
                    s._f(f, mat, True)
    for (r, z), up in ((P[0], False), (P[-1], True)):
        if r > 1e-4 and (top or not up):
            s.face(ring(r, z) if up else ring(r, z)[::-1], mat)
    if M:
        put(m, s, M)


def ball(m, r, at, mat, n=12, k=7):
    turn(m, [(r * math.sin(PI * i / k), -r * math.cos(PI * i / k)) for i in range(k + 1)], mat, at, n)


def mould(m, prof, x0, x1, mat, ends="lr", open_back=True):
    """Moulding along X. prof is (y, z): front bottom, up the front, to the back top. Closed at the back unless against a wall."""
    n = len(prof)
    for k in range(n - 1 if open_back else n):
        (ya, za), (yb, zb) = prof[k], prof[(k + 1) % n]
        m.face([(x0, ya, za), (x1, ya, za), (x1, yb, zb), (x0, yb, zb)], mat)
    for side, x in (("l", x0), ("r", x1)):
        if side in ends:
            s = Mesh("e"); poly(s, [((-y if side == "l" else y), z) for y, z in prof], 0, mat)
            put(m, s, T(x, 0, 0, -90 if side == "l" else 90))


def rbox(m, x0, x1, y0, y1, z0, z1, r, mat, feet=False):
    """Box with chamfered uprights and top edge, for anything seen close up."""
    def R(d, z):
        a, b, c, e = x0 + d, x1 - d, y0 + d, y1 - d
        return [(a + r, c, z), (b - r, c, z), (b, c + r, z), (b, e - r, z), (b - r, e, z), (a + r, e, z), (a, e - r, z), (a, c + r, z)]
    m.loft([R(0, z0), R(0, z1 - r), R(r, z1)], mat, True, False)


def frame(m, x0, x1, z0, z1, w, y0, y1, mat, skip="b"):
    m.box(x0, x0 + w, y0, y1, z0, z1, mat, skip); m.box(x1 - w, x1, y0, y1, z0, z1, mat, skip)
    m.box(x0 + w, x1 - w, y0, y1, z0, z0 + w, mat, skip + "lr"); m.box(x0 + w, x1 - w, y0, y1, z1 - w, z1, mat, skip + "lr")


def wall(m, x0, x1, z0, z1, holes, mat, y=0.0, cell=9e9):
    """Wall facing -Y cut on one shared grid, so there are no cracks. holes: (x0, x1, z0, z1)."""
    xs = sorted({round(v, 4) for h in holes for v in h[:2] if x0 < v < x1} | {x0, x1}); zs = sorted({round(v, 4) for h in holes for v in h[2:4] if z0 < v < z1} | {z0, z1})
    for a, b in zip(xs, xs[1:]):
        for c, d in zip(zs, zs[1:]):
            x, z = (a + b) / 2, (c + d) / 2
            if not any(h[0] < x < h[1] and h[2] < z < h[3] for h in holes):
                m.face([(a, y, c), (b, y, c), (b, y, d), (a, y, d)], mat)


def reveal(m, x0, x1, z0, z1, d, mat, y=0.0, floor=True):
    """The four inside faces of an opening."""
    e = y + d
    m.face([(x0, y, z0), (x0, e, z0), (x0, e, z1), (x0, y, z1)], mat); m.face([(x1, e, z0), (x1, y, z0), (x1, y, z1), (x1, e, z1)], mat)
    m.face([(x0, y, z1), (x0, e, z1), (x1, e, z1), (x1, y, z1)], mat)
    if floor:
        m.face([(x0, y, z0), (x1, y, z0), (x1, e, z0), (x0, e, z0)], mat)


def inbox(m, x0, x1, y0, y1, z0, z1, side, back=None, floor=None, ceil=None):
    """A room seen from its open front."""
    reveal(m, x0, x1, z0, z1, y1 - y0, side, y0, False)
    m.f = m.f[:-1]; m.m = m.m[:-1]; m.s = m.s[:-1]
    m.face([(x0, y0, z1), (x0, y1, z1), (x1, y1, z1), (x1, y0, z1)], ceil or side)
    m.face([(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0)], floor or side)
    m.face([(x0, y1, z0), (x1, y1, z0), (x1, y1, z1), (x0, y1, z1)], back or side)


def letters(m, text, x, y, z, h, mat, w=None, gap=.32, t=None, dep=0.0, tube=0, center=True, space=.7, post=None):
    """Sign lettering: flat paint (dep 0), raised letters (dep > 0) or neon tube (tube = radius). Returns the width."""
    w, y_ = w or h * .6, y
    t = t or h * .15
    adv = [w * (1 + gap) if c != " " else w * space for c in text]
    total = sum(adv) - w * gap
    ox = x - total / 2 if center else x
    for c, a in zip(text, adv):
        for nth, line in enumerate(G.get(c, [])):  # crossing strokes sit a hair apart, so they never share a plane
            y = y_ - .0015 * nth * (not tube); P = [Vector((ox + p * w, z + q * h)) for p, q in line]
            if tube:
                m.tube([(p.x, y, p.y) for p in P], tube, mat, 6)
                for p in (P[0], P[len(P) // 2]) if post is not None else ():  # glass stand-offs back to the board
                    m.box(p.x - .008, p.x + .008, y, post, p.y - .008, p.y + .008, "BldGalv", "b")
                continue
            n = len(P); loop = (P[0] - P[-1]).length < 1e-6
            L, R = [], []
            for i, p in enumerate(P):
                d0 = (p - P[i - 1]).normalized() if i else ((P[0] - P[-2]).normalized() if loop else None)
                d1 = (P[i + 1] - p).normalized() if i < n - 1 else ((P[1] - P[0]).normalized() if loop else None)
                d0, d1 = d0 or d1, d1 or d0
                nn = Vector((-(d0.y + d1.y), d0.x + d1.x)); nn = nn.normalized() if nn.length > .2 else Vector((-d1.y, d1.x))
                k = min(1.7, 1 / max(.3, nn.dot(Vector((-d1.y, d1.x))))) * t / 2
                L.append(p + nn * k); R.append(p - nn * k)
            for i in range(n - 1):
                q = [R[i], R[i + 1], L[i + 1], L[i]]
                m.face([(p.x, y, p.y) for p in q], mat)
                if dep:
                    for a_, b_ in ((R[i], R[i + 1]), (L[i + 1], L[i])):
                        m.face([(a_.x, y, a_.y), (a_.x, y + dep, a_.y), (b_.x, y + dep, b_.y), (b_.x, y, b_.y)], mat)
            if dep and not loop:
                for a_, b_ in ((L[0], R[0]), (R[-1], L[-1])):
                    m.face([(a_.x, y, a_.y), (a_.x, y + dep, a_.y), (b_.x, y + dep, b_.y), (b_.x, y, b_.y)], mat)
        ox += a
    return total


def drape(m, xo, xi, z0, z1, y, mat, folds=4, amp=.03, tie=None, rows=1, per=4):
    """Hanging cloth from its fixed edge xo to its free edge xi; tie gathers it at that height fraction."""
    n = folds * per
    zs = [z1, z0] if not tie else [z1, z1 + (z0 - z1) * (1 - tie) * .5, z1 + (z0 - z1) * (1 - tie) * .85, z1 + (z0 - z1) * (1 - tie), z1 + (z0 - z1) * (1 - tie * .6), z0]
    g = [1, 1] if not tie else [1, .84, .5, .32, .42, .5]
    i = len(m.v)
    for z, k in zip(zs, g):
        for c in range(n + 1):
            u = c / n
            m.v.append((xo + (xi - xo) * u * k, y + amp * math.sin(2 * PI * folds * u + .6) * (.6 + .4 * k), z))
    for r in range(len(zs) - 1):
        for c in range(n):
            a = i + r * (n + 1) + c
            f = (a + n + 1, a + n + 2, a + 1, a)
            m._f(f if xi > xo else f[::-1], mat, True)
    if tie:
        z = zs[3]; x = sorted((xo, xo + (xi - xo) * .36))
        m.box(x[0], x[1], y - amp - .012, y + amp, z - .03, z + .03, "BldGold" if mat == "BldVelvet" else mat, "b")


# ---------------------------------------------------------------- people behind the blinds (flat shapes, 1 unit = 1 m, feet of the shape at z 0)
def _mirror(p):
    return p + [(-x, z) for x, z in p[::-1]]


SIL = {
    "hat": _mirror([(.23, 0), (.25, .32), (.255, .5), (.22, .58), (.085, .64), (.07, .70), (.085, .78), (.09, .845), (.19, .85), (.195, .87), (.105, .90), (.095, 1.0), (.045, 1.03)]),
    "woman": _mirror([(.17, 0), (.125, .22), (.17, .42), (.175, .5), (.14, .56), (.055, .60), (.05, .645), (.115, .665), (.13, .74), (.115, .86), (.07, .92)]),
    # man in profile, hat brim forward, lighting a cigarette
    "smoke": [(-.18, 0), (-.2, .35), (-.17, .54), (-.06, .62), (-.08, .72), (-.09, .83), (-.17, .845), (-.165, .865), (-.09, .885), (-.07, 1.0), (.03, 1.015), (.075, .97), (.085, .87), (.19, .835), (.185, .815), (.085, .83),
              (.09, .775), (.115, .74), (.09, .725), (.095, .70), (.19, .712), (.19, .70), (.13, .685), (.22, .60), (.27, .42), (.235, .39), (.14, .50), (.17, .3), (.16, 0)],
}


def lampstand(m, x, y, z, s=1.0):
    turn(m, [(.07 * s, 0), (.075 * s, .02 * s), (.02 * s, .05 * s), (.05 * s, .14 * s), (.02 * s, .24 * s), (.012 * s, .3 * s)], "Brass", (x, y, z), 8)
    turn(m, [(.15 * s, .27 * s), (.085 * s, .46 * s)], "BldShadeGlow", (x, y, z), 12)


def pendant(m, x, y, top, z, r=.17, shade="BldCast", lens=False):
    """Hanging lamp: a dark cone with a bright bulb showing under it."""
    m.tube([(x, y, top), (x, y, z + .2)], .008, "Iron", 5)
    turn(m, [(r, 0), (r + .01, .012), (r * .72, .10), (.045, .16), (.035, .22), (0, .225)], shade, (x, y, z), 14)
    if lens: turn(m, [(0, -.012), (r * .5, -.002), (r * .93, .02)], "BldTube", (x, y, z), 14)
    else: ball(m, .05, (x, y, z + .02), "BldBulb", 8, 5)


# ---------------------------------------------------------------- windows
def window(w, h, st, rnd, d=.26, sash="hung", lights=(1, 1), paint="BldSash", rev="Brick", lit_wall="BldWallLit"):
    """One upper window in its own opening, sill centre at the origin. st is one letter:
    D dark  C dark, curtains  A dark, shade half down  R lit shade  V lit venetian  L lamp-lit room  K cool room
    S shadow of a person on the blind  P person standing in the room  O open with a curtain in the draught  B boarded"""
    m, l, r = Mesh("w"), -w / 2, w / 2
    reveal(m, l, r, 0, h, d, rev)
    t, yi = .05, d + .03
    frame(m, l, r, 0, h, t, d - .12, d + .03, paint)
    lift = h * .26 if st == "O" else 0
    if sash == "hung":
        mid = h * .5
        parts = [(mid - .025, h - t, d - .10), (t + lift, mid + .025 + lift, d - .055)]
    else:
        parts = [(t, h - t, d - .08)]
    for z0, z1, y in parts:
        frame(m, l + t, r - t, z0, z1, .042 if sash == "hung" else .03, y, y + .04, paint)
        nx, nz = lights
        for i in range(1, nx):
            x = l + t + (w - 2 * t) * i / nx; m.box(x - .011, x + .011, y + .008, y + .034, z0 + .03, z1 - .03, paint, "btd")
        for i in range(1, nz):
            z = z0 + (z1 - z0) * i / nz; m.box(l + t + .03, r - t - .03, y + .01, y + .032, z - .011, z + .011, paint, "blr")
        if st in "DB":
            m.face([(l + t, y + .025, z0), (r - t, y + .025, z0), (r - t, y + .025, z1), (l + t, y + .025, z1)], "GlassDark")
    a, b = l - .02, r + .02
    back = lambda y: m.face([(a, y, 0), (b, y, 0), (b, y, h), (a, y, h)], "GlassDark")
    if st == "C":
        back(yi + .11); s = rnd.uniform(.26, .5) * w
        drape(m, l, l + s, 0, h, yi + .04, "BldCurtain", 4, .025, rnd.choice([None, .45])); drape(m, r, r - s, 0, h, yi + .04, "BldCurtain", 4, .025, rnd.choice([None, .45]))
    elif st == "A":
        back(yi + .08); z = h * rnd.uniform(.3, .75)
        m.face([(l, yi + .03, z), (r, yi + .03, z), (r, yi + .03, h), (l, yi + .03, h)], "Paper"); m.box(l + .03, r - .03, yi + .015, yi + .03, z - .02, z + .015, "BldOak", "b")
    elif st == "O":
        inbox(m, a - .1, b + .1, yi, yi + .6, -.05, h + .05, "ClothDark")
        i, n = len(m.v), 10
        for q in range(6):  # the draught lifts the hem out over the sill
            v = q / 5
            for c in range(n + 1):
                u = c / n
                m.v.append((l + .06 + w * .62 * u + .05 * v, d - .02 - .34 * v ** 2.2 + .03 * math.sin(u * 13 + v * 2), .06 + h * .27 * (1 - v) + .05 * math.sin(v * 3 + u * 2)))
        for q in range(5):
            for c in range(n):
                k = i + q * (n + 1) + c; f = (k + n + 1, k + n + 2, k + 1, k)
                m._f(f, "BldLinen", True); m._f(f[::-1], "BldLinen", True)
    elif st == "B":
        for k in range(5):
            z = h * (.1 + .19 * k); s = Mesh("p"); s.box(-w / 2 - .008, w / 2 + .008, 0, .025, -.085, .085, "BldOak"); put(m, s, T(0, d - .15 - .004 * k, z, ry=rnd.uniform(-5, 5)))
    elif st in "RS":
        z = 0 if st == "S" else h * rnd.uniform(.05, .45)
        inbox(m, a, b, yi, yi + .5, 0, h, lit_wall)
        m.face([(l, yi + .05, z), (r, yi + .05, z), (r, yi + .05, h), (l, yi + .05, h)], "BldBlindLit"); m.box(l + .03, r - .03, yi + .03, yi + .05, z, z + .035, "BldOak", "b")
        if st == "S":
            k = rnd.choice(["hat", "woman", "smoke"]); f = rnd.choice([-1, 1]); s = min(1.35, h * .8)
            poly(m, [(f * x * s + w * .08 * f, max(.001, z_ * s + .0)) for x, z_ in SIL[k]], yi + .044, "BldShadow")
        else:  # shadow of a lamp or a pot plant on the blind
            x, f, y = rnd.uniform(-.2, .2) * w, rnd.choice([-1, 1]), yi + .044
            if rnd.random() < .5: poly(m, [(x - .05, z), (x + .05, z), (x + .02, z + .10), (x + .02, z + .26), (x + .17, z + .26), (x + .09, z + .46), (x - .09, z + .46), (x - .17, z + .26), (x - .02, z + .26), (x - .02, z + .10)], y, "BldShadow")
            else:
                poly(m, [(x - .09, z), (x + .09, z), (x + .12, z + .18), (x - .12, z + .18)], y, "BldShadow")
                for k in range(7): a = -1.1 + .36 * k; q = rnd.uniform(.28, .46); dx, dz = math.sin(a), math.cos(a); poly(m, [(x, z + .17), (x + dx * q * .5 + dz * .035, z + .17 + dz * q * .6 - dx * .035), (x + dx * q, z + .17 + dz * q - abs(dx) * .10), (x + dx * q * .5 - dz * .035, z + .17 + dz * q * .6 + dx * .035)], y - .001 * (k + 1), "BldShadow")
            m.tube([(0, yi + .03, z), (0, yi + .03, z - .09)], .006, "BldOak", 4)
    elif st == "V":
        inbox(m, a - .15, b + .15, yi, yi + .7, 0, h, lit_wall); z0 = h * rnd.choice([.02, .02, .3])
        n = int((h - z0) / .07)
        for k in range(n):
            z = z0 + .03 + k * .07
            m.face([(l + .02, yi + .025, z), (r - .02, yi + .025, z), (r - .02, yi + .065, z + .028), (l + .02, yi + .065, z + .028)], "BldSashCream")
            m.face([(l + .02, yi + .065, z + .025), (r - .02, yi + .065, z + .025), (r - .02, yi + .025, z - .003), (l + .02, yi + .025, z - .003)], "BldSashCream")
        for x in (l + w * .2, r - w * .2):
            m.box(x - .012, x + .012, yi + .018, yi + .022, z0, h, "BldSashCream", "btd")
        m.box(l, r, yi + .01, yi + .08, h - .06, h, "BldSashCream", "b"); m.box(l + .02, r - .02, yi + .02, yi + .07, z0, z0 + .025, "BldSashCream", "b")
        x = rnd.uniform(-.2, .2) * w; lampstand(m, x, yi + .45, h * .12, 1.3); m.box(x - .3, x + .3, yi + .25, yi + .7, 0, h * .12, "BldWalnut", "d")
    elif st in "LKP":
        cool = st == "K"
        inbox(m, a - .35, b + .35, yi, yi + 1.0, -.25, h + .2, "BldRoom", "BldWallCool" if cool else lit_wall, "BldOak", "BldRoom")
        yb = yi + 1.0
        m.box(a - .35, b + .35, yb - .02, yb, h * .84, h * .84 + .05, "BldRoom", "b")
        if cool:
            m.tube([(0, yi + .5, h + .2), (0, yi + .5, h * .86)], .008, "Iron", 4); ball(m, .05, (0, yi + .5, h * .84), "BldBulb", 8, 5)
            frame(m, -.25, .2, h * .38, h * .72, .03, yb - .03, yb, "BldTile")
        else:
            x = rnd.choice([-1, 1]) * w * .22
            m.box(x - .22, x + .22, yb - .4, yb - .05, -.25, h * .2, "BldWalnut"); lampstand(m, x, yb - .22, h * .2, 1.25)
            frame(m, -x - .2, -x + .2, h * .42, h * .72, .035, yb - .03, yb, "BldWalnut"); m.box(-x - .165, -x + .165, yb - .012, yb, h * .42 + .035, h * .72 - .035, "BldRoom", "b")
        if st == "P":
            k = rnd.choice(["hat", "woman", "smoke"]); f = rnd.choice([-1, 1])
            s = Mesh("p"); poly(s, [(f * q * 1.55, z * 1.5) for q, z in SIL[k]], 0, "ClothDark"); put(m, s, T(-f * w * .1, yi + .3, -.05))
        cl = "BldCurtain" if cool else "BldDrapeLit"; s = w * rnd.uniform(.2, .34); ti = rnd.choice([.4, .4, None])
        drape(m, l, l + s, 0, h, yi + .06, cl, 3, .022, ti); drape(m, r, r - s, 0, h, yi + .06, cl, 3, .022, ti)
        if rnd.random() < .4:
            m.face([(l, yi + .02, h * .8), (r, yi + .02, h * .8), (r, yi + .02, h), (l, yi + .02, h)], "BldBlindLit")
    return m


def arch_head(m, w, z, rise, mat, soffit, d, y=0.0, n=8):
    """Fills the top of a square opening down to a segmental arch springing at z."""
    pts = [(-w / 2 + w * k / n, z + rise * .97 * math.sin(PI * k / n) ** .8) for k in range(n + 1)]
    for (ax, az), (bx, bz) in zip(pts, pts[1:]):
        m.face([(ax, y, az), (bx, y, bz), (bx, y, z + rise), (ax, y, z + rise)], mat)
        i = len(m.v); m.v += [(ax, y, az), (ax, y + d, az), (bx, y + d, bz), (bx, y, bz)]; m._f((i, i + 1, i + 2, i + 3), soffit, True)


# Near-identical finishes share one slot, because every material on a building costs a draw call.
SAME = {"Stone": "BldLimeDark", "Metal": "BldGalv", "Enamel": "BldVitro", "Rubber": "BldVitro", "BldInk": "BldVitro", "BldTileDark": "BldVitro", "Paper": "BldLinen", "BldHide": "BldClay", "BldCreamInk": "BldChina", "BldSky": "BldPrismDim",
        "Cloth": "BldCurtain", "ClothDark": "BldSash", "BldFelt": "BldLeaf", "BldCopper": "BldLeaf", "Plaster": "BldGhost", "PaintRed": "BldRedSeat", "BldFoot": "BldShadeGlow"}


def done(m, late=(), **more):
    """Fold similar materials together and build the object. late: (mesh, place) of printed things, whose thin layers stay as they are."""
    same = {**SAME, **more}; name = lambda n: name(same[n]) if same.get(n, n) != n else n; new = []
    for n in m.mats:
        if name(n) not in new: new.append(name(n))
    m.m = [new.index(name(m.mats[k])) for k in m.m]; m.mats = new
    part_coplanar(m)
    for s, M in late: put(m, s, M)
    return m.finish()


def part_coplanar(m, step=.002):
    """Where two finishes lie in one plane, lift the smaller face by 2 mm so nothing flickers in the engine."""
    planes = {}
    for i, f in enumerate(m.f):
        if len(f) != 4: continue
        P = [m.v[k] for k in f]
        for ax in range(3):
            c = [p[ax] for p in P]
            if max(c) - min(c) > 1e-5: continue
            a, b = [k for k in range(3) if k != ax]; u, v = [p[a] for p in P], [p[b] for p in P]
            twice = sum(u[k - 1] * v[k] - u[k] * v[k - 1] for k in range(4)); w = (max(u) - min(u)) * (max(v) - min(v))
            if w > 1e-6 and abs(abs(twice) / 2 - w) < .02 * w:
                planes.setdefault((ax, (twice > 0) != (ax == 1), round(c[0] * 2000)), []).append((w, i, min(u), max(u), min(v), max(v)))
            break
    for (ax, up, _), L in planes.items():
        L.sort(reverse=True); level = {}
        for n, (w, i, u0, u1, v0, v1) in enumerate(L):
            over = [level.get(j, 0) for _, j, a0, a1, b0, b1 in L[:n] if m.m[j] != m.m[i] and min(u1, a1) - max(u0, a0) > .002 and min(v1, b1) - max(v0, b0) > .002]
            if over:
                level[i] = 1 + max(over); d = step * level[i] * (1 if up else -1); k = len(m.v)
                m.v += [tuple(c + d * (q == ax) for q, c in enumerate(m.v[j])) for j in m.f[i]]; m.f[i] = (k, k + 1, k + 2, k + 3)


# ---------------------------------------------------------------- the shell every building shares: sides, rear, roof
def shell(m, W, D, top, brick, floors, grid_rear, seed, roof_holes=(), sides=True, gh=4.4, fh=3.4, parapet=1.1, front_par=True, side_z0=0.0, coping="Stone", rear_par=True, lot_windows="lr"):
    rnd, x0 = random.Random(seed), -W / 2
    # rear wall
    bays = len(grid_rear[0]); bw = W / bays; holes, puts = [], []
    for f in range(floors):
        for b in range(bays):
            c = grid_rear[f][b]
            if c == ".": continue
            cx, z = x0 + bw * (b + .5), gh + f * fh + .8
            holes.append((cx - .5, cx + .5, z, z + 1.75)); puts.append((cx, z, c))
    if not side_z0: holes.append((-W * .3 - .55, -W * .3 + .55, 0, 2.3))
    s = Mesh("rear"); wall(s, x0, -x0, side_z0, top, holes, brick)
    for cx, z, c in puts:
        put(s, window(1.0, 1.75, c, rnd, .2, rev=brick), T(cx, 0, z)); s.box(cx - .6, cx + .6, -.05, .02, z - .1, z, "BldLimeDark", "b"); s.box(cx - .6, cx + .6, -.02, .02, z + 1.75, z + 1.95, "BldLimeDark", "b")
    if not side_z0:
        x = -W * .3
        reveal(s, x - .55, x + .55, 0, 2.3, .15, brick); s.face([(x - .55, .15, 0), (x + .55, .15, 0), (x + .55, .15, 2.3), (x - .55, .15, 2.3)], "BldSash")
        frame(s, x - .55, x + .55, 0, 2.3, .09, .08, .15, "BldOak"); pendant(s, x, -.2, 2.95, 2.62, .14); s.tube([(x, 0, 2.95), (x, -.2, 2.95)], .012, "Iron", 5)
    s.tube([(x0 + .35, -.045, side_z0), (x0 + .35, -.045, top - .3)], .05, "Iron", 8)
    put(m, s, T(0, D, 0, 180))
    # side walls: lot-line windows with iron shutters, kept behind the wall plane so neighbours can butt up
    if sides:
        for sg in (-1, 1):
            s, hs = Mesh("side"), []
            y0 = 0 if sg > 0 else -D
            for f in range(max(1, floors - 2), floors):
                for c in (D * .42, D * .62) if "lr"[sg > 0] in lot_windows else ():
                    u = c if sg > 0 else -c
                    hs.append((u - .45, u + .45, gh + f * fh + .8, gh + f * fh + 2.4))
            wall(s, y0, y0 + D, side_z0, top, hs, brick)
            for h in hs:
                st = rnd.choice("DDARC")
                put(s, window(.9, 1.6, st, rnd, .2, rev=brick), T((h[0] + h[1]) / 2, 0, h[2]))
            put(m, s, T(sg * -x0, 0, 0, 90 * sg))
    # roof deck, laid round the holes
    s = Mesh("deck"); wall(s, x0, -x0, 0, D, [(a, b, c, d) for a, b, c, d in roof_holes], "BldTar")
    put(m, s, Matrix.Translation((0, 0, top)) @ Matrix(((1, 0, 0, 0), (0, 0, 1, 0), (0, -1, 0, 0), (0, 0, 0, 1))))
    # parapets with weathered copings
    P = top + parapet
    for a in (((x0, -x0, D - .3, D),) if rear_par else ()) + ((x0, x0 + .3, .4, D - .3), (-x0 - .3, -x0, .4, D - .3)) + (((x0, -x0, .1, .4),) if front_par else ()):
        m.box(*a, top, P, brick, "d")
        b = (a[0] - .05, a[1] + .05, a[2] - .05, a[3] + .05)
        m.loft([[(b[0], b[2], P), (b[1], b[2], P), (b[1], b[3], P), (b[0], b[3], P)], [(b[0], b[2], P + .06), (b[1], b[2], P + .06), (b[1], b[3], P + .06), (b[0], b[3], P + .06)],
                [(b[0] + .1, b[2] + .1, P + .1), (b[1] - .1, b[2] + .1, P + .1), (b[1] - .1, b[3] - .1, P + .1), (b[0] + .1, b[3] - .1, P + .1)]], coping, True, False)
    for k in range(1, 4):  # lapped felt seams
        y = D * k / 4 + .3
        if not any(c - .2 < y < d + .2 for _, _, c, d in roof_holes):
            m.box(x0 + .3, -x0 - .3, y - .06, y + .06, top, top + .012, "BldTar", "d")


def bulkhead(m, x, y, z, w, d, h, brick, face=0):
    """Stair head on the roof, with a tin door, a lamp and a tarred lid. The door is fixed."""
    s = Mesh("bh"); wall(s, -w / 2, w / 2, 0, h, [(-.5, .5, .15, 2.15)], brick); reveal(s, -.5, .5, .15, 2.15, .14, brick)
    s.box(-.5, .5, .1, .14, .15, 2.15, "Metal", "blrtd"); frame(s, -.5, .5, .15, 2.15, .07, .06, .14, "BldSash")
    for zz in (.55, 1.2, 1.85): s.box(-.43, .43, .085, .1, zz - .03, zz + .03, "Metal", "b")
    ball(s, .035, (.33, .06, 1.1), "Brass", 8, 5); s.box(-.62, .62, -.3, 0, 0, .15, "BldLimeDark", "bd")
    s.box(-w / 2, w / 2, d - .001, d, 0, h, brick, "ftdlr"); s.box(-w / 2, -w / 2 + .001, 0, d, 0, h, brick, "rtdfb"); s.box(w / 2 - .001, w / 2, 0, d, 0, h, brick, "ltdfb")
    mould(s, [(-.12, h - .06), (-.12, h + .02), (-.08, h + .05), (d + .1, h + .16), (d + .1, h - .06)], -w / 2 - .1, w / 2 + .1, "BldTar", open_back=False)
    s.tube([(.75 if w > 2 else 0, 0, 2.45), (.75 if w > 2 else 0, -.18, 2.45)], .012, "Iron", 5); pendant(s, .75 if w > 2 else 0, -.18, 2.45, 2.14 if w > 2 else 2.2, .13)
    put(m, s, T(x, y, z, face))


def chimney(m, x, y, z, w, d, h, brick, pots=2):
    m.box(x - w / 2, x + w / 2, y - d / 2, y + d / 2, z, z + h, brick, "d")
    for k, (o, a, b) in enumerate(((.05, -.42, -.28), (.09, -.28, -.12))): m.box(x - w / 2 - o, x + w / 2 + o, y - d / 2 - o, y + d / 2 + o, z + h + a, z + h + b, brick)
    m.box(x - w / 2 - .06, x + w / 2 + .06, y - d / 2 - .06, y + d / 2 + .06, z + h, z + h + .08, "BldLimeDark")
    for k in range(pots):
        turn(m, [(.13, .08), (.12, .4), (.15, .44), (.15, .52), (.11, .52), (.10, .3)], "BldClay", (x + (k - (pots - 1) / 2) * w / pots, y, z + h), 12)


def vents(m, spots):
    for x, y, z, k in spots:
        if k == "pipe":
            turn(m, [(.1, 0), (.1, .04), (.05, .1), (.05, .9), (.065, .9), (.065, .96), (.045, .96), (.045, .8)], "BldGalv", (x, y, z), 10)
        elif k == "mush":
            turn(m, [(.3, 0), (.3, .1), (.17, .16), (.17, .5)], "BldGalv", (x, y, z), 14); turn(m, [(.17, .5), (.34, .46), (.33, .52), (.18, .66), (0, .7)], "BldGalv", (x, y, z), 14)
        elif k == "spin":
            turn(m, [(.26, 0), (.26, .08), (.16, .14), (.16, .42)], "BldGalv", (x, y, z), 14)
            for q in range(14):
                a = 2 * PI * q / 14; s = Mesh("v"); pr = [(.15, .42), (.25, .5), (.29, .6), (.25, .72), (.1, .8)]
                for (r0, z0), (r1, z1) in zip(pr, pr[1:]):
                    s.face([(r0, -.045, z0), (r0, .045, z0), (r1, .045, z1), (r1, -.045, z1)], "BldGalv")
                put(m, s, T(x, y, z, math.degrees(a)))
            turn(m, [(.12, .4), (.14, .6), (.12, .8), (.14, .82), (0, .86)], "BldTar", (x, y, z), 10)
        elif k == "duct":  # kitchen flue: up, over and down
            m.box(x - .35, x + .35, y - .3, y + .3, z, z + .2, "BldLimeDark", "d")
            turn(m, [(.2, .2), (.2, 1.5), (.22, 1.5), (.22, 1.56), (.2, 1.56), (.2, 1.9)], "BldGalv", (x, y, z), 14)
            turn(m, [(.36, 1.95), (.37, 1.98), (.2, 2.14), (0, 2.2)], "BldGalv", (x, y, z), 14)
            for q in range(4): m.bar((x + .19 * math.cos(q * PI / 2), y + .19 * math.sin(q * PI / 2), z + 1.85), (x + .28 * math.cos(q * PI / 2), y + .28 * math.sin(q * PI / 2), z + 1.98), .02, "BldGalv")


def aerial(m, a, b):
    """Wireless aerial between two poles."""
    for p in (a, b):
        m.tube([p, (p[0], p[1], p[2] + 2.1)], .025, "BldGalv", 6); m.box(p[0] - .12, p[0] + .12, p[1] - .12, p[1] + .12, p[2], p[2] + .1, "BldLimeDark", "d")
    A, B = (Vector((*p[:2], p[2] + 2.05)) for p in (a, b))
    for o in (0, -.35):
        m.tube([A.lerp(B, t) + Vector((0, 0, o - .5 * t * (1 - t))) for t in (0, .25, .5, .75, 1)], .008, "Iron", 4)


# Skylight: a raised curb over a real opening, one fixed glazed slope; the other slope is the separate leaf.
SKY = (1.5, 2.2, .42, .40)  # opening width, length, curb height, rise of the ridge


def glazed_slope(m, x_sign, L, run, rise):
    """Slope falling from the ridge at the origin towards +/-X. Built in a flat frame, then tilted."""
    ln = math.hypot(run, rise) + .10; ang = math.degrees(math.atan2(rise, run)); s = Mesh("g"); hl = L / 2
    for a in (-hl, hl - .07): s.box(0, ln, a, a + .07, -.05, .012, "BldCast")
    s.box(0, .08, -hl + .07, hl - .07, -.05, .012, "BldCast", "fb"); s.box(ln - .08, ln, -hl + .07, hl - .07, -.05, .012, "BldCast", "fb")
    for k in range(1, 5): y = -hl + L * k / 5; s.box(.08, ln - .08, y - .014, y + .014, -.03, .01, "BldCast", "lr")
    s.box(.08, ln - .08, -hl + .07, hl - .07, -.022, -.012, "BldSky", "lrfb")
    put(m, s, T(0, 0, 0, 0 if x_sign > 0 else 180) @ T(0, 0, 0, ry=ang))


def skylight(m, x, y, top, lit=True, both=False, sz=SKY):
    w, L, c, rise = sz
    for a in ((-w / 2 - .12, w / 2 + .12, -L / 2 - .12, -L / 2), (-w / 2 - .12, w / 2 + .12, L / 2, L / 2 + .12), (-w / 2 - .12, -w / 2, -L / 2, L / 2), (w / 2, w / 2 + .12, -L / 2, L / 2)):
        m.box(x + a[0], x + a[1], y + a[2], y + a[3], top - (.02 if both else .3), top + c, "BldGalv")
        m.box(x + a[0] - .1 * (a[0] < -w / 2), x + a[1] + .1 * (a[1] > w / 2), y + a[2] - .1 * (a[2] < -L / 2), y + a[3] + .1 * (a[3] > L / 2), top, top + .03, "BldTar", "d")
    run, zr = w / 2 + .06, top + c + rise
    for s_ in (-1, 1):  # gable ends
        s = Mesh("gb"); slab(s, [(-run, 0), (run, 0), (0, rise - .04)], 0, .05, "BldCast", back=True); put(m, s, T(x, y + s_ * (L / 2 + .035) + .025 * s_, top + c, 0 if s_ < 0 else 180))
    s = Mesh("sl"); glazed_slope(s, -1, L + .14, run, rise)
    if both: glazed_slope(s, 1, L + .14, run, rise)
    put(m, s, T(x, y, zr))
    m.tube([(x, y - L / 2 - .1, zr + .012), (x, y + L / 2 + .1, zr + .012)], .03, "BldCast", 6)
    if not both:  # shaft and the attic room under it
        z0 = top - 3.0
        s = Mesh("room"); inbox(s, x - w / 2, x + w / 2, y - L / 2, y + L / 2, z0, top - .3, "BldRoom", floor="BldOak"); s.f, s.m, s.s = s.f[:2] + s.f[3:], s.m[:2] + s.m[3:], s.s[:2] + s.s[3:]
        s.face([(x + w / 2, y - L / 2, z0), (x - w / 2, y - L / 2, z0), (x - w / 2, y - L / 2, top - .3), (x + w / 2, y - L / 2, top - .3)], "BldRoom")
        put(m, s, T()); pendant(m, x - w / 2 + .3, y + L / 2 - .4, top + c + .165, top - 1.5, .15)
        m.box(x - .5, x + .1, y - .7, y + .3, z0, z0 + .75, "BldWalnut", "d"); m.box(x - .42, x + .02, y - .5, y - .2, z0 + .75, z0 + .765, "Paper", "d")


def hatch(m, x, y, top):
    """Roof hatch curb and ladder shaft. The lid is SM_Bld_HatchLid, hinged on the rear edge."""
    for a in ((-.5, .5, -.5, -.4), (-.5, .5, .4, .5), (-.5, -.4, -.4, .4), (.4, .5, -.4, .4)): m.box(x + a[0], x + a[1], y + a[2], y + a[3], top - .3, top + .38, "BldGalv")
    for a in ((-.6, .6, -.6, -.5), (-.6, .6, .5, .6), (-.6, -.5, -.5, .5), (.5, .6, -.5, .5)): m.box(x + a[0], x + a[1], y + a[2], y + a[3], top, top + .03, "BldTar", "d")
    z0 = top - 3.0; s = Mesh("sh"); inbox(s, x - .4, x + .4, y - .4, y + .4, z0, top - .3, "BldRoom", floor="BldOak"); s.f, s.m, s.s = s.f[:2] + s.f[3:], s.m[:2] + s.m[3:], s.s[:2] + s.s[3:]
    s.face([(x + .4, y - .4, z0), (x - .4, y - .4, z0), (x - .4, y - .4, top - .3), (x + .4, y - .4, top - .3)], "BldRoom"); put(m, s, T())
    for sx in (-.2, .2): m.tube([(x + sx, y + .33, z0), (x + sx, y + .33, top + .3)], .018, "Iron", 6)
    for k in range(9): m.tube([(x - .2, y + .33, z0 + .3 + k * .33), (x + .2, y + .33, z0 + .3 + k * .33)], .012, "Iron", 5)


def skylight_leaf():
    """Right-hand glazed slope; origin on the ridge hinge at mid length, modelled closed."""
    m = Mesh("SM_Bld_SkylightLeaf"); w, L, c, rise = SKY
    glazed_slope(m, 1, L + .14, w / 2 + .06, rise)
    ang = math.degrees(math.atan2(rise, w / 2 + .06)); s = Mesh("h")
    s.tube([(.96, -.07, .0), (.96, -.07, .06), (.96, .07, .06), (.96, .07, .0)], .012, "Brass", 6)
    for y in (-.8, .8): s.box(.0, .13, y - .05, y + .05, .012, .022, "Brass", "d")
    put(m, s, T(ry=ang))
    return done(m)


def hatch_lid():
    """Tin lid; origin on the hinge at the middle of the rear edge, lid lies towards -Y, modelled closed."""
    m = Mesh("SM_Bld_HatchLid")
    m.loft([[(-.54, -1.04, -.08), (.54, -1.04, -.08), (.54, .02, -.08), (-.54, .02, -.08)], [(-.54, -1.04, .02), (.54, -1.04, .02), (.54, .02, .02), (-.54, .02, .02)], [(-.46, -.96, .055), (.46, -.96, .055), (.46, -.06, .055), (-.46, -.06, .055)]], "BldGalv", True, False)
    for x in (-.3, .3): m.box(x - .05, x + .05, -.12, .035, .02, .066, "Iron", "d"); m.tube([(x - .06, .025, .035), (x + .06, .025, .035)], .016, "Iron", 6)
    m.tube([(-.08, -.8, .05), (-.08, -.8, .1), (.08, -.8, .1), (.08, -.8, .05)], .011, "Iron", 6)
    return done(m)


def escape(m, cx, hw, gh, fh, floors, ladder=(-1.6, 1.4)):
    """Fire escape: slatted landings on scrolled brackets, stairs through a real opening, a drop ladder."""
    I, yo, yi = "Iron", -1.22, -.02
    for f in range(floors):
        z = gh + f * fh + .6; up = 1 if f % 2 else -1; low = -up  # this stair climbs from side -up... to side low
        hole = None
        if f: s = 1 if (f - 1) % 2 else -1; e = cx + s * hw * .62; hole = tuple(sorted((e, e - s * 1.25)))
        for i in range(10):
            y = -.10 - i * .12; seg = [(cx - hw, cx + hw)]
            if hole and y < -.44 and y > -1.06: seg = [(cx - hw, hole[0]), (hole[1], cx + hw)]
            for a, b in seg: m.box(a, b, y - .02, y + .02, z - .012, z + .012, I, "lr")
        for x in (cx - hw, cx - hw / 3, cx + hw / 3, cx + hw):
            m.box(x - .02, x + .02, yo, yi + .02, z - .07, z - .012, I)
            pts = [(x, yi, z - .85), (x, yi - .10, z - .74), (x, -.55, z - .42), (x, -.95, z - .16), (x, -1.15, z - .06)]; m.tube(pts, .016, I, 4)
            if x in (cx - hw, cx + hw): m.tube([(x, -.232 + .222 * math.cos(q), z - .295 + .222 * math.sin(q)) for q in (2 * PI * k / 10 for k in range(11))], .009, I, 4)
        m.box(cx - hw - .02, cx + hw + .02, yo - .02, yo + .02, z - .06, z + .02, I)
        for h, r in ((1.0, .021), (.12, .012)): m.tube([(cx - hw, 0, z + h), (cx - hw, yo, z + h), (cx + hw, yo, z + h), (cx + hw, 0, z + h)], r, I, 6)
        n = int(hw * 2 / .17)
        for i in range(n + 1): x = cx - hw + 2 * hw * i / n; m.box(x - .008, x + .008, yo - .008, yo + .008, z, z + 1, I, "td")
        for x in (cx - hw, cx + hw):
            for i in range(1, 7): y = yo * i / 7; m.box(x - .008, x + .008, y - .008, y + .008, z, z + 1, I, "td")
        if hole: m.tube([(hole[0], -1.06, z + .9), (hole[0], -.44, z + .9), (hole[1], -.44, z + .9)] if s < 0 else [(hole[1], -1.06, z + .9), (hole[1], -.44, z + .9), (hole[0], -.44, z + .9)], .016, I, 6); [m.box(x - .012, x + .012, -.452, -.428, z, z + .9, I, "td") for x in hole]
        if f < floors - 1:
            a, b = cx - up * hw * .72, cx + up * hw * .62 - up * .12
            for y in (-.48, -1.02):
                m.bar((a, y, z), (b, y, z + fh - .02), .05, I)
                m.tube([(a, y, z), (a, y, z + .85), (b - up * .5, y, z + fh * .86 + .72)], .015, I, 5)
            for i in range(1, 14): t = i / 14; x = a + (b - a) * t; m.box(x - .1, x + .1, -1.02, -.48, z + fh * t - .012, z + fh * t + .012, I)
    x = cx + hw - .32; a, b = gh + ladder[0], gh + ladder[1]
    for sx in (-.21, .21): m.box(x + sx - .02, x + sx + .02, yo - .07, yo - .03, a, b, I)
    for i in range(int((b - a) / .3)): m.tube([(x - .21, yo - .05, a + .15 + i * .3), (x + .21, yo - .05, a + .15 + i * .3)], .011, I, 5)
    for z in (gh + .55, gh + 1.35): m.box(x - .27, x + .27, yo - .085, yo + .01, z, z + .05, I)
    turn(m, [(.07, 0), (.07, .34), (.02, .38)], I, (x - .42, yo - .05, gh + .1), 10); m.tube([(x - .42, yo - .05, gh + .46), (x - .42, yo - .05, gh + 1.38), (x - .2, yo - .05, gh + 1.38)], .007, I, 4)


# ---------------------------------------------------------------- goods for the pawnshop window (front -Y, standing on z 0)
def guitar(col="BldSunburst"):
    m = Mesh("guitar")
    half = [(.0, 0), (.09, .008), (.155, .045), (.185, .11), (.182, .175), (.15, .24), (.122, .29), (.122, .33), (.14, .385), (.138, .44), (.10, .485), (.04, .50)]
    pts = half + [(-x, z) for x, z in half[:0:-1]]
    slab(m, pts, -.045, .045, col, "BldWalnut", smooth=True); slab(m, [(x * .93, .25 + (z - .25) * .94) for x, z in pts], -.052, -.045, "BldSpruce" if col != "BldSpruce" else "BldSunburst")
    for f in (-1, 1): m.box(f * .075 - .006, f * .075 + .006, -.054, -.052, .17, .29, "BldVitro", "b")
    m.box(-.05, .05, -.068, -.052, .135, .15, "BldWalnut", "b"); m.box(-.035, .035, -.06, -.052, .03, .06, "Brass", "b")
    m.box(-.024, .024, -.066, -.02, .33, .94, "BldWalnut"); m.box(-.022, .022, -.07, -.066, .33, .93, "BldVitro", "b")
    for k in range(6): m.box(-.022, .022, -.0715, -.07, .52 + .068 * k, .524 + .068 * k, "Brass", "blr")
    slab(m, [(-.026, .93), (.026, .93), (.045, 1.09), (.0, 1.075), (-.045, 1.09)], -.05, -.025, "BldWalnut", back=True)
    for f in (-1, 1):
        for k in range(3): m.box(f * .05 - .012, f * .05 + .012, -.045, -.035, .965 + .035 * k, .977 + .035 * k, "Brass")
    for f in (-1, 0, 1): m.box(f * .011 - .001, f * .011 + .001, -.075, -.073, .14, .95, "Chrome", "btd")
    return m


def clock_face(m, r, y, z, hour=11.4, rim="Brass", x=0, face="BldChina"):
    M = T(x, y, z, 0, 90)
    turn(m, [(r * 1.15, 0), (r * 1.15, .02), (r * 1.02, .035), (r * .98, .013)], rim, n=18, M=M, top=False); turn(m, [(r, .012), (r * .98, .016), (0, .017)], face, n=18, M=M)
    for k in range(12):
        s = Mesh("t"); s.box(-.05 * r, .05 * r, -.0185, -.017, r * .74, r * .9, "BldVitro", "b"); put(m, s, T(x, y, z, ry=30 * k))
    for a, l, w in ((hour * 30, .5, .055), (hour * 360 % 360, .78, .035)):
        s = Mesh("h"); s.box(-w * r, w * r, -.022, -.0195, -.08 * r, l * r, "BldVitro", "b"); put(m, s, T(x, y, z, ry=a))


def mantel_clock(k=0):
    m = Mesh("mc")
    pts = [(-.24, .03), (.24, .03), (.235, .09), (.15, .13), (.11, .21), (.06, .255), (0, .27), (-.06, .255), (-.11, .21), (-.15, .13), (-.235, .09)] if k == 0 else [(-.12, .03), (.12, .03), (.12, .26), (.06, .31), (0, .33), (-.06, .31), (-.12, .26)]
    slab(m, pts, -.06, .06, "BldWalnut", smooth=False); m.box(-.26 if k == 0 else -.14, .26 if k == 0 else .14, -.075, .07, 0, .03, "BldWalnut")
    clock_face(m, .078, -.06, .155 if k == 0 else .20, 4.1 + 3 * k); return m


def alarm_clock(c="Chrome"):
    m = Mesh("ac"); turn(m, [(.055, -.03), (.06, -.025), (.06, .025)], c, n=16, M=T(0, 0, .075, 0, 90)); clock_face(m, .054, -.022, .075, 7.0, c)
    for f in (-1, 1):
        turn(m, [(.028, 0), (.024, .014), (0, .02)], "Brass", n=8, M=T(f * .032, 0, .13, ry=f * 28)); m.bar((f * .04, -.01, 0), (f * .03, -.005, .035), .01, "Brass")
    m.tube([(-.03, 0, .145), (0, 0, .175), (.03, 0, .145)], .004, "Brass", 4); return m


def radio(k=0):
    m = Mesh("r")
    if k == 0:  # tall arched wooden set
        pts = [(-.19, 0), (.19, 0), (.19, .26)] + [(.19 * math.cos(a), .26 + .21 * math.sin(a)) for a in (PI * q / 10 for q in range(1, 10))] + [(-.19, .26)]
        slab(m, pts, -.13, .13, "BldWalnut", smooth=False); slab(m, [(x * .84, .02 + z * .92) for x, z in pts], -.138, -.13, "BldSpruce")
        slab(m, [(x * .60, .235 + (z - .26) * .72) for x, z in pts if z > .1] , -.142, -.138, "BldFelt")
        for x in (-.075, -.025, .025, .075): m.box(x - .009, x + .009, -.152, -.142, .225, .375 - abs(x) * .3, "BldWalnut", "b")
        turn(m, [(.05, 0), (.05, .008), (.036, .012)], "Brass", n=14, M=T(0, -.138, .135, 0, 90), top=False); turn(m, [(.036, .012), (0, .0125)], "BldDial", n=14, M=T(0, -.138, .135, 0, 90))
        for x in (-.09, 0, .09): turn(m, [(.016, 0), (.014, .02), (0, .022)], "BldBake", n=8, M=T(x, -.138, .055, 0, 90))
        m.box(-.21, .21, -.15, .14, -.0, .022, "BldWalnut")
    else:  # low streamlined bakelite set
        rbox(m, -.2, .2, -.09, .09, 0, .21, .035, "BldBake" if k == 1 else "BldSashCream")
        for q in range(6): m.box(-.165, .02, -.098, -.088, .045 + q * .022, .056 + q * .022, "Brass" if k == 1 else "BldBake", "b")
        turn(m, [(.055, 0), (.055, .01), (.046, .012)], "Brass", n=16, M=T(.1, -.09, .115, 0, 90), top=False); turn(m, [(.046, .012), (0, .013)], "BldDial", n=16, M=T(.1, -.09, .115, 0, 90))
        for x in (.065, .135): turn(m, [(.015, 0), (.012, .02), (0, .021)], "Brass", n=8, M=T(x, -.09, .038, 0, 90))
    return m


def camera():
    m = Mesh("cam"); rbox(m, -.075, .075, -.03, .03, 0, .1, .012, "BldVitro"); m.box(-.065, .065, -.034, -.03, .072, .09, "Chrome", "b")
    s = Mesh("b")  # folding bellows
    for k in range(4): a, b = .045 - k * .006, .040 - k * .006; s.loft([[(-a, -a, .012 * 2 * k), (a, -a, .012 * 2 * k), (a, a, .012 * 2 * k), (-a, a, .012 * 2 * k)], [(-b, -b, .012 * 2 * k + .024), (b, -b, .012 * 2 * k + .024), (b, b, .012 * 2 * k + .024), (-b, b, .012 * 2 * k + .024)]], "Rubber", False, False)
    put(m, s, T(0, -.03, .045, 0, 90)); turn(m, [(.032, .09), (.032, .105), (.022, .108), (.018, .098), (0, .098)], "Chrome", n=12, M=T(0, -.03, .045, 0, 90)); return m


def trumpet():
    m = Mesh("tp"); B = "Brass"
    turn(m, [(.062, 0), (.058, .006), (.03, .05), (.016, .12), (.011, .2), (.009, .30)], B, n=14, M=T(0, 0, 0)); m.tube([(0, 0, .29), (0, 0, .36), (.03, 0, .40), (.06, 0, .36), (.06, 0, .17), (.045, 0, .14), (.03, 0, .17), (.03, 0, .50)], .0075, B, 6)
    for z in (.22, .255, .29): m.tube([(-.02, -.012, z), (.09, -.012, z)], .012, "Chrome", 8)
    turn(m, [(.008, .5), (.013, .53), (.013, .535), (.006, .52)], "Chrome", (.03, 0, 0), 8); return m


def watch_rack(n=5, rows=2):
    """Sloped velvet card of wristwatches, or pocket watches hung in rows."""
    m = Mesh("wr"); w = n * .075 + .03; h = rows * .13 + .03; s = Mesh("c"); s.box(-w / 2, w / 2, 0, .012, 0, h, "BldVelvet"); frame(s, -w / 2, w / 2, 0, h, .01, -.006, 0, "Brass")
    for r in range(rows):
        for k in range(n):
            x, z = (k - (n - 1) / 2) * .075, .075 + r * .13
            s.box(x - .009, x + .009, -.005, 0, z - .05, z + .05, "BldBake", "b"); turn(s, [(.02, 0), (.02, .008), (.016, .009)], "Brass" if (k + r) % 3 else "Chrome", n=10, M=T(x, -.004, z, 0, 90), top=False); turn(s, [(.016, .009), (0, .0095)], "BldChina", n=10, M=T(x, -.004, z, 0, 90))
    put(m, s, T(0, .03, 0, 0, -18)); return m


def typewriter():
    m = Mesh("ty"); K = "BldVitro"
    s = Mesh("b"); slab(s, [(-.17, 0), (.15, 0), (.15, .15), (.06, .15), (-.03, .08), (-.17, .045)], -.16, .16, K, back=True); put(m, s, T(rz=90))
    m.tube([(-.21, .09, .166), (.21, .09, .166)], .02, "Rubber", 10)
    for x in (-.225, .225): turn(m, [(.022, -.012), (.022, .012)], K, n=8, M=T(x, .09, .166, ry=90))
    m.face([(-.13, .085, .19), (.13, .085, .19), (.13, .12, .32), (-.13, .12, .32)], "Paper"); m.face([(.13, .087, .19), (-.13, .087, .19), (-.13, .122, .32), (.13, .122, .32)], "Paper")
    for r in range(4):
        for k in range(9): m.box(-.13 + k * .031 + r * .006, -.108 + k * .031 + r * .006, -.155 + r * .032, -.133 + r * .032, .047 + r * .008, .062 + r * .008, "BldChina", "bd")
    m.tube([(-.225, .085, .17), (-.235, .03, .19), (-.24, .0, .2)], .006, "Chrome", 5); return m


def suitcase(w=.6, h=.38, d=.17, mat="BldHide"):
    m = Mesh("sc"); rbox(m, -w / 2, w / 2, -d / 2, d / 2, 0, h, .02, mat)
    for x in (-w * .28, w * .28): m.box(x - .018, x + .018, -d / 2 - .006, d / 2 + .006, -.0, h + .006, "BldWalnut", "d")
    m.tube([(-.07, 0, h), (-.06, 0, h + .035), (.06, 0, h + .035), (.07, 0, h)], .01, "BldWalnut", 6)
    for x in (-w * .16, w * .16): m.box(x - .02, x + .02, -d / 2 - .008, -d / 2, h * .8, h * .88, "Brass", "b")
    return m


def tag(m, x, y, z):
    m.box(x - .025, x + .025, y - .004, y, z, z + .035, "Paper")


def scissor_gate(m, x0, x1, z0, z1, y, n):
    """Closed lattice security gate."""
    for x in (x0, x1): m.box(x - .015, x + .015, y - .012, y + .012, z0, z1, "Iron")
    w = (x1 - x0) / n; rows = max(1, round((z1 - z0) / (w * 1.9))); h = (z1 - z0) / rows
    for k in range(n):
        for r in range(rows):
            for a, b, o in ((0, 1, -.006), (1, 0, .006)): m.tube([(x0 + w * (k + a), y + o, z0 + h * r), (x0 + w * (k + b), y + o, z0 + h * (r + 1))], .0065, "Iron", 4)
        if k: m.box(x0 + w * k - .007, x0 + w * k + .007, y - .018, y - .008, z0, z1, "Iron")


# ---------------------------------------------------------------- street-level joinery
def cast_pier(m, x, w, h, mat, y=0.0):
    """Cast-iron shopfront pier: plinth, sunk panel, fluted half column, layered cap."""
    a, b = x - w / 2, x + w / 2
    m.box(a, b, y - .05, y + .32, 0, h, mat, "td"); m.box(a - .02, b + .02, y - .16, y, 0, .34, mat, "b"); m.box(a, b, y - .14, y, .34, .40, mat, "b")
    s = Mesh("c"); n = 7; r = .1
    for k in range(n):  # half column built from flutes
        q0, q1 = PI * k / n, PI * (k + 1) / n; p = lambda q, rr: (x - rr * math.cos(q), y - .05 - rr * math.sin(q) * .8)
        ax, bx, mid = p(q0, r), p(q1, r), p((q0 + q1) / 2, r * .82)
        for (px, py), (qx, qy) in ((ax, mid), (mid, bx)): m.face([(px, py, .52), (qx, qy, .52), (qx, qy, h - .5), (px, py, h - .5)], mat)
    for z, o, t in ((.40, .125, .06), (.46, .11, .06), (h - .5, .115, .05), (h - .45, .10, .10), (h - .35, .13, .07)):
        m.box(x - o, x + o, y - .05 - o * .9, y - .04, z, z + t, mat, "b")
    m.box(a, b, y - .17, y, h - .28, h - .16, mat, "b"); m.box(a - .02, b + .02, y - .20, y, h - .16, h, mat, "b")
    for k in range(5): xx = a + w * (k + .5) / 5; m.box(xx - .018, xx + .018, y - .185, y - .17, h - .27, h - .17, "BldGold", "b")


def trough(m, x0, x1, y, z, tilt=0, w=.11, mat="BldTube"):
    """Show-window trough light: tin reflector, frosted lens underneath."""
    s = Mesh("tr"); mould(s, [(-w, 0), (-w, .03), (-w * .6, .10), (w * .6, .10), (w, .03), (w, 0), (w * .8, 0), (w * .8, .012), (-w * .8, .012), (-w * .8, 0)], x0, x1, "BldCast", open_back=False)
    s.face([(x0, w * .8, .008), (x1, w * .8, .008), (x1, -w * .8, .008), (x0, -w * .8, .008)], mat); put(m, s, T(0, y, z, 0, tilt))


def riser(m, a, b, h, mat, y=0.0, n=3, vent=True):
    """Panelled stall riser with a moulded sill."""
    m.box(a, b, y - .02, y + .12, 0, h, mat, "blr"); m.box(a, b, y - .06, y + .02, 0, .12, "BldLimeDark", "blr")
    mould(m, [(y - .02, h - .10), (y - .05, h - .07), (y - .09, h - .05), (y - .09, h), (y + .12, h + .02)], a, b, mat)
    for k in range(n):
        p, q = a + (b - a) * k / n + .07, a + (b - a) * (k + 1) / n - .07
        frame(m, p, q, .19, h - .16, .035, y - .045, y - .02, mat)
        if vent and k == n // 2:
            for i in range(8): z = .25 + i * (h - .47) / 8; m.box(p + .06, q - .06, y - .035, y - .02, z, z + .015, "Brass", "b")
        else: m.box(p + .09, q - .09, y - .033, y - .02, .28, h - .25, mat, "b")


def transom(m, a, b, z0, z1, y, mat, n, tiles=4):
    """Row of ribbed prism lights over the shop glass."""
    m.box(a, b, y - .035, y + .05, z0, z0 + .07, mat, "lr"); m.box(a, b, y - .02, y + .05, z1 - .05, z1, mat, "lr")
    k = max(2, round((z1 - z0 - .12) / .17)); r = random.Random(n + int(z1 * 9))
    for i in range(n * tiles):
        for j in range(k):
            p, q = a + (b - a) * i / n / tiles, a + (b - a) * (i + 1) / n / tiles; c, d = (z0 + .07 + (z1 - z0 - .12) * t / k for t in (j, j + 1))
            m.face([(p, y + .02, c), (q, y + .02, c), (q, y + .02, d), (p, y + .02, d)], "BldPrism" if r.random() < .6 else "BldPrismDim")
    m.face([(b, y + .03, z0), (a, y + .03, z0), (a, y + .03, z1), (b, y + .03, z1)], "BldPrism")
    for q in range(n + 1): x = a + (b - a) * q / n; m.box(x - .022, x + .022, y - .02, y + .045, z0 + .07, z1 - .05, mat, "td")
    for q in range(n * tiles):
        if q % tiles: x = a + (b - a) * q / n / tiles; m.box(x - .006, x + .006, y + .008, y + .02, z0 + .07, z1 - .05, "Iron", "btd")
    for i in range(1, k): z = z0 + .07 + (z1 - z0 - .12) * i / k; m.box(a, b, y + .009, y + .02, z - .006, z + .006, "Iron", "blr")


def door_leaf(m, x0, x1, z0, z1, y, mat, lower=.85, metal="Brass", glass=None, hand=1):
    """Panelled leaf with an open light (or an opaque one when glass is given)."""
    w = .11; m.box(x0, x0 + w, y, y + .05, z0, z1, mat); m.box(x1 - w, x1, y, y + .05, z0, z1, mat)
    for a, b in ((z0, z0 + .22), (z0 + lower, z0 + lower + .12), (z1 - .12, z1)): m.box(x0 + w, x1 - w, y, y + .05, a, b, mat, "lr")
    m.box(x0 + w, x1 - w, y + .015, y + .035, z0 + .22, z0 + lower, mat, "lrtd"); m.box(x0 + w + .06, x1 - w - .06, y + .005, y + .015, z0 + .28, z0 + lower - .06, mat, "b")
    m.box(x0 + .02, x1 - .02, y - .006, y, z0 + .02, z0 + .19, metal, "b")
    if glass: m.box(x0 + w, x1 - w, y + .02, y + .03, z0 + lower + .12, z1 - .12, glass, "lrtd")
    x = x1 - w / 2 if hand > 0 else x0 + w / 2
    m.box(x - .025, x + .025, y - .008, y, z0 + lower - .02, z0 + lower + .22, metal, "b"); m.tube([(x, y, z0 + lower + .02), (x, y - .06, z0 + lower + .05), (x, y - .06, z0 + lower + .26), (x, y, z0 + lower + .29)], .011, metal, 6)


CORNICE = [(-.05, 0), (-.05, .10), (-.13, .17), (-.13, .36), (-.20, .42), (-.38, .47), (-.38, .55), (-.50, .63), (-.50, .70), (.10, .78)]


def cornice(m, W, z, mat, prof=CORNICE, n=8, br=.62, k=1.0):
    mould(m, [(y * k, z + q * k) for y, q in prof], -W / 2 - .02, W / 2 + .02, mat)
    for i in range(n + 1):  # scrolled brackets
        x = -W / 2 + .16 + (W - .32) * i / n; s = Mesh("b")
        slab(s, [(0, -br * .55), (.06, -br * .5), (.10, -br * .3), (.075, -br * .1), (.12, br * .12), (.30, br * .45), (.35, br * .62), (.35, br * .74), (0, br * .74)], -.075, .075, mat, back=True); put(m, s, T(x, 0, z, -90))


def quoins(m, W, z0, z1, mat, y=0.0):
    n = int((z1 - z0) / .42)
    for k in range(n):
        w = .55 if k % 2 else .36; z = z0 + (z1 - z0) * k / n; t = (z1 - z0) / n - .02
        for s in (-1, 1): a, b = sorted((s * W / 2, s * (W / 2 - w))); m.box(a, b, y - .045, y + .02, z, z + t, mat, "b")


def upper(m, W, floors, bays, grid, w, h, sill, brick, rnd, trim, z0=4.4, fh=3.4, y=0.0, **kw):
    """Front wall with its windows; trim(cx, z, w, h) adds each building's own surround."""
    bw = W / bays; holes, spots = [], []
    for f in range(floors):
        for b in range(bays):
            c = grid[f][b]
            if c == ".": continue
            cx, z = -W / 2 + bw * (b + .5), z0 + f * fh + sill; holes.append((cx - w / 2, cx + w / 2, z, z + h)); spots.append((cx, z, c))
    wall(m, -W / 2, W / 2, z0, z0 + floors * fh, holes, brick, y)
    for cx, z, c in spots: put(m, window(w, h, c, rnd, rev=brick, **kw), T(cx, y, z)); trim(cx, z, w, h)


def goose_lamp(m, x, y, z, out=.7):
    """Gooseneck sign lamp aimed back at the fascia."""
    m.tube([(x, y, z), (x, y - out * .3, z + .28), (x, y - out * .75, z + .30), (x, y - out, z + .12)], .014, "Iron", 6)
    turn(m, [(.12, -.06), (.125, -.05), (.05, .04), (.03, .09)], "BldCast", n=12, M=T(x, y - out, z + .06, 0, -28)); ball(m, .035, (x, y - out + .02, z + .02), "BldBulb", 8, 5)


# ---------------------------------------------------------------- 1. the pawnshop
def pawnshop():
    m, rnd = Mesh("SM_Bld_Pawnshop"), random.Random(11); W, D, top, h, fas = 9, 12, 14.6, 4.1, 3.35; C, door = "BldCast", 2.2
    shell(m, W, D, top, "Brick", 3, ["DADD", "CDRD", "DDCA"], 3, [(.45, 1.95, 2.3, 4.5), (-2.8, -2.0, 3.6, 4.4)])
    def trim(cx, z, w, hh):
        m.box(cx - w / 2 - .14, cx + w / 2 + .14, -.13, .2, z - .10, z, "BldBrownstone", "b"); m.box(cx - w / 2 - .06, cx + w / 2 + .06, -.08, 0, z - .2, z - .10, "BldBrownstone", "b")
        t = z + hh
        for s in (-1, 1):  # consoles carrying a small pediment
            a = cx + s * (w / 2 + .09); m.box(a - .07, a + .07, -.07, 0, t - .16, t + .16, C, "b"); m.box(a - .055, a + .055, -.10, -.07, t - .02, t + .16, C, "b")
        mould(m, [(-.09, t + .16), (-.11, t + .20), (-.17, t + .24), (-.17, t + .28), (0, t + .32)], cx - w / 2 - .22, cx + w / 2 + .22, C)
        m.box(cx - w / 2 - .02, cx + w / 2 + .02, -.05, 0, t, t + .16, C, "b"); slab(m, [(cx - w / 2 - .16, t + .29), (cx + w / 2 + .16, t + .29), (cx + .14, t + .46), (cx, t + .52), (cx - .14, t + .46)], -.09, 0, C); m.box(cx - .05, cx + .05, -.11, -.09, t + .33, t + .43, C, "b")
    upper(m, W, 3, 4, ["VDAC", "DCSD", "LDDR"], 1.15, 1.9, .75, "Brick", rnd, trim, lights=(2, 1), paint="BldSash")
    quoins(m, W, 4.4, top - .4, "BldBrownstone"); m.box(-4.5, 4.5, -.04, 0, 7.55, 7.68, "BldBrownstone", "b"); m.box(-4.5, 4.5, -.04, 0, 10.95, 11.08, "BldBrownstone", "b")
    cornice(m, W, top - .1, C, n=8)
    slab(m, [(-1.3, top + .62), (1.3, top + .62), (1.3, top + 1.02), (.8, top + 1.12), (.35, top + 1.38), (-.35, top + 1.38), (-.8, top + 1.12), (-1.3, top + 1.02)], -.2, .1, C, back=True); frame(m, -1.05, 1.05, top + .74, top + 1.02, .03, -.23, -.2, C); letters(m, "1891", 0, -.22, top + .79, .18, "BldGold", t=.03, dep=.02)
    # street level
    mould(m, [(-.06, h), (-.10, h + .05), (-.20, h + .12), (-.20, h + .18), (0, h + .30)], -W / 2, W / 2, C)
    m.box(-4.5, 4.5, -.16, .3, fas, h, "Enamel", "td"); frame(m, -4.44, 4.44, fas + .04, h - .04, .035, -.19, -.16, "BldGold"); m.face([(-4.5, -.16, fas), (-4.5, .3, fas), (4.5, .3, fas), (4.5, -.16, fas)], "Enamel")
    letters(m, "PAWN", -1.32, -.235, fas + .15, .46, "NeonAmber", tube=.017, post=-.155)
    letters(m, "MOREAU'S", -3.12, -.175, fas + .24, .27, "BldGold", w=.15, t=.045, dep=.015); letters(m, "LOANS", .62, -.175, fas + .24, .27, "BldGold", t=.045, dep=.015)
    for x, w in ((-4.28, .44), (1.31, .3), (3.09, .3), (4.28, .44)): cast_pier(m, x, w, fas, C)
    riser(m, -4.06, 1.16, .74, C, n=4); riser(m, 3.24, 4.06, .74, C, n=1, vent=False)
    for a, b, n in ((-4.06, 1.16, 4), (3.24, 4.06, 1)):
        transom(m, a, b, 2.66, fas, .06, C, n); m.box(a, b, .03, .10, .76, .80, "Brass", "lr")
        for k in range(n + 1): x = a + (b - a) * k / n; m.box(x - .016, x + .016, .035, .095, .80, 2.66, "Brass", "td")
    letters(m, "MONEY TO LOAN", -1.45, .015, 2.83, .28, "BldVitro", w=.2, t=.05, dep=.056)
    # recessed entry between the two windows
    for x, s in ((1.43, 1), (2.97, -1)):
        m.box(x - .03, x + .03, .1, 1.0, 0, .76, C); m.box(x - .03, x + .03, .1, 1.0, 2.62, fas, C)
        m.box(x - .03, x + .03, .92, 1.0, .76, 2.62, C, "td"); m.box(x + s * .03 - .008, x + s * .03 + .008, .25, .85, .22, .6, C); m.tube([(x + s * .045, .15, 1.0), (x + s * .045, .92, 1.0)], .012, "Brass", 6)
    m.box(1.4, 3.0, -.05, 1.05, 0, .06, "BldLimeDark", "d")
    for i in range(6):
        for j in range(4): m.box(1.5 + i * .235, 1.5 + (i + 1) * .235, .02 + j * .235, .02 + (j + 1) * .235, .06, .064, "BldTile" if (i + j) % 2 else "BldTileDark", "dfblr")
    m.face([(1.46, .1, 3.2), (1.46, 1.0, 3.2), (2.94, 1.0, 3.2), (2.94, .1, 3.2)], "BldRoom"); ball(m, .11, (door, .5, 2.98), "BldShadeGlow", 12, 7); turn(m, [(.06, 0), (.04, .1), (.07, .13)], "Brass", (door, .5, 3.07), 10)
    frame(m, 1.46, 2.94, .06, 3.2, .16, .98, 1.08, C); m.box(1.62, 2.78, .98, 1.08, 2.38, 2.48, C, "lr"); m.box(1.62, 2.78, 1.02, 1.05, 2.48, 3.04, "BldPrism", "lrtd"); letters(m, "31", door, 1.005, 2.64, .24, "BldGold", t=.04, dep=.015)
    door_leaf(m, 1.62, 2.78, .06, 2.38, 1.0, C, hand=-1); s = Mesh("sg"); s.box(-.19, .19, 0, .012, 0, .15, "Paper"); letters(s, "OPEN", 0, -.003, .04, .075, "PaintRed", t=.014); m.tube([(2.05, 1.02, 1.91), (2.2, 1.02, 2.27), (2.35, 1.02, 1.91)], .004, "Iron", 4); put(m, s, T(door, 1.02, 1.77, ry=2))
    # the shop behind
    inbox(m, -4.42, 4.42, .32, 4.4, .02, fas, "BldRoom", "BldRoom", "BldOak", "BldRoom")
    for z in (1.55, 2.0, 2.45): m.box(-4.4, 4.4, 4.12, 4.4, z, z + .03, "BldWalnut")
    g1, g2 = guitar(), guitar("BldSpruce"); R0, R1, R2, mc, mk, ac, cam, tp, ty = radio(0), radio(1), radio(2), mantel_clock(0), mantel_clock(1), alarm_clock(), camera(), trumpet(), typewriter()
    for i, x in enumerate((-3.9, -3.2, -2.5, -1.7, -.9, -.1, .7, 1.5, 2.1, 2.7, 3.4)):
        z = 1.58 + .45 * (i % 3 if i % 3 < 2 else 0); put(m, (R1, mc, R2, suitcase(.42, .28), mk, R1)[i % 6], T(x, 4.24, z))
    m.box(-.4, 4.2, 3.0, 3.45, .02, 1.05, "BldWalnut"); m.box(-.45, 4.25, 2.95, 3.5, 1.05, 1.09, "BldOak")
    for i in range(16): m.tube([(.6 + i * .12, 3.0, 1.09), (.6 + i * .12, 3.0, 1.85)], .007, "Brass", 4)
    for z in (1.12, 1.85): m.tube([(.6, 3.0, z), (2.4, 3.0, z)], .014, "Brass", 5)
    for x in (.2, 2.6): pendant(m, x, 2.7, fas, 2.35, .2)
    # window display: felt steps between the glass and a panelled back
    m.box(-4.4, 1.42, 1.5, 1.56, .02, 1.98, "BldWalnut"); m.box(-4.4, 1.42, 1.47, 1.59, 1.98, 2.03, "BldWalnut")
    for k in range(8): x = -4.3 + k * .715; frame(m, x, x + .62, 1.52, 1.93, .03, 1.485, 1.5, "BldWalnut")
    for k in range(4):
        y0, z = .16 + k * .33, .77 + k * .2; m.box(-4.36, 1.4, y0, 1.5, z - .2, z, "BldFelt", "bd"); m.box(-4.36, 1.4, y0 - .008, y0 + .012, z - .022, z + .002, "Brass", "b")
    L = lambda k: (.33 + k * .33, .77 + k * .2)
    row = {0: [(watch_rack(5, 2), -3.7), (cam, -3.15), (ac, -2.85), (alarm_clock("Brass"), -2.62), (watch_rack(4, 1), -2.2), (watch_rack(6, 2), -1.55), (ac, -1.05), (cam, -.8), (watch_rack(4, 2), -.35), (alarm_clock("BldVitroRed"), .02), (watch_rack(5, 1), .4), (cam, .8), (ac, 1.05)],
           1: [(R2, -3.55), (mk, -2.95), (ty, -2.1), (mc, -1.3), (R1, -.55), (mk, .1), (ac, .4), (mc, .9)], 2: [(R0, -3.85), (tp, -3.2), (mc, -2.65), (R0, -1.75), (tp, -1.2), (tp, -.98), (R1, -.3), (suitcase(.46, .3, .15), .45), (R2, 1.08)],
           3: [(suitcase(.6, .36), -2.4), (R0, -.6), (mk, -3.4), (R0, .95)]}
    for k, its in row.items():
        y, z = L(k)
        for s, x in its:
            put(m, s, T(x, y, z, rnd.uniform(-14, 14))); tag(m, x + .06, y - .125 if k else y - .10, z)
    m.tube([(-4.3, 1.28, 2.6), (1.38, 1.28, 2.6)], .014, "Brass", 6)
    for x, g in ((-3.62, g1), (-3.05, g2), (-1.2, g1), (.18, g2), (.62, g1)):
        put(m, g, T(x, 1.28, 1.47, rnd.uniform(-10, 10), ry=rnd.uniform(-3, 3))); m.tube([(x, 1.28, 2.6), (x, 1.245, 2.57), (x, 1.24, 2.47)], .007, "Iron", 4)
    wc = Mesh("wc"); wc.box(-.13, .13, -.05, .05, 0, .62, "BldWalnut"); slab(wc, [(-.15, .62), (.15, .62), (0, .74)], -.06, .05, "BldWalnut"); clock_face(wc, .1, -.05, .47, 9.2); wc.box(-.09, .09, -.054, -.05, .05, .31, "BldVitro", "b"); wc.tube([(0, -.058, .3), (.02, -.058, .12)], .004, "Brass", 4); turn(wc, [(.03, 0), (.03, .006), (0, .008)], "Brass", n=10, M=T(.02, -.058, .11, 0, 90))
    put(m, wc, T(-2.12, 1.42, 1.62)); m.tube([(-2.12, 1.45, 2.36), (-2.12, 1.28, 2.6)], .004, "Iron", 4)
    trough(m, -4.0, 1.1, .26, 2.66, 25); trough(m, 3.3, 4.0, .26, 2.66, 25)  # trough lights behind the transom rail light the goods
    for x in (-3.9, -1.45, 1.0, 3.35, 3.95): m.bar((x, .24, 2.75), (x, .10, 2.80), .025, "Iron")
    # small side window behind its gate
    m.box(3.0, 4.4, 1.15, 1.2, .02, 2.05, "BldWalnut"); m.box(3.0, 4.4, .16, 1.15, .4, .78, "BldFelt", "bd"); m.box(3.0, 4.4, .62, 1.15, .78, 1.05, "BldFelt", "bd")
    put(m, suitcase(.62, .40, .19, "BldHide"), T(3.62, .85, 1.05)); put(m, suitcase(.5, .3, .17, "BldWalnut"), T(3.6, .85, 1.456, 6)); put(m, R1, T(3.62, .84, 1.766, -8)); put(m, watch_rack(6, 2), T(3.45, .36, .78)); put(m, tp, T(3.9, .42, .78))
    scissor_gate(m, 3.27, 4.03, .80, 2.62, -.005, 5); [m.box(3.24, 4.06, -.03, .06, z, z + .03, "Iron") for z in (.775, 2.62)]
    # three brass balls on a wrought bracket
    x, z = 1.98, h + .5; m.tube([(x, 0, z), (x, -1.12, z)], .024, "Iron", 8); m.tube([(x, 0, z - .42), (x, -.35, z - .34), (x, -.62, z - .02)], .016, "Iron", 6); m.box(x - .06, x + .06, -.03, 0, z - .55, z + .15, "Iron", "b")
    m.tube([(x, -.2 - .13 * q / 12 * math.cos(q * .8), z + .078 + .13 * q / 12 * math.sin(q * .8)) for q in range(13)], .010, "Iron", 5); ball(m, .035, (x, -1.13, z), "Brass", 8, 5)
    m.tube([(x - .27, -.84, z - .17), (x + .27, -.84, z - .17)], .014, "Iron", 6); m.tube([(x, -.84, z), (x, -.84, z - .4)], .012, "Iron", 6)
    for dx, dz in ((-.25, -.38), (.25, -.38), (0, -.60)):
        ball(m, .165, (x + dx, -.84, z + dz), "Brass", 20, 12); m.tube([(x + dx, -.84, z - .17 if dx else z - .3), (x + dx, -.84, z + dz + .15)], .008, "Iron", 5)
    escape(m, 1.125, 2.36, 4.4, 3.4, 3, (-1.65, 1.4)); goose_lamp(m, -2.9, -.2, h + .12); goose_lamp(m, .1, -.2, h + .12)
    # roof
    bulkhead(m, 0, 7.2, top, 2.4, 2.2, 2.3, "Brick"); chimney(m, -3.6, 8.6, top, .75, .75, 2.2, "Brick"); chimney(m, 3.4, 10.4, top, 1.4, .6, 1.7, "BldBrickSoot", 3)
    skylight(m, 1.2, 3.4, top); hatch(m, -2.4, 4.0, top); vents(m, [(3.2, 6.6, top, "mush"), (-3.4, 1.6, top, "pipe"), (3.6, 2.0, top, "pipe"), (-3.3, 6.2, top, "spin")]); aerial(m, (-3.7, 10.9, top), (1.9, 10.9, top))
    return done(m, BldVitroRed="BldVelvet", BldRedSeat="BldVelvet")


# ---------------------------------------------------------------- 2. the Velvet, a picture house of 1952 (its files keep the older name, VelvetHour)
def lightboard(m, x0, x1, z0, z1, y, *lines):
    """A lit board of milk glass with black letters. lines: (text, height, middle)."""
    m.box(x0, x1, y, y + .09, z0, z1, "BldBoard", "b"); frame(m, x0 - .03, x1 + .03, z0 - .03, z1 + .03, .035, y - .015, y + .09, "BldGold")
    for t, h, z in lines: n = len(t); w = min(h * .62, (x1 - x0) * .92 / (n * 1.3)); letters(m, t, (x0 + x1) / 2, y - .010, z - h / 2, h, "PR_Ink", w=w, gap=.3, t=h * .17, space=.6)


def half_oval(w, d, n=20, y0=0.0, flat=.45):
    """Plan of a streamlined canopy: straight cheeks and a rounded nose, wall end to wall end (left to right)."""
    ys = -d * flat
    return [(-w, y0)] + [(-w * math.cos(PI * k / n), ys - d * (1 - flat) * math.sin(PI * k / n)) for k in range(n + 1)] + [(w, y0)]


def oval_tier(m, w, d, z0, z1, mat, top=None, n=20, smooth=True):
    P = half_oval(w, d, n); i = len(m.v); m.v += [(x, y, z0) for x, y in P] + [(x, y, z1) for x, y in P]; k = len(P)
    for a in range(k - 1): m._f((i + a, i + a + 1, i + a + 1 + k, i + a + k), mat, smooth and 0 < a < k - 2)
    m.face([(x, y, z1) for x, y in P], top or mat); m.face([(x, y, z0) for x, y in P][::-1], mat)


def velvet_hour():
    m, rnd = Mesh("SM_Bld_VelvetHour"), random.Random(5); W, D, top, h = 14, 12, 18.0, 4.1; V, R = "BldVitro", "BldRender"
    shell(m, W, D, top, "BrickDark", 4, ["DCAD", "D.DR", "ADDD", "DDCD"], 8, [(-4.65, -3.15, 3.0, 5.2)])
    # wings: ribbon windows between continuous concrete bands
    ww, wh, sill = 2.05, 1.62, .95; cols = (-5.65, -3.4, 3.4, 5.65); grid = ["VDDL", "DSVD", "CDDR", "DLCD"]; holes = []
    for f in range(4):
        for cx in cols: z = 4.4 + f * 3.4 + sill; holes.append((cx - ww / 2, cx + ww / 2, z, z + wh))
    wall(m, -7, 7, 4.4, top, holes, "BrickDark")
    for (a, b, z, _), c in zip(holes, "".join(grid)): put(m, window(ww, wh, c, rnd, .24, "steel", (5, 4), rev=R), T((a + b) / 2, 0, z))
    for f in range(4):
        z = 4.4 + f * 3.4 + sill
        for s in (-1, 1):
            a, b = sorted((s * 2.16, s * 7))
            for zz, o, t in ((z - .20, .16, .20), (z + wh, .30, .13), (z + wh + .13, .20, .08)):  # sill band and eyebrow with rounded returns
                e = [(a, 0), (a, -o), (b - o, -o)] + [(b - o + o * math.sin(q), -o * math.cos(q)) for q in (PI / 2 * k / 5 for k in range(1, 6))] if s > 0 else [(a, 0)] + [(a + o - o * math.cos(q), -o * math.sin(q)) for q in (PI / 2 * k / 5 for k in range(1, 6))] + [(b, -o), (b, 0)]
                i = len(m.v); n = len(e); m.v += [(x, y, zz) for x, y in e] + [(x, y, zz + t) for x, y in e]
                for k in range(n - 1): m._f((i + k, i + k + 1, i + k + 1 + n, i + k + n), R, False)
                m.face([(x, y, zz + t) for x, y in e], R); m.face([(x, y, zz) for x, y in e][::-1], R)
            for k in range(3): m.box(a + .1, b - .12, -.035, 0, z + wh + .50 + k * .13, z + wh + .56 + k * .13, R, "b")
            cxs = [c for c in cols if c * s > 0]; m.box(min(cxs) + ww / 2 + .03, max(cxs) - ww / 2 - .03, -.05, 0, z, z + wh, R, "btd")
    m.box(-7.02, -2.1, -.10, .45, top - .25, top + .16, R); m.box(2.1, 7.02, -.10, .45, top - .25, top + .16, R)
    # stepped pylon: three planes climbing through the roof line, edged in neon
    tiers = ((2.1, .22, 17.2), (1.5, .44, 19.0), (.92, .66, 20.4))
    for i, (w, o, zt) in enumerate(tiers):
        m.box(-w, w, -o, .42, 3.4, zt, R, "d"); m.box(-w - .04, w + .04, -o - .05, .46, zt, zt + .10, "BldLimeDark"); y1 = -tiers[i - 1][1] if i else 0
        m.tube([(-w - .012, (y1 - o) / 2, 8.3 if i else 4.75), (-w - .012, (y1 - o) / 2, zt - .1)], .022, "NeonRed", 6); m.tube([(w + .012, (y1 - o) / 2, 8.3 if i else 4.75), (w + .012, (y1 - o) / 2, zt - .1)], .022, "NeonRed", 6)
    for x in (-.55, -.18, .18, .55): m.box(x - .055, x + .055, -.76, -.66, 8.2, 11.2, "BldGold", "b"); m.box(x - .055, x + .055, -.76, -.66, 14.0, 20.0 - abs(x), "BldGold", "b")
    for k in range(3): m.tube([(-1.45, -.455, 8.45 + k * .24), (-.98, -.455, 8.45 + k * .24)], .018, "NeonRed", 6); m.tube([(.98, -.455, 8.45 + k * .24), (1.45, -.455, 8.45 + k * .24)], .018, "NeonRed", 6)
    # sign rows on brass rails
    for t, z in (("VELVET", 6.62), ("THEATER", 5.22)):
        for q in (.16, .88): m.box(-1.98, 1.98, -.775, -.74, z + q, z + q + .035, "Brass")
        for x in (-1.9, 1.9): m.box(x - .02, x + .02, -.74, -.2, z + .16, z + .195, "Brass"); m.box(x - .02, x + .02, -.74, -.2, z + .88, z + .915, "Brass")
        for off, r, mt in ((0, .026, "NeonRed"),): letters(m, t, 0, -.79, z, 1.06, mt, w=.46 if t == "VELVET" else .37, gap=.42 if t == "VELVET" else .40, tube=r)
    # the midnight clock
    cz, Y = 12.55, -.78; Q = T(0, 0, cz, 0, 90)
    turn(m, [(1.16, .40), (1.16, .74), (1.24, .76), (1.24, .84), (1.12, .86), (1.08, .80)], "BldGold", n=40, M=Q, top=False); turn(m, [(1.08, .80), (0, .802)], "BldVitro", n=40, M=Q)
    for r, mt in ((1.02, "NeonAmber"), (.62, "NeonRed")): m.tube([(r * math.cos(2 * PI * k / 36), -.815, cz + r * math.sin(2 * PI * k / 36)) for k in range(37)], .018, mt, 5)
    for k in range(12): s = Mesh("t"); s.box(-.035, .035, -.83, -.80, .74, .94, "BldGold", "b"); put(m, s, T(0, 0, cz, ry=30 * k))
    for a, l, w in ((-7, .55, .05), (-84, .88, .035)):
        s = Mesh("h"); slab(s, [(-w, -.12), (w, -.12), (w * .5, l), (0, l + .05), (-w * .5, l)], -.875 - w * .3, -.86, "BldCreamInk"); put(m, s, T(0, 0, cz, ry=a))
    turn(m, [(.06, .8), (.06, .90), (0, .92)], "BldGold", n=12, M=Q)
    # street level: black glass with brass speed lines, show windows either side of a deep entrance
    vit = [(-6.35, -4.45), (-3.55, -1.95), (1.95, 3.55), (4.45, 6.35)]; z0, z1 = .85, 3.12
    m.box(-7, -1.62, -.02, .3, 3.12, h, V, "td"); m.box(1.62, 7, -.02, .3, 3.12, h, V, "td"); m.box(-1.62, 1.62, -.02, .3, 3.05, h, V, "t")
    for s in (-1, 1):
        a, b = sorted((s * 1.62, s * 7)); hs = [(p, q, z0, z1) for p, q in vit if a <= p and q <= b]; k = Mesh("w"); wall(k, a, b, .3, 3.12, hs, V); put(m, k, T(0, -.02, 0))
        m.box(a, b, -.08, .1, 0, .3, "BldLimeDark", "bd")
        for z in (3.24, 3.36, 3.48): m.box(a, b, -.05, -.02, z, z + .035, "Brass", "b")
        for z in (.42, .54, .66): m.box(a, b, -.045, -.02, z, z + .025, "Brass", "b")
        for z in (3.70,): m.tube([(a + .1, -.07, z), (b - .1, -.07, z)], .02, "NeonRed", 6)
        m.box(a, b, -.09, .1, h - .1, h + .02, "BldLimeDark"); m.box(a, b, -.05, .0, h + .02, 4.42, R, "b")
        # glass-block drum between the show windows
        cx = s * 4.0; n = 6; m.box(cx - .4, cx + .4, -.12, -.02, .3, z0, V, "b"); m.box(cx - .4, cx + .4, -.12, -.02, z1, 3.22, V, "b")
        for i in range(n):
            q0, q1 = PI * i / n, PI * (i + 1) / n
            for j in range(11):
                za, zb = z0 + (z1 - z0) * j / 11, z0 + (z1 - z0) * (j + 1) / 11; g = .012; P = lambda q, r: (cx - r * math.cos(q), -.02 - r * .85 * math.sin(q))
                (ax, ay), (bx, by) = P(q0 + .025, .36), P(q1 - .025, .36); m.face([(ax, ay, za + g), (bx, by, za + g), (bx, by, zb - g), (ax, ay, zb - g)], "BldBlock")
            (ax, ay), (bx, by) = P(q0, .345), P(q1, .345); m.face([(ax, ay, z0), (bx, by, z0), (bx, by, z1), (ax, ay, z1)], "BldTileDark")
        for z in (z0 - .02, z1 - .03): turn(m, [(.42, 0), (.42, .05)], "Brass", (cx, -.02, z), 20)
    from kit import props  # its matt ink: lacquer would mirror the lamps of the street and the letters drown in them
    late = []  # posters of films nobody has made: The Long Wet Night, She Lied Twice, A Nickel for a Ghost
    def film(i, cx, z, s, y):
        p = props.PM("film"); props.POSTERS[i](p, 0); late.append((p, T(cx, y, z, s=s) @ Matrix.Diagonal((1, 5, 1, 1))))  # the inks lie .4 mm over each other: too little for a whole house, whose corners stand on a coarse grid in Unreal
    for n, (a, b) in enumerate(vit[:2] + vit[3:]):  # cases with a poster, a lit board over it and bulbs all round
        cx, s = (a + b) / 2, 1.62 if n != 1 else 1.42; d = .20; inbox(m, a, b, -.02, d, z0, z1, "BldGold", "BldVitroRed", V, V); frame(m, a - .05, b + .05, z0 - .05, z1 + .05, .05, -.07, .02, "Brass")
        lightboard(m, a + .12, b - .12, 2.80, 3.05, .02, ("COMING SOON" if n == 1 else "NOW SHOWING", .15, 2.925)); w, h, z = .35 * s, 1.04 * s, .96 + (1.68 - 1.04 * s) / 2
        frame(m, cx - w - .05, cx + w + .05, z - .05, z + h + .05, .05, .10, d, "BldGold"); film((0, 1, 4)[n], cx, z, s, d - .004)
        for sx in (-1, 1):
            for k in range(9): ball(m, .021, (cx + sx * (w + .105), .13, z + h * k / 8), "BldBulb", 6, 4)
    # the ticket window: brass bars before frosted glass, and somebody sits behind it
    a, b = vit[2]; cx = (a + b) / 2; inbox(m, a, b, -.02, .55, z0, z1, V, "BldWallLit", V, V); frame(m, a - .05, b + .05, z0 - .05, z1 + .05, .05, -.07, .02, "Brass")
    wall(m, a, b, z0, z1, [(cx - .52, cx + .52, z0, 2.16)], "BldVitroRed", y=.03); reveal(m, cx - .52, cx + .52, z0, 2.16, .12, "BldGold", y=.03); frame(m, cx - .58, cx + .58, z0, 2.22, .06, -.01, .03, "BldGold")
    m.face([(cx - .52, .15, z0), (cx + .52, .15, z0), (cx + .52, .15, 2.16), (cx - .52, .15, 2.16)], "BldBlindLit"); poly(m, [(cx + .04 + x * 1.02, .93 + z * .92) for x, z in SIL["woman"]], .135, "BldShadow")
    m.box(a - .02, b + .02, -.20, .03, z0, z0 + .055, "BldGold", ""); m.box(cx - .15, cx + .15, -.16, .0, z0 + .055, z0 + .075, "Brass", "")
    for k in range(9): x = cx - .44 + k * .11; m.tube([(x, .06, 1.24), (x, .06, 2.16)], .008, "Brass", 6)
    for z in (1.24, 1.70): m.box(cx - .52, cx + .52, .045, .075, z - .012, z + .012, "Brass", "")
    lightboard(m, a + .12, b - .12, 2.44, 2.86, -.06, ("TICKETS", .28, 2.65)); m.box(cx + .16, cx + .50, -.13, -.115, z0 + .06, z0 + .29, "BldCreamInk", "")
    for t, z in (("ADULTS 50", z0 + .20), ("CHILDREN 20", z0 + .105)): letters(m, t, cx + .33, -.140, z, .045, "PR_Ink", w=.019 if len(t) > 9 else .023, gap=.4, t=.007)
    # entrance lobby
    y1 = 1.7; s = Mesh("lob"); inbox(s, -1.62, 1.62, -.02, y1, .02, 3.05, "BldVelvet", V, "BldTileDark", "BldRoom"); put(m, s, T())
    for sx in (-1, 1):
        x = sx * 1.62; m.box(min(x, x - sx * .10), max(x, x - sx * .10), -.10, .14, 0, 3.05, "BldGold", "td")
        for j in range(5):  # buttoned velvet panels
            for i in range(4):
                za, zb, ya, yb = .55 + j * .48, .55 + (j + 1) * .48, .2 + i * .37, .2 + (i + 1) * .37; o = x - sx * .05; c = (o, (ya + yb) / 2, (za + zb) / 2); e = [(x, ya, za), (x, yb, za), (x, yb, zb), (x, ya, zb)]
                for k in range(4): t = [e[k], e[(k + 1) % 4], c]; m.face(t if sx < 0 else t[::-1], "BldVelvet", False)
        a, b = sorted((x, x - sx * .06)); m.box(a, b, .14, y1, .02, .5, V); m.box(a, b, .14, y1, .5, .54, "Brass")
        turn(m, [(.16, 0), (.16, .02), (.03, .05), (.02, .08), (.02, .92), (.035, .94), (0, 1.0)], "Brass", (sx * 1.28, -.35, .02), 12)
        m.tube([(sx * 1.28, -.35 + t * 1.3, .90 - .30 * 4 * t * (1 - t)) for t in (0, .15, .3, .5, .7, .85, 1)], .024, "BldVelvet", 7); turn(m, [(.16, 0), (.16, .02), (.03, .05), (.02, .08), (.02, .92), (.035, .94), (0, 1.0)], "Brass", (sx * 1.28, .95, .02), 12)
    m.box(-1.1, 1.1, -2.2, 1.6, .0, .034, "BldVelvet", "d")
    for x in (-1.12, 1.08): m.box(x, x + .04, -2.2, 1.6, 0, .036, "BldGold", "d")
    for sx in (-1, 1):  # brass doors with stepped fans and portholes
        a, b = (-1.2, -.01) if sx < 0 else (.01, 1.2); y = y1 - .10; m.box(a, b, y, y + .06, .04, 2.55, "BldDoorBrass", "b"); frame(m, a, b, .04, 2.55, .06, y - .02, y, "BldDoorBrass")
        cx = (a + b) / 2; turn(m, [(.24, 0), (.24, .03), (.19, .04), (.185, .02)], "BldGold", n=24, M=T(cx, y, 1.72, 0, 90), top=False); turn(m, [(.185, .012), (0, .013)], "BldBlock", n=24, M=T(cx, y, 1.72, 0, 90))
        for k in range(5): t = .13 + k * .10; q = sorted((sx * .05, sx * (.05 + (5 - k) * .19))); m.box(max(a + .07, q[0]) if sx > 0 else q[0], q[1] if sx > 0 else min(b - .07, q[1]), y - .018, y, .2 + t * 1.7, .2 + t * 1.7 + .045, V, "b")
        m.box(a + .07, b - .07, y - .012, y, .07, .30, "BldGold", "b"); [m.box(a + .07 + q * .035, a + .085 + q * .035, y - .014, y, 2.05, 2.46, "BldGold", "b") for q in range(int((b - a - .14) / .035))]
        x = sx * .10; m.tube([(x, y, .95), (x, y - .07, 1.0), (x, y - .07, 1.42), (x, y, 1.47)], .016, "BldGold", 7)
    m.box(-1.62, -1.2, y1 - .10, y1, .02, 3.05, V, "bd"); m.box(1.2, 1.62, y1 - .10, y1, .02, 3.05, V, "bd"); m.box(-1.2, 1.2, y1 - .10, y1, 2.55, 3.05, V, "b")
    for sx in (-1, 1):  # lit coves down both sides of the lobby and over the doors
        a, b = sorted((sx * 1.60, sx * 1.48)); m.box(a, b, .15, y1 - .12, 2.86, 2.90, "BldGold"); m.box(a + .02, b - .02, .16, y1 - .13, 2.90, 2.915, "BldTube", "d")
        turn(m, [(.03, -.16), (.075, -.12), (.09, .12), (.06, .16)], "BldShadeGlow", (sx * 1.42, y1 - .195, 1.95), 10); turn(m, [(.10, .12), (.10, .15), (.04, .20)], "BldGold", (sx * 1.42, y1 - .195, 1.95), 10); turn(m, [(.02, -.24), (.08, -.16), (.08, -.12)], "BldGold", (sx * 1.42, y1 - .195, 1.95), 10)
    for k in range(9): s = Mesh("r"); s.box(-.012, .012, -.02, 0, .10, .40, "BldGold", "b"); put(m, s, T(0, y1 - .10, 2.58, ry=-80 + 20 * k))
    turn(m, [(.11, 0), (0, .03)], "BldDial", n=16, M=T(0, y1 - .10, 2.60, 0, 90))
    # streamlined marquee: three oval tiers, neon on every step, bulbs under
    for w, d, a, b, mt in ((2.45, 3.0, 3.02, 3.20, V), (2.34, 2.86, 3.20, 3.98, "BldBoard"), (2.45, 3.0, 3.98, 4.10, V), (2.1, 2.5, 4.10, 4.24, "BldVitroRed")): oval_tier(m, w, d, a, b, mt)
    for w, d, z, mt in ((2.475, 3.022, 3.06, "NeonRed"), (2.475, 3.022, 4.04, "NeonRed"), (2.125, 2.522, 4.19, "NeonAmber")): m.tube([(x, y, z) for x, y in half_oval(w, d, 20, -.25)], .017, mt, 6)
    way = half_oval(2.34, 2.86, 60); run = [0]; [run.append(run[-1] + math.dist(p, q)) for p, q in zip(way, way[1:])]
    def round_(t, h, z, step, mid=.5):  # letters one by one round the nose of the canopy, as they are hung on rails
        for k, c in enumerate(t):
            at = run[-1] * mid + (k - (len(t) - 1) / 2) * step; i = max(j for j, r in enumerate(run[:-1]) if r <= at); (px, py), (qx, qy) = way[i], way[i + 1]; u = (at - run[i]) / (run[i + 1] - run[i])
            if c != " ": s = Mesh("c"); letters(s, c, 0, -.012, 0, h, "PR_Ink", w=step * .70, t=h * .17); put(m, s, T(px + (qx - px) * u, py + (qy - py) * u, z, math.degrees(math.atan2(qy - py, qx - px))))
    round_("THE LONG WET NIGHT", .27, 3.63, .215); round_("A NICKEL FOR A GHOST", .21, 3.29, .180)
    for z in (3.24, 3.585, 3.94): m.tube([(x * 1.004, y * 1.004, z) for x, y in half_oval(2.34, 2.86, 24, -.1)], .008, "BldGold", 5)
    for k in range(34): p = half_oval(2.45, 3.0, 33)[k]; ball(m, .026, (p[0] * 1.004, p[1] * 1.006, 3.145), "BldBulb", 6, 4)
    for k in range(17): q = PI * (k + .5) / 17; r = (2.33, 2.86); ball(m, .032, (-r[0] * math.cos(q), -r[1] * .45 - r[1] * .55 * math.sin(q), 3.015), "BldBulb", 6, 4)
    for y in (-2.1, -1.4, -.7, .3, 1.0):
        for x in (-1.0, 0, 1.0): turn(m, [(.0, -.01), (.10, 0), (.12, .02), (.12, .03)], "BldShadeGlow" if y < 0 else "BldTube", (x, y, 3.0 if y < 0 else 3.03), 10); turn(m, [(.15, 0), (.15, .02)], "BldGold", (x, y, 3.0 if y < 0 else 3.03), 10)
    for sx in (-1, 1): m.tube([(sx * 1.55, -1.75, 4.24), (sx * 1.35, -.43, 5.15)], .018, "Brass", 6); turn(m, [(.05, 0), (.05, .03), (0, .05)], "Brass", (sx * 1.55, -1.75, 4.24), 8); turn(m, [(.05, 0), (0, .04)], "Brass", n=8, M=T(sx * 1.35, -.44, 5.15, 0, 90))
    # roof
    bulkhead(m, -.2, 7.2, top, 2.6, 2.2, 2.4, "BrickDark"); chimney(m, -5.6, 10.6, top, 1.5, .7, 2.0, "BrickDark", 3); skylight(m, -3.9, 4.1, top)
    skylight(m, -.9, 4.4, top, both=True, sz=(1.7, 3.0, .5, .5)); vents(m, [(-5.9, 7.0, top, "duct"), (-5.7, 2.0, top, "mush"), (2.3, 9.8, top, "spin"), (1.7, 2.2, top, "pipe"), (-3.1, 8.6, top, "mush"), (3.0, 1.6, top, "spin")])
    for x in (-1.2, 1.2): m.bar((x, .4, 19.2), (x * 1.3, 2.4, top + .02), .06, "Iron")
    return done(m, late, Brass="BldGold", BldCast="BldSash", BldOak="BldWalnut", BldDial="BldBlock", BldSashCream="BldChina")


# ---------------------------------------------------------------- 3. the all-night cafe
def stool():
    m = Mesh("st"); turn(m, [(.19, 0), (.19, .015), (.06, .05), (.035, .07), (.035, .60), (.09, .64)], "Chrome", n=12); m.tube([(.15 * math.cos(2 * PI * k / 12), .15 * math.sin(2 * PI * k / 12), .22) for k in range(13)], .009, "Chrome", 5)
    for a in (0, 1): m.tube([(-.15 if a else 0, 0 if a else -.15, .22), (.15 if a else 0, 0 if a else .15, .22)], .007, "Chrome", 4)
    turn(m, [(.165, .64), (.175, .645), (.175, .675)], "Chrome", n=16); turn(m, [(.17, .675), (.185, .70), (.175, .735), (.10, .752), (0, .755)], "BldRedSeat", n=16); return m


def cup():
    m = Mesh("cup"); turn(m, [(.07, .004), (.075, .012), (.04, .008)], "BldChina", n=12); turn(m, [(.022, .008), (.03, .02), (.042, .05), (.044, .075), (.040, .075), (.036, .05)], "BldChina", n=12, top=False); turn(m, [(.039, .06), (0, .0605)], "BldBake", n=10)
    m.tube([(.04, 0, .065), (.066, 0, .06), (.062, 0, .035), (.036, 0, .03)], .005, "BldChina", 5); return m


def urn():
    m = Mesh("urn"); turn(m, [(.17, 0), (.17, .04), (.13, .06), (.13, .10), (.18, .14), (.18, .58), (.19, .60), (.15, .68), (.05, .73), (.03, .76), (0, .80)], "Chrome", n=18)
    for x in (-.1, .1): m.tube([(x, -.14, .22), (x, -.25, .22), (x, -.25, .17)], .012, "Brass", 6); ball(m, .02, (x, -.23, .25), "BldBake", 6, 4)
    m.tube([(0, -.185, .2), (0, -.185, .52)], .012, "BldShadeGlow", 6); return m


def hung_coat(m, at, a, mat="BldCoat"):
    """A wool coat on a hook: narrow at the collar, round at the shoulders, folds that open to the hem, two empty sleeves and a belt."""
    c, s = .88 * math.cos(a), .88 * math.sin(a); N = 36; q = lambda x, y, z: (at[0] + x * c - y * s, at[1] + x * s + y * c, at[2] + z)
    R = []
    for z, w, d, f in ((1.735, .020, .018, 0), (1.70, .055, .040, .05), (1.655, .085, .060, .05), (1.60, .160, .075, .04), (1.53, .195, .085, .05), (1.35, .185, .085, .10), (1.13, .165, .080, .13), (1.09, .160, .076, .10), (1.05, .168, .082, .14), (.85, .190, .095, .20), (.62, .215, .110, .26), (.615, .200, .098, .26)):
        L = []
        for k in range(N):
            t = 2 * PI * k / N; r = 1 + f * (.6 * math.sin(7 * t + .6 + (1.7 - z) * .5) + .4 * math.sin(11 * t + 2.1)); L.append(q(w * math.cos(t) * r, d * math.sin(t) * r, z))
        R.append(L)
    m.loft(R[::-1], mat)
    for g in (-1, 1):
        m.tube([q(g * .165, 0, 1.56), q(g * .215, -.012, 1.42), q(g * .225, -.030, 1.20), q(g * .215, -.050, .98), q(g * .212, -.056, .95)], .042, mat, 12); m.tube([q(g * .214, -.050, 1.005), q(g * .2125, -.053, .965)], .046, mat, 12)
        m.face([q(g * .012, -.100, 1.20), q(g * .105, -.078, 1.50), q(g * .050, -.066, 1.665), q(g * .006, -.085, 1.56)][::g], "BldCoatTrim")
    for z in (1.16, 1.02, .88): turn(m, [(.011, -.004), (.011, .004), (0, .005)], "BldCoatTrim", q(.03, -.108, z), 8)


def pie_stand():
    m = Mesh("pie"); turn(m, [(.10, 0), (.10, .012), (.02, .03), (.02, .14), (.17, .16), (.17, .175)], "Chrome", n=16); turn(m, [(.13, .175), (.155, .20), (.13, .215), (0, .235)], "BldSpruce", n=14); return m


def awning(m, a, b, z1, z0, y1, y0, cols, n, val=.24):
    """Striped canvas awning with a scalloped valance, closed cheeks and an iron frame."""
    for i in range(n):
        l, r = a + (b - a) * i / n, a + (b - a) * (i + 1) / n; c = cols[i % 2]
        q = [(l, y0, z0), (r, y0, z0), (r, (y0 + y1) / 2, (z0 + z1) / 2 - .03), (l, (y0 + y1) / 2, (z0 + z1) / 2 - .03)]; q2 = [q[3], q[2], (r, y1, z1), (l, y1, z1)]
        for f in (q, q2): m.face(f, c); m.face([(x, y, z - .012) for x, y, z in f[::-1]], c)
        pts = [(l, z0)] + [(l + (r - l) * t / 6, z0 - val + .07 - .07 * math.sin(PI * t / 6)) for t in range(7)] + [(r, z0)]; slab(m, pts, y0 - .006, y0 + .006, c, back=True)
    for x, f in ((a, -1), (b, 1)):
        s = Mesh("c"); slab(s, [(-y1, z1), (-y0, z0), (-y0, z0 - val * .6), (-y1, z0 - val * .6)], -.005, .005, cols[0], back=True); put(m, s, T(x, 0, 0, -90))
        m.tube([(x - f * .06, y1, z0 - .02), (x - f * .06, y0 + .03, z0 - .02)], .016, "Iron", 6)
    m.tube([(a, y0 + .03, z0 - .02), (b, y0 + .03, z0 - .02)], .016, "Iron", 6)


def cafe():
    m, rnd = Mesh("SM_Bld_Cafe"), random.Random(31); W, D, top, h, fas, door = 10, 12, 18.0, 4.1, 3.35, -2.4; P, C = "PaintMaroon", "BldTile"
    shell(m, W, D, top, "Brick", 4, ["DARD", "DDCD", "RDDA", "DCDD"], 5, [(1.75, 3.25, 5.4, 7.6), (-3.4, -2.6, 3.2, 4.0)], coping="BldLimeDark")
    def trim(cx, z, w, hh):
        m.box(cx - w / 2 - .12, cx + w / 2 + .12, -.10, .2, z - .10, z, C, "b"); t = z + hh; n = 7  # flat arch in cream and brick voussoirs
        for k in range(n):
            f = lambda q: (cx + (q / n - .5) * (w + .16), cx + (q / n - .5) * (w + .52)); (a0, a1), (b0, b1) = f(k + .04), f(k + .96); e = .05 if k == n // 2 else 0
            slab(m, [(a0, t - e), (b0, t - e), (b1, t + .30 + e), (a1, t + .30 + e)], -.035 - e, .01, C if k % 2 == n // 2 % 2 else "BldBrickNew")
    upper(m, W, 4, 5, ["LDDSD", "DVDDA", "CDPDR", "DDDLD"], 1.1, 1.85, .8, "Brick", rnd, trim, sash="hung", lights=(1, 1), paint="BldSashCream")
    for s in (-1, 1):  # giant brick pilasters with cream blocks
        a, b = sorted((s * 5, s * 4.62)); m.box(a, b, -.09, .02, 4.4, top - .55, "Brick", "bd")
        for z in (4.4, 7.7, 11.1, 14.5, top - .75): m.box(a - .02 * (s > 0), b + .02 * (s < 0), -.115, .02, z, z + .26, C, "b")
        m.box(a + .1, b - .1, -.12, -.09, 5.2, 7.2, C, "b")
    letters(m, "FRESH ROASTED COFFEE", 0, -.006, 11.02, .50, "BldGhost", w=.29, gap=.46, t=.075); m.box(-4.55, 4.55, -.006, 0, 10.90, 10.94, "BldGhost", "b"); m.box(-4.55, 4.55, -.006, 0, 11.60, 11.64, "BldGhost", "b")
    for k in range(4): m.box(-5.02, 5.02, -.06 - .055 * k, .4, top - .55 + .12 * k, top - .43 + .12 * k, "Brick" if k % 2 == 0 else "BldBrickNew", "b")  # corbelled brick cornice
    for i in range(24): x = -4.85 + 9.7 * i / 23; m.box(x - .10, x + .10, -.10, 0, top - .78, top - .55, "Brick", "bt")
    m.box(-5.05, 5.05, -.32, .42, top - .07, top + .06, C)
    slab(m, [(-1.9, top + .06), (1.9, top + .06), (1.9, top + 1.25), (1.35, top + 1.25), (1.35, top + 1.6), (.7, top + 1.6), (.7, top + 1.9), (-.7, top + 1.9), (-.7, top + 1.6), (-1.35, top + 1.6), (-1.35, top + 1.25), (-1.9, top + 1.25)], -.03, .42, "Brick", back=True)
    for a, b, z in ((-1.95, -1.35, 1.25), (1.35, 1.95, 1.25), (-1.4, -.7, 1.6), (.7, 1.4, 1.6), (-.75, .75, 1.9)): m.box(a, b, -.08, .46, top + z, top + z + .09, C)
    turn(m, [(.46, 0), (.46, .05), (.38, .07), (.36, .03)], C, n=24, M=T(0, -.03, top + 1.0, 0, 90), top=False); turn(m, [(.36, .02), (0, .021)], "BldCopper", n=24, M=T(0, -.03, top + 1.0, 0, 90))
    slab(m, [(-.17, top + 1.12), (.17, top + 1.12), (.13, top + .86), (.06, top + .80), (-.06, top + .80), (-.13, top + .86)], -.085, -.05, C); m.tube([(.15, -.07, top + 1.07), (.24, -.07, top + 1.04), (.21, -.07, top + .93), (.13, -.07, top + .92)], .018, C, 6)  # coffee cup in the roundel
    # street front
    mould(m, [(-.10, h), (-.16, h + .04), (-.24, h + .10), (-.24, h + .16), (0, h + .30)], -5, 5, C); m.box(-5, 5, -.16, .3, fas, h, "Enamel", "td")
    for z in (fas + .05, h - .08): m.box(-4.95, 4.95, -.19, -.16, z, z + .035, "Chrome", "b")
    m.face([(-5, -.16, fas), (-5, .3, fas), (5, .3, fas), (5, -.16, fas)], "Enamel")
    letters(m, "CAPER", .2, -.24, fas + .15, .46, "NeonTeal", w=.32, gap=.5, tube=.018, post=-.155)
    for x, t in ((-3.3, "COFFEE"), (3.45, "ALL NIGHT")): letters(m, t, x, -.175, fas + .25, .24, "BldChina", w=.15, gap=.42, t=.04, dep=.015)
    x, z = 2.02, fas + .17; m.tube([(x - .13, -.24, z + .22), (x - .10, -.24, z + .03), (x - .05, -.24, z), (x + .05, -.24, z), (x + .10, -.24, z + .03), (x + .13, -.24, z + .22), (x - .13, -.24, z + .22)], .014, "NeonAmber", 6); m.tube([(x + .12, -.24, z + .18), (x + .2, -.24, z + .16), (x + .18, -.24, z + .07), (x + .11, -.24, z + .06)], .012, "NeonAmber", 6)
    for q in (-.05, .05): m.tube([(x + q + .02 * math.sin(k * 1.5), -.24, z + .27 + k * .035) for k in range(7)], .010, "NeonTeal", 5); m.box(x + q - .007, x + q + .007, -.24, -.155, z + .265, z + .279, "BldGalv", "b")
    for q, k in ((-.13, .21), (.13, .21), (0, 0)): m.box(x + q - .008, x + q + .008, -.24, -.155, z + k - .008, z + k + .008, "BldGalv", "b")
    for px, w in ((-4.80, .4), (-3.27, .24), (-1.53, .24), (4.80, .4)):  # tiled piers with chrome fillets
        a, b = px - w / 2, px + w / 2; m.box(a, b, -.08, .3, 0, fas, P, "td"); m.box(a - .02, b + .02, -.12, -.08, 0, .32, "BldTileDark", "b")
        for q in (.25, .5, .75): m.box(a + w * q - .008, a + w * q + .008, -.092, -.08, .32, fas - .1, "Chrome", "bd")
    for a, b in ((-4.6, -3.39), (-1.41, 4.6)):
        n = max(1, round((b - a) / 1.5)); riserz = .62; m.box(a, b, -.03, .14, 0, riserz, P, "lr"); m.box(a, b, -.06, .16, riserz, riserz + .05, "Chrome", "lr"); m.box(a, b, -.06, -.03, 0, .12, "BldTileDark", "blr")
        for z in (.24, .34, .44): m.box(a, b, -.04, -.03, z, z + .025, "Chrome", "blr")
        for k in range(n + 1): x = a + (b - a) * k / n; m.box(x - .022, x + .022, .02, .09, riserz + .05, 2.62, "Chrome", "td")
        transom(m, a, b, 2.62, fas, .05, P, n, 4)
    for x, s in ((-3.15, 1), (-1.65, -1)):  # splayed look: the glazed cheeks of the doorway
        m.box(x - .03, x + .03, .14, .85, 0, .62, P); m.box(x - .03, x + .03, .14, .85, .62, .67, "Chrome"); m.box(x - .03, x + .03, .14, .85, 2.62, fas, P); m.box(x - .03, x + .03, .79, .85, .67, 2.62, "Chrome", "td")
    m.box(-3.18, -1.62, -.05, .9, 0, .05, "BldTileDark", "d"); m.face([(-3.12, .1, 3.3), (-3.12, .85, 3.3), (-1.68, .85, 3.3), (-1.68, .1, 3.3)], "BldTile"); ball(m, .12, (door, .45, 3.06), "BldShadeGlow", 12, 7); turn(m, [(.06, 0), (.04, .1), (.07, .13)], "Chrome", (door, .45, 3.16), 10)
    frame(m, -3.12, -1.68, .05, fas, .14, .80, .88, P); m.box(-2.98, -1.82, .80, .88, 2.42, 2.52, P, "lr"); m.box(-2.98, -1.82, .83, .85, 2.52, 3.21, "BldPrism", "lrtd"); letters(m, "OPEN ALL NIGHT", door, .815, 2.75, .18, P, w=.055, gap=.42, t=.018, dep=.01)
    door_leaf(m, -2.98, -1.82, .05, 2.42, .81, P, .8, "Chrome", hand=1)
    # room
    y0, yb, cz = .3, 4.0, fas; inbox(m, -4.7, 4.7, y0, yb, .05, cz, "BldPlasterWarm", "BldPlasterWarm", "BldTileDark", "BldPlasterWarm")
    for i in range(18):
        for j in range(7):
            if (i + j) % 2: m.face([(-4.68 + i * .52, y0 + .02 + j * .52, .054), (-4.68 + (i + 1) * .52, y0 + .02 + j * .52, .054), (-4.68 + (i + 1) * .52, y0 + .02 + (j + 1) * .52, .054), (-4.68 + i * .52, y0 + .02 + (j + 1) * .52, .054)], "BldTile")
    m.box(-4.7, 4.7, yb - .04, yb, .05, 1.25, C, "b"); m.box(-4.7, 4.7, yb - .06, yb, 1.25, 1.31, P, "b")
    for z in (.45, .65, .85, 1.05): m.box(-4.7, 4.7, yb - .046, yb - .04, z, z + .012, "BldTileDark", "b")
    c0, c1 = -.75, 4.7  # counter, footrail, back bar
    m.box(c0, c1, 2.05, 2.55, .05, 1.0, P, "bd"); m.box(c0 - .06, c1, 1.95, 2.62, 1.0, 1.05, "BldChina"); m.box(c0 - .065, c1, 1.94, 1.95, .995, 1.055, "Chrome", "b"); m.box(c0 - .07, c0 - .06, 1.94, 2.62, .995, 1.055, "Chrome")
    for k in range(27): x = c0 + .1 + k * .2; m.box(x - .02, x + .02, 2.035, 2.05, .2, .95, "Chrome", "b")
    m.tube([(c0, 1.88, .24), (c1, 1.88, .24)], .02, "Chrome", 7); m.box(c0, c1, 2.0, 2.05, .05, .16, "BldTileDark", "b")
    st = stool()
    for k in range(6): put(m, st, T(-.25 + k * .82, 1.52, .054, rnd.uniform(0, 90)))
    m.box(-.6, 4.7, 3.55, 3.96, .05, .95, "BldTile", "bd"); m.box(-.63, 4.7, 3.52, 3.97, .95, .99, "Chrome")
    for z in (1.55, 1.95): m.box(.9, 4.6, 3.72, 4.0, z, z + .03, "Chrome"); [m.box(x - .015, x + .015, 3.75, 4.0, z - .12, z, "Chrome") for x in (1.1, 2.75, 4.4)]
    put(m, urn(), T(-.15, 3.74, .99)); put(m, urn(), T(.38, 3.74, .99)); cp = cup()
    for k in range(9): put(m, cp, T(1.05 + k * .19, 3.8, 1.58, 40 * k)); (put(m, cp, T(1.05 + k * .19, 3.8, 1.64, 70 * k)) if k % 3 else None)
    for k in range(13): x = 1.05 + k * .26; turn(m, [(.036, 0), (.036, .15), (.014, .20), (.014, .26), (0, .26)], ("BldBake", "BldLeaf", "BldHide")[k % 3], (x, 3.83, 1.98), 8)
    for k in range(4): turn(m, [(.05, 0), (.055, .10), (.05, .11)], "BldChina", (3.0 + k * .16, 3.8, 1.58), 10)
    m.box(1.0, 1.7, 3.6, 3.9, .99, 1.32, "Chrome"); m.box(1.04, 1.66, 3.59, 3.6, 1.03, 1.28, "BldWallLit", "b"); [put(m, pie_stand(), T(x, 3.72, .99)) for x in (2.2, 2.75)]
    for k, x in enumerate((.1, .72, 1.55, 2.4, 3.05, 3.9)):
        put(m, cp, T(x, 2.15, 1.05, 60 * k)); turn(m, [(.03, 0), (.034, .07), (.02, .10), (.012, .12), (0, .12)], "Chrome", (x + .22, 2.3, 1.05), 8); m.box(x + .3, x + .4, 2.26, 2.34, 1.05, 1.17, "Chrome", "d"); m.box(x + .31, x + .39, 2.255, 2.26, 1.065, 1.155, "BldLinen", "b")
    put(m, pie_stand(), T(1.98, 2.3, 1.05))
    for k in range(5): pendant(m, .15 + k * 1.02, 2.15, cz, 2.18, .22, "BldLeaf", True)
    for x, y in ((-3.9, 1.8), (-1.5, 1.7), (-1.2, 3.2), (1.2, 1.1), (3.4, 1.1)): turn(m, [(0, -.17), (.065, -.157), (.12, -.12), (.157, -.065), (.17, 0), (.157, .065), (.12, .12), (.07, .15)], "BldGlobe", (x, y, 2.75), 18); turn(m, [(.075, .145), (.08, .18), (.02, .21)], "Chrome", (x, y, 2.75), 12); m.tube([(x, y, cz), (x, y, 2.9)], .012, "Chrome", 6)
    trough(m, -4.5, -3.45, .32, 2.68, 25); trough(m, -1.35, 4.5, .32, 2.68, 25); [m.bar((x, .29, 2.77), (x, .09, 2.80), .025, "Iron") for x in (-4.4, -3.55, -1.25, .5, 2.5, 4.4)]; trough(m, -.4, 4.5, 3.6, 2.90, 18, .09); m.box(-.4, 4.5, 3.6, yb, 2.95, 3.0, P)
    # menu board, clock, booths by the small window, coat stand
    m.box(-.5, .75, 3.92, 4.0, 1.75, 2.75, "BldWalnut", "b"); m.box(-.45, .70, 3.90, 3.92, 1.80, 2.70, "BldVitro", "b")
    for t, z in (("COFFEE  5", 2.48), ("PIE  10", 2.28), ("HASH  20", 2.08), ("SOUP  15", 1.88)): letters(m, t, .12, 3.895, z, .12, "BldChina", w=.065, t=.016)
    clock_face(m, .2, 4.0, 2.45, 1.4, "Chrome", -2.35); frame(m, .95, 4.55, 2.35, 2.62, .02, 3.93, 4.0, "Chrome")
    for y, f in ((1.0, 1), (2.6, -1)):
        m.box(-4.68, -3.55, y - .22, y + .22, .05, .42, P, "d"); rbox(m, -4.68, -3.55, y - .24, y + .24, .42, .52, .03, "BldRedSeat"); b = y - .27 * f; rbox(m, -4.68, -3.52, min(b, b + .10 * f), max(b, b + .10 * f), .05, 1.12, .03, "BldRedSeat")
    m.box(-4.68, -3.62, 1.45, 2.15, .74, .78, "BldChina"); m.box(-4.68, -3.61, 1.44, 1.45, .735, .785, "Chrome", "b"); turn(m, [(.2, 0), (.2, .02), (.035, .05), (.035, .69)], "Chrome", (-4.1, 1.8, .05), 10); put(m, cp, T(-4.0, 1.65, .78)); put(m, cp, T(-4.2, 1.98, .78, 120))
    turn(m, [(.03, .78), (.034, .85), (.02, .88), (0, .90)], "Chrome", (-4.45, 1.8, 0), 8)
    turn(m, [(.2, 0), (.2, .02), (.025, .05), (.022, 1.75), (.035, 1.78), (0, 1.84)], "BldWalnut", (-1.25, 2.9, .05), 10)
    for q in range(4): m.tube([(-1.25, 2.9, 1.62), (-1.25 + .13 * math.cos(q * PI / 2 + .5), 2.9 + .13 * math.sin(q * PI / 2 + .5), 1.68), (-1.25 + .15 * math.cos(q * PI / 2 + .5), 2.9 + .15 * math.sin(q * PI / 2 + .5), 1.76)], .009, "Brass", 5)
    hung_coat(m, (-1.282, 2.868, .05), .9); turn(m, [(.16, 1.80), (.165, 1.81), (.10, 1.825), (.095, 1.90), (.05, 1.92), (0, 1.90)], "ClothDark", (-1.14, 2.95, .05), 14)
    awning(m, -1.5, 4.7, 3.40, 2.90, -.155, -1.30, (P, "BldAwning"), 22); awning(m, -4.7, -3.2, 3.40, 2.90, -.155, -1.30, (P, "BldAwning"), 6)
    escape(m, 0, 2.1, 4.4, 3.4, 4, (-.15, 2.6))
    # roof
    bulkhead(m, -.6, 7.4, top, 2.4, 2.2, 2.3, "Brick"); chimney(m, -4.0, 9.8, top, .8, .8, 2.3, "Brick"); chimney(m, 3.9, 10.6, top, 1.2, .6, 1.6, "Brick", 3)
    skylight(m, 2.5, 6.5, top); hatch(m, -3.0, 3.6, top); vents(m, [(3.9, 2.6, top, "duct"), (2.7, 2.3, top, "mush"), (-4.1, 6.3, top, "spin"), (.4, 3.2, top, "pipe"), (-1.4, 2.0, top, "pipe")])
    return done(m, BldCast="BldSash", BldBake="BldWalnut", BldOak="BldWalnut", Brass="Chrome")


# ---------------------------------------------------------------- 4. the Lantern Hotel
def armchair(mat="BldVelvet"):
    m = Mesh("ch"); rbox(m, -.32, .32, -.30, .30, .10, .40, .05, mat); rbox(m, -.38, .38, .20, .40, .10, .88, .08, mat)
    for f in (-1, 1): a, b = sorted((f * .30, f * .44)); rbox(m, a, b, -.34, .32, .10, .60, .05, mat)
    m.box(-.36, .36, -.28, .34, .0, .10, "BldWalnut", "d"); return m


def palm(rnd):
    m = Mesh("pl"); turn(m, [(.16, 0), (.20, .30), (.22, .34), (.19, .34), (.18, .30)], "BldGold", n=12); m.tube([(0, 0, .3), (.03, 0, .7), (.0, .02, 1.05)], .025, "BldWalnut", 6)
    for k in range(11):
        a, tilt = 2 * PI * k / 11 + rnd.uniform(-.2, .2), rnd.uniform(.35, .75); P = [(.62 * t, 1.05 + tilt * t * .9 - .85 * t * t) for t in (0, .3, .6, .85, 1)]; W_ = (.02, .075, .08, .045, .004); s = Mesh("f")
        for (r0, z0), (r1, z1), w0, w1 in zip(P, P[1:], W_, W_[1:]):
            for f in (1, -1): q = [(r0, -w0, z0), (r1, -w1, z1), (r1, w1, z1), (r0, w0, z0)]; s.face(q[::f], "BldLeaf")
        put(m, s, T(rz=math.degrees(a)))
    return m


def stepped_fin(m, x, z0, z1, w=.34, out=.24, mat="BldLime", tip=True, y=0.0):
    """Vertical Art Deco fin of three nested planes, finishing in a stepped tip."""
    for k, (f, o, dz) in enumerate(((1, .45, 0), (.62, .78, .45), (.28, 1.0, .9))):
        m.box(x - w * f / 2, x + w * f / 2, y - out * o, y + .02, z0 + .12 * k, z1 + (dz if tip else 0), mat, "b" if not tip else "")


def hotel():
    m, rnd = Mesh("SM_Bld_Hotel"), random.Random(21); W, D, t1, top, h = 12, 12, 18.0, 24.8, 4.1; L, LD, BR = "BldLime", "BldLimeDark", "BldDoorBrass"; ys, hw = 1.3, 4.9
    shell(m, W, D, t1, "BrickTan", 4, ["DADD", "CDRD", "DDDA", "DRCD"], 2, [(-hw + .02, hw - .02, ys + .02, D)], coping=L, rear_par=False)
    s = Mesh("up"); shell(s, 2 * hw, D - ys, top, "BrickTan", 2, ["DVD", "ADD"], 9, [(-3.95, -2.45, 3.2, 5.4)], gh=t1, side_z0=t1, coping=L, parapet=.95, lot_windows=""); put(m, s, T(0, ys, 0))
    for sg in (-1, 1): a, b = sorted((sg * 6, sg * hw)); m.box(a, b, D - .3, D, t1, t1 + 1.1, "BrickTan", "d"); m.box(a - .05 * (sg < 0), b + .05 * (sg > 0), D - .35, D + .05, t1 + 1.1, t1 + 1.2, L)
    # lower shaft: five window strips between fins, bronze spandrels with a rising-sun relief
    w, wh, sill = 1.32, 2.15, .62; bw = W / 5; grid = ["DLDDV", "SDDCD", "DDRDL", "VDCDD"]; cols = [-W / 2 + bw * (b + .5) for b in range(5)]; holes, st = [], []
    for f in range(4):
        for b, cx in enumerate(cols): z = 4.4 + f * 3.4 + sill; holes.append((cx - w / 2, cx + w / 2, z, z + wh)); st.append(grid[f][b])
    wall(m, -6, 6, 4.4, t1, holes, "BrickTan")
    def spandrel(cx, z0, z1, y=0.0):
        a, b = cx - w / 2, cx + w / 2; m.box(a, b, y - .05, y, z0, z1, "BldBronze", "b"); frame(m, a, b, z0, z1, .05, y - .09, y - .05, "BldBronze"); c = z0 + .08; H = z1 - z0 - .16
        for k in range(7):
            q = -60 + 20 * k; ln = min(H / max(.3, math.cos(math.radians(q))), (w / 2 - .08) / max(.05, abs(math.sin(math.radians(q))))) * .96; s = Mesh("r"); slab(s, [(-.012, .12), (.012, .12), (.034, ln), (-.034, ln)], -.03, 0, BR if k % 2 == 0 else "BldBronze"); put(m, s, T(cx, y - .05, c, ry=q))
        poly(m, [(cx + .13 * math.cos(PI * k / 8), c + .13 * math.sin(PI * k / 8)) for k in range(9)], y - .085, BR)
        m.box(a - .03, b + .03, y - .15, y + .1, z1 - .02, z1 + .06, L, "b"); m.box(a, b, y - .11, y, z0 - .02, z0 + .05, L, "b")
    for (a, b, z, zt), c in zip(holes, st):
        cx = (a + b) / 2; put(m, window(w, wh, c, rnd, .26, "steel", (3, 5), "BldSash", L), T(cx, 0, z)); spandrel(cx, zt, z + 3.4 if z + 3.4 < t1 - .5 else t1 + .28)
        for sg in (-1, 1): x = cx + sg * (w / 2 + .05); m.box(x - .05, x + .05, -.07, .0, z, zt, L, "btd")
    for cx in cols: spandrel(cx, 4.42, 4.4 + sill)
    for x in (-3.6, -1.2, 1.2, 3.6): stepped_fin(m, x, 4.4, 18.7 if abs(x) > 2 else 19.5, .40, .26 if abs(x) > 2 else .34)
    for sg in (-1, 1):
        a, b = sorted((sg * 6, sg * 5.46)); m.box(a, b, -.10, .02, 4.4, t1 + 1.1, L, "bd"); m.box(a + .10, b - .10, -.14, -.10, 4.6, t1 + .7, L, "b")
        m.box(a - .03 * (sg < 0), b + .03 * (sg > 0), -.16, .42, t1 + 1.1, t1 + 1.36, L)
    for a, b in ((-5.46, -3.8), (-3.4, -1.4), (-1.0, 1.0), (1.4, 3.4), (3.8, 5.46)): m.box(a, b, -.08, .1, t1 + .28, t1 + 1.1, L, "b"); m.box(a, b, -.12, .1, t1 + 1.02, t1 + 1.20, L)
    # setback storeys and stepped crown
    holes2 = [(cx - w / 2, cx + w / 2, t1 + f * 3.4 + .75, t1 + f * 3.4 + 2.9) for f in range(2) for cx in (-2.4, 0, 2.4)]; s = Mesh("fr"); wall(s, -hw, hw, t1, top, holes2, "BrickTan"); put(m, s, T(0, ys, 0))
    for (a, b, z, zt), c in zip(holes2, "DVDLDC"): put(m, window(w, wh, c, rnd, .26, "steel", (3, 5), "BldSash", L), T((a + b) / 2, ys, z)); spandrel((a + b) / 2, zt, z + 3.4 if z < t1 + 3 else top + .3, ys); m.box(a - .1, b + .1, ys - .12, ys + .1, z - .1, z, L, "b")
    for x, zt in ((-3.6, 25.5), (-1.2, 26.4), (1.2, 26.4), (3.6, 25.5)): stepped_fin(m, x, t1, zt, .40, .30, y=ys)
    for sg in (-1, 1): a, b = sorted((sg * hw, sg * 4.3)); m.box(a - .02 * (sg < 0), b + .02 * (sg > 0), ys - .10, ys + .3, t1, top + .95, L, "d"); m.box(a + .12, b - .12, ys - .15, ys - .10, t1 + .2, top + .5, L, "b")
    for wd, y0, y1, z in ((3.42, -.06, .5, 25.95), (1.9, -.12, 1.0, 26.7), (1.45, -.04, .9, 27.1), (.95, .04, .8, 27.3)): m.box(-wd, wd, ys + y0, ys + y1, top - .02, z, L, "d")
    for x in (-.75, -.45, -.15, .15, .45, .75): m.box(x - .05, x + .05, ys - .17, ys - .10, top + .3, 26.55 - abs(x) * .3, BR, "b")
    lz = 25.65
    for x in (-2.65, 2.65):  # chevron plaques on the crown shoulders
        for k in range(3): slab(m, [(x - .42, lz - .3 - .16 * k), (x, lz + .1 - .16 * k), (x + .42, lz - .3 - .16 * k), (x + .42, lz - .39 - .16 * k), (x, lz + .01 - .16 * k), (x - .42, lz - .39 - .16 * k)], ys - .10, ys - .055, BR)
    for x in (-.9, 0, .9):  # terrace uplighters wash the setback
        turn(m, [(.10, 0), (.11, .05), (.13, .20), (.12, .20), (.10, .12)], "BldCast", n=10, M=T(x, .72, t1 + .02, 0, -14), top=False); turn(m, [(.105, .14), (0, .15)], "BldTube", n=10, M=T(x, .72, t1 + .02, 0, -14))
    for a, b in ((-4.7, -1.4), (1.4, 4.7)): trough(m, a, b, .62, t1 + .16, 152, .10); [m.box(x - .03, x + .03, .58, .66, t1, t1 + .10, "BldGalv", "d") for x in (a + .2, (a + b) / 2, b - .2)]
    # street front in dressed stone
    lw = [(-5.35, -3.85), (-3.35, -1.85), (1.85, 3.35), (3.85, 5.35)]; z0, z1 = 1.2, 3.45; s = Mesh("gf"); wall(s, -6, 6, .75, h, [(a, b, z0, z1) for a, b in lw] + [(-1.0, 1.0, .75, 3.0)], L); put(m, s, T())
    for a, b in ((-6, -1.0), (1.0, 6)): m.box(a, b, -.08, .02, 0, .62, "BldVitro", "bd"); m.box(a, b, -.12, .02, .62, .75, LD, "b"); [m.box(a, b, -.012, .01, z, z + .02, LD, "b") for z in (1.05,)]
    for a, b in ((-6, 6),): mould(m, [(-.06, h - .12), (-.10, h - .06), (-.10, h + .08), (-.18, h + .14), (-.18, h + .22), (0, h + .30)], a, b, L)
    for x in (-5.68, -3.6, -1.42, 1.42, 3.6, 5.68): stepped_fin(m, x, .75, h - .12, .34, .10, L, False)
    for a, b in lw:
        cx = (a + b) / 2; reveal(m, a, b, z0, z1, .34, L); frame(m, a, b, z0, z1, .05, .14, .20, BR); m.box(a - .06, b + .06, -.12, .2, z0 - .09, z0, LD, "b")
        for k in (1, 2, 3): x = a + (b - a) * k / 4; m.box(x - .014, x + .014, .15, .19, z0 + .05, z1 - .05, BR, "btd")
        for z in (z1 - .55,): m.box(a + .05, b - .05, .15, .19, z, z + .03, BR, "blr")
        for k in range(4):  # stepped grille in the window head and foot
            x = a + (b - a) * (k + .5) / 4
            for q in (-.09, 0, .09): m.box(x + q - .007, x + q + .007, .16, .18, z0 + .05, z0 + .42 - abs(q) * 1.5, BR, "btd"); m.box(x + q - .007, x + q + .007, .16, .18, z1 - .52, z1 - .08 - abs(q) * 1.2, BR, "btd")
        drape(m, a - .05, a + .34, z0, z1, .42, "BldVelvet", 3, .035, .42); drape(m, b + .05, b - .34, z0, z1, .42, "BldVelvet", 3, .035, .42)
    # lobby
    fz, yb = .54, 4.6; inbox(m, -5.75, 5.75, .34, yb, fz, 3.7, "BldPlasterWarm", "BldPlasterWarm", "BldTileDark", "BldPlasterWarm")
    for i in range(11):
        for j in range(4):
            if (i + j) % 2: x, y = -5.7 + i * 1.04, .4 + j * 1.04; m.face([(x, y, fz + .003), (x + 1.04, y, fz + .003), (x + 1.04, y + 1.04, fz + .003), (x, y + 1.04, fz + .003)], "BldTile")
    m.box(-5.75, 5.75, yb - .05, yb, fz, 1.6, "BldWalnut", "b"); m.box(-5.75, 5.75, yb - .07, yb, 1.6, 1.66, BR, "b")
    m.box(-.75, .75, yb - .10, yb, fz, 2.75, BR, "b"); m.box(-.62, -.01, yb - .13, yb - .10, fz, 2.62, "BldDoorBrass", "b"); m.box(.01, .62, yb - .13, yb - .10, fz, 2.62, "BldDoorBrass", "b")  # lift doors and dial
    for x in (-.48, -.31, -.14, .14, .31, .48): m.box(x - .012, x + .012, yb - .14, yb - .13, .75, 2.45 - abs(x) * .6, "BldVitro", "b")
    poly(m, [(.42 * math.cos(PI * k / 12), 2.88 + .42 * math.sin(PI * k / 12)) for k in range(13)], yb - .012, "BldDial"); s = Mesh("n"); s.box(-.012, .012, -.03, -.013, 0, .38, "BldVitro", "b"); put(m, s, T(0, yb, 2.88, ry=-38)); m.tube([(.43 * math.cos(PI * k / 12), yb - .015, 2.88 + .43 * math.sin(PI * k / 12)) for k in range(13)], .02, BR, 5)
    m.box(1.7, 5.1, 2.7, 3.25, fz, fz + 1.05, "BldWalnut"); m.box(1.62, 5.18, 2.62, 3.3, fz + 1.05, fz + 1.10, "BldVitro"); [m.box(1.7, 5.1, 2.685, 2.7, fz + q, fz + q + .03, BR, "b") for q in (.15, .85)]
    for i in range(10):  # key rack
        for j in range(5):
            x, z = 1.75 + i * .34, 1.95 + j * .26; frame(m, x, x + .33, z, z + .25, .015, yb - .16, yb, "BldWalnut")
            if rnd.random() < .7: m.box(x + .13, x + .20, yb - .15, yb - .001, z + .06, z + .16, "Brass", "b")
            elif rnd.random() < .6: m.box(x + .08, x + .26, yb - .13, yb - .001, z + .02, z + .13, "BldLinen", "b")
    lampstand(m, 2.1, 2.9, fz + 1.10, 1.1); turn(m, [(.05, 0), (.05, .015), (.045, .03), (.02, .055), (0, .06)], "Brass", (3.4, 2.8, fz + 1.10), 10); s = Mesh("bk"); s.box(-.2, .2, -.14, .14, 0, .03, "BldLinen", "d"); put(m, s, T(3.0, 2.9, fz + 1.1, 0, 12))
    ch = armchair(); put(m, ch, T(-4.7, 2.3, fz, 40)); put(m, ch, T(-2.6, 2.2, fz, -35)); put(m, ch, T(-3.6, 3.9, fz)); turn(m, [(.2, 0), (.2, .02), (.03, .05), (.03, .48), (.32, .50), (.32, .53)], "BldWalnut", (-3.65, 2.3, fz), 14); lampstand(m, -3.65, 2.3, fz + .53, 1.0)
    pl = palm(rnd); put(m, pl, T(-5.3, 1.1, fz)); put(m, pl, T(-1.45, 3.9, fz, 60)); put(m, pl, T(5.3, 1.0, fz, 110))
    for x in (-3.6, 0, 3.6):  # tiered glass ceiling lights
        for k, (r, z) in enumerate(((.42, 3.52), (.30, 3.40), (.18, 3.28))): turn(m, [(r - .02, z), (r, z + .02), (r, z + .10)], "BldGlobe", (x, 2.1, 0), 18); turn(m, [(r + .015, z + .10), (r + .015, z + .12)], BR, (x, 2.1, 0), 18); turn(m, [(.06, 3.62), (.09, 3.71)], BR, (x, 2.1, 0), 10)
    for a, b in ((-5.4, -1.8), (1.8, 5.4)): trough(m, a, b, .52, 3.61, 20)
    trough(m, -5.7, 5.7, 4.0, 3.61, 22, .09); m.box(-5.75, 5.75, 3.80, 3.84, 3.42, 3.7, "BldWalnut"); m.box(-5.75, 5.75, 3.78, 3.80, 3.44, 3.48, BR, "b")
    # entrance: steps, bronze doors, lantern sconces, stepped canopy
    for i in range(3): m.box(-1.3, 1.3, -.9 + i * .3, .02 if i < 2 else .8, i * .18, (i + 1) * .18, LD, "d")
    for sg in (-1, 1): a, b = sorted((sg * 1.3, sg * 1.62)); m.box(a, b, -.92, .02, 0, .62, L, "bd"); m.box(a - .02, b + .02, -.94, .0, .62, .70, LD, "b"); turn(m, [(.10, 0), (.10, .03), (.03, .06), (.03, .12)], BR, ((a + b) / 2, -.72, .70), 10); ball(m, .12, ((a + b) / 2, -.72, .92), "BldShadeGlow", 12, 7)
    reveal(m, -1.0, 1.0, .54, 3.0, .8, "BldBronze", floor=False); frame(m, -1.0, 1.0, .54, 3.0, .07, .50, .58, BR); m.box(-.93, .93, .50, .58, 2.58, 2.66, BR, "lr")
    for x in (-.6, -.3, 0, .3, .6): m.box(x - .01, x + .01, .52, .56, 2.66, 2.93, BR, "td")
    for sg in (-1, 1):
        a, b = sorted((sg * .93, sg * .01)); y = .52; m.box(a, a + .08, y, y + .05, .55, 2.58, BR); m.box(b - .08, b, y, y + .05, .55, 2.58, BR); [m.box(a + .08, b - .08, y, y + .05, z, z + t, BR, "lr") for z, t in ((.55, .30), (2.48, .10))]
        for k in range(1, 5): x = a + .08 + (b - a - .16) * k / 5; m.box(x - .008, x + .008, y + .01, y + .04, .85, 2.48, BR, "td")
        for z, q in ((1.0, .0), (1.25, 0), (1.95, 0), (2.2, 0)): m.box(a + .08, b - .08, y + .012, y + .038, z, z + .016, BR, "lr")
        x = sg * .085; m.tube([(x, y, 1.35), (x, y - .07, 1.38), (x, y - .07, 1.85), (x, y, 1.88)], .015, "BldGold", 6)
        lx = sg * 1.42; m.box(lx - .12, lx + .12, -.16, -.02, 1.75, 2.75, BR, "b")  # lantern sconce
        for k, (r, za, zb) in enumerate(((.075, 1.85, 2.65), (.055, 1.78, 2.72))): m.box(lx - r, lx + r, -.27 + .02 * k, -.16, za, zb, "BldShadeGlow" if k == 0 else BR, "b")
        for q in (-.05, 0, .05): m.box(lx + q - .008, lx + q + .008, -.28, -.27, 1.85, 2.65, BR, "b")
        for z in (1.72, 2.68): m.box(lx - .10, lx + .10, -.29, -.16, z, z + .07, BR, "b")
    for w_, y, za, zb, mt in ((2.35, 1.30, 3.12, 3.30, "BldBronze"), (2.2, 1.18, 3.30, 3.48, "BldVitro"), (1.95, 1.02, 3.48, 3.62, "BldBronze")): m.box(-w_, w_, -y, 0, za, zb, mt, "b"); m.box(-w_ - .01, w_ + .01, -y - .012, 0, za, za + .03, BR, "b"); m.box(-w_ - .01, w_ + .01, -y - .012, 0, zb - .03, zb + .002, BR, "b")
    m.box(-2.2, 2.2, -1.14, -.16, 3.09, 3.12, BR, "t"); [m.box(-2.0 + k * .82, -1.32 + k * .82, -1.0, -.30, 3.075, 3.09, "BldFoot", "t") for k in range(5)]
    letters(m, "LANTERN", 0, -.98, 3.66, .44, "NeonAmber", w=.32, gap=.46, tube=.017); m.box(-1.7, 1.7, -1.0, -.96, 3.62, 3.655, BR); [m.bar((x, -.95, 3.62), (x, -.95, 4.02), .02, "Iron") for x in (-1.45, -.98, -.52, -.05, .42, .9, 1.35)]
    m.tube([(-1.4, -.95, 3.90), (1.4, -.95, 3.90)], .008, "Iron", 4)
    # painted wall sign high on the brick sides, over the neighbours' roofs
    for sg in (-1, 1): s = Mesh("gs"); letters(s, "HOTEL", 0, -.006, 0, 2.2, "BldGhost", w=1.15, gap=.38, t=.30); letters(s, "LANTERN", 0, -.006, 2.75, .9, "BldGhost", w=.66, gap=.45, t=.14); s.box(-3.7, 3.7, -.006, 0, 2.40, 2.48, "BldGhost", "b"); put(m, s, T(sg * hw, 6.9, 20.0, 90 * sg))
    # main roof
    bulkhead(m, 1.9, 8.2, top, 2.6, 2.4, 2.3, "BrickTan"); m.box(-3.4, -.4, 8.6, 11.2, top, top + 1.9, "BrickTan", "d"); m.box(-3.5, -.3, 8.5, 11.3, top + 1.9, top + 2.02, "BldTar")
    for k in range(9): m.box(-3.0, -.8, 8.575, 8.6, top + .5 + k * .11, top + .56 + k * .11, "BldGalv", "b")
    skylight(m, -3.2, ys + 4.3, top); skylight(m, 0, ys + 4.2, top, both=True, sz=(1.8, 3.2, .5, .5)); vents(m, [(3.9, 6.0, top, "duct"), (3.6, 3.6, top, "mush"), (2.3, 3.4, top, "pipe"), (4.1, 10.8, top, "spin")])
    return done(m, BldCast="BldSash", Brass="BldGold", BldOak="BldWalnut", BldSashCream="BldTile")


# ---------------------------------------------------------------- 5. the tenement
def garment(kind, rnd):
    """Washing, hanging from z 0 downwards, two pegs included."""
    m = Mesh("g"); mat = rnd.choice(["BldLinen", "BldLinen", "Paper", "BldDenim"])
    if kind in ("sheet", "towel"):
        w, h = (1.5, 1.05) if kind == "sheet" else (.5, .7); n = 14 if kind == "sheet" else 5; ph = rnd.uniform(0, 6)
        for f in (1, -1):
            i = len(m.v); m.v += [(-w / 2 + w * c / n, (.02 + .03 * r / 3) * math.sin(c * 1.9 + ph) + .05 * r / 3 - .004 * f, -.03 * math.sin(PI * c / n) - h * r / 3) for r in range(4) for c in range(n + 1)]
            for r in range(3):
                for c in range(n): a = i + r * (n + 1) + c; q = (a + n + 1, a + n + 2, a + 1, a); m._f(q[::f], "BldLinen" if kind == "sheet" else mat, True)
        half = w / 2 - .04
    else:
        P = {"shirt": [(-.2, 0), (-.07, 0), (0, -.05), (.07, 0), (.2, 0), (.42, -.42), (.33, -.47), (.21, -.24), (.22, -.68), (-.22, -.68), (-.21, -.24), (-.33, -.47), (-.42, -.42)],
             "trousers": [(-.2, 0), (.2, 0), (.24, -.92), (.06, -.92), (0, -.30), (-.06, -.92), (-.24, -.92)], "vest": [(-.18, 0), (-.12, 0), (-.08, -.15), (.08, -.15), (.12, 0), (.18, 0), (.16, -.2), (.2, -.62), (-.2, -.62), (-.16, -.2)],
             "dress": [(-.15, 0), (-.06, 0), (0, -.08), (.06, 0), (.15, 0), (.13, -.35), (.36, -.98), (.12, -1.02), (-.12, -.99), (-.36, -1.0), (-.13, -.35)]}[kind]
        slab(m, P, -.008, .008, {"shirt": "BldLinen", "trousers": "BldDenim", "vest": "Paper", "dress": "BldFelt"}[kind], back=True); m.v = [(x, y + .05 * math.sin(z * 4) * min(1, -z * 2), z) for x, y, z in m.v]; half = .14
    for x in (-half, half): m.box(x - .008, x + .008, -.014, .014, -.05, .03, "BldOak")
    return m


def washing(m, a, b, kinds, rnd):
    """A sagging line of washing between two points."""
    A, B = Vector(a), Vector(b); L = (B - A).length; f = lambda t: A.lerp(B, t) + Vector((0, 0, -.22 * t * (1 - t) * 4 * min(1, L / 5)))
    m.tube([f(k / 8) for k in range(9)], .007, "BldLinen", 4); rz = math.degrees(math.atan2(B.y - A.y, B.x - A.x)); ws = {"sheet": 1.62, "towel": .62, "shirt": .9, "trousers": .6, "vest": .52, "dress": .8}; tot = sum(ws[k] for k in kinds); x = (L - tot) / 2
    for k in kinds: x += ws[k] / 2; put(m, garment(k, rnd), Matrix.Translation(f(x / L)) @ T(0, 0, 0, rz, rnd.uniform(-7, 3))); x += ws[k] / 2


def coop(m, x, y, z):
    """Pigeon loft on legs, with birds."""
    s = Mesh("co"); W_, D_, H = 2.0, 1.1, 1.0
    for a in (-W_ / 2, W_ / 2 - .07):
        for b in (0, D_ - .07): s.box(a, a + .07, b, b + .07, 0, .45 + H, "BldOak", "d")
    s.box(-W_ / 2, W_ / 2, 0, D_, .42, .47, "BldOak"); s.box(-W_ / 2, W_ / 2, D_ - .03, D_, .47, .45 + H, "BldOak"); [s.box(a, a + .03, .07, D_ - .07, .47, .45 + H, "BldOak") for a in (-W_ / 2, W_ / 2 - .03)]
    for k in range(3): s.box(-W_ / 2 + .07, W_ / 2 - .07, .05, D_ - .03, .47 + .33 * k, .49 + .33 * k, "BldOak")
    for k in range(1, 5): xx = -W_ / 2 + W_ * k / 5; s.box(xx - .015, xx + .015, .03, D_ - .03, .47, .45 + H, "BldOak", "td")
    mould(s, [(-.18, .45 + H - .05), (-.18, .45 + H + .0), (D_ + .1, .45 + H + .26), (D_ + .1, .45 + H + .2)], -W_ / 2 - .1, W_ / 2 + .1, "BldTar", open_back=False)
    for bx, by, bz, r in ((-.7, .16, .49, 20), (.1, .2, .82, -60), (.55, .15, .49, 80), (.8, .16, 1.15, 0), (-.3, .07, .47, 150)):
        b = Mesh("b"); b.loft([[(px, r_ * math.cos(q), .09 + dz + r_ * math.sin(q)) for q in (2 * PI * k / 8 for k in range(8))] for px, r_, dz in ((-.15, .008, .0), (-.06, .045, 0), (.03, .052, .01), (.07, .028, .06), (.09, .03, .095), (.115, .02, .10), (.135, .004, .09))], "BldGalv"); b.box(-.01, .01, -.02, .02, 0, .06, "BldClay", "d"); put(s, b, T(bx, by, bz, r))
    put(m, s, T(x, y, z))


def tenement():
    m, rnd = Mesh("SM_Bld_Tenement"), random.Random(41); W, D, top, h = 13, 12, 21.4, 4.1; B, S = "BrickDark", "BldBrownstone"
    shell(m, W, D, top, B, 5, ["DADDCD", "CDBDRD", "DDADDD", "RDDCDA", "DBDDDD"], 7, [(-5.05, -3.55, 2.9, 5.1), (3.6, 4.4, 6.0, 6.8)], coping="BldLimeDark", lot_windows="l")
    def trim(cx, z, w, hh):
        m.box(cx - w / 2 - .12, cx + w / 2 + .12, -.10, .2, z - .12, z, S, "b"); [m.box(x - .05, x + .05, -.07, 0, z - .22, z - .12, S, "b") for x in (cx - w / 2 - .03, cx + w / 2 + .03)]
        zs, rise = z + hh - .20, .20; arch_head(m, w, zs, rise, B, B, .14); n = 9
        for k in range(n):  # brick voussoirs, stone key
            c = lambda u: Vector((cx + (u - .5) * (w + .12), zs + rise * math.sin(PI * min(1, max(0, u))) ** .8)); a, b = c((k + .06) / n), c((k + .94) / n); d = Vector((((k + .5) / n - .5) * .55, 1)).normalized(); e = .07 if k == n // 2 else 0
            slab(m, [tuple(a), tuple(b), tuple(b + d * (.26 + e)), tuple(a + d * (.26 + e))], -.035 - e * .5, .01, S if e else "BldBrickSoot")
    upper_grid = ["RDCDDA", "DLDSOD", "BDDVDC", "DDPDDR", "CDBDLD"]
    # arched windows: trim() fills each square opening down to its arch; build it at x 0, then move it to the window
    m_ = m
    def trim_at(cx, z, w, hh):
        nonlocal m
        t = Mesh("t"); m = t; trim(0, z, w, hh); m = m_; put(m_, t, T(cx, 0, 0))
    upper(m_, W, 5, 6, upper_grid, 1.1, 2.0, .72, B, rnd, trim_at, lights=(2, 1), paint="BldSashWorn"); m = m_
    for z in (7.62, 14.42): m.box(-6.5, 6.5, -.05, 0, z, z + .16, S, "b"); m.box(-6.5, 6.5, -.09, 0, z + .16, z + .22, S, "b")
    quoins(m, W, 4.45, 7.55, S)
    def star(x, z):  # cast-iron wall anchor
        slab(m, [((.17 if k % 2 == 0 else .07) * math.sin(PI * k / 5) + x, (.17 if k % 2 == 0 else .07) * math.cos(PI * k / 5) + z) for k in range(10)], -.03, 0, "BldRust"); turn(m, [(.04, .03), (.035, .06), (0, .07)], "BldRust", n=6, M=T(x, 0, z, 0, 90))
    for z in (11.35, 18.15):
        for x in (-6.15, -4.33, -2.17, 4.33, 6.15): star(x, z)
    def patch(cx, cz, rx, rz, mat):  # rebuilt brickwork toothed into the old, or a rough coat of render; kept to the piers between windows
        if mat == "BldRender":
            P = [(cx + rx * rnd.uniform(.72, 1) * math.cos(2 * PI * k / 17), cz + rz * rnd.uniform(.78, 1.05) * math.sin(2 * PI * k / 17)) for k in range(17)]
        else:
            n = int(rz * 2 / .15); R, L_ = [], []
            for k in range(n):
                z = round((cz - rz) / .075) * .075 + k * .15; a, b = (rx * rnd.uniform(.55, 1) for _ in (0, 1)); R += [(cx + a, z), (cx + a, z + .15)]; L_ += [(cx - b, z), (cx - b, z + .15)]
            P = R + L_[::-1]
        slab(m, P, -.010, 0, mat)
    for a in ((-6.23, 9.3, .20, .8, "BldBrickNew"), (-4.33, 13.0, .38, .62, "BldBrickNew"), (4.33, 9.3, .36, .55, "BldRender"), (2.17, 16.4, .36, .8, "BldBrickNew"), (-6.23, 16.2, .20, .6, "BldRender"), (4.33, 16.9, .34, .4, "BldBrickNew")): patch(*a)
    # pressed-tin cornice, one bracket long gone
    mould(m, [(y, top - .1 + q) for y, q in CORNICE], -6.52, 6.52, "BldTin"); m.box(-6.5, 6.5, -.04, 0, top - .75, top - .1, "BldTin", "b")
    for i in range(12):
        x = -6.3 + 12.6 * i / 11
        if i == 3: continue
        s = Mesh("b"); slab(s, [(0, -.5), (.05, -.45), (.10, -.25), (.08, -.05), (.14, .10), (.30, .28), (.34, .38), (.34, .46), (0, .46)], -.07, .07, "BldTin", back=True); put(m, s, T(x, 0, top - .1, -90, 0, 0) if i != 8 else T(x, 0, top - .12, -90, 7))
        if i < 11: a = x + .20; b = -6.3 + 12.6 * (i + 1) / 11 - .20; frame(m, a, b, top - .66, top - .2, .035, -.065, -.04, "BldTin")
    slab(m, [(-1.5, top + .66), (1.5, top + .66), (1.5, top + 1.15), (0, top + 1.72), (-1.5, top + 1.15)], -.16, .12, "BldTin", back=True); s = Mesh("p"); frame(s, -1.1, 1.1, top + .76, top + 1.1, .035, -.19, -.16, "BldTin"); put(m, s, T()); letters(m, "1884", 0, -.18, top + .82, .22, "BldRust", t=.04, dep=.02)
    # brownstone base with rusticated joints, stoop, grilled windows
    gw = [(-5.35, -4.05), (-3.05, -1.75), (1.75, 3.05), (4.05, 5.35)]; z0, z1 = 1.35, 3.25; s = Mesh("g"); wall(s, -6.5, 6.5, 0, h, [(a, b, z0, z1) for a, b in gw] + [(-1.0, 1.0, 0, 3.0)], S); put(m, s, T())
    xs = [(-6.5, -5.35), (-4.05, -3.05), (-1.75, -1.24), (1.24, 1.75), (3.05, 4.05), (5.35, 6.5)]
    for k in range(5):
        z = 1.35 + k * .38
        for a, b in xs: rb = (a + (.02 if a > -6.4 else 0), b - (.02 if b < 6.4 else 0)); m.box(*rb, -.045, 0, z + .012, z + .368, S, "b")
    for a, b in ((-6.5, -1.3), (1.3, 6.5)): m.box(a, b, -.10, 0, 0, .95, S, "bd"); mould(m, [(-.10, .95), (-.13, .97), (-.13, 1.04), (0, 1.12)], a, b, S)
    mould(m, [(-.05, h - .25), (-.05, h - .12), (-.12, h - .06), (-.20, h + .02), (-.20, h + .12), (0, h + .30)], -6.52, 6.52, S)
    for (a, b), c in zip(gw, "CLAV"):
        cx = (a + b) / 2; put(m, window(b - a, z1 - z0, c, rnd, .26, lights=(2, 1), paint="BldSashWorn", rev=S), T(cx, 0, z0)); m.box(a - .1, b + .1, -.15, .2, z0 - .1, z0, S, "b"); m.box(a - .08, b + .08, -.09, 0, z1, z1 + .22, S, "b")
        for k in range(8): x = a + .09 + (b - a - .18) * k / 7; m.tube([(x, -.10, z0 + .02), (x, -.10, z1 - .06)], .010, "Iron", 5)
        for z in (z0 + .12, z0 + .95, z1 - .16): m.box(a - .02, b + .02, -.115, -.085, z, z + .03, "Iron"); [m.box(x - .015, x + .015, -.10, .0, z, z + .03, "Iron") for x in (a - .01, b + .01)]
        for k in range(7): x = a + .09 + (b - a - .18) * (k + .5) / 7; m.tube([(x + .055 * math.cos(q), -.10, z0 + 1.06 + .055 * math.sin(q)) for q in (2 * PI * j / 8 for j in range(9))], .007, "Iron", 4)
    for i in range(5): m.box(-1.24, 1.24, -1.18 + i * .24, .02 if i < 4 else .62, i * .125, (i + 1) * .125, S, "d")
    fz = .625
    for sg in (-1, 1):  # stoop rails with cast newels
        x = sg * 1.12; turn(m, [(.07, 0), (.07, .08), (.035, .12), (.035, .72), (.055, .75), (.055, .80), (.03, .84), (.055, .90), (.04, .96), (0, .98)], "Iron", (x, -1.08, .12), 10)
        P = [(x, -1.08, .86), (x, -.12, 1.42), (x, .0, 1.44)]; m.tube(P, .022, "Iron", 7); m.tube([(x, -1.08, .24), (x, -.12, .80), (x, .0, .82)], .012, "Iron", 5)
        for k in range(1, 9): y = -1.08 + k * .118; z = .24 + (y + 1.08) * .583; m.tube([(x, y, z), (x, y, z + .62)], .008, "Iron", 4)
        a, b = sorted((sg * 1.0, sg * 1.24)); m.box(a, b, -.14, .3, .625, 2.95, S, "bd"); m.box(a - .02, b + .02, -.18, .1, .625, .95, S, "b"); s = Mesh("b"); slab(s, [(0, -.42), (.08, -.36), (.13, -.12), (.26, 0), (.26, .10), (0, .10)], -.09, .09, S, back=True); put(m, s, T((a + b) / 2, -.13, 2.92, -90))
    mould(m, [(-.10, 2.98), (-.40, 3.02), (-.46, 3.10), (-.46, 3.17), (.0, 3.34)], -1.42, 1.42, S)
    reveal(m, -1.0, 1.0, fz, 3.0, .62, S, floor=False); frame(m, -1.0, 1.0, fz, 3.0, .10, .46, .56, "BldDoorWorn"); m.box(-.9, .9, .46, .56, 2.52, 2.60, "BldDoorWorn", "lr"); m.box(-.9, .9, .50, .52, 2.60, 2.90, "BldPrism", "lrtd"); letters(m, "88", -.52, .49, 2.64, .20, "BldGold", w=.11, t=.03, dep=.01)
    for sg in (-1, 1): a, b = sorted((sg * .9, sg * .008)); door_leaf(m, a, b, fz, 2.52, .48, "BldDoorWorn", .95, "BldRust", hand=-sg); m.face([(a, .62, 1.6), (b, .62, 1.6), (b, .62, 2.5), (a, .62, 2.5)], "BldBlindLit"); drape(m, a + .08, b - .08, 1.62, 2.44, .56, "BldDrapeLit", 5, .02); m.box((a + b) / 2 - .012, (a + b) / 2 + .012, .485, .52, 1.69, 2.41, "BldDoorWorn"); m.box(a + .1, b - .1, .487, .518, 2.12, 2.144, "BldDoorWorn")
    pendant(m, 0, .15, 3.0, 2.72, .11); m.box(1.02, 1.14, -.155, -.14, 1.55, 1.95, "Brass", "b"); [m.box(1.045, 1.075, -.165, -.155, 1.58 + k * .07, 1.61 + k * .07, "BldBake", "b") for k in range(5)]
    # sloping cellar doors, standpipe, coal hole, milk bottles
    s = Mesh("cd"); slab(s, [(0, 0), (1.0, 0), (1.0, .28), (0, .62)], -.62, .62, S, back=True); put(m, s, T(4.7, 0, 0, -90)); ang = math.degrees(math.atan2(.34, 1.0))
    for sg in (-1, 1):
        s = Mesh("l"); a, b = sorted((sg * .56, sg * .01)); s.box(a, b, -.98, -.02, 0, .03, "BldTin", "d"); [s.box(a + .04, b - .04, y, y + .05, .03, .042, "BldTin", "d") for y in (-.9, -.5, -.14)]; s.tube([(sg * .10, -.75, .03), (sg * .10, -.75, .07), (sg * .10, -.62, .07), (sg * .10, -.62, .03)], .010, "Iron", 5); put(m, s, T(4.7, 0, .625, 0, ang))
    m.tube([(-6.2, -.16, 0), (-6.2, -.16, .75)], .05, "BldRust", 8); [m.tube([(-6.2, -.16, .72), (-6.2 + sg * .13, -.24, .74)], .045, "Brass", 8) for sg in (-1, 1)]
    for x in (-3.0, -2.86): turn(m, [(.035, 0), (.035, .12), (.018, .17), (.02, .21), (0, .21)], "BldChina", (x + .1, -.10, z0), 8)
    cxs = [-6.5 + 13 / 6 * (b + .5) for b in range(6)]
    for b, f in ((0, 1), (5, 2), (1, 3)):  # window boxes gone wild
        x, z = cxs[b], 4.4 + f * 3.4 + .72; m.box(x - .45, x + .45, -.30, -.10, z - .02, z + .16, "BldOak"); [m.box(x + q - .02, x + q + .02, -.26, 0, z - .1, z - .02, "Iron") for q in (-.35, .35)]
        for k in range(16): a, q = rnd.uniform(-.4, .4), rnd.uniform(.10, .32); s = Mesh("l"); [s.face([(-.035, 0, 0), (.035, 0, 0), (.02, -.05, q), (-.02, -.05, q)][::g], "BldLeaf") for g in (1, -1)]; put(m, s, T(x + a, -.2, z + .15, rnd.uniform(0, 360), rnd.uniform(-15, 35)))
    escape(m, 1.083, 2.28, 4.4, 3.4, 5, (-1.65, 1.4))
    for z, kinds, a, b in ((9.45, ["shirt", "vest", "sheet", "trousers"], (-6.25, -.62), (-1.2, -.62)), (12.95, ["towel", "trousers", "shirt"], (3.36, -.62), (6.25, -.62)), (16.35, ["dress", "sheet", "towel", "shirt"], (-6.25, -.62), (-1.2, -.62))):
        washing(m, (*a, z), (*b, z), kinds, rnd); x = a[0] if a[0] < -5 else b[0]; m.bar((x, 0, z), (x, -.66, z), .03, "Iron"); m.bar((x, 0, z - .35), (x, -.45, z), .02, "Iron"); x = b[0] if b[0] < 0 else a[0]; m.box(x - .02, x + .02, -.64, -.60, z - .46, z + .03, "Iron")
    s = Mesh("gs"); letters(s, "COAL & ICE", 0, -.006, 0, 1.35, "BldGhost", w=.62, gap=.4, t=.20); letters(s, "PORT SORROW", 0, -.006, 1.95, .8, "BldGhost", w=.46, gap=.42, t=.12); s.box(-3.8, 3.8, -.006, 0, 1.60, 1.68, "BldGhost", "b"); put(m, s, T(6.5, 6.2, 16.5, 90))
    # roof life
    bulkhead(m, 0, 7.2, top, 2.4, 2.2, 2.3, B); chimney(m, -5.3, 8.6, top, .9, .9, 2.2, B); chimney(m, 5.4, 9.6, top, .7, 1.4, 1.9, B, 1); chimney(m, 2.6, 11.2, top, 1.5, .6, 1.5, "BldBrickSoot", 3)
    skylight(m, -4.3, 4.0, top); hatch(m, 4.0, 6.4, top); coop(m, 3.6, 2.6, top); vents(m, [(-5.6, 1.8, top, "pipe"), (-2.0, 1.6, top, "pipe"), (5.6, 5.0, top, "mush"), (-2.2, 9.6, top, "spin")])
    for x in (-3.0, 1.6): m.tube([(x, 6.2, top), (x, 6.2, top + 2.0)], .035, "BldOak", 6); m.box(x - .05, x + .05, 5.6, 6.8, top + 1.9, top + 1.97, "BldOak"); m.box(x - .18, x + .18, 6.02, 6.38, top, top + .14, "BldLimeDark", "d")
    washing(m, (-3.0, 5.7, top + 1.9), (1.6, 5.7, top + 1.9), ["sheet", "sheet", "shirt"], rnd); washing(m, (-3.0, 6.7, top + 1.9), (1.6, 6.7, top + 1.9), ["vest", "trousers", "towel", "dress"], rnd); aerial(m, (-5.8, 11.0, top), (1.2, 11.2, top))
    turn(m, [(.30, 0), (.33, .3), (.33, .55), (.30, .85), (.27, .85), (.27, .70)], "BldOak", (5.7, 3.2, top), 12); turn(m, [(.335, .2), (.345, .22), (.335, .26)], "Iron", (5.7, 3.2, top), 12)
    return done(m, BldCast="BldSash", Brass="BldGold", BldBake="BldWalnut", BldChina="BldLinen", BldSashCream="BldLinen")


ROOF_ENTRIES = {"SM_Bld_Pawnshop": {"leaf": (1.2, 3.4, 15.42), "lid": (-2.4, 4.5, 15.06)}, "SM_Bld_VelvetHour": {"leaf": (-3.9, 4.1, 18.82)},
                "SM_Bld_Cafe": {"leaf": (2.5, 6.5, 18.82), "lid": (-3.0, 4.1, 18.46)}, "SM_Bld_Hotel": {"leaf": (-3.2, 5.6, 25.62)}, "SM_Bld_Tenement": {"leaf": (-4.3, 4.0, 22.22), "lid": (4.0, 6.9, 21.86)}}


def assets():
    return [pawnshop(), velvet_hour(), hotel(), cafe(), tenement(), skylight_leaf(), hatch_lid()]
