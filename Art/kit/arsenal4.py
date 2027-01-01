"""The Alderman, the Harbor, the Riveter and the Longshore made of five pieces, with two pieces to buy for each place. The guns themselves stay as arsenal.py draws them: `split` only sorts what was one body.
Kind 1 is brass, red wood and bright steel (as in arsenal2.py), kind 2 dull black, leather and pale wood (as in arsenal3.py). Millimetres, x to the muzzle, y up; each piece at the pivot of the old one."""
import math
import numpy as np
from mathutils import Matrix, Vector as V
from kit import arsenal as a
from kit import gadgets as g
from kit.arsenal import AX, GUN, Gun, cartridge, curve, hull, oval, stock
from kit.arsenal2 import flip, grooves, panel, tube
from kit.arsenal3 import D, K, P, W, peep, strap
from kit.gadgets import RX, RY, RZ, SC, T, TAU, ball, box, circ, cr, dome, ext, fil, flute, lathe, loft, rect, sweep, torus

B, BW, ST, BR, NB, SA, RW, PW, PI, LE, RU = "G_Blued", "G_BluedWorn", "G_Steel", "G_Brass", "G_NickelBright", "G_Satin", "G_RedWood", "G_PaleWood", "G_PaleWoodInk", "G_LeatherEdge", "G_Rubber"


# ------------------------------------------------------------------------------------------------ what was one body
def split(draw, rule):
    """Draws the gun and puts every bit of its body into the piece that `rule` names by where it lies."""
    real, inv, held = g.Prop.add, GUN.inverted(), {}
    class Keep(Gun):
        def __init__(self, n): super().__init__(n); held["G"] = self
    def add(self, geo, mat, M=None, *q, **k):
        G = held.get("G")
        if G and self is G.parts.get("body"):
            m = inv @ (M or Matrix.Identity(4)); C = [m @ V(p) for p in geo[0]]; to = rule([min(c[i] for c in C) for i in range(3)], [max(c[i] for c in C) for i in range(3)], mat)
            if to: self = G.part(to)
        return real(self, geo, mat, M, *q, **k)
    old = a.Gun; g.Prop.add, a.Gun = add, Keep
    try: return draw()
    finally: g.Prop.add, a.Gun = real, old


def of_alderman(lo, hi, mat):
    if lo[0] > 108 and hi[1] > 14: return "front"
    if lo[0] > 41: return "barrel"
    if mat == "G_Walnut" or (abs(lo[2] + hi[2]) > 14 and hi[0] < -20 and hi[1] < -44): return "grip"


def of_harbor(lo, hi, mat):
    if lo[0] > 600 and hi[1] > 20: return "front"
    if lo[0] > 147: return "barrel" if (lo[0] > 480 and hi[0] < 503) or lo[1] + hi[1] > -30 else "magazine"
    if hi[1] > 24 and lo[0] > -40 and hi[0] < 0 or (abs(lo[0] + 23) < 3 and lo[1] > 15): return "sight"
    if hi[0] < -55: return "stock"


def of_riveter(lo, hi, mat):
    if lo[0] > 318 and hi[0] < 346 and lo[1] > 11: return "front"
    if hi[0] < -70 and lo[1] > 14: return "sight"
    if lo[0] > 145: return "barrel"
    if hi[0] < -115 and lo[1] + hi[1] < -16: return "stock"


def of_longshore(lo, hi, mat):
    if mat in ("G_Walnut", "G_Bakelite", "A_Strap") or hi[0] < -90 and lo[1] + hi[1] < 0 or hi[1] < -80 or (mat == "G_Brass" and hi[1] < -60) or (lo[0] > 350 and lo[1] + hi[1] < -10): return "stock"
    if lo[1] > 12 and hi[0] < 230: return "sight"
    if lo[0] > 110: return "barrel"


def alderman():
    G = split(a.alderman, of_alderman); s = a.Part("SM_Alderman_sight"); G.piv["sight"], G.par["sight"] = GUN @ V((0, 0, 0)), None
    s.add(hull([(-2, 6.4, 10.0, 8.6, .5, .3), (3, 6.4, 10.0, 8.6, .5, .3)], 2), ST, None, .2, 1, cuts=[(box(12, 2.4, 6, 0, 0, 0), T(0, 9.1, 0) @ RX(-90))], cutmat="G_Void"); G.obj["sight"] = s.finish(False)
    for v in G.obj["hammer"].data.vertices:  # its spur stood in front of the sights
        if v.co.z > .0115: v.co.z = .0115 + (v.co.z - .0115) * .25
    return G  # the plate of the notch: the old one was only a groove


BASE = {"alderman": alderman, "harbor": lambda: split(a.harbor, of_harbor), "riveter": lambda: split(a.riveter, of_riveter), "longshore": lambda: split(a.longshore, of_longshore)}
HOME = {"alderman": {"magazine": "cylinder", "action": "hammer"}, "harbor": {"action": "slide"}, "riveter": {"magazine": "drum", "action": "bolt"}, "longshore": {"action": "bolt"}}  # these had a node of their own already
OLD = {"alderman": {"cylinder": "crane", "crane": None, "ejector": "crane"}, "harbor": {"slide": None}, "riveter": {"drum": None, "bolt": None}, "longshore": {"magazine": None, "bolt": None}}
FRESH = {"alderman": ("body", "hammer", "barrel", "sight", "front", "grip"), "harbor": ("body", "barrel", "sight", "front", "magazine", "stock"), "riveter": ("body", "barrel", "sight", "front", "stock"), "longshore": ("body", "barrel", "sight", "stock")}
# metres are in NRHandsBench.h Reaches: how much further ahead the new barrel ends
AL, AS, HL, HS, RL, RS, LL, LS = 51, -52, 90, -84, 70, -50, 80, -110


