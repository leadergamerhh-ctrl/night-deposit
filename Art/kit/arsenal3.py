"""The second piece for each place of the four guns of arsenal2.py: a silencer or a short barrel, a fine sight, a quick magazine, a slim grip, a heavy action. Dull black steel, leather and pale wood,
so that they are told apart from the first ones (brass, red wood, bright steel) at a glance. Drawn like those: millimetres, x to the muzzle, y up, each at the pivot of the old piece.
`front` of the Doorman is the bead at the muzzle: a piece of its own, because it moves with the end of the barrels. For the bench it belongs to the sight."""
import math
from mathutils import Vector as V
from kit.arsenal import AX, Gun, cartridge, curve, hull, oval, stock
from kit.arsenal2 import CANAL_WOOD, flip, grooves, panel, tube
from kit.gadgets import RX, RY, RZ, SC, T, TAU, ball, box, circ, cr, ext, fil, lathe, loft, rect, sweep, torus
from nr_mesh import MATS

MATS.update({"G_PaleWood": (None, (.155, .082, .034), .46, 0, 0), "G_PaleWoodInk": (None, (.045, .021, .008), .6, 0, 0)})
P, W, D, K = "G_Park", "G_ParkWorn", "G_SteelDark", "G_Black"


def silencer(p, x0, L, R, bore, name, size=4.0):
    """A long black tin in front of the muzzle, closed with a collar that is turned by hand."""
    tube(p, x0, x0 + L, R, R, bore, K, W, deep=26); p.add(lathe(fil([(R - 3, 0), (R + .9, 0), (R + .9, 15), (R - 3, 15)], .9, 2), 40, True), P, AX(x0 + 3), .4, 1, W)
    for i in range(30): p.add(box(11, 1.1, .8, 0, 0, 0), D, AX(x0 + 10.5) @ RZ(i * 12) @ T(R + .8, 0, 0) @ RY(90))
    for q in (.30, .33, .36, .86, .89): p.add(torus(R - .15, .55, 40, 5), D, AX(x0 + L * q))
    p.add(lathe(fil([(R - 2, 0), (R + .4, 0), (R + .4, 5), (R - 2, 5)], .6, 1), 40, True), P, AX(x0 + L - 7), .3, 1, W); p.text(name, size, W, T(x0 + L * .62, -size * .35, -R - .05) @ RY(180), .22, sx=.95)


def strap(p, x, y, lean, drop, w, mat="G_LeatherEdge"):
    """A loop under a magazine for the finger that pulls it out."""
    q = cr([(x - 6, y + 2, 0), (x - 9 + lean * .3, y - drop * .45, 0), (x - 3 + lean, y - drop, 0), (x + 5 + lean, y - drop * .8, 0), (x + 8 + lean * .4, y - drop * .35, 0), (x + 6, y + 2, 0)], 6)
    p.add(sweep(q, fil([(-.9, -w), (.9, -w), (.9, w), (-.9, w)], .5, 1), up=(0, 0, 1)), mat, None, sharp=50)


def peep(p, x, y, foot, wide, r=2.0, R=4.4):
    """A small disc with a hole, on a slide between two wheels of brass."""
    p.add(hull([(x - 8, wide * 2, foot + 3.6, foot, 1.2, .6), (x + 8, wide * 2, foot + 3.0, foot, 1.2, .6)], 3), P, None, .5, 1, W)
    p.add(lathe(fil([(r, 0), (R, 0), (R, 2.2), (r, 2.2)], .4, 1), 32, True), D, AX(x - 1.1, y), sharp=40)
    if y - R > foot + 2: p.add(box(2.2, 3.4, y - R - foot, 0, 0, 0), D, T(x, foot + .5, 0) @ RX(-90), .3)
    for t in (-1, 1): p.add(lathe(fil([(0, 0), (2.9, 0), (2.9, 2.4), (0, 2.8)], .4, 1), 20), "G_Brass", T(x, foot + 1.8, t * (wide + .1)) @ flip(t)); p.add(box(4.6, .7, .5, 0, 0, 0), D, T(x, foot + 1.8, t * (wide + 2.8)) @ flip(t))


