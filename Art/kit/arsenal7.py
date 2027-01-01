"""Pieces to buy for the six guns of step 3 (arsenal5.py, arsenal6.py): for each another barrel, another sight and another grip or stock, in two kinds.
Kind 1 is brass, red wood and bright steel, kind 2 dull black, leather and pale wood, as for the first eight guns (arsenal2.py to arsenal4.py). The Ridgeback's second sight is its telescope.
Millimetres, x to the muzzle, y up; each piece at the pivot of the old one. REACH says how much further ahead the new barrel ends: NRHandsBench.h Reaches has the same numbers in metres."""
import math
from kit.arsenal import AX, Gun, curve, hull, oval, stock
from kit.arsenal2 import flip, panel, tube
from kit.arsenal3 import D, K, P, W, peep, silencer
from kit.arsenal4 import LE, NB, PI, PW, RW, bar, butt, leaf, needle
from kit.arsenal6 import WRIST
from kit.gadgets import RX, RY, RZ, T, TAU, box, circ, cr, dome, ext, fil, flute, lathe, loft, sweep, torus

B, E, BR, BO, ST, WA, CA, CE = "G_Blued", "G_BluedWorn", "G_Brass", "G_BrassOld", "G_Steel", "G_Walnut", "G_Cast", "G_CastWorn"
REACH = {"nightowl": (58, -48), "magistrate": (64, -70), "typist": (70, 110), "stevedore": (70, -90), "ridgeback": (70, -120), "foundry": (60, -90)}


def band(r, x, inner, outer, wide, mat=BR, edge=None): r.add(lathe(fil([(inner, 0), (outer, 0), (outer, wide), (inner, wide)], min(.9, wide * .3), 2), 40, True), mat, AX(x), .3, 1, edge)


def rods(w, pts, leather, rings, r=4.6, grip=8.6):
    """A frame of steel rod with leather round its upper bar."""
    w.add(sweep(cr([(*q, 0) for q in pts], 5), r, 14), P, None, sharp=60); w.add(sweep(cr([(*q, 0) for q in leather], 6), grip, 16), LE, None, sharp=60); (x0, y0), (x1, y1) = leather[0], leather[-1]
    for i in range(rings): u = (i + .5) / rings; w.add(torus(grip + .1, .55, 24, 5), D, AX(x0 + (x1 - x0) * u, y0 + (y1 - y0) * u))


# ------------------------------------------------------------------------------------------------ the Night Owl: other tins, always silent
def owl_barrel(r, e, mat, edge, ring, knurls, R):
    tube(r, 46, e, R, R, 4.6, mat, edge, deep=26); band(r, 47.5, 6, 16.1, 13, ring, edge)
    for i in range(30): r.add(box(9.5, 1.1, .8, 0, 0, 0), D, AX(54) @ RZ(i * 12) @ T(16, 0, 0) @ RY(90))
    for x in knurls: r.add(torus(R + .05, .6, 40, 5), ring, AX(x))
    band(r, e - 7, 5, R + .5, 6, ring, edge); r.add(ext(fil([(46.4, 15.4), (e - 12, 15.0), (e - 11, 18.4), (46.4, 18.4)], .7, 1), 8, -4), P if mat == K else mat, None, .4, 1, edge)
    for i in range(int((e - 66) / 5.6)): r.add(box(1.1, 6.4, .35, 0, 0, 0), D, T(52 + i * 5.6, 18.35, 0) @ RX(-90))


def nightowl_new():
    G = Gun("NightowlNew"); e = 218 + REACH["nightowl"][0]; owl_barrel(G.part("barrel"), e, "G_Nickel", NB, BR, (68, 73, 78, e - 34, e - 29, e - 24), 15.2)
    s = G.part("sight", (0, 15, 0)); leaf(s, -66, 17, 23.6, 13, 3.0); bar(G.part("front", (0, 15, 0)), 199, 17.4, 23.4, 3.4, 9)
    g_ = G.part("grip"); pan = fil([(-27, -32, 4), (-63, -32, 4), (-66, -60, 18), (-83, -105, 4), (-64, -113, 8), (-46, -112, 4), (-33.5, -68, 20)], 4, 4); panel(g_, pan, 9.3, RW, 9.0, [(-56 - i * 1.7, -66 - i * 4.4, 16, 12) for i in range(9)], "G_RedWoodInk")
    for t in (-1, 1):
        for x in (-41.6, -54.8): g_.add(lathe(fil([(0, 0), (5.6, 0), (5.6, 1.2), (4.4, 1.8), (0, 1.8)], .3, 1), 26), BR, T(x, -48, t * 16.6) @ flip(t)); g_.add(lathe([(0, 0), (2.6, 0), (2.2, .6), (0, .8)], 18), "G_Void", T(x, -48, t * 18.3) @ flip(t))
        g_.add(ext([(-50.2, -51.4), (-46.2, -51.4), (-48.6, -58)], 1.5, 0), BR, T(0, 0, t * 17.2) @ flip(t) if t > 0 else T(0, 0, t * 18.7), .2, 1)
    return G.build()