# ------------------------------------------------------------------------------------------------ shared
def bar(p, x, foot, top, wide, back=9, face=True):
    """A broad post with a white face, for the sight at the muzzle."""
    p.add(ext(fil([(x - back, foot), (x + 8, foot), (x + 5, foot + 3), (x + 2.5, top), (x - 2, top), (x - 4, foot + 3)], .6, 1), wide, -wide / 2), D, None, .3, 1, W)
    if face: p.add(box(wide * .62, (top - foot) * .52, .5, 0, 0, 0), "G_White", T(x - 2.9, foot + (top - foot) * .66, 0) @ RZ(-9) @ RY(-90))


def needle(p, x, foot, top, wide=3.4):
    """A foot with a thin post."""
    p.add(ext(fil([(x - 9, foot), (x + 8, foot), (x + 6, foot + 3.4), (x - 7, foot + 3.4)], .6, 1), wide, -wide / 2), P, None, .3, 1, W); p.add(lathe([(0, 0), (1.7, 0), (.8, top - foot - 3), (0, top - foot - 3)], 12), D, T(x, foot + 2.2, 0) @ RX(-90)); p.add(ball(1.25, 14, 9), BR, T(x, top - 1.0, 0))


def leaf(p, x, foot, top, wide, notch=3.6):
    """A tall plate with a wide notch between two ears, two white dots beside it."""
    p.add(hull([(x - 9, wide, foot + 3.6, foot, 1.2, .5), (x + 9, wide, foot + 2.8, foot, 1.2, .5)], 3), P, None, .5, 1, W)
    p.add(ext(fil([(-wide * .42, 0), (wide * .42, 0), (wide * .42, top - foot - 2, 1.5), (-wide * .42, top - foot - 2, 1.5)], .8, 2), 2.6, -1.3), D, T(x, foot + 2, 0) @ RY(90), .3, 1, W, cuts=[(box(8, notch, 12, 0, 0, 0), T(x, top - notch * .8, 0) @ RX(-90))], cutmat="G_Void")
    for t in (-1, 1): p.add(ball(1.0, 10, 6), "G_White", T(x - 1.4, top - notch * .55, t * (notch * .5 + 1.9))); p.add(ext(fil([(-8, 0), (8, 0), (4.5, top - foot + 2.4, 3), (-4.5, top - foot + 2.4, 3)], .8, 3), 1.6, -.8), P, T(x, foot + 1, t * (wide * .5 - .3)), .4, 1, W); p.screw(1.5, T(x, foot + 5, t * (wide * .5 + .6)) @ flip(t), BR)


def knurl(p, x, r, L, y=0, n=36, mat="G_BrassOld"):
    for i in range(n): p.add(box(L, 1.1, .8, 0, 0, 0), mat, AX(x + L / 2, y) @ RZ(i * 360 / n) @ T(r, 0, 0) @ RY(90))


# ------------------------------------------------------------------------------------------------ the Alderman
APAN = [(-23.5, -36, 5), (-15.5, -48.5, 5), (-18.3, -58, 12), (-25.2, -74.5, 20), (-30.2, -93, 14), (-25.6, -104.6, 4), (-43, -107.9, 20), (-59.4, -103.4, 5), (-55.6, -88.4, 18), (-47.2, -67.2, 20), (-34.4, -45.5, 14), (-31, -33, 6)]


def drum6(p, mat, edge, deep):
    """The cylinder: six chambers; deep: how far the flutes go in (0: none)."""
    A = AX(*g.CYL); L, r, pc = 38.4, 18.3, 12.2; an = [180 + 60 * k for k in range(6)]
    cuts = [(lathe([(0, -30), (4.75, -30), (4.75, 30), (0, 30)], 16), A @ RZ(q) @ T(pc, 0, 0)) for q in an] + [(box(3.4, 3.6, 5.2, 0, 0, 0), A @ RZ(q + 9) @ T(r + .4, 0, -L / 2 + 5)) for q in an]
    if deep: cuts += [(lathe([(0, -9), (3.2, -8), (5.6, -5), (6.4, -1), (6.4, 30), (0, 30)], 18), A @ RZ(q + 30) @ T(21.4 - deep, 0, -1)) for q in an]
    p.add(lathe(fil([(0, -L / 2), (r, -L / 2, .6), (r, L / 2 - 2.6, 1), (r - 1.8, L / 2, 1), (0, L / 2)], .8, 2), -48), mat, A, .35, 1, edge, cuts=cuts, sharp=38, limit=38)
    p.add(ext([(q * math.cos(math.radians(b)), q * math.sin(math.radians(b))) for k in range(6) for b, q in ((60 * k, 4.2), (60 * k + 14, 6.6), (60 * k + 40, 6.4))], 1.5, -L / 2 - 1.4), ST, A, .25); p.add(lathe(fil([(3.3, L / 2 - 1), (6.6, L / 2 - 1), (6.6, L / 2 + .9), (3.3, L / 2 + .9)], .4, 1), 28, True), edge, A)
    return A, an


def rod(p, x, L, mat): p.add(flute([(0, 0, 0), (2.4, 0, 0), (2.4, 4, 0), (3.6, 4.4, 1), (3.6, L - 1, 1), (2.8, L, 0), (0, L, 0)], 14, .4, 2, [0, 1]), mat, AX(x, g.CYL[1]), sharp=35)


