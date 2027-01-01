"""Guns, gloved hands, masks and job gear of the 1952 crew. Drawn in millimetres with the toolkit of gadgets.py.
A gun is drawn from its right side: x toward the muzzle, y up, z to the right, bore on y = 0, trigger near x = 0.
Every moving part is its own object with its own pivot; `clips` moves them together with the hands that hold them."""
import math
import random
import bmesh
import bpy
import numpy as np
from mathutils import Matrix, Vector as V
from mathutils.bvhtree import BVHTree
from kit import gadgets as g
from kit import characters as c
from kit.gadgets import cable, T, RX, RY, RZ, SC, GUN, TAU, ball, box, circ, cr, dome, drop, ext, fil, flute, helix, lathe, loft, rect, sweep, torus
from nr_mesh import MATS, material

MATS.update({
    "G_Park": (None, (0.060, 0.064, 0.066), 0.52, 0.85, 0), "G_ParkWorn": (None, (0.22, 0.225, 0.23), 0.36, 1, 0),
    "G_Hull": (None, (0.30, 0.016, 0.012), 0.48, 0, 0), "G_Lens": (None, (0.03, 0.055, 0.075), 0.05, 0.6, 0),
    "G_SteelWorn": (None, (.52, .53, .55), .25, 1, 0),
    "A_CanvasFelt": (None, (0.085, 0.066, 0.047), .94, 0, 0), "A_Glove": (None, (0.020, 0.0165, 0.0175), 0.58, 0, 0), "A_GloveSeam": (None, (0.120, 0.085, 0.052), 0.7, 0, 0), "A_GloveWorn": (None, (0.040, 0.033, 0.031), 0.64, 0, 0),
    "A_Coat": (None, (0.026, 0.032, 0.042), 0.88, 0, 0), "A_CoatTrim": (None, (0.018, 0.022, 0.030), 0.85, 0, 0), "A_Shirt": (None, (0.36, 0.34, 0.30), 0.82, 0, 0),
    "A_Tin": (None, (0.48, 0.44, 0.35), 0.36, 0.25, 0), "A_TinRim": (None, (0.30, 0.30, 0.29), 0.34, 1, 0), "A_Rust": (None, (0.13, 0.052, 0.020), 0.8, 0.2, 0),
    "A_Heron": (None, (0.200, 0.245, 0.255), 0.34, 0.25, 0), "A_HeronDark": (None, (0.013, 0.022, 0.034), 0.34, 0.2, 0), "A_HeronBill": (None, (0.42, 0.185, 0.026), 0.32, 0.25, 0),
    "A_Moon": (None, (0.50, 0.47, 0.37), 0.30, 0.3, 0), "A_MoonBlue": (None, (0.016, 0.030, 0.072), 0.32, 0.2, 0), "A_MoonShade": (None, (0.23, 0.225, 0.21), 0.38, 0.3, 0),
    "A_Furnace": (None, (0.055, 0.046, 0.042), 0.46, 0.7, 0), "A_FurnaceRed": (None, (0.26, 0.020, 0.010), 0.34, 0.2, 0), "A_Ember": (None, (0.62, 0.17, 0.018), 0.35, 0.1, 0.5),
    "A_Clock": (None, (0.47, 0.42, 0.30), 0.32, 0.2, 0), "A_ClockInk": (None, (0.010, 0.011, 0.016), 0.4, 0, 0), "A_ClockBrass": (None, (0.42, 0.25, 0.075), 0.34, 1, 0), "A_ClockRed": (None, (0.26, 0.012, 0.012), 0.36, 0, 0),
    "A_Strap": (None, (0.030, 0.014, 0.008), 0.6, 0, 0), "A_Canvas": (None, (0.115, 0.098, 0.062), 0.94, 0, 0), "A_CanvasDark": (None, (0.060, 0.050, 0.032), 0.94, 0, 0),
    "A_Fur": (None, (0.070, 0.034, 0.017), 0.95, 0, 0), "A_Rope": (None, (0.24, 0.165, 0.085), 0.92, 0, 0), "A_Drill": (None, (0.045, 0.105, 0.085), 0.36, 0.2, 0), "A_DrillWorn": (None, (0.23, 0.25, 0.25), 0.36, 0.9, 0),
    "A_Cross": (None, (0.38, 0.018, 0.018), 0.45, 0, 0), "A_Olive": (None, (0.045, 0.052, 0.026), 0.62, 0.2, 0), "A_OliveWorn": (None, (0.15, 0.15, 0.12), 0.45, 0.8, 0), "A_Crate": ("Wood", (1.10, 1.02, 1.0), 1, 0, 0), "A_Hide": (None, (0.058, 0.025, 0.013), 0.46, 0, 0),
    "A_RoadWhite": (None, (0.46, 0.44, 0.38), 0.5, 0, 0), "A_RoadRed": (None, (0.30, 0.018, 0.014), 0.5, 0, 0), "A_Shutter": (None, (0.115, 0.125, 0.130), 0.42, 0.8, 0),
})


# ------------------------------------------------------------------------------------------------------- pieces
def AX(x, y=0, z=0):
    """Local z runs toward the muzzle from (x, y, z)."""
    return T(x, y, z) @ RY(90)


def hull(rows, k=5):
    """Bar along x through sections (x, width, top, bottom, top radius, bottom radius)."""
    out = []
    for x, w, yt, yb, rt, rb in rows:
        h = w / 2; rt, rb = min(rt, h * .999, (yt - yb) * .499), min(rb, h * .999, (yt - yb) * .499); q = []
        for sy, sz, r, cy in ((1, 1, rt, yt - rt), (1, -1, rt, yt - rt), (-1, -1, rb, yb + rb), (-1, 1, rb, yb + rb)):
            for i in range(k + 1):
                a = math.pi / 2 * i / k; u, v = (math.sin(a), math.cos(a)) if sy * sz > 0 else (math.cos(a), math.sin(a))
                u, v = (math.cos(a), math.sin(a)) if (sy, sz) in ((1, -1), (-1, 1)) else (math.sin(a), math.cos(a))
                q.append((x, cy + sy * r * u, sz * (h - r + r * v)))
        out.append(q)
    return loft(out)


def oval(x, cy, hh, hw, n=28, e=2.3, cz=0, lean=0.0):
    """One section of a stock: centre height, half height, half width."""
    f = lambda t, p: math.copysign(abs(t) ** (2 / e), t) * p
    return [(x + lean * f(math.cos(TAU * i / n), hh), cy + f(math.cos(TAU * i / n), hh), cz + f(math.sin(TAU * i / n), hw)) for i in range(n)]


def stock(rows, n=30, e=2.25, k=4):
    """Rows (x, top, bottom, half width) from the wrist to the butt."""
    return loft([oval(x, (t + b) / 2, (t - b) / 2, w, n, e) for x, t, b, w in curve(rows, k)])


def curve(rows, n):
    """Smooth stock or grip: Catmull-Rom through rows of numbers."""
    m, R = len(rows[0]), []
    for i in range(len(rows) - 1):
        a, b, d, e = (rows[max(0, min(len(rows) - 1, i + j))] for j in (-1, 0, 1, 2))
        for s in range(n):
            t = s / n; R.append([.5 * (2 * b[q] + (d[q] - a[q]) * t + (2 * a[q] - 5 * b[q] + 4 * d[q] - e[q]) * t * t + (3 * b[q] - a[q] - 3 * d[q] + e[q]) * t ** 3) for q in range(m)])
    return R + [list(rows[-1])]


class Part(g.Prop):
    """A Prop whose pieces are placed by the drawing matrix."""
    def __init__(self, name, frame=GUN):
        super().__init__(name); self.G = frame

    def add(self, geo, mat, M=None, *a, **k):
        M = M or Matrix.Identity(4)
        if k.get("cuts"): k["cuts"] = [(q, M.inverted() @ (m or Matrix.Identity(4))) for q, m in k["cuts"]]   # cutters are drawn in the gun's space too
        super().add(geo, mat, self.G @ M, *a, **k)


class Gun:
    def __init__(self, name):
        self.name, self.parts, self.piv, self.par, self.sock = name, {}, {}, {}, {}

    def part(self, n, piv=(0, 0, 0), par=None):
        if n not in self.parts:
            self.parts[n], self.piv[n], self.par[n] = Part(f"SM_{self.name}_{n}"), GUN @ (V(piv) * .001), par
        return self.parts[n]

    def build(self):
        """-> {part: object}, vertices still in gun space."""
        self.obj = {n: p.finish(False) if isinstance(p, g.Prop) else p for n, p in self.parts.items()}
        return self


def guard_bow(p, pts, mat, edge, w=9.5, t=3):
    q = cr(pts, 5); p.add(sweep([(*a, 0) for a in q], fil([(-t / 2, -w / 2), (t / 2, -w / 2), (t / 2, w / 2), (-t / 2, w / 2)], .9, 2), up=(0, 0, 1)), mat, None, sharp=50)
    for s in (-1, 1): p.add(sweep([(*a, s * w / 2) for a in q[2:-2]], .42, 4), edge)


def trigger(G, x, y, L=24, mat="G_Steel"):
    p = G.part("trigger", (x, y + 4, 0))
    p.add(sweep([(*q, 0) for q in cr([(x + 1, y + 4), (x - .5, y - L * .35), (x + .6, y - L * .7), (x + 5, y - L)], 5)], fil([(-2.4, -3.8), (2.4, -3.8), (2.4, 3.8), (-2.4, 3.8)], 1.2, 2), up=(0, 0, 1), scale=lambda t: 1.12 - .36 * t), mat, None, sharp=50)


def shell12(p, M, spent=False):
    """Twelve gauge: waxed red paper on a brass head. Origin at the rim, pointing along local z."""
    p.add(lathe(fil([(0, 0), (11.1, 0), (11.1, 1.6), (10.2, 2.1), (10.2, 15.5), (9.9, 16.2), (0, 16.2)], .5, 1), 24), "G_Brass", M, sharp=40)
    for z in (6.5, 8.6): p.add(torus(10.15, .35, 24, 4, z), "G_BrassOld", M)
    p.add(lathe([(9.75, 15), (9.75, 58), (9.2, 60.2), (8.3, 60.6), (7.6, 58.6), (0, 58.2)] if not spent else [(9.75, 15), (9.75, 66), (8.7, 66.4), (8.6, 22), (0, 22)], 22), "G_Hull", M, sharp=50)
    p.add(lathe([(0, -.05), (3.1, -.05), (3.0, -.3), (0, -.35)], 14), "G_Copper", M)
    p.add(([(9.82 * math.cos(a), 9.82 * math.sin(a), z) for z in (31, 40) for a in np.linspace(.4, 2.2, 7)], [(i, i + 1, i + 8, i + 7) for i in range(6)]), "G_Ink", M, flat=True)


def cartridge(p, M, r=5.8, L=23, tip=9.5, neck=None, lead="G_Copper"):
    """Brass case on local z with an extractor groove; neck = (radius, start) for a bottleneck."""
    prof = [(0, 0), (r * .92, 0), (r, .7), (r, 1.6), (r * .84, 2.2), (r * .84, 3), (r * .98, 3.8)] + ([(r * .94, neck[1]), (neck[0], neck[1] + 5), (neck[0], L)] if neck else [(r * .96, L)])
    p.add(lathe(prof + [(0, L)], 18), "G_Brass", M, sharp=38); p.add(lathe([(0, -.05), (r * .4, -.05), (r * .36, -.2), (0, -.2)], 10), "G_Copper", M); q = neck[0] if neck else r * .93
    if tip: p.add(lathe([(0, L - 1), (q * .97, L - 1), (q * .95, L + tip * .30), (q * .74, L + tip * .66), (q * .38, L + tip * .93), (0, L + tip)], 16), lead, M, sharp=70)


def case(p, M, r, L, neck=None):
    """A fired case: open in front and black inside, no bullet. neck: radius of a bottleneck."""
    n = neck or r * .96; prof = [(0, 0), (r * .92, 0), (r, .7), (r, 1.6), (r * .84, 2.2), (r * .84, 3), (r * .98, 3.8)] + ([(r * .94, L * .72), (n, L * .80)] if neck else []) + [(n, L), (n * .82, L), (n * .82, L * .5), (0, L * .5)]
    p.add(lathe(prof, 20), "G_Brass", M, sharp=38); p.add(lathe([(0, L * .5 + .1), (n * .81, L * .5 + .1), (n * .81, L * .5 + .4), (0, L * .5 + .4)], 14), "G_Void", M); p.add(lathe([(0, -.05), (r * .4, -.05), (r * .36, -.2), (0, -.2)], 10), "G_Copper", M)


# ------------------------------------------------------------------------------------------------ 0 the Alderman
def alderman():
    """The revolver of gadgets.py, taken apart: its pieces are sorted into nodes by where they stand in the drawing."""
    G, calls = Gun("Alderman"), []
    class Tap(g.Prop):
        def add(self, geo, mat, M=None, *a, **k): calls.append((self.name, geo, mat, M, a, k))
        def finish(self, ground=True): return None
    keep, g.Prop = g.Prop, Tap
    try: g.revolver()
    finally: g.Prop = keep
    up = T(0, 0, -g.GUN_UP); inv = GUN.inverted()
    cy = (g.CYL[0], g.CYL[1], 0); cr_piv = (50, -29, 0); G.part("body"); G.part("crane", cr_piv); G.part("cylinder", cy, "crane"); G.part("rounds", cy, "cylinder"); G.part("tips", cy, "rounds"); G.part("hammer", (-12, -6, 0)); G.part("trigger", (16, -39, 0)); G.part("ejector", (106, g.CYL[1], 0), "crane")
    for name, geo, mat, M, a, k in calls:
        if name == "SM_Revolver":
            D = inv @ up @ (M or Matrix.Identity(4)); P = [D @ V(q) for q in geo[0]]; lo = [min(q[i] for q in P) for i in range(3)]; hi = [max(q[i] for q in P) for i in range(3)]
            to = "hammer" if (mat in ("G_Steel", "G_SteelDark") and hi[0] < -3 and lo[1] > -13 and hi[1] > 15) else "trigger" if (mat == "G_Steel" and lo[0] > 8 and hi[0] < 24 and lo[1] < -58) else "crane" if (lo[0] > 42 and hi[0] < 60 and lo[1] < -34 and hi[1] < 0) or (mat == "G_Steel" and abs(hi[0] - 44.5) < .2) else "ejector" if (mat == "G_Steel" and lo[0] > 105) else "body"
        else:
            D = inv @ T(cy[0] * 0, 0, 0) @ (M or Matrix.Identity(4)); D = T(*cy) @ D; to = "rounds" if mat in ("G_Brass", "G_Copper") else "tips" if mat == "G_SteelDark" else "cylinder"
            if to == "tips": G.parts["rounds"].add(lathe([(0, -19), (4.74, -19), (4.74, 8), (4.0, 8), (4.0, -5), (0, -5)], 20), "G_Brass", GUN @ D); G.parts["rounds"].add(lathe([(0, -4.9), (3.95, -4.9), (3.95, -4.6), (0, -4.6)], 12), "G_Void", GUN @ D)   # the case: what flies out after the shot has no bullet any more
        g.Prop.add(G.parts[to], geo, mat, GUN @ D, *a, **k)
    p = G.part("shell", (0, 0, 0)); cartridge(p, AX(0), 4.8, 28, 0)
    p = G.part("loader", (0, 0, 0))                                          # six rounds on a brass star for the reload
    for i in range(6): cartridge(p, AX(0) @ RZ(60 * i) @ T(12.2, 0, 0), 4.8, 28, 9)
    p.add(lathe(fil([(0, -9), (17.5, -9), (17.5, 1.2), (0, 1.2)], 1.5, 2), 28), "G_BrassOld", AX(0), .4, 1, "G_Brass"); p.add(flute([(0, -21, 0), (6.4, -21, 0), (7.4, -19, 1), (7.4, -10, 1), (0, -10, 0)], 14, .7, 2, [0, 1]), "G_BrassOld", AX(0), sharp=30)
    G.sock = dict(muzzle=(141.5, 0, 0), eject=(2, -12, -22), sight=(135, 18.6, 0), rear=(-6, 18.6, 0), eye=-385)
    return G.build()


# ------------------------------------------------------------------------------------------- 1 the Harbor pump gun
def harbor():
    G = Gun("Harbor"); b = G.part("body")
    port = (hull([(38, 60, 12, -14, 3, 3), (116, 60, 12, -14, 3, 3)], 2), T(0, 0, 24)); hollow = (hull([(18, 25, 15, -30, 4, 4), (141, 25, 15, -30, 4, 4)], 2), None); load = (hull([(14, 23, -20, -80, 4, 4), (104, 23, -20, -80, 4, 4)], 2), None)
    rec = [(-64, 24, 2, -38, 10, 8), (-60, 29, 9, -43, 12, 6), (-44, 33, 17, -47, 14, 5), (-20, 34.5, 20.5, -48, 15, 5), (30, 35, 21, -48, 15, 5), (138, 35, 21, -47, 15, 5), (146, 34, 20, -46.5, 14.5, 5), (150, 31, 18, -45, 13, 5)]
    b.add(hull(rec), "G_Blued", None, .5, 1, "G_BluedWorn", cuts=[hollow, port, load], cutmat="G_SteelDark", sharp=34, limit=40)
    for s in (-1, 1):                                                       # stepped deco lines and the harbour mark
        for i in range(3): b.add(ext(rect(30 - i * 7, 1.1, .5, 2), .5, 0), "G_BluedWorn", T(-22 + i * 2.5, 9 - i * 3.2, s * 17.15) @ (RY(180) if s < 0 else T()))
        W = T(-22, -26, s * 17.35) @ (RY(180) if s < 0 else T()); b.add(torus(12.5, .5, 30, 4), "G_BluedWorn", W); b.add(torus(10.8, .3, 30, 4), "G_BluedWorn", W)
        for i in range(3): b.add(sweep([(x, -4 + i * 3.6 + 1.2 * math.sin(x * .9 + i), 0) for x in np.linspace(-9.3 + abs(i - 1) * .8, 9.3 - abs(i - 1) * .8, 14)], .42, 4), "G_BluedWorn", W)
        for x, y in ((-50, -30), (8, -40), (132, -38)): b.screw(2.6, T(x, y, s * 17.3) @ (RY(180) if s < 0 else T()), "G_BluedWorn")
    b.text("HARBOR", 5.2, "G_BluedWorn", T(66, -21, -17.35) @ RY(180), .25, sx=.9); b.text("MERIDIAN ARMS   PORT SORROW", 2.5, "G_BluedWorn", T(66, -29, -17.35) @ RY(180), .2)
    # barrel and bore, bead, clamp, magazine tube
    b.add(lathe([(9.3, 489), (9.3, 380), (0, 379.9), (0, 0), (15, 0), (15, 10), (13.6, 16), (12.4, 60), (11.4, 200), (11.0, 470), (11.4, 486), (11.4, 490.4), (10.6, 491), (9.9, 490.6)], -34), "G_Blued", AX(148), sharp=40)
    b.add(torus(10.5, .75, 34, 5, 490.6), "G_BluedWorn", AX(148))
    b.add(ext([(612, 9), (640, 9), (635, 30.5), (626, 30.5), (620, 21)], 3.8, -1.9), "G_Blued", None, .6, 2, "G_BluedWorn"); b.add(ball(2.5, 12, 8), "G_Brass", T(630, 32.0, 0)) # tall front post and a ring behind, so the hand on the wrist of the stock stays under the line of sight
    b.add(hull([(-30, 11, 27, 18, 2, 2), (-12, 11, 24, 18, 2, 2)], 3), "G_Blued", None, .5, 1, "G_BluedWorn"); b.add(torus(7.2, 1.25, 34, 8), "G_BluedWorn", AX(-21, 34.5)); b.screw(1.9, T(-21, 22, 5.6), "G_BluedWorn")
    b.add(lathe([(0, 0), (13.2, 0), (13.2, 366), (0, 366)], 30), "G_Blued", AX(148, -29.5))
    b.add(flute([(0, 0, 0), (14.4, 0, 0), (14.9, 1.5, 1), (14.9, 20, 1), (13.4, 25, 0), (8, 28, 0), (6.6, 31, 0), (0, 31.5, 0)], 22, .8, 2, [0, 1]), "G_BluedWorn", AX(512, -29.5), sharp=32)
    b.add(ext([(-14.6 * math.sin(a) , 14.6 * math.cos(a)) for a in np.linspace(-2.2, 2.2, 22)] + [(-16.4 * math.sin(a), -29.5 - 16.4 * math.cos(a)) for a in np.linspace(-2.2, 2.2, 22)][::1], 11, -5.5), "G_Blued", T(492, 0, 0) @ RY(90) @ RZ(0), .8, 1, "G_BluedWorn", limit=50)
    b.screw(3, T(492, -14.6, 11.4), "G_Steel"); b.add(torus(6, 1.5, 18, 6), "G_Steel", T(497, -50, 0) @ RY(90) @ RX(0)); b.add(lathe([(0, 0), (3.2, 0), (2.6, 5), (0, 5)], 12), "G_Steel", T(497, -43.5, 0) @ RX(90))
    # guard and trigger
    b.add(hull([(-50, 17, -44, -52, 3, 3), (62, 17, -44, -51, 3, 3)], 3), "G_Blued", None, .5, 1, "G_BluedWorn")
    guard_bow(b, [(44, -50), (45, -60), (38, -76), (22, -83), (2, -83), (-16, -77), (-28, -64), (-40, -53)], "G_Blued", "G_BluedWorn")
    trigger(G, 6, -51, 25); b.add(lathe(fil([(0, 0), (4.4, 0), (4.4, 6), (3.4, 7), (0, 7)], .5, 1), 16), "G_Red", T(33, -47.5, 8) @ T(), .2)
    # walnut stock with a semi pistol grip, rubber pad
    b.add(stock([(-57, 1, -36, 13.2), (-72, -5, -47, 14.6), (-90, -13, -60, 15.4), (-108, -21, -72, 15.8), (-124, -25, -79, 16), (-138, -26, -80, 16.4), (-152, -26, -81, 17.2), (-180, -26, -90, 18.8), (-250, -27, -119, 20.6), (-320, -28, -143, 20.8), (-388, -30, -162, 20.0)]), "G_Walnut", None, sharp=60)
    b.add(loft([oval(x, -96, h, w, 30, 2.3) for x, h, w in ((-387, 65.6, 19.8), (-389, 66.4, 20.4), (-391, 66.4, 20.4))]), "G_White", None, sharp=50)
    b.add(loft([oval(x, -96.5, h, w, 30, 2.3) for x, h, w in ((-391, 66.2, 20.2), (-405, 66.6, 20.6), (-409, 65.4, 19.6), (-410.5, 62, 16.6))]), "G_Rubber", None, sharp=50)
    for i in range(6): b.add(box(5.5, 42, 5, 0, 0, 0), "G_Void", T(-400, -138 + i * 16.6, 0) @ RX(90) @ T(0, 0, -2.5))
    b.add(lathe([(0, 0), (5, 0), (4.2, 1.6), (0, 2)], 16), "G_Steel", T(-330, -141, 0) @ RX(90)); b.add(torus(6, 1.5, 18, 6), "G_Steel", T(-330, -147, 0) @ RY(90))
    # sliding wood, action bars
    s = G.part("slide"); prof, x = [(0, 0), (15, 0), (18.6, 3)], 6
    while x < 142: prof += [(21.4, x + 1.2), (22.2, x + 3.6), (21.8, x + 6.4), (19.2, x + 8.2)]; x += 9.2
    s.add(lathe(prof + [(21.4, 148), (20.6, 153), (17, 156), (0, 156)], -36), "G_Walnut", AX(268, -28.5) @ SC(1, 1.0, 1), sharp=62)
    s.add(lathe([(13.4, -3), (16.6, -3), (16.6, .5), (13.4, .5)], 26, True), "G_BluedWorn", AX(268, -29.5)); s.add(lathe([(13.4, 155.5), (16.4, 155.5), (16.4, 159), (13.4, 159)], 26, True), "G_BluedWorn", AX(268, -29.5))
    for z in (-14.8, 14.8): s.add(hull([(100, 2.6, -21, -31, .6, .6), (272, 2.6, -21, -31, .6, .6)], 2), "G_Steel", T(0, 0, z), .3, 1)
    # bolt in the port, lifter below, shells
    k = G.part("bolt"); k.add(lathe(fil([(0, 0), (11.2, 0), (11.2, 96), (8.6, 100), (0, 100)], .8, 1), 26), "G_Steel", AX(26), .3, 1)
    k.add(hull([(66, 5, 5, -5, 1, 1), (124, 5, 4, -4, 1, 1)], 2), "G_SteelDark", T(0, 0, 10.2), .4, 1); k.add(hull([(34, 6, 3.5, -3.5, 1, 1), (52, 6, 3.5, -3.5, 1, 1)], 2), "G_SteelDark", T(0, 0, 9.8), .4, 1)
    l = G.part("lifter", (16, -38, 0)); l.add(hull([(16, 20, -37, -41, 1, 1), (100, 20, -36, -40, 1, 1)], 2), "G_Steel", None, .5, 1)
    shell12(G.part("shell"), AX(0)); shell12(G.part("spent"), AX(0), True)
    G.sock = dict(muzzle=(640, 0, 0), eject=(76, 0, 20), sight=(630, 34.5, 0), rear=(-21, 34.5, 0), eye=-99) # cheek on the stock: the grip hand is beside the eye and never in front of the ring
    return G.build()