# ------------------------------------------------------------------------------------------------ the Sparrow
def sparrow_two():
    G = Gun("SparrowTwo"); ax = V((-14, -62)).normalized()
    r = G.part("barrel"); tube(r, -30, 66, 5.9, 5.3, 3.2, D, W, deep=20); silencer(r, 61, 96, 10.6, 4.2, "HUSH", 3.6)
    s = G.part("sight", (0, 9, 0)); peep(s, -55, 12.6, 7.6, 5.0, 1.2, 2.7)
    f = s; f.add(ext(fil([(44, 7), (54, 7), (53, 9.8), (45, 9.8)], .4, 1), 3, -1.5), P, None, .3, 1, W); f.add(ext(fil([(48, 9), (51.6, 9), (50.8, 12.7), (49.6, 12.7)], .2, 1), 1.0, -.5), "G_Brass")
    # magazine: one round fewer, windows in the sides, a loop of leather
    m = G.part("magazine", (-49, -82, 0)); q = [(V((-36, -14)) + ax * d) for d in (0, 34, 64)]; m.add(loft([[(p.x + u, p.y - u * .16, z) for u, z in fil([(-11.6, -4.6), (11.6, -4.6), (11.6, 4.6), (-11.6, 4.6)], 1.6, 3)] for p in q]), D, None, .4, 1, W)
    m.add(ext(fil([(-31, -80.5), (-63, -77.6), (-64, -82, 1.5), (-29, -85.4, 2)], .8, 2), 13.4, -6.7), P, None, .7, 2, W); strap(m, -47, -83, -5, 21, 4.2); cartridge(m, AX(-46, -12), 4.1, 15, 6)
    g_ = G.part("grip"); pan = fil([(-23, -26, 3), (-49, -26, 3), (-50, -44, 14), (-59.5, -75, 3), (-38, -77, 3), (-28.4, -48, 16)], 3, 4); panel(g_, pan, 8.1, "G_PaleWood", 2.2, [(-41.5 + u, -51.5 - u * .22, 17.5, 76) for u in (-6.4, -3.2, 0, 3.2, 6.4)], "G_PaleWoodInk")
    for t in (-1, 1): g_.screw(1.8, T(-35.5, -31.5, t * 9.7) @ flip(t), W)
    # action: a thick black slide with square shoulders and a weight in front
    k = G.part("action"); hollow = (lathe([(0, -4), (6.4, -4), (6.4, 200), (0, 200)], 22), AX(-34)); port = (hull([(-4, 14, 14, .8, 2, 2), (22, 14, 14, .8, 2, 2)], 3), T(0, 0, 7))
    k.add(hull([(-66, 17, 7.4, -7, 2.4, .8), (-62, 20.6, 9.6, -7, 2.6, .8), (57, 20.6, 9.6, -7, 2.6, .8), (60, 18.4, 8.2, -5.8, 2.4, .8)], 4), K, None, .5, 1, W, cuts=[hollow, port], cutmat=D, sharp=34, limit=44)
    for t in (-1, 1): k.add(hull([(26, 1.6, 4.4, -5.4, .6, .6), (54, 1.6, 4.4, -5.4, .6, .6)], 2), P, T(0, 0, t * 10.5), .4, 1, W); [k.screw(1.6, T(x, -.6, t * 11.3) @ flip(t), W) for x in (31, 49)]
    grooves(k, [-59 + i * 4.8 for i in range(5)], -5.6, 5.8, 10.25, D, 0, 2.0); k.text("SPARROW", 3.2, W, T(-1, 1.4, -10.28) @ RY(180), .2, sx=.95)
    return G.build()