def alderman_new():
    G = Gun("AldermanNew"); e = 141 + AL; slot = (hull([(103, 30, -7.4, -40, 2, 2), (128, 30, -7.4, -40, 2, 2)], 2), None)
    r = G.part("barrel"); tube(r, 43, e, 10.4, 8.4, 4.4, B, BW, deep=30); r.add(ext(fil([(56, 5), (56, 9.6), (e - 3, 9.6), (e - 1.4, 7.6), (e - 1.4, 5)], .6, 1), 6.4, -3.2, [[(x, 6.4), (x + 13, 6.4), (x + 13, 8.2), (x, 8.2)] for x in range(64, int(e) - 24, 18)]), B, None, .4, 1, BW)
    r.add(ext(fil([(52, -4), (e - 7, -4), (e - 3, -8, 3), (e - 6, -15, 4), (e - 16, -19, 5), (52, -19)], 1.5, 3), 10.4, -5.2), B, None, 1.4, 2, BW, cuts=[slot], cutmat=D, limit=50)
    for x in (138, 142, e - 14): r.add(lathe(fil([(7.6, 0), (9.7, 0), (9.7, 2.2), (7.6, 2.2)], .5, 1), 34, True), BR, AX(x))
    rod(G.part("ejector", (106, g.CYL[1], 0)), 106, 14, BR)
    s = G.part("sight"); leaf(s, 8, 9.2, 18.6, 11, 3.2); f = G.part("front"); bar(f, 129, 8.6, 18.2, 3.6)
    m = G.part("magazine", (*g.CYL, 0)); A, an = drum6(m, NB, SA, 0); m.add(lathe(fil([(17.6, 4), (18.7, 4), (18.7, 9), (17.6, 9)], .4, 1), 48, True), BR, A); [m.add(torus(18.3, .3, 60, 4, z), "G_SatinShade", A) for z in (-3, 1, 12)]
    g_ = G.part("grip"); pan = fil([(-22, -35, 5), (-13.5, -48.5, 5), (-16, -60, 10), (-25.5, -72, 12), (-26, -84, 8), (-29.5, -96, 10), (-23, -111, 5), (-44, -115, 20), (-63, -109, 6), (-58, -88.4, 18), (-49, -67.2, 20), (-35.4, -45.5, 14), (-31, -33, 6)], 4, 3); panel(g_, pan, 7.1, RW, 11.4, [(-37 - i * 1.25, -64 - i * 4.4, 9.5, 14) for i in range(9)], "G_RedWoodInk")
    for t in (-1, 1): g_.add(lathe(fil([(0, -2), (6, -2), (6, .5), (5, 1), (4.6, .6), (0, .6)], .3, 1), 28), BR, T(-28, -50.5, t * 16.0) @ flip(t)); g_.screw(2.4, T(-44, -104, t * 15.2) @ flip(t), BR)
    k = G.part("action", (-12, -6, 0)); k.add(ext(fil([(-6, -12), (-3.6, 0), (-3.2, 9.4, 1), (-8.4, 12.2, 2), (-15, 12.4, 3), (-24, 12.2, 3), (-34, 12.4, 1.5), (-34.4, 9.6, 1.2), (-24.5, 7, 4), (-18.6, 2, 4), (-17, -4), (-17.5, -12)], 1, 3), 5.6, -2.8, [fil([(-13.8, 9.4), (-7.4, 8.4), (-8.0, 1.0), (-14.6, 1.0)], 1.6, 3)]), NB, None, .5, 2); k.add(ext(rect(10.5, 9.4, 2.4, 3), 1.8, -.9), BR, T(-30.6, 12.4, 0) @ RZ(3) @ RX(90), .4, 1)
    for i in range(6): k.add(box(.6, 8.6, .5, -26.8 - i * 1.5, 0, 0), "G_BrassOld", T(0, 13.35, 0) @ RX(-90))
    return G.build()


def alderman_two():
    G = Gun("AldermanTwo"); e = 141 + AS
    r = G.part("barrel"); tube(r, 43, e, 10.8, 10.0, 4.4, K, W, deep=20); r.add(lathe(fil([(9, 0), (11, 0), (11, 5), (9, 5)], .8, 2), 34, True), P, AX(e - 7), .3, 1, W); r.add(ext(fil([(56, 5), (56, 10), (e - 1.5, 10), (e - 1.5, 5)], .6, 1), 7.4, -3.7), P, None, .5, 1, W)
    r.add(ext(fil([(52, -4), (72, -4), (73, -17, 4), (68, -19, 3), (52, -19)], 1.5, 3), 11.4, -5.7), P, None, 1.4, 2, W, limit=50); [r.add(box(1.0, 5.2, .5, 59 + i * 4, 0, 0), D, T(0, 9.9, 0) @ RX(-90)) for i in range(6)]
    rod(G.part("ejector", (106, g.CYL[1], 0)), 73, 11, ST)
    s = G.part("sight"); peep(s, 8, 18.6, 9.2, 4.6, 1.5, 3.4); f = G.part("front"); needle(f, 129, 8.6, 18.8)
    m = G.part("magazine", (*g.CYL, 0)); A, an = drum6(m, K, W, 2.2); [m.add(lathe([(0, 0), (1.3, 0), (1.1, .4), (0, .5)], 12), BR, A @ RZ(q) @ T(18.2, 0, 11) @ RY(90)) for q in an]
    m.add(lathe(fil([(18, -2), (19.1, -2), (19.1, 2), (18, 2)], .4, 1), 48, True), P, A @ T(0, 0, -11), .2, 1, W)
    g_ = G.part("grip"); panel(g_, fil(APAN, 4, 3), 7.1, PW, 6.2, [(-39.5 + u, -76 - u * .3, 30, 66) for u in (-7, -3.5, 0, 3.5, 7)], PI)
    for t in (-1, 1): g_.screw(2.2, T(-26.5, -50, t * 11.6) @ flip(t), W); g_.screw(2.2, T(-44, -100, t * 11.2) @ flip(t), W)
    k = G.part("action", (-12, -6, 0)); k.add(ext(fil([(-5, -12), (-3.0, 0), (-3.0, 9.4, 1), (-9, 11, 2), (-17, 12, 3), (-23, 11, 3), (-20, 1, 4), (-18, -4), (-18.5, -12)], 1, 3), 8.4, -4.2), P, None, .7, 2, W)
    k.add(ext(circ(6.8, 28), 7.4, -3.7, [[(x * .46, y * .46) for x, y in circ(6.8, 18)]]), P, T(-26.5, 7.6, 0), .8, 2, W); k.add(torus(6.9, .6, 32, 6), W, T(-26.5, 7.6, 0))
    return G.build()


# ------------------------------------------------------------------------------------------------ the Harbor
HROWS = [(-57, 1, -36, 13.2), (-72, -5, -47, 14.6), (-90, -13, -60, 15.4), (-108, -21, -72, 15.8), (-124, -25, -79, 16), (-138, -26, -80, 16.4), (-152, -26, -81, 17.2)]