# ------------------------------------------------------------------------------------ 2 the Riveter submachine gun
def riveter():
    G = Gun("Riveter"); b = G.part("body")
    slot = (hull([(14, 12, 4, -4, 3, 3), (132, 12, 4, -4, 3, 3)], 3), T(0, 3, -22)); port = (hull([(52, 26, 11, -9, 4, 4), (112, 26, 11, -9, 4, 4)], 3), T(0, 9, 21)); inner = (lathe([(0, 0), (16.5, 0), (16.5, 262), (0, 262)], 26), AX(-118))
    b.add(lathe(fil([(0, 0), (21.5, 0, 2), (21.5, 278), (0, 278)], 1, 1), -44), "G_Park", AX(-130), cuts=[inner, slot, port], cutmat="G_SteelDark", sharp=36)
    b.add(lathe([(21.4, -4), (23.6, -4), (23.6, 9), (21.4, 9)], -44, True), "G_Park", AX(140), .5, 1, "G_ParkWorn"); b.add(flute([(0, -15, 0), (20, -15, 0), (23, -12, 1), (23, -1, 1), (0, -1, 0)], 26, 1.0, 2, [0, 1]), "G_Park", AX(-130), sharp=30)
    # folded sheet housing with the rows of rivets that gave the gun its name
    b.add(hull([(-112, 27, -12, -44, 2, 5), (-104, 30, -10, -47, 2, 5), (118, 30, -10, -47, 2, 5), (124, 28, -12, -45, 2, 5)], 4), "G_Park", None, .6, 1, "G_ParkWorn", limit=40)
    for s in (-1, 1):
        for x in range(-98, 118, 18): b.rivet(2.5, T(x, -41, s * 14.8) @ (RY(180) if s < 0 else T()), "G_ParkWorn", 10); b.rivet(1.9, T(x + 9, -21.5, s * 14.9) @ (RY(180) if s < 0 else T()), "G_ParkWorn", 8) if abs(x + 9 - 84) > 26 else None
    b.text("RIVETER", 6, "G_ParkWorn", T(-42, -34.5, -15) @ RY(180), .25, sx=.95); b.text("CAL .45   PORT SORROW", 2.4, "G_ParkWorn", T(-42, -29, -15) @ RY(180), .2)
    b.add(lathe(fil([(0, 0), (5.2, 0), (5.2, 3.2), (4, 4), (0, 4)], .4, 1), 18), "G_Steel", T(18, -34, -14.8) @ RY(180)); b.add(hull([(16, 3, 2, -2, .8, .8), (34, 3, 1.4, -1.4, .8, .8)], 2), "G_Steel", T(0, -34, -18) @ T(0, 0, 0), .3)
    # jacket with oblong windows, barrel, slanted brake
    cuts = [(hull([(182 + i * 31 + (j % 2) * 15.5, 40, 4.6, -4.6, 4.5, 4.5), (199 + i * 31 + (j % 2) * 15.5, 40, 4.6, -4.6, 4.5, 4.5)], 3), RX(60 * j) @ T(0, 0, 20)) for j in range(6) for i in range(5 - (j % 2))] + [(lathe([(0, -1), (15.4, -1), (15.4, 210), (0, 210)], 24), AX(148))]
    b.add(lathe(fil([(0, 0), (18.6, 0), (18.6, 178, 1), (17.4, 182, 1), (17.4, 206, 1.5), (0, 206)], 1, 1), -40), "G_Park", AX(148), cuts=cuts, cutmat="G_ParkWorn", sharp=34)
    b.add(lathe([(5.9, 222), (5.9, 120), (0, 119.9), (0, 0), (10.6, 0), (9.6, 60), (9.0, 206), (11.8, 206.5), (11.8, 222), (10.8, 223), (6.8, 223)], -26), "G_Blued", AX(148), sharp=40)
    for i in range(3): b.add(torus(17.5, .9, 40, 6, 0), "G_ParkWorn", T(337 + i * 5, 0, 0) @ RZ(-14) @ RY(90))
    # sights with ears
    for x, h in ((334, 33), (-86, 33)):
        b.add(hull([(x - 8, 14, 20.5, 15, 1, 1), (x + 8, 14, 20.5, 15, 1, 1)], 2) if x < 0 else hull([(x - 8, 13, 19, 13, 1, 1), (x + 8, 13, 19, 13, 1, 1)], 2), "G_Park", None, .5, 1, "G_ParkWorn")
        for s in (-1, 1): b.add(ext(fil([(-6, 16), (6, 16), (4.6, 30, 3), (0, 38, 3), (-4.6, 30, 3)], 1, 3), 2, -1), "G_Park", T(x, 0, s * 6.6) @ RX(-s * 7), .4, 1, "G_ParkWorn")
    b.add(lathe([(0, 0), (1.5, 0), (1.1, 14), (0, 14.4)], 10), "G_Steel", T(334, 17, 0) @ RX(-90)); b.add(lathe([(1.5, -1.2), (4.6, -1.2), (4.6, 1.2), (1.5, 1.2)], 18, True), "G_Steel", AX(-86, 31)); b.add(box(4, 2.4, 9, 0, 0, 0), "G_Steel", T(-86, 18.5, 0) @ RX(-90))
    # grip, guard, trigger
    grip = curve([(-42, -44, 13, 21), (-46, -60, 13.6, 20), (-51, -78, 14.4, 20.6), (-56, -98, 14.8, 21), (-61, -118, 15, 22), (-65, -134, 15.2, 23), (-67, -141, 13.6, 21)], 4)
    b.add(loft([[(x + math.copysign(abs(math.cos(a)) ** .87, math.cos(a)) * d, y + .24 * math.cos(a) * d, math.copysign(abs(math.sin(a)) ** .87, math.sin(a)) * w) for a in (TAU * i / 28 for i in range(28))] for x, y, w, d in grip]), "G_Walnut", None, sharp=60)
    for s in (-1, 1):
        for i in range(9): y = -72 - i * 6; b.add(sweep([(-42 + (y + 44) * .258 + u, y - u * .22, s * (13.9 + i * .12) * (1 - (abs(u) / 21) ** 2.3) ** .435) for u in np.linspace(-14, 14, 9)], .7, 4), "G_Bakelite")
        b.screw(3, T(-60, -128, s * 15.2) @ (RY(180) if s < 0 else T()), "G_Steel")
    guard_bow(b, [(44, -45), (44, -58), (36, -73), (20, -78), (0, -78), (-16, -72), (-27, -58)], "G_Park", "G_ParkWorn"); trigger(G, 6, -47, 24)
    # stock: slim walnut behind a steel socket
    b.add(hull([(-150, 24, -2, -36, 4, 6), (-118, 26, -8, -44, 4, 6)], 4), "G_Park", None, .8, 1, "G_ParkWorn")
    S = curve([(-140, -19, 15.5, 11.4), (-165, -23, 17, 13), (-205, -34, 24, 15.5), (-260, -48, 35, 17.6), (-320, -61, 48, 18.6), (-366, -70, 58, 18.6)], 4)
    b.add(loft([oval(x, y, h, w, 28, 2.3) for x, y, h, w in S]), "G_Walnut", None, sharp=60); b.add(loft([oval(x, -70.4, h, w, 28, 2.3) for x, h, w in ((-364, 58.4, 19), (-370, 58.6, 19.2), (-372, 56, 17))]), "G_Park", None, .6, 1, "G_ParkWorn", sharp=45)
    # fore grip: walnut with finger grooves under the jacket
    F = [(160, 9), (164, 14.6), (172, 16.6)] + [(172 + i * 6, 16.6 - 1.5 * (.5 - .5 * math.cos(TAU * i * 6 / 24))) for i in range(1, 17)] + [(274, 16), (284, 13), (289, 8)]
    b.add(loft([oval(x, -25, w * 1.12, w, 26, 2.4) for x, w in F]), "G_Walnut", None, sharp=65); b.screw(3, T(226, -44.4, 0) @ RX(90), "G_Steel"); b.add(hull([(158, 16, -12, -34, 2, 4), (166, 20, -11, -40, 2, 4)], 3), "G_Park", None, .6, 1, "G_ParkWorn")
    b.add(torus(6, 1.5, 18, 6), "G_Steel", T(300, -25, 0) @ RY(90)); b.add(lathe([(0, 0), (3, 0), (2.4, 5), (0, 5)], 12), "G_Steel", T(300, -15.5, 0) @ RX(90))
    # magazine catch and well lips
    b.add(hull([(56, 26, -44, -53, 2, 2), (112, 26, -44, -53, 2, 2)], 2), "G_Park", None, .7, 1, "G_ParkWorn"); b.add(hull([(42, 12, -44, -66, 2, 3), (48, 12, -44, -66, 2, 3)], 2), "G_Steel", None, .8, 1)
    # bolt: open, with a round knob on the left
    k = G.part("bolt"); k.add(lathe(fil([(0, 0), (16.2, 0), (16.2, 76), (0, 76)], 1, 1), 30), "G_Steel", AX(-60), .4, 1); k.add(lathe([(0, 0), (4, 0), (4, 14), (3.4, 16), (3.4, 24), (0, 24)], 14), "G_Steel", T(24, 3, -10) @ RY(180))
    k.add(lathe(fil([(0, 0), (5, 0), (8.6, 4), (8.6, 10), (6, 14), (0, 14.6)], 1.6, 3), 22), "G_Bakelite", T(24, 3, -31) @ RY(180), sharp=60)
    # drum: ribbed tin, winding key in front
    d = G.part("drum", (84, -100, 0)); D = AX(62, -100)
    d.add(lathe(fil([(0, 0), (52, 0, 2), (59, 3, 3), (60.5, 6, 1.5), (60.5, 38, 1.5), (59, 41, 3), (52, 44, 2), (0, 44)], 2, 2), -56), "G_Park", D, sharp=34)
    for z in (6.2, 37.8): d.add(torus(60.6, .8, -56, 5, z), "G_ParkWorn", D)
    for z0, f in ((0, -1), (44, 1)):
        for i in range(12): d.add(sweep([(math.cos(i * TAU / 12) * r, math.sin(i * TAU / 12) * r, z0 + f * .3) for r in (20, 26, 40, 48)], 2.0, 6, scale=lambda t: 1 - .35 * abs(2 * t - 1) ** 3), "G_Park", D, sharp=70)
        d.add(torus(17, 1.3, 36, 6, z0 + f * .2), "G_ParkWorn", D); d.add(torus(50.5, 1.0, -48, 5, z0 + f * .2), "G_ParkWorn", D)
    d.add(hull([(63, 24, -36, -56, 3, 2), (105, 24, -36, -56, 3, 2)], 3), "G_Park", None, .7, 1, "G_ParkWorn"); d.text("40", 9, "G_ParkWorn", T(60.8, -133, 0) @ RY(-90), .3)
    for z in (-5, 5): cartridge(d, AX(70, -37, z), 5.8, 23)
    r = G.part("rotor", (106, -100, 0), "drum"); R = AX(106, -100); r.add(lathe(fil([(0, 0), (13, 0), (13, 2.6), (8, 4), (0, 4)], .6, 1), 26), "G_Brass", R, .3, 1)
    r.add(ext(fil([(-11, -2.4), (11, -2.4), (11, 2.4), (-11, 2.4)], 1.4, 3), 9, 3), "G_BrassOld", R, .6, 2, "G_Brass"); r.rivet(2.6, R @ T(0, 0, 12), "G_Brass")
    cartridge(G.part("shell"), AX(0), 5.8, 23, 0)
    G.sock = dict(muzzle=(372, 0, 0), eject=(82, 12, 20), sight=(334, 31.2, 0), rear=(-86, 31, 0), eye=-215)
    return G.build()


# --------------------------------------------------------------------------------------------- 3 the Longshore rifle
def longshore():
    G = Gun("Longshore"); b = G.part("body")
    race = (hull([(-66, 19.5, 9.8, -9.8, 9, 9), (112, 19.5, 9.8, -9.8, 9, 9)], 5), None); port = (hull([(8, 40, 16, -7, 3, 3), (92, 40, 16, -7, 3, 3)], 3), T(0, 2, 18)); hs = (hull([(-62, 40, 5.5, -5.5, 2, 2), (-44, 40, 5.5, -5.5, 2, 2)], 2), T(0, -2, 20))
    b.add(hull([(-84, 22, 9, -13, 9, 4), (-78, 30, 14, -16, 13, 4), (-30, 31, 15, -17, 14, 4), (0, 34, 16.5, -18, 15.5, 4), (106, 34, 16.5, -18, 15.5, 4), (116, 32, 15.5, -17, 15, 4)], 6), "G_Blued", None, .5, 1, "G_BluedWorn", cuts=[race, port, hs], cutmat="G_SteelDark", sharp=34, limit=40)
    b.add(lathe([(4.6, 582), (4.6, 460), (0, 459.9), (0, 0), (15.6, 0), (15.6, 24), (13.2, 60), (11, 200), (9.2, 540), (9.2, 562), (10.4, 564), (10.4, 582), (9.4, 583.4), (5.4, 583)], -30), "G_Blued", AX(114), sharp=40)
    b.add(torus(7.4, .8, 30, 5, 583), "G_BluedWorn", AX(114)); b.add(ext(fil([(0, 0), (26, 0), (24, 3), (14, 12.5, 1), (11, 12.5, 1)], .6, 1), 3, -1.5), "G_Blued", T(660, 8.6, 0), .4, 1, "G_BluedWorn")
    b.text("LONGSHORE", 4.6, "G_BluedWorn", T(48, -5, -17.2) @ RY(180), .25); b.text("MERIDIAN ARMS   .30", 2.4, "G_BluedWorn", T(48, -11, -17.2) @ RY(180), .2)
    # one piece walnut stock
    W = stock([(-416, -29, -155, 19.6), (-380, -26, -148, 20.8), (-300, -24, -126, 21.6), (-230, -22, -104, 21.2), (-190, -20, -91, 19.8), (-165, -20, -86, 18.2), (-150, -21, -87, 17), (-134, -22, -87, 16.2), (-116, -19, -78, 16), (-98, -15, -65, 16.4), (-80, -10, -54, 18), (-55, -8, -50, 21), (-20, -9, -51, 23.4), (60, -9.5, -52.5, 24.2), (120, -8.5, -49.5, 23.4), (200, -5, -43, 21.6), (300, -2, -36, 19.6), (390, 0, -31, 17.8), (430, .5, -26.5, 16.4), (440, -1.5, -21.5, 13)], 32, 2.35)
    ch = (hull([(-90, 33, 60, -15.5, 1, 6), (112, 33, 60, -15.5, 1, 6)], 4), None); ch2 = (hull([(100, 27, 60, -11, 1, 11), (450, 24, 60, -9.5, 1, 10)], 5), None)
    b.add(W, "G_Walnut", None, cuts=[ch, ch2], cutmat="G_Walnut", sharp=40)
    for s in (-1, 1): b.add(sweep([(x, -14 - .035 * (x - 60) * .2, s * (23.9 - max(0, x - 110) * .0165)) for x in np.linspace(125, 330, 14)], 1.5, 5), "G_Bakelite")
    b.add(loft([oval(x, -92, h, w, 30, 2.35) for x, h, w in ((-414, 63.2, 20), (-421, 63.4, 20.2), (-423, 61, 18))]), "G_Steel", None, .6, 1, sharp=45)
    for x, y in ((-300, -127.6), (372, -31.6)): b.add(lathe([(0, 0), (4.4, 0), (3.4, 4), (0, 4)], 14), "G_Steel", T(x, y, 0) @ RX(90)); b.add(torus(7, 1.6, 18, 6), "G_Steel", T(x, y - 9, 0) @ RY(90))
    b.add(hull([(384, 38, 12, -33, 14, 14), (398, 37, 12, -32, 14, 14)], 6), "G_Blued", None, .8, 1, "G_BluedWorn", sharp=50)
    # leather sling hanging in one long bow
    P = cr([(372, -44, 0), (330, -62, -8), (240, -96, -13), (120, -118, -15), (-20, -130, -14), (-160, -140, -11), (-250, -143, -6), (-300, -140, 0)], 6)
    b.add(sweep(P, fil([(-1.3, -13), (1.3, -13), (1.3, 13), (-1.3, 13)], .5, 1), up=(0, 0, 1)), "A_Strap", None, sharp=50); q = P[10]; b.add(box(20, 30, 5, 0, 0, 0), "G_Brass", T(q.x, q.y, q.z) @ RZ(18) @ RX(-90) @ T(0, 0, -2.5), .8, 2)
    # floor plate, guard, trigger, safety
    b.add(hull([(-56, 18, -48, -53.5, 2, 2), (124, 18, -48, -53.5, 2, 2)], 3), "G_Blued", None, .6, 1, "G_BluedWorn"); guard_bow(b, [(20, -52), (20, -64), (12, -77), (-4, -81), (-22, -80), (-36, -71), (-46, -53)], "G_Blued", "G_BluedWorn"); trigger(G, -8, -51, 24)
    b.add(lathe(fil([(0, 0), (3.6, 0), (3.6, 5), (0, 5.6)], .5, 1), 14), "G_Steel", T(-74, 6, -13) @ RY(180) @ RX(12))
    # scope: brass rings, black tube, rubber eyepiece
    Y = 45.0; tube = [(0, 0), (19.8, 0), (20.6, 2), (20.6, 34), (19.2, 38), (14.5, 56), (13.2, 60), (13.2, 262), (15, 268), (21.4, 300), (22.6, 304), (22.6, 336), (21.8, 338), (20.2, 338), (20.2, 326), (0, 326)]
    b.add(lathe(tube, -36), "G_Black", AX(-138, Y), sharp=36); b.add(lathe([(16.6, -11), (20.8, -11), (22.2, -8), (22.2, 6), (20.4, 8), (16.6, 8)], -34, True), "G_Rubber", AX(-138, Y), sharp=50); b.add(dome(circ(16.8, 28), 2.2, 3), "G_Lens", AX(-138, Y, 0) @ RY(180) @ T(0, 0, .6), sharp=80); b.add(dome(circ(20.2, 30), 3, 3), "G_Lens", AX(188, Y), sharp=80)
    for z in (30, 62, 254, 306, 330): b.add(torus(20.7 if z == 30 else 13.3 if z in (62, 254) else 22.7, .5, -34, 4, z), "G_BluedWorn", AX(-138, Y))
    b.add(hull([(-8, 28, Y + 15, Y - 15, 8, 8), (30, 28, Y + 15, Y - 15, 8, 8)], 5), "G_Black", None, .8, 2, "G_BluedWorn", sharp=50)
    for M in (T(11, Y + 14, 0) @ RX(-90), T(11, Y, 13)): b.add(flute([(0, 0, 0), (9, 0, 0), (9, 3, 0), (10.4, 3.6, 1), (10.4, 11, 1), (9.4, 12.4, 0), (0, 12.6, 0)], 20, .8, 2, [0, 1]), "G_BluedWorn", M, sharp=32); b.add(lathe([(0, 12.4), (6, 12.4), (5.6, 13), (0, 13)], 18), "G_Brass", M)
    for x in (-52, 78):
        b.add(lathe(fil([(13.2, -8), (17.4, -8), (17.4, 8), (13.2, 8)], .8, 1), -30, True), "G_Brass", AX(x, Y), .4, 1); b.add(hull([(x - 9, 20, Y - 14, 13.5, 2, 2), (x + 9, 20, Y - 14, 13.5, 2, 2)], 2), "G_Brass", None, .8, 1)
        for s in (-1, 1): b.screw(3, T(x, Y - 14, s * 10) @ (RY(180) if s < 0 else T()), "G_Steel")
    # bolt with turned down handle, box magazine
    k = G.part("bolt"); k.add(lathe(fil([(0, 0), (6.8, 0), (9.2, 4), (9.2, 180), (7, 182), (0, 182)], .6, 1), 26), "G_Steel", AX(-74), .3, 1); k.add(flute([(0, -30, 0), (8, -30, 0), (10.4, -27, 1), (10.4, -8, 1), (9.4, 0, 0), (0, 0, 0)], 20, .7, 2, [0, 1]), "G_Steel", AX(-74), sharp=32)
    k.add(sweep(cr([(-52, -1, 4), (-52, -4, 18), (-55, -13, 32), (-60, -25, 42), (-63, -32, 47)], 5), 5.0, 12, scale=lambda t: 1.15 - .25 * t), "G_Steel"); k.add(ball(10.2, 22, 12), "G_Steel", T(-64, -37, 50)); k.add(torus(6.2, .5, 20, 4, -7.6), "G_SteelDark", T(-64, -37, 50) @ RY(120) @ RX(30))
    m = G.part("magazine", (68, -52, 0)); q = curve([(68, -34), (68.4, -52), (69.8, -76), (72.5, -101)], 3)
    m.add(loft([[(x + u, y + (u * .06), z) for u, z in fil([(-38, -10), (38, -10), (38, 10), (-38, 10)], 3, 3)] for x, y in q]), "G_Blued", None, .5, 1, "G_BluedWorn", sharp=40)
    m.add(loft([[(x + u, y + u * .06, z) for u, z in fil([(-40, -11.6), (40, -11.6), (40, 11.6), (-40, 11.6)], 3, 3)] for x, y in ((72.3, -99), (72.9, -105))]), "G_Blued", None, .8, 1, "G_BluedWorn")
    for s in (-1, 1): m.add(sweep([(69 + (y + 34) * -.05, y, s * 10) for y in np.linspace(-58, -94, 6)], 1.7, 6), "G_BluedWorn")
    cartridge(m, AX(34, -29, 3), 5.9, 50, 18, (4.0, 38))
    p = G.part("shell"); cartridge(p, AX(0), 5.9, 50, 0, (4.0, 38))
    G.sock = dict(muzzle=(699, 0, 0), eject=(52, 8, 18), sight=(200, Y, 0), rear=(-138, Y, 0), eye=-262)
    return G.build()


