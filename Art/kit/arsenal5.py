"""The three guns of step 3: Night Owl, Magistrate, Typist. Drawn as those of arsenal2.py: millimetres, x to the muzzle, y up, z right, bore on y 0, trigger near x 0.
Five pieces each that can be changed later, a node of its own for each. Shapes and names are our own; nothing here copies a maker.
Night Owl: a target pistol with its silencer built in, a flat rib over it and no slide, only a bolt with two ears. Magistrate: a heavy revolver that breaks open at a hinge. Typist: a small machine pistol whose switches are the keys of a typewriter."""
import math
from mathutils import Vector as V
from kit import arsenal as a
from kit.arsenal import AX, FING, Clip, Gun, Holder, OUT_L, REST, cartridge, case, curl, free, guard_bow, hull, put_hand, trigger
from kit.arsenal2 import GONE, LOST, Z, flip, grooves, panel, pistol_hold, pistol_moves, shots, tube
from kit.arsenal3 import D, K, P, W
from kit.gadgets import RX, RY, RZ, SC, T, TAU, ball, box, circ, cr, ext, fil, lathe, loft, rect, sweep, torus
from nr_mesh import MATS

MATS.update({"G_Cream": (None, (.52, .46, .33), .38, 0, 0), "G_OliveHorn": (None, (.050, .046, .018), .32, 0, 0)})
PIECES = {"nightowl": ("barrel", "sight", "magazine", "grip", "action"), "magistrate": ("barrel", "sight", "magazine", "grip", "action"), "typist": ("barrel", "sight", "magazine", "grip", "action")}