def side(rows, x, y, e=2.25, out=.25):
    """How far out the wood of a stock is at this place."""
    R = sorted((r[0], (r[1] + r[2]) / 2, (r[1] - r[2]) / 2, r[3]) for r in curve(rows, 4)); X = [r[0] for r in R]; c, h, w = (float(np.interp(x, X, [r[i] for r in R])) for i in (1, 2, 3)); q = min(1, abs(y - c) / h); return w * (1 - q ** e) ** (1 / e) + out


def clamp(p, mat, edge):
    p.add(ext([(-14.8 * math.sin(q), 14.8 * math.cos(q)) for q in np.linspace(-2.2, 2.2, 22)] + [(-16.4 * math.sin(q), -29.5 - 16.4 * math.cos(q)) for q in np.linspace(-2.2, 2.2, 22)], 11, -5.5), mat, T(492, 0, 0) @ RY(90), .8, 1, edge, limit=50); p.screw(3, T(492, -14.6, 11.6), ST)


def butt(p, x, y, h, w, n=6, pad=20, mat=RU):
    p.add(loft([oval(q, y, h * k, w * k, 30, 2.3) for q, k in ((x, .99), (x - 2, 1), (x - pad + 3, 1.0), (x - pad, .97), (x - pad - 1.5, .90))]), mat, None, sharp=50)


def slab(p, bars, mat, edge, thick):
    for z in (-14.8, 14.8): p.add(hull([(100, thick, -20.6, -31.4, .6, .6), (272, thick, -20.6, -31.4, .6, .6)], 2), mat, T(0, 0, z), .3, 1, edge)


def harbor_new():
    G = Gun("HarborNew"); e = 639 + HL; Y = -29.5
    r = G.part("barrel"); tube(r, 148, e, 15, 11.4, 9.3, B, BW, deep=110); clamp(r, BR, "G_BrassOld"); r.add(ext(fil([(170, 12), (170, 19.6), (e - 34, 17.6), (e - 34, 10.6)], .5, 1), 5.4, -2.7, [[(x, 14.2), (x + 34, 14.2), (x + 34, 16.6), (x, 16.6)] for x in range(180, int(e) - 90, 48)]), B, None, .4, 1, BW)
    for x in (e - 26, e - 5): r.add(lathe(fil([(10.4, 0), (13, 0), (13, 3), (10.4, 3)], .7, 2), 36, True), BR, AX(x))
    s = G.part("sight"); leaf(s, -21, 20, 34.5, 15, 5.0); f = G.part("front"); bar(f, 630, 9, 34, 5.2, 14)
    m = G.part("magazine"); m.add(lathe([(0, 0), (13.2, 0), (13.2, 442), (0, 442)], 32), NB, AX(148, Y)); m.add(lathe(fil([(0, 0), (15, 0), (15, 15), (13, 19), (6, 21), (0, 21)], 1.2, 3), 36), BR, AX(586, Y)); knurl(m, 588, 15, 11, Y)
    for x in (430, 520, 576): m.add(torus(13.3, .5, 36, 5), BW, AX(x, Y))
    w = G.part("stock"); w.add(stock(HROWS + [(-180, -20, -90, 20.8), (-230, -13, -112, 23.4), (-320, -13, -142, 23.6), (-388, -20, -164, 22.0)]), RW, None, sharp=60); w.add(loft([oval(x, -92, 71.6, 21.6, 30, 2.3) for x in (-387, -392)]), BR, None, sharp=50); butt(w, -392, -92.5, 71.6, 21.8, pad=26)
    for i in range(10):  # cut lines on the wrist
        for t in (-1, 1): w.add(sweep([(x, y, t * side(HROWS, x, y)) for x, y in ((-88 - i * 4.4 + u, -42 - i * 1.7 - u * .8) for u in np.linspace(-13, 13, 9))], .7, 4), "G_RedWoodInk")
    w.add(ext(rect(26, 13, 3, 3), .7, 0), BR, T(-250, -62, -23.5) @ RY(180), .3, 1); w.text("HARBOR", 3.6, "G_BrassOld", T(-250, -63.4, -24.3) @ RY(180), .15)
    k = G.part("action"); q = [(0, 0), (17, 0), (19.4, 4), (20.6, 20), (19.8, 44), (21.4, 78), (20.0, 112), (21.0, 136), (19.6, 150), (17, 156), (0, 156)]; k.add(lathe(fil(q, 3, 3), -40), RW, AX(268, -28.5), sharp=62)
    for i in range(5): k.add(torus(21.3 - abs(i - 2) * .12, .6, 40, 5), "G_RedWoodInk", AX(334 + i * 6, -28.5))
    for x in (265, 422): k.add(lathe(fil([(13.4, 0), (18.4, 0), (18.4, 5), (13.4, 5)], .8, 2), 32, True), BR, AX(x, Y))
    slab(k, None, NB, None, 2.2); return G.build()