def nightowl_two():
    G = Gun("NightowlTwo"); e = 218 + REACH["nightowl"][1]; owl_barrel(G.part("barrel"), e, K, W, P, (66, 69, e - 16, e - 13), 15.6)
    s = G.part("sight", (0, 15, 0)); peep(s, -66, 23.0, 16.8, 6.4, 1.5, 3.4); needle(G.part("front", (0, 15, 0)), 199, 17.4, 23.6, 4)
    g_ = G.part("grip"); pan = fil([(-29, -34, 4), (-61, -34, 4), (-64, -60, 18), (-80, -102, 4), (-52, -106, 4), (-38, -68, 24)], 4, 4); panel(g_, pan, 9.3, PW, 3.0, [(-56.5 + u, -72 - u * .22, 24, 76) for u in (-8, -4, 0, 4, 8)], PI)
    for t in (-1, 1): g_.screw(2.2, T(-45.5, -41, t * 11.6) @ flip(t), W); g_.screw(2.2, T(-66, -99, t * 11.2) @ flip(t), W)
    return G.build()


# ------------------------------------------------------------------------------------------------ the Magistrate: the whole upper half with the hinge
HINGE = (61, -39.5, 0)


def magistrate_barrel(G, e, mat, edge, rib, low):
    """low: how far the heavy bar under the barrel goes; rib: whether the rib has slots."""
    r = G.part("barrel", HINGE); tube(r, 50, e, 11.2, 10.2, 5.9, mat, edge, deep=34)
    r.add(ext(fil([(50, 0), (low, 0), (low - 3, -17, 6), (92, -22, 8), (74, -34, 8), (66, -43, 5), (55, -43, 5), (50, -36, 3)], 1, 3), 13.4, -6.7), mat, None, 1.6, 2, edge, limit=44); r.add(hull([(48.6, 24, 12.5, -36, 8, 4), (58, 23, 12.5, -34, 8, 4), (66, 17, 12, -28, 8, 5)], 5), mat, None, .5, 1, edge)
    vents = [(hull([(x, 30, 13.9, 10.4, 1.6, 1.6), (x + 15, 30, 13.9, 10.4, 1.6, 1.6)], 3), None) for x in range(78, int(e) - 24, 23)] if rib else []
    r.add(ext(fil([(-13, 9.6), (50, 9.6), (60, 8), (e - 2, 8), (e - 1, 17, 2), (-6, 17, 2), (-14, 14, 3)], .8, 2), 9, -4.5), mat, None, .7, 1, edge, cuts=vents, cutmat="G_Void", limit=44)
    for i in range(int((e - 30) / 4.3)): r.add(box(1.1, 7.2, .35, 0, 0, 0), D, T(14 + i * 4.3, 16.95, 0) @ RX(-90))
    return r


def magistrate_new():
    G = Gun("MagistrateNew"); e = 206 + REACH["magistrate"][0]; r = magistrate_barrel(G, e, "G_Nickel", NB, True, e - 4)
    for x in (e - 22, e - 15, e - 8): band(r, x, 9, 11.8, 3)
    for t in (-1, 1): r.add(lathe(fil([(0, 0), (6.0, 0), (6.0, 1.0), (5.0, 1.5), (0, 1.5)], .3, 1), 28), BR, T(84, -16, t * 6.7) @ flip(t)); r.text("M", 5.4, "G_BoneInk", T(84, -18, t * 8.25) @ flip(t), .2); r.add(sweep([(100, -12, t * 6.9), (e - 16, -11, t * 6.9)], .8, 6), BR)
    s = G.part("sight", (0, 17, 0), "barrel"); leaf(s, -4, 16.4, 26.2, 14, 3.4); bar(G.part("front", (0, 17, 0), "barrel"), 195, 16.4, 26, 3.8, 11)
    g_ = G.part("grip"); pan = fil([(-18, -58, 6), (-53, -36, 7), (-61, -58, 16), (-73, -84, 16), (-85, -121, 8), (-62, -131, 12), (-40, -128, 6), (-35, -108, 9), (-29, -92, 12)], 4, 3); panel(g_, pan, 8.8, WA, 12.0, [(-48 - i * 1.75, -80 - i * 4.6, 15, 12) for i in range(9)], "G_RedWoodInk")
    for t in (-1, 1): g_.add(lathe(fil([(0, 0), (6.8, 0), (6.8, 1.1), (5.8, 1.6), (0, 1.6)], .3, 1), 30), BR, T(-46, -62, t * 19.4) @ flip(t)); g_.text("M", 6.2, "G_BoneInk", T(-46, -64.4, t * 21.05) @ flip(t), .25); g_.screw(2.6, T(-64, -119, t * 17.6) @ flip(t), BR)
    return G.build()


