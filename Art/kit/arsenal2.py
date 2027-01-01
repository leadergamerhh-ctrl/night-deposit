"""The first four guns of step 2: Sparrow, Courier, Doorman, Canal. Drawn as the four of arsenal.py: millimetres, x to the muzzle, y up, z right, bore on y 0, trigger near x 0.
Each has five pieces that can be changed later, a node of its own for each: barrel, sight, magazine (or shells), grip (or stock), action. `hold` settles both hands, `moves` are the clips that differ from gun to gun.
Shapes and names are our own; nothing here copies a maker."""
import math
from mathutils import Matrix, Vector as V
from kit import arsenal as a
from kit.arsenal import AX, FING, Clip, Gun, Holder, OUT_L, REST, cartridge, curl, curve, free, guard_bow, hull, oval, put_hand, shell12, stock, trigger
from kit.gadgets import GUN, RX, RY, RZ, SC, T, TAU, ball, box, circ, cr, ext, fil, flute, lathe, loft, rect, sweep, torus
from nr_mesh import MATS

MATS.update({"G_Bone": (None, (.50, .43, .30), .34, 0, 0), "G_BoneInk": (None, (.055, .035, .020), .6, 0, 0), "G_BrownHorn": (None, (.105, .038, .014), .30, 0, 0), "G_ShellGreen": (None, (.014, .075, .030), .42, 0, 0), "G_BlackHorn": (None, (.016, .014, .013), .28, 0, 0), "G_RedWood": (None, (.062, .013, .006), .40, 0, 0), "G_RedWoodInk": (None, (.014, .004, .002), .6, 0, 0), "G_Satin": (None, (.25, .245, .235), .40, .80, 0), "G_SatinShade": (None, (.035, .034, .032), .5, .5, 0)})
PIECES = {"sparrow": ("barrel", "sight", "magazine", "grip", "action"), "courier": ("barrel", "sight", "magazine", "grip", "action"), "doorman": ("barrel", "sight", "magazine", "grip", "action"), "canal": ("barrel", "sight", "magazine", "stock", "action")}
Z = (0,) * 6; LOST = T(0, -3000, 0); GONE = (-3000, 0, 0, 0, 0, 0)
flip = lambda s: RY(180) if s < 0 else T()                                  # noqa: E731  what is put on the left side looks to the left


def panel(p, pan, z, mat, H=4.6, ribs=None, ink=None):
    """A grip plate on both sides: domed, with slanting ribs cut across it. pan: outline in the drawing."""
    c = (sum(q[0] for q in pan) / len(pan), sum(q[1] for q in pan) / len(pan)); up = lambda q: H * max(0, 1 - q * q) ** .36
    for s in (1, -1):
        M = T(0, 0, s * z) @ SC(1, 1, s); rings = [[(x, y, -.1) for x, y in pan], [(x, y, 1.2) for x, y in pan]] + [[(c[0] + (x - c[0]) * q, c[1] + (y - c[1]) * q, max(1.2, up(q))) for x, y in pan] for q in (.985, .95, .88, .76, .58, .34)]
        p.add(loft(rings), mat, M, sharp=70)
        for x, y, L, turn in ribs or ():
            def at(u):
                P = V((x + u * math.cos(math.radians(turn)), y + u * math.sin(math.radians(turn)))); best = 0
                d = P - V(c)
                for e, f in zip(pan, pan[1:] + pan[:1]):
                    w = V(f) - V(e); den = d.x * w.y - d.y * w.x
                    if abs(den) < 1e-9: continue
                    o = V(e) - V(c); t, v = (o.x * w.y - o.y * w.x) / den, (o.x * d.y - o.y * d.x) / den
                    if t > 0 and -1e-6 <= v <= 1 + 1e-6: best = max(best, 1 / t)
                return (P.x, P.y, max(1.2, up(min(1, best))))
            p.add(sweep([at(-L + 2 * L * i / 10) for i in range(11)], .55, 5), ink or mat, M)


def grooves(p, xs, y0, y1, z, mat, lean=3.0, w=.9):
    """Slanting cuts for the fingers on both sides of a slide."""
    for s in (-1, 1):
        for x in xs: p.add(sweep([(x, y0, s * z), (x + lean, y1, s * z)], [(-w / 2, -.35), (w / 2, -.35), (w / 2, .35), (-w / 2, .35)], up=(0, 0, 1)), mat)


def tube(p, x0, x1, r0, r1, bore, mat="G_Blued", rim="G_BluedWorn", y=0, z=0, deep=60):
    L = x1 - x0; p.add(lathe([(bore, L - .8), (bore, L - deep), (0, L - deep - .1), (0, 0), (r0, 0), (r1, L - 1.6), (r1 - .8, L), (bore + .9, L)], -34), mat, AX(x0, y, z), sharp=40); p.add(torus((r1 + bore) / 2, (r1 - bore) * .34, -34, 5, L), rim, AX(x0, y, z)); p.add(lathe([(0, 0), (bore, 0), (bore, .3), (0, .3)], 18), "G_Void", AX(x1 - deep, y, z))


# ------------------------------------------------------------------------------------------------ the Sparrow
def sparrow():
    """Pocket pistol, 122 mm long: nickel, plates of bone, seven small rounds in the grip."""
    G = Gun("Sparrow"); b = G.part("body"); N, W = "G_Nickel", "G_NickelBright"; ax = V((-14, -62)).normalized(); G.fall = ax
    well = (ext([(-24, -12), (-49, -12), (-65, -100), (-38, -100)], 10.4, -5.2), None)
    out = fil([(50, -7.4), (52, -13, 3), (46, -21, 5), (-13, -21, 4), (-19, -31, 6), (-24, -52, 20), (-33, -83, 3), (-65, -80, 4), (-55, -44, 20), (-54, -27, 6), (-66, -17, 4), (-65, -7.4)], 1, 4); b.add(ext(out, 16.4, -8.2), N, None, 1.3, 2, W, cuts=[well], cutmat="G_NickelShade", limit=44)
    guard_bow(b, [(31, -20), (32, -32), (26, -41), (12, -44), (-4, -43), (-16, -37), (-22, -30)], N, W, 7.5, 2.6); trigger(G, 4, -21, 17, "G_NickelShade")
    b.add(lathe(fil([(0, 0), (3.2, 0), (3.2, 2), (0, 2.6)], .5, 1), 14), "G_NickelShade", T(-8, -14, -8) @ RY(180)); b.add(hull([(-20, 3, 1.7, -1.7, .7, .7), (-8, 3, 1.2, -1.2, .7, .7)], 2), "G_NickelShade", T(0, -14, -9.6), .3)
    for s in (-1, 1): b.screw(1.7, T(40, -14, s * 8.1) @ flip(s), W)
    k = G.part("action"); hollow = (lathe([(0, -4), (6.4, -4), (6.4, 200), (0, 200)], 22), AX(-34)); port = (hull([(-4, 14, 14, .8, 2, 2), (22, 14, 14, .8, 2, 2)], 3), T(0, 0, 7))
    k.add(hull([(-66, 15, 6.5, -7, 5, .8), (-62, 18.6, 9.4, -7, 5.5, .8), (36, 18.6, 9.4, -7, 5.5, .8), (38, 17, 8.4, -6.8, 5.5, .8), (54, 17, 8.4, -6.8, 5.5, .8), (57, 14, 6.6, -5.4, 5, .8)], 5), N, None, .4, 1, W, cuts=[hollow, port], cutmat="G_NickelShade", sharp=34, limit=44)
    grooves(k, [-58 + i * 3.1 for i in range(7)], -5.4, 5.2, 9.25, "G_NickelShade", 2.4)
    for i in range(3): k.add(ext(rect(26 - i * 7, .8, .35, 2), 18.9, -9.45), W, T(5 + i * 3, -2.2 - i * 1.9, 0))
    k.text("SPARROW", 3.4, "G_NickelShade", T(3, 2.0, -9.28) @ RY(180), .2, sx=.95); k.text("MERIDIAN ARMS", 1.7, "G_NickelShade", T(3, 6.2, -8.6) @ RY(180) @ RX(-24), .2)
    r = G.part("barrel"); tube(r, -30, 60, 5.9, 5.3, 3.2, "G_SteelDark", W, deep=30); r.add(lathe(fil([(5.2, 0), (6.6, 0), (6.6, 3), (5.2, 3)], .5, 1), 26, True), W, AX(55.6))
    s = G.part("sight", (0, 9, 0), "action"); s.add(ext(fil([(44, 7), (53, 7), (52, 12.6), (48.5, 12.6)], .5, 1), 2.2, -1.1), N, None, .3, 1, W); s.add(ball(.95, 10, 6), "G_Brass", T(51.6, 11.8, 0)); notch = (box(8, 2.2, 6, 0, 0, 0), T(-56, 10.9, 0) @ RX(-90)); s.add(hull([(-60, 11, 12.6, 7, .8, .5), (-53, 11, 12.0, 7, .8, .5)], 2), N, None, .4, 1, W, cuts=[notch], cutmat="G_NickelShade")
    m = G.part("magazine", (-49, -82, 0)); q = [(V((-36, -14)) + ax * d) for d in (0, 34, 66)]; m.add(loft([[(p.x + u, p.y - u * .16, z) for u, z in fil([(-11.6, -4.6), (11.6, -4.6), (11.6, 4.6), (-11.6, 4.6)], 1.6, 3)] for p in q]), "G_NickelShade", None, .4, 1, N)
    m.add(ext(fil([(-31, -82.5), (-64, -79.6), (-66, -84.6, 1.5), (-28, -88.4, 2), (-22, -84, 2), (-25, -81.4, 1)], 1, 3), 15.2, -7.6), "G_NickelShade", None, .8, 2, N); cartridge(m, AX(-46, -12), 4.1, 15, 6)
    g_ = G.part("grip"); pan = fil([(-22, -25, 3), (-50, -25, 3), (-51.5, -44, 14), (-61.5, -77, 3), (-36.5, -79, 3), (-26.6, -48, 16)], 3, 4); panel(g_, pan, 8.1, "G_Bone", 4.4, [(-37.5 - i * 1.5, -40 - i * 5.0, 11.5, 10) for i in range(7)], "G_BoneInk")
    for t in (-1, 1): g_.screw(2.0, T(-35.5, -31.5, t * 11.9) @ flip(t), "G_Brass")
    cartridge(G.part("shell"), AX(0), 4.1, 15, 0)
    G.sock = dict(muzzle=(60, 0, 0), eject=(9, 6, 9), sight=(51.6, 12.6, 0), rear=(-56, 12.6, 0), eye=-375); G.back, G.mag = 24, (-49, -88); G.hold, G.moves = pistol_hold((-57, -23, 0), (7, -30, 0), (-4, -21, -13)), pistol_moves(1.5, (.020, 5.5, 9), .62)
    return G.build()


