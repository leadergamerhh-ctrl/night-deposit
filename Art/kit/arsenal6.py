"""The last three of the ten guns: Stevedore, Ridgeback, Foundry. Drawn as those of arsenal2.py: millimetres, x to the muzzle, y up, z right, bore on y 0, trigger near x 0.
Five pieces each that can be changed later, a node of its own for each. Shapes and names are our own; nothing here copies a maker.
Stevedore: an automatic shotgun fed from a small wooden cargo crate, pulled back by a cargo hook. Ridgeback: a hunting rifle for one cartridge, opened with a lever, a tall ladder sight on its neck. Foundry: a cast automatic rifle with the ribs of a radiator round its barrel."""
import math
from mathutils import Vector as V
from kit import arsenal as a
from kit.arsenal import AX, FING, Clip, Gun, Holder, OUT_L, REST, cartridge, case, curl, curve, free, guard_bow, hull, oval, put_hand, shell12, stock, trigger
from kit.arsenal2 import GONE, LOST, Z, flip, panel, shots, tube
from kit.arsenal3 import D, K, P, W
from kit.gadgets import RX, RY, RZ, SC, T, TAU, ball, box, circ, cr, ext, fil, lathe, loft, rect, sweep, torus
from nr_mesh import MATS

MATS.update({"G_Cast": (None, (.066, .060, .055), .66, .9, 0), "G_CastWorn": (None, (.24, .215, .19), .44, 1, 0), "G_Ember": (None, (.34, .045, .018), .45, 0, 0), "G_Elk": (None, (.40, .36, .28), .26, 1, 0)})
PIECES = {"stevedore": ("barrel", "sight", "magazine", "stock", "action"), "ridgeback": ("barrel", "sight", "magazine", "stock", "action"), "foundry": ("barrel", "sight", "magazine", "stock", "action")}
WRIST = [(-188, -20, -89, 19), (-165, -20, -85, 17.8), (-150, -21, -86, 16.8), (-134, -22, -86, 16.2), (-116, -19, -77, 16), (-98, -15, -64, 16.4), (-80, -9, -52, 17.6), (-55, -7, -48, 19.6)]   # the neck of the Canal: the right hand knows it