# ------------------------------------------------------------------------------------------------ the Courier
def courier_two():
    G = Gun("CourierTwo"); ax = V((-20, -92)).normalized()
    r = G.part("barrel"); tube(r, -36, 144, 8.0, 7.4, 5.7, D, "G_BluedWorn", deep=30); r.add(lathe(fil([(7.4, 0), (10.6, 0), (10.6, 4.6), (9.6, 6), (7.4, 6)], .7, 2), 30, True), W, AX(127.6)); silencer(r, 137, 138, 15.4, 6.4, "HUSH")
    s = G.part("sight", (0, 14, 0)); peep(s, -68, 19.6, 12.6, 7.4, 1.5, 3.6)
    f = s; f.add(ext(fil([(110, 9), (125, 9), (124, 15.4), (111, 15.4)], .6, 1), 5, -2.5), P, None, .4, 1, W); f.add(ext(fil([(115.5, 14), (120.5, 14), (119.4, 19.7), (117.6, 19.7)], .3, 1), 1.4, -.7), "G_Brass")
    m = G.part("magazine", (-64, -112, 0)); q = [(V((-44, -20)) + ax * d) for d in (0, 48, 91)]; m.add(loft([[(p.x + u, p.y - u * .16, z) for u, z in fil([(-15.6, -6.4), (15.6, -6.4), (15.6, 6.4), (-15.6, 6.4)], 2.4, 3)] for p in q]), P, None, .5, 1, W)
    m.add(ext(fil([(-43.4, -110.6), (-83, -107), (-84, -112, 2), (-43.4, -116, 2)], 1, 2), 17.4, -8.7), P, None, .8, 2, W); strap(m, -64, -113, -7, 27, 5.6); cartridge(m, AX(-60, -17), 5.8, 23)
    for t in (-1, 1): [m.add(ext(rect(4.2, 11, 2, 3), .4, 0), "G_Brass", T(-51 - i * 4.6, -50 - i * 21, t * 6.35) @ flip(t) @ RZ(-12 * t)) for i in range(3)]
    g_ = G.part("grip"); pan = fil([(-30, -38, 4), (-62, -38, 4), (-64, -62, 18), (-78, -103, 4), (-50, -106, 4), (-38, -70, 24)], 4, 4); panel(g_, pan, 10.2, "G_PaleWood", 2.8, [(-55.6 + u, -72 - u * .22, 24, 77) for u in (-9, -4.5, 0, 4.5, 9)], "G_PaleWoodInk")
    for t in (-1, 1): g_.screw(2.4, T(-46, -44.5, t * 12.4) @ flip(t), W); g_.screw(2.4, T(-64.5, -101, t * 12.2) @ flip(t), W)
    # action: no windows, square shoulders, ribs over the whole back
    k = G.part("action"); hollow = (lathe([(0, -4), (8.4, -4), (8.4, 300), (0, 300)], 24), AX(-40)); port = (hull([(-2, 18, 20, 1, 3, 3), (34, 18, 20, 1, 3, 3)], 3), T(0, 0, 10))
    k.add(hull([(-84, 22, 11, -12, 3, 1), (-79, 27, 14.4, -12, 3.4, 1), (112, 27, 14.4, -12, 3.4, 1), (126, 24, 12.4, -11.6, 3.2, 1), (130, 21, 11, -10, 3, 1)], 5), K, None, .7, 1, W, cuts=[hollow, port], cutmat=D, sharp=34, limit=44)
    for t in (-1, 1): k.add(hull([(52, 2, 6, -9, .8, .8), (110, 2, 6, -9, .8, .8)], 2), P, T(0, 0, t * 13.8), .5, 1, W); [k.screw(2.2, T(x, -1.5, t * 14.8) @ flip(t), W) for x in (58, 104)]
    grooves(k, [-76 + i * 6.0 for i in range(6)], -9.6, 8.0, 13.45, D, 0, 2.6); k.text("COURIER", 4.6, W, T(-6, 1.8, -13.55) @ RY(180), .22, sx=.95); k.add(lathe([(0, 0), (2.4, 0), (2, 1.4), (0, 1.6)], 12), "G_Steel", AX(-84.6, 2) @ RY(180))
    return G.build()


# ------------------------------------------------------------------------------------------------ the Doorman
SHORT = 74.0  # how much the short barrels lack; NRHandsBench.h Reach says the same in metres