# ------------------------------------------------------------------------------------------------ the Courier
def courier():
    """Army pistol, 226 mm long: dull grey steel, brown horn, eight heavy rounds. Three windows on each side show the barrel."""
    G = Gun("Courier"); b = G.part("body"); P, W = "G_Park", "G_ParkWorn"; ax = V((-20, -92)).normalized(); G.fall = ax
    well = (ext([(-28, -18), (-62, -18), (-86, -130), (-51, -130)], 14, -7), None)
    out = fil([(100, -12.4), (104, -18, 3), (94, -29, 6), (-17, -29, 5), (-24, -42, 8), (-32, -72, 24), (-44, -113, 3), (-84, -109, 5), (-69, -62, 24), (-67, -42, 8), (-72, -35, 5), (-90, -27, 4), (-88, -20, 4), (-78, -12.4)], 1.4, 4); b.add(ext(out, 20.6, -10.3), P, None, 1.6, 2, W, cuts=[well], cutmat="G_SteelDark", limit=44)
    guard_bow(b, [(41, -28), (43, -42), (36, -54), (18, -58.5), (2, -57), (-10, -49), (-19, -34)], P, W, 9.5, 3); trigger(G, 4, -29, 22)
    b.add(ext(fil([(-60, -18), (-40, -18.6), (-36, -16.4), (-40, -14), (-60, -14)], .8, 2), 3.4, 0), "G_Steel", T(0, 0, -13.4), .5, 1); b.add(lathe(fil([(0, 0), (3.6, 0), (3.6, 2.4), (0, 3)], .5, 1), 16), "G_Steel", T(-14, -35, -10.2) @ RY(180))
    b.add(ext(fil([(-4, -19.4), (26, -19.4), (30, -17), (26, -14.8), (-4, -14.8)], .8, 2), 2.6, 0), "G_Steel", T(0, 0, -12.6), .4, 1)
    for s in (-1, 1): b.screw(2.2, T(84, -21, s * 10.2) @ flip(s), W); b.rivet(1.7, T(34, -21, s * 10.2) @ flip(s), W)
    b.add(torus(4.4, 1.2, 18, 6), "G_Steel", T(-80, -114, 0) @ RY(90))      # ring for the cord
    k = G.part("action"); hollow = (lathe([(0, -4), (8.4, -4), (8.4, 300), (0, 300)], 24), AX(-40)); port = (hull([(-2, 18, 20, 1, 3, 3), (34, 18, 20, 1, 3, 3)], 3), T(0, 0, 10)); wins = [(hull([(48 + i * 15, 40, 4.4, -3.4, 3.6, 3.6), (58 + i * 15, 40, 4.4, -3.4, 3.6, 3.6)], 3), None) for i in range(3)]
    k.add(hull([(-84, 20, 10, -12, 7, 1), (-79, 24.6, 14, -12, 8, 1), (98, 24.6, 14, -12, 8, 1), (101, 21.6, 12, -11.6, 8, 1), (126, 21.6, 12, -11.6, 8, 1), (130, 18, 10, -10, 8, 1)], 6), P, None, .6, 1, W, cuts=[hollow, port] + wins, cutmat="G_SteelDark", sharp=34, limit=44)
    grooves(k, [-74 + i * 3.8 for i in range(8)], -9.4, 7.4, 12.25, "G_SteelDark", 3.4, 1.1); grooves(k, [104 + i * 3.8 for i in range(5)], -9.0, 5.8, 10.75, "G_SteelDark", 3, 1.0)
    k.text("COURIER", 5.0, W, T(-14, 1.2, -12.3) @ RY(180), .22, sx=.95); k.text("MERIDIAN ARMS   CAL .45", 2.2, W, T(-14, -5.4, -12.3) @ RY(180), .2); k.text("PROPERTY OF THE HARBOR GUARD", 1.9, W, T(12, -8.4, 12.3), .2)
    k.add(lathe([(0, 0), (2.4, 0), (2, 1.4), (0, 1.6)], 12), "G_Steel", AX(-84.6, 2) @ RY(180))
    r = G.part("barrel"); tube(r, -36, 139, 8.0, 7.4, 5.7, "G_SteelDark", "G_BluedWorn", deep=44); r.add(lathe(fil([(7.4, 0), (10.6, 0), (10.6, 4.6), (9.6, 6), (7.4, 6)], .7, 2), 30, True), W, AX(127.6))
    h = G.part("hammer", (-78, -10, 0)); h.add(ext(fil([(-74, -16), (-72, -4, 2), (-80, 4, 2), (-86, 13, 2), (-96, 15, 3), (-100, 9, 3), (-95, 2, 3), (-87, -4, 3), (-84, -16)], 1.5, 3), 6.6, -3.3), "G_Steel", None, .7, 2); h.add(lathe([(0, -3.6), (2.8, -3.6), (2.8, 3.6), (0, 3.6)], 16), "G_Void", T(-91.4, 8.2, 0))
    s = G.part("sight", (0, 14, 0), "action"); s.add(ext(fil([(110, 9), (125, 9), (124, 19.6), (119, 19.6)], .7, 1), 3.2, -1.6), P, None, .4, 1, W); s.rivet(1.05, T(124.2, 18.2, 0) @ RY(88), "G_White", 10); notch = (box(12, 3.0, 8, 0, 0, 0), T(-68, 16.8, 0) @ RX(-90)); s.add(hull([(-74, 17, 19.6, 12, 1.2, .5), (-62, 17, 18.4, 12, 1.2, .5)], 3), P, None, .6, 1, W, cuts=[notch], cutmat="G_SteelDark")
    m = G.part("magazine", (-64, -112, 0)); q = [(V((-44, -20)) + ax * d) for d in (0, 48, 93)]; m.add(loft([[(p.x + u, p.y - u * .16, z) for u, z in fil([(-15.6, -6.4), (15.6, -6.4), (15.6, 6.4), (-15.6, 6.4)], 2.4, 3)] for p in q]), "G_SteelDark", None, .5, 1, "G_Steel")
    m.add(ext(fil([(-43, -113), (-84, -109.4), (-85, -115, 2), (-43, -119, 2), (-39, -116, 1.6)], 1.2, 3), 19, -9.5), P, None, .9, 2, W); cartridge(m, AX(-60, -17), 5.8, 23)
    for t in (-1, 1): [m.add(lathe([(0, 0), (1.5, 0), (1.5, .3), (0, .3)], 12), "G_Void", T(-49 - i * 3.3, -42 - i * 15, t * 6.45) @ flip(t)) for i in range(4)]
    g_ = G.part("grip"); pan = fil([(-29, -37, 4), (-63, -37, 4), (-65.5, -62, 18), (-80, -105.4, 4), (-48, -108.4, 4), (-36, -70, 24)], 4, 4); panel(g_, pan, 10.2, "G_BrownHorn", 5.6, [(-49.5 - i * 1.55, -54 - i * 5.2, 14.5, 12) for i in range(9)])
    for t in (-1, 1): g_.screw(2.4, T(-46, -44.5, t * 14.9) @ flip(t), "G_Steel"); g_.screw(2.4, T(-64.5, -102, t * 14.0) @ flip(t), "G_Steel")
    cartridge(G.part("shell"), AX(0), 5.8, 23, 0)
    G.sock = dict(muzzle=(139, 0, 0), eject=(16, 8, 12), sight=(122, 19.6, 0), rear=(-68, 19.6, 0), eye=-355); G.back, G.mag = 40, (-64, -118); G.hold, G.moves = pistol_hold((-68, -37, 0), (8, -41, 0), (-14, -31, -16)), pistol_moves(1.75, (.028, 9, 15), 1.0)
    return G.build()