def magistrate_two():
    G = Gun("MagistrateTwo"); e = 206 + REACH["magistrate"][1]; r = magistrate_barrel(G, e, K, W, False, e - 14); band(r, e - 9, 9, 12.2, 8, P, W)
    for i in range(3): r.add(torus(11.1, .5, 34, 5), D, AX(e - 16 - i * 4))
    s = G.part("sight", (0, 17, 0), "barrel"); peep(s, -4, 25.6, 16.4, 6.6, 1.7, 3.9); needle(G.part("front", (0, 17, 0), "barrel"), 197, 16.4, 26.2, 4.2)
    g_ = G.part("grip"); pan = fil([(-21, -58, 6), (-52, -39, 7), (-58.5, -58, 20), (-69.5, -84, 20), (-79, -115, 7), (-45, -121, 6), (-33, -92, 26)], 4, 4); panel(g_, pan, 8.8, PW, 4.2, [(-50 + u, -84 - u * .22, 27, 72) for u in (-9, -4.5, 0, 4.5, 9)], PI)
    for t in (-1, 1): g_.screw(2.6, T(-43, -56, t * 12.2) @ flip(t), W); g_.screw(2.6, T(-62, -112, t * 11.6) @ flip(t), W)
    return G.build()


# ------------------------------------------------------------------------------------------------ the Typist
def typist_new():
    G = Gun("TypistNew"); e = 196 + REACH["typist"][0]; r = G.part("barrel"); tube(r, 60, e, 7.0, 6.6, 4.6, B, E, deep=34)
    holes = [(lathe([(0, 0), (3.6, 0), (3.6, 40), (0, 40)], 18), T(114 + i * 13 + (6.5 if j % 2 else 0), 0, 0) @ RX(-90 + 45 * (j - 2))) for i in range(10) for j in range(5)]; L = e - 13 - 99
    r.add(lathe(fil([(7.4, 0), (14, 0), (14, L - 4), (12.5, L), (7.4, L)], 1, 2), 44, True), "G_Nickel", AX(99), .4, 1, NB, cuts=holes, cutmat=D, limit=44)
    for x in (100, 104, e - 21, e - 17): r.add(torus(14.1, .8, 40, 6), BR, AX(x))
    band(r, e - 9, 6, 9.6, 8)
    s = G.part("sight", (0, 21, 0)); leaf(s, -70, 20.4, 34.2, 16, 4.4); s.add(hull([(80, 16, 24, 20, 2, 1), (98, 16, 24, 20, 2, 1)], 3), D, None, .4, 1, W); bar(s, 90, 23, 34, 4.2)
    g_ = G.part("grip"); pan = fil([(-22, -43, 4), (-61, -43, 5), (-65, -62, 14), (-79, -103, 5), (-62, -113, 9), (-44, -112, 4), (-36, -94, 9), (-31, -72, 14)], 4, 3); panel(g_, pan, 10.9, RW, 9.6, [(-45 - i * 1.7, -58 - i * 5.0, 16, 12) for i in range(9)], "G_RedWoodInk")
    for t in (-1, 1): M = T(-42, -50, t * 17.2) @ flip(t); g_.add(lathe(fil([(5.0, 0), (6.6, 0), (6.6, 2), (5.0, 2)], .5, 2), 30, True), BR, M, .2, 1); g_.add(lathe([(0, 0), (5.2, 0), (5.2, 1.3), (0, 1.3)], 26), "G_BlackHorn", M); g_.text("T", 5.2, "G_White", M @ T(0, -2, 1.35), .2); g_.screw(2.4, T(-62, -104, t * 17.0) @ flip(t), BR)   # a fifth key
    return G.build()