GUNS = (("alderman", alderman), ("harbor", harbor), ("riveter", riveter), ("longshore", longshore))


# ------------------------------------------------------------------------------------------------------ gloved hands
# Right hand space, millimetres: x along the fingers, y to the thumb side, z out of the back of the hand, wrist at 0. The left hand is its mirror in y.
FING = {"index": ((92, 27, 1), (45, 27, 23), 4, (10.7, 9.8, 9.2, 7.9)), "middle": ((97, 6, 4), (50, 31, 24), .5, (11, 10.1, 9.5, 8.1)), "ring": ((92, -14.5, 2.5), (46, 29, 24), -3.5, (10.5, 9.7, 9.1, 7.8)), "pinky": ((82, -33, -2), (36, 22, 21), -9, (9.6, 8.8, 8.2, 7.0))}
TH_AT, TH_L, TH_R = V((24, 21, -11)), (45, 34, 28), (15.6, 13.0, 11.9, 9.4)
_x = V((.70, .62, -.34)).normalized(); _p = V((.12, -.62, -.77)); _p = (_p - _x * _p.dot(_x)).normalized(); TH0 = Matrix((_x, (-_p).cross(_x), -_p)).transposed()
REST = {**{k: (12, 17, 12, 0) for k in FING}, "thumb": (0, 0, 4, 8, 6)}         # flexion of the three joints and spread; for the thumb: under the palm, away from it, three joints
BONES = [f"{k}_{i}" for k in ("thumb", *FING) for i in (1, 2, 3)]
MIR = Matrix.Diagonal((1, -1, 1, 1))
rot = lambda a, ax: Matrix.Rotation(math.radians(a), 3, ax)


def fk(pose):
    """-> {bone: 4x4 in right hand space, mm} and the joints of every finger."""
    B, J = {}, {}
    for k in ("thumb", *FING):
        if k == "thumb": o, a, b, *f = *TH_AT, *pose[k][:2], *pose[k][2:]; p, L = TH_AT.copy(), TH_L; f = pose[k][2:]; R = rot(-pose[k][0], "X") @ rot(pose[k][1], "Z") @ TH0
        else: p, L, sp = V(FING[k][0]), FING[k][1], FING[k][2]; f = pose[k][:3]; R = rot(sp + pose[k][3], "Z")
        P = [p.copy()]
        for i in range(3):
            R = R @ rot(f[i], "Y"); B[f"{k}_{i + 1}"] = Matrix.Translation(p) @ R.to_4x4(); p = p + R @ V((L[i], 0, 0)); P.append(p.copy())
        J[k] = P
    return B, J


BIND, BJ = fk(REST)


def glove_field():
    rad = {**{k: FING[k][3] for k in FING}, "thumb": TH_R}; P = {k: [q * .001 for q in v] for k, v in BJ.items()}
    axis = {k: [(P[k][i + 1] - P[k][i]).normalized() for i in range(3)] for k in P}

    def f(x, y, z):
        K = .001; S = lambda *a: tuple(q * K for q in a)
        d = c.chain(x, y, z, [S(-74, 0, 0), S(-52, 0, 0), S(-8, 0, 0), S(16, 0, 0)], [37 * K, 33.5 * K, 27.5 * K, 27 * K], .012); d = c.smax(d, np.abs(z) - (.0215 + .16 * np.maximum(-x - .012, 0)), .012)
        for k, yy, ra, rb in (("index", 18, 15.2, 14.6), ("middle", 5, 15.6, 14.8), ("ring", -8, 15.2, 14.2), ("pinky", -19, 14.6, 12.6)):
            p = P[k][0]; d = c.smin(d, c.cap(x, y, z, S(14, yy, -1), (p.x - .003, p.y * .98, p.z - .0025), ra * K, rb * K), .012)
        d = c.smin(d, c.ell(x, y, z, S(44, 27, -14), S(31, 17.5, 15), turn=.55), .014); d = c.smin(d, c.ell(x, y, z, S(46, -27, -10), S(35, 13.5, 13)), .012)
        d = c.smax(d, -c.ell(x, y, z, S(62, 0, -26), S(29, 17, 8)), .012)
        for k in FING:                                                      # tendon ribs stitched along the back
            p = P[k][0]; d = c.smin(d, c.cap(x, y, z, S(20, {"index": 11, "middle": 3, "ring": -5, "pinky": -12}[k], 14.2), (p.x - .008, p.y, p.z + .0118), .0016, .0026), .0045)
        for k in P:
            r = [q * K for q in rad[k]]; e = c.chain(x, y, z, P[k], [r[0], r[1], r[2], r[3]], .002)
            for i in (1, 2):                                                # knuckles and the folds of the leather across them
                q, u = P[k][i], (axis[k][i - 1] + axis[k][i]).normalized(); up = V((0, 0, 1)) if k != "thumb" else -(_p); t = (x - q.x) * u.x + (y - q.y) * u.y + (z - q.z) * u.z; h = (x - q.x) * up.x + (y - q.y) * up.y + (z - q.z) * up.z
                e = c.smin(e, c.ell(x, y, z, tuple(q + up * r[i] * .30), (r[i] * 1.02, r[i] * 1.02, r[i] * .86)), .004); e = e - .0005 * np.sin(t * 1500) * np.exp(-(t / .009) ** 2) * (.35 + .65 * c.sstep(-.002, .006, h))
            if k != "thumb": q = P[k][0]; e = c.smin(e, c.ell(x, y, z, (q.x - .001, q.y, q.z + r[0] * .5), (r[0] * 1.25, r[0] * .98, r[0] * .80)), .006)
            d = c.smin(d, e, .0042 if k != "thumb" else .0100)
        web = c.chain(x, y, z, [S(36, 33, -10), S(62, 40, -10), S(80, 33, -5)], [8 * K, 6.4 * K, 6 * K], .004); d = c.smin(d, web, .012)
        d = d - .0007 * np.sin(x * 900 + 40 * y) * np.exp(-((x + .004) / .016) ** 2) - .0010 * c.sstep(-.0665, -.0685, x)                     # wrist folds, rolled hem
        return np.maximum(d, -x - .074)
    return f, P


def glove(tris=4300):
    f, P = glove_field()

    def seam(x, y, z):                                                      # dark thread: three ribs on the back, hem, strap edge
        d = np.full(np.shape(x), 9.0)
        for k, y0 in (("index", 11), ("middle", 3), ("ring", -5), ("pinky", -12)): p = P[k][0]; q = c.cap(x, y, z, (.024, y0 * .001, .0152), (p.x - .026, p.y * .96, p.z + .0142), .0010); d = np.minimum(d, q)
        return np.minimum(d, np.maximum(np.abs(x + .0655) - .0007, -9))

    def worn(x, y, z):
        d = np.full(np.shape(x), 9.0)
        for k in P: p, r = P[k][3], .0085; d = np.minimum(d, c.ell(x, y, z, tuple(p + V((.001, 0, -.004 if k != "thumb" else -.002))), (r * 1.15, r * .8, r * .8)))
        return np.minimum(d, c.ell(x, y, z, (.074, 0, -.018), (.022, .036, .006)))

    def dense(p):
        return .22 + .40 * c.sstep(.070, .10, p[:, 0]) + .2 * (p[:, 0] < -.055)
    p = c.sculpt(f, (-.078, -.072, -.080), (.222, .118, .046), .0019, tris, "A_Glove", [(worn, "A_GloveWorn"), (seam, "A_GloveSeam")], dense, None, ne=.0009)
    W = np.zeros((len(p.v), 2 + len(BONES))); D, U, L1 = [], [], []         # weights: 0 forearm twist, 1 hand, then finger bones
    for k in ("thumb", *FING):
        best, uu, at = np.full(len(p.v), 9.0), np.zeros(len(p.v)), 0.0
        for i in range(3):
            a, d = np.array(P[k][i]), np.array(P[k][i + 1] - P[k][i]); L = np.linalg.norm(d); t = (p.v - a) @ d / L / L; tc = np.clip(t, 0, 1); e = np.linalg.norm(p.v - a - tc[:, None] * d, axis=1); m = e < best
            best[m] = e[m]; uu[m] = (at + (t if i == 0 else tc) * L)[m]; at += L
        D.append(best); U.append(uu); L1.append([np.linalg.norm(np.array(P[k][i + 1] - P[k][i])) for i in range(3)])
    w = np.argmin(np.array(D) - np.array([.003, 0, 0, 0, 0])[:, None], 0); free = np.ones(len(p.v))
    for i, k in enumerate(("thumb", *FING)):
        m = w == i; l = L1[i]; a = (-.012, .020) if k == "thumb" else (-.013, .008); s1 = c.sstep(*a, U[i]) * m; s2 = c.sstep(l[0] - .0065, l[0] + .0065, U[i]) * m; s3 = c.sstep(l[0] + l[1] - .0055, l[0] + l[1] + .0055, U[i]) * m
        s2 = np.minimum(s1, s2); s3 = np.minimum(s2, s3); W[:, 2 + i * 3], W[:, 3 + i * 3], W[:, 4 + i * 3] = s1 - s2, s2 - s3, s3; free -= s1
    lo = c.sstep(-.004, -.052, p.v[:, 0]); W[:, 0], W[:, 1] = free * lo, free * (1 - lo)
    e = {}                                                                  # neighbouring fingers share a little weight in the webs
    for t in p.f:
        for a, b in zip(t, t[1:] + t[:1]): e.setdefault(a, set()).add(b); e.setdefault(b, set()).add(a)
    near = (p.v[:, 0] > .055) & (p.v[:, 0] < .112)
    for _ in range(3):
        N = W.copy()
        for i in np.flatnonzero(near):
            if i in e: N[i] = W[i] * .5 + W[list(e[i])].mean(0) * .5
        W = N
    return p, W


FORE, UPPER = .262, .300                                                    # elbow to wrist, shoulder to elbow


def sleeve():
    """Coat sleeve with a turned cuff, strap and button, and the shirt cuff inside. Joints: 0 twist, 1 lower arm, 2 upper arm."""
    n = 30; parts = []
    def ring(x, r, w, e=.90, seed=0, dy=0, dz=0):
        return [(x + w * .6 * math.sin(3 * a + seed), dy + (r + w * (math.sin(2 * a + seed * 1.7) + .6 * math.sin(5 * a - seed))) * math.cos(a), dz + (r * e + w * (math.cos(2 * a - seed) + .5 * math.cos(4 * a + seed * 2.1))) * math.sin(a)) for a in (TAU * i / n for i in range(n))][::-1]
    prof = [(-.066, .0345, 0), (-.0655, .0445, 0), (-.0640, .0462, .0003), (-.075, .0472, .0008), (-.092, .0478, .0014), (-.108, .0486, .0010), (-.120, .0500, .0018), (-.134, .0494, .0010), (-.150, .0522, .0018), (-.166, .0514, .0010), (-.184, .0548, .0020), (-.202, .0538, .0012), (-.220, .0580, .0026), (-.236, .0566, .0014), (-.252, .0612, .0032), (-.268, .0592, .0018), (-.284, .0634, .0032), (-.302, .0626, .0016), (-.326, .0668, .0024), (-.352, .0680, .0016), (-.385, .0706, .0024), (-.420, .0728, .0016), (-.460, .0752, .0022), (-.510, .0780, .0012), (-.560, .0800, .0008)]
    parts.append(c.grid([ring(x, r, w, seed=i * 1.9) for i, (x, r, w) in enumerate(prof)], ["A_CoatTrim"] * 2 + ["A_Coat"] * (len(prof) - 3), angle=80))
    parts.append(c.grid([ring(x, r, w, seed=.8 + i * .3) for i, (x, r, w) in enumerate([(-.0600, .040, 0), (-.0600, .0478, 0), (-.0615, .0494, .0004), (-.080, .0502, .0006), (-.0970, .0510, .0006), (-.0990, .0490, .0004), (-.0995, .0470, 0)])], "A_CoatTrim", angle=88))
    parts.append(c.grid([ring(x, r, 0) for x, r in ((-.0555, .0335), (-.0555, .0355), (-.0445, .0350), (-.0430, .0362), (-.0440, .0378), (-.064, .0392))], "A_Shirt", angle=60))
    M = lambda a, r: Matrix.Translation((-.0885, r * math.cos(a), r * .9 * math.sin(a)))
    a0 = 1.9; q = V((0, math.cos(a0), math.sin(a0) / .9)).normalized(); parts.append(c.lathe([(.0088, -.004), (.0088, .0016), (.0074, .0032), (.0052, .0026), (.001, .0026)], "Ch_Horn", c.aim((-.0790, .0500 * math.cos(a0), .0452 * math.sin(a0)), q), 14, None, 40))
    v = np.concatenate([p.v for p in parts]); x = v[:, 0]; W = np.zeros((len(v), 3)); lo = c.sstep(-.236, -.288, x); tw = c.sstep(-.205, -.085, x); W[:, 2] = lo; W[:, 0] = (1 - lo) * tw; W[:, 1] = 1 - W[:, 0] - W[:, 2]
    return parts, W


ARMJ = ["hand", "twist", "lowerarm", "upperarm"] + BONES


def arms_mesh():
    """Both arms in the binding pose, right hand space in metres -> corners, normals, materials, joint ids (index in ARMJ, +19 for the left) and weights."""
    gp, gw = glove(); sp, sw = sleeve(); P, N, M, J, Q = [], [], [], [], []
    for s in (0, 1):
        k = np.array([1, -1 if s else 1, 1.0])
        def put(part, W, ids):
            n = c.corner_normals(part) if part.n is None else [part.n[i] for t in part.f for i in t]; at = 0
            for t, m in zip(part.f, part.m):
                for a in range(1, len(t) - 1):
                    tri = (0, a, a + 1) if not s else (0, a + 1, a)
                    M.append(m)
                    for b in tri: P.append(part.v[t[b]] * k); N.append(np.array(n[at + b]) * k); w = W[t[b]]; o = np.argsort(-w)[:4]; w = w[o] / w[o].sum(); J.append([ids[i] + (len(ARMJ) if s else 0) for i in o] + [0] * (4 - len(o))); Q.append(list(w) + [0] * (4 - len(o)))
                at += len(t)
        put(gp, gw, [1, 0] + list(range(4, 4 + len(BONES)))); base = 0
        for p in sp: put(p, sw[base:base + len(p.v)], [1, 2, 3]); base += len(p.v)
    return np.array(P), np.array(N), M, np.array(J), np.array(Q)


def bind_arm(s):
    """{joint: matrix} of the binding pose for side 0 (right) or 1 (left)."""
    B = {"hand": Matrix.Identity(4), "twist": Matrix.Identity(4), "lowerarm": Matrix.Translation((-FORE, 0, 0)), "upperarm": Matrix.Translation((-FORE - UPPER, 0, 0))}
    B.update({k: Matrix.Translation(m.translation * .001) @ m.to_3x3().to_4x4() for k, m in BIND.items()}); return {k: MIR @ m @ MIR for k, m in B.items()} if s else B


# ------------------------------------------------------------------------------------------------- closing on a thing
class Holder:
    """Finds hand poses that touch a solid: fingers close until they press on it, thumb and trigger finger reach for a point."""
    PRESS = 1.1                                                             # leather gives this much, mm

    def __init__(self, objs, inv=None):
        self.b, self.inv = tree(objs) if not isinstance(objs, BVHTree) else objs, inv or GUN.inverted()

    def gap(self, p):
        """Distance in mm from a point in drawing space to the surface, negative inside."""
        q = GUN @ (p * .001); h, n, _, d = self.b.find_nearest(q); return (d if (q - h).dot(n) >= 0 else -d) * 1000

    def pts(self, H, pose, side, k):
        """Points and radii along the three links of a finger, in drawing space."""
        S = H @ MIR if side else H; J = fk(pose)[1][k]; r = TH_R if k == "thumb" else FING[k][3]
        return [[(S @ J[i].lerp(J[i + 1], t), r[i] + (r[i + 1] - r[i]) * t) for t in ((.35, .7, 1) if i < 2 else (.3, .65, .92))] for i in range(3)]

    def close(self, H, pose, side=0, fingers=FING, ratio=(1, 1.12, .72), lim=(86, 104, 68), step=1.5, start=None):
        for k in fingers:
            f, stop = [*(start or {}).get(k, (0, 4, 2)), pose[k][3]], 0
            while stop < 3:
                g = [min(self.gap(p) - r for p, r in l) + self.PRESS for l in self.pts(H, {**pose, k: tuple(f)}, side, k)]
                for i in (2, 1, 0):
                    if g[i] <= 0: stop = max(stop, i + 1); break
                moved = False
                for i in range(stop, 3):
                    if f[i] < lim[i]: f[i] += step * ratio[i]; moved = True
                if not moved: break
            pose[k] = tuple(f)
        return pose

    def reach(self, H, pose, k, target, side=0, pad=.8, home=None, avoid=1.0, keep=.012):
        """Bring the pad of finger k to a point given in drawing space without sinking into the solid."""
        x, home = list(pose[k]), list(home or pose[k]); S = H @ MIR if side else H; tgt = V(target); lim = [(-25, 75), (-34, 38), (-14, 36), (-6, 50), (-8, 36)] if k == "thumb" else [(-14, 88), (0, 100), (0, 66), (-9, 14)]
        def cost(x):
            q = {**pose, k: tuple(x)}; L = self.pts(H, q, side, k); B = fk(q)[0][f"{k}_3"]; r = (TH_R if k == "thumb" else FING[k][3])[3]; tip = S @ (B @ V(((TH_L if k == "thumb" else FING[k][1])[2] * pad, 0, -r)))
            e = (tip - tgt).length_squared + keep * 1000 * sum(((a - b) / 30) ** 2 for a, b in zip(x, home))
            for i, l in enumerate(L):
                for j, (p, rr) in enumerate(l):
                    if i == 0 and j < (2 if k == "thumb" else 1): continue              # the root lies in the palm
                    g = self.gap(p) - rr + self.PRESS; e += avoid * 5 * g * g if g < 0 else 0
            return e
        rnd = random.Random(7); start = sorted((cost(y), y) for y in [x] + [[rnd.uniform(max(l[0], h - 30), min(l[1], h + 34)) for l, h in zip(lim, home)] for _ in range(160)])[:8]; res = []
        for best, x in start:
            st = 9.0
            while st > .3:
                ok = False
                for i in range(len(x)):
                    for s in (st, -st):
                        y = list(x); y[i] = min(lim[i][1], max(lim[i][0], y[i] + s)); v = cost(y)
                        if v < best - 1e-6: x, best, ok = y, v, True; break
                if not ok: st *= .5
            res.append((best, x))
        best, x = min(res)
        pose[k] = tuple(x); return pose, best

    def seat(self, H, pose, side=0, sink=1.2, turn=8, pts=None):
        """Nudge the wrist so that the palm lies on the surface."""
        P = pts or [(78, 18, -15.5), (80, 0, -15), (74, -18, -15), (48, 30, -26), (44, -26, -22), (62, 20, -16)]; S = MIR if side else Matrix.Identity(4)
        def at(x): return H @ T(*x[:3]) @ (rot(x[3], "X") @ rot(x[4], "Y") @ rot(x[5], "Z")).to_4x4()
        def cost(x):
            M = at(x) @ S; e = .05 * sum(q * q for q in x[:3]) + .10 * sum(q * q for q in x[3:])
            for p in P: g = self.gap(M @ V(p)) + sink; e += min(g, 14) ** 2 * (6 if g < 0 else 1)
            return e
        x, st = [0.0] * 6, 6.0; best = cost(x)
        while st > .2:
            ok = False
            for i in range(6):
                for s in (st, -st):
                    y = list(x); y[i] += s
                    if i > 2 and abs(y[i]) > turn: continue
                    v = cost(y)
                    if v < best - 1e-6: x, best, ok = y, v, True; break
            if not ok: st *= .5
        return at(x)


