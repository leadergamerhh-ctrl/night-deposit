"""What grows in the garage of Bell and Son (phase 4, step 2): the money in the safe in five sizes, and the steps 2 to 5 of the room. Frame of the house as in Art/hideout.py.
Step k adds the model SM_Home_k to all before it. Everything hangs on a wall or the ceiling, lies flat on the floor or stands on something that is solid already: the rules know nothing new."""
import math
import random
from kit import buildings as B
from nr_mesh import MATS
import hideout as H
import stores as G
T, put, M, PI, IN, F = B.T, B.put, B.Mesh, math.pi, H.IN, .35
MATS.update({"TwnBill": (None, (.17, .23, .15), .85, 0, 0), "TwnBillOld": (None, (.20, .17, .095), .95, 0, 0), "TwnBand": (None, (.60, .50, .30), .7, 0, 0), "TwnTyre": (None, (.007, .007, .0075), .7, 0, 0), "TwnRubber": (None, (.02, .02, .021), .8, 0, 0), "TwnSack": (None, (.19, .145, .085), .95, 0, 0), "TwnRug": (None, (.13, .018, .022), .95, 0, 0), "TwnRugEdge": (None, (.34, .22, .09), .95, 0, 0)})
X0, X1, Y0, Y1, _, TOP = H.SOLID["safe"][:6]
HINGE, LOW, SHELF = (X0 + .05, Y0 + .06), .14, .67          # of the door; where the lower and the upper money lies


# ---------------------------------------------------------------- the safe
def safe_body(m, mat):
    """Hollow: its door is a model of its own."""
    a, b = X0, X1; y = Y0 + .06
    for p in ((a, a + .07, y, Y1, .08, TOP), (b - .07, b, y, Y1, .08, TOP), (a + .07, b - .07, y, Y1, TOP - .07, TOP), (a + .07, b - .07, y, Y1, .08, LOW), (a + .07, b - .07, Y1 - .06, Y1, LOW, TOP - .07)): m.box(*p, mat)
    m.box(a + .04, b - .04, Y0 + .1, Y1, 0, .08, "Iron", "d"); m.box(a + .07, b - .07, y + .10, Y1 - .06, SHELF - .025, SHELF, "BldTin", "")
    for t, z, e in (("CLEAN", SHELF - .085, .03), ("DIRTY", .079, -.008)): m.box(.2 - .14, .2 + .14, y + e - .004, y + e + .004, z, z + .07, "BldCreamInk"); B.letters(m, t, .2, y + e - .006, z + .013, .045, "PaintRed" if e < 0 else "PaintGreen", w=.03, gap=.45, t=.008)


def safe_door():
    """Origin: the hinge at the floor; shut it lies along +x."""
    m = M("SM_Home_SafeDoor"); w, h0, h1 = X1 - X0 - .10, .10, TOP - .02; c = .2 - HINGE[0]; B.rbox(m, 0, w, -.03, .05, h0, h1, .02, "BldCast"); B.frame(m, .03, w - .03, h0 + .05, h1 - .05, .015, -.045, -.03, "BldGold", skip="")
    B.turn(m, [(.075, 0), (.07, .03), (.03, .05), (0, .052)], "Brass", n=20, M=T(c, -.03, .82, 0, 90)); B.turn(m, [(.03, 0), (.03, .05), (0, .055)], "Chrome", n=12, M=T(c, -.03, .52, 0, 90))
    for k in range(3): s = M("w"); s.box(-.13, .13, -.02, 0, -.012, .012, "Chrome", ""); put(m, s, T(c, -.065, .52, ry=60 * k))
    m.box(.06, w - .06, .05, .07, h0 + .08, h1 - .08, "BldTin", "f"); [m.tube([(w - .09, .075, z), (w + .012, .03, z)], .016, "Chrome", 8) for z in (.3, .62, .94)]; m.tube([(w - .12, .085, .25), (w - .12, .085, 1.0)], .012, "Brass", 6)
    for z in (.25, 1.0): m.tube([(-.01, -.01, z - .06), (-.01, -.01, z + .06)], .024, "Iron", 8)
    return m


def bundle(m, x, y, z, a=0.0):
    """New notes, a hundred to a paper band: a brick with sharp edges."""
    s = M("b"); s.box(-.08, .08, -.034, .034, 0, .024, "TwnBill"); s.box(-.019, .019, -.0355, .0355, -.0005, .0255, "TwnBand"); put(m, s, T(x, y, z, a))