# ------------------------------------------------------------------------------------------------ the Stevedore
def stevedore():
    """Automatic shotgun, 90 cm and heavy: eight shells in a crate of pale boards with iron bands, a cargo hook to cock it, rope round the forearm."""
    G = Gun("Stevedore"); b = G.part("body"); race = (hull([(-70, 24, 12, -12, 9, 9), (134, 24, 12, -12, 9, 9)], 5), None); port = (hull([(14, 40, 15, -9, 4, 4), (92, 40, 15, -9, 4, 4)], 4), T(0, 1, 20))
    b.add(hull([(-98, 24, 9, -18, 9, 4), (-88, 33, 17, -24, 14, 4), (120, 34, 18, -24, 15, 4), (134, 31, 16, -22, 14, 4)], 6), P, None, .8, 2, W, cuts=[race, port], cutmat=D, sharp=34, limit=40)
    b.text("STEVEDORE", 7.0, W, T(28, -3, -17.05) @ RY(180), .25, sx=.95); b.text("MERIDIAN ARMS   12", 2.8, W, T(28, -13, -17.05) @ RY(180), .2)
    for s in (-1, 1): [b.rivet(2.6, T(x, 9.5, s * 16.6) @ flip(s), W) for x in (-78, 104, 118)]; b.screw(3.2, T(-62, -14, s * 16.7) @ flip(s), W)
    b.add(hull([(-56, 20, -44, -51, 2, 2), (26, 20, -44, -51, 2, 2)], 3), P, None, .6, 1, W); b.add(hull([(24, 34, -20, -45, 3, 3), (30, 52, -22, -47, 4, 4), (112, 52, -22, -47, 4, 4), (118, 34, -20, -45, 3, 3)], 4), P, None, 1, 2, W)   # the collar the crate goes into
    guard_bow(b, [(24, -50), (24, -63), (15, -76), (-2, -80), (-20, -79), (-34, -70), (-44, -51)], P, W, 11, 3.4); trigger(G, -7, -49, 24)
    # a fat barrel, rings at the muzzle
    r = G.part("barrel"); tube(r, 130, 462, 15.2, 12.8, 9.2, P, W, deep=90); r.add(lathe(fil([(12, 0), (17, 0), (17, 30), (12, 30)], 1.4, 2), 40, True), P, AX(428), .4, 1, W); [r.add(lathe(fil([(16, 0), (18.4, 0), (18.4, 3.2), (16, 3.2)], .7, 2), 40, True), W, AX(431 + i * 8.4)) for i in range(3)]
    r.add(lathe(fil([(0, 0), (9.5, 0), (9.5, 66), (7, 70), (0, 70)], .8, 2), 30), P, AX(318, -25), .4, 1, W); r.add(hull([(372, 20, 8, -35, 6, 9), (386, 20, 8, -35, 6, 9)], 5), P, None, .9, 2, W)
    # the crate
    m = G.part("magazine", (71, -46, 0)); x0, x1, y0, y1, h = 33, 109, -47, -146, 23
    m.add(box(x1 - x0 - 6, 2 * h - 6, y0 - y1 - 4, 0, 0, 0), "G_PaleWoodInk", T((x0 + x1) / 2, y1 + 2, 0) @ RX(-90)); m.add(hull([(40, 26, -24, -50, 2, 2), (102, 26, -24, -50, 2, 2)], 2), D, None, .6, 1, W)
    n = 4; w = (y0 - y1) / n
    for i in range(n):
        y = y1 + w * i + .7
        for s in (-1, 1):
            m.add(hull([(x0, 5, y + w - 1.5, y, .8, .8), (x1, 5, y + w - 1.5, y, .8, .8)], 2), "G_PaleWood", T(0, 0, s * (h - 2.5)), .5, 1); m.add(sweep([(x0 + 4, y + w * (.3 + .1 * i), s * (h + .05)), (x0 + 30, y + w * (.42 - .05 * i), s * (h + .05)), (x1 - 4, y + w * .36, s * (h + .05))], .32, 4), "G_PaleWoodInk")
            m.add(box(5, 2 * h - 10.4, w - 1.5, 0, 0, 0), "G_PaleWood", T(x0 + 2.5 if s < 0 else x1 - 2.5, y, 0) @ RX(-90), .5, 1)
    for x in (x0 + 9, x1 - 9):
        for s in (-1, 1): m.add(box(9, 1.5, y0 - y1 + 1, 0, 0, 0), D, T(x, y1 - .5, s * (h + .6)) @ RX(-90), .4, 1, W); [m.rivet(1.7, T(x, y1 + w * (i + .5), s * (h + 1.3)) @ flip(s), W) for i in range(n)]
        m.add(box(9, 2 * h + 2.6, 2, 0, 0, 0), D, T(x, y1 - 1.8, 0) @ RX(-90), .4, 1, W)
    for s in (-1, 1): m.text("12", 21, "G_PaleWoodInk", T((x0 + x1) / 2, -100, s * (h + .05)) @ flip(s), .12, ink=True); m.text("PIER 9", 8.0, "G_Ember", T((x0 + x1) / 2, -126, s * (h + .05)) @ flip(s), .12, ink=True)
    shell12(m, AX(40, -19))
    # a cargo hook on the bolt
    k = G.part("action"); k.add(lathe(fil([(0, 0), (11, 0), (11, 96), (8, 100), (0, 100)], .7, 2), 32), "G_Steel", AX(-4), .4, 1); k.add(lathe([(0, 9), (4, 9), (4, 25), (0, 25)], 18), "G_Steel", T(28, 2, 0))
    k.add(sweep(cr([(28, 2, 23), (29, 3, 33), (22, 5, 44), (8, 6, 49), (-7, 6, 44), (-12, 5, 33), (-7, 4, 26)], 6), 3.9, 14, scale=lambda t: 1.1 - .72 * max(0, t - .55) / .45), "G_Steel", None, sharp=60); k.add(torus(4.9, 1.2, 24, 7), W, T(28, 2, 22))
    # sights: a brass ball on a rib, a wide notch
    s = G.part("sight", (0, 18, 0)); s.add(ext(fil([(-40, 16), (128, 16), (128, 21.5, 2), (-40, 21.5, 2)], .8, 2), 9, -4.5), P, None, .5, 1, W); [s.add(box(1.2, 7, .4, 0, 0, 0), D, T(-22 + i * 5, 21.4, 0) @ RX(-90)) for i in range(29)]
    f = G.part("front", (0, 18, 0)); f.add(hull([(434, 10, 23, 16, 2, 2), (456, 10, 21, 16, 2, 2)], 3), P, None, .5, 1, W); f.add(lathe([(0, 0), (1.9, 0), (1.3, 14), (0, 14)], 12), D, T(447, 21.5, 0) @ RX(-90)); f.add(ball(2.7, 18, 12), "G_Brass", T(447, 37, 0))
    s.add(ext(fil([(-11, 0), (11, 0), (11, 19.5, 2.5), (-11, 19.5, 2.5)], .8, 2), 3.6, -1.8), D, T(-52, 17, 0) @ RY(90), .3, 1, W, cuts=[(lathe([(0, -5), (4.6, -5), (4.6, 5), (0, 5)], 26), T(-52, 37, 0) @ RY(90)), (box(10, 9.2, 8, 0, 0, 0), T(-52, 37, 0) @ RX(-90))], cutmat="G_Void"); [s.add(ball(1.3, 12, 8), "G_White", T(-54, 32, t * 7.4)) for t in (-1, 1)]
    # stock and forearm, rope round it
    w_ = G.part("stock"); wood = stock([(-384, -34, -158, 20.6), (-352, -30, -150, 22), (-288, -26, -127, 22.4), (-225, -23, -104, 21.2), *WRIST, (-20, -12, -50, 20), (22, -14, -46, 17)])
    w_.add(wood, "G_Walnut", None, cuts=[(hull([(-104, 34.4, 60, -23, 1, 5), (40, 34.4, 60, -23, 1, 5)], 4), None), (hull([(-46, 20.6, -30, -90, 2, 2), (26, 20.6, -30, -90, 2, 2)], 2), None)], cutmat="G_Walnut", sharp=40)
    w_.add(loft([oval(x, y, hh, hw, 32, 2.5) for x, y, hh, hw in curve([(122, -25, 17, 18), (128, -26, 21, 22.6), (176, -27, 21.8, 23.4), (236, -27, 21.5, 23), (292, -26, 19.5, 21), (312, -25, 16, 18)], 4)]), "G_Walnut", None, cuts=[(hull([(110, 33, 40, -9, 1, 9), (330, 31, 40, -9, 1, 9)], 5), None)], cutmat="G_Walnut", sharp=46)
    for i in range(5): w_.add(sweep([(150 + i * 5.2 + 1.4 * math.sin(t), -27 + 23.6 * math.sin(t), 25.2 * math.cos(t)) for t in [math.pi * (-1.0 + 1.0 * j / 22) for j in range(23)]], 2.6, 8), "G_PaleWood", None, sharp=70)
    w_.add(loft([oval(x, -96, hh, hw, 30, 2.35) for x, hh, hw in ((-382, 62.4, 20.8), (-396, 62.8, 21), (-400, 60, 19))]), "G_Rubber", None, .6, 1, sharp=45)
    shell12(G.part("shell"), AX(0), True)
    G.sock = dict(muzzle=(462, 0, 0), eject=(50, 8, 18), sight=(447, 37, 0), rear=(-52, 37, 0), eye=-78); G.hold, G.moves = stevedore_hold, stevedore_moves
    return G.build()