def typist_two():
    G = Gun("TypistTwo"); e = 196 + REACH["typist"][1]; r = G.part("barrel"); tube(r, 60, 130, 7.0, 7.0, 4.6, D, W, deep=34); silencer(r, 100.5, e - 100.5, 14.2, 5.2, "HUSH", 5.0)
    s = G.part("sight", (0, 21, 0)); peep(s, -70, 34, 20.4, 7.4, 1.9, 4.8); s.add(hull([(80, 15, 24, 20, 2, 1), (98, 15, 24, 20, 2, 1)], 3), P, None, .4, 1, W); needle(s, 89, 23.4, 34.6, 4)
    for t in (-1, 1): s.add(ext(fil([(83, 22), (96, 22), (93, 32, 3), (86, 32, 3)], .8, 2), 1.8, -.9), P, T(0, 0, t * 6.8) @ RX(-t * 6), .4, 1, W)
    g_ = G.part("grip"); pan = fil([(-25, -45, 4), (-59, -45, 5), (-62, -62, 16), (-75, -101, 4), (-49, -106, 4), (-35, -72, 24)], 4, 4); panel(g_, pan, 10.9, PW, 3.2, [(-51.5 + u, -76 - u * .22, 23, 74) for u in (-8, -4, 0, 4, 8)], PI)
    for t in (-1, 1): g_.screw(2.4, T(-43, -51, t * 13.4) @ flip(t), W); g_.screw(2.4, T(-61.5, -98, t * 12.8) @ flip(t), W)
    return G.build()


# ------------------------------------------------------------------------------------------------ the Stevedore
def stevedore_wood(w, butt_rows, mat, cuts=()):
    """The neck and the forearm that the hands know; only the butt changes."""
    w.add(stock([*butt_rows, *WRIST, (-20, -12, -50, 20), (22, -14, -46, 17)]), mat, None, cuts=[(hull([(-104, 34.4, 60, -23, 1, 5), (40, 34.4, 60, -23, 1, 5)], 4), None), (hull([(-46, 20.6, -30, -90, 2, 2), (26, 20.6, -30, -90, 2, 2)], 2), None), *cuts], cutmat=mat, sharp=40)
    w.add(loft([oval(x, y, hh, hw, 32, 2.5) for x, y, hh, hw in curve([(122, -25, 17, 18), (128, -26, 21, 22.6), (176, -27, 21.8, 23.4), (236, -27, 21.5, 23), (292, -26, 19.5, 21), (312, -25, 16, 18)], 4)]), mat, None, cuts=[(hull([(110, 33, 40, -9, 1, 9), (330, 31, 40, -9, 1, 9)], 5), None)], cutmat=mat, sharp=46)


def half_rings(w, xs, y, h, z, mat, r=1.0):
    for x in xs: w.add(sweep([(x, y + h * math.sin(t), z * math.cos(t)) for t in [-math.pi + math.pi * j / 22 for j in range(23)]], r, 6), mat, None, sharp=70)


def stevedore_new():
    G = Gun("StevedoreNew"); e = 462 + REACH["stevedore"][0]; r = G.part("barrel"); tube(r, 130, e, 15.2, 12.6, 9.2, B, E, deep=90); band(r, e - 34, 11.6, 16.6, 30, "G_Nickel", NB); [band(r, e - 32 + i * 9, 16, 18.2, 3.4) for i in range(3)]
    r.add(lathe(fil([(0, 0), (9.5, 0), (9.5, 110), (7, 116), (0, 116)], .8, 2), 30), "G_Nickel", AX(318, -25), .4, 1, NB); r.add(lathe(fil([(0, 0), (11, 0), (11, 12), (7, 17), (0, 17)], 1.2, 3), 32), BR, AX(424, -25)); r.add(hull([(396, 20, 8, -35.6, 6, 9), (410, 20, 8, -35.6, 6, 9)], 5), BR, None, .9, 2, BO)
    s = G.part("sight", (0, 18, 0)); rail(s); leaf(s, -52, 21, 37, 19, 5.4); bar(G.part("front", (0, 18, 0)), 447, 13, 36.6, 5.6, 14)
    w = G.part("stock"); stevedore_wood(w, [(-384, -26, -160, 22.0), (-352, -21, -152, 23.6), (-288, -17, -129, 24.2), (-232, -19, -106, 22.4)], RW); half_rings(w, (146, 300), -26.6, 22.0, 23.6, BR, 1.5); half_rings(w, [214 + i * 9 for i in range(6)], -27, 21.8, 23.4, "G_RedWoodInk", .8)
    w.add(loft([oval(x, -93, 67.4, 22.2, 30, 2.35) for x in (-382, -387)]), BR, None, sharp=50); butt(w, -387, -93, 67.4, 22.2, pad=24)
    for t in (-1, 1): w.add(ext(fil([(-14, -8), (14, -8), (14, 8), (-14, 8)], 3, 3), .9, 0), BR, T(-282, -72, t * 23.4) @ flip(t), .3, 1); w.text("PIER 9", 5.0, "G_BoneInk", T(-282, -73.8, t * 24.4) @ flip(t), .15)
    return G.build()