def roll(m, x, y, z, a, mat="TwnBillOld"):
    s = M("r"); s.tube([(-.036, 0, .026), (.036, 0, .026)], .026, mat, 10); s.tube([(-.006, 0, .026), (.006, 0, .026)], .028, "PaintRed", 10); put(m, s, T(x, y, z, a))


def note(m, x, y, z, a, b, c, mat):
    s = M("n"); s.face([(-.075, -.032, 0), (0, -.034, .012), (0, .034, .012), (-.075, .032, 0)], mat); s.face([(0, -.034, .012), (.075, -.032, -.002), (.075, .032, .003), (0, .034, .012)], mat)
    s.face([(-.075, .032, -.001), (0, .034, .011), (0, -.034, .011), (-.075, -.032, -.001)], mat); s.face([(0, .034, .011), (.075, .032, .002), (.075, -.032, -.003), (0, -.034, .011)], mat); put(m, s, T(x, y, z, a, b, c))


def clean(k):
    """Straight from the bank: bundles in straight stacks."""
    m, r = M(f"SM_Pile_Clean_{k}"), random.Random(40 + k); n = (2, 7, 14, 26, 44)[k - 1]; cols = 4; rows = (1, 2, 2, 3, 4)[k - 1]; y0 = Y0 + .215
    for q in range(n): i, j, l = q % cols, q // cols % rows, q // cols // rows; bundle(m, X0 + .165 + .19 * i, y0 + .078 * j, SHELF + .0245 * l, r.uniform(-2, 2))
    return m


def dirty(k):
    """Off the street: rolls in rubber bands, loose notes, and a sack when there is much of it."""
    m, r = M(f"SM_Pile_Dirty_{k}"), random.Random(60 + k); y0, y1 = Y0 + .11, Y1 - .12
    R = (.08, .17, .25, .30, .33)[k - 1]; hi = (.0, .03, .08, .15, .26)[k - 1]
    def spot(): a, d = r.uniform(0, 2 * PI), r.random() ** .5; x, y = .2 + R * d * math.cos(a), Y0 + .30 + min(R, .17) * d * math.sin(a); return x, y, LOW + .003 + hi * (1 - d * d)
    if hi: B.turn(m, [(1, 0), (.82, .36), (.45, .78), (0, 1)], "TwnBillOld", n=14, M=T(.2, Y0 + .30, LOW) @ B.Matrix.Diagonal((R, min(R, .17), hi, 1)))
    for _ in range((3, 9, 18, 34, 56)[k - 1]): x, y, z = spot(); note(m, x, y, z + .012, r.uniform(0, 180), r.uniform(-22, 22), r.uniform(-22, 22), r.choice(["TwnBillOld", "TwnBillOld", "TwnBill"]))
    for _ in range((2, 4, 7, 11, 16)[k - 1]): x, y, z = spot(); roll(m, x, y, z + .006, r.uniform(0, 180))
    if k >= 3:
        for x, s in ((X0 + .20, 1), (X1 - .19, .86))[:1 + (k > 4)]: B.turn(m, [(.09 * s, 0), (.115 * s, .05), (.11 * s, .17 * s), (.07 * s, .24 * s), (.035, .27 * s), (.06, .32 * s), (.05, .33 * s), (0, .30 * s)], "TwnSack", (x, Y1 - .20, LOW), 14); m.tube([(x + .04 * math.cos(a * PI / 6), Y1 - .20 + .04 * math.sin(a * PI / 6), LOW + .27 * s) for a in range(13)], .006, "TwnBand", 5)
    return m


# ---------------------------------------------------------------- the room
def lamp(m, x, y, z): G.shade(m, x, y, 4.68, z)


def on_left(s, y, z): return T(-IN, y, z, 90)                # a thing drawn facing -y, hung on the left wall
def on_right(y, z): return T(IN, y, z, -90)