def doorman_two():
    G = Gun("DoormanTwo"); B, Q, Dz = "G_Blued", "G_BluedWorn", 12.6; end = 292 - SHORT
    r = G.part("barrel", (36, -31, 0))
    for s in (-1, 1): tube(r, 39.4, end, 13.6, 12.4, 9.3, B, Q, 0, s * Dz, 60); r.add(torus(13.4, .7, -36, 5, 5), Q, AX(39.4, 0, s * Dz)); r.add(lathe(fil([(11.6, 0), (13.6, 0), (13.6, 7), (11.6, 7)], .7, 2), 36, True), P, AX(end - 9, 0, s * Dz), .4, 1, W)
    r.add(hull([(39.8, 20, 12, -13, 2, 2), (end - 4, 17, 10.6, -11.8, 2, 2)], 3), B, None, .4, 1, Q); r.add(hull([(39.6, 9, 15, 8, 1, 1), (end - 1, 7.6, 13.7, 7, 1, 1)], 2), B, None, .4, 1, Q)
    r.add(ext(fil([(40, -10), (62, -10), (60, -30, 4), (46, -33, 4), (40, -28)], 1.5, 2), 11, -5.5), "G_Steel", None, .8, 1)
    C = curve([(64, -15, 13, 21), (72, -17.5, 16.5, 25), (110, -18.5, 18, 27.4), (150, -18, 17.4, 26.6), (182, -16, 15, 24), (194, -13, 11, 20)], 4); r.add(loft([oval(x, y, h, w, 34, 2.5) for x, y, h, w in C]), "G_PaleWood", None, sharp=60)
    e = lambda t, q: math.copysign(abs(t) ** .8, t) * q  # noqa: E731
    for x, y, h, w in C[4:-4:2]: r.add(sweep([(x, y + e(math.sin(q), h + .25), e(math.cos(q), w + .25)) for q in [math.pi + math.pi * i / 22 for i in range(23)]], .8, 5), "G_PaleWoodInk")
    r.screw(3.4, T(130, -36.6, 0) @ RX(90), "G_Steel")
    s = G.part("sight", (0, 14, 0)); s.add(hull([(48, 15, 17.0, 13.4, 1.2, .5), (60, 15, 16.4, 13.4, 1.2, .5)], 2), P, None, .5, 1, W); s.add(ext(fil([(-6.5, 0), (6.5, 0), (6.5, 6.6, 1.4), (-6.5, 6.6, 1.4)], .5, 2), 2, -1), D, T(54, 15, 0) @ RY(90), .3, 1, W, cuts=[(box(4, 1.7, 8, 0, 0, 0), T(54, 16.6, 0) @ RX(-90))], cutmat="G_Void")
    for t in (-1, 1): s.add(lathe(fil([(0, 0), (2.7, 0), (2.7, 2.2), (0, 2.6)], .4, 1), 18), "G_Brass", T(54, 15.4, t * 7.4) @ flip(t))
    f = G.part("front", (0, 14, 0)); f.add(ext(fil([(276, 11), (290, 11), (289, 14.6), (278, 14.6)], .5, 1), 4.4, -2.2), P, None, .3, 1, W); f.add(ext(fil([(281, 13), (287, 13), (285.4, 17.5), (283.4, 18.3)], .3, 1), 1.9, -.95), "G_Brass")
    # two shells held together by a plate: both go in with one move
    m = G.part("magazine", (40, 0, 0))
    for z in (-Dz, Dz): m.add(lathe(fil([(0, 0), (11.2, 0), (11.2, 1.6), (10.1, 2.2), (10.1, 14), (9.6, 14.6), (0, 14.6)], .3, 1), 28), "G_Brass", AX(38.9, 0, z), sharp=40); m.add(lathe(fil([(9.5, 13), (9.5, 58), (8.2, 60.6), (5, 59.4), (0, 59)], .8, 2), 28), "G_Black", AX(38.9, 0, z), sharp=50); m.add(torus(9.55, .5, 28, 5), "G_BrassOld", AX(72, 0, z)); m.add(lathe([(0, 0), (3, 0), (3, .5), (0, .5)], 14), "G_Copper", AX(38.6, 0, z) @ RY(180))
    m.add(ext(fil([(-22, -4.6, 2), (22, -4.6, 2), (22, 4.6, 2), (-22, 4.6, 2)], 2, 3), 1.2, 0), "G_Steel", AX(41.8), .3, 1)
    # heavy hammers: round heads with a hole
    h = G.part("action", (-12, 4, 0))
    for z in (-Dz, Dz):
        h.add(ext(fil([(-19, -8), (-5, -8), (-2, 6, 3), (-8, 15, 3), (-17, 19, 3), (-20, 6, 4)], 1.5, 3), 8.6, -4.3), P, T(-4, 0, z), .8, 2, W); h.add(ext(circ(8.6, 30), 7.6, -3.8, [[(x * .46, y * .46) for x, y in circ(8.6, 20)]]), P, T(-28, 21, z), .9, 2, W); h.add(torus(8.7, .7, 34, 6), W, T(-28, 21, z)); h.add(lathe([(0, 0), (4.8, 0), (4.8, 2), (0, 2.4)], 16), W, T(-16, 0, z + math.copysign(4.2, z)) @ flip(z))
    # grip: slim and pale, a dull cap at the end
    g_ = G.part("grip"); S = curve([(-48, 0, 13, 19), (-60, -16, 13, 19.4), (-70, -34, 12.4, 18), (-79, -54, 12.4, 17.4), (-88, -76, 12.8, 18), (-95, -96, 13.8, 19.6), (-99.5, -109, 14.2, 20.6), (-101.6, -115, 12.8, 19), (-102.4, -117.6, 9, 14)], 4); e = lambda t, p: math.copysign(abs(t) ** .88, t) * p  # noqa: E731
    g_.add(loft([[(x + e(math.cos(TAU * i / 30), d), y + .42 * math.cos(TAU * i / 30) * d, e(math.sin(TAU * i / 30), w)) for i in range(30)] for x, y, w, d in S]), "G_PaleWood", None, sharp=60)
    for i in range(7): y = -40 - i * 8.6; x = -72.8 - i * 3.5; g_.add(torus(18.2, .75, 40, 5), "G_PaleWoodInk", T(x, y, 0) @ RZ(22.8) @ RX(90) @ SC(1.03, 12.6 / 18.2, 1))
    g_.add(lathe(fil([(0, 0), (7.4, 0), (7.4, 1.6), (0, 2.2)], .5, 1), 24), P, T(-102.4, -117.2, 0) @ RZ(22) @ RX(90)); g_.screw(2.8, T(-52, -22, 13.4), W)
    return G.build()