def rail(s, mat=P, edge=W):
    """The rib over the case, as on the old one."""
    s.add(ext(fil([(-40, 16), (128, 16), (128, 21.5, 2), (-40, 21.5, 2)], .8, 2), 9, -4.5), mat, None, .5, 1, edge); [s.add(box(1.2, 7, .4, 0, 0, 0), D, T(-22 + i * 5, 21.4, 0) @ RX(-90)) for i in range(29)]


def stevedore_two():
    G = Gun("StevedoreTwo"); e = 462 + REACH["stevedore"][1]; r = G.part("barrel"); tube(r, 130, e, 15.4, 13.4, 9.2, K, W, deep=70); band(r, e - 26, 12, 16.4, 24, P, W); [r.add(torus(16.4, .6, 36, 5), D, AX(e - 20 + i * 6)) for i in range(3)]
    r.add(lathe(fil([(0, 0), (9.5, 0), (9.5, 24), (7, 28), (0, 28)], .8, 2), 30), P, AX(310, -25), .4, 1, W); r.add(hull([(318, 20, 8, -35, 6, 9), (330, 20, 8, -35, 6, 9)], 5), P, None, .9, 2, W)
    for i in range(4): r.add(hull([(146 + i * 46, 14, 18.0, 12, 1, 1), (176 + i * 46, 14, 18.0, 12, 1, 1)], 2), P, None, .5, 1, W)  # a shield against the heat
    s = G.part("sight", (0, 18, 0)); rail(s); peep(s, -52, 37, 20.6, 8.0, 2.4, 5.8); needle(G.part("front", (0, 18, 0)), 447, 13, 37.8, 5.4)
    w = G.part("stock"); stevedore_wood(w, [], PW); w.add(hull([(-196, 40, -18, -91, 9, 10), (-180, 41, -17, -91, 9, 10)], 5), P, None, .9, 2, W, sharp=50); half_rings(w, [150 + i * 11 for i in range(13)], -27, 21.9, 23.5, PI, .9)
    rods(w, [(-188, -32), (-250, -36), (-340, -42), (-364, -46), (-376, -58), (-380, -84), (-380, -134), (-374, -148), (-358, -150), (-320, -136), (-250, -106), (-188, -80)], [(-216, -33.6), (-268, -37.4), (-334, -41.8)], 10); butt(w, -378, -99, 58, 13, pad=20)
    return G.build()


# ------------------------------------------------------------------------------------------------ the Ridgeback
def ridgeback_wood(w, rows, mat, tip, cuts=()):
    w.add(stock([*rows, *WRIST[:-1], (-62, -7, -46, 15.4)]), mat, None, cuts=[(hull([(-96, 33, 30, -60, 1, 1), (-40, 33, 30, -60, 1, 1)], 2), T(6, 0, 0)), *cuts], cutmat=mat, sharp=40)
    w.add(loft([oval(x, y, hh, hw, 32, 2.3) for x, y, hh, hw in curve([(57, -16, 17, 16), (62, -17, 20, 18.6), (120, -17, 20.4, 19.4), (190, -16, 19, 18.4), (250, -14, 16, 16), (276, -12, 13, 13.6)], 4)]), mat, None, cuts=[(hull([(50, 24.2, 30, -12, 1, 9), (300, 23, 30, -11, 1, 9)], 5), None)], cutmat=mat, sharp=46); w.add(loft([oval(x, y, hh, hw, 30, 2.3) for x, y, hh, hw in ((275, -12, 13.6, 14.2), (284, -12.4, 14, 14.4), (292, -12.6, 10.6, 11.6), (295, -12.8, 6, 7))]), tip, None, sharp=70)


def eight(r, x0, x1, R, mat, edge): r.add(loft([[(q * math.cos(TAU * (i + .5) / 8), q * math.sin(TAU * (i + .5) / 8), z) for i in range(8)] for q, z in ((R - .6, 0), (R, .8), (R - .5, x1 - x0 - 2), (R - 1.4, x1 - x0))]), mat, AX(x0), .5, 1, edge, sharp=20)