class Fit:
    """Settles a whole hand on a solid at once, with the real glove: no skin deeper than the leather gives, palm and finger pads on the surface,
    joints within what a hand can do. Wrist and all 21 finger angles move together until nothing improves."""
    GLOVE = None
    GIVE = 1.0                                                              # mm the leather gives

    def __init__(self, solid, mid, half=(105, 100, 95), step=2.6):
        """solid: Holder. mid: middle of the part of the drawing the hand will be in."""
        self.o, self.h = np.array(mid, float) - half, step; n = [int(2 * a / step) + 1 for a in half]; g_ = solid.gap
        self.d = np.array([g_(V((self.o[0] + i * step, self.o[1] + j * step, self.o[2] + k * step))) for i in range(n[0]) for j in range(n[1]) for k in range(n[2])]).reshape(n)
        if Fit.GLOVE is None:
            p, W = glove(); v = p.v * 1000; k = v[:, 0] > -12; f = np.array([t[:3] for t in p.f]); N = np.zeros_like(v); c_ = np.cross(v[f[:, 1]] - v[f[:, 0]], v[f[:, 2]] - v[f[:, 0]]); [np.add.at(N, f[:, i], c_) for i in range(3)]; N /= np.linalg.norm(N, axis=1, keepdims=True) + 1e-9
            W = W.copy(); W[:, 1] += W[:, 0]; W = W[:, 1:]; v, W, N = v[k], W[k], N[k]; pads = {}
            for i, b in enumerate(BONES):                                   # the soft side of every link
                M = np.array(BIND[b].inverted()); q = v @ M[:3, :3].T + M[:3, 3]; n_ = N @ M[:3, :3].T; L = (TH_L if b.startswith("thumb") else FING[b[:-2]][1])[int(b[-1]) - 1]; e = b[-1] == "3"
                pads[b] = np.flatnonzero((W[:, 1 + i] > .55) & (n_[:, 2] < -.72) & (q[:, 0] > L * (.30 if e else .2)) & (q[:, 0] < L * (.95 if e else .85)))
            near = lambda P, r: np.flatnonzero((np.linalg.norm(v - np.array(P), axis=1) < r) & (N[:, 2] < -.3))
            pads.update(heel=near((24, 0, -24), 16), ball=near((46, 27, -28), 15), edge=near((46, -26, -23), 14), root=near((80, 4, -16), 16), web=np.flatnonzero((np.linalg.norm(v - np.array((60, 36, -10)), axis=1) < 15)))
            Fit.GLOVE = v, W, N, pads
        self.v, self.W, self.N, self.pads = Fit.GLOVE

    def gap(self, P):
        q = (P - self.o) / self.h; n = np.array(self.d.shape) - 1.001; far = np.linalg.norm(np.maximum(0, np.maximum(-q, q - n)), axis=1) * self.h; q = np.clip(q, 0, n); i = q.astype(int); f = q - i; r = 0
        for a in (0, 1):
            for b in (0, 1):
                for c_ in (0, 1): r = r + self.d[i[:, 0] + a, i[:, 1] + b, i[:, 2] + c_] * (f[:, 0] if a else 1 - f[:, 0]) * (f[:, 1] if b else 1 - f[:, 1]) * (f[:, 2] if c_ else 1 - f[:, 2])
        return r + far

    def skin(self, H, pose, side):
        """Glove points in the drawing, and the frames of the bones."""
        S = H @ MIR if side else H; B, J = fk(pose); M = np.stack([np.eye(4)] + [np.array(B[b] @ BIND[b].inverted()) for b in BONES]); T4 = np.einsum("ni,ijk->njk", self.W, M[:, :3, :]); p = np.einsum("nij,nj->ni", T4[:, :, :3], self.v) + T4[:, :, 3]; A = np.array(S); return p @ A[:3, :3].T + A[:3, 3], B, J, S

    LO = dict(finger=(-8, 0, 0, -12), thumb=(-15, -30, -14, -4, -6)); HI = dict(finger=(92, 106, 66, 12), thumb=(78, 36, 34, 48, 38))

    def solve(self, H, pose, side=0, touch=None, aims=(), free_=(1, 1), rounds=60, say="", palm=False, way=None, top=None):
        """touch: {pad: weight}. aims: (bone, share of its length, point, weight) brings the soft side of a link to a point of the drawing. free_: how freely the wrist may move and turn. palm: only the wrist moves and only the palm counts. way: where the fingers of a straight hand should point, so that the forearm can follow. top: the wrist stays below this height, out of the line of sight."""
        ks = ("thumb", *FING); x0 = np.array([0.0] * 6 + [a for k in ks for a in pose[k]]); lo = np.array([-60] * 6 + [a for k in ks for a in self.LO["thumb" if k == "thumb" else "finger"]], float); hi = np.array([60] * 6 + [a for k in ks for a in self.HI["thumb" if k == "thumb" else "finger"]], float); x0 = np.clip(x0, lo, hi)
        cen = V((70, 0, -14)); cen = V((70, 0, -14)) if not side else V((70, 0, -14)); touch = touch or {}
        def unpack(x):
            q, i = {}, 6
            for k in ks: n = 5 if k == "thumb" else 4; q[k] = tuple(float(a) for a in x[i:i + n]); i += n
            R = (rot(x[3], "X") @ rot(x[4], "Y") @ rot(x[5], "Z")).to_4x4(); C = Matrix.Translation(cen); return H @ Matrix.Translation(V(x[:3])) @ C @ R @ C.inverted(), q
        def res(x):
            A, q = unpack(x); P, B, J, S = self.skin(A, q, side); g_ = self.gap(P); g_ = np.where(back, 9, g_) if palm else g_; deep = np.maximum(0, -g_ - self.GIVE * .8); r = [hard * 2.4 * deep * (1 + .6 * deep)]
            for k, w in touch.items(): d = g_[self.pads[k]]; m = -1.5 * math.log(float(np.exp(-np.clip(d, -4, 40) / 1.5).mean())); r.append(np.array([w * max(0, m + .3) * 1.0, w * .35 * max(0, float(np.clip(d, 0, 30).mean()) - 1.2)]))
            for b, t, p, w in aims: L = (TH_L if b.startswith("thumb") else FING[b[:-2]][1])[int(b[-1]) - 1]; rr = (TH_R if b.startswith("thumb") else FING[b[:-2]][3])[int(b[-1]) - 1 + round(t)]; r.append(w * np.array(S @ (B[b] @ V((L * t, 0, -rr))) - V(p)))
            if top is not None: r.append([1.6 * max(0, A.translation.y - top)])
            if way is not None: r.append(60 * (np.array(A.to_3x3().col[0]) - way))
            c_ = []                                                          # fingers lie beside each other, not in each other
            pts = {k: [(J[k][i].lerp(J[k][i + 1], u), (TH_R if k == "thumb" else FING[k][3])[i] * (1 - u) + (TH_R if k == "thumb" else FING[k][3])[i + 1] * u) for i in range(3) for u in ((.45, .9) if i == 0 else (.2, .6, .95))] for k in ks}
            for a, b in (("index", "middle"), ("middle", "ring"), ("ring", "pinky"), ("thumb", "index"), ("thumb", "middle"), ("thumb", "ring")):
                for i, (p, ra) in enumerate(pts[a]):
                    if a == "thumb" and i < 3: continue
                    for j, (o, rb) in enumerate(pts[b]):
                        if a != "thumb" and i < 1 and j < 1: continue
                        c_.append(max(0, .90 * (ra + rb) - (p - o).length))
            r.append(1.2 * np.array(c_)); f = x[11:].reshape(4, 4); r.append(.020 * (f[:, 2] - .55 * f[:, 1])); r.append(.05 * f[:, 3]); r.append(.012 * (f[1:, 0] - f[1:, 0].mean())); r.append(.010 * (f[1:, 1] - f[1:, 1].mean()))
            r.append(np.array([.06 / free_[0]] * 3 + [.07 / free_[1]] * 3) * x[:6]); r.append(.012 * (x[6:] - x0[6:])); r.append(1.5 * np.maximum(0, lo - x) + 1.5 * np.maximum(0, x - hi)); self.last = r; return np.concatenate(r)
        back = self.W[:, [3] + [i for f in range(1, 5) for i in (f * 3 + 2, f * 3 + 3)]].max(1) > .4; use = 6 if palm else len(x0); x, lam, hard = x0.copy(), 1.0, 1.0; self.trace = []; r = res(x); best = float(r @ r); st = np.array([.4] * 3 + [.5] * 3 + [.8] * 21)
        for turn_ in range(rounds):
            Jc = np.stack([(res(x + np.eye(len(x))[i] * st[i]) - r) / st[i] for i in range(use)], 1); A, b = Jc.T @ Jc, Jc.T @ r; was = best
            while lam < 1e7:
                dx = -np.linalg.solve(A + lam * np.diag(np.diag(A) + .01), b); dx = np.concatenate([np.clip(dx, -9, 9), np.zeros(len(x) - use)]); y = np.clip(x + dx, lo - 1, hi + 1); ry = res(y); v = float(ry @ ry)
                if v < best: x, r, best, lam = y, ry, v, lam * .4; break
                lam = max(lam, 1e-4) * 4
            lam = min(lam, 10); self.trace.append(round(best))
            if was - best < 1e-3 * (1 + best) and turn_ > 5: break
        A, q = unpack(np.clip(x, lo, hi))
        if say: self.report(A, q, side, touch, say, best)
        self.cost = best; return A, q

    def report(self, H, pose, side, touch=(), say="", cost=0):
        P, *_ = self.skin(H, pose, side); g_ = self.gap(P); out = {k: round(float(np.percentile(g_[self.pads[k]], 12)), 1) for k in touch}; bad = {k: v for k, v in out.items() if v > .8}
        print(f"  hold {say}: cost {cost:.0f}, deepest {max(0, -g_.min()):.1f} mm, {int((g_ < -2).sum())} points under 2 mm, pads off the surface {bad or 'none'}", flush=True); return -g_.min(), out


def tree(objs, voxel=.0016):
    """Outer skin of all parts melted together, so that inside and outside are certain."""
    v, f = [], []
    for o in objs:
        n = len(v); v += [q.co.copy() for q in o.data.vertices]; f += [tuple(i + n for i in p.vertices) for p in o.data.polygons]
    me = bpy.data.meshes.new("t"); me.from_pydata(v, [], f); o = bpy.data.objects.new("t", me); bpy.context.scene.collection.objects.link(o); r = o.modifiers.new("r", "REMESH"); r.mode, r.voxel_size = "VOXEL", voxel
    b = BVHTree.FromObject(o, bpy.context.evaluated_depsgraph_get()); bpy.data.objects.remove(o); bpy.data.meshes.remove(me); return b


def put_hand(x, y, at, to):
    """Hand matrix in drawing space (mm) from the finger direction, a hint for +y, and one point of the hand that must lie on a point of the gun. y is given in the hand's own proper frame."""
    x = V(x).normalized(); y = V(y); y = (y - x * y.dot(x)).normalized(); R = Matrix((x, y, x.cross(y))).transposed(); return Matrix.Translation(V(to) - R @ V(at)) @ R.to_4x4()


def relaxed(**k): return {**{f: (16, 24, 14, 0) for f in FING}, "thumb": (12, 0, 6, 10, 8), **k}


def grips(name, G):
    """Every hold a hand takes on this gun: {hold: (side, hand matrix in drawing space, finger pose)}."""
    solid = [o for n, o in G.obj.items() if n not in ("shell", "spent", "loader")]; S = Holder(solid); out = {}; F3 = ("middle", "ring", "pinky"); wrap = {**{f"{k}_{i}": w for k in F3 for i, w in ((1, .25), (2, .6), (3, 1.2))}, "root": .6, "heel": .4, "ball": .9, "web": 2.2}
    def right(x, y, at, to, trig, thumb, th=(40, 0, 2, 12, 10), index=(6, 58, 30, 2), start=dict(middle=(64, 40, 20), ring=(60, 40, 20), pinky=(56, 40, 20)), free_=(1, 1), way=None, top=None, **k):
        """x: fingers, y: thumb side, `at` of the hand lies on `to` of the gun; trig, thumb: where their pads go."""
        way = np.array(V(way or x).normalized()); fit, best = Fit(S, put_hand(x, y, at, to) @ V((66, 0, -24))), None; w = {**wrap, "thumb_3": 1.1, "thumb_2": .5, "index_3": .8, **k}; aims = [("index_3", .55, trig, 1), ("thumb_3", .6, thumb, .3)]
        for out_, roll in ((0, 0), (14, 0), (14, 12), (26, 0)):             # several ways to take hold; the best one stays
            H = put_hand(x, y, at, to); H = Matrix.Translation(V(to)) @ RY(-out_) @ Matrix.Translation(-V(to)) @ H @ T(*at) @ RX(roll) @ T(*at).inverted()
            H, _ = fit.solve(H @ T(0, 0, 20), relaxed(thumb=th), 0, dict(root=.8, heel=.4, ball=1, web=2, edge=.4), (), (3, 1.5), 24, palm=True, way=way, top=top); q = S.close(H, {**relaxed(), "index": index, "thumb": th}, 0, F3, start=start); H, q = fit.solve(H, q, 0, w, aims, free_, 34, way=way, top=top)
            if best is None or fit.cost < best[0]: best = fit.cost, H, q
        fit.report(*best[1:], 0, w, f"{name} right", best[0]); return 0, *best[1:]
    def left(x, z, at, to, thumb, th=(8, 6, 6, 14, 12), free_=(1, 1), **k):
        """x: fingers, z: back of the hand."""
        x, z = V(x).normalized(), V(z); z = (z - x * z.dot(x)).normalized(); H = put_hand(x, z.cross(x), (at[0], -at[1], at[2]), to); fit = Fit(S, H @ V((66, 0, -24))); H, _ = fit.solve(H @ T(0, 0, 14), relaxed(thumb=th), 1, dict(root=1, heel=.3, ball=.7, edge=.5), (), (2, 1), 24, palm=True); q = S.close(H, relaxed(thumb=th), 1); w = {**wrap, "index_1": .5, "index_2": .8, "index_3": 1.2, "thumb_3": 1, "thumb_2": .5, "web": .4, "heel": .3, **k}
        return 1, *fit.solve(H, q, 1, w, [("thumb_3", .6, thumb, .16)], free_, say=f"{name} left")
    if hasattr(G, "hold"): out.update(G.hold(right, left))                  # the guns of arsenal2.py say it themselves
    elif name == "alderman":
        out["r"] = right((.97, -.24, 0), (.24, .97, 0), (58, 34, -13), (-37, -26, 0), (18, -52, 0), (8, -30, -15), way=(.90, -.22, .36), th=(44, 2, 0, 12, 12))
    elif name == "harbor":
        out["r"] = right((.96, -.06, .26), (.06, .99, 0), (58, 34, -13), (-97, -15, 3), (10, -62, 0), (-62, -26, -17), way=(.95, .02, .30), top=-22); out["l"] = left((.40, .10, .90), (.05, -1, .10), (74, 0, -15), (346, -50.5, 0), (366, -24, -21))
    elif name == "riveter":
        out["r"] = right((.97, -.24, 0), (.24, .97, 0), (58, 34, -13), (-60, -60, 0), (10, -60, 0), (-24, -66, -14), way=(.90, -.22, .36), th=(44, 2, 0, 12, 12)); out["l"] = left((.40, .10, .90), (.05, -1, .10), (74, 0, -15), (228, -43, 0), (246, -20, -17))
    else:
        out["r"] = right((.94, -.30, .10), (.30, .95, 0), (58, 34, -13), (-113, -17, 3), (-4, -62, 0), (-78, -28, -18), way=(.93, -.12, .30), top=-14); out["l"] = left((.40, .10, .90), (.05, -1, .10), (74, 0, -15), (232, -40, 0), (252, -16, -20))
    return out


# ------------------------------------------------------------------------------------------------ first-person clips
# View space is drawn like a gun: x ahead, y up, z to the right, millimetres, the eye at 0.
FPS = 30
HIP = {"alderman": ((385, -98, 98), (-2.0, 3.0, 2)), "harbor": ((345, -138, 108), (-3.0, 1.5, 4)), "riveter": ((345, -136, 108), (-3.0, 1.5, 3)), "longshore": ((350, -146, 108), (-2.5, 1.0, 4))}
SHOULDER = (V((-110, -300, 215)), V((-60, -300, -190)))
POLE = (V((-.35, -.80, .50)), V((-.30, -.85, -.42)))
RELOAD = {"alderman": 2.2, "harbor": .55, "riveter": 2.8, "longshore": 2.6}


def pose6(p, r=(0, 0, 0)):
    """Place and turn: yaw to the right, pitch up, roll clockwise, degrees."""
    return T(*p) @ RY(-r[0]) @ RZ(r[1]) @ RX(r[2])


def free(at, x, z, on=(0, 0, 0)):
    """A hand in view space: fingers along x, back of the hand toward z, point `on` of the hand at `at`."""
    x, z = V(x).normalized(), V(z); z = (z - x * z.dot(x)).normalized(); return put_hand(x, z.cross(x), on, at)


def curl(a, th=None, spread=0, index=None):
    """A plain hand: a from 0 open to 1 fist."""
    q = {k: (6 + 72 * a, 10 + 84 * a, 6 + 52 * a, spread * s) for k, s in (("index", 1), ("middle", .2), ("ring", -.5), ("pinky", -1.2))}
    if index is not None: q["index"] = (6 + 72 * index, 10 + 84 * index, 6 + 52 * index, spread)
    return {**q, "thumb": th or (10 + 42 * a, 8 - 14 * a, 4 + 8 * a, 6 + 26 * a, 6 + 34 * a)}


def ease(t): t = min(1, max(0, t)); return t * t * (3 - 2 * t)


def ramp(keys, t):
    """Smooth curve through (time, value) or (time, tuple) keys."""
    if not isinstance(keys[0][1], (tuple, list)): return float(c.spline(np.array(float(t)), [k[0] for k in keys], [k[1] for k in keys])) if len(keys) > 1 else keys[0][1]
    return [float(c.spline(np.array(float(t)), [k[0] for k in keys], [k[1][i] for k in keys])) if len(keys) > 1 else keys[0][1][i] for i in range(len(keys[0][1]))]


class Clip:
    """gun: keys of (place, turn) offsets from the hip pose about the grip. parts: {part: keys of (dx, dy, dz, yaw, pitch, roll)} about its pivot.
    right, left: keys (time, hold) where hold = (frame, hand matrix, finger pose[, arc]) and frame is 'view', 'gun' or a part's name; items likewise {node: keys (time, frame, matrix)}."""

    def __init__(self, dur, gun=None, parts=None, right=None, left=None, items=None, loop=False, events=None, aim=None):
        self.dur, self.gun, self.parts, self.right, self.left, self.items, self.loop, self.events, self.aim = dur, gun or [(0, (0,) * 6)], parts or {}, right, left, items or {}, loop, events or {}, aim


def evaluate(clip, name, G, t):
    """State at time t: gun matrix, part offsets, both hands, items; all in view space."""
    base = pose6(*HIP[name]) if name else T(); o = ramp(clip.gun, t); piv = T(-60, -60, 0)
    g0 = base @ piv @ pose6(o[:3], o[3:]) @ piv.inverted(); frames, parts = {"view": Matrix.Identity(4), "gun": g0}, {}
    for n, ks in clip.parts.items():
        d = ramp(ks, t); q = T(*(GUN.inverted() @ (G.piv[n] * 1000))) if G else T(); parts[n] = q @ pose6(d[:3], d[3:]) @ q.inverted()
    for n in (G.parts if G else ()):
        m, k = parts.get(n, Matrix.Identity(4)), G.par[n]
        while k: m = parts.get(k, Matrix.Identity(4)) @ m; k = G.par[k]
        frames[n] = g0 @ m
    def item(ks):
        a = [k for k in ks if k[0] <= t] or [ks[0]]; b = [k for k in ks if k[0] > t]; A = frames[a[-1][1]] @ a[-1][2]
        if not b: return A
        B = frames[b[0][1]] @ b[0][2]; s = ease((t - a[-1][0]) / (b[0][0] - a[-1][0])) if t > a[-1][0] else 0; return mixm(A, B, s)
    items = {n: item(ks) for n, ks in clip.items.items()}; frames.update(items)
    def hand(ks):
        a = [k for k in ks if k[0] <= t] or [ks[0]]; b = [k for k in ks if k[0] > t]; fa, Ha, qa = a[-1][1][:3]; A = frames[fa] @ Ha
        if not b: return A, qa
        fb, Hb, qb = b[0][1][:3]; B = frames[fb] @ Hb; u = (t - a[-1][0]) / max(1e-6, b[0][0] - a[-1][0]) if t > a[-1][0] else 0; s = ease(u); M = mixm(A, B, s); arc = b[0][1][3] if len(b[0][1]) > 3 else None
        if arc: M.translation += V(arc) * math.sin(math.pi * s)
        f = ease(min(1, u * 1.15)) if fa == fb else s; return M, {k: tuple(x + (y - x) * f for x, y in zip(qa[k], qb[k])) for k in qa}
    return dict(gun=g0, parts=parts, hands=(hand(clip.right), hand(clip.left)), items=items)