# ------------------------------------------------------------------------------------------------ the Canal
def canal_two():
    G = Gun("CanalTwo")
    r = G.part("barrel"); tube(r, 112, 500, 10.2, 7.6, 3.9, P, W, deep=20); r.add(lathe(fil([(7.6, 0), (11.4, 0), (11.4, 20), (10, 22), (7.6, 22)], 1, 2), 28, True), P, AX(462), .4, 1, W); silencer(r, 482, 176, 17.6, 5.2, "HUSH", 5.0)
    r.add(lathe([(0, 0), (5.8, 0), (5.8, 74), (4.6, 78), (0, 78)], 20), P, AX(330, -13.5), .3, 1, W); r.add(hull([(390, 15, 6, -21, 4, 5), (404, 15, 6, -21, 4, 5)], 4), P, None, .8, 1, W)
    # sight: a post as thin as a needle, a high small disc with a scale on its stem
    s = G.part("sight"); peep(s, -78, 36.6, 14, 11, 2.3, 5.6); s.add(hull([(-88, 20, 16, 10.6, 1, 1), (-68, 20, 16, 10.6, 1, 1)], 2), P, None, .5, 1, W); [s.add(box(.5, 2.6, .5, 0, 0, 0), "G_White", T(-79.3, 20 + i * 2.2, 0) @ RY(-90) @ RZ(90)) for i in range(5)]
    f = s; f.add(hull([(437, 15, 13, 5, 2, 2), (455, 15, 13, 5, 2, 2)], 3), P, None, .5, 1, W); f.add(lathe([(0, 0), (2.2, 0), (.85, 22), (0, 22)], 12), D, T(446, 12.6, 0) @ RX(-90)); f.add(ball(1.3, 14, 9), "G_Brass", T(446, 35.4, 0))
    for t in (-1, 1): f.add(ext(fil([(-6, 10), (6, 10), (4, 30, 3), (-4, 30, 3)], 1, 3), 1.8, -.9), P, T(446, 0, t * 7.4) @ RX(-t * 7), .4, 1, W)
    # action: a black bolt, a broad flat handle
    k = G.part("action"); k.add(lathe(fil([(0, 0), (8.4, 0), (8.4, 84), (6, 88), (0, 88)], .6, 1), 26), K, AX(-28), .3, 1, W); k.add(hull([(26, 7, 7, -7, 1.5, 1.5), (124, 6, 4.4, -7, 1.5, 1.5)], 2), P, T(0, -3, 17), .6, 1, W); [k.screw(1.9, T(x, -4, 20.4), W) for x in (60, 108)]
    k.add(sweep(cr([(44, 0, 14), (43, 0, 24), (40, 1, 36)], 5), 5.4, 12), D); k.add(hull([(26, 9, 8, -7, 3, 3), (54, 9, 8, -7, 3, 3)], 4), P, T(0, 0, 39), 1.2, 2, W); [k.add(box(1.4, 10, .6, 0, 0, 0), D, T(32 + i * 5.4, .5, 43.4) @ RZ(90)) for i in range(4)]
    # magazine: twelve, with a guiding lip and a loop
    m = G.part("magazine", (66, -48, 0)); q = curve([(66, -26), (66.3, -50), (67.2, -82), (68.4, -108)], 3); m.add(loft([[(x + u, y + u * .04, z) for u, z in fil([(-20, -9), (20, -9), (20, 9), (-20, 9)], 3, 3)] for x, y in q]), K, None, .5, 1, W, sharp=40)
    m.add(loft([[(x + u, y + u * .04, z) for u, z in fil([(-22, -10.6), (22, -10.6), (22, 10.6), (-22, 10.6)], 3, 3)] for x, y in ((68.3, -106), (68.6, -111))]), P, None, .8, 1, W); strap(m, 68, -109, 4, 30, 6.5); cartridge(m, AX(50, -22, 3), 4.6, 32, 9)
    for t in (-1, 1): [m.add(ext(rect(4.6, 12, 2.2, 3), .4, 0), "G_Brass", T(66.8 + i * .6, -66 - i * 18, t * 8.95) @ flip(t)) for i in range(3)]
    # stock: pale wood up to the wrist, behind it a frame of steel rod with leather round the upper one
    w = G.part("stock"); wood = stock([(x, t, b + (2.4 if x > -90 else 0), h * .93) for x, t, b, h in CANAL_WOOD if x > -170])
    ch = (hull([(-104, 30.4, 60, -17.6, 1, 6), (116, 30.4, 60, -17.6, 1, 6)], 4), None); ch2 = (hull([(100, 23, 60, -9, 1, 10), (420, 23, 60, -9, 1, 10)], 5), None); hole = (hull([(44, 20.6, -20, -90, 2, 2), (88, 20.6, -20, -90, 2, 2)], 2), None)
    w.add(wood, "G_PaleWood", None, cuts=[ch, ch2, hole], cutmat="G_PaleWood", sharp=40); w.add(hull([(-176, 31, -21, -84, 8, 10), (-160, 33, -19, -86, 8, 10)], 5), P, None, .8, 2, W, sharp=50)
    rod = cr([(-168, -34, 0), (-240, -36, 0), (-340, -40, 0), (-374, -42, 0), (-388, -50, 0), (-393, -70, 0), (-394, -110, 0), (-390, -128, 0), (-376, -132, 0), (-340, -122, 0), (-250, -94, 0), (-168, -72, 0)], 5); w.add(sweep(rod, 4.4, 14), P, None, sharp=60)
    w.add(sweep(cr([(-216, -35.4, 0), (-260, -36.9, 0), (-318, -39.2, 0)], 6), 8.2, 16), "G_LeatherEdge", None, sharp=60); [w.add(torus(8.3, .55, 24, 5), D, AX(-222 - i * 11.5, -35.6 - i * .42)) for i in range(9)]
    w.add(loft([oval(x, -89, h, z, 28, 2.6) for x, h, z in ((-391, 43, 11), (-394, 45, 12.6), (-407, 44.4, 12.4), (-411, 41, 10))]), "G_Rubber", None, .6, 1, sharp=60)
    w.add(loft([[(x, .5 + 13.4 * math.sin(t) * k_, 16.4 * math.cos(t) * k_) for t in [math.pi * i / 16 for i in range(17)]] + [(x, .5, 11.6 * math.cos(t) * k_) for t in (math.pi, 0)] for x, k_ in curve([(120, .90), (124, 1), (220, .98), (318, .90), (324, .82)], 2)]), "G_PaleWood", None, sharp=50)
    for t in (-1, 1): [w.add(sweep([(x, -12, t * (21.2 - max(0, x - 110) * .016)), (x + 9, -30, t * (19.2 - max(0, x - 110) * .016))], .9, 5), "G_PaleWoodInk") for x in range(140, 291, 14)]
    w.add(hull([(318, 36, 15.4, -30, 14, 14), (330, 35, 15.0, -29, 14, 14)], 6), P, None, .8, 1, W, sharp=50)
    return G.build()


TWO = {"sparrow": sparrow_two, "courier": courier_two, "doorman": doorman_two, "canal": canal_two}