def step2():
    """Light, and a stove made out of the oil drum."""
    m = M("SM_Home_2"); x0, x1, y0, y1, _, h = H.SOLID["oil drum"][:6]; x, y = (x0 + x1) / 2, (y0 + y1) / 2
    m.box(x1 - .05, x1 + .015, y - .17, y + .17, .24, .62, "Iron"); [m.box(x1 + .012, x1 + .018, y - .12, y + .12, .30 + k * .075, .335 + k * .075, "BldFoot", "l") for k in range(4)]; m.tube([(x1 + .015, y + .13, .40), (x1 + .05, y + .13, .40), (x1 + .05, y + .13, .50), (x1 + .015, y + .13, .50)], .010, "Chrome", 6)
    m.box(x1 - .05, x1 + .012, y - .12, y + .12, .08, .17, "Iron"); m.box(x1 + .010, x1 + .014, y - .09, y + .09, .11, .14, "BldFoot", "l"); B.turn(m, [(.30, .885), (.31, .90), (.30, .92), (0, .925)], "Iron", (x, y, 0), 20)
    m.tube([(x - .08, y - .08, .92), (x - .08, y - .08, 4.69)], .085, "BldGalv", 14)
    for z in (1.5, 2.5, 3.5, 4.55): B.turn(m, [(.095, 0), (.10, .02), (.10, .06), (.095, .08)], "Iron", (x - .08, y - .08, z), 16)
    B.turn(m, [(.10, 0), (.115, .03), (.105, .10), (.06, .145), (.05, .15), (.02, .16), (.022, .18), (0, .185)], "Chrome", (x + .12, y - .06, .925), 16); m.tube([(x + .21, y - .05, .97), (x + .27, y - .04, 1.03), (x + .28, y - .038, 1.06)], .014, "Chrome", 7); m.tube([(x + .12, y - .13, 1.05), (x + .12, y - .11, 1.16), (x + .12, y - .01, 1.16), (x + .12, y + .01, 1.05)], .008, "Iron", 6)
    s = M("w"); s.box(-.3, .3, -.03, 0, 0, .05, "BldOak"); G.shovel(s, -.15, -.05, -1.30 + .02); [s.tube([(q, -.05, 0), (q, -.05, -.62)], .009, "Iron", 6) for q in (.05, .15)]; put(m, s, on_left(0, 1.75, 1.72))
    for x, y, z in ((-5.5, 2.9, 3.3), (-5.5, 9.4, 3.3), (.55, 7.4, 3.3), (.55, 3.2, 3.3)): lamp(m, x, y, z)
    B.trough(m, 1.35, 4.45, 11.42, 2.52, 20); [m.tube([(x, 11.42, 2.56), (x, 11.68, 2.70)], .012, "Iron", 5) for x in (1.6, 4.2)]
    for x in (-5.5, .55): m.tube([(x, .4, 4.64), (x, 11.6, 4.64)], .016, "BldGalv", 6)
    return m