# ------------------------------------------------------------------------------------------------ the Ridgeback
def ridgeback():
    """Hunting rifle, 108 cm, for one long cartridge: eight-sided barrel, a grey case with an elk, a lever that drops the block, a ladder sight on the neck."""
    G = Gun("Ridgeback"); b = G.part("body"); hole = (hull([(-22, 21, 40, -62, 2, 2), (8, 21, 40, -62, 2, 2)], 2), None); tray = (lathe([(0, -60), (7.4, -60), (7.4, 0), (0, 0)], 24), AX(-10, 1.5)); roof = (hull([(-78, 14.8, 40, 1.5, 1, 1), (-10, 14.8, 40, 1.5, 1, 1)], 2), None)
    b.add(ext(fil([(56, -19, 4), (56, 13, 3), (14, 14, 3), (-14, 13, 2), (-34, 3, 14), (-60, -6, 12), (-92, -12, 3), (-92, -20, 3), (-62, -44, 10), (-20, -51, 4), (36, -49, 6)], 2, 4), 32, -16), "G_Steel", None, 2.0, 3, W, cuts=[hole, tray, roof], cutmat=D, limit=44)
    for s in (-1, 1):
        b.add(sweep([(x, y, s * 16.1) for x, y in fil([(50, -16), (50, 8), (14, 9), (-12, 8), (-32, -2), (-58, -11), (-60, -38), (-20, -45), (34, -43)], 5, 4)], .6, 5, closed=True), "G_Brass"); b.screw(3.4, T(38, -6, s * 16.2) @ flip(s), W); b.screw(3.0, T(-50, -28, s * 16.2) @ flip(s), W)
        elk = [(-24, -36), (-20, -24), (-22, -14), (-16, -10), (-12, -4), (-15, 4), (-11, 1), (-10, 6), (-8, 1), (-3, 5), (-6, -2), (-3, -5), (2, -7), (1, -10), (-5, -12), (-4, -18), (10, -18), (18, -16), (20, -20), (17, -24), (18, -37), (15, -37), (13, -27), (-4, -28), (-8, -37), (-12, -37), (-12, -28), (-17, -37), (-20, -37)]
        b.add(ext([(x * .78 + 8, y * .78 - 6) for x, y in elk], .8, 0), "G_Elk", T(0, 0, s * 15.8) @ flip(s), 0, 1)
    b.add(torus(9.4, 1.0, 30, 6, 0), "G_Brass", AX(56.5))
    guard_bow(b, [(-4, -49), (-6, -56), (-14, -57), (-20, -50)], "G_Steel", W, 7, 2.4); trigger(G, -7, -45, 24)
    # eight sides, then round
    r = G.part("barrel"); r.add(loft([[(R * math.cos(TAU * (i + .5) / 8), R * math.sin(TAU * (i + .5) / 8), z) for i in range(8)] for R, z in ((12.9, 0), (13.5, .8), (12.7, 249), (11.6, 252))]), "G_Blued", AX(54), .5, 1, "G_BluedWorn", sharp=20); tube(r, 300, 672, 10.8, 9.0, 5.2, "G_Blued", "G_BluedWorn", deep=120); [r.add(torus(x[1], .9, 32, 6), "G_Brass", AX(x[0])) for x in ((309, 10.9), (314, 10.8), (660, 9.1))]
    r.text("RIDGEBACK", 4.6, "G_Brass", T(132, -2.2, -12.05) @ RY(180), .2, sx=1.0); r.text("MERIDIAN ARMS   .40 LONG", 2.4, "G_BluedWorn", T(216, -1.4, -11.75) @ RY(180), .2)
    # the block and the lever: the lever turns, the block goes down in its slot
    k = G.part("lever", (30, -46, 0)); guard_bow(k, [(31, -47), (25, -56), (16, -70), (-2, -76), (-20, -74), (-33, -65), (-44, -62), (-66, -80), (-92, -100), (-118, -114), (-131, -121), (-127, -128), (-112, -125), (-86, -111), (-62, -92), (-44, -69)], "G_Steel", W, 10, 4.2); k.add(lathe(fil([(0, -7), (5.4, -7), (5.4, 7), (0, 7)], .8, 2), 24), "G_Steel", T(30, -47.5, 0), .2, 1)
    c = G.part("action", (-8, -10, 0)); c.add(ext(fil([(-20.5, 9.5, 3), (-8, 11.5, 1), (6.5, 11.5, 1), (6.5, -44), (-20.5, -44)], .8, 2), 20, -10), D, None, .7, 2, W); c.add(lathe([(0, 0), (2.4, 0), (2, 3), (0, 3.6)], 14), "G_Steel", AX(-23.6, 1.5)); c.add(hull([(-17, 7, 12.6, 10, 1, 1), (-6, 7, 12.6, 10, 1, 1)], 2), D)
    o = G.part("rounds", (8, 0, 0)); case(o, AX(7, 0), 6.6, 62, 4.9); G.part("shell"); case(G.parts["shell"], AX(0), 6.6, 62, 4.9)
    o = G.part("loader"); cartridge(o, AX(0), 6.6, 62, 20, (5.2, 46))
    # spare cartridges in a leather cuff round the butt: the piece that makes loading quicker
    m = G.part("magazine", (-262, -70, 0)); cuff = [oval(x, y, hh + 1.6, hw + 1.6, 34, 2.3) for x, y, hh, hw in curve([(-306, -76.5, 51.5, 20.4), (-262, -69, 45.4, 20.4), (-226, -62.5, 40, 20.0)], 4)]; m.add(loft(cuff), "G_LeatherEdge", None, sharp=60)
    for i in range(6): X = -298 + i * 13; m.add(lathe(fil([(6.8, 0), (8.4, 0), (8.4, 20), (6.8, 20)], .5, 1), 20, True), "G_LeatherEdge", T(X, -72, -25.5) @ RX(90)); cartridge(m, T(X, -60 + i * .6, -25.5) @ RX(90), 6.4, 42, 16, (5.1, 30))
    # the ladder behind, a ball in a ring in front
    s = G.part("sight", (-66, -6, 0)); s.add(hull([(-84, 13, -5, -13, 2, 1), (-52, 13, 1, -10, 2, 1)], 3), "G_Blued", None, .6, 1, "G_BluedWorn")
    for t in (-1, 1): s.add(box(3.4, 2.6, 65, 0, 0, 0), "G_Blued", T(-66, -6, t * 9.2) @ RX(-90), .4, 1, "G_BluedWorn"); [s.add(box(.5, 1.6 if i % 2 else 2.4, .5, 0, 0, 0), "G_Brass", T(-67.9, -1 + i * 3.1, t * 9.2) @ RX(-90)) for i in range(18)]; s.add(lathe(fil([(0, 0), (5, 0), (5, 4), (0, 4)], .6, 1), 22), "G_Brass", T(-66, -3, t * 8.6) @ flip(t))
    s.add(box(3.4, 21, 3, 0, 0, 0), "G_Blued", T(-66, 57.6, 0) @ RX(-90), .4, 1, "G_BluedWorn"); s.add(box(5.2, 23, 4, 0, 0, 0), "G_Brass", T(-66, 31.6, 0) @ RX(-90), .5, 1); s.add(lathe(fil([(4.4, 0), (7.2, 0), (7.2, 3), (4.4, 3)], .6, 2), 40, True), "G_Blued", AX(-67.6, 43), .2, 1, "G_BluedWorn"); [s.add(box(2.4, 2.4, 3, 0, 0, 0), "G_Blued", T(-66, 43 - 1.2, t * 8) @ RX(-90)) for t in (-1, 1)]; s.add(box(2.6, 4, 4, 0, 0, 0), "G_Blued", T(-66, 34.4, 0) @ RX(-90))
    f = G.part("front", (-66, -6, 0)); f.add(ext(fil([(636, 7), (668, 7), (662, 12, 2), (656, 36, 2), (648, 36, 2), (643, 12, 2)], .8, 2), 5, -2.5), "G_Blued", None, .5, 1, "G_BluedWorn"); f.add(lathe(fil([(7.2, 0), (8.6, 0), (8.6, 9), (7.2, 9)], .4, 1), 40, True), "G_Blued", AX(647.5, 43)); f.add(lathe([(0, 0), (.8, 0), (.7, 7), (0, 7)], 8), D, T(652, 35.6, 0) @ RX(-90)); f.add(ball(1.9, 16, 10), "G_White", T(652, 43, 0))
    # slender wood
    w_ = G.part("stock"); w_.add(stock([(-398, -42, -140, 17.4), (-360, -36, -136, 19.2), (-300, -28, -124, 20.2), (-240, -22, -106, 20), *WRIST[:-1], (-62, -7, -46, 15.4)]), "G_RedWood", None, cuts=[(hull([(-96, 33, 30, -60, 1, 1), (-40, 33, 30, -60, 1, 1)], 2), T(6, 0, 0))], cutmat="G_RedWood", sharp=40)
    w_.add(loft([oval(x, y, hh, hw, 32, 2.3) for x, y, hh, hw in curve([(57, -16, 17, 16), (62, -17, 20, 18.6), (120, -17, 20.4, 19.4), (190, -16, 19, 18.4), (250, -14, 16, 16), (276, -12, 13, 13.6)], 4)]), "G_RedWood", None, cuts=[(hull([(50, 24.2, 30, -12, 1, 9), (300, 23, 30, -11, 1, 9)], 5), None)], cutmat="G_RedWood", sharp=46); w_.add(loft([oval(x, y, hh, hw, 30, 2.3) for x, y, hh, hw in ((275, -12, 13.6, 14.2), (284, -12.4, 14, 14.4), (292, -12.6, 10.6, 11.6), (295, -12.8, 6, 7))]), "G_BlackHorn", None, sharp=70)
    w_.add(loft([oval(x, y, hh, hw, 30, 2.3) for x, y, hh, hw in ((-396, -91, 49.6, 17.8), (-404, -91.5, 50, 18), (-408, -92, 47, 16))]), "G_BlackHorn", None, .6, 1, sharp=45)
    for s_ in (-1, 1):
        for i in range(7): w_.add(sweep([(104 + i * 11, -8 - i * .2, s_ * 19.0), (122 + i * 11, -20, s_ * 19.3), (130 + i * 11, -29, s_ * 16.6)], .5, 5), "G_RedWoodInk"); w_.add(sweep([(130 + i * 11, -8, s_ * 18.9), (114 + i * 11, -20, s_ * 19.4), (104 + i * 11, -29, s_ * 16.8)], .5, 5), "G_RedWoodInk")
    G.sock = dict(muzzle=(672, 0, 0), eject=(-16, 12, 6), sight=(652, 43, 0), rear=(-66, 43, 0), eye=-84); G.hold, G.moves = ridgeback_hold, ridgeback_moves
    return G.build()