def mixm(A, B, s):
    if s <= 0: return A.copy()
    if s >= 1: return B.copy()
    return Matrix.Translation(A.translation.lerp(B.translation, s)) @ A.to_quaternion().slerp(B.to_quaternion(), s).to_matrix().to_4x4()


def limb(W, side):
    """Shoulder, elbow and the three arm matrices for a hand at W (view space, mm). Thumb up with the elbow below is the arm's zero turn."""
    S, L1, L2 = SHOULDER[side].copy(), UPPER * 1000, FORE * 1000; w = W.translation; d = w - S; far = (L1 + L2) * .975
    if d.length > far: S = w - d.normalized() * far; d = w - S
    L = max(d.length, 120); u = d.normalized(); p = POLE[side] * .45 + (w - (W.to_3x3() @ V((1, 0, 0))) * L2 - S) / L1; p = (p - u * p.dot(u)).normalized()   # the elbow goes where the wrist stays straight
    ca = max(-1, min(1, (L1 * L1 + L * L - L2 * L2) / (2 * L1 * L))); E = S + u * L1 * ca + p * L1 * math.sqrt(1 - ca * ca)
    x = (w - E).normalized(); y0 = -p if side == 0 else p; y0 = (y0 - x * y0.dot(x)).normalized(); z0 = x.cross(y0); h = W.to_3x3() @ V((0, 1, 0)); h = h - x * h.dot(x); a = math.atan2(h.dot(z0), h.dot(y0)) if h.length > .15 else 0
    F = Matrix((x, y0, z0)).transposed(); xu = (E - S).normalized(); yu = (y0 - xu * y0.dot(xu)).normalized(); U = Matrix((xu, yu, xu.cross(yu))).transposed()
    bend = math.degrees(math.acos(max(-1, min(1, x.dot(W.to_3x3() @ V((1, 0, 0)))))))
    return dict(upperarm=Matrix.Translation(S) @ U.to_4x4(), lowerarm=Matrix.Translation(E) @ (F @ Matrix.Rotation(a * .35, 3, "X")).to_4x4(), twist=Matrix.Translation(w) @ (F @ Matrix.Rotation(a * .85, 3, "X")).to_4x4()), bend, math.degrees(a)


OUT_L = ("view", free((120, -470, -210), (.8, .3, .3), (-.3, .4, -.8)), curl(.45)); OUT_R = ("view", free((60, -480, 260), (.8, .3, -.2), (-.3, .4, .8)), curl(.45))
"""Hands waiting out of sight."""


def bag_at(top, x, y, z, turn): return pose6((x, y, z), turn) @ RY(90) @ T(0, -top, 0)


def bag_left(G):
    """The left fist round the grip of a loot bag."""
    top = G.sock["grip"][1]; S = Holder(list(G.obj.values())); H = S.seat(free((0, top + 13, 0), (-.05, .02, 1), (0, 1, .02), (82, 0, -16)), REST, 1); q = S.close(H, curl(.1, th=(38, -4, 4, 28, 20)), 1, start={k: (32, 35, 21) for k in FING})
    return top, H, S.reach(H, q, "thumb", (-26, top - 4, 8), 1, home=q["thumb"])[0]


def gun_clips(name, G, H, bag=None):
    """Everything the player does with one gun. H: the holds from grips(). bag: from bag_left()."""
    r = ("gun",) + H["r"][1:]; C = {}; two = "l" in H; l = ("slide" if name == "harbor" else "gun",) + H["l"][1:] if two else OUT_L; S = Holder([o for n, o in G.obj.items() if n not in ("shell", "spent", "loader")])
    still = dict(right=[(0, r)], left=[(0, l)]); trig = {"trigger": [(0, (0, 0, 0, 0, 0, 0)), (.03, (0, 0, 0, 0, -16, 0)), (.12, (0,) * 6)]}; Z = (0,) * 6
    pull = {**H["r"][2], "index": tuple(a + b for a, b in zip(H["r"][2]["index"], (3, 8, 6, 0)))}; press = ("gun", H["r"][1], pull)
    fireR = [(0, r), (.03, press), (.14, r)]
    breath = lambda k=1.0, N=3.2: [(0, Z), (N * .25, (0, 1.6 * k, .8 * k, .10 * k, .28 * k, .1)), (N * .5, (0, 2.6 * k, 0, .2 * k, .40 * k, .2)), (N * .75, (0, 1.2 * k, -.7 * k, .08 * k, .2 * k, .05)), (N, Z)]
    C["idle"] = Clip(3.2, breath(), loop=True, **still)
    C["walk"] = Clip(.96, [(0, (0, 0, -4, -.4, -.3, -.6)), (.12, (2, -5, -2, -.2, -.6, -.3)), (.24, (0, 2, 2, .2, .1, .4)), (.48, (0, 0, 5, .5, -.3, .8)), (.60, (2, -5, 2.5, .2, -.6, .4)), (.72, (0, 2, -1, -.2, .1, -.2)), (.96, (0, 0, -4, -.4, -.3, -.6))], loop=True, **still)
    if two: s0 = (-40, -44, -26, -44, 15, 20); s1 = lambda k: tuple(a + b for a, b in zip(s0, k))
    else: s0 = (-40, -12, -4, -16, 36, -10); s1 = lambda k: tuple(a + b for a, b in zip(s0, k))
    C["sprint"] = Clip(.62, [(0, s1((0, 0, -14, -2, -1, -3))), (.10, s1((3, -13, -6, -1, -3.5, -1))), (.31, s1((0, 5, 14, 2.5, 1, 3))), (.41, s1((3, -13, 6, 1, -3.5, 1))), (.62, s1((0, 0, -14, -2, -1, -3)))], loop=True, **still)
    down = (-90, -330, 40, 8, -38, 10); C["draw"] = Clip(.55 if two else .45, [(0, down), (.26, (6, -26, 4, 1, 7, -4)), (.40, (0, 3, 0, 0, -1, 0)), (.55 if two else .45, Z)], right=[(0, r)], left=[(0, OUT_L if two else l), (.12, OUT_L), (.38, l)] if two else [(0, l)])
    C["away"] = Clip(.32, [(0, Z), (.08, (0, 6, 0, 0, 2, 0)), (.32, down)], **still)
    # over a wall: the gun goes high and back in the right hand, the left lands flat on the edge and pushes the body past it. The page runs it with the climb
    flat = lambda *p: ("view", free(p, (.93, -.02, .36), (.10, .99, -.05), (90, 0, -16)), curl(.10, th=(4, 22, 2, 6, 6), spread=5)); high = (-52, 14, 46, 10, 20, 20)
    C["vault"] = Clip(1.0, [(0, Z), (.20, high), (.70, tuple(k * .8 for k in high)), (1.0, Z)], right=[(0, r)], left=[(0, l), (.17, flat(485, -158, -146)), (.32, flat(470, -170, -146)), (.62, flat(360, -300, -166)), (.76, flat(330, -430, -200)), (1.0, l)])
    # a loot bag in the left fist, the gun alone in the right
    if bag:
        top, bh, bq = bag; at = lambda *k: ("view", bag_at(top, *k)); fist = ("bag", bh, bq); one = (-14, -14, 22, 3, 2, 7) if two else (-6, -10, 14, 2, 1, 4); sink = (430, -560, -250, (-10, -14, 6)); hang = (505, -190, -258, (-7, 12, -5))
        C["carry_in"] = Clip(.30, [(0, Z), (.30, one)], right=[(0, r)], left=[(0, l), (.07, fist), (.30, fist)], items={"bag": [(0, *at(*sink)), (.06, *at(*sink)), (.30, *at(*hang))]})
        C["carry"] = Clip(1.6, [(0, one), (.8, tuple(a + b for a, b in zip(one, (0, 2.4, 0, .1, .4, .2)))), (1.6, one)], right=[(0, r)], left=[(0, fist)], items={"bag": [(0, *at(*hang)), (.8, *at(505, -194, -258, (-7, 11, -4))), (1.6, *at(*hang))]}, loop=True)
        C["carry_out"] = Clip(.20, [(0, one), (.20, Z)], right=[(0, r)], left=[(0, fist), (.03, fist), (.19, l), (.20, l)], items={"bag": [(0, *at(*hang)), (.13, *at(*sink)), (.20, *at(*sink))]})
        C["carry_throw"] = Clip(.55, [(0, one), (.12, tuple(k * 1.6 for k in one)), (.30, (8, 6, -6, -3, 1, -3)), (.55, Z)], right=[(0, r)], left=[(0, fist), (.23, fist), (.31, ("view", free((560, -20, -170), (.92, .30, .2), (-.25, .85, -.4), (80, 0, -16)), curl(.06))), (.53, l), (.55, l)], items={"bag": [(0, *at(*hang)), (.10, *at(330, -330, -270, (-20, -16, -12))), (.24, *at(560, -120, -150, (4, 24, 4))), (.32, *at(1000, 40, -60, (10, 40, 8))), (.36, "view", T(0, -3000, 0))]}, events={"release": .25})
    # shout and point with the free hand; the gun dips
    pt = lambda *a: ("view", free(*a), curl(.92, index=.02, th=(34, -4, 6, 30, 20)))
    C["point"] = Clip(1.05, [(0, Z), (.22, (-26, -22, 14, 5, -5, 6)), (.72, (-24, -20, 14, 5, -5, 6)), (1.05, Z)], right=[(0, r)], left=[(0, l), (.10, l), (.27, pt((452, -58, -120), (.97, .10, .20), (.05, .9, -.42)) + ((0, 40, -40),)), (.36, pt((492, -46, -112), (.98, .10, .18), (.05, .9, -.42))), (.68, pt((486, -50, -112), (.98, .08, .18), (.05, .9, -.42))), (.98, l), (1.05, l)], events={"shout": .22})
    # melee: the revolver whips, long guns strike with the butt
    if two: C["melee"] = Clip(.62, [(0, Z), (.13, (-58, 24, 46, 26, 22, -22)), (.235, (112, 52, -92, -64, 10, -58)), (.30, (118, 40, -104, -72, 4, -60)), (.46, (20, -4, -20, -18, 4, -14)), (.62, Z)], events={"hit": .235}, **still)
    else: C["melee"] = Clip(.52, [(0, Z), (.13, (-70, 96, 40, 12, 46, -14)), (.22, (60, 30, -70, -22, -24, 26)), (.28, (62, -8, -96, -30, -44, 34)), (.52, Z)], events={"hit": .21}, **still)
    # throw a bag with the left while the gun waits: the bag hangs from the fist by its strap
    if name == "alderman":
        C["fire"] = Clip(.34, [(0, Z), (.035, (-26, 17, 2, .8, 9.5, -2.5)), (.09, (-20, 20, 2, .6, 10.5, -2)), (.20, (-5, 4, 0, .1, 1.8, 0)), (.34, Z)], {**trig, "hammer": [(0, (0, 0, 0, 0, -34, 0)), (.012, Z), (.17, Z), (.34, Z)], "cylinder": [(0, (0, 0, 0, 0, 0, -60)), (.02, (0, 0, 0, 0, 0, -60)), (.10, Z)]}, fireR, [(0, l)], events={"shot": 0})
        C["dry"] = Clip(.26, [(0, Z), (.05, (0, -2, 0, 0, -1.2, 0)), (.26, Z)], {**trig, "hammer": [(0, Z), (.06, (0, 0, 0, 0, 30, 0)), (.08, Z), (.26, Z)]}, fireR, [(0, l)], events={"click": .08})
        lo = Holder([G.obj["loader"]]); LH = free((-30, 0, 0), (.98, -.05, .1), (0, .5, -.86), (118, -30, -34)); lq = curl(.42, th=(46, -4, 4, 22, 16))
        LH = free((-15, 0, 0), (.90, -.30, .30), (-.25, .2, -.95), (150, -14, -40)); lq = lo.close(LH, curl(.2), 1, ("index", "middle", "ring"), start=dict(index=(18, 12, 6), middle=(22, 14, 8), ring=(24, 16, 10))); lq = {**lq, "thumb": (52, -2, 6, 26, 12)}; lq, _ = lo.reach(LH, lq, "thumb", (-15, -5, -6), 1, home=lq["thumb"])
        cy = (g.CYL[0], g.CYL[1], 0); push = ("cylinder", put_hand((.35, .25, .90), (-.9, .3, .2), (150, 0, -14), (24, -4, -18)), curl(.22)); hold = ("gun", put_hand((.62, .30, .72), (-.74, .40, .5), (92, 0, -22), (30, -28, -36)), curl(.30, th=(0, 14, 8, 10, 8)))
        rod = lambda d: ("gun", put_hand((-.10, -.35, .93), (-.90, .4, .1), (86, 0, -20), (118 - d, -62, -30)), curl(.28))
        tilt = (-52, 24, -66, 10, 34, 24); up = (-60, 52, -70, 6, 64, 16); dn = (20, 20, -88, -10, 15, 28); opn = (0, 0, 0, 0, 0, -88); E = 1.0
        def rev(empty):
            k = 1.0; T0 = 2.2
            return Clip(T0, [(0, Z), (.20, tilt), (.44, up), (.60, (-66, 66, -70, 6, 68, 16)), (.68, (-58, 44, -70, 6, 62, 16)), (1.00, dn), (1.60, dn), (1.80, tilt), (1.98, (-14, 4, -10, 3, 6, -6)), (T0, Z)],
                {"crane": [(0, Z), (.20, Z), (.36, (0, 0, 0, 0, 0, -84)), (1.70, (0, 0, 0, 0, 0, -84)), (1.80, Z), (T0, Z)], "ejector": [(0, Z), (.54, Z), (.60, (-22, 0, 0, 0, 0, 0)), (.68, (-22, 0, 0, 0, 0, 0)), (.76, Z), (T0, Z)], "cylinder": [(0, Z), (1.40, Z), (1.52, (0, 0, 0, 0, 0, 24)), (1.80, (0, 0, 0, 0, 0, 24)), (1.88, Z), (T0, Z)], "rounds": [(0, Z), (.55, Z), (.62, (-34, 0, 0, 0, 0, 0)), (.74, (-420, -60, 30, 0, 0, 0)), (.76, (-3000, 0, 0, 0, 0, 0)), (1.42, (-3000, 0, 0, 0, 0, 0)), (1.44, Z), (T0, Z)]},
                [(0, r)], [(0, OUT_L), (.16, hold), (.34, hold), (.50, ("ejector", put_hand((-.45, .30, .84), (-.2, -.95, .2), (80, 0, -18), (144, -14, -4)), curl(.12))), (.70, ("ejector", put_hand((-.45, .30, .84), (-.2, -.95, .2), (80, 0, -18), (144, -14, -4)), curl(.12))), (.95, ("view", free((150, -430, -190), (.8, .3, .3), (-.3, .4, -.8)), lq)), (1.02, ("view", free((150, -430, -190), (.8, .3, .3), (-.3, .4, -.8)), lq)), (1.36, ("loader", LH, lq)), (1.50, ("loader", LH, lq)), (1.62, ("loader", LH, {**lq, "index": (8, 10, 6, 6), "thumb": (30, 14, 0, 4, 2)})), (1.78, push), (1.84, push), (T0, OUT_L)],
                {"loader": [(0, "view", T(0, -3000, 0)), (.99, "view", T(0, -3000, 0)), (1.00, "view", free((150, -430, -190), (.8, .3, .3), (-.3, .4, -.8)) @ LH.inverted()), (1.34, "cylinder", T(-46, g.CYL[1], 0)), (1.44, "cylinder", T(-21 + 0, g.CYL[1], 0)), (1.52, "cylinder", T(-21, g.CYL[1], 0) @ RX(24)), (1.62, "cylinder", T(-40, g.CYL[1] - 4, -8)), (1.90, "view", T(300, -420, -200)), (1.96, "view", T(0, -3000, 0))]},
                events={"open": .30, "eject": .58, "insert": 1.42, "close": 1.80, "ready": 2.05})
        C["reload"] = rev(False); C["reload_empty"] = C["reload"]
    if name == "harbor":
        back = (-94, 0, 0, 0, 0, 0); kick = [(0, Z), (.035, (-44, 13, 2, 1.0, 5.2, -2)), (.10, (-34, 14, 2, .8, 5.0, -2)), (.22, (-8, 2, 0, .2, .8, .5))]
        C["fire"] = Clip(.88, kick + [(.34, (-10, -5, 3, 2.0, -2.0, 7)), (.44, (-20, -7, 4, 2.4, -1.0, 9)), (.60, (6, -3, 1, .8, -1.6, 4)), (.88, Z)], {**trig, "slide": [(0, Z), (.26, Z), (.42, back), (.46, back), (.60, Z), (.88, Z)], "bolt": [(0, Z), (.26, Z), (.42, (-78, 0, 0, 0, 0, 0)), (.46, (-78, 0, 0, 0, 0, 0)), (.60, Z), (.88, Z)], "lifter": [(0, Z), (.40, Z), (.46, (0, 0, 0, 0, 12, 0)), (.58, (0, 0, 0, 0, 12, 0)), (.64, Z)]}, fireR, [(0, l)], events={"shot": 0, "back": .36, "eject": .41, "forward": .56})
        C["dry"] = Clip(.26, [(0, Z), (.05, (0, -2, 0, 0, -1, 0)), (.26, Z)], trig, fireR, [(0, l)], events={"click": .05})
        sh = Holder([G.obj["shell"]]); SH = put_hand((.86, .18, .48), (-.45, .1, .88), (118, 4, -21), (30, -12, 0)); sq = sh.close(SH, curl(.2), 1, ("index", "middle", "ring"), start=dict(index=(14, 16, 8), middle=(16, 18, 8), ring=(18, 20, 10))); sq = {**sq, "thumb": (40, 0, 4, 22, 14)}; sq, _ = sh.reach(SH, sq, "thumb", (20, 0, -10.5), 1, home=sq["thumb"])
        load = (-34, 26, -26, 6, 16, -34); low = ("view", free((190, -430, -120), (.8, .3, .3), (-.3, -.6, -.6)), sq); at = T(48, -72, 0) @ RZ(12); inn = T(70, -43, 0); lost = T(0, -3000, 0)
        push = {**sq, "index": (30, 30, 16, 2), "thumb": (30, 6, 4, 8, 4)}; bring = lambda t: [(t, low), (t + .22, ("shell", SH, sq)), (t + .34, ("shell", SH, push)), (t + .40, ("gun", free((46, -64, -14), (.80, .34, .50), (.2, -.9, -.3), (118, 4, -21)), push)), (t + .55, low)]
        slip = lambda t: [(t, "view", low[1] @ SH.inverted()), (t + .22, "gun", at), (t + .34, "gun", inn), (t + .41, "gun", inn), (t + .42, "view", lost), (t + .54, "view", lost), (t + .549, "view", low[1] @ SH.inverted())]
        C["reload_in"] = Clip(.36, [(0, Z), (.36, load)], right=[(0, r)], left=[(0, l), (.36, low)], items={"shell": [(0, "view", lost)]})
        C["reload_shell"] = Clip(.55, [(0, load), (.24, tuple(a + b for a, b in zip(load, (0, 2, 0, 0, .8, -1)))), (.34, tuple(a + b for a, b in zip(load, (3, 6, -1, 0, 2.2, 1.5)))), (.55, load)], {"lifter": [(0, Z), (.24, Z), (.32, (0, 0, 0, 0, 10, 0)), (.40, (0, 0, 0, 0, 10, 0)), (.48, Z), (.55, Z)]}, [(0, r)], bring(0), {"shell": slip(0)}, events={"insert": .33})
        C["reload_out"] = Clip(.36, [(0, load), (.26, (4, -4, 0, 0, -1, 2)), (.36, Z)], right=[(0, r)], left=[(0, low), (.28, l), (.36, l)], items={"shell": [(0, "view", lost)]})
        C["reload_out_empty"] = Clip(.80, [(0, load), (.24, (-10, 8, -8, 4, 5, -10)), (.36, (-22, 4, -6, 5, 6, -8)), (.50, (10, -4, 0, 1, -2, 4)), (.80, Z)], {"slide": [(0, Z), (.26, Z), (.38, back), (.42, back), (.52, Z), (.80, Z)], "bolt": [(0, Z), (.26, Z), (.38, (-78, 0, 0, 0, 0, 0)), (.42, (-78, 0, 0, 0, 0, 0)), (.52, Z), (.80, Z)]}, [(0, r)], [(0, low), (.24, l), (.80, l)], {"shell": [(0, "view", lost)]}, events={"back": .32, "forward": .48})
    if name == "riveter":
        C["fire"] = Clip(.19, [(0, Z), (.022, (-13, 3.2, 1, .5, 1.5, -1.2)), (.060, (-5, 2.2, 0, .2, .9, -.5)), (.12, (-1, .4, 0, 0, .1, 0)), (.19, Z)], {"trigger": [(0, (0, 0, 0, 0, -14, 0)), (.10, (0, 0, 0, 0, -14, 0)), (.16, Z)], "bolt": [(0, (62, 0, 0, 0, 0, 0)), (.012, (62, 0, 0, 0, 0, 0)), (.060, Z), (.19, Z)], "rotor": [(0, (0, 0, 0, 0, 0, -9)), (.06, Z), (.19, Z)]}, [(0, press), (.10, press), (.17, r)], [(0, l)], events={"shot": 0, "eject": .03})
        C["dry"] = Clip(.26, [(0, Z), (.04, (3, -1.5, 0, 0, -.8, 0)), (.26, Z)], {**trig, "bolt": [(0, Z), (.035, (62, 0, 0, 0, 0, 0)), (.26, (62, 0, 0, 0, 0, 0))]}, fireR, [(0, l)], events={"click": .035})
        dh = Holder([G.obj["drum"]]); DH = put_hand((.55, .42, .72), (-.74, -.1, .62), (76, 0, -18), (84, -150, -36)); DH = free((82, -164, -6), (.22, .06, .97), (.05, -.97, -.2), (76, 0, -18)); DH = dh.seat(DH, REST, 1); dq = dh.close(DH, curl(.1), 1, start={k: (6, 10, 6) for k in FING}); dq["thumb"] = (0, 14, 4, 14, 8); dq, _ = dh.reach(DH, dq, "thumb", (84, -118, -60), 1, home=dq["thumb"]); dr = ("drum", DH, dq)
        kn = Holder([G.obj["bolt"]]); KH = free((26, 4, -44), (.10, .62, .78), (.95, .1, .1), (118, 14, -20)); KH = free((30, 6, -50), (.15, .80, .58), (.92, -.30, .20), (122, 10, -16)); kq = curl(.52, th=(26, 0, 6, 30, 16)); knob = ("bolt", KH, kq)
        tl = (-30, 26, -40, 10, 14, 26); tl2 = (-26, 34, -42, 12, 20, 30); out = (0, -60, -8, 0, 0, 0); gone = (30, -430, -150, 30, 0, 20)
        def smg(empty):
            T0 = 2.8 if not empty else 3.3; e = [] if not empty else [(2.36, knob), (2.40, knob), (2.60, knob), (2.72, knob)]
            keys = [(0, Z), (.24, tl), (.40, tl), (.50, (-28, 16, -40, 10, 8, 26)), (.95, tl), (1.50, tl2), (1.66, (-26, 46, -42, 12, 25, 30)), (1.80, tl2)] + ([(2.20, (-30, 0, -26, 14, 4, -22)), (2.40, (-32, -2, -26, 14, 4, -24)), (2.56, (-54, -6, -26, 16, 2, -26)), (2.72, (-30, 0, -24, 12, 3, -20)), (3.10, (0, 2, 0, 0, 1, 0)), (T0, Z)] if empty else [(2.30, (2, 4, -4, 2, 2, 4)), (2.55, (0, -2, 0, 0, -.6, 0)), (T0, Z)])
            return Clip(T0, keys, {"drum": [(0, Z), (.36, Z), (.50, out), (.82, gone), (.98, gone), (1.44, (0, -52, -4, 0, 0, 4)), (1.56, (0, -40, 0, 0, 0, 0)), (1.66, Z), (T0, Z)], **({"bolt": [(0, (62, 0, 0, 0, 0, 0)), (2.40, (62, 0, 0, 0, 0, 0)), (2.56, Z), (T0, Z)]} if empty else {})}, [(0, r)], [(0, l), (.28, dr), (1.76, dr)] + (e + [(3.02, l), (T0, l)] if empty else [(2.22, l), (T0, l)]), events={"out": .46, "in": 1.64, **({"bolt": 2.5} if empty else {}), "ready": T0 - .2})
        C["reload"], C["reload_empty"] = smg(False), smg(True)
    if name == "longshore":
        bo = Holder([G.obj["bolt"]]); BH = free((-66, -36, 62), (.62, -.10, -.78), (.10, .55, .60), (112, 12, -20)); BH = free((-64, -34, 60), (.80, .20, -.56), (.35, .35, .87), (118, 16, -19)); bq = curl(.50, th=(38, -4, 4, 24, 18)); bk = ("bolt", BH, bq)
        lift, open_ = (0, 0, 0, 0, 0, -58), (-86, 0, 0, 0, 0, -58); bolt = lambda t: [(0, Z), (t, Z), (t + .09, lift), (t + .19, open_), (t + .22, open_), (t + .32, lift), (t + .40, Z)]
        C["fire"] = Clip(.80, [(0, Z), (.04, (-50, 12, 3, 1.2, 4.8, -2)), (.12, (-30, 10, 2, .8, 3.0, -1.5)), (.24, (-10, 2, -4, 1.5, .6, -9)), (.44, (-20, 0, -6, 2.4, -.4, -13)), (.58, (0, 0, -4, 1.4, -1.0, -8)), (.80, Z)], {**trig, "bolt": bolt(.22) + [(.80, Z)]}, [(0, press), (.05, r), (.20, bk), (.63, bk), (.78, r), (.80, r)], [(0, l)], events={"shot": 0, "lift": .24, "eject": .39, "close": .55})
        C["dry"] = Clip(.26, [(0, Z), (.05, (0, -2, 0, 0, -1, 0)), (.26, Z)], trig, fireR, [(0, l)], events={"click": .05})
        mh = Holder([G.obj["magazine"]]); MH = free((70, -112, -2), (.40, .72, .57), (.2, -.55, -.8), (84, 0, -17)); MH = free((66, -86, -12), (.55, .48, .70), (.35, -.50, -.79), (80, 4, -16)); MH = mh.seat(MH, REST, 1); mq = mh.close(MH, curl(.15), 1, start={k: (14, 14, 8) for k in FING}); mq["thumb"] = (4, 16, 2, 8, 6); mq, _ = mh.reach(MH, mq, "thumb", (52, -76, -10), 1, home=mq["thumb"]); mg = ("magazine", MH, mq)
        tl = (-34, 24, -34, 8, 13, 22); gone = (-20, -420, -140, 20, 0, 10)
        def rifle(empty):
            T0 = 2.6 if not empty else 3.2; keys = [(0, Z), (.22, tl), (.44, (-34, 16, -34, 8, 9, 22)), (.90, tl), (1.36, (-32, 30, -34, 9, 16, 24)), (1.50, (-32, 40, -34, 9, 20, 24)), (1.66, tl)] + ([(1.98, (-20, 4, -14, 6, 2, -10)), (2.36, (-34, 2, -14, 7, 1, -16)), (2.62, (-6, 0, -8, 3, -1, -10)), (3.0, (0, 1, 0, 0, .4, 0)), (T0, Z)] if empty else [(2.16, (0, 4, -4, 2, 2, 2)), (2.38, (0, -2, 0, 0, -.5, 0)), (T0, Z)])
            return Clip(T0, keys, {"magazine": [(0, Z), (.34, Z), (.42, (-2, -8, 0, 0, -8, 0)), (.54, (-6, -70, -6, 0, -6, 0)), (.80, gone), (.92, gone), (1.30, (-4, -64, -4, 0, -5, 0)), (1.40, (-2, -34, 0, 0, -4, 0)), (1.50, Z), (T0, Z)], **({"bolt": [(k + (0 if k == 0 else 0), v) for k, v in bolt(2.02)] + [(T0, Z)]} if empty else {})}, [(0, r)] + ([(1.72, r), (1.98, bk), (2.46, bk), (2.74, r), (T0, r)] if empty else []), [(0, l), (.27, mg), (1.62, mg), (2.06, l), (T0, l)], events={"out": .42, "in": 1.48, **({"bolt": 2.2} if empty else {}), "ready": T0 - .2})
        C["reload"], C["reload_empty"] = rifle(False), rifle(True)
    if hasattr(G, "moves"): C.update(G.moves(name, G, H, l))
    return C