def ridgeback_new():
    G = Gun("RidgebackNew"); e = 672 + REACH["ridgeback"][0]; r = G.part("barrel"); eight(r, 54, e - 34, 13.6, "G_Nickel", NB); tube(r, e - 40, e, 10.6, 10.2, 5.2, B, E, deep=36); [band(r, x, 9, q, 5) for x, q in ((300, 14.2), (e - 38, 14.4), (e - 8, 11.6))]
    r.text("RIDGEBACK", 4.6, BO, T(150, -2.2, -12.75) @ RY(180), .2)
    s = G.part("sight", (-66, -6, 0)); s.add(hull([(-84, 13, -5, -13, 2, 1), (-52, 13, 1, -10, 2, 1)], 3), B, None, .6, 1, E); s.add(hull([(-71, 11, 27, -6, 2, 1), (-60, 11, 27, -5, 2, 1)], 3), B, None, .6, 1, E); leaf(s, -66, 26, 43.2, 20, 5.0)
    for t in (-1, 1): [s.add(box(.5, 3, .6, 0, 0, 0), BR, T(-71.3, 2 + i * 4.6, t * 2.2) @ RX(-90)) for i in range(5)]
    bar(G.part("front", (-66, -6, 0)), 652, 8, 43, 4.6, 15)
    w = G.part("stock"); ridgeback_wood(w, [(-398, -30, -144, 20.6), (-360, -22, -140, 22.6), (-300, -15, -128, 23.4), (-240, -18, -108, 22)], WA, BR); w.add(loft([oval(x, -87, 58.4, 20.8, 30, 2.3) for x in (-396, -401)]), BR, None, sharp=50); butt(w, -401, -87, 58.4, 20.8, pad=20)
    w.add(loft([oval(x, y, hh, hw, 30, 2.3, cz=-7) for x, y, hh, hw in curve([(-352, -46, 8, 14), (-338, -44, 20, 20), (-290, -40, 24, 21.6), (-240, -40, 20, 19), (-222, -41, 8, 13)], 4)]), WA, None, sharp=70)  # a rest for the cheek
    for s_ in (-1, 1):
        for i in range(8): w.add(sweep([(100 + i * 11, -8 - i * .2, s_ * 19.1), (118 + i * 11, -20, s_ * 19.4), (126 + i * 11, -29, s_ * 16.7)], .6, 5), "G_RedWoodInk")
    return G.build()


def ridgeback_two():
    G = Gun("RidgebackTwo"); e = 672 + REACH["ridgeback"][1]; r = G.part("barrel"); eight(r, 54, 170, 13.5, K, W); tube(r, 166, e, 11.6, 9.8, 5.2, K, W, deep=120); band(r, e - 18, 9, 12.6, 16, P, W); [r.add(torus(12.6, .5, 32, 5), D, AX(e - 14 + i * 5)) for i in range(2)]; band(r, 168, 10, 13.2, 9, P, W)
    # the telescope: thin, long, on two rings, its eye end well before his eye
    s = G.part("sight", (-66, -6, 0)); Y = 43.0; x0 = -36; L = 268; s.add(lathe([(0, 0), (16.4, 0), (17.2, 2), (17.2, 24), (13, 34), (11, 40), (11, L - 62), (12.4, L - 54), (17.4, L - 40), (18, L - 36), (18, L - 2), (17.2, L), (15.6, L), (15.6, L - 10), (0, L - 10)], -40), K, AX(x0, Y), sharp=36)
    s.add(lathe([(13.4, -7), (17.4, -7), (18.8, -4), (18.8, 7), (17, 9), (13.4, 9)], -36, True), "G_Rubber", AX(x0, Y), sharp=50); s.add(dome(circ(14.0, 30), 2.0, 3), "G_Lens", AX(x0, Y) @ RY(180) @ T(0, 0, .6), sharp=80); s.add(dome(circ(15.4, 30), 2.6, 3), "G_Lens", AX(x0 + L - 9, Y), sharp=80)
    s.add(hull([(56, 24, Y + 12.6, Y - 12.6, 7, 7), (88, 24, Y + 12.6, Y - 12.6, 7, 7)], 5), K, None, .8, 2, W, sharp=50)
    for M in (T(72, Y + 12, 0) @ RX(-90), T(72, Y, 11.6)): s.add(flute([(0, 0, 0), (7.4, 0, 0), (7.4, 2.4, 0), (8.6, 3, 1), (8.6, 10, 1), (7.6, 11.2, 0), (0, 11.4, 0)], 22, .7, 2, [0, 1]), P, M, sharp=32); s.add(lathe([(0, 11.2), (4.6, 11.2), (4.2, 11.8), (0, 11.8)], 16), BR, M)
    for x in (22, 142):
        s.add(lathe(fil([(11, -7), (14.6, -7), (14.6, 7), (11, 7)], .8, 1), -30, True), P, AX(x, Y), .4, 1, W); s.add(hull([(x - 7, 14, Y - 10, 4.0, 2, 2), (x + 7, 14, Y - 10, 4.0, 2, 2)], 2), P, None, .8, 1, W); [s.screw(2.6, T(x, Y - 15, t * 7) @ flip(t), ST) for t in (-1, 1)]
    s.add(hull([(12, 8, 19, 5, 2, 2), (152, 8, 19, 5, 2, 2)], 2), K, None, .8, 1, W)  # the bar both rings stand on
    for i in range(12): s.add(box(.5, 2.6, .5, 0, 0, 0), "G_White", T(72, Y + 20, 0) @ RY(i * 30) @ T(8.7, 0, 0) @ RY(90))
    needle(G.part("front", (-66, -6, 0)), 652, 8, 25, 4.6)  # low: it must not stand in the picture of the telescope
    w = G.part("stock"); hole = (ext(fil([(-214, -44, 12), (-356, -52, 14), (-356, -112, 14), (-322, -104, 14)], 12, 5), 90, -45), None)
    ridgeback_wood(w, [(-388, -38, -138, 15.6), (-350, -33, -131, 16.6), (-290, -27, -116, 17.2), (-236, -22, -102, 18)], PW, P, [hole]); butt(w, -386, -88, 49.6, 15.8, pad=18)
    w.add(loft([[(x, y, z) for y, z in fil([(-26.6 + d, -13.4 - d), (-26.6 + d, 13.4 + d), (-46, 17.2 + d), (-46, -17.2 - d)], 5, 4)] for x, d in ((-226, .6), (-229, 1.8), (-330, .2), (-333, -.8))]), LE, None, sharp=60)
    for t in (-1, 1): [w.add(torus(1.1, .4, 12, 4), D, T(-238 - i * 13, -40, t * 17.6)) for i in range(7)]; [w.add(sweep([(104 + i * 14, -17, t * (19.6 - i * .05)), (116 + i * 14, -17, t * (19.5 - i * .05))], 1.0, 5), PI) for i in range(9)]
    return G.build()