# ------------------------------------------------------------------------------------------------ the Night Owl
def nightowl():
    """Silent pistol, 300 mm long: dull black, a long tin over the barrel, the eyes of an owl in the grip. Ten small rounds."""
    G = Gun("NightOwl"); b = G.part("body"); ax = V((-22, -90)).normalized(); G.fall = ax
    well = (ext([(-28, -16), (-59, -16), (-85, -130), (-54, -130)], 12.6, -6.3), None); hollow = (lathe([(0, -4), (8.2, -4), (8.2, 130), (0, 130)], 24), AX(-90)); port = (hull([(-2, 18, 20, 1, 2.5, 2.5), (22, 18, 20, 1, 2.5, 2.5)], 3), T(0, 0, 9))
    b.add(hull([(-80, 19, 8.6, -14, 8, 2), (-76, 22.6, 11.3, -14, 10, 2), (36, 22.6, 11.3, -14, 10, 2), (42, 25, 12.4, -14.6, 11, 4), (47, 25, 12.4, -14.6, 11, 4)], 6), K, None, .5, 1, W, cuts=[hollow, port], cutmat=D, sharp=34, limit=44)
    out = fil([(46, -12), (48, -18, 3), (40, -26, 6), (-17, -26, 5), (-24, -39, 8), (-32, -69, 24), (-46, -112, 3), (-86, -106, 5), (-70, -60, 24), (-67, -39, 8), (-74, -31, 5), (-86, -22, 5), (-83, -12)], 1.4, 4); b.add(ext(out, 18.8, -9.4), P, None, 1.6, 2, W, cuts=[well], cutmat=D, limit=44)
    guard_bow(b, [(39, -25), (41, -39), (34, -50), (17, -54.5), (2, -53), (-10, -46), (-19, -32)], P, W, 8.5, 2.8); trigger(G, 4, -26, 21, "G_Nickel")
    b.add(ext(fil([(-60, -17), (-40, -17.6), (-36, -15.4), (-40, -13), (-60, -13)], .8, 2), 3, 0), "G_Steel", T(0, 0, -12.6), .4, 1); b.add(lathe(fil([(0, 0), (3.3, 0), (3.3, 2.2), (0, 2.8)], .5, 1), 16), "G_Steel", T(-14, -32, -9.3) @ RY(180))
    for s in (-1, 1): b.screw(2.1, T(36, -19, s * 9.3) @ flip(s), W); b.screw(1.8, T(-64, -6, s * 11.2) @ flip(s), W)
    b.text("NIGHT OWL", 4.4, W, T(0, -1.0, -11.35) @ RY(180), .2, sx=.95); b.text("MERIDIAN ARMS   PORT SORROW", 1.8, W, T(-4, -7.6, -11.35) @ RY(180), .2)
    # the bolt: round, with an ear on each side to pull it
    k = G.part("action"); k.add(lathe(fil([(0, 0), (6.4, 0), (7.9, 2), (7.9, 84), (0, 84)], .8, 2), 30), "G_Steel", AX(-87), .2, 1, "G_Nickel")
    for s in (-1, 1): k.add(hull([(-7, 8, 5.2, -5.2, 2.6, 2.6), (0, 9, 6.2, -6.2, 3, 3), (5, 8, 5.4, -5.4, 2.6, 2.6)], 4), D, T(-85, 0, s * 11.8), .6, 2, W); [k.add(box(.9, 1.2, 9, 0, 0, -4.5), W, T(-88 + i * 2.6, 0, s * 16.0) @ RX(90)) for i in range(4)]
    k.add(lathe(fil([(0, 0), (4.6, 0), (3.6, 2), (0, 2.6)], .5, 1), 20), "G_Brass", AX(-86.8) @ RY(180))
    # barrel and silencer in one
    r = G.part("barrel"); tube(r, 46, 218, 15.2, 15.2, 4.6, K, W, deep=26); r.add(lathe(fil([(6, 0), (16.1, 0), (16.1, 13), (6, 13)], .9, 2), 40, True), P, AX(47.5), .4, 1, W)
    for i in range(30): r.add(box(9.5, 1.1, .8, 0, 0, 0), D, AX(54) @ RZ(i * 12) @ T(16, 0, 0) @ RY(90))
    for q in (66, 69, 72, 201, 204): r.add(torus(15.05, .55, 40, 5), D, AX(q))
    r.add(lathe(fil([(5, 0), (15.7, 0), (15.7, 6), (5, 6)], .7, 1), 40, True), P, AX(211), .3, 1, W)
    for i in range(3): r.add(torus(15.3, .35, 40, 4), "G_Brass", AX(76.5 + i * 3.2))
    # a flat rib from the back to the muzzle, its rear half on the body, its front half on the barrel: so either can be changed
    b.add(ext(fil([(-74, 10.4), (-40, 10.4), (40, 11.6), (45.8, 14.4), (45.8, 18.4), (-76, 18.4)], .7, 1), 8, -4), P, None, .4, 1, W); r.add(ext(fil([(46.4, 15.4), (206, 15.0), (207, 18.4), (46.4, 18.4)], .7, 1), 8, -4), P, None, .4, 1, W)
    for i in range(44): (b if i < 18 else r).add(box(1.1, 6.4, .35, 0, 0, 0), D, T(-54 + i * 5.6, 18.35, 0) @ RX(-90))
    s = G.part("sight", (0, 15, 0)); f = G.part("front", (0, 15, 0)); f.add(ext(fil([(190, 18), (204, 18), (203.4, 23.4), (200.6, 23.4)], .4, 1), 2.6, -1.3), D, None, .2, 1, W); f.add(ball(1.1, 12, 8), "G_White", T(200.4, 22.4, 0))
    notch = (box(12, 2.9, 7, 0, 0, 0), T(-66, 20.6, 0) @ RX(-90)); s.add(hull([(-72, 15, 23.4, 17, .9, .5), (-61, 15, 22.6, 17, .9, .5)], 3), D, None, .5, 1, W, cuts=[notch], cutmat="G_Void"); [s.add(ball(.95, 10, 6), "G_White", T(-71.7, 21.2, t * 4.2)) for t in (-1, 1)]; [s.screw(1.9, T(-66, 20.2, t * 7.4) @ flip(t), "G_Brass") for t in (-1, 1)]
    m = G.part("magazine", (-64, -111, 0)); q = [(V((-43.5, -18)) + ax * d) for d in (0, 48, 94)]; m.add(loft([[(p.x + u, p.y - u * .16, z) for u, z in fil([(-14, -5.4), (14, -5.4), (14, 5.4), (-14, 5.4)], 2, 3)] for p in q]), D, None, .5, 1, "G_Steel")
    m.add(ext(fil([(-45, -112.4), (-86, -106.4), (-88, -112, 2), (-44, -118.6, 2), (-38, -117, 2), (-40, -113, 1.6)], 1.2, 3), 17.6, -8.8), P, None, .9, 2, W); cartridge(m, AX(-56, -15), 3.9, 17, 7)
    g_ = G.part("grip"); pan = fil([(-28, -33, 4), (-62, -33, 4), (-65, -60, 18), (-81, -102.4, 4), (-50, -107, 4), (-36.5, -68, 24)], 4, 4); panel(g_, pan, 9.3, "G_BlackHorn", 5.4, [(-58.5 - i * 1.7, -78 - i * 4.4, 13.5, 12) for i in range(6)], D)
    for t in (-1, 1):                                                       # the owl: two eyes of brass and a beak between them
        for x in (-42.0, -54.6): g_.add(lathe(fil([(0, 0), (5.2, 0), (5.2, 1.0), (4.2, 1.5), (0, 1.5)], .3, 1), 26), "G_Brass", T(x, -54, t * 13.5) @ flip(t)); g_.add(lathe([(0, 0), (2.6, 0), (2.2, .6), (0, .8)], 18), "G_Void", T(x, -54, t * 14.9) @ flip(t))
        g_.add(ext([(-50.4, -57.2), (-46.2, -57.2), (-48.8, -64)], 1.5, 0), "G_Brass", T(0, 0, t * 14.1) @ SC(1, 1, t), .2, 1); g_.screw(2.2, T(-45.5, -40, t * 13.2) @ flip(t), W)
    cartridge(G.part("shell"), AX(0), 3.9, 17, 0)
    G.sock = dict(muzzle=(218, 0, 0), eject=(10, 8, 11), sight=(201, 23.4, 0), rear=(-66, 23.4, 0), eye=-355); G.back, G.mag = 22, (-64, -116); G.hold, G.moves = pistol_hold((-67, -34, 0), (8, -38, 0), (-14, -28, -15)), pistol_moves(1.6, (.010, 2.6, 5), .42)
    return G.build()