def step3():
    """A hoist with an engine on it, and shelves on every free wall."""
    m, r = M("SM_Home_3"), random.Random(12); x, y = .55, 5.96
    m.box(x - .28, x + .28, y - .16, y + .16, 3.9, 4.2, "PaintGreen"); [B.turn(m, [(.07, 0), (.07, .03), (0, .03)], "Chrome", n=14, M=T(x + q, y - .17, 4.1, 0, 90)) for q in (-.18, .18)]; B.letters(m, "1 TON", x, y - .165, 3.95, .08, "BldGold", w=.05, t=.012)
    for q in (-.05, .05): m.tube([(x + q, y, 3.9), (x + q, y, 3.42)], .012, "BldGalv", 6)
    m.box(x - .09, x + .09, y - .05, y + .05, 3.30, 3.44, "PaintRed"); m.tube([(x, y, 3.30), (x, y, 3.24), (x + .04, y, 3.20), (x, y, 3.16)], .018, "Chrome", 7); [m.tube([(x, y, 3.18), (x + e, y + f, 2.98)], .010, "BldGalv", 5) for e in (-.28, .28) for f in (-.14, .14)]
    B.rbox(m, x - .36, x + .36, y - .19, y + .19, 2.56, 2.86, .04, "BldGalv"); [B.slab(m, [(x - .34, 2.84), (x + .34, 2.84), (x + .32, 2.99), (x - .32, 2.99)], y + g * .15 - .06, y + g * .15 + .06, "PaintRed", back=True) for g in (-1, 1)]; m.box(x - .30, x + .30, y - .13, y + .13, 2.44, 2.56, "Iron"); B.turn(m, [(.12, 0), (.12, .05), (.03, .05)], "Chrome", n=18, M=T(x - .36, y, 2.66, -90, 90))
    for k in range(4): [m.tube([(x - .25 + k * .165, y + g * .2, 2.86), (x - .25 + k * .165, y + g * .28, 2.80), (x - .25 + k * .165, y + g * .28, 2.62)], .026, "BldRust", 7) for g in (-1, 1)]
    m.tube([(x + .5, y - .1, 3.95), (x + .5, y - .1, 2.2)], .006, "Chrome", 5)
    # the left wall: three long boards with tins, caps and boxes, tyres on a pole above
    a, b = 7.0, 10.4
    for z in (1.50, 2.02, 2.54):
        m.box(-IN, -IN + .18, a, b, z, z + .035, "BldOak"); [m.bar((-IN + .01, v, z - .18), (-IN + .16, v, z), .03, "Iron") for v in (a + .15, (a + b) / 2, b - .15)]; v = a + .12
        while v < b - .25:
            k = r.randrange(5)
            if k < 2: [G.tin(m, -IN + .092, v + .19 * q, z + .035, r.choice(["PaintRed", "PaintGreen", "BldCreamInk", "BldGold", "BldDenim"])) for q in range(2)]; v += .42
            elif k == 2: w = r.uniform(.3, .42); m.box(-IN + .02, -IN + .175, v, v + w, z + .035, z + r.uniform(.2, .32), r.choice(["BldOak", "PaintMaroon", "BldHide"])); m.box(-IN + .175, -IN + .178, v + w / 2 - .06, v + w / 2 + .06, z + .09, z + .15, "Paper", "l"); v += w + .05
            elif k == 3: s = M("h"); G.hub(s, 0, -.10, 0, .165, 14); put(m, s, on_left(0, v + .17, z + .20)); v += .37
            else: s = M("t"); G.toolbox(s, 0, 0, 0, r.choice(["PaintRed", "BldRust", "PaintGreen"])); put(m, s, T(-IN + .095, v + .25, z + .035, 90, s=.72)); v += .52
    m.tube([(-IN + .2, a + .05, 3.42), (-IN + .2, b - .05, 3.42)], .03, "BldGalv", 8); [m.bar((-IN, v, 3.5), (-IN + .2, v, 3.42), .05, "Iron") for v in (a + .1, b - .1)]; [B.turn(m, [(.20, .02), (.26, 0), (.32, .02), (.335, .06), (.335, .11), (.32, .15), (.26, .17), (.20, .15)], "TwnTyre", n=22, M=T(-IN + .22, a + .28 + .215 * k, 3.25, 0, 90), top=False) for k in range(14)]
    # over the kit: one more board with ropes and cases
    m.box(5.95, IN, 4.4, 7.2, 2.72, 2.76, "BldOak"); [m.bar((IN, v, 2.35), (6.1, v, 2.72), .04, "Iron") for v in (4.5, 7.1)]; [put(m, B.suitcase(.55, .36, .17, c), T(6.33, v, 2.76, 88)) for v, c in ((4.75, "BldHide"), (4.98, "PaintMaroon"), (5.2, "BldWalnut"))]
    for k in range(3): G.coil(m, 6.3, 5.75 + .48 * k, 2.76, .2, ("BldLinen", "BldGold", "BldLinen")[k])
    # a second row of tools at the bench: saws and big spanners between the board and its lamp
    s = M("more"); [G.spanner(s, -1.35 + .17 * k, -.05, 0, .30 + .04 * k) for k in range(6)]; G.saw(s, .0, -.05, .06, .6); G.saw(s, .85, -.05, .06, .5); put(m, s, T(2.9, 11.7, 3.0)); m.box(1.4, 4.4, 11.67, 11.7, 2.94, 3.66, "BldWalnut", "b")
    return m


def frame_(m, w, h, mat="BldGold", back="BldCreamInk"): m.box(-w / 2, w / 2, -.02, 0, -h / 2, h / 2, back, "b"); B.frame(m, -w / 2, w / 2, -h / 2, h / 2, .035, -.04, 0, mat)


def page(head, sub, k):
    """A front page behind glass."""
    s, r = M("page"), random.Random(k); frame_(s, .62, .84, "BldWalnut", "Paper"); B.letters(s, "THE SORROW STAR", 0, -.022, .30, .045, "BldVitro", w=.026, gap=.3, t=.007); s.box(-.27, .27, -.022, -.02, .283, .287, "BldVitro"); n = max(len(head), 8)
    B.letters(s, head, 0, -.022, .16, .085, "BldVitro", w=.50 / n / 1.3, gap=.3, t=.014); B.letters(s, sub, 0, -.022, .09, .038, "BldVitro", w=.46 / max(len(sub), 10) / 1.3, gap=.3, t=.006); s.box(-.27, .02, -.022, -.02, -.20, .06, "BldInk"); B.poly(s, [(-.125 + a * .28, -.20 + z * .24) for a, z in B.SIL["hat"]], -.0235, "BldGhost")
    for q in range(12): s.box(.05, .27 - r.uniform(0, .03), -.022, -.02, .045 - q * .021, .050 - q * .021, "BldCurtain")
    for q in range(7): s.box(-.27, .27 - r.uniform(0, .05), -.022, -.02, -.235 - q * .021, -.230 - q * .021, "BldCurtain")
    return s