# ------------------------------------------------------------------------------------------------ the Foundry
def foundry_ribs(r, n, x0, R, mat, hot, edge):
    for i in range(n): q = R - abs(i - n * .42) * .5; r.add(lathe(fil([(11, 0), (q, 0), (q, 3.6), (11, 3.6)], 1.2, 2), 40, True), mat if i < n - 2 else hot, AX(x0 + i * 9.4), .5, 1, edge, sharp=46)


def foundry_rod(r, x1, mat, edge, clip): r.add(lathe(fil([(0, 0), (8, 0), (8, x1 - 310), (6, x1 - 306), (0, x1 - 306)], .8, 2), 26), mat, AX(306, -28), .3, 1, edge); r.add(hull([(x1 - 14, 20, 10, -37, 7, 8), (x1 + 2, 20, 10, -37, 7, 8)], 5), clip, None, 1, 2, edge)


def foundry_foot(f, mat, edge): f.add(hull([(484, 12, 16, 8, 2, 2), (504, 12, 16, 8, 2, 2)], 3), mat, None, .8, 1, edge)


def foundry_new():
    G = Gun("FoundryNew"); e = 564 + REACH["foundry"][0]; r = G.part("barrel"); tube(r, 126, e - 4, 13.6, 10.8, 4.1, D, CE, deep=90); foundry_ribs(r, 17, 316, 26, BR, "G_Ember", BO); foundry_rod(r, 560, "G_Nickel", NB, BR)
    r.add(lathe(fil([(9, 0), (15.4, 0), (17, 30), (17, 46), (9, 46)], 1.4, 2), 36, True), "G_Nickel", AX(e - 46), .5, 1, NB, cuts=[(hull([(x, 50, 4, -4, 1.8, 1.8), (x + 6, 50, 4, -4, 1.8, 1.8)], 2), None) for x in (e - 38, e - 27, e - 16)], cutmat="G_Void", limit=46)
    s = G.part("sight", (0, 22, 0)); s.add(hull([(-94, 26, 27, 20, 3, 1), (-62, 26, 27, 20, 3, 1)], 3), BR, None, .8, 1, BO); leaf(s, -80, 26, 42.2, 20, 5.0); f = G.part("front", (0, 22, 0)); foundry_foot(f, BR, BO); bar(f, 494, 14, 42, 5.2, 11)
    w = G.part("stock"); w.add(ext(fil([(-102, 14, 6), (-250, 16, 20), (-372, 8, 8), (-382, -122, 10), (-356, -128, 10), (-250, -78, 30), (-150, -36, 20), (-102, -22, 3)], 3, 4), 40, -20), RW, None, 6, 4, limit=40, sharp=50)
    foundry_forearm(w, RW); w.add(hull([(-392, 44, 11, -130, 7, 9), (-378, 44, 11, -129, 7, 9)], 5), BR, None, 1.4, 2, BO); w.add(hull([(-126, 42, 17, -30, 7, 7), (-102, 41, 18, -27, 7, 7)], 5), BR, None, 1, 2, BO); [w.screw(3.4, T(-114, -4, t * 21.0) @ flip(t), ST) for t in (-1, 1)]; half_rings(w, (136, 298), -25.4, 21.4, 23.0, BR, 1.6)
    for t in (-1, 1): w.add(lathe(fil([(0, 0), (11, 0), (11, 1.2), (9.6, 1.8), (0, 1.8)], .3, 1), 34), BR, T(-250, -28, t * 20) @ flip(t)); w.text("7", 11, "G_BoneInk", T(-250, -32.4, t * 21.9) @ flip(t), .2); [w.add(sweep([(150 + i * 13, -14, t * 24.1), (150 + i * 13, -38, t * 22.6)], .8, 5), "G_RedWoodInk") for i in range(11)]
    return G.build()