# ------------------------------------------------------------------------------------------------ the Magistrate
AXIS = -15.0                                                                # the middle of the cylinder


def magistrate():
    """Heavy revolver, 290 mm long: blued steel, red wood, brass seals. It opens at a hinge before the cylinder, a star lifts all six at once."""
    G = Gun("Magistrate"); b = G.part("body"); B, E = "G_Blued", "G_BluedWorn"
    out = fil([(69, -33, 7), (69, -47, 8), (40, -50, 4), (-6, -51, 6), (-17, -62, 9), (-29, -92, 26), (-41, -126, 4), (-82, -119, 8), (-73, -80, 26), (-55, -44, 14), (-47, -20, 10), (-34, 6, 9), (-22, 12, 4), (-3, 12, 2), (-3, -40.5, 3), (54, -40.5, 3), (57, -33, 5)], 2, 4); b.add(ext(out, 18, -9), B, None, 2.0, 3, E, limit=44)
    b.add(lathe(fil([(0, 0), (20, 0), (23.6, 2.5), (23.6, 7), (0, 7)], .9, 2), 44), B, AX(-9.5, AXIS), .4, 1, E); [b.add(lathe(fil([(0, -12.2), (7.5, -12.2), (7.5, 12.2), (0, 12.2)], 1.2, 2), 28), B, T(61, -39.5, 0), .2, 1, E), b.screw(3.6, T(61, -39.5, 12.2), E), b.screw(3.6, T(61, -39.5, -12.2) @ RY(180), E)]
    guard_bow(b, [(46, -49), (49, -64), (42, -77), (24, -82), (6, -80), (-7, -71), (-15, -58)], B, E, 10.5, 3.2); trigger(G, 15, -49, 25)
    for s in (-1, 1): b.screw(2.6, T(34, -45.5, s * 9) @ flip(s), E); b.screw(2.6, T(-22, -40, s * 9) @ flip(s), E); b.screw(2.2, T(-26, 1, s * 9) @ flip(s), E)
    b.text("MAGISTRATE", 3.3, "G_Brass", T(14, -47.0, -9.05) @ RY(180), .2, sx=.95); b.add(torus(5.0, 1.3, 20, 6), "G_Steel", T(-62, -127, 0) @ RY(90))
    # barrel with the strap over the cylinder; it turns about the hinge
    h = (61, -39.5, 0); r = G.part("barrel", h); tube(r, 50, 206, 11.2, 9.8, 5.9, B, E, deep=34)
    r.add(ext(fil([(50, 0), (202, 0), (199, -17, 6), (92, -22, 8), (74, -34, 8), (66, -43, 5), (55, -43, 5), (50, -36, 3)], 1, 3), 13, -6.5), B, None, 1.6, 2, E, limit=44); r.add(hull([(48.6, 24, 12.5, -36, 8, 4), (58, 23, 12.5, -34, 8, 4), (66, 17, 12, -28, 8, 5)], 5), B, None, .5, 1, E)
    vents = [(hull([(78 + i * 23, 30, 13.9, 10.4, 1.6, 1.6), (93 + i * 23, 30, 13.9, 10.4, 1.6, 1.6)], 3), None) for i in range(5)]; r.add(ext(fil([(-13, 9.6), (50, 9.6), (60, 8), (204, 8), (205, 17, 2), (-6, 17, 2), (-14, 14, 3)], .8, 2), 9, -4.5), B, None, .7, 1, E, cuts=vents, cutmat="G_Void", limit=44)
    for i in range(40): r.add(box(1.1, 7.2, .35, 0, 0, 0), D, T(14 + i * 4.3, 16.95, 0) @ RX(-90))
    r.text("MERIDIAN ARMS   .45", 3.4, E, T(132, -5.6, -10.3) @ RY(180), .25, sx=.95); [r.add(torus(3.9, .5, 24, 5), "G_Brass", T(76, -19, t * 6.6)) for t in (-1, 1)]; [r.add(lathe([(0, 0), (2.9, 0), (2.5, .6), (0, .8)], 20), "G_Brass", T(76, -19, t * 6.5) @ flip(t)) for t in (-1, 1)]
    # the catch behind the strap, with an ear for the thumb on each side
    c = G.part("lever", (-18, 8, 0)); c.add(ext(fil([(-24, 4), (-13, 4), (-9, 13), (-6, 19.6, 1.5), (-13, 20.4, 2), (-19, 15, 2)], 1, 2), 6.4, -3.2), "G_Steel", None, .6, 2)
    for s in (-1, 1): c.add(hull([(-22, 6, 11, 5, 1.6, 1.6), (-15, 7, 12, 4.6, 1.6, 1.6)], 3), "G_Steel", T(0, 0, s * 12), .5, 1); [c.add(box(.8, 7, .5, 0, 0, 0), D, T(-21 + i * 1.8, 11.4, s * 12) @ RX(-90)) for i in range(4)]
    # the cylinder is the magazine: six chambers, six hollows between them
    cy = (24, AXIS, 0); m = G.part("magazine", cy, "barrel"); way = AX(2, AXIS); holes = [(lathe([(0, -3), (6.5, -3), (6.5, 60), (0, 60)], 22), way @ RZ(30 + 60 * i) @ T(14.2, 0, 0)) for i in range(6)]; cuts = [(lathe([(0, 15), (4, 15), (6.6, 19), (6.6, 60), (0, 60)], 22), way @ RZ(60 * i) @ T(26.6, 0, 0)) for i in range(6)]
    m.add(lathe(fil([(0, 0), (22.4, 0), (22.4, 43.6), (20.6, 45.4), (0, 45.4)], .7, 2), 60), B, way, .4, 1, E, cuts=holes + cuts, cutmat="G_SteelDark", sharp=34, limit=44); [m.add(box(3.4, 2.2, 1.1, 0, 0, 0), "G_Void", way @ RZ(8 + 60 * i) @ T(21.6, 0, 7) @ RY(90)) for i in range(6)]
    q = G.part("rounds", cy, "magazine"); t_ = G.part("tips", cy, "rounds")   # cases and bullets apart: what flies out after the shot has no bullet any more
    for i in range(6): M = AX(1.0, AXIS) @ RZ(30 + 60 * i) @ T(14.2, 0, 0); case(q, M, 5.9, 30); t_.add(lathe([(0, 28), (5.3, 28), (5.25, 31.8), (4.1, 34), (2.1, 35.6), (0, 36)], 16), "G_Copper", M, sharp=70)
    e = G.part("ejector", (2, AXIS, 0), "barrel"); e.add(lathe(fil([(0, -.6), (7.4, -.6), (7.4, 1.6), (3, 1.6), (3, 24), (0, 24)], .4, 1), 24), "G_Steel", AX(1.0, AXIS)); [e.add(box(5, 3, 2.2, 10, 0, -.6), "G_Steel", AX(1.0, AXIS) @ RZ(60 * i)) for i in range(6)]
    # hammer
    k = G.part("action", (-24, -14, 0)); k.add(ext(fil([(-20, -22), (-15, -8, 2), (-13, 4, 2), (-8.5, 7, 1.5), (-10, 13, 2), (-22, 12, 3), (-32, 17, 3), (-45, 21, 3), (-48, 16, 2.4), (-37, 9, 4), (-31, 1, 5), (-29, -22)], 1.6, 3), 8, -4), "G_Steel", None, .8, 2); k.add(ext(fil([(-46.6, 15.2), (-33, 10.4), (-31, 14), (-45.4, 20.6)], 1, 2), 13, -6.5), "G_Steel", None, 1, 2); [k.add(box(1, 11, .6, 0, 0, 0), D, T(-44 + i * 2.6, 20.1 - i * 1.25, 0) @ RZ(-26) @ RX(-90)) for i in range(4)]
    s = G.part("sight", (0, 17, 0), "barrel"); f = G.part("front", (0, 17, 0), "barrel"); f.add(ext(fil([(180, 16.6), (203, 16.6), (200, 26), (196.5, 26)], .7, 1), 3.4, -1.7), B, None, .4, 1, E); f.add(ext(fil([(194.0, 21.6), (196.6, 21.6), (197.4, 25.4), (195.8, 25.4)], .2, 1), 3.5, -1.75), "G_Copper")
    notch = (box(12, 3.3, 8, 0, 0, 0), T(-4, 22.8, 0) @ RX(-90)); s.add(hull([(-11, 17, 26, 16, 1.2, .5), (3, 17, 21, 16, 1.2, .5)], 3), B, None, .6, 1, E, cuts=[notch], cutmat="G_Void"); [s.screw(2.1, T(-5, 19.6, t * 8.4) @ flip(t), "G_Brass") for t in (-1, 1)]
    g_ = G.part("grip"); pan = fil([(-20, -58, 6), (-53, -38, 7), (-60, -58, 20), (-71, -84, 20), (-81, -117, 7), (-43, -125, 6), (-31, -92, 26)], 4, 4); panel(g_, pan, 8.8, "G_RedWood", 8.0, [(-46.5 - i * 1.75, -78 - i * 4.8, 15, 12) for i in range(8)], "G_RedWoodInk")
    for t in (-1, 1): g_.add(lathe(fil([(0, 0), (6.4, 0), (6.4, 1.1), (5.4, 1.6), (0, 1.6)], .3, 1), 30), "G_Brass", T(-44.5, -62, t * 15.9) @ flip(t)); g_.text("M", 6.0, "G_BoneInk", T(-44.5, -62, t * 17.5) @ flip(t), .25); g_.screw(2.6, T(-63, -115, t * 15.2) @ flip(t), "G_Brass")
    cartridge(G.part("shell"), AX(0), 5.9, 30, 0)
    o = G.part("loader"); [cartridge(o, AX(0) @ RZ(30 + 60 * i) @ T(14.2, 0, 0), 5.9, 30, 6) for i in range(6)]; o.add(lathe(fil([(0, -8), (20, -8), (20.4, 1.2), (0, 1.2)], 1.5, 2), 32), "G_LeatherEdge", AX(0), .4, 1); o.add(lathe(fil([(0, -19), (7, -19), (7, -14), (4.6, -11), (4.6, -7), (0, -7)], 1.1, 2), 26), "G_Brass", AX(0))
    G.sock = dict(muzzle=(206, 0, 0), eject=(0, -14, -14), sight=(197, 26, 0), rear=(-6, 26, 0), eye=-372); G.hold, G.moves = pistol_hold((-57, -39, 0), (20, -63, 0), (-20, -34, -14)), magistrate_moves
    return G.build()