# ------------------------------------------------------------------------------------------------ the Foundry
def foundry():
    """Automatic rifle, 104 cm, the heaviest: a case poured in iron with its seams left on, eleven ribs round the barrel, a deep box of twenty-five, red paint where it gets hot."""
    G = Gun("Foundry"); b = G.part("body"); C, E = "G_Cast", "G_CastWorn"; port = (hull([(34, 40, 16, -5, 3, 3), (92, 40, 16, -5, 3, 3)], 3), T(0, 1, 22)); slot = (hull([(-54, 40, 6, -2, 2, 2), (52, 40, 6, -2, 2, 2)], 2), T(0, 2, -24))
    b.add(hull([(-108, 30, 15, -22, 6, 5), (-100, 38, 22, -27, 8, 6), (118, 38, 22, -27, 8, 6), (130, 34, 19, -24, 8, 6)], 6), C, None, 1.0, 2, E, cuts=[port, slot], cutmat="G_Void", sharp=34, limit=44)
    b.add(sweep([(x, 22.1, 0) for x in range(-98, 117, 12)], 1.3, 6), C)       # the seam of the mould
    for s in (-1, 1):
        for x in (-92, 20, 110): b.add(hull([(x - 7, 3, 14, -24, 1, 1), (x + 7, 3, 14, -24, 1, 1)], 2), C, T(0, 0, s * 19.6), .8, 2, E) if x != 20 else None
        for x, y in ((-92, 8), (-92, -18), (110, 8), (110, -18)): b.rivet(3.1, T(x, y, s * 21) @ flip(s), E)
    b.text("FOUNDRY", 9.5, E, T(28, -15, -19.0) @ RY(180), .7, sx=1.0); b.text("No. 7", 4.4, E, T(-62, -15, -19.0) @ RY(180), .6); b.text("MERIDIAN ARMS   .30", 2.8, E, T(28, -22.4, -18.9) @ RY(180), .4)
    b.add(ext(fil([(120, -22), (120, -48, 4), (30, -50, 4), (22, -38, 5), (-18, -38, 5), (-26, -56, 9), (-44, -112, 3), (-80, -105, 5), (-66, -62, 22), (-64, -42, 9), (-84, -34, 6), (-94, -24)], 1.4, 4), 22, -11), C, None, 1.6, 2, E, cuts=[(ext([(44, -10), (104, -10), (104, -70), (44, -70)], 30, -15), None)], cutmat=D, limit=44)
    for s in (-1, 1): b.add(hull([(36, 5, -24, -49, 2, 2), (112, 5, -24, -49, 2, 2)], 3), C, T(0, 0, s * 15.5), .8, 2, E)
    b.add(hull([(33, 34, -24, -49, 2, 2), (39, 34, -24, -49, 2, 2)], 3), C, None, .8, 2, E); b.add(hull([(109, 34, -24, -49, 2, 2), (116, 34, -24, -49, 2, 2)], 3), C, None, .8, 2, E)
    guard_bow(b, [(32, -48), (33, -58), (26, -69), (12, -73), (0, -71), (-10, -62), (-20, -44)], C, E, 10.5, 3.8); trigger(G, 8, -37, 24)
    # barrel: ribs of a radiator, painted red at the ends, a fork at the muzzle
    r = G.part("barrel"); tube(r, 126, 560, 13.6, 10.4, 4.1, D, E, deep=80)
    for i in range(11): R = 25.5 - abs(i - 4.2) * .55; r.add(lathe(fil([(11, 0), (R, 0), (R, 3.6), (11, 3.6)], 1.2, 2), 40, True), C if i < 9 else "G_Ember", AX(316 + i * 9.4), .5, 1, E, sharp=46)
    r.add(lathe(fil([(9, 0), (15.4, 0), (17, 30), (17, 44), (9, 44)], 1.4, 2), 36, True), C, AX(520), .5, 1, E, cuts=[(box(26, 5.5, 60, 0, 0, 0), T(538, 0, -30) @ RZ(0)), (box(26, 5.5, 60, 0, 0, 0), T(538, 30, 0) @ RX(90))], cutmat="G_Void", limit=46)
    r.add(lathe(fil([(0, 0), (8, 0), (8, 190), (6, 194), (0, 194)], .8, 2), 26), D, AX(306, -28), .3, 1, E); r.add(hull([(486, 20, 10, -37, 7, 8), (502, 20, 10, -37, 7, 8)], 5), C, None, 1, 2, E)
    # the box
    m = G.part("magazine", (74, -48, 0)); q = curve([(74, -14), (74.5, -50), (78, -100), (86, -150), (96, -186)], 4); tilt = lambda i: math.atan2(q[min(i + 1, len(q) - 1)][0] - q[max(i - 1, 0)][0], q[max(i - 1, 0)][1] - q[min(i + 1, len(q) - 1)][1])
    sec = lambda i, g_: [(q[i][0] + u * math.cos(tilt(i)), q[i][1] + u * math.sin(tilt(i)), z) for u, z in fil([(-26 - g_, -11.5 - g_), (26 + g_, -11.5 - g_), (26 + g_, 11.5 + g_), (-26 - g_, 11.5 + g_)], 3, 3)]
    m.add(loft([sec(i, 0) for i in range(len(q))]), C, None, .6, 1, E, sharp=40); m.add(loft([sec(len(q) - 2, 2.2), sec(len(q) - 1, 2.2)]), C, None, 1, 2, E)
    for s in (-1, 1): [m.add(sweep([(q[i][0] + u * math.cos(tilt(i)), q[i][1] + u * math.sin(tilt(i)), s * 11.6) for i in range(5, len(q) - 2)], 1.7, 6), C) for u in (-14, 0, 14)]; m.text("25", 9, "G_Ember", T(87.5, -157, s * 13.4) @ flip(s) @ RZ(s * 14), .5)
    cartridge(m, AX(49, -9, 3), 5.4, 42, 15, (4.0, 32))
    # the bolt is pulled on the left with a cast knob
    k = G.part("action"); k.add(hull([(-10, 30, 14, -8, 4, 3), (98, 30, 14, -8, 4, 3)], 4), "G_Steel", None, .6, 1, E); k.add(lathe([(0, 12), (4.2, 12), (4.2, 36), (0, 36)], 18), "G_Steel", T(44, 4, 0) @ RY(180)); k.add(lathe(fil([(0, 32), (6, 32), (9.6, 40), (9.6, 50), (6, 54), (0, 54)], 3, 3), 30), "G_Ember", T(44, 4, 0) @ RY(180), sharp=60)
    # a square hood in front, a ring behind, both on feet
    s = G.part("sight", (0, 22, 0)); f = G.part("front", (0, 22, 0)); f.add(hull([(484, 12, 16, 8, 2, 2), (504, 12, 16, 8, 2, 2)], 3), C, None, .8, 1, E); f.add(ext(fil([(489, 14), (500, 14), (496.5, 42), (492.5, 42)], .6, 1), 2.8, -1.4), D, None, .3, 1, E)
    for t in (-1, 1): f.add(ext(fil([(485, 12), (503, 12), (500, 47, 3), (488, 47, 3)], 1, 2), 2.8, -1.4), C, T(0, 0, t * 9.4), .5, 1, E)
    s.add(hull([(-94, 26, 27, 20, 3, 1), (-62, 26, 27, 20, 3, 1)], 3), C, None, .8, 1, E); s.add(lathe(fil([(5.4, 0), (9.4, 0), (9.4, 4), (5.4, 4)], .9, 2), 40, True), D, AX(-80, 42), .3, 1, E); s.add(box(4, 8, 8, 0, 0, 0), D, T(-78, 26, 0) @ RX(-90), .4, 1)
    for t in (-1, 1): s.add(ext(fil([(-92, 24), (-64, 24), (-70, 40, 4), (-86, 40, 4)], 1, 2), 2.6, -1.3), C, T(0, 0, t * 12.2), .5, 1, E); s.screw(2.6, T(-78, 31, t * 13.5) @ flip(t), "G_Brass")
    # a frame of iron with a slab of wood, and wood for the left hand
    w_ = G.part("stock"); w_.add(ext(fil([(-102, 12, 6), (-250, 8, 12), (-372, 2, 8), (-380, -116, 10), (-356, -122, 10), (-250, -72, 30), (-150, -34, 20), (-102, -22, 3)], 3, 4), 34, -17), "G_Walnut", None, 5, 4, cuts=[(ext(fil([(-170, -12), (-262, -14), (-300, -18), (-318, -74), (-262, -50), (-180, -28)], 7, 4), 60, -30), None)], cutmat="G_Walnut", limit=40, sharp=50)
    w_.add(hull([(-392, 38, 5, -124, 6, 8), (-376, 38, 5, -123, 6, 8)], 5), C, None, 1.4, 2, E); w_.add(hull([(-126, 37, 15.4, -29, 7, 7), (-102, 37, 17, -26, 7, 7)], 5), C, None, 1, 2, E); [w_.screw(3.4, T(-114, -4, t * 18.6) @ flip(t), E) for t in (-1, 1)]
    w_.add(loft([oval(x, y, hh, hw, 32, 2.7) for x, y, hh, hw in curve([(128, -24, 18, 19), (134, -25, 22, 23.4), (190, -26, 23, 24.4), (250, -26, 22.4, 24), (294, -25, 20, 21.6), (306, -25, 17, 19)], 4)]), "G_Walnut", None, cuts=[(hull([(116, 30, 40, -11, 1, 9), (330, 29, 40, -11, 1, 9)], 5), None)], cutmat="G_Walnut", sharp=46)
    for s_ in (-1, 1): [w_.add(sweep([(148 + i * 13, -14, s_ * 24.1), (148 + i * 13, -38, s_ * 22.6)], .8, 5), "G_RedWoodInk") for i in range(11)]
    g_ = b; pan = fil([(-24, -46, 4), (-60, -46, 5), (-63, -62, 16), (-76, -101.5, 4), (-48, -107, 4), (-34, -72, 24)], 4, 4); panel(g_, pan, 10.9, "G_Walnut", 4.8, [(-45.5 - i * 1.7, -60 - i * 5.0, 14, 12) for i in range(8)], "G_RedWoodInk")
    cartridge(G.part("shell"), AX(0), 5.4, 42, 0, (4.0, 32))
    G.sock = dict(muzzle=(564, 0, 0), eject=(60, 9, 20), sight=(494, 42, 0), rear=(-78, 42, 0), eye=-130); G.hold, G.moves = foundry_hold, foundry_moves
    return G.build()