def harbor_two():
    G = Gun("HarborTwo"); e = 639 + HS; Y = -29.5
    r = G.part("barrel"); tube(r, 148, e, 15.2, 12.4, 9.3, K, W, deep=80); clamp(r, P, W); r.add(lathe(fil([(11, 0), (14.4, 0), (14.4, 24), (11, 24)], 1, 2), 36, True), P, AX(e - 26), .4, 1, W)
    for q in (-20, -15): r.add(torus(14.4, .5, 36, 5), D, AX(e + q))
    for i in range(6): r.add(hull([(168 + i * 48, 13, 17.0 - i * .4, 12, 1, 1), (196 + i * 48, 13, 17.0 - i * .4, 12, 1, 1)], 2), P, None, .5, 1, W)  # a shield against the heat
    s = G.part("sight"); peep(s, -21, 34.5, 20, 7.0, 2.0, 5.0); f = G.part("front"); needle(f, 630, 10, 35.0, 5)
    m = G.part("magazine"); m.add(lathe([(0, 0), (13.2, 0), (13.2, 354), (0, 354)], 32), K, AX(148, Y)); m.add(lathe(fil([(0, 0), (14.6, 0), (14.6, 9), (12, 12), (0, 12)], 1, 2), 34), P, AX(500, Y), .4, 1, W); m.add(lathe([(0, 0), (6, 0), (6, 1.4), (0, 1.8)], 20), BR, AX(511.6, Y))
    lip = fil([(12, -14.5, 5), (106, -14.5, 5), (106, 14.5, 5), (12, 14.5, 5)], 5, 4); m.add(ext(lip, 5, -2.5, [fil([(20, -11, 4), (99, -11, 4), (99, 11, 4), (20, 11, 4)], 4, 4)]), BR, T(0, -52.4, 0) @ RX(90), 1.4, 2, "G_BrassOld")  # a wide mouth for the shells
    w = G.part("stock"); hole = (ext(fil([(-196, -48, 12), (-344, -52, 14), (-344, -128, 14), (-318, -126, 14)], 12, 5), 90, -45), None); w.add(stock(HROWS + [(-180, -26, -90, 17.6), (-250, -27, -119, 17.8), (-320, -28, -143, 17.8), (-388, -30, -160, 17.4)]), PW, None, cuts=[hole], cutmat=PW, sharp=50); butt(w, -387, -95.5, 65.4, 17.6)
    w.add(loft([[(x, y, z) for y, z in fil([(-26.4 + d, -14.6 - d), (-26.4 + d, 14.6 + d), (-47, 18.2 + d), (-47, -18.2 - d)], 5, 4)] for x, d in ((-206, .2), (-209, 1.2), (-321, .6), (-324, -.4))]), LE, None, sharp=60)
    for i in range(8): w.add(torus(1.1, .4, 12, 4), D, T(-218 - i * 13.6, -42, -19.2)); w.add(torus(1.1, .4, 12, 4), D, T(-218 - i * 13.6, -42, 19.2))
    for i in range(6):
        for t in (-1, 1): w.add(sweep([(x, y, t * side(HROWS, x, y)) for x, y in ((-90 - i * 7 + u, -43 - i * 2.4 - u * 1.8) for u in np.linspace(-8, 8, 9))], .7, 4), PI)
    k = G.part("action"); q, x = [(0, 0), (17, 0), (20, 3)], 8
    while x < 116: q += [(21.8, x + 1), (21.8, x + 8.6), (20.0, x + 9.6), (20.0, x + 11.6)]; x += 13
    k.add(lathe(q + [(21.4, 124), (0, 124)], -40), PW, AX(268, -28.5), sharp=50); k.add(lathe(fil([(0, 0), (21.8, 0), (21.8, 30), (18, 34), (0, 34)], 1, 2), -40), P, AX(390, -28.5), .5, 1, W); k.add(lathe(fil([(13.4, 0), (19, 0), (19, 8), (13.4, 8)], .8, 2), 32, True), P, AX(263, Y), .4, 1, W)
    slab(k, None, P, W, 3.6); return G.build()


# ------------------------------------------------------------------------------------------------ the Riveter
def jacket(r, e, mat, edge, wood, step, long_, barrel, tip):
    """Barrel in a jacket with windows, and the wood under it. e: where the jacket ends."""
    n = 0; cuts = [(lathe([(0, -1), (15.4, -1), (15.4, 400), (0, 400)], 24), AX(148))]
    for j in range(6):
        x = 182 + (j % 2) * step / 2
        while x + long_ < e - 12: cuts.append((hull([(x, 40, 4.6, -4.6, 4.5, 4.5), (x + long_, 40, 4.6, -4.6, 4.5, 4.5)], 3), RX(60 * j) @ T(0, 0, 20))); x += step; n += 1
    r.add(lathe(fil([(0, 0), (18.6, 0), (18.6, e - 176, 1), (17.4, e - 172, 1), (17.4, e - 148, 1.5), (0, e - 148)], 1, 1), -40), mat, AX(148), cuts=cuts, cutmat=edge, sharp=34); tube(r, 148, e + tip, 10.4, 9.2, 5.9, barrel, edge, deep=90)
    F = [(160, 9), (164, 14.6), (172, 16.6)] + [(172 + i * 6, 16.6 - 1.5 * (.5 - .5 * math.cos(TAU * i * 6 / 24))) for i in range(1, 17)] + [(274, 16), (284, 13), (289, 8)]
    r.add(loft([oval(x, -25, w * 1.12, w, 26, 2.4) for x, w in F]), wood, None, sharp=65); r.screw(3, T(226, -44.4, 0) @ RX(90), BR); r.add(hull([(158, 16, -12, -34, 2, 4), (166, 20, -11, -40, 2, 4)], 3), mat, None, .6, 1, edge)


def pan40(d, x0, x1, R, mat, edge, spokes, Y=-100):
    """A round magazine of tin."""
    L = x1 - x0; D_ = AX(x0, Y); d.add(lathe(fil([(0, 0), (R - 8, 0, 2), (R - 1.5, 3, 3), (R, 6, 1.5), (R, L - 6, 1.5), (R - 1.5, L - 3, 3), (R - 8, L, 2), (0, L)], 2, 2), -56), mat, D_, sharp=34)
    for z in (6.2, L - 6.2): d.add(torus(R + .1, .8, -56, 5, z), edge, D_)
    for z0, f in ((0, -1), (L, 1)):
        for i in range(spokes): b = i * TAU / spokes; d.add(sweep([(math.cos(b) * r, math.sin(b) * r, z0 + f * .3) for r in (20, 26, 40, R - 12)], 2.0, 6, scale=lambda t: 1 - .35 * abs(2 * t - 1) ** 3), edge, D_, sharp=70)
        d.add(torus(17, 1.3, 36, 6, z0 + f * .2), edge, D_)
    d.add(hull([(63, 24, -36, -56, 3, 2), (105, 24, -36, -56, 3, 2)], 3), mat, None, .7, 1, edge)
    for z in (-5, 5): cartridge(d, AX(70, -37, z), 5.8, 23)


def key(d, x, mat, edge, w=11, Y=-100):
    R = AX(x, Y); d.add(lathe(fil([(0, 0), (13, 0), (13, 2.6), (8, 4), (0, 4)], .6, 1), 26), mat, R, .3, 1); d.add(ext(fil([(-w, -2.4), (w, -2.4), (w, 2.4), (-w, 2.4)], 1.4, 3), 9, 3), edge, R, .6, 2, mat); d.rivet(2.6, R @ T(0, 0, 12), mat)