def courier_new():
    """The five pieces he can buy for the Courier, each at the pivot of the old one, so that they follow the same moves. The line over the sights stays where it was."""
    G = Gun("CourierNew"); W, D = "G_NickelBright", "G_SteelDark"; ax = V((-20, -92)).normalized()
    # barrel: longer, with a brake at the muzzle, three slots on each side
    r = G.part("barrel"); tube(r, -36, 158, 8.0, 7.4, 5.7, D, "G_BluedWorn", deep=30); r.add(lathe(fil([(7.4, 0), (10.6, 0), (10.6, 4.6), (9.6, 6), (7.4, 6)], .7, 2), 30, True), "G_ParkWorn", AX(127.6))
    slots = [(hull([(150 + i * 11, 4.2, 5.2, -5.2, 1.4, 1.4), (155.5 + i * 11, 4.2, 5.2, -5.2, 1.4, 1.4)], 2), M) for i in range(3) for M in (T(0, 0, 11), T(0, 0, -11))]; bore = (lathe([(0, -2), (6.2, -2), (6.2, 60), (0, 60)], 24), AX(144))
    r.add(lathe(fil([(0, 0), (9.2, 0), (11.4, 4), (11.4, 34), (10.2, 38), (0, 38)], .9, 2), 34), "G_Blued", AX(146), .5, 1, "G_BluedWorn", cuts=[bore] + slots, cutmat="G_Void", limit=44)
    for q in (147.5, 180.5): r.add(torus(11.2, .55, 34, 5), W, AX(q))
    # sight: a white bead in a ring in front, a leaf between two ears behind
    s = G.part("sight", (0, 14, 0)); s.add(ext(fil([(108, 9), (126, 9), (125, 14.4), (109, 14.4)], .7, 1), 7, -3.5), "G_Park", None, .5, 1, "G_ParkWorn"); s.add(ext(fil([(116, 13), (120.5, 13), (119.6, 19.6), (117.2, 19.6)], .4, 1), 1.8, -.9), D); s.add(ball(1.25, 12, 8), "G_White", T(116.4, 19.2, 0))
    s.add(lathe(fil([(6.2, 0), (7.6, 0), (7.6, 9), (6.2, 9)], .5, 1), 32, True), "G_Park", AX(113.5, 20.4)); s.add(torus(6.9, .5, 32, 5), W, AX(122.6, 20.4))
    notch = (box(14, 3.0, 9, 0, 0, 0), T(-68, 16.8, 0) @ RX(-90)); s.add(hull([(-78, 17, 18.4, 12, 1.2, .5), (-56, 17, 17.4, 12, 1.2, .5)], 3), "G_Park", None, .6, 1, "G_ParkWorn", cuts=[notch], cutmat=D); s.add(ext(rect(14, 9, 1, 2), 3, -1.5), D, T(-69, 15.4, 0) @ RY(90), .3, 1, W, cuts=[(box(5, 3.0, 5, 0, 0, 0), T(-69, 20, 0))], cutmat=D)
    for t in (-1, 1): s.add(ext(fil([(-78, 15), (-57, 15), (-60, 23.6, 3), (-75, 23.6, 3)], .8, 2), 1.8, -.9), "G_Park", T(0, 0, t * 8.2), .4, 1, "G_ParkWorn"); s.screw(2.0, T(-67.5, 18.5, t * 9.1) @ flip(t), "G_Brass")
    # magazine: twelve rounds, its lower end shows under the grip, a sleeve of horn around it
    m = G.part("magazine", (-64, -112, 0)); q = [(V((-44, -20)) + ax * d) for d in (0, 48, 93, 131)]; m.add(loft([[(p.x + u, p.y - u * .16, z) for u, z in fil([(-15.6, -6.4), (15.6, -6.4), (15.6, 6.4), (-15.6, 6.4)], 2.4, 3)] for p in q]), D, None, .5, 1, "G_Steel")
    h = [(V((-44, -20)) + ax * d) for d in (97, 99, 124, 126)]; m.add(loft([[(p.x + u, p.y - u * .16, z) for u, z in fil([(-19 + e, -8.8 + e), (18 - e, -8.8 + e), (18 - e, 8.8 - e), (-19 + e, 8.8 - e)], 2.8, 3)] for p, e in zip(h, (1.2, 0, 0, 1.2))]), "G_BrownHorn", None, .6, 2)
    p = V((-44, -20)) + ax * 131; m.add(ext(fil([(p.x + 19, p.y - 1), (p.x - 21, p.y + 5), (p.x - 22, p.y - 1.5, 2), (p.x + 19, p.y - 7.5, 2), (p.x + 23, p.y - 4, 1.6)], 1.2, 3), 20, -10), "G_Steel", None, .9, 2, W); cartridge(m, AX(-60, -17), 5.8, 23)
    for t in (-1, 1): [m.add(lathe([(0, 0), (1.5, 0), (1.5, .3), (0, .3)], 12), "G_Void", T(-49 - i * 3.3, -42 - i * 15, t * 6.45) @ flip(t)) for i in range(5)]
    # grip: broad plates of red wood with a heel and a rest for the thumb
    g_ = G.part("grip"); pan = fil([(-25, -34, 5), (-64, -34, 6), (-70, -50, 12), (-68, -66, 16), (-86, -104, 7), (-84, -112, 4), (-42, -114, 5), (-40, -100, 8), (-33, -72, 24)], 4, 4); panel(g_, pan, 10.2, "G_RedWood", 8.4, [(-49.5 - i * 1.7, -57 - i * 4.7, 15.5, 12) for i in range(10)], "G_RedWoodInk")
    for t in (-1, 1): g_.screw(2.6, T(-46, -45.5, t * 17.6) @ flip(t), "G_Brass"); g_.screw(2.6, T(-64.5, -104.5, t * 16.0) @ flip(t), "G_Brass")
    # action: a light slide of bright steel with long windows and a flat cut away on top
    k = G.part("action"); P = "G_Satin"; hollow = (lathe([(0, -4), (8.4, -4), (8.4, 300), (0, 300)], 24), AX(-40)); port = (hull([(-2, 18, 20, 1, 3, 3), (34, 18, 20, 1, 3, 3)], 3), T(0, 0, 10))
    wins = [(hull([(44 + i * 27, 40, 6.6, -5.4, 4.6, 4.6), (64 + i * 27, 40, 6.6, -5.4, 4.6, 4.6)], 3), None) for i in range(2)] + [(hull([(-34, 5, 5.4, -4.4, 4, 4), (-14, 5, 5.4, -4.4, 4, 4)], 3), T(0, 0, t * 12.5)) for t in (-1, 1)] + [(hull([(40, 4, 30, 11, 3, 1), (94, 4, 30, 11, 3, 1)], 3), None)]
    k.add(hull([(-84, 20, 10, -12, 7, 1), (-79, 24.6, 14, -12, 8, 1), (98, 24.6, 14, -12, 8, 1), (101, 21.6, 12, -11.6, 8, 1), (126, 21.6, 12, -11.6, 8, 1), (130, 18, 10, -10, 8, 1)], 6), P, None, .6, 1, W, cuts=[hollow, port] + wins, cutmat="G_SatinShade", sharp=34, limit=44)
    grooves(k, [-75 + i * 5.0 for i in range(7)], -9.4, 7.4, 12.25, "G_SatinShade", 4.6, 1.7); grooves(k, [103 + i * 4.6 for i in range(5)], -9.0, 5.8, 10.75, "G_SatinShade", 3.6, 1.5)
    k.text("COURIER", 3.6, "G_SatinShade", T(16, 7.4, -11.6) @ RY(180) @ RX(-20), .3, sx=.95); k.add(lathe([(0, 0), (2.4, 0), (2, 1.4), (0, 1.6)], 12), "G_Steel", AX(-84.6, 2) @ RY(180))
    return G.build()