# ------------------------------------------------------------------------------------------------- painted tin masks
# Head space, millimetres: x forward from the head's axis, y above the chin, z to the wearer's right. Eyes at y 119, z 31 either way.
EYE = (119, 31)
TILE = dict(heron=(0, 0), moon=(1, 0), furnace=(0, 1), clock=(1, 1))        # quarters of the painted picture arsenal_masks_C.jpg
SPAN = (155.0, 90.0)                                                        # half size of a quarter in mm of arc and its middle height


def front():
    """Radius of the largest of our heads round the head's axis, smoothed: every mask clears every face."""
    if front.f is None:
        ph, y = np.meshgrid(np.radians(np.linspace(-110, 110, 89)), np.linspace(-30, 215, 99)); R = np.zeros(ph.shape)
        for P in (c.FACE, c.DETECTIVE, c.GUARD, c.CITIZEN, c.WOMAN):
            f, D = c.head_field(P), np.stack([np.sin(ph), -np.cos(ph), 0 * ph], -1).reshape(-1, 3); O = D * .22; O[:, 2] = c.CHIN + y.ravel() * .001
            p, _ = c.cast(f, O, -D, .21); r = np.hypot(p[:, 0], p[:, 1]).reshape(ph.shape) * 1000; R = np.maximum(R, np.where(np.abs(np.degrees(ph)) < 74, r, np.minimum(r, 82)))
        for _ in range(26):                                                  # soften, never cutting into the face
            Q = np.pad(R, 1, mode="edge"); R = np.maximum(R, (Q[2:, 1:-1] + Q[:-2, 1:-1] + Q[1:-1, 2:] + Q[1:-1, :-2] + 2 * Q[1:-1, 1:-1]) / 6)
        front.f = R + 4.5
    return front.f


front.f = None


def radius(a, y):
    """a: angle from straight ahead in degrees."""
    R = front(); i, j = np.clip((np.asarray(a, float) + 110) / 2.5, 0, 87.999), np.clip((np.asarray(y, float) + 30) / 2.5, 0, 97.999); i0, j0 = i.astype(int), j.astype(int); u, v = i - i0, j - j0
    return (R[j0, i0] * (1 - u) + R[j0, i0 + 1] * u) * (1 - v) + (R[j0 + 1, i0] * (1 - u) + R[j0 + 1, i0 + 1] * u) * v