def socket(w, mat, edge): w.add(hull([(-150, 24, -2, -36, 4, 6), (-118, 26, -8, -44, 4, 6)], 4), mat, None, .8, 1, edge)


def riveter_new():
    G = Gun("RiveterNew"); r = G.part("barrel"); jacket(r, 354 + RL, "G_Park", "G_ParkWorn", RW, 26, 8, B, 17)
    for i in range(3): r.add(lathe(fil([(17, 0), (18.8, 0), (18.8, 3), (17, 3)], .6, 1), 40, True), BR, AX(354 + RL - 20 + i * 6))
    s = G.part("sight"); leaf(s, -86, 19.6, 31, 15, 4.6); f = G.part("front"); bar(f, 334, 16, 31, 4.4)
    d = G.part("magazine", (84, -100, 0)); pan40(d, 48, 106, 64, "G_Nickel", NB, 16); key(d, 106, BR, "G_BrassOld", 14); d.text("50", 10, "G_Ink", T(64.4, -136, 0) @ RY(-90), .3)
    w = G.part("stock"); socket(w, "G_Park", "G_ParkWorn"); w.add(loft([oval(x, y, h, z, 30, 2.4) for x, y, h, z in curve([(-140, -19, 15.5, 11.8), (-165, -22, 18.5, 14.5), (-205, -31, 28, 18.5), (-260, -44, 41, 21.5), (-320, -58, 53, 22.6), (-366, -68, 62, 22.4)], 4)]), RW, None, sharp=60)
    w.add(loft([oval(x, -68.4, 62.4, 22.6, 30, 2.4) for x in (-364, -369)]), BR, None, sharp=50); butt(w, -369, -68.6, 62.4, 22.6, pad=22); w.add(lathe(fil([(0, 0), (8, 0), (8, .8), (0, 1.2)], .3, 1), 28), BR, T(-250, -44, -21.2) @ RY(180)); w.text("R", 8, "G_BrassOld", T(-250, -46.8, -22.4) @ RY(180), .2)
    k = G.part("action"); ring = [(lathe([(12.6, z), (30, z), (30, z + 7), (12.6, z + 7)], 30, True), AX(-60)) for z in (12, 26, 40, 54)]; k.add(lathe(fil([(0, 0), (16.2, 0), (16.2, 76), (0, 76)], 1, 1), 30), NB, AX(-60), .4, 1, cuts=ring, cutmat="G_SatinShade")
    k.add(lathe([(0, 0), (3.4, 0), (3.4, 24), (0, 24)], 14), NB, T(24, 3, -10) @ RY(180)); k.add(lathe(fil([(0, 0), (5, 0), (7.6, 3), (8.8, 8), (7, 13), (0, 14.6)], 2, 4), 26), BR, T(24, 3, -31) @ RY(180), sharp=60); return G.build()


def riveter_two():
    G = Gun("RiveterTwo"); r = G.part("barrel"); jacket(r, 354 + RS, K, W, PW, 44, 30, D, 17); r.add(lathe(fil([(16, 0), (20, 0), (20, 14), (16, 14)], 1, 2), 40, True), P, AX(354 + RS - 15), .5, 1, W)
    s = G.part("sight"); peep(s, -86, 31, 19.6, 7.0, 1.8, 4.6); f = G.part("front"); needle(f, 334, 16.6, 31.6, 5)
    d = G.part("magazine", (84, -100, 0)); pan40(d, 72, 105, 60.5, K, P, 6); key(d, 105, P, W, 9); d.text("30", 9, W, T(60.8, -134, 0) @ RY(-90), .3); strap(d, 88, -159, 0, 30, 8)
    w = G.part("stock"); socket(w, P, W); q = cr([(-140, -14, 0), (-180, -16, 0), (-280, -22, 0), (-344, -26, 0), (-360, -34, 0), (-366, -60, 0), (-368, -110, 0), (-364, -124, 0), (-350, -124, 0), (-300, -100, 0), (-200, -48, 0), (-142, -29, 0)], 5); w.add(sweep(q, 4.6, 14), P, None, sharp=60)
    w.add(sweep(cr([(-190, -16.6, 0), (-250, -20.2, 0), (-326, -24.9, 0)], 6), 8.6, 16), LE, None, sharp=60); [w.add(torus(8.7, .55, 24, 5), D, AX(-196 - i * 12.6, -17 - i * .76)) for i in range(11)]; butt(w, -364, -75, 52, 12, pad=16)
    k = G.part("action"); k.add(lathe(fil([(0, 0), (16.2, 0), (16.2, 76), (0, 76)], 1, 1), 30), K, AX(-60), .4, 1, W); [k.add(torus(16.2, .5, 34, 5), W, AX(-60 + z)) for z in (10, 66)]; k.add(lathe([(0, 0), (5, 0), (5, 16), (4.4, 18), (4.4, 24), (0, 24)], 16), P, T(24, 3, -10) @ RY(180))
    k.add(ball(10.4, 26, 16), PW, T(24, 3, -39)); k.add(torus(6.4, .8, 24, 5), W, T(24, 3, -31.6)); return G.build()


# ------------------------------------------------------------------------------------------------ the Longshore
LROWS = [(-190, -20, -91, 19.8), (-165, -20, -86, 18.2), (-150, -21, -87, 17), (-134, -22, -87, 16.2), (-116, -19, -78, 16), (-98, -15, -65, 16.4), (-80, -10, -54, 18), (-55, -8, -50, 21), (-20, -9, -51, 23.4), (60, -9.5, -52.5, 24.2), (120, -8.5, -49.5, 23.4), (200, -5, -43, 21.6), (300, -2, -36, 19.6), (390, 0, -31, 17.8), (430, .5, -26.5, 16.4), (440, -1.5, -21.5, 13)]