def sparrow_new():
    """The same five for the Sparrow. It is dressed for a gentleman: black steel and brass on nickel."""
    G = Gun("SparrowNew"); N, W, D = "G_Nickel", "G_NickelBright", "G_SteelDark"; ax = V((-14, -62)).normalized()
    # barrel: longer, a thread at the end with a knurled cap over it
    r = G.part("barrel"); tube(r, -30, 92, 5.9, 5.3, 3.2, D, W, deep=26); r.add(lathe(fil([(5.2, 0), (6.6, 0), (6.6, 3), (5.2, 3)], .5, 1), 26, True), W, AX(55.6)); r.add(lathe(fil([(5.2, 0), (7.6, 0), (7.6, 15), (5.2, 15)], .8, 2), 30, True), "G_Brass", AX(74)); r.add(torus(7.6, .4, 30, 5), W, AX(76))
    for i in range(24): r.add(box(9, .8, .7, 0, 0, 0), "G_BrassOld", AX(81.5) @ RZ(i * 15) @ T(7.6, 0, 0) @ RY(90))
    # sight: a broad white bar in front, a wide notch behind, quick to find in the dark
    s = G.part("sight", (0, 9, 0)); s.add(ext(fil([(42, 7), (55, 7), (53, 12.6), (47, 12.6)], .5, 1), 3.4, -1.7), D, None, .3, 1); s.add(ext(rect(2.0, 4.2, .4, 1), .5, -.25), "G_White", T(47.6, 10.4, 0) @ RZ(-22) @ RY(90)); notch = (box(8, 3.4, 6, 0, 0, 0), T(-56, 10.4, 0) @ RX(-90))
    s.add(hull([(-62, 11, 12.6, 7, .8, .5), (-51, 11, 12.0, 7, .8, .5)], 2), D, None, .4, 1, cuts=[notch], cutmat="G_Void"); [s.add(ball(.9, 10, 6), "G_White", T(-61.8, 10.6, t * 3.9)) for t in (-1, 1)]
    # magazine: two rounds more, a foot of brass for the little finger
    m = G.part("magazine", (-49, -82, 0)); q = [(V((-36, -14)) + ax * d) for d in (0, 34, 66, 84)]; m.add(loft([[(p.x + u, p.y - u * .16, z) for u, z in fil([(-11.6, -4.6), (11.6, -4.6), (11.6, 4.6), (-11.6, 4.6)], 1.6, 3)] for p in q]), "G_NickelShade", None, .4, 1, N)
    h = [(V((-36, -14)) + ax * d) for d in (72, 73.2, 83, 84)]; m.add(loft([[(p.x + u, p.y - u * .16, z) for u, z in fil([(-15 + e, -7.4 + e), (14 - e, -7.4 + e), (14 - e, 7.4 - e), (-15 + e, 7.4 - e)], 2, 3)] for p, e in zip(h, (1, 0, 0, 1))]), D, None, .5, 1)
    p = V((-36, -14)) + ax * 84; m.add(ext(fil([(p.x - 17, p.y + 3), (p.x + 15, p.y - 2), (p.x + 27, p.y + 1, 2), (p.x + 29, p.y - 3, 2), (p.x + 14, p.y - 7.5, 3), (p.x - 18, p.y - 2, 2)], 1, 3), 14, -7), "G_Brass", None, .8, 2, "G_Brass"); cartridge(m, AX(-46, -12), 4.1, 15, 6)
    # grip: broader plates of black horn with a ring of brass
    g_ = G.part("grip"); pan = fil([(-19, -24, 4), (-52, -24, 4), (-55, -42, 12), (-66, -76, 4), (-65, -80, 3), (-33.5, -82, 4), (-24, -48, 16)], 3, 4); panel(g_, pan, 8.1, "G_BlackHorn", 6.2, [(-37.5 - i * 1.6, -47 - i * 4.4, 12.5, 10) for i in range(7)], "G_BoneInk")
    for t in (-1, 1): g_.screw(2.0, T(-35.5, -30.5, t * 13.4) @ flip(t), "G_Brass"); g_.add(lathe(fil([(0, 0), (3.8, 0), (3.8, .7), (0, 1.1)], .3, 1), 22), "G_Brass", T(-38.0, -38.6, t * 14.0) @ flip(t))
    # action: blackened, two long cuts that lighten it
    k = G.part("action"); hollow = (lathe([(0, -4), (6.4, -4), (6.4, 200), (0, 200)], 22), AX(-34)); port = (hull([(-4, 14, 14, .8, 2, 2), (22, 14, 14, .8, 2, 2)], 3), T(0, 0, 7)); wins = [(hull([(26.5, 30, 4.8, -2.6, 3, 3), (49, 30, 4.8, -2.6, 3, 3)], 3), None)]
    k.add(hull([(-66, 15, 6.5, -7, 5, .8), (-62, 18.6, 9.4, -7, 5.5, .8), (36, 18.6, 9.4, -7, 5.5, .8), (38, 17, 8.4, -6.8, 5.5, .8), (54, 17, 8.4, -6.8, 5.5, .8), (57, 14, 6.6, -5.4, 5, .8)], 5), "G_Blued", None, .4, 1, "G_BluedWorn", cuts=[hollow, port] + wins, cutmat="G_Void", sharp=34, limit=44)
    grooves(k, [-59 + i * 4.2 for i in range(6)], -5.4, 5.2, 9.25, "G_BluedWorn", 3.2, 1.3); k.text("SPARROW", 3.4, "G_Brass", T(-3, 1.6, -9.28) @ RY(180), .2, sx=.95)
    for t in (-1, 1): k.add(sweep([(-34, -5.6, t * 9.4), (24, -5.6, t * 9.4)], .35, 5), "G_Brass")
    return G.build()


def doorman_new():
    """The five for the Doorman: longer barrels, black wood, brass."""
    G = Gun("DoormanNew"); B, W, D = "G_Blued", "G_BluedWorn", 12.6
    # barrels: 8 cm longer, bands of brass, black fore wood
    r = G.part("barrel", (36, -31, 0))
    for s in (-1, 1): tube(r, 39.4, 372, 13.6, 11.2, 9.3, B, W, 0, s * D, 80); r.add(torus(13.4, .7, -36, 5, 5), W, AX(39.4, 0, s * D)); [r.add(torus(12.2, .9, 36, 6), "G_Brass", AX(x, 0, s * D)) for x in (300, 358)]
    r.add(hull([(39.8, 20, 12, -13, 2, 2), (366, 14.6, 9.4, -10.6, 2, 2)], 3), B, None, .4, 1, W); r.add(hull([(39.6, 9, 15, 8, 1, 1), (369, 7, 12.6, 6.6, 1, 1)], 2), B, None, .4, 1, W); r.add(ext(fil([(40, -10), (62, -10), (60, -30, 4), (46, -33, 4), (40, -28)], 1.5, 2), 11, -5.5), "G_Steel", None, .8, 1)
    F = [oval(x, y, h, w, 34, 2.5) for x, y, h, w in curve([(64, -15, 13, 21), (72, -17.5, 16.5, 25), (110, -18.5, 18, 27.4), (150, -18, 17.4, 26.6), (200, -16, 15, 24), (216, -13, 11, 20)], 4)]; r.add(loft(F), "G_BlackHorn", None, sharp=60); r.screw(3.4, T(130, -36.6, 0) @ RX(90), "G_Brass")
    # sight: a white bead on a ramp in front, a leaf with a wide notch behind
    s = G.part("sight", (0, 14, 0)); f = G.part("front", (0, 14, 0)); f.add(ext(fil([(262, 11), (290, 11), (288, 15.4), (284, 15.6)], .6, 1), 5, -2.5), B, None, .4, 1, W); f.add(ball(2.6, 14, 9), "G_White", T(285, 15.4, 0)); notch = (box(12, 4.6, 8, 0, 0, 0), T(54, 15.4, 0) @ RX(-90)); s.add(hull([(47, 22, 18.4, 13.4, 1.6, .5), (61, 22, 17.4, 13.4, 1.6, .5)], 2), "G_Steel", None, .5, 1, W, cuts=[notch], cutmat="G_SteelDark")
    # two shells of green card with a tall foot of brass
    m = G.part("magazine", (40, 0, 0))
    for z in (-D, D): m.add(lathe(fil([(0, 0), (11.2, 0), (11.2, 1.6), (10.1, 2.2), (10.1, 25), (9.6, 25.6), (0, 25.6)], .3, 1), 28), "G_Brass", AX(38.9, 0, z), sharp=40); m.add(lathe(fil([(9.5, 24), (9.5, 60), (8.2, 62.6), (5, 61.4), (0, 61)], .8, 2), 28), "G_ShellGreen", AX(38.9, 0, z), sharp=50); m.add(lathe([(0, 0), (3, 0), (3, .5), (0, .5)], 14), "G_Steel", AX(38.6, 0, z) @ RY(180))
    # hammers with a wide thumb rest, polished
    h = G.part("action", (-12, 4, 0))
    for z in (-D, D): h.add(ext(fil([(-18, -8), (-6, -8), (-3, 6, 3), (-9, 15, 3), (-19, 24, 3), (-36, 33, 2), (-39, 28, 2), (-27, 18, 4), (-20, 6, 4)], 1.5, 3), 6.4, -3.2), "G_NickelBright", T(-4, 0, z), .8, 2); h.add(hull([(-43, 13, 34.4, 29, 3, 1), (-34, 12, 30.6, 26.6, 3, 1)], 3), "G_NickelBright", T(0, 0, z), .5, 1); h.add(lathe([(0, 0), (4.4, 0), (4.4, 2), (0, 2.4)], 16), "G_Brass", T(-16, 0, z + math.copysign(3.1, z)) @ flip(z))
    # grip: black horn, a bell at the end, wound with wire of brass
    g_ = G.part("grip"); S = curve([(-48, 0, 13, 19), (-60, -16, 14.6, 21.4), (-70, -34, 15.4, 21.4), (-79, -54, 15.8, 21.4), (-89, -78, 17, 24), (-98, -102, 20, 29), (-104, -117, 21.6, 31.5), (-107, -126, 20, 29.5), (-108, -129.5, 14, 22)], 4); e = lambda t, p: math.copysign(abs(t) ** .88, t) * p  # noqa: E731
    g_.add(loft([[(x + e(math.cos(TAU * i / 30), d), y + .42 * math.cos(TAU * i / 30) * d, e(math.sin(TAU * i / 30), w)) for i in range(30)] for x, y, w, d in S]), "G_BlackHorn", None, sharp=60); g_.add(lathe(fil([(0, 0), (9, 0), (9, 1.8), (0, 2.6)], .5, 1), 24), "G_Brass", T(-108, -129.2, 0) @ RZ(22) @ RX(90)); g_.screw(2.8, T(-52, -22, 14.4), "G_Brass")
    for t in range(12): y = -38 - t * 2.4; g_.add(torus(22.2, .7, 40, 5), "G_Brass", T(-71.7 - t * 1.05, y, 0) @ RZ(22.8) @ RX(90) @ SC(1.04, 16.0 / 22.2, 1))
    return G.build()


CANAL_WOOD = [(-392, -30, -146, 18.6), (-360, -27, -140, 19.8), (-290, -24, -121, 20.6), (-225, -22, -101, 20.2), (-188, -20, -89, 19), (-165, -20, -85, 17.8), (-150, -21, -86, 16.8), (-134, -22, -86, 16.2), (-116, -19, -77, 16), (-98, -15, -64, 16.4), (-80, -9, -52, 17.6), (-55, -7, -48, 19.6), (-20, -7.5, -48, 21.4), (60, -8, -49, 22.4), (120, -6, -46, 22), (190, -3, -41, 20.6), (270, 0, -35, 18.8), (324, 1, -30, 17), (334, -2, -26, 14)]