def step4():
    """A corner to sit by the radio, and what they are proud of."""
    m = M("SM_Home_4")
    m.box(2.78, 4.52, .95, 2.28, .0155, .024, "TwnRug", "d"); [m.box(*p, .024, .0255, "TwnRugEdge", "d") for p in ((2.84, 4.46, 1.01, 1.05), (2.84, 4.46, 2.18, 2.22), (2.84, 2.88, 1.05, 2.18), (4.42, 4.46, 1.05, 2.18))]; B.turn(m, [(.36, .024), (.36, .0255), (.30, .0256), (0, .0256)], "TwnRugEdge", (3.65, 1.615, 0), 28); B.turn(m, [(.27, .0256), (.27, .0262), (0, .0262)], "TwnRug", (3.65, 1.615, 0), 28)
    for k in range(7): m.box(4.12, 4.38, .44, .70, .52 + .012 * k, .531 + .012 * k, ("BldVitro", "PaintRed", "BldCreamInk", "BldInk")[k % 4])
    s = M("sc"); s.box(-.04, .04, -.02, 0, -.10, .10, "Brass"); s.tube([(0, -.02, 0), (0, -.14, -.02), (0, -.16, .06)], .010, "Brass", 6); B.turn(s, [(.12, 0), (.07, .17)], "BldShadeGlow", (0, -.16, .05), 18, top=False); [put(m, s, T(x, F, 1.95, 180)) for x in (2.95, 6.3)]
    for k, (a, b) in enumerate((((-.4, .45, 4.30), (6.6, 4.4, 4.30)), ((-.4, 4.4, 4.30), (6.6, 7.4, 4.30)))):      # a string of little bulbs under the ceiling
        P = [(a[0] + (b[0] - a[0]) * t / 24, a[1] + (b[1] - a[1]) * t / 24, 4.30 - .32 * abs(math.sin(t * PI / 8))) for t in range(25)]; m.tube(P, .007, "BldVitro", 4); [B.ball(m, .028, (p[0], p[1], p[2] - .045), ("BldBulb", "BldGlobe")[t % 2], 7, 4) for t, p in enumerate(P) if t % 2]
    # the trophies: two boards on the left wall with front pages over them
    for z in (1.50, 1.98): m.box(-IN, -IN + .18, 5.42, 6.86, z, z + .035, "BldWalnut"); m.box(-IN + .18, -IN + .184, 5.42, 6.86, z, z + .035, "BldGold", "l")
    cup = M("cup"); B.turn(cup, [(.06, 0), (.055, .03), (.018, .05), (.015, .11), (.06, .15), (.085, .26), (.08, .26), (.05, .16), (0, .14)], "Chrome", n=20); [cup.tube([(g * .07, 0, .24), (g * .12, 0, .23), (g * .115, 0, .17), (g * .06, 0, .15)], .007, "Chrome", 6) for g in (-1, 1)]
    put(m, cup, T(-IN + .10, 5.60, 1.535, 90)); put(m, cup, T(-IN + .10, 5.86, 1.535, 90, s=.75)); B.turn(m, [(.085, 0), (.08, .02), (.065, .10), (.045, .16), (.02, .18), (0, .19)], "Brass", (-IN + .085, 6.15, 1.535), 20)
    B.turn(m, [(.075, .0), (.08, .04), (.09, .07), (.095, .09), (.05, .11), (0, .11)], "BldInk", (-IN + .09, 6.45, 1.55), 20); m.box(-IN + .15, -IN + .183, 6.39, 6.51, 1.555, 1.564, "BldVitro"); m.box(-IN + .168, -IN + .178, 6.43, 6.47, 1.58, 1.62, "Brass", "l"); put(m, B.mantel_clock(0), T(-IN + .10, 6.70, 1.535, 90, s=.8))
    put(m, B.camera(), T(-IN + .10, 5.60, 2.015, 90)); put(m, B.trumpet(), T(-IN + .10, 5.98, 2.02, 90)); [bundle(m, -IN + .10, 6.40, 2.015 + .0245 * k, 90 + 3 * k) for k in range(4)]; B.turn(m, [(.05, 0), (.05, .10), (.02, .15), (.02, .21), (0, .21)], "BldLeaf", (-IN + .10, 6.68, 2.015), 12)
    for k, (h_, s_) in enumerate((("WHO ROBS", "THE WHOLE TOWN ASKS"), ("GONE", "MOREAU LOSES ALL"))): put(m, page(h_, s_, k), on_left(0, 5.78 + .74 * k, 2.72))
    # posters: the fight of Friday and a picture of the sea
    s = M("po"); frame_(s, 1.0, 1.42, "BldWalnut", "BldGold"); B.turn(s, [(.33, 0), (0, .001)], "PaintRed", n=28, M=T(0, -.021, .12, 0, 90)); B.poly(s, [(a * 1.0, -.30 + z * .74) for a, z in B.SIL["hat"]], -.024, "BldVitro"); B.letters(s, "FRIDAY", 0, -.025, .50, .13, "PaintRed", w=.085, t=.026); B.letters(s, "KID MALLOY", 0, -.025, -.48, .11, "BldVitro", w=.052, t=.020); B.letters(s, "TEN ROUNDS", 0, -.025, -.63, .07, "PaintRed", w=.038, t=.012); put(m, s, on_left(0, 2.05, 2.55))
    return m