def wood(w, back, mat, cuts=(), holes=None):
    ch = [(hull([(-90, 33, 60, -15.5, 1, 6), (112, 33, 60, -15.5, 1, 6)], 4), None), (hull([(100, 27, 60, -11, 1, 11), (450, 24, 60, -9.5, 1, 10)], 5), None)]; w.add(stock(back + LROWS, 32, 2.35), mat, None, cuts=ch + list(cuts), cutmat=mat, sharp=40)


def scope(s, Y, tube_, x0, glass, front, mat, edge, rings, knobs, big):
    s.add(lathe(tube_, -36), mat, AX(x0, Y), sharp=36); s.add(lathe([(glass, -11), (glass + 4.2, -11), (glass + 5.6, -8), (glass + 5.6, 6), (glass + 3.8, 8), (glass, 8)], -34, True), RU, AX(x0, Y), sharp=50); s.add(dome(circ(glass + .2, 28), 2.2, 3), "G_Lens", AX(x0, Y) @ RY(180) @ T(0, 0, .6), sharp=80); s.add(dome(circ(front, 30), 3, 3), "G_Lens", AX(x0 + tube_[-1][1], Y), sharp=80)
    s.add(hull([(-8, 28, Y + 15, Y - 15, 8, 8), (30, 28, Y + 15, Y - 15, 8, 8)], 5), mat, None, .8, 2, edge, sharp=50)
    for M in (T(11, Y + 14, 0) @ RX(-90), T(11, Y, 13)): s.add(flute([(0, 0, 0), (9, 0, 0), (9, 3, 0), (big, 3.6, 1), (big, 12, 1), (big - 1, 13.4, 0), (0, 13.6, 0)], 24, .8, 2, [0, 1]), knobs, M, sharp=32); s.add(lathe([(0, 13.4), (big * .55, 13.4), (big * .5, 14), (0, 14)], 18), BR, M)
    for x in (-52, 78):
        s.add(lathe(fil([(rings[0], -rings[2]), (rings[1], -rings[2]), (rings[1], rings[2]), (rings[0], rings[2])], .8, 1), -30, True), rings[3], AX(x, Y), .4, 1); s.add(hull([(x - 9, 20, Y - 12, 13.5, 2, 2), (x + 9, 20, Y - 12, 13.5, 2, 2)], 2), rings[3], None, .8, 1)
        for t in (-1, 1): s.screw(3, T(x, Y - 14, t * 10) @ flip(t), ST)


def turnbolt(k, mat, edge, th, knob, kr, cuts=()):
    k.add(lathe(fil([(0, 0), (6.8, 0), (9.2, 4), (9.2, 180), (7, 182), (0, 182)], .6, 1), 26), mat, AX(-74), .3, 1, edge, cuts=list(cuts), cutmat="G_SatinShade"); k.add(flute([(0, -30, 0), (8, -30, 0), (10.4, -27, 1), (10.4, -8, 1), (9.4, 0, 0), (0, 0, 0)], 20, .7, 2, [0, 1]), mat, AX(-74), sharp=32)
    k.add(sweep(cr([(-52, -1, 4), (-52, -4, 18), (-55, -13, 32), (-60, -25, 42), (-63, -32, 47)], 5), th, 12, scale=lambda t: 1.15 - .25 * t), mat); k.add(ball(kr, 26, 14), knob, T(-64, -37, 50))


def rifle_barrel(r, e, mat, edge, r1): r.add(lathe([(4.6, e - 115), (4.6, e - 230), (0, e - 230.1), (0, 0), (15.6, 0), (15.6, 24), (13.2, 60), (r1 + 1.6, 200), (r1, e - 156), (r1, e - 116), (r1 - 1, e - 114.6), (5.4, e - 115)], -34), mat, AX(114), sharp=40); r.add(torus(7.4, .8, 30, 5, e - 115), edge, AX(114))


def boxmag(m, low, mat, edge):
    q = [c for c in curve([(68, -34), (68.4, -52), (69.8, -76), (72.5, -101), (76.6, -136)], 4) if c[1] >= low - .1]; m.add(loft([[(x + u, y + u * .06, z) for u, z in fil([(-38, -10), (38, -10), (38, 10), (-38, 10)], 3, 3)] for x, y in q]), mat, None, .5, 1, edge, sharp=40); return q[-1]