def canal_new():
    """The five for the Canal: red wood with a pad and a rest for the cheek, thirty in the box, a cone at the muzzle. The hands find everything where it was."""
    G = Gun("CanalNew"); P, W, D = "G_Blued", "G_BluedWorn", "G_SteelDark"
    # barrel: cooling rings behind the band, a slotted cone at the end that hides the flash
    r = G.part("barrel"); tube(r, 112, 506, 10.2, 7.9, 3.9, P, W, deep=60); r.add(lathe(fil([(7.6, 0), (11.4, 0), (11.4, 26), (10, 28), (7.6, 28)], 1, 2), 28, True), P, AX(462), .4, 1, W)
    for i in range(9): r.add(lathe(fil([(7.4, 0), (12.2 - i * .18, 0), (12.2 - i * .18, 2.6), (7.4, 2.6)], .5, 1), 30, True), P, AX(410 + i * 5.4), sharp=40)
    r.add(lathe([(0, 0), (5.8, 0), (5.8, 74), (4.6, 78), (0, 78)], 20), P, AX(330, -13.5), .3, 1, W); r.add(hull([(390, 15, 6, -21, 4, 5), (404, 15, 6, -21, 4, 5)], 4), P, None, .8, 1, W)
    slots = [(hull([(516, 3.4, 60, 0, 1.2, 1.2), (548, 3.4, 60, 0, 1.2, 1.2)], 2), RX(60 * i + 30)) for i in range(6)]
    r.add(lathe(fil([(4.4, 0), (10.4, 0), (10.4, 12), (15.6, 52), (15.6, 56), (12.6, 56), (5.4, 14)], .6, 1), 36, True), P, AX(498), .4, 1, W, cuts=slots, cutmat=D, limit=44); r.add(torus(10.6, .8, 32, 6), "G_Brass", AX(501))
    # sight: a white bead in a hood in front, a broad disc with a small hole behind
    s = G.part("sight"); s.add(hull([(437, 15, 13, 5, 2, 2), (455, 15, 13, 5, 2, 2)], 3), P, None, .5, 1, W); s.add(hull([(-88, 20, 18, 11, 1, 1), (-68, 20, 18, 11, 1, 1)], 2), P, None, .5, 1, W)
    s.add(lathe(fil([(9.6, 0), (11.2, 0), (11.2, 20), (9.6, 20)], .5, 1), 36, True), P, AX(436, 36.6), sharp=40); s.add(ext(fil([(-4, 10), (4, 10), (2.6, 28), (-2.6, 28)], .5, 1), 3, -1.5), P, T(446, 0, 0), .3, 1, W); s.add(lathe([(0, 0), (1.3, 0), (.9, 22.6), (0, 23)], 10), "G_Steel", T(446, 13, 0) @ RX(-90)); s.add(ball(1.9, 12, 8), "G_White", T(446, 36.6, 0))
    for t in (-1, 1): s.add(ext(fil([(-7, 10), (7, 10), (5, 25, 3), (-5, 25, 3)], 1, 3), 2.0, -1.0), P, T(-78, 0, t * 9.4), .4, 1, W); s.add(lathe(fil([(0, 0), (3.2, 0), (3.2, 2.2), (0, 2.6)], .5, 1), 18), "G_Brass", T(-78, 18.5, t * 10.4) @ flip(t))
    s.add(lathe(fil([(6.4, 0), (7.9, 0), (7.9, 2.6), (6.4, 2.6)], .4, 1), 40, True), P, AX(-79.3, 36.6), sharp=40); s.add(ext(rect(3.4, 12, .8, 2), 2.4, -1.2), P, T(-78, 24, 0) @ RY(90))
    # action: a bright bolt and rod, a big round knob of brass
    k = G.part("action"); k.add(lathe(fil([(0, 0), (8.4, 0), (8.4, 84), (6, 88), (0, 88)], .6, 1), 26), "G_NickelBright", AX(-28), .3, 1); [k.add(torus(8.3, .5, 26, 5), D, AX(-14 + i * 5)) for i in range(5)]; k.add(hull([(30, 5, 6, -6, 1.5, 1.5), (120, 4, 3, -6, 1.5, 1.5)], 2), "G_Satin", T(0, -3, 16.4), .5, 1, "G_NickelBright")
    k.add(sweep(cr([(44, 0, 14), (43, 0, 22), (39, 1, 31), (34, 2, 37)], 5), 4.6, 12, scale=lambda t: 1.1 - .2 * t), "G_NickelBright"); k.add(lathe(fil([(0, 0), (5, 0), (9.4, 4, 2), (10, 9, 3), (7, 15, 3), (0, 16)], 1, 3), 26), "G_Brass", T(35.6, 1.6, 34) @ RY(-24), sharp=60)
    # magazine: thirty rounds, curved like a banana
    m = G.part("magazine", (66, -48, 0)); path = curve([(66, -26), (66.6, -58), (71, -104), (80.5, -150), (95, -193)], 5)
    def ring(x, y, a, X, Z_, f): c, n = math.cos(a), math.sin(a); return [(x + u * c, y + u * n, z) for u, z in fil([(-X, -Z_), (X, -Z_), (X, Z_), (-X, Z_)], f, 3)]  # noqa: E306, E704
    tilt = lambda i: math.atan2(path[min(i + 1, len(path) - 1)][0] - path[max(i - 1, 0)][0], -(path[min(i + 1, len(path) - 1)][1] - path[max(i - 1, 0)][1]))  # noqa: E731
    m.add(loft([ring(x, y, tilt(i), 20, 9, 3) for i, (x, y) in enumerate(path)]), P, None, .5, 1, W, sharp=40); e = V(path[-1]); a_ = tilt(len(path) - 1); d = V((math.sin(a_), -math.cos(a_)))
    m.add(loft([ring(*(e + d * q), a_, 22.4, 10.8, 3) for q in (-3, 4)]), "G_Brass", None, .8, 1, "G_Brass"); cartridge(m, AX(50, -22, 3), 4.6, 32, 9)
    for t in (-1, 1): [m.add(sweep([(x + u * math.cos(tilt(i)), y + u * math.sin(tilt(i)), t * 9) for i, (x, y) in enumerate(path) if i > 5], 1.4, 6), W) for u in (-9, 0, 9)]
    # stock: red wood, a rest for the cheek, a pad of rubber behind a line of brass
    w = G.part("stock"); wood = stock(CANAL_WOOD)
    ch = (hull([(-104, 30.4, 60, -17.6, 1, 6), (116, 30.4, 60, -17.6, 1, 6)], 4), None); ch2 = (hull([(100, 23, 60, -9, 1, 10), (420, 23, 60, -9, 1, 10)], 5), None); hole = (hull([(44, 20.6, -20, -90, 2, 2), (88, 20.6, -20, -90, 2, 2)], 2), None)
    w.add(wood, "G_RedWood", None, cuts=[ch, ch2, hole], cutmat="G_RedWood", sharp=40); w.add(loft([oval(x, y, h, z, 30, 2.5) for x, y, h, z in curve([(-352, -40, 14, 15), (-340, -34, 22, 18.4), (-290, -29, 25, 19.6), (-236, -29, 23, 19.2), (-216, -34, 15, 16)], 4)]), "G_BlackHorn", None, sharp=60)
    for t in (-1, 1): [w.screw(2.6, T(x, -36, t * 19.2) @ flip(t), "G_Brass") for x in (-316, -254)]; [w.add(sweep([(x, y0 + (x + 150) * .5, t * (17.6 - abs(x + 148) * .006)) for x in range(-164, -131, 4)], .55, 5), "G_RedWoodInk") for y0 in range(-66, -36, 5)]
    w.add(loft([[(x, .5 + 13.4 * math.sin(t) * k_, 16.4 * math.cos(t) * k_) for t in [math.pi * i / 16 for i in range(17)]] + [(x, .5, 11.6 * math.cos(t) * k_) for t in (math.pi, 0)] for x, k_ in curve([(120, .90), (124, 1), (220, .98), (318, .90), (324, .82)], 2)]), "G_RedWood", None, sharp=50)
    for t in (-1, 1): [w.add(sweep([(x, -13 - i * 4.4, t * (22.9 - i * .4 - max(0, x - 110) * .016)) for x in range(140, 291, 10)], .9, 5), "G_RedWoodInk") for i in range(5)]
    w.add(loft([oval(x, -88, h, z, 30, 2.35) for x, h, z in ((-389, 58.6, 19.0), (-393, 58.8, 19.2))]), "G_Brass", None, .4, 1, sharp=45); w.add(loft([oval(x, -88, h, z, 30, 2.35) for x, h, z in ((-393, 58.4, 19.0), (-396, 59, 19.6), (-414, 58, 19.4), (-419, 54, 16.6))]), "G_Rubber", None, .6, 1, sharp=60)
    for y in range(-128, -47, 9): w.add(box(1.2, 30, 2.6, 0, 0, 0), D, T(-419.2, y, 0) @ RY(90), .2)
    w.add(hull([(318, 38, 15.4, -32, 14, 14), (330, 37, 15.0, -31, 14, 14)], 6), "G_Brass", None, .8, 1, "G_Brass", sharp=50)
    w.add(sweep(cr([(322, -36, 0), (270, -58, -8), (170, -92, -14), (40, -122, -15), (-90, -132, -13), (-200, -122, -10), (-292, -84, -6)], 6), fil([(-1.2, -8), (1.2, -8), (1.2, 8), (-1.2, 8)], .5, 1), up=(0, 0, 1)), "G_LeatherEdge", None, sharp=50)
    return G.build()


NEW = {"sparrow": sparrow_new, "courier": courier_new, "doorman": doorman_new, "canal": canal_new}  # make_guns.py hangs each new piece on the node of the old one