def step5():
    """Everything polished: tiles, chrome, the name in neon, and a turning plate with the number 4 for one more car."""
    m = M("SM_Home_5"); z, n = .0178, 0; a = .58
    for i in range(13):
        for j in range(20):
            p, q = -1.45 + i * a, .37 + j * a; x1, y1 = min(p + a, IN - .01), min(q + a, 11.69)
            if p < IN - .05 and q < 11.6: m.face([(p, q, z), (x1, q, z), (x1, y1, z), (p, y1, z)], "BldTile" if (i + j) % 2 else "BldTileDark")
    for y0, y1, x, g in ((F + .01, 11.69, -IN, 1), (F + .01, 2.22, IN, -1), (3.48, 4.36, IN, -1), (7.24, 7.76, IN, -1), (10.24, 11.69, IN, -1)):
        for h in (.16, .30, 1.345): m.box(*sorted((x, x + g * .028)), y0, y1, h, h + .035, "Chrome")
    s = M("neon"); s.box(-1.45, 1.45, -.03, 0, -.42, .48, "Enamel"); B.frame(s, -1.42, 1.42, -.39, .45, .03, -.045, -.03, "Chrome", skip=""); B.letters(s, "BELL & SON", 0, -.10, -.08, .40, "NeonTeal", w=.20, gap=.34, tube=.016, post=-.03); s.tube([(-1.2, -.09, -.22), (1.2, -.09, -.22)], .014, "NeonAmber", 6); put(m, s, on_right(2.9, 3.35))
    c = (-3.0, 2.52); B.turn(m, [(1.40, .0155), (1.40, .026), (1.33, .026), (1.33, .022), (0, .0222)], "BldTin", (*c, 0), 56); B.turn(m, [(1.36, .026), (1.36, .031), (1.30, .031), (1.30, .022)], "Chrome", (*c, 0), 56, top=False)
    for k in range(16): t = PI * k / 8; m.bar((c[0] + .62 * math.cos(t), c[1] + .62 * math.sin(t), .0235), (c[0] + 1.26 * math.cos(t), c[1] + 1.26 * math.sin(t), .0235), .012, "Iron")
    B.turn(m, [(.48, .022), (.48, .0245), (0, .0246)], "PaintRed", (*c, 0), 36); s = M("four"); B.letters(s, "4", 0, 0, -.28, .56, "BldGold", w=.34, t=.085); put(m, s, T(*c, .0262, 180, -90))
    for x in (-3.0, 3.6):
        for y in (3.0, 8.85): B.turn(m, [(.05, .32), (.06, .28), (.14, .24), (.20, .14), (.20, .08), (.13, .01), (0, 0)], "BldGlobe", (x, y, 4.30), 18); B.turn(m, [(.10, .30), (.10, .38)], "Chrome", (x, y, 4.30), 16)
    for x in (-5.35, -.65):                              # chrome round the two gates
        for y in (F + .01, 11.65): m.box(x - .05, x + .05, y, y + .035, .02, 3.1, "Chrome")
    return m


def models(): return [safe_door()] + [f(k) for k in range(1, 6) for f in (clean, dirty)] + [step2(), step3(), step4(), step5()]