# ------------------------------------------------------------------------------------------------ hands
def long_hold(to, thumb): return lambda right, left: {"r": right((.94, -.30, .10), (.30, .95, 0), (58, 34, -13), (-113, -17, 3), (-3, -61, 0), (-78, -26, -18), way=(.93, -.12, .30), top=-14), "l": left((.40, .10, .90), (.05, -1, .10), (74, 0, -15), to, thumb)}


stevedore_hold = long_hold((222, -49, 0), (242, -24, -24))
ridgeback_hold = long_hold((176, -41, 0), (196, -27, -20))
def foundry_hold(right, left): return {"r": right((.97, -.24, 0), (.24, .97, 0), (58, 34, -13), (-64, -47, 0), (12, -52, 0), (-26, -44, -16), way=(.90, -.22, .36), th=(44, 2, 0, 12, 12)), "l": left((.40, .10, .90), (.05, -1, .10), (74, 0, -15), (216, -49, 0), (236, -24, -25))}


a.HIP.update(stevedore=((345, -142, 110), (-3.0, 1.5, 4)), ridgeback=((350, -138, 106), (-2.5, 1.0, 4)), foundry=((340, -150, 112), (-3.0, 1.2, 4)))


def box_hand(G, at, thumb, start=(14, 14, 8)):
    """The left hand under and round a magazine."""
    mh = Holder([G.obj["magazine"]]); MH = free(at, (.55, .48, .70), (.35, -.50, -.79), (80, 4, -16)); MH = mh.seat(MH, REST, 1); mq = mh.close(MH, curl(.15), 1, start={k: start for k in FING}); mq["thumb"] = (4, 16, 2, 8, 6); mq, _ = mh.reach(MH, mq, "thumb", thumb, 1, home=mq["thumb"]); return "magazine", MH, mq