# ------------------------------------------------------------------------------------------------ the Doorman
def doorman():
    """A double gun cut down to 40 cm: two hammers, two triggers, two shells."""
    G = Gun("Doorman"); b = G.part("body"); B, W, D = "G_Blued", "G_BluedWorn", 12.6
    b.add(hull([(-62, 24, 2, -30, 9, 7), (-48, 31, 9, -35, 11, 7), (-16, 40, 13, -38, 12, 8), (24, 46, 13, -39, 12, 8), (38, 47, 12, -39, 11, 8)], 6), B, None, .8, 1, W, sharp=40, limit=44)
    for s in (-1, 1):
        b.add(lathe(fil([(0, 0), (12.6, 0), (14, 7, 3), (14, 24), (0, 24)], 1.5, 3), 34), B, AX(14.6, 0, s * D), .5, 1, W, sharp=40); b.add(lathe([(0, 0), (1.7, 0), (1.7, .4), (0, .4)], 12), "G_Void", AX(38.5, 0, s * D))
        L = T(-14, -20, s * 21.0) @ flip(s); b.add(ext(fil([(-30, -8), (30, -13), (34, 0), (28, 10), (-22, 8), (-34, 2)], 5, 3), 1.6, -.8), "G_SteelWorn", L, .5, 1); [b.screw(2.0, L @ T(x, y, .8), W) for x, y in ((-24, 0), (26, -2))]
        for i in range(3 if s > 0 else 0): b.add(sweep([(x, -3 + i * 2.6 + 2.2 * math.sin(x * .16 + i), .95) for x in range(-18, 21, 3)], .35, 4), B, L)
    b.text("DOORMAN", 4.4, B, T(-14, -21.6, -21.9) @ RY(180), .2)
    guard_bow(b, [(40, -38), (41, -52), (33, -66), (14, -72), (-8, -70), (-24, -60), (-34, -36)], B, W, 11, 3); trigger(G, 12, -38, 24); x, y = -13, -38  # the finger lies on the front one
    b.add(sweep([(*q, 0) for q in cr([(x + 1, y + 4), (x - .5, y - 9), (x + .6, y - 17), (x + 5, y - 24)], 5)], fil([(-2.4, -3.8), (2.4, -3.8), (2.4, 3.8), (-2.4, 3.8)], 1.2, 2), up=(0, 0, 1), scale=lambda t: 1.12 - .36 * t), "G_Steel", None, sharp=50)
    lev = G.part("lever", (-4, 13, 0)); lev.add(ext(fil([(6, -5), (6, 5), (-26, 3.4), (-38, 5.4, 2), (-44, 0, 2), (-38, -5.4, 2), (-26, -3.4)], 2, 3), 3.4), "G_Steel", T(0, 12.4, 0) @ RX(-90), .8, 2)
    r = G.part("barrel", (36, -31, 0))
    for s in (-1, 1): tube(r, 39.4, 292, 13.6, 11.6, 9.3, B, W, 0, s * D, 80); r.add(torus(13.4, .7, -36, 5, 5), W, AX(39.4, 0, s * D))
    r.add(hull([(39.8, 20, 12, -13, 2, 2), (286, 15, 9.8, -11, 2, 2)], 3), B, None, .4, 1, W); r.add(hull([(39.6, 9, 15, 8, 1, 1), (290, 7, 13.2, 7, 1, 1)], 2), B, None, .4, 1, W)
    for i in range(40): r.add(box(.8, 6.4, .3, 46 + i * 4.6, 0, 0), W, T(0, 14.9 - i * .034, 0) @ RX(-90), noback=True)
    r.add(ext(fil([(40, -10), (62, -10), (60, -30, 4), (46, -33, 4), (40, -28)], 1.5, 2), 11, -5.5), "G_Steel", None, .8, 1)
    F = [oval(x, y, h, w, 34, 2.5) for x, y, h, w in curve([(64, -15, 13, 21), (72, -17.5, 16.5, 25), (110, -18.5, 18, 27.4), (150, -18, 17.4, 26.6), (182, -16, 15, 24), (196, -13, 11, 20)], 4)]; r.add(loft(F), "G_Walnut", None, sharp=60)
    for s in (-1, 1): [r.add(sweep([(x, y - i * 5.2, s * (27.6 - abs(i) * .4 - .0011 * (x - 126) ** 2)) for x in range(92, 165, 6)], .7, 5), "G_Walnut") for i in range(3) for y in (-13,)]
    r.screw(3.4, T(130, -36.6, 0) @ RX(90), "G_Steel"); r.text("MERIDIAN ARMS", 2.6, W, T(236, 2, -24.0) @ RY(180), .2)
    s = G.part("sight", (0, 14, 0), "barrel"); f = G.part("front", (0, 14, 0), "barrel"); f.add(ball(2.3, 14, 9), "G_Brass", T(284, 15.6, 0)); f.add(lathe([(0, 0), (2.6, 0), (1.8, 1.8), (0, 1.8)], 14), W, T(284, 13, 0) @ RX(-90))  # the bead is a piece of its own: it moves with the end of the barrels
    notch = (box(10, 3.2, 8, 0, 0, 0), T(54, 16.2, 0) @ RX(-90)); s.add(hull([(49, 13, 17.6, 13.4, 1, .5), (59, 13, 17.0, 13.4, 1, .5)], 2), B, None, .5, 1, W, cuts=[notch], cutmat="G_SteelDark")
    m, lo = G.part("magazine", (40, 0, 0), "barrel"), G.part("loader")
    for z in (-D, D): shell12(m, AX(38.9, 0, z), True); shell12(lo, AX(0, 0, z))
    h = G.part("action", (-12, 4, 0))
    for z in (-D, D): h.add(ext(fil([(-18, -8), (-6, -8), (-3, 6, 3), (-9, 15, 3), (-20, 22, 3), (-33, 25, 2), (-34, 21, 2), (-26, 16, 4), (-20, 6, 4)], 1.5, 3), 7.4, -3.7), "G_Steel", T(-4, 0, z), .8, 2); h.add(lathe([(0, 0), (4.4, 0), (4.4, 2), (0, 2.4)], 16), W, T(-16, 0, z + math.copysign(3.6, z)) @ flip(z))
    g_ = G.part("grip"); S = curve([(-48, 0, 13, 19), (-60, -16, 14.4, 21), (-70, -34, 14.6, 20.6), (-79, -54, 15, 20.6), (-88, -76, 16, 22), (-96, -98, 17.6, 25), (-101, -111, 18, 26.5), (-104, -119, 16.6, 25), (-105, -122, 12, 19)], 4); e = lambda t, p: math.copysign(abs(t) ** .88, t) * p
    g_.add(loft([[(x + e(math.cos(TAU * i / 30), d), y + .42 * math.cos(TAU * i / 30) * d, e(math.sin(TAU * i / 30), w)) for i in range(30)] for x, y, w, d in S]), "G_Walnut", None, sharp=60)
    g_.add(lathe(fil([(0, 0), (6, 0), (6, 1.6), (0, 2)], .5, 1), 20), "G_BrassOld", T(-105, -121.6, 0) @ RZ(22) @ RX(90)); g_.screw(2.8, T(-52, -22, 14.0), "G_Steel")
    for t in range(9): y = -40 - t * 2.4; g_.add(torus(21.6, 1.3, 40, 6), "G_LeatherEdge", T(-72.6 - t * 1.05, y, 0) @ RZ(22.8) @ RX(90) @ SC(1.04, 15.3 / 21.6, 1))  # wound with a strip of leather
    G.sock = dict(muzzle=(292, 0, 0), eject=(39, 0, 0), sight=(284, 17.4, 0), rear=(54, 17.4, 0), eye=-385); G.hold, G.moves = doorman_hold, doorman_moves
    return G.build()