# ------------------------------------------------------------------------------------------------ the Typist
def typist():
    """Small machine pistol, 290 mm long: a pressed box, a straight magazine before the trigger, three round keys on its side: one, many, safe."""
    G = Gun("Typist"); b = G.part("body"); port = (hull([(40, 30, 17, 3, 2.5, 2.5), (76, 30, 17, 3, 2.5, 2.5)], 3), T(0, 0, 18)); slot = (hull([(-44, 30, 8.6, 3.4, 2, 2), (36, 30, 8.6, 3.4, 2, 2)], 3), T(0, 0, 24))
    b.add(hull([(-98, 25, 17, -18, 5, 4), (-94, 30, 21, -24, 6, 4), (96, 30, 21, -24, 6, 4), (100, 27, 18, -21, 6, 4)], 5), P, None, .6, 1, W, cuts=[port, slot], cutmat="G_Void", sharp=34, limit=44)
    for s in (-1, 1):
        for y in (-7, -13): b.add(sweep([(-86, y, s * 15), (88, y, s * 15)], 1.0, 6), P); b.rivet(1.9, T(-90, y + 3, s * 15) @ flip(s), W)
        for x in (-78, 92): b.screw(2.3, T(x, 14, s * 15) @ flip(s), W)
    b.add(lathe(fil([(0, 0), (11, 0), (12.5, 2), (12.5, 6), (0, 6)], .9, 2), 34), D, AX(-104), .3, 1, W)
    b.add(ext(fil([(92, -22), (92, -44, 3), (48, -46, 3), (44, -36, 5), (-18, -36, 5), (-26, -56, 9), (-44, -112, 3), (-80, -105, 5), (-66, -62, 22), (-64, -40, 9), (-82, -32, 6), (-88, -22)], 1.4, 4), 22, -11), P, None, 1.6, 2, W, cuts=[(ext([(56, -10), (84, -10), (84, -60), (56, -60)], 15, -7.5), None)], cutmat=D, limit=44)
    guard_bow(b, [(48, -36), (49, -50), (42, -62), (24, -67), (7, -65), (-8, -56), (-18, -42)], P, W, 9.5, 3); trigger(G, 8, -35, 23)
    for i, (x, t) in enumerate(((-34, "S"), (-17, "1"), (0, "30"))):        # the keys of the switch
        M = T(x, -22.5 + i * .0, -15.6) @ RY(180); b.add(lathe(fil([(0, 0), (4.0, 0), (4.0, 4.4), (0, 4.4)], .3, 1), 20), D, M); b.add(lathe(fil([(5.6, 4), (7.2, 4), (7.2, 6.4), (5.6, 6.4)], .5, 2), 34, True), "G_Nickel", M, .2, 1); b.add(lathe([(0, 4), (5.8, 4), (5.8, 5.6), (0, 5.6)], 30), "G_Cream" if i == 2 else "G_BlackHorn", M); b.text(t, 5.0 if len(t) < 2 else 4.2, "G_BoneInk" if i == 2 else "G_White", T(x, -22.5, -21.25) @ RY(180), .2)
    b.text("TYPIST", 5.4, W, T(46, -2.6, -15.1) @ RY(180), .22, sx=.95); b.text("MERIDIAN ARMS", 2.3, W, T(46, -19.4, -15.1) @ RY(180), .2)
    b.add(loft([[(x, y, z) for y, z in fil([(-15 + e, -12 + e), (-15 + e, 12 - e), (-36 - q - e * .4, 11 - e), (-36 - q - e * .4, -11 + e)], 4, 4)] for x, e, q in ((98, 3, 0), (100, .8, 0), (104, 0, .6), (118, 0, 2.2), (132, 0, 2.6), (146, 0, 2.0), (158, 0, .2), (165, .6, -2.2), (170, 2.2, -4.6), (172, 4.2, -6.6))]), "G_RedWood", None, sharp=70)   # wood under the barrel for the left hand
    for i in range(6):
        for s in (-1, 1): b.add(sweep([(108 + i * 9, -20, s * 12), (111 + i * 9, -31, s * 12)], .7, 5), "G_RedWoodInk")
    # barrel in a jacket with holes
    r = G.part("barrel"); tube(r, 60, 196, 7.0, 6.6, 4.6, D, W, deep=34); holes = [(lathe([(0, 0), (3.6, 0), (3.6, 40), (0, 40)], 18), T(114 + i * 13 + (6.5 if j % 2 else 0), 0, 0) @ RX(-90 + 45 * (j - 2)) ) for i in range(5) for j in range(5)]
    r.add(lathe(fil([(7.4, 0), (14, 0), (14, 80), (12.5, 84), (7.4, 84)], 1, 2), 44, True), P, AX(99), .4, 1, W, cuts=holes, cutmat=D, limit=44); r.add(torus(13.2, .6, 40, 5), W, AX(181))
    # bolt with a round key for a handle
    k = G.part("action"); k.add(hull([(-40, 22, 12, -8, 4, 3), (78, 22, 12, -8, 4, 3)], 4), "G_Steel", None, .5, 1, "G_Nickel"); k.add(lathe([(0, 10), (2.9, 10), (2.9, 27), (0, 27)], 16), "G_Steel", T(30, 6, 0)); M = T(30, 6, 26); k.add(lathe(fil([(7.0, 0), (8.8, 0), (8.8, 3), (7.0, 3)], .6, 2), 36, True), "G_Nickel", M, .2, 1); k.add(lathe(fil([(0, -.4), (7.2, -.4), (7.2, 2.1), (0, 2.1)], .2, 1), 32), "G_BlackHorn", M); k.text("T", 7.0, "G_White", T(30, 6, 28.15), .2)
    # sights: a post between two ears in front, a hole in a leaf behind
    s = G.part("sight", (0, 21, 0)); s.add(hull([(80, 16, 24, 20, 2, 1), (98, 16, 24, 20, 2, 1)], 3), D, None, .4, 1, W); s.add(ext(fil([(87, 23), (92.4, 23), (91, 34), (88.6, 34)], .4, 1), 2.2, -1.1), D, None, .2, 1, W)
    for t in (-1, 1): s.add(ext(fil([(81, 22), (97, 22), (94, 37, 3), (84, 37, 3)], .8, 2), 2, -1), P, T(0, 0, t * 7.4), .4, 1, W)
    s.add(hull([(-82, 20, 24.6, 20, 2, 1), (-60, 20, 24.6, 20, 2, 1)], 3), D, None, .4, 1, W); s.add(lathe(fil([(2.1, 0), (6.0, 0), (6.0, 2.4), (2.1, 2.4)], .5, 1), 36, True), D, AX(-71, 34), sharp=40); s.add(box(2.4, 5, 5, 0, 0, 0), D, T(-69.8, 24, 0) @ RX(-90), .3)
    for t in (-1, 1): s.screw(2.3, T(-70, 22.3, t * 9.9) @ flip(t), "G_Brass"); s.add(ext(fil([(-80, 22), (-62, 22), (-64, 32, 3), (-76, 32, 3)], .8, 2), 2, -1), P, T(0, 0, t * 9), .4, 1, W)
    m = G.part("magazine", (70, -46, 0)); m.add(loft([[(x + dx, y, z) for x, z in fil([(57, -6.8), (83, -6.8), (83, 6.8), (57, 6.8)], 2, 3)] for y, dx in ((-12, 0), (-60, 0), (-110, 1), (-150, 3.5), (-178, 6.5))]), D, None, .5, 1, "G_Steel"); m.add(loft([[(x + dx, y, z) for x, z in fil([(54.5, -8.8), (85.5, -8.8), (85.5, 8.8), (54.5, 8.8)], 2.6, 3)] for y, dx in ((-176, 6.4), (-184, 7.2))]), P, None, .9, 2, W)
    for t in (-1, 1): [m.add(sweep([(x, -52, t * 6.9), (x, -110, t * 6.9), (x + 3, -166, t * 6.9)], .9, 5), "G_Steel") for x in (64, 76)]; [m.add(lathe([(0, 0), (1.5, 0), (1.5, .3), (0, .3)], 12), "G_Void", T(70 + i * i * .22, -70 - i * 20, t * 6.9) @ flip(t)) for i in range(5)]
    cartridge(m, AX(58, -9), 4.9, 19, 7)
    g_ = G.part("grip"); pan = fil([(-24, -44, 4), (-60, -44, 5), (-63, -62, 16), (-76, -101.5, 4), (-48, -107, 4), (-34, -72, 24)], 4, 4); panel(g_, pan, 10.9, "G_RedWood", 4.8, [(-45.5 - i * 1.7, -60 - i * 5.0, 14, 12) for i in range(8)], "G_RedWoodInk")
    for t in (-1, 1): g_.screw(2.4, T(-43, -50, t * 15.0) @ flip(t), "G_Brass"); g_.screw(2.4, T(-61.5, -99, t * 14.2) @ flip(t), "G_Brass")
    cartridge(G.part("shell"), AX(0), 4.9, 19, 0)
    G.sock = dict(muzzle=(196, 0, 0), eject=(58, 10, 15), sight=(90, 34, 0), rear=(-70, 34, 0), eye=-300); G.hold, G.moves = typist_hold, typist_moves
    return G.build()