def foundry_forearm(w, mat): w.add(loft([oval(x, y, hh, hw, 32, 2.7) for x, y, hh, hw in curve([(128, -24, 18, 19), (134, -25, 22, 23.4), (190, -26, 23, 24.4), (250, -26, 22.4, 24), (294, -25, 20, 21.6), (306, -25, 17, 19)], 4)]), mat, None, cuts=[(hull([(116, 30, 40, -11, 1, 9), (330, 29, 40, -11, 1, 9)], 5), None)], cutmat=mat, sharp=46)


def foundry_two():
    G = Gun("FoundryTwo"); e = 564 + REACH["foundry"][1]; r = G.part("barrel"); tube(r, 126, e - 20, 13.8, 11.4, 4.1, K, W, deep=70); foundry_ribs(r, 7, 316, 23.5, K, P, W); foundry_rod(r, 414, D, W, P)
    r.add(lathe([(9, 0), (13, 0), (13.4, 8), (19.5, 44), (19.5, 46), (18, 46), (11, 10), (9, 8)], 40, True), P, AX(e - 46), .4, 1, W, sharp=40); r.add(torus(18.8, .7, 40, 6), W, AX(e))   # a funnel that hides the flash
    s = G.part("sight", (0, 22, 0)); s.add(hull([(-94, 26, 27, 20, 3, 1), (-62, 26, 27, 20, 3, 1)], 3), P, None, .8, 1, W); peep(s, -80, 42, 26, 9.0, 2.6, 6.2); f = G.part("front", (0, 22, 0)); foundry_foot(f, P, W); needle(f, 494, 14, 42.8, 5.2)
    for t in (-1, 1): f.add(ext(fil([(487, 12), (502, 12), (499, 38, 3), (490, 38, 3)], 1, 2), 2.2, -1.1), P, T(0, 0, t * 7.8) @ RX(-t * 5), .5, 1, W)
    w = G.part("stock"); foundry_forearm(w, PW); w.add(hull([(-128, 37, 15.4, -29, 7, 7), (-102, 37, 17, -26, 7, 7)], 5), P, None, 1, 2, W); [w.screw(3.4, T(-114, -4, t * 18.6) @ flip(t), W) for t in (-1, 1)]
    rods(w, [(-118, 0), (-200, -1), (-330, -4), (-352, -8), (-364, -20), (-367, -50), (-366, -104), (-360, -118), (-346, -120), (-310, -104), (-220, -60), (-118, -16)], [(-164, -.6), (-240, -1.8), (-324, -3.8)], 12, 5.0, 9.0); butt(w, -364, -58, 62, 13, pad=20)
    for t in (-1, 1): [w.add(sweep([(146 + i * 15, -24, t * 24.6), (158 + i * 15, -24, t * 24.6)], 1.1, 5), PI) for i in range(10)]
    return G.build()


NEW = {"nightowl": nightowl_new, "magistrate": magistrate_new, "typist": typist_new, "stevedore": stevedore_new, "ridgeback": ridgeback_new, "foundry": foundry_new}
TWO = {"nightowl": nightowl_two, "magistrate": magistrate_two, "typist": typist_two, "stevedore": stevedore_two, "ridgeback": ridgeback_two, "foundry": foundry_two}


def put(B, x, names):
    """Writes the pieces of these guns into a glb, each a child of the old piece and at its place (make_three.py, make_last.py)."""
    for kind, D_ in (("new", NEW), ("two", TWO)):
        for g in names:
            G = D_[g]()
            for k, o in G.obj.items(): P_, N, mm, _ = x.arrays(o); B.put(f"{g}_{kind}_{k}", f"{g}_{k}", x.Matrix.Identity(4), P_ - x.np.array(G.piv[k]), N, mm, x.VIEW, x.lit(P_, N, x.tree([o])))