# ------------------------------------------------------------------------------------------------ the Canal
def canal():
    """Light carbine, 88 cm: walnut to the end, a box of fifteen, a round peep sight between ears."""
    G = Gun("Canal"); b = G.part("body"); P, W = "G_Park", "G_ParkWorn"
    race = (hull([(-70, 18, 9, -9, 8, 8), (108, 18, 9, -9, 8, 8)], 5), None); port = (hull([(-4, 36, 18, -5, 3, 3), (58, 36, 18, -5, 3, 3)], 3), T(0, 1, 17))
    b.add(hull([(-98, 22, 8, -14, 8, 4), (-90, 29, 14, -17, 12, 4), (108, 29, 14, -17, 12, 4), (116, 25, 12, -15, 11, 4)], 6), P, None, .6, 1, W, cuts=[race, port], cutmat="G_SteelDark", sharp=34, limit=40)
    b.text("CANAL", 4.6, W, T(30, -4, -14.7) @ RY(180), .25); b.text("MERIDIAN ARMS   .30 SHORT", 2.1, W, T(30, -9.6, -14.7) @ RY(180), .2)
    b.add(hull([(-56, 17, -46, -51, 2, 2), (100, 17, -46, -51, 2, 2)], 3), P, None, .6, 1, W); guard_bow(b, [(22, -50), (22, -62), (14, -75), (-2, -79), (-20, -78), (-34, -69), (-44, -51)], P, W, 10, 3); trigger(G, -7, -49, 23)
    b.add(hull([(40, 23, -44, -58, 3, 3), (92, 23, -44, -58, 3, 3)], 3), P, None, .8, 1, W); b.add(lathe(fil([(0, 0), (3.6, 0), (3.6, 5), (0, 5.6)], .5, 1), 14), "G_Steel", T(33, -54, 9) @ T(), .2)
    r = G.part("barrel"); tube(r, 112, 494, 10.2, 7.6, 3.9, P, W, deep=90); r.add(lathe(fil([(7.6, 0), (11.4, 0), (11.4, 26), (10, 28), (7.6, 28)], 1, 2), 28, True), P, AX(462), .4, 1, W); [r.add(torus(11.3, .7, 28, 5, 5 + i * 5), W, AX(462)) for i in range(4)]
    r.add(lathe([(0, 0), (5.8, 0), (5.8, 74), (4.6, 78), (0, 78)], 20), P, AX(330, -13.5), .3, 1, W); r.add(hull([(390, 15, 6, -21, 4, 5), (404, 15, 6, -21, 4, 5)], 4), P, None, .8, 1, W)
    s = G.part("sight")
    for x, h in ((446, 30), (-78, 30)):
        s.add(hull([(x - 9, 15, 13, 5, 2, 2), (x + 9, 15, 13, 5, 2, 2)], 3) if x > 0 else hull([(x - 9, 20, 18, 11, 1, 1), (x + 9, 20, 18, 11, 1, 1)], 2), P, None, .5, 1, W)
        for t in (-1, 1): s.add(ext(fil([(-6, 10), (6, 10), (4.4, 35, 3), (0, 44, 3), (-4.4, 35, 3)], 1, 3), 2.2, -1.1), P, T(x, 0, t * 7.6) @ RX(-t * 6), .4, 1, W)
    s.add(lathe([(0, 0), (1.5, 0), (1.0, 24.4), (0, 24.8)], 10), "G_Steel", T(446, 12, 0) @ RX(-90)); s.add(torus(5.6, 1.2, 28, 7), "G_Steel", AX(-78, 36.6)); s.add(box(4, 2.6, 15, 0, 0, 0), "G_Steel", T(-78, 17.6, 0) @ RX(-90)); s.add(lathe([(0, 0), (4, 0), (4, 3), (0, 3.4)], 16), "G_Steel", T(-78, 14.6, 10))
    k = G.part("action"); k.add(lathe(fil([(0, 0), (8.4, 0), (8.4, 84), (6, 88), (0, 88)], .6, 1), 26), "G_Steel", AX(-28), .3, 1); k.add(hull([(30, 5, 6, -6, 1.5, 1.5), (120, 4, 3, -6, 1.5, 1.5)], 2), "G_Steel", T(0, -3, 16.4), .5, 1, "G_SteelWorn")
    k.add(sweep(cr([(44, 0, 14), (43, 0, 22), (39, 1, 31), (34, 2, 37)], 5), 4.4, 12, scale=lambda t: 1.1 - .2 * t), "G_Steel"); k.add(lathe(fil([(0, 0), (6.4, 0), (7.6, 5), (6, 11), (0, 12)], 2, 3), 20), "G_Steel", T(35.6, 1.6, 34) @ RY(-24), sharp=60)
    m = G.part("magazine", (66, -48, 0)); q = curve([(66, -26), (66.4, -52), (67.6, -88), (69.6, -124)], 3); m.add(loft([[(x + u, y + u * .04, z) for u, z in fil([(-20, -9), (20, -9), (20, 9), (-20, 9)], 3, 3)] for x, y in q]), P, None, .5, 1, W, sharp=40)
    m.add(loft([[(x + u, y + u * .04, z) for u, z in fil([(-22, -10.6), (22, -10.6), (22, 10.6), (-22, 10.6)], 3, 3)] for x, y in ((69.5, -122), (69.9, -128))]), P, None, .8, 1, W); cartridge(m, AX(50, -22, 3), 4.6, 32, 9)
    for t in (-1, 1): [m.add(sweep([(66 + u + .00022 * (y + 40) ** 2, y, t * 9) for y in (-64, -78, -92, -106, -116)], 1.4, 6), W) for u in (-9, 9)]
    w = G.part("stock"); wood = stock(CANAL_WOOD)
    ch = (hull([(-104, 30.4, 60, -17.6, 1, 6), (116, 30.4, 60, -17.6, 1, 6)], 4), None); ch2 = (hull([(100, 23, 60, -9, 1, 10), (420, 23, 60, -9, 1, 10)], 5), None); hole = (hull([(44, 20.6, -20, -90, 2, 2), (88, 20.6, -20, -90, 2, 2)], 2), None); slit = (hull([(-318, 90, -72, -84, 5, 5), (-268, 90, -70, -82, 5, 5)], 3), None)
    w.add(wood, "G_Walnut", None, cuts=[ch, ch2, hole, slit], cutmat="G_Walnut", sharp=40)
    w.add(loft([[(x, .5 + 13.4 * math.sin(t) * k, 16.4 * math.cos(t) * k) for t in [math.pi * i / 16 for i in range(17)]] + [(x, .5, 11.6 * math.cos(t) * k) for t in (math.pi, 0)] for x, k in curve([(120, .90), (124, 1), (220, .98), (318, .90), (324, .82)], 2)]), "G_Walnut", None, sharp=50)
    for t in (-1, 1): [w.add(sweep([(x, -15 - i * 5.4, t * (22.9 - i * .5 - max(0, x - 110) * .016)) for x in range(150, 281, 13)], .9, 5), "G_Walnut") for i in range(3)]
    w.add(loft([oval(x, -88, h, z, 30, 2.35) for x, h, z in ((-390, 58.4, 18.8), (-397, 58.6, 19), (-399, 56, 17))]), "G_Steel", None, .6, 1, sharp=45); w.add(hull([(318, 38, 15.4, -32, 14, 14), (330, 37, 15.0, -31, 14, 14)], 6), P, None, .8, 1, W, sharp=50)
    w.add(sweep(cr([(322, -36, 0), (270, -58, -8), (170, -92, -14), (40, -122, -15), (-90, -132, -13), (-200, -122, -10), (-292, -84, -6)], 6), fil([(-1.2, -8), (1.2, -8), (1.2, 8), (-1.2, 8)], .5, 1), up=(0, 0, 1)), "A_CanvasDark", None, sharp=50)
    cartridge(G.part("shell"), AX(0), 4.6, 32, 0)
    G.sock = dict(muzzle=(494, 0, 0), eject=(27, 8, 15), sight=(446, 36.6, 0), rear=(-78, 36.6, 0), eye=-92); G.hold, G.moves = canal_hold, canal_moves
    return G.build()


# ------------------------------------------------------------------------------------------------ hands
def pistol_hold(to, trig, thumb):
    def hold(right, left): return {"r": right((.97, -.24, 0), (.24, .97, 0), (58, 34, -13), to, trig, thumb, way=(.90, -.22, .36), th=(44, 2, 0, 12, 12))}
    return hold


def doorman_hold(right, left): return {"r": right((.94, -.34, 0), (.34, .94, 0), (58, 34, -13), (-88, -38, 0), (17, -52, 0), (-46, -30, -19), way=(.90, -.22, .36), th=(44, 2, 0, 12, 12), index=(4, 40, 24, 2)), "l": left((.40, .10, .90), (.05, -1, .10), (74, 0, -15), (128, -37, 0), (146, -12, -28))}


def canal_hold(right, left): return {"r": right((.94, -.30, .10), (.30, .95, 0), (58, 34, -13), (-113, -17, 3), (-3, -61, 0), (-78, -26, -18), way=(.93, -.12, .30), top=-14), "l": left((.40, .10, .90), (.05, -1, .10), (74, 0, -15), (222, -39, 0), (242, -14, -20))}


a.HIP.update(sparrow=((392, -92, 92), (-2.0, 3.0, 2)), courier=((388, -98, 98), (-2.0, 3.0, 2)), doorman=((352, -124, 104), (-3.0, 1.5, 4)), canal=((348, -140, 108), (-2.5, 1.0, 4)))


# ------------------------------------------------------------------------------------------------ what each one does
def shots(H, long=.34):
    r = ("gun",) + H["r"][1:]; press = ("gun", H["r"][1], {**H["r"][2], "index": tuple(p + q for p, q in zip(H["r"][2]["index"], (3, 8, 6, 0)))}); return r, [(0, r), (.03, press), (.14, r)], {"trigger": [(0, Z), (.03, (0, 0, 0, 0, -16, 0)), (.12, Z)]}