def longshore_new():
    G = Gun("LongshoreNew"); e = 697 + LL; r = G.part("barrel"); rifle_barrel(r, e - 40, B, BW, 9.6); bore = (lathe([(0, -2), (6, -2), (6, 80), (0, 80)], 24), AX(e - 44)); port = [(hull([(e - 34 + i * 10, 40, 4.4, -4.4, 1.6, 1.6), (e - 29 + i * 10, 40, 4.4, -4.4, 1.6, 1.6)], 2), None) for i in range(3)]
    r.add(lathe(fil([(0, 0), (11, 0), (13.4, 5), (13.4, 40), (11.6, 44), (0, 44)], 1, 2), 36), NB, AX(e - 44), .5, 1, cuts=[bore] + port, cutmat="G_Void", limit=44); [r.add(torus(x_, .7, 36, 5), BR, AX(q)) for x_, q in ((13.4, e - 38), (13.4, e - 3))]; r.add(lathe(fil([(9, 0), (12.2, 0), (12.2, 8), (9, 8)], .7, 2), 32, True), BR, AX(470))
    s = G.part("sight"); Y = 45.0; scope(s, Y, [(0, 0), (21, 0), (22, 2), (22, 30), (18, 40), (16.4, 46), (16.4, 176), (18, 184), (27, 214), (28.4, 218), (28.4, 252), (27.4, 254), (25.6, 254), (25.6, 242), (0, 242)], -138, 17.6, 25.4, B, BW, (16.4, 20.6, 9, BR), BR, 11.4)
    for z in (33, 220, 247): s.add(torus(22.1 if z == 33 else 28.5, .7, -36, 5, z), BR, AX(-138, Y))
    m = G.part("magazine", (68, -52, 0)); x, y = boxmag(m, -136, "G_Nickel", NB); m.add(loft([[(x + dx + u, y + dy + u * .1, z) for u, z in fil([(-41, -12.4), (41, -12.4), (41, 12.4), (-41, 12.4)], 3, 3)] for dx, dy in ((-.8, 8), (.6, -5))]), BR, None, .9, 2, "G_BrassOld"); cartridge(m, AX(34, -29, 3), 5.9, 50, 18, (4.0, 38))
    for t in (-1, 1): [m.add(sweep([(69 + q + (y_ + 34) * -.06, y_, t * 10) for y_ in np.linspace(-58, -122, 7)], 1.7, 6), NB) for q in (-16, 0, 16)]
    w = G.part("stock"); wood(w, [(-416, -20, -157, 21.8), (-380, -15, -150, 23.4), (-300, -13, -130, 24.4), (-230, -15, -107, 23)], RW); w.add(loft([oval(x, -88.5, 68, 22, 30, 2.35) for x in (-414, -419)]), BR, None, sharp=50); butt(w, -419, -88.5, 68, 22, pad=22); w.add(hull([(384, 38, 12, -33, 14, 14), (398, 37, 12, -32, 14, 14)], 6), BR, None, .8, 1, "G_BrassOld", sharp=50)
    for x, y in ((-300, -132), (372, -31.6)): w.add(lathe([(0, 0), (4.4, 0), (3.4, 4), (0, 4)], 14), BR, T(x, y, 0) @ RX(90)); w.add(torus(7, 1.6, 18, 6), BR, T(x, y - 9, 0) @ RY(90))
    q = cr([(372, -44, 0), (330, -62, -8), (240, -96, -13), (120, -118, -15), (-20, -130, -14), (-160, -142, -11), (-250, -147, -6), (-300, -145, 0)], 6); w.add(sweep(q, fil([(-1.3, -13), (1.3, -13), (1.3, 13), (-1.3, 13)], .5, 1), up=(0, 0, 1)), "A_Strap", None, sharp=50)
    for t in (-1, 1): [w.add(sweep([(150 + i * 13, -12, t * (22.9 - i * .28)), (158 + i * 13, -30, t * (21.6 - i * .28))], .8, 5), "G_RedWoodInk") for i in range(14)]
    k = G.part("action"); turnbolt(k, NB, None, 4.6, BR, 10.6, [(hull([(-60 + i * 30, 40, 2.6, -2.6, 2, 2), (-40 + i * 30, 40, 2.6, -2.6, 2, 2)], 2), RX(45) @ T(0, 0, 26)) for i in range(5)]); return G.build()


def longshore_two():
    G = Gun("LongshoreTwo"); e = 697 + LS; r = G.part("barrel"); rifle_barrel(r, e, K, W, 11.4); r.add(lathe(fil([(10, 0), (13.6, 0), (13.6, 18), (10, 18)], 1, 2), 36, True), P, AX(e - 20), .4, 1, W); [r.add(torus(11.6 + i * 0, .5, 34, 5), D, AX(462 + i * 9)) for i in range(8)]
    s = G.part("sight"); Y = 45.0; scope(s, Y, [(0, 0), (18.4, 0), (19, 2), (19, 26), (15, 36), (12.7, 42), (12.7, 330), (14, 338), (18.6, 352), (19, 356), (19, 392), (18.4, 394), (17.2, 394), (17.2, 384), (0, 384)], -138, 15.0, 17.0, K, W, (12.7, 17.2, 7, P), P, 13.2)
    [s.add(box(.5, 3, .5, 0, 0, 0), "G_White", T(11, Y + 25, 0) @ RY(i * 24) @ T(13.3, 0, 0) @ RY(90) @ RZ(0)) for i in range(15)]
    m = G.part("magazine", (68, -52, 0)); x, y = boxmag(m, -88, K, W); m.add(loft([[(x + dx + u, y + dy + u * .06, z) for u, z in fil([(-40, -11.6), (40, -11.6), (40, 11.6), (-40, 11.6)], 3, 3)] for dx, dy in ((-.3, 2), (.3, -4))]), P, None, .8, 1, W); strap(m, x, y - 3, 3, 34, 7.5); cartridge(m, AX(34, -29, 3), 5.9, 50, 18, (4.0, 38))
    for t in (-1, 1): [m.add(ext(rect(5, 13, 2.4, 3), .4, 0), BR, T(52 + i * 16, -66, t * 9.95) @ flip(t)) for i in range(3)]
    w = G.part("stock"); hole = (ext(fil([(-216, -46, 12), (-370, -52, 14), (-370, -124, 14), (-330, -116, 14)], 12, 5), 90, -45), None); wood(w, [(-416, -29, -152, 17.4), (-380, -26, -145, 18.2), (-300, -24, -123, 18.6), (-230, -22, -103, 19)], PW, [hole]); butt(w, -414, -90.5, 62, 17.4, pad=16); w.add(hull([(384, 38, 12, -33, 14, 14), (398, 37, 12, -32, 14, 14)], 6), P, None, .8, 1, W, sharp=50)
    w.add(loft([[(x, y_, z) for y_, z in fil([(-23.4 + d, -15 - d), (-23.4 + d, 15 + d), (-44, 19.0 + d), (-44, -19.0 - d)], 5, 4)] for x, d in ((-226, .2), (-229, 1.2), (-341, 1.0), (-344, 0))]), LE, None, sharp=60)
    for t in (-1, 1): [w.add(sweep([(128 + i * 15, -16, t * (23.6 - i * .32)), (142 + i * 15, -16, t * (23.5 - i * .32))], 1.0, 5), PI) for i in range(13)]; [w.add(torus(1.1, .4, 12, 4), D, T(-238 - i * 13.6, -39, t * 20)) for i in range(8)]
    k = G.part("action"); turnbolt(k, K, W, 6.0, PW, 12.4); k.add(torus(8.4, .8, 24, 5), W, T(-61.4, -29.4, 45.2) @ RX(-40)); return G.build()


NEW = {"alderman": alderman_new, "harbor": harbor_new, "riveter": riveter_new, "longshore": longshore_new}
TWO = {"alderman": alderman_two, "harbor": harbor_two, "riveter": riveter_two, "longshore": longshore_two}