# ------------------------------------------------------------------------------------------------ hands
def typist_hold(right, left): return {"r": right((.97, -.24, 0), (.24, .97, 0), (58, 34, -13), (-64, -47, 0), (12, -50, 0), (-26, -44, -16), way=(.90, -.22, .36), th=(44, 2, 0, 12, 12)), "l": left((.35, .30, .88), (.10, -.95, .35), (60, 4, -16), (136, -38, 4), (176, -10, -14), th=(2, 10, 2, 8, 6), free_=(2, 2))}


a.HIP.update(nightowl=((372, -98, 98), (-2.0, 3.0, 2)), magistrate=((378, -96, 100), (-2.0, 3.0, 2)), typist=((345, -128, 104), (-2.5, 1.5, 3)))


def magistrate_moves(name, G, H, l):
    """The thumb opens the catch, the left hand pulls the barrel down, six brass cases fly over the shoulder, six new ones go in together from a round holder, and the barrel snaps up."""
    r, pull, trig = shots(H); C = {}; turn = lambda d: (0, 0, 0, 0, 0, d); ham = lambda *k: [(t, (0, 0, 0, 0, q, 0)) for t, q in k]
    C["fire"] = Clip(.42, [(0, Z), (.035, (-34, 26, 2, 1.0, 14, -3)), (.10, (-28, 32, 2, .8, 16, -2.4)), (.25, (-7, 7, 0, .2, 3.0, 0)), (.42, Z)], {**trig, "action": ham((0, 38), (.012, 0), (.20, 0), (.42, 0)), "magazine": [(0, turn(-60)), (.02, turn(-60)), (.12, Z), (.42, Z)]}, pull, [(0, l)], events={"shot": 0})
    C["dry"] = Clip(.26, [(0, Z), (.05, (0, -2, 0, 0, -1.2, 0)), (.26, Z)], {**trig, "action": ham((0, 0), (.06, 34), (.08, 0), (.26, 0))}, pull, [(0, l)], events={"click": .08})
    lo = Holder([G.obj["loader"]]); LH = free((-20, 0, 2), (.10, .68, .72), (-.95, .10, .08), (86, 0, -26)); LH = lo.seat(LH, REST, 1); lq = lo.close(LH, curl(.2), 1, start={k: (20, 22, 12) for k in FING}); lq = {**lq, "thumb": (30, 6, 4, 16, 12)}  # from below on the left with the palm behind the brass knob: from above his sleeve hid everything
    bh = Holder([G.obj["barrel"]]); BH = free((128, -14, -12), (.52, .30, .80), (-.55, -.72, -.42), (82, 0, -18)); BH = bh.seat(BH, REST, 1); bq = bh.close(BH, curl(.2), 1, start={k: (20, 20, 12) for k in FING}); bl = ("barrel", BH, bq)
    low = ("view", free((150, -430, -190), (.8, .3, .3), (-.3, .4, -.8)), lq); held = ("loader", LH, lq); let = ("loader", LH, {**lq, "index": (8, 10, 6, 6), "thumb": (30, 14, 0, 4, 2)}); T0 = 2.5; open_ = (0, 0, 0, 0, -62, 0)
    tl, up, dn = (-40, 26, -46, 8, 16, 18), (-46, 44, -50, 8, 30, 16), (4, -4, -46, 6, 4, 20)
    C["reload"] = C["reload_empty"] = Clip(T0, [(0, Z), (.20, tl), (.40, (-40, 18, -46, 8, 20, 18)), (.54, up), (.68, up), (.96, dn), (1.56, dn), (1.64, (8, -1, -46, 6, 5, 20)), (1.94, (-34, 26, -40, 8, 12, 14)), (2.06, (-26, 36, -28, 6, 8, 8)), (2.20, (-6, 0, -6, 1, -2, 2)), (T0, Z)],
        {"lever": [(0, Z), (.12, Z), (.20, (0, 0, 0, 0, 20, 0)), (.40, (0, 0, 0, 0, 20, 0)), (.52, Z), (T0, Z)], "barrel": [(0, Z), (.19, Z), (.42, open_), (1.80, open_), (2.02, Z), (T0, Z)], "ejector": [(0, Z), (.34, Z), (.44, (-17, 0, 0, 0, 0, 0)), (.60, (-17, 0, 0, 0, 0, 0)), (.68, Z), (T0, Z)],
         "rounds": [(0, Z), (.35, Z), (.45, (-24, 0, 0, 0, 0, 0)), (.60, (-150, 20, 10, 0, 0, 40)), (.78, (-360, -330, 50, 0, 0, 120)), (.80, GONE), (1.58, GONE), (1.60, Z), (T0, Z)], "magazine": [(0, Z), (T0, Z)]},
        [(0, r)], [(0, OUT_L), (.16, bl), (.46, bl), (.80, low), (.94, low), (1.30, held), (1.62, held), (1.72, let), (1.84, bl), (2.04, bl), (2.26, OUT_L), (T0, OUT_L)],
        {"loader": [(0, "view", LOST), (.79, "view", LOST), (.80, "view", low[1] @ LH.inverted()), (.94, "view", low[1] @ LH.inverted()), (1.30, "barrel", T(-50, AXIS + 5, 0) @ RZ(4)), (1.42, "barrel", T(-34, AXIS, 0)), (1.58, "barrel", T(1.0, AXIS, 0)), (1.62, "barrel", T(1.0, AXIS, 0) @ RX(20)), (1.74, "barrel", T(-60, AXIS + 10, -14)), (1.90, "view", T(300, -420, -200)), (1.96, "view", LOST), (T0, "view", LOST)]}, events={"open": .30, "eject": .46, "insert": 1.58, "close": 2.01, "ready": 2.3})
    return C