def pistol_moves(T0, kick, heavy):
    """The empty box drops by itself, the left hand brings a full one with the palm under it; an empty pistol waits with its slide open."""
    def moves(name, G, H, l):
        r, pull, trig = shots(H); C = {}; d, f = -G.back, G.fall; k, up, _ = kick; back = (d, 0, 0, 0, 0, 0); ham = {"hammer": [(0, Z), (.012, (0, 0, 0, 0, -46, 0)), (.04, Z)]} if "hammer" in G.parts else {}
        C["fire"] = Clip(.30, [(0, Z), (.030, (-22 * heavy, 11 * heavy, 1.5, .6, up * .85, -2 * heavy)), (.075, (-15 * heavy, 13 * heavy, 1.5, .5, up, -1.6 * heavy)), (.17, (-3, 2, 0, .1, .8, 0)), (.30, Z)], {**trig, **ham, "action": [(0, Z), (.022, back), (.040, back), (.085, Z), (.30, Z)]}, pull, [(0, l)], events={"shot": 0, "eject": .025})
        C["dry"] = Clip(.26, [(0, Z), (.05, (0, -2, 0, 0, -1.2, 0)), (.26, Z)], {**trig, **({"hammer": [(0, Z), (.05, (0, 0, 0, 0, -46, 0)), (.26, Z)]} if ham else {})}, pull, [(0, l)], events={"click": .05})
        mh = Holder([G.obj["magazine"]]); x, y = G.mag; MH = free((x, y - 2, -2), (.50, .26, .83), (.10, -.95, -.28), (80, 6, -17)); MH = mh.seat(MH, REST, 1); mq = mh.close(MH, curl(.14), 1, start={n: (10, 12, 8) for n in FING}); mq["thumb"] = (6, 16, 2, 10, 8); mq, _ = mh.reach(MH, mq, "thumb", (x - 4, y + 16, -8), 1, home=mq["thumb"]); mg = ("magazine", MH, mq)
        tl, tl2, low = (-46, 34, -58, 8, 26, 24), (-44, 42, -58, 8, 31, 27), (40, -430, -170, 30, 0, 24); at = lambda q, *more: (f.x * q, f.y * q, 0, *(more or (0, 0, 0)))
        def one(empty):
            L = T0 + (.35 if empty else 0); s = T0 - 1.5; keys = [(0, Z), (.18, tl), (.30, tl), (.36, tuple(p + q for p, q in zip(tl, (0, -5, 0, 0, -3, 0)))), (.52, tl), (.98 + s, tl), (1.06 + s, tl2), (1.16 + s, tl)] + ([(1.36 + s, (-18, 8, -20, 3, 9, 8)), (1.42 + s, (-14, 4, -16, 3, 5, 6)), (L, Z)] if empty else [(1.38 + s, (0, 2, -2, 0, 1, 0)), (L, Z)])
            P = {"magazine": [(0, Z), (.24, Z), (.32, at(38)), (.44, at(300, 0, -20, 10)), (.52, low), (.62 + s, low), (.92 + s, at(74, 0, 4, 0)), (1.00 + s, at(22)), (1.06 + s, Z), (L, Z)]}
            if empty: P["action"] = [(0, back), (1.37 + s, back), (1.41 + s, Z), (L, Z)]
            return Clip(L, keys, P, [(0, r)] + ([(1.30 + s, r), (1.37 + s, ("gun", H["r"][1], {**H["r"][2], "thumb": tuple(p + q for p, q in zip(H["r"][2]["thumb"], (6, -4, 8, 10, 8)))})), (1.50 + s, r), (L, r)] if empty else []), [(0, OUT_L), (.52, OUT_L), (.62 + s, mg), (1.10 + s, mg), (1.34 + s, OUT_L), (L, OUT_L)], events={"out": .28, "in": 1.05 + s, **({"bolt": 1.40 + s} if empty else {}), "ready": L - .15})
        C["reload"], C["reload_empty"] = one(False), one(True); return C
    return moves


def doorman_moves(name, G, H, l):
    r, pull, trig = shots(H); C = {}; bl = ("barrel",) + l[1:]; ham = lambda *k: [(t, (0, 0, 0, 0, q, 0)) for t, q in k]
    C["fire"] = Clip(.46, [(0, Z), (.035, (-52, 22, 3, 1.2, 9.5, -4)), (.10, (-42, 26, 3, 1.0, 10.5, -4)), (.24, (-10, 5, 0, .3, 2.4, -1)), (.46, Z)], {**trig, "action": ham((0, 0), (.012, -38), (.26, -38), (.36, 0), (.46, 0))}, pull, [(0, l)], events={"shot": 0})
    C["dry"] = Clip(.26, [(0, Z), (.05, (0, -2, 0, 0, -1.2, 0)), (.26, Z)], {**trig, "action": ham((0, 0), (.04, -38), (.16, -38), (.26, 0))}, pull, [(0, l)], events={"click": .04})
    sh = Holder([G.obj["loader"]]); SH = put_hand((.52, .74, .42), (-.40, -.22, .89), (118, 2, -21), (26, -13, 0)); q = sh.close(SH, curl(.2), 1, ("index", "middle", "ring"), start=dict(index=(10, 14, 8), middle=(12, 16, 8), ring=(14, 18, 10))); q = {**q, "thumb": (40, 0, 4, 22, 14)}; q, _ = sh.reach(SH, q, "thumb", (20, 6, -21), 1, home=q["thumb"])
    # the arm comes up from below and stays out of the picture
    low = ("view", free((150, -440, -150), (.8, .3, .3), (-.3, -.6, -.6)), q); held = ("loader", SH, q); push = ("loader", SH, {**q, "index": (26, 26, 14, 2), "thumb": (28, 8, 4, 8, 4)}); T0 = 2.4; open_ = (0, 0, 0, 0, -37, 0)
    tl, up, dn = (-34, 26, -30, 8, 14, 16), (-40, 40, -34, 8, 32, 14), (-10, -8, -34, 9, 12, 20)
    C["reload"] = C["reload_empty"] = Clip(T0, [(0, Z), (.18, tl), (.36, (-34, 18, -30, 8, 18, 16)), (.52, up), (.66, up), (.92, dn), (1.46, dn), (1.54, (-6, -6, -34, 9, 13, 20)), (1.86, (-34, 26, -30, 8, 10, 14)), (1.98, (-28, 34, -24, 6, 6, 8)), (2.10, (-6, 0, -6, 1, -2, 2)), (T0, Z)],
        {"lever": [(0, Z), (.10, Z), (.18, (0, 0, 0, 26, 0, 0)), (1.90, (0, 0, 0, 26, 0, 0)), (1.98, Z), (T0, Z)], "barrel": [(0, Z), (.17, Z), (.36, open_), (1.72, open_), (1.95, Z), (T0, Z)], "magazine": [(0, Z), (.38, Z), (.46, (-34, 0, 0, 0, 0, 0)), (.56, (-120, 12, 0, 0, -20, 0)), (.72, (-250, -340, 40, 0, -120, 0)), (.76, GONE), (1.50, GONE), (1.52, Z), (T0, Z)], "action": ham((0, 0), (T0, 0))},
        [(0, r)], [(0, l), (.10, bl), (.40, bl), (.74, low), (.86, low), (1.22, held), (1.42, held), (1.50, push), (1.76, bl), (1.96, bl), (2.0, l), (T0, l)],
        {"loader": [(0, "view", LOST), (.73, "view", LOST), (.74, "view", low[1] @ SH.inverted()), (.86, "view", low[1] @ SH.inverted()), (1.22, "barrel", T(-42, 3, 0) @ RZ(3)), (1.32, "barrel", T(-22, 0, 0)), (1.50, "barrel", T(38.9, 0, 0)), (1.52, "view", LOST), (T0, "view", LOST)]}, events={"open": .30, "eject": .42, "insert": 1.50, "close": 1.94, "ready": 2.2})
    return C


def canal_moves(name, G, H, l):
    r, pull, trig = shots(H); C = {}; back = (-56, 0, 0, 0, 0, 0)
    C["fire"] = Clip(.24, [(0, Z), (.026, (-22, 5.5, 1.5, .6, 2.6, -1.6)), (.07, (-13, 5, 1, .4, 2.0, -1)), (.14, (-3, 1, 0, .1, .3, 0)), (.24, Z)], {**trig, "action": [(0, Z), (.026, back), (.042, back), (.095, Z), (.24, Z)]}, pull, [(0, l)], events={"shot": 0, "eject": .03})
    C["dry"] = Clip(.26, [(0, Z), (.05, (0, -2, 0, 0, -1, 0)), (.26, Z)], trig, pull, [(0, l)], events={"click": .05})
    mh = Holder([G.obj["magazine"]]); MH = free((66, -104, -8), (.55, .48, .70), (.35, -.50, -.79), (80, 4, -16)); MH = mh.seat(MH, REST, 1); mq = mh.close(MH, curl(.15), 1, start={k: (14, 14, 8) for k in FING}); mq["thumb"] = (4, 16, 2, 8, 6); mq, _ = mh.reach(MH, mq, "thumb", (56, -84, -9), 1, home=mq["thumb"]); mg = ("magazine", MH, mq)
    BH = free((36, 0, 46), (.55, .45, -.70), (.50, .35, .79), (116, 14, -18)); bk = ("action", BH, curl(.48, th=(36, -4, 4, 24, 18))); tl = (-34, 26, -36, 9, 14, 24); gone = (0, -420, -140, 24, 0, 12)
    def one(empty):
        L = 2.1 if not empty else 2.75; keys = [(0, Z), (.20, tl), (.38, (-34, 19, -36, 9, 10, 24)), (.74, tl), (1.12, (-32, 32, -36, 10, 17, 26)), (1.24, (-32, 42, -36, 10, 21, 27)), (1.38, tl)] + ([(1.66, (-18, 4, -14, 6, 2, -14)), (1.96, (-32, 1, -14, 7, 0, -20)), (2.18, (-8, 2, -10, 3, 0, -10)), (2.5, (0, 1, 0, 0, .4, 0)), (L, Z)] if empty else [(1.72, (0, 4, -4, 2, 2, 2)), (1.92, (0, -2, 0, 0, -.5, 0)), (L, Z)])
        P = {"magazine": [(0, Z), (.28, Z), (.42, (-1, -76, -4, 0, -5, 0)), (.66, gone), (.78, gone), (1.08, (-1, -78, -4, 0, -4, 0)), (1.16, (-1, -34, 0, 0, -2, 0)), (1.24, Z), (L, Z)]}
        if empty: P["action"] = [(0, Z), (1.78, Z), (1.94, back), (1.98, back), (2.03, Z), (L, Z)]
        return Clip(L, keys, P, [(0, r)] + ([(1.44, r), (1.70, bk), (1.98, bk), (2.28, r), (L, r)] if empty else []), [(0, l), (.24, mg), (1.34, mg), (1.74, l), (L, l)], events={"out": .34, "in": 1.22, **({"bolt": 1.94} if empty else {}), "ready": L - .18})
    C["reload"], C["reload_empty"] = one(False), one(True); return C


GUNS = (("sparrow", sparrow), ("courier", courier), ("doorman", doorman), ("canal", canal))