class Mask(Gun):
    """A sheet of tin over the face: at(s, y) gives the point for s mm of arc and height y."""
    def __init__(self, name, at, thick=1.3):
        super().__init__("Mask_" + name); self.key, self.at, self.t = name.lower(), at, thick; self.p = self.part("mask")

    def off(self, s, y, h=0.0):
        a = V(self.at(s, y)); n = (V(self.at(s, y + 1)) - V(self.at(s, y - 1))).cross(V(self.at(s + 1, y)) - V(self.at(s - 1, y))).normalized(); n = n if n.x > -.2 else -n; return a + n * h

    def sheet(self, side, y0, y1, holes, nu=44, nv=46):
        """side(y): half width in mm of arc. holes: outlines in (s, y)."""
        S, B = [], []
        for j in range(nv + 1):
            y = y0 + (y1 - y0) * j / nv; w = side(y); S.append([self.off(w * (2 * i / nu - 1), y) for i in range(nu + 1)]); B.append([self.off(w * (2 * i / nu - 1), y, -self.t) for i in range(nu + 1)])
        n, m = nu + 1, nv + 1; v = [p for r in S for p in r] + [p for r in B for p in r]; k = n * m; f = []
        for j in range(nv):
            for i in range(nu): a = j * n + i; f += [(a, a + 1, a + n + 1, a + n), (k + a, k + a + n, k + a + n + 1, k + a + 1)]
        ed = [i for i in range(n)] + [j * n + nu for j in range(1, m)] + [nv * n + i for i in range(nu - 1, -1, -1)] + [j * n for j in range(nv - 1, 0, -1)]
        f += [(a, k + a, k + b, b) for a, b in zip(ed, ed[1:] + ed[:1])]
        cuts = []
        for o in holes:
            sx, sy = sum(q[0] for q in o) / len(o), sum(q[1] for q in o) / len(o); cuts.append((loft([[self.off(s, y, h) * 1 for s, y in o] for h in (-9, 9)]), None))
        self.edge = [self.off(*[(w := side(y0 + (y1 - y0) * (i // n) / nv)) * (2 * (i % n) / nu - 1), y0 + (y1 - y0) * (i // n) / nv]) for i in ed]
        self.p.add((v, f), "A_Paint_" + self.key, None, cuts=cuts, cutmat="A_Rust", sharp=48)

    def bead(self, pts, r, mat, h=0.0, n=6, closed=True): self.p.add(sweep([self.off(s, y, h) for s, y in pts], r, n, closed=closed), mat)

    def hem(self, r=1.5, mat="A_TinRim"): self.p.add(sweep([V(q) for q in self.edge[::2]], r, 6, closed=True), mat)

    def on(self, s, y, h=0.0):
        """Matrix standing on the sheet, local z outward, local y up."""
        n = (self.off(s, y, 1) - self.off(s, y, 0)).normalized(); up = V((0, 1, 0)); up = (up - n * up.dot(n)).normalized(); return Matrix.Translation(self.off(s, y, h)) @ Matrix((up.cross(n), up, n)).transposed().to_4x4()

    def strap(self, y=118, s=None):
        a = self.off(s, y, -1); b = self.off(-s, y, -1); bk = [(20, y + 3, 84), (-30, y + 6, 85), (-74, y + 9, 66), (-101, y + 11, 30), (-108, y + 11, 0)]
        q = [a] + [V(p) for p in bk] + [V((p[0], p[1], -p[2])) for p in bk[-2::-1]] + [b]
        if a.z < 0: q = [a] + [V((p[0], p[1], -p[2])) for p in bk] + [V(p) for p in bk[-2::-1]] + [b]
        self.p.add(sweep(cr(q, 5), [(-.8, -5), (.8, -5), (.8, 5), (-.8, 5)], up=(0, 1, 0)), "A_Strap", None, sharp=40)
        for w in (s, -s): self.p.rivet(3.4, self.on(w * .97, y, 0), "G_Brass", 10)


def ring_at(s, y, r, n=20, k=1.0): return [(s + r * math.cos(TAU * i / n), y + k * r * math.sin(TAU * i / n)) for i in range(n)]


def wrap_at(relief, squash=1.0):
    """Sheet that follows the face, with relief(s, y) added in mm."""
    def at(s, y):
        a = s / 100.0; r = float(radius(math.degrees(a), y)) + relief(s, y); return (r * math.cos(a), y, r * math.sin(a))
    return at


bump = lambda s, y, s0, y0, a, b, h: h * math.exp(-((s - s0) / a) ** 2 - ((y - y0) / b) ** 2)


def mask_uv(P, key):
    """Picture coordinates for corners of a sheet, in head space metres of Blender."""
    x, y, z = -P[:, 1] * 1000, (P[:, 2]) * 1000, -P[:, 0] * 1000; s = np.arctan2(z, x) * 100 if key in ("heron", "furnace") else z; tx, ty = TILE[key]
    u = np.clip(s / SPAN[0] * .5 + .5, .004, .996); v = np.clip((y - SPAN[1]) / SPAN[0] * .5 + .5, .004, .996); return np.stack([(tx + u) * .5, (ty + 1 - v) * .5], 1)


# The owner asked for masks of the 1950s (2026-12-28). The four designs and their printed faces live in masks.py; keep these names.
from kit import masks as _masks  # noqa: E402
SPAN, MASKS, paint_masks = _masks.SPAN, _masks.MASKS, _masks.paint


# ------------------------------------------------------------------------------------------------- things of the job
# Drawn standing on y = 0, front toward +x, millimetres. Held things have their handle's middle at the origin.
UP = RX(-90)                                                                # local z stands up


class Thing(Gun):
    def __init__(self, name): super().__init__(name); self.b = self.part("body")


def bag(kind):
    """Canvas duffel, 640 long, lying on its side. cash: fat and square with bundles showing at the zip; gold: small, dragged down by bars; goods: lumpy with a clock and candlestick."""
    M = Thing("Bag_" + kind); p = M.b; L, W, H = dict(cash=(620, 330, 285), gold=(560, 300, 185), goods=(640, 350, 300))[kind]; rnd = random.Random(kind); n, m = 60, 36; lump = [(rnd.uniform(-.42, .42), rnd.uniform(.4, 2.7), rnd.uniform(.10, .2), rnd.uniform(.35, .8), rnd.uniform(16, 40)) for _ in range(13 if kind == "goods" else 6)]
    def pt(t, a, h=0.0):                                                     # t along the bag -.5 .. .5, a round it from the ground up the right side
        e = 1 - max(0, abs(t) * 2 - .82) / .18 * .30 if abs(t) * 2 > .82 else 1; sag = dict(cash=.06, gold=.26, goods=.12)[kind] * math.cos(math.pi * t) ** 2 * 0; ex = dict(cash=.62, gold=.80, goods=.86)[kind]
        s, k = math.sin(a), -math.cos(a); z = W / 2 * e * math.copysign(abs(s) ** ex, s); y = H * e * (.5 + .5 * math.copysign(abs(k) ** ex, k)); up = max(0, k)
        if kind == "gold": y *= 1 - .30 * up * (1 - abs(2 * t)) ** .5; z *= 1.06 + .10 * (1 - up)
        b = sum(d * math.exp(-((t - u) / w) ** 2 - ((a if a > 0 else a + TAU) - v) ** 2 / q ** 2) for u, v, w, q, d in lump) * (1 if kind == "goods" else .45)
        f = 6.5 * math.sin(26 * t + 3 * math.sin(2 * a)) * max(0, math.sin(a) ** 2) + 4.2 * abs(math.sin(38 * t + 2.5 * a)) ** 3 * (.4 + .6 * abs(2 * t) ** 2) + 3.6 * abs(math.sin(4.5 * a + 9 * t + math.sin(7 * t))) ** 4 - 3; r = math.hypot(z, y - H / 2) + 1e-6
        k = 1 + (b + f + h) / r; return V((t * L, max(1.2 + h * .3, H / 2 * e + (y - H / 2 * e) * k), z * k))
    ts = [-.5 + i / n for i in range(n + 1)]; rows = [[pt(t, TAU * j / m) for j in range(m)] for t in ts]; p.add(loft(rows, caps=False), "A_Canvas", None, sharp=80)
    for s in (0, n):                                                         # round ends with a welt
        x = ts[s] * L; q = rows[s]; cen = sum(q, V()) / m; k = [[cen + (v - cen) * f + V(((1 if s else -1) * d, 0, 0)) for v in q] for f, d in ((1, 0), (.80, 9), (.45, 14), (.05, 15))]; p.add(loft(k, caps=True), "A_CanvasDark", None, sharp=60); p.add(sweep([cen + (v - cen) * 1.01 for v in q], 4.2, 6, closed=True), "A_Strap")
    zip_ = [pt(-.40 + .80 * i / 24, math.pi, 1.0) for i in range(25)]; p.add(sweep(zip_, [(-.8, -17), (2.0, -15), (2.0, 15), (-.8, 17)], up=(0, 0, 1)), "A_CanvasDark", None, sharp=40)
    p.add(sweep([v + V((0, 2.4, 0)) for v in zip_], [(-.5, -2.6), (1.6, -2.2), (1.6, 2.2), (-.5, 2.6)], up=(0, 0, 1)), "G_BrassOld", None, sharp=40)
    for t in (-.24, .24): p.add(sweep([pt(t, TAU * j / 40 + .02, 2.0) for j in range(40)], [(-1, -15), (1.4, -15), (1.4, 15), (-1, 15)], closed=True, up=(1, 0, 0)), "A_Strap", None, sharp=40)
    top = max(v.y for v in zip_); Hn = M.part("handle", (0, top, 0)); g_ = []
    for s in (-1, 1):                                                        # two web handles meet over the zip in a leather grip
        a = [pt(-.24, math.pi + s * .52, 4), pt(-.235, math.pi + s * .30, 8), V((-108, top + 46, s * 15)), V((-62, top + 78, s * 3)), V((62, top + 78, s * 3)), V((108, top + 46, s * 15)), pt(.235, math.pi + s * .30, 8), pt(.24, math.pi + s * .52, 4)]; Hn.add(sweep(cr(a, 6), [(-2, -11), (2, -11), (2, 11), (-2, 11)], up=(0, 0, 1)), "A_Strap", None, sharp=40)
        for t in (-.24, .24): f = pt(t, math.pi + s * .52, 5); p.rivet(6, Matrix.Translation(f) @ (V((0, .7, s * .7))).to_track_quat("Z", "Y").to_matrix().to_4x4(), "G_BrassOld", 8)
    Hn.add(lathe(fil([(0, -58), (12.5, -58), (13.5, 0), (12.5, 58), (0, 58)], 4, 2), 16), "A_Strap", T(0, top + 79, 0) @ RY(90), sharp=60); M.sock = dict(grip=(0, top + 79, 0))
    if kind == "cash":                                                       # the zip does not close over the last bundles
        for i, (x, a, r) in enumerate(((-92, 8, 14), (-22, -10, -6), (52, 14, 10), (112, -6, -18))): Q = T(x, top - 10, (-1) ** i * 9) @ RX(a) @ RY(r); p.add(box(64, 20, 136), "G_Paper", Q @ T(0, 0, -68) @ T(), .8, 1); p.add(box(65, 21, 20), "G_InkRed", Q @ T(0, 0, -10), .4, 1)
    if kind == "goods":
        p.add(lathe([(0, 0), (30, 0), (31, 5), (12, 14), (9, 40), (13, 52), (8, 66), (8, 96), (15, 108), (15, 130), (11, 132), (10, 112), (0, 110)], 20), "G_Brass", T(-60, top - 45, 5) @ UP @ RX(18) @ RY(22), sharp=50)
        p.add(lathe(fil([(0, 0), (46, 0), (50, 6), (50, 26), (45, 32), (0, 34)], 2.5, 2), 32), "G_BrassOld", T(70, top - 18, -4) @ RX(12) @ RZ(8), sharp=50); p.add(lathe([(0, 34.3), (41, 34.3), (41, 34.8), (0, 35)], 28), "A_Clock", T(70, top - 18, -4) @ RX(12) @ RZ(8))
    if kind == "gold":
        for x, r in ((-60, 6), (22, -9), (92, 4)): p.add(box(76, 40, 30), "G_Gold", T(x, top - 18, 0) @ RY(r) @ RX(-90 + 4 * r) @ T(0, 0, 0), 3, 2)
    return M.build()


def drill():
    """Safe drill: cast electric motor with a two-handed grip, geared nose and long bit on an adjustable stand with three horseshoe magnets. The door is at x = 0, the bit points to -x; the stand's centre is the origin, 1 m is not needed: hang it by its feet."""
    M = Thing("Drill"); p = M.b; A = lambda x, y=0, z=0: T(x, y, z) @ RY(90); mot = [(0, 96), (24, 96), (30, 100), (31, 118), (58, 124), (62, 130), (62, 236), (58, 243), (50, 246), (47, 262), (30, 270), (0, 271)]
    p.add(lathe(fil([(r, z) for r, z in mot], 2, 2), 36), "A_Drill", A(0), .0, sharp=42)
    for i in range(18): a = TAU * i / 18; p.add(box(96, 3, 5, 0, 0, 0), "A_Drill", T(183, 0, 0) @ RX(20 * i) @ T(0, 61, 0) @ UP, .8, 1, "A_DrillWorn")
    for r, x in ((62.5, 130), (62.5, 238)): p.add(torus(r, 2.2, 36, 6), "A_DrillWorn", A(x))
    for i in range(10): p.add(box(3, 16, 2), "G_Void", T(263, 0, 0) @ RX(36 * i) @ T(-1, 38, 0) @ RY(90), 0)
    p.add(lathe([(0, 0), (22, 0), (23, 3), (22, 6), (0, 6.4)], 24), "G_BrassOld", A(270.5)); M.b.text("BULLOCH", 7.5, "G_Ink", A(276.8) @ RZ(90) @ T(0, -2, 0), h=.2)
    p.add(sweep(cr([(150, 58, 0), (150, 84, 0), (166, 97, 0), (216, 97, 0), (232, 84, 0), (232, 56, 0)], 6), 9.5, 12), "G_Bakelite"); p.add(sweep([(160, 96, 0), (222, 96, 0)], 12, 14), "G_Bakelite")
    p.add(ext(fil([(-7, 0), (7, 0), (6, 15), (-5, 16)], 2, 2), 7, -3.5), "A_ClockRed", T(178, 80, 0) @ RX(180), .6, 1)
    f = M.part("chuck", (60, 0, 0)); f.add(lathe(fil([(0, 58), (20, 58), (21, 62), (21, 78), (17, 82), (17, 98), (0, 98)], 1.5, 2), 24), "G_Steel", A(0), sharp=40)
    for i in range(8): f.add(box(18, 3, 3), "G_SteelDark", T(70, 0, 0) @ RX(45 * i) @ T(0, 19.5, 0) @ UP)
    bit = [(-4 + 62 * i / 24, 0, 0) for i in range(25)]
    for s in (0, 180): f.add(sweep([(x, 6.2 * math.cos(math.radians(s) + x * .16), 6.2 * math.sin(math.radians(s) + x * .16)) for x, _, _ in [(-2 + 64 * i / 48, 0, 0) for i in range(49)]], 2.3, 6), "G_SteelWorn")
    f.add(lathe([(0, -9), (5.2, 0), (5.2, 60), (0, 60)], 14), "G_Steel", A(0), sharp=30)
    for z in (-1, 1):                                                        # twin guide rods, crosshead, feed screw
        p.add(lathe([(0, 22), (7, 22), (7, 290), (5, 293), (0, 293)], 14), "G_Steel", A(0, -4, z * 84), sharp=40); p.add(lathe(fil([(7, 110), (15, 110), (15, 158), (7, 158)], 2, 2), 18), "A_Drill", A(0, -4, z * 84), 0, sharp=40)
        p.add(sweep([(134, -2, z * 58), (134, -4, z * 76)], [(-13, -8), (13, -8), (13, 8), (-13, 8)], up=(1, 0, 0)), "A_Drill")
    y0 = lambda a: (150 * math.cos(a), 150 * math.sin(a))
    ring = [(26, 108 * math.sin(TAU * i / 40), 108 * math.cos(TAU * i / 40)) for i in range(40)]; p.add(sweep(ring, fil([(-7, -9), (7, -9), (7, 9), (-7, 9)], 2, 2), closed=True, up=(1, 0, 0)), "A_Drill", None, sharp=50)
    for k in range(3):                                                       # horseshoe magnets, red with bare poles, each with its own clamp nut
        R = RX(120 * k); p.add(sweep([V(R @ V(q)) for q in ((28, 100, 0), (34, 124, 0), (40, 140, 0))], [(-6, -13), (6, -13), (6, 13), (-6, 13)], up=(1, 0, 0)), "A_Drill", None, sharp=40)
        Q = R @ T(0, 150, 0); u = cr([(0, 0, -21), (20, 0, -21), (36, 0, -15), (42, 0, 0), (36, 0, 15), (20, 0, 21), (0, 0, 21)], 4); pr = fil([(-7.5, -11), (7.5, -11), (7.5, 11), (-7.5, 11)], 1.5, 1); p.add(sweep([V(Q @ v) for v in u if v.x > 9], pr, up=tuple((R.to_3x3() @ V((0, 1, 0))))), "A_ClockRed", None, sharp=45)
        for z in (-21, 21): p.add(box(10, 15, 22, 0, 0, 0), "G_Steel", Q @ T(5, 11, z) @ RX(90) @ T(0, 0, 0), .8, 1)
        p.add(ext(circ(9, 6), 9), "G_BrassOld", Q @ T(41, 0, 0) @ RY(90), .8, 1); p.add(sweep([V(Q @ V((52, -1, z * 13))) for z in (-1, 0, 1)], 2.4, 7), "G_Steel")
    cable(p, [(262, 34, 26), (300, 22, 40), (322, -60, 58), (300, -190, 66), (262, -330, 72), (276, -440, 84)], 5.2, "G_Rubber", 7); w = M.part("wheel", (292, -4, 84)); w.add(torus(26, 4, 28, 8), "G_Steel", T(296, -4, 84) @ RY(90)); w.add(lathe([(0, -8), (9, -8), (9, 8), (0, 8)], 14), "G_Steel", T(296, -4, 84) @ RY(90))
    for i in range(3): w.add(sweep([(296, -4, 84), (296, -4 + 25 * math.cos(TAU * i / 3), 84 + 25 * math.sin(TAU * i / 3))], 2.6, 6), "G_Steel")
    w.add(ball(5.5, 10, 6), "G_Bakelite", T(304, 22, 84)); M.sock = dict(grip=(191, 97, 0), bit=(-9, 0, 0), smoke=(20, 0, 0)); return M.build()


def rope():
    """Sash cord, coiled and hitched."""
    M = Thing("Rope"); p = M.b; pts = []; rnd = random.Random(2)
    for i in range(6 * 28 + 1): a = TAU * i / 28; k = i / 28; r = 92 + 5 * math.sin(k * 2.4) + 3 * math.sin(3 * a + k); pts.append((r * math.cos(a) * 1.12, 8 + 5.4 * (k % 3) + 3 * math.sin(2 * a + k), (r - 10 * (int(k) % 2)) * math.sin(a) * .86))
    p.add(sweep(pts, 5.2, 8), "A_Rope"); w = [(100 + 17 * math.cos(TAU * i / 12 + 1), 17 + 19 * math.sin(TAU * i / 12 + 1), -30 + 60 * i / 60) for i in range(61)]; p.add(sweep(w, 5, 7), "A_Rope"); p.add(sweep(cr([w[-1], (118, 20, 44), (128, 6, 70), (108, 6, 112), (60, 6, 126)], 6), 5, 7), "A_Rope"); return M.build()


def doctor():
    """Gladstone bag with a brass frame and an enamel cross."""
    M = Thing("Doctor"); p = M.b; rows = []
    for y, l, w in ((3, 178, 82), (0, 186, 90), (12, 194, 97), (70, 194, 96), (120, 186, 82), (160, 172, 52), (190, 160, 24), (204, 156, 15)): rows.append([(z, y, x) for x, z in ((l * math.copysign(abs(math.cos(TAU * i / 44)) ** .42, math.cos(TAU * i / 44)), w * math.copysign(abs(math.sin(TAU * i / 44)) ** .55, math.sin(TAU * i / 44)) + (3.5 * math.sin(i * 1.9 + y * .05) if 20 < y < 190 else 0)) for i in range(44))])
    p.add(loft(rows[1:]), "A_Hide", None, sharp=60)
    for s in (-1, 1): p.add(sweep(cr([(s * 12, 150, -166), (s * 12, 196, -160), (s * 9, 207, -140), (s * 9, 209, 0), (s * 9, 207, 140), (s * 12, 196, 160), (s * 12, 150, 166)], 5), fil([(-4, -5), (4, -5), (4, 5), (-4, 5)], 1.5, 2), up=(1, 0, 0)), "G_BrassOld", None, sharp=50)
    p.add(box(40, 34, 10), "G_Brass", T(18, 192, 0) @ RY(90), 2, 2); p.add(lathe([(0, 0), (5, 0), (5, 3), (0, 3.4)], 14), "G_SteelDark", T(28.5, 192, 0) @ RY(90))
    for z in (-104, 104): p.add(sweep([(97 - .0, 8, z), (97.6, 70, z), (84, 120, z), (55, 160, z), (22, 194, z)], [(-1.6, -12), (1.6, -12), (1.6, 12), (-1.6, 12)], up=(0, 0, 1)), "A_Strap", None, sharp=40)
    H = M.part("handle", (0, 208, 0)); H.add(sweep(cr([(0, 208, -62), (0, 226, -62), (0, 246, -44), (0, 252, 0), (0, 246, 44), (0, 226, 62), (0, 208, 62)], 6), 8, 12, scale=lambda t: .7 + .5 * math.sin(math.pi * t)), "A_Strap")
    p.add(lathe([(0, 0), (31, 0), (32, 1.5), (30, 3.4), (0, 4.2)], 32), "A_RoadWhite", T(95, 82, 0) @ RY(90) @ RX(0), sharp=60); cx = [(-7, -21), (7, -21), (7, -7), (21, -7), (21, 7), (7, 7), (7, 21), (-7, 21), (-7, 7), (-21, 7), (-21, -7), (-7, -7)]; p.add(ext(cx, 1.6), "A_Cross", T(98.4, 82, 0) @ RY(90), .4, 1)
    for x in (-70, 70):
        for z in (-150, 150): p.foot(9, 6, T(x, -4, z) @ UP, "G_BrassOld")
    M.sock = dict(grip=(0, 252, 0)); return M.build()


def ammo():
    """Open wooden crate of loose boxes, drums and shells."""
    M = Thing("Ammo"); p = M.b; L, W, H = 460, 300, 210
    for s in (-1, 1):
        for k in range(3): p.add(box(14, L, 64), "A_Crate", T(s * (W / 2 - 7), 6 + 67 * k, 0) @ UP, 1.2, 1); p.add(box(W - 30, 14, 64), "A_Crate", T(0, 6 + 67 * k, s * (L / 2 - 7)) @ UP, 1.2, 1)
        for z in (-1, 1): p.add(box(10, 40, H - 8), "A_Crate", T(s * (W / 2 + 5), 4, z * (L / 2 - 26)) @ UP, 1.5, 1)
        p.add(sweep(cr([(-60, 160, s * (L / 2 + 6)), (-52, 140, s * (L / 2 + 24)), (0, 134, s * (L / 2 + 30)), (52, 140, s * (L / 2 + 24)), (60, 160, s * (L / 2 + 6))], 5), 7, 8), "A_Rope")
        for y in (24, 168):
            for z in (-L / 2 + 26, L / 2 - 26): p.rivet(4, T(s * (W / 2 + 10), y, z) @ RY(90 * s), "G_SteelWorn", 8)
    p.add(box(W - 28, L - 28, 12), "A_Crate", T(0, 2, 0) @ UP); p.text("AMMUNITION", 36, "G_Ink", T(W / 2 + .2, 84, 0) @ RY(90), h=.5, ink=True); rnd = random.Random(5)
    for i, (x, z, h, r) in enumerate(((-76, -150, 120, 3), (-76, -78, 112, -2), (-76, -6, 124, 2), (4, -150, 104, -4), (4, -82, 118, 1), (76, -152, 116, 2), (78, -84, 108, -3))): p.add(box(68, 66, 62), ("A_ClockRed", "A_Olive", "A_Drill")[i % 3], T(x, h, z) @ RY(r) @ UP, 1.5, 1); p.add(box(50, 40, .8), "G_Paper", T(x, h + 62, z) @ RY(r) @ UP); p.add(box(68.6, 66.6, 5), "A_RoadWhite", T(x, h + 26, z) @ RY(r) @ UP)
    for i in range(11): shell12(p, T(18 + 11 * (i % 4) * 2.1 - 10, 146 + 9 * (i // 4), 10 + 22 * (i % 3)) @ RY(rnd.uniform(-40, 40)) @ RX(rnd.uniform(-10, 10)))
    for x, z, a in ((-46, 92, -72), (40, 128, -66)): Q = T(x, 128, z) @ RX(a) @ RZ(20); p.add(lathe(fil([(0, 0), (66, 0), (66, 44), (0, 44)], 4, 2), 36), "G_Park", Q, 0, sharp=42); [p.add(sweep([(Q @ V((14 * math.cos(b), 14 * math.sin(b), 45))), (Q @ V((58 * math.cos(b), 58 * math.sin(b), 45)))], 2, 5), "G_ParkWorn") for b in np.linspace(0, TAU, 9)[:-1]]
    return M.build()


def gasgrenade():
    M = Thing("Gas"); p = M.b; p.add(lathe(fil([(0, 0), (27, 0), (29, 3), (29, 6), (27.5, 8), (27.5, 104), (29, 106), (29, 110), (26, 113), (0, 114)], .8, 1), 28), "A_Olive", T(0, 0, 0) @ UP, sharp=40); p.add(lathe([(27.8, 40), (27.9, 40), (27.9, 56), (27.8, 56)], 28), "A_RoadWhite", UP); p.add(lathe([(27.8, 60), (27.95, 60), (27.95, 64), (27.8, 64)], 28), "A_ClockRed", UP)
    for i in range(6): p.add(lathe([(0, 0), (3, 0), (3, .6), (0, .6)], 10), "G_Void", RY(60 * i) @ T(27.4, 92, 0) @ RY(90))
    p.add(lathe(fil([(0, 113), (12, 113), (12, 126), (9, 134), (0, 135)], 1, 2), 18), "G_SteelDark", UP, sharp=40); p.add(sweep(cr([(2, 136, 0), (18, 136, 0), (30, 126, 0), (32, 108, 0), (31, 62, 0)], 5), [(-.8, -6), (.8, -6), (.8, 6), (-.8, 6)], up=(0, 0, 1)), "G_Steel", None, sharp=40); p.add(torus(12, 1.2, 22, 6), "G_Steel", T(-14, 128, 0)); return M.build()


def roadblock():
    """Police trestle, 2.4 m, with a lamp."""
    M = Thing("Roadblock"); p = M.b; n = 8
    for y in (880, 560): 
        for i in range(n): p.add(box(26, 2400 / n, 180), "A_RoadRed" if i % 2 else "A_RoadWhite", T(0, y, -1200 + 2400 / n * (i + .5)) @ UP, .0)
        p.add(box(30, 2404, 6), "A_CanvasDark", T(0, y + 178, 0) @ UP, 1, 1)
    for z in (-920, 920):
        for s in (-1, 1): p.add(sweep([(s * 330, 0, z), (s * 22, 1090, z)], fil([(-22, -45), (22, -45), (22, 45), (-22, 45)], 4, 1), up=(0, 0, 1)), "A_Crate", None, sharp=40)
        p.add(sweep([(-215, 380, z + 50), (215, 380, z + 50)], [(-18, -8), (18, -8), (18, 8), (-18, 8)], up=(0, 1, 0)), "A_Crate", None, sharp=40)
        for y in (650, 970): p.rivet(9, T(20, y, z) @ RY(90), "G_SteelWorn", 8)
    p.text("POLICE", 118, "G_Ink", T(13.4, 905, 0) @ RY(90), h=.6, ink=True); p.text("POLICE", 118, "G_Ink", T(-13.4, 905, 0) @ RY(-90), h=.6, ink=True)
    for z in (-700, 700): p.add(lathe(fil([(0, 0), (66, 0), (66, 60), (40, 84), (40, 92), (0, 92)], 4, 2), 24), "A_RoadRed", T(0, 1062, z) @ UP, sharp=45); p.add(lathe([(0, 92), (44, 92), (56, 120), (52, 156), (30, 170), (0, 172)], 24), "A_Glow", T(0, 1062, z) @ UP, sharp=70); p.add(sweep(cr([(0, 1140, z - 58), (0, 1240, z - 60), (0, 1290, z), (0, 1240, z + 60), (0, 1140, z + 58)], 5), 5, 7), "G_SteelWorn")
    return M.build()


def timeclock():
    """Watchman's wall clock: oak case, dial, card slot, brass key on a chain. Back at x = 0, hangs with its bottom at y = 0."""
    M = Thing("Clock"); p = M.b; p.add(box(150, 330, 470), "A_Crate", T(75, 0, 0) @ UP, 6, 3); p.add(box(170, 366, 26), "A_Crate", T(80, 470, 0) @ UP, 5, 2); p.add(box(166, 356, 22), "A_Crate", T(79, -20, 0) @ UP, 5, 2)
    D = T(150, 328, 0) @ RY(90); p.add(lathe(fil([(104, 0), (128, 0), (130, 6), (122, 18), (108, 20), (104, 8)], 2, 2), 48, True), "G_Brass", D, sharp=50); p.add(lathe([(0, 2), (106, 2), (106, 3), (0, 3)], 40), "A_Clock", D); num = ("XII", "I", "II", "III", "IIII", "V", "VI", "VII", "VIII", "IX", "X", "XI")
    for i, t in enumerate(num): p.text(t, 19, "G_Ink", D @ RZ(-30 * i) @ T(0, 74, 3.1), h=.4, ink=True)
    for i in range(60): p.add(box(1.4 if i % 5 else 3, 6, .4), "G_Ink", D @ RZ(6 * i) @ T(0, 99, 3.1))
    for n, L, w, z in (("hour", 54, 7, 6), ("minute", 86, 5, 9)): q = M.part(n, (150, 328, 0)); q.add(ext([(-w * .5, -16), (w * .5, -16), (w * .7, L * .6), (0, L), (-w * .7, L * .6)], 1.4, z), "G_Ink", D)
    p.add(lathe(fil([(0, 0), (8, 0), (8, 14), (0, 16)], 2, 2), 16), "G_Brass", D, sharp=50); p.add(box(190, 104, 8), "G_BrassOld", T(150, 112, 0) @ RY(90) @ RZ(90) @ T(0, 0, -2), 2, 2); p.add(box(14, 8, 3), "G_Void", T(156.5, 150, 0) @ RY(90)); p.add(box(120, 7, 3), "G_Void", T(156.2, 126, 0) @ RY(90)); p.text("WATCH", 15, "G_Ink", T(156.6, 82, 0) @ RY(90), h=.4, ink=True)
    p.add(lathe([(0, 0), (11, 0), (11, 3), (5, 4), (0, 4)], 18), "G_Brass", T(156.5, 150, 34) @ RY(90)); p.add(lathe([(0, 4), (4, 4), (4, 4.6), (0, 4.6)], 10), "G_Void", T(156.5, 150, 34) @ RY(90)); p.add(sweep([(150, 70, 60), (156, 40, 62), (155, 0, 60), (154, -40, 58)], 1.6, 5), "G_BrassOld"); return M.build()


def clockkey():
    M = Thing("ClockKey"); g.wingkey(M.b, UP, 1.5) if False else None; p = M.b
    p.add(torus(17, 4, 28, 8), "G_Brass", T(0, 0, 0)); p.add(lathe(fil([(0, 0), (4.4, 0), (4.4, 58), (0, 58)], 1, 1), 14), "G_Brass", T(17, 0, 0) @ RY(90)); p.add(ext([(0, 0), (6, 0), (6, 17), (4, 17), (4, 13), (2, 13), (2, 17), (0, 17)], 4, -2), "G_Brass", T(64, 0, 0) @ RX(180), .4, 1); p.add(lathe(fil([(4, 0), (7, 0), (7, 4), (4, 4)], 1, 1), 16, True), "G_Brass", T(24, 0, 0) @ RY(90)); p.add(lathe([(0, -1.6), (19, -1.6), (19, 1.6), (0, 1.6)], 24), "A_ClockRed", T(-34, 0, 0)); p.text("7", 20, "A_RoadWhite", T(-34, -7, 1.7), h=.3, ink=True); return M.build()


def shutter(w=2000, h=2400):
    """Rolling steel shutter of the pawnshop's front: `curtain` rises, `box` stays. Origin bottom centre."""
    M = Thing("Shutter"); p = M.b; W = w / 2
    for s in (-1, 1): p.add(ext([(-34, 0), (34, 0), (34, 22), (14, 22), (14, 10), (-14, 10), (-14, 22), (-34, 22)], h + 120), "A_Shutter", T(0, 0, s * (W + 22)) @ (RY(180) if s > 0 else T()) @ UP @ RZ(0), 1, 1)
    p.add(box(330, w + 130, 320), "A_Shutter", T(0, h + 60, 0) @ UP, 12, 2, "G_SteelWorn"); C = M.part("curtain", (0, 0, 0)); n = 30; P = h / n; prof = []
    for i in range(n): y = 60 + (h - 60) * i / n; prof += [(6, y), (10, y + P * .25), (10, y + P * .55), (5, y + P * .82), (-1, y + P * .92)]
    k = len(prof); C.add(([(x, y, -W) for x, y in prof] + [(x, y, W) for x, y in prof] + [(x - 6, y, -W) for x, y in prof] + [(x - 6, y, W) for x, y in prof], [(i, i + 1, k + i + 1, k + i) for i in range(k - 1)] + [(2 * k + i, 3 * k + i, 3 * k + i + 1, 2 * k + i + 1) for i in range(k - 1)]), "A_Shutter", None, sharp=35)
    C.add(box(34, w - 8, 62), "G_SteelWorn", UP, 4, 2); [C.add(sweep(cr([(17, 24, z - 60), (40, 26, z - 48), (40, 26, z + 48), (17, 24, z + 60)], 5), 6, 7), "G_SteelDark") for z in (-W * .55, W * .55)]; C.add(ext(fil([(-26, -20), (26, -20), (26, 20), (-26, 20)], 5, 2), 30), "G_BrassOld", T(12, 36, 0) @ RY(90), 2, 2); return M.build()


def bullhorn():
    """Grey horn speaker with a pistol grip for the sergeant, on its cable."""
    M = Thing("Bullhorn"); p = M.b; A = T(0, 0, 0) @ RY(90); p.add(lathe([(17, 0), (20, 0), (24, 60), (36, 120), (62, 180), (104, 226), (112, 232), (113, 236), (109, 238), (100, 230), (58, 184), (32, 122), (18, 62), (14, 20)], 40, True), "A_Shutter", A, sharp=60); p.add(torus(111, 3.4, 44, 8), "G_SteelWorn", T(235, 0, 0) @ RY(90)); p.add(lathe(fil([(0, -86), (36, -86), (40, -80), (40, -10), (34, 4), (0, 6)], 3, 2), 32), "A_Drill", A, sharp=45); p.add(lathe([(0, -96), (26, -96), (30, -88), (0, -86)], 24), "G_SteelDark", A)
    p.add(sweep(cr([(-34, -36, 0), (-38, -70, 0), (-46, -118, 0), (-48, -132, 0)], 5), fil([(-15, -12), (15, -12), (15, 12), (-15, 12)], 7, 3), up=(0, 0, 1)), "G_Bakelite", None, sharp=60); p.add(ext(fil([(-4, 0), (6, 0), (5, 22), (-3, 22)], 2, 1), 9, -4.5), "A_ClockRed", T(-12, -44, 0) @ RX(180), .5, 1); cable(p, [(-48, -130, 0), (-56, -190, 6), (-90, -260, 14), (-150, -300, 20)], 4, "G_Rubber"); M.sock = dict(grip=(-40, -84, 0)); return M.build()


def wheel():
    """Steering wheel of the getaway car with its column; the face is in the plane x = 0, the driver looks along +x."""
    M = Thing("Wheel"); p = M.b; R = 208; q = [V((0, R * math.cos(TAU * i / 72), R * math.sin(TAU * i / 72))) for i in range(72)]; p.add(sweep(q, 12.9, 12, closed=True), "G_Bakelite")
    for i in range(24): a = TAU * i / 24; p.add(torus(13.2, .9, 12, 4), "G_BrassOld" if False else "G_Bakelite", T(0, R * math.cos(a), R * math.sin(a)) @ RX(math.degrees(a) + 0) @ T())
    for a in (90, 210, 330): b = math.radians(a - 90 + 90); d = V((0, math.cos(b), math.sin(b))); p.add(sweep([d * 30 + V((26, 0, 0)), d * 110 + V((18, 0, 0)), d * 198], fil([(-3, -9), (3, -9), (3, 9), (-3, 9)], 1.4, 2), up=(1, 0, 0)), "G_Steel", None, sharp=50)
    p.add(torus(120, 4, 48, 8), "G_Steel", T(16, 0, 0) @ RY(90)); p.add(lathe(fil([(0, -14), (30, -12), (40, -2), (42, 12), (30, 30), (24, 60), (24, 420), (0, 420)], 3, 2), 32), "G_Bakelite", RY(90), sharp=50); p.add(lathe([(0, -15.5), (22, -14.6), (24, -13), (0, -12)], 28), "G_Brass", RY(90)); M.sock = dict(R=R); return M.build()


def jemmy():
    """Short pry bar: breaks glass, opens windows."""
    M = Thing("Jemmy"); p = M.b; q = cr([(-150, 0, 0), (0, 0, 0), (170, 0, 0), (215, 4, 0), (236, 24, 0), (232, 48, 0)], 6); p.add(sweep(q, circ(8.5, 8), scale=lambda t: 1 - .35 * max(0, t - .85) / .15), "A_ClockRed", None, sharp=30); p.add(ext(fil([(-12, 0), (12, 0), (15, 34), (3, 30), (-3, 30), (-15, 34)], 2, 1), 5, -2.5), "G_SteelWorn", T(232, 44, 0) @ RY(90) @ RX(8), 1, 1); p.add(ext([(-9, 0), (9, 0), (12, 40), (-12, 40)], 5, -2.5), "G_SteelWorn", T(-146, 0, 0) @ RZ(90) @ RY(90), 1, 1); p.add(sweep([(-90, 0, 0), (30, 0, 0)], 10.5, 12), "A_Strap", None, sharp=50); return M.build()


def tielength():
    """A hand-to-hand length of cord for tying wrists; drawn as a loop with a slip knot."""
    M = Thing("Cord"); p = M.b; q = [(70 * math.cos(TAU * i / 32), 48 * math.sin(TAU * i / 32), 4 * math.sin(TAU * i / 16)) for i in range(32)]; p.add(sweep(q, 4.6, 8, closed=True), "A_Rope"); p.add(sweep(cr([(-70, 0, 0), (-96, 4, 3), (-150, -30, 8), (-190, -90, 4)], 6), 4.6, 8), "A_Rope"); p.add(sweep(cr([(-70, 2, 4), (-92, -12, -4), (-78, -24, 2), (-64, -8, 6), (-84, 10, 4), (-110, 8, -2)], 6), 4.6, 8), "A_Rope"); return M.build()


THINGS = (("bag_cash", lambda: bag("cash")), ("bag_gold", lambda: bag("gold")), ("bag_goods", lambda: bag("goods")), ("drill", drill), ("rope", rope), ("doctor", doctor), ("ammo", ammo), ("grenade", gasgrenade), ("roadblock", roadblock), ("timeclock", timeclock), ("clockkey", clockkey), ("shutter", shutter), ("bullhorn", bullhorn), ("wheel", wheel), ("jemmy", jemmy), ("cord", tielength))


# ------------------------------------------------------------------------------------------------ hands without a gun
def free_clips(I, view):
    """I: things by name (mask, drill, jemmy, cord, bag, wheel, clockkey). view(name) gives a Holder for one. Everything in view space."""
    C, gone = {}, T(0, -3000, 0); Z = (0,) * 6
    def fit(n, H, side, start=.12, thumb=None, th0=None, fingers=FING, seat=True):
        S = view(n); H = S.seat(H, REST, side) if seat else H; q = S.close(H, curl(.1, th=th0 or (18, 8, 4, 12, 10)), side, fingers, start={k: (90 * start, 100 * start, 60 * start) for k in FING})
        if thumb: q, _ = S.reach(H, q, "thumb", thumb, side, home=q["thumb"])
        return n, H, q
    out = lambda s, q=None: ("view", (OUT_L if s else OUT_R)[1], q or curl(.4))
    # mask: both hands on the rim, up from the lap, over the face, straps let go
    mr = fit("mask", free((50, 62, 106), (.86, .34, -.36), (.30, .35, .89), (84, 6, -15)), 0, .1, (40, 60, 88), (10, 14, 4, 8, 6)); ml = fit("mask", free((50, 62, -106), (.86, .34, .36), (.30, .35, -.89), (84, -6, -15)), 1, .1, (40, 60, -88), (10, 14, 4, 8, 6))
    low, look, near, on = pose6((250, -480, 20), (6, -52, 8)), pose6((300, -196, 6), (4, -16, 5)), pose6((96, -146, 0), (0, -6, 0)), T(-92, -119, 0)
    path = [(0, "view", low), (.34, "view", look), (.56, "view", pose6((282, -178, 0), (-3, -12, -3))), (.86, "view", near), (.98, "view", on)]; tie = lambda s: ("view", free((-60, -30, s * 128), (-.62, .12, -s * .78), (.30, .30, s * .90)), curl(.35))
    C["mask_on"] = Clip(1.2, right=[(0, mr), (.98, mr), (1.08, tie(1)), (1.2, out(0))], left=[(0, ml), (.98, ml), (1.08, tie(-1)), (1.2, out(1))], items={"mask": path + [(1.03, "view", T(-140, -122, 0)), (1.08, "view", gone)]}, events={"dark": .90, "worn": 1.0})
    C["mask_off"] = Clip(.9, right=[(0, out(0)), (.18, mr), (.9, mr)], left=[(0, out(1)), (.18, ml), (.9, ml)], items={"mask": [(0, "view", on), (.18, "view", on), (.40, "view", near), (.60, "view", look), (.9, "view", low)]}, events={"dark": .18, "bare": .3})
    # drill: carried by its handle, pressed against the steel, clamps turned, switched on
    dr = fit("drill", free((191, 109, 2), (-.05, -.10, -.99), (.05, .99, -.10), (82, 2, -17)), 0, .2, (150, 86, -20), (20, 0, 4, 22, 16), seat=False); dl = fit("drill", free((180, -66, -10), (.10, .08, .99), (0, -1, .1), (80, 0, -17)), 1, .1, (120, -40, -54), (4, 18, 2, 8, 6))
    turn = RY(180); car, up, hit = pose6((470, -430, 10), (4, 10, 6)) @ turn, pose6((560, -175, 0), (0, 2, 2)) @ turn, pose6((640, -150, 0)) @ turn; sh = lambda a, b: pose6((640 + a, -150 + b, 0)) @ turn
    nut = lambda k, a: ("drill", RX(120 * k) @ free((62, 150, 4), (-.80, -.55 * math.cos(a), .3 + .5 * math.sin(a)), (.45, -.2 + .5 * math.sin(a), .80 * math.cos(a)), (118, 14, -22)), curl(.42, th=(34, 0, 4, 24, 16)))
    sw = ("drill", free((178, 100, 22), (.10, -.35, -.93), (-.1, .93, -.35), (150, 10, -10)), curl(.75, index=.22))
    C["drill_place"] = Clip(4.0, right=[(0, dr), (1.05, dr), (1.35, nut(1, 0)), (1.60, nut(1, 1.0)), (1.68, nut(1, .1)), (1.92, nut(1, 1.1)), (2.2, nut(0, 0)), (2.45, nut(0, 1.0)), (2.53, nut(0, .1)), (2.78, nut(0, 1.1)), (3.15, sw), (3.30, ("drill", sw[1] @ T(6, 0, -5), sw[2])), (3.45, sw), (3.9, out(0)), (4.0, out(0))],
        left=[(0, dl), (3.3, dl), (3.8, out(1)), (4.0, out(1))], items={"drill": [(0, "view", car), (.45, "view", up), (.70, "view", up), (.86, "view", hit), (.92, "view", sh(-9, 1)), (1.0, "view", hit), (1.60, "view", hit), (1.66, "view", sh(0, 1.5)), (1.75, "view", hit), (3.3, "view", hit), (3.36, "view", sh(-1.5, 1)), (3.42, "view", sh(0, -1)), (3.5, "view", hit), (4.0, "view", hit)]}, events={"contact": .86, "clamp": 1.6, "clamp2": 2.45, "start": 3.3})
    # pry bar through the glass
    jr = fit("jemmy", free((-52, 11, 0), (-.12, -.10, .99), (-.05, .99, .10), (82, 0, -16)), 0, .3, (-20, 4, -9), (36, -4, 4, 26, 18)); jb = lambda p, r: pose6(p, r)
    C["smash"] = Clip(.6, right=[(0, jr), (.6, jr)], left=[(0, out(1)), (.12, ("view", free((250, -120, -190), (.3, .75, .5), (-.6, .2, -.75)), curl(.25))), (.35, ("view", free((230, -90, -170), (.3, .8, .5), (-.6, .2, -.75)), curl(.25))), (.6, out(1))],
        items={"jemmy": [(0, "view", jb((180, -430, 260), (30, 40, 0))), (.15, "view", jb((190, 40, 310), (62, 66, 20))), (.25, "view", jb((420, -40, 60), (-28, 4, -24))), (.31, "view", jb((450, -90, -20), (-52, -10, -40))), (.6, "view", jb((190, -470, 160), (0, -10, 0)))]}, events={"hit": .245})
    # cord round two wrists: loop over, pull, wrap, pull tight
    fist = lambda s, a=0: curl(.86, th=(40, -6, 6, 30, 24)); cr_ = lambda x, y, z, s, rx=0: ("view", free((x, y, s * z), (.80, .10 + rx, -s * .55), (-.12, .72, s * .68), (70, s * 4, -12)), fist(s))
    C["rope"] = Clip(1.5, right=[(0, out(0, fist(1))), (.28, cr_(400, -190, 60, 1)), (.46, cr_(420, -240, 34, 1)), (.60, cr_(360, -205, 150, 1)), (.68, cr_(352, -200, 168, 1)), (.88, cr_(430, -160, 30, 1, .3)), (1.02, cr_(430, -270, 26, 1, -.3)), (1.18, cr_(350, -205, 170, 1)), (1.27, cr_(342, -200, 186, 1)), (1.5, out(0))],
        left=[(0, out(1, fist(-1))), (.28, cr_(400, -190, 60, -1)), (.46, cr_(420, -240, 50, -1)), (.60, cr_(360, -205, 150, -1)), (.68, cr_(352, -200, 168, -1)), (.88, cr_(400, -230, 70, -1)), (1.02, cr_(400, -220, 64, -1)), (1.18, cr_(350, -205, 170, -1)), (1.27, cr_(342, -200, 186, -1)), (1.5, out(1))],
        items={"cord": [(0, "view", pose6((330, -620, 0), (90, 0, 0))), (.28, "view", pose6((425, -205, 0), (90, 20, 0))), (.46, "view", pose6((450, -262, 0), (90, 60, 0))), (.68, "view", pose6((440, -230, 0), (90, 70, 0))), (1.27, "view", pose6((440, -230, 0), (90, 72, 0))), (1.5, "view", pose6((440, -240, 0), (90, 72, 0)))]}, events={"pull": .66, "done": 1.27})
    # pressing a dressing on a wound; the loop is one push a second
    pr = lambda y: ("view", free((430, y, 26), (.80, -.42, -.44), (.42, .88, .12), (70, 0, -16)), curl(.18)); pl = lambda y: ("view", free((438, y + 26, -20), (.76, -.42, .50), (.42, .88, -.14), (70, 0, -16)), curl(.26))
    C["revive"] = Clip(1.0, right=[(0, pr(-300)), (.30, pr(-338)), (.52, pr(-334)), (1.0, pr(-300))], left=[(0, pl(-300)), (.30, pl(-338)), (.52, pl(-334)), (1.0, pl(-300))], loop=True, events={"press": .3})
    # working with both hands on something in front: wires, locks, drawers
    wk = lambda x, y, z, s, a: ("view", free((x, y, s * z), (.90, .06, -s * .42), (-.05, .60 + a, s * .80), (120, s * 14, -20)), curl(.46, th=(30, 0, 4, 22, 16), index=.36))
    C["use"] = Clip(1.6, right=[(0, wk(430, -150, 34, 1, 0)), (.35, wk(436, -142, 40, 1, .5)), (.6, wk(434, -158, 30, 1, -.4)), (.95, wk(440, -148, 36, 1, .4)), (1.25, wk(428, -156, 38, 1, -.2)), (1.6, wk(430, -150, 34, 1, 0))], left=[(0, wk(426, -160, 44, -1, 0)), (.5, wk(432, -166, 40, -1, .1)), (1.1, wk(424, -156, 46, -1, -.1)), (1.6, wk(426, -160, 44, -1, 0))], loop=True)
    # watchman's key in the time clock
    kr = ("clockkey", free((-2, 0, 0), (.80, -.05, -.58), (.45, .55, .68), (124, 16, -26)), curl(.62, th=(40, 4, 2, 14, 10), index=.44))
    C["key"] = Clip(1.4, right=[(0, kr), (1.4, kr)], left=[(0, out(1))], items={"clockkey": [(0, "view", pose6((330, -420, 170))), (.36, "view", pose6((470, -110, 60))), (.50, "view", pose6((520, -110, 60))), (.62, "view", pose6((520, -110, 60))), (.86, "view", pose6((520, -110, 60), (0, 0, 92))), (1.0, "view", pose6((520, -110, 60), (0, 0, 88))), (1.12, "view", pose6((470, -120, 66), (0, 0, 60))), (1.4, "view", pose6((330, -430, 170)))]}, events={"in": .5, "punch": .86})
    # over a wall with empty hands
    pl_ = lambda x, y, z, s: ("view", free((x, y, s * z), (.93, -.02, -s * .36), (.10, .99, s * .05), (90, 0, -16)), curl(.10, th=(4, 22, 2, 6, 6), spread=5))
    C["vault"] = Clip(1.0, right=[(0, out(0)), (.18, pl_(488, -154, 140, 1)), (.60, pl_(330, -340, 165, 1)), (.80, out(0)), (1.0, out(0))], left=[(0, out(1)), (.15, pl_(478, -164, 150, -1)), (.62, pl_(330, -330, 170, -1)), (.82, out(1)), (1.0, out(1))])
    # loot bag: hauled up by the grip, held against the chest, thrown
    top = I["bag"].sock["grip"][1]; br = fit("bag", free((0, top + 13, 0), (-.05, .02, -1), (0, 1, .02), (82, 0, -16)), 0, .35, (-26, top - 4, -8), (38, -4, 4, 28, 20)); bl = fit("bag", free((-250, 60, -110), (.45, .55, .70), (-.45, -.55, -.70), (70, 0, -16)), 1, .06)
    B = lambda *k: bag_at(top, *k); hold = B(330, -205, 40, (6, 4, 6))
    C["bag_lift"] = Clip(.5, right=[(0, br), (.5, br)], left=[(0, bl), (.5, bl)], items={"bag": [(0, "view", B(420, -560, 60, (10, -20, 0))), (.32, "view", B(330, -190, 40, (6, 10, 8))), (.5, "view", hold)]})
    C["bag_hold"] = Clip(1.6, right=[(0, br)], left=[(0, bl)], items={"bag": [(0, "view", hold), (.8, "view", B(330, -209, 40, (6, 3, 5))), (1.6, "view", hold)]}, loop=True)
    fly = ("view", free((560, 20, 120), (.92, .30, -.2), (-.25, .85, .4), (80, 0, -16)), curl(.06)); fll = ("view", free((540, -10, -130), (.90, .32, .2), (.2, -.85, -.4), (80, 0, -16)), curl(.06))
    C["bag_throw"] = Clip(.62, right=[(0, br), (.25, br), (.33, fly), (.62, out(0))], left=[(0, bl), (.24, bl), (.33, fll), (.62, out(1))], items={"bag": [(0, "view", hold), (.13, "view", B(230, -300, 90, (22, -14, 12))), (.27, "view", B(520, -90, 0, (-4, 24, -4))), (.36, "view", B(900, 60, -20, (-10, 40, -8))), (.40, "view", gone)]}, events={"release": .28})
    # driving: hands at ten to two on the wheel of the town's cars, seen from the driver's eye in Web/src/drive.js; the `steer` clip runs from full left (t = 0) through straight (t = 1) to full right (t = 2)
    a = math.radians(58); R = I["wheel"].sock["R"]; at = lambda s: V((0, R * math.cos(a), s * R * math.sin(a))); tan = lambda s: V((0, math.sin(a), -s * math.cos(a)))
    wr = fit("wheel", free(at(1) + V((-9, 0, 0)), V((.55, .62, -.55)), V((-.80, .30, .50)), (82, 2, -17)), 0, .15, at(1) + tan(1) * 34 + V((-10, 0, 0)), (12, 10, 4, 14, 10)); wl = fit("wheel", free(at(-1) + V((-9, 0, 0)), V((.55, .62, .55)), V((-.80, .30, -.50)), (82, -2, -17)), 1, .15, at(-1) + tan(-1) * 34 + V((-10, 0, 0)), (12, 10, 4, 14, 10))
    W = lambda d, x=0: pose6((435 + x, -275, 0), (0, -34.8, 0)) @ RX(d); grip = dict(right=[(0, wr)], left=[(0, wl)])
    C["drive"] = Clip(2.0, items={"wheel": [(0, "view", W(0)), (.5, "view", W(1.6, .6)), (1.0, "view", W(.3)), (1.5, "view", W(-1.4, .6)), (2.0, "view", W(0))]}, loop=True, **grip)
    C["steer"] = Clip(2.0, items={"wheel": [(k / 8, "view", W(-72 + 144 * k / 16)) for k in range(17)]}, **grip)
    # small throw with the left hand: gas grenade, coin, smoke
    th = lambda p, x, q: ("view", free(p, x, (-.35, .30, -.88), (84, 0, -30)), q); C["toss"] = Clip(.6, right=[(0, out(0))], left=[(0, out(1, curl(.62))), (.16, th((60, 30, -330), (.10, .95, .25), curl(.62))), (.27, th((430, 90, -190), (.90, .42, .1), curl(.5))), (.32, th((520, 10, -150), (.96, -.2, .15), curl(.05))), (.6, out(1))], events={"release": .27})
    return C