def stevedore_moves(name, G, H, l):
    """Slow on purpose: the crate is swung out forward, a full one is hung in by its front edge and knocked home with the palm; an empty gun is cocked with the hook."""
    r, pull, trig = shots(H); C = {}; back = (-84, 0, 0, 0, 0, 0)
    C["fire"] = Clip(.36, [(0, Z), (.034, (-44, 14, 3, 1.2, 6.2, -3)), (.09, (-34, 15, 3, 1.0, 6.0, -2.4)), (.20, (-9, 3, 0, .3, 1.0, -.5)), (.36, Z)], {**trig, "action": [(0, Z), (.04, back), (.07, back), (.15, Z), (.36, Z)]}, pull, [(0, l)], events={"shot": 0, "eject": .05})
    C["dry"] = Clip(.26, [(0, Z), (.05, (0, -2, 0, 0, -1, 0)), (.26, Z)], trig, pull, [(0, l)], events={"click": .05})
    mg = box_hand(G, (71, -152, -8), (62, -120, -24), (8, 10, 6)); palm = ("magazine", mg[1] @ T(0, 0, 0), {**mg[2], **{k: (4, 8, 4, 0) for k in FING}})
    HH = free((6, 6, 50), (.50, .50, -.70), (.55, .30, .78), (116, 14, -18)); hk = ("action", HH, curl(.52, th=(36, -4, 4, 24, 18))); tl = (-36, 28, -40, 10, 15, 26); gone = (30, -440, -150, 24, 20, 14); off = (16, -52, -4, 0, 16, 0)
    def one(empty):
        L = 3.3 if not empty else 4.0; keys = [(0, Z), (.24, tl), (.44, (-38, 20, -40, 10, 10, 27)), (.95, tl), (1.50, (-34, 34, -40, 11, 18, 28)), (1.78, (-34, 40, -40, 11, 21, 29)), (2.02, (-34, 34, -40, 11, 18, 28)), (2.14, (-34, 47, -40, 11, 23, 29)), (2.30, tl)] + ([(2.62, (-18, 4, -14, 6, 2, -14)), (2.98, (-40, 0, -14, 8, -1, -22)), (3.24, (-8, 2, -10, 3, 0, -10)), (3.70, (0, 1, 0, 0, .4, 0)), (L, Z)] if empty else [(2.78, (0, 4, -4, 2, 2, 2)), (3.02, (0, -2, 0, 0, -.5, 0)), (L, Z)])
        P_ = {"magazine": [(0, Z), (.34, Z), (.46, (5, -8, 0, 0, 14, 0)), (.60, off), (.88, gone), (1.12, gone), (1.50, (14, -58, -4, 0, 18, 0)), (1.68, (5, -10, 0, 0, 15, 0)), (1.84, (1, -5, 0, 0, 3, 0)), (2.06, (1, -5, 0, 0, 3, 0)), (2.12, Z), (L, Z)]}
        if empty: P_["action"] = [(0, Z), (2.76, Z), (2.96, back), (3.01, back), (3.07, Z), (L, Z)]
        knock = ("magazine", T(0, -34, 0) @ palm[1], palm[2])
        return Clip(L, keys, P_, [(0, r)] + ([(2.34, r), (2.66, hk), (3.01, hk), (3.34, r), (L, r)] if empty else []), [(0, l), (.28, mg), (1.86, mg), (2.00, knock), (2.11, palm), (2.22, palm), (2.72, l), (L, l)], events={"out": .42, "in": 2.10, **({"bolt": 2.96} if empty else {}), "ready": L - .2})
    C["reload"], C["reload_empty"] = one(False), one(True); return C