def typist_moves(name, G, H, l):
    r, pull, trig = shots(H); C = {}; back = (-62, 0, 0, 0, 0, 0)
    C["fire"] = Clip(.13, [(0, Z), (.020, (-12, 4.2, 1.2, .6, 2.0, -1.6)), (.050, (-6, 3.4, .6, .3, 1.4, -.8)), (.13, Z)], {"trigger": [(0, (0, 0, 0, 0, -16, 0)), (.08, (0, 0, 0, 0, -16, 0)), (.13, Z)], "action": [(0, Z), (.022, back), (.034, back), (.070, Z), (.13, Z)]}, pull[:1] + [(.03, pull[1][1]), (.08, pull[1][1]), (.13, r)], [(0, l)], events={"shot": 0, "eject": .02})
    C["dry"] = Clip(.26, [(0, Z), (.05, (0, -2, 0, 0, -1, 0)), (.26, Z)], trig, pull, [(0, l)], events={"click": .05})
    mh = Holder([G.obj["magazine"]]); MH = free((72, -138, -8), (.55, .48, .70), (.35, -.50, -.79), (80, 4, -16)); MH = mh.seat(MH, REST, 1); mq = mh.close(MH, curl(.15), 1, start={k: (14, 14, 8) for k in FING}); mq["thumb"] = (4, 16, 2, 8, 6); mq, _ = mh.reach(MH, mq, "thumb", (62, -112, -9), 1, home=mq["thumb"]); mg = ("magazine", MH, mq)
    BH = free((30, 6, 40), (.55, .45, -.70), (.50, .35, .79), (116, 14, -18)); bk = ("action", BH, curl(.48, th=(36, -4, 4, 24, 18))); tl = (-30, 30, -34, 8, 16, 22); gone = (0, -420, -140, 24, 0, 12)
    def one(empty):
        L = 1.9 if not empty else 2.45; keys = [(0, Z), (.18, tl), (.34, (-30, 23, -34, 8, 12, 22)), (.64, tl), (.98, (-28, 36, -34, 9, 19, 24)), (1.10, (-28, 46, -34, 9, 23, 25)), (1.22, tl)] + ([(1.46, (-16, 6, -12, 5, 3, -12)), (1.72, (-32, 3, -12, 6, 1, -18)), (1.94, (-8, 2, -8, 2, 0, -8)), (2.2, (0, 1, 0, 0, .4, 0)), (L, Z)] if empty else [(1.54, (0, 4, -4, 2, 2, 2)), (1.72, (0, -2, 0, 0, -.5, 0)), (L, Z)])
        P_ = {"magazine": [(0, Z), (.25, Z), (.38, (0, -80, -4, 0, -3, 0)), (.58, gone), (.68, gone), (.94, (0, -84, -4, 0, -3, 0)), (1.02, (0, -38, 0, 0, -1, 0)), (1.10, Z), (L, Z)]}
        if empty: P_["action"] = [(0, Z), (1.56, Z), (1.71, back), (1.75, back), (1.80, Z), (L, Z)]
        return Clip(L, keys, P_, [(0, r)] + ([(1.26, r), (1.50, bk), (1.75, bk), (2.02, r), (L, r)] if empty else []), [(0, l), (.22, mg), (1.18, mg), (1.54, l), (L, l)], events={"out": .30, "in": 1.08, **({"bolt": 1.71} if empty else {}), "ready": L - .16})
    C["reload"], C["reload_empty"] = one(False), one(True); return C


GUNS = (("nightowl", nightowl), ("magistrate", magistrate), ("typist", typist))