def ridgeback_moves(name, G, H, l):
    """One shot, then by hand: the lever down, the block falls, the empty case hops out; one cartridge from below, pushed in with the thumb; the lever up."""
    r, pull, trig = shots(H); C = {}
    C["fire"] = Clip(.52, [(0, Z), (.035, (-54, 18, 3, 1.2, 7.4, -3)), (.11, (-40, 19, 3, 1.0, 7.2, -2.5)), (.26, (-10, 4, 0, .3, 1.4, -.5)), (.52, Z)], trig, pull, [(0, l)], events={"shot": 0})
    C["dry"] = Clip(.26, [(0, Z), (.05, (0, -2, 0, 0, -1, 0)), (.26, Z)], trig, pull, [(0, l)], events={"click": .05})
    lv = Holder([G.obj["lever"]]); f = H["r"][2]; rl = ("lever", H["r"][1] @ T(0, 0, 0), {**f, "index": tuple(p + q for p, q in zip(f["middle"], (-6, -4, 0, 2))), "thumb": (30, 6, 4, 12, 10)})
    sh = Holder([G.obj["loader"]]); SH = put_hand((.52, .74, .42), (-.40, -.22, .89), (118, 2, -21), (30, -7, 0)); q = sh.close(SH, curl(.2), 1, ("index", "middle", "ring"), start=dict(index=(14, 18, 10), middle=(18, 22, 12), ring=(24, 26, 14))); q = {**q, "thumb": (40, 0, 4, 22, 14)}; q, _ = sh.reach(SH, q, "thumb", (24, 4, -6), 1, home=q["thumb"])
    low = ("view", free((110, -430, -150), (.8, .3, .3), (-.3, -.6, -.6)), q); held = ("loader", SH, q); push = ("loader", SH, {**q, "index": (26, 26, 14, 2), "thumb": (26, 8, 4, 8, 4)}); dn = (0, 0, 0, 0, 46, 0); T0 = 2.2; tl, tl2 = (-34, 40, -38, 10, 10, 26), (-30, 36, -44, 11, 3, 32)
    C["reload"] = C["reload_empty"] = Clip(T0, [(0, Z), (.16, (-16, 10, -18, 4, 6, 8)), (.38, tl), (.48, (-32, 46, -38, 10, 14, 24)), (.80, tl2), (1.30, tl2), (1.40, (-24, 38, -44, 11, 4, 33)), (1.62, tl), (1.78, (-22, 26, -26, 6, 7, 10)), (1.94, (-6, 2, -6, 1, -1, 2)), (T0, Z)],
        {"lever": [(0, Z), (.18, Z), (.40, dn), (1.50, dn), (1.74, Z), (T0, Z)], "action": [(0, Z), (.20, Z), (.40, (0, -27, 0, 0, 0, 0)), (1.50, (0, -27, 0, 0, 0, 0)), (1.72, Z), (T0, Z)], "rounds": [(0, Z), (.38, Z), (.43, (-50, 6, 0, 0, -5, 0)), (.50, (-92, 44, 16, 0, 60, 20)), (.66, (-150, 130, 120, 0, 300, 40)), (.84, (-230, -60, 330, 0, 620, 60)), (.86, GONE), (T0 - .02, GONE), (T0, Z)]},
        [(0, r), (.12, rl), (1.78, rl), (1.94, r), (T0, r)], [(0, l), (.42, l), (.70, low), (.80, low), (1.10, held), (1.30, held), (1.38, push), (1.78, l), (T0, l)],
        {"loader": [(0, "view", LOST), (.69, "view", LOST), (.70, "view", low[1] @ SH.inverted()), (.80, "view", low[1] @ SH.inverted()), (1.10, "gun", T(-74, 12, -2) @ RZ(-7)), (1.20, "gun", T(-54, 2.4, 0)), (1.38, "gun", T(7, 0, 0)), (1.72, "gun", T(7, 0, 0)), (1.74, "view", LOST), (T0, "view", LOST)]}, events={"open": .30, "eject": .44, "insert": 1.36, "close": 1.72, "ready": 1.98})
    return C


def foundry_moves(name, G, H, l):
    """Heavy: he tips it to the left to get at the box, and the knob is pulled with the left hand, the right one never leaves the grip."""
    r, pull, trig = shots(H); C = {}; back = (-72, 0, 0, 0, 0, 0)
    C["fire"] = Clip(.17, [(0, Z), (.024, (-20, 4.2, 1.4, .6, 2.1, -1.5)), (.064, (-10, 3.6, 1, .4, 1.5, -.9)), (.12, (-2, .8, 0, .1, .2, 0)), (.17, Z)], {"trigger": [(0, (0, 0, 0, 0, -16, 0)), (.10, (0, 0, 0, 0, -16, 0)), (.16, Z)], "action": [(0, Z), (.026, back), (.040, back), (.090, Z), (.17, Z)]}, pull[:1] + [(.03, pull[1][1]), (.10, pull[1][1]), (.17, r)], [(0, l)], events={"shot": 0, "eject": .025})
    C["dry"] = Clip(.26, [(0, Z), (.05, (0, -2, 0, 0, -1, 0)), (.26, Z)], trig, pull, [(0, l)], events={"click": .05})
    mg = box_hand(G, (80, -138, -8), (66, -112, -12)); KH = free((48, 6, -54), (.15, .80, .58), (.92, -.30, .20), (122, 10, -16)); kn = ("action", KH, curl(.52, th=(26, 0, 6, 30, 16)))
    tl = (-40, 66, -44, 12, 20, 36); gone = (10, -440, -150, 26, 0, 14)
    def one(empty):
        L = 2.9 if not empty else 3.5; keys = [(0, Z), (.24, tl), (.44, (-42, 56, -44, 12, 15, 37)), (.90, tl), (1.40, (-38, 72, -44, 13, 24, 38)), (1.56, (-38, 85, -44, 13, 29, 39)), (1.74, tl)] + ([(2.06, (-34, 44, -40, 13, 10, 10)), (2.38, (-62, 40, -40, 15, 8, 6)), (2.56, (-30, 34, -34, 11, 7, 4)), (3.08, (0, 2, 0, 0, .8, 0)), (L, Z)] if empty else [(2.34, (0, 5, -4, 2, 2, 2)), (2.60, (0, -2, 0, 0, -.6, 0)), (L, Z)])
        P_ = {"magazine": [(0, Z), (.34, Z), (.46, (0, -10, 0, 0, -7, 0)), (.62, (-4, -92, -6, 0, -8, 0)), (.86, gone), (1.02, gone), (1.34, (-4, -90, -4, 0, -6, 0)), (1.46, (-2, -38, 0, 0, -4, 0)), (1.56, Z), (L, Z)]}
        if empty: P_["action"] = [(0, Z), (2.16, Z), (2.36, back), (2.42, back), (2.48, Z), (L, Z)]
        return Clip(L, keys, P_, [(0, r)], [(0, l), (.28, mg), (1.70, mg)] + ([(2.10, kn), (2.42, kn), (2.56, kn), (3.00, l), (L, l)] if empty else [(2.20, l), (L, l)]), events={"out": .44, "in": 1.54, **({"bolt": 2.36} if empty else {}), "ready": L - .2})
    C["reload"], C["reload_empty"] = one(False), one(True); return C


GUNS = (("stevedore", stevedore), ("ridgeback", ridgeback), ("foundry", foundry))
