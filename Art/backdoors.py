"""The four back doors of phase 4, step 3, where he breaks in at night: Canal Hardware, Ackerly, Halloran and the side gate of Low Tide Salvage.
Metres. Frame of every door: the middle of it on the outer face of the wall, out to -y, where he stands. Hinges at x -.5, the lock at x .5, and it opens inwards.
frame: what always stands there. leaf: the door, shut, pried or open. niche: the store room 1.2 m deep of Halloran and of the yard; behind the other two lies the real storeroom. goods: the pieces that go one by one.
HOLE is the opening that make_town.py cuts into the walls; PLACES is where the doors stand in the town (x, y, yaw), SHELF where the pieces stand in the frame of the door."""
import math
import random
from kit import buildings as B
from nr_mesh import MATS
import halloran as H
import stores as S
from stores import card
MATS.setdefault("TwnSplinter", (None, (.23, .135, .06), .9, 0, 0)); MATS.setdefault("TwnCarton", (None, (.19, .115, .055), .9, 0, 0)); MATS.setdefault("TwnCopper", (None, (.36, .13, .055), .3, 1, 0))  # as in Art/unreal/make_town.py
T, put, M, PI = B.T, B.put, B.Mesh, math.pi
HOLE = (-.56, .56, 0, 2.14); FLOOR = .03
PLACES = {"Hardware": (-66.54, -32.2, 0), "Coats": (26.4, -32.2, 0), "Radio": (28.4, 36.24, 0), "Scrap": (69.0, -37.32, 180)}
LOOK = {"Hardware": ("PaintGreen", "BldOak", ["CANAL HARDWARE", "DELIVERIES"]), "Coats": ("PaintMaroon", "BldOak", ["ACKERLY", "RING TWICE"]), "Radio": (H.NAVY, "Iron", ["HALLORAN", "REPAIRS IN FRONT"]), "Scrap": ("BldGalv", "Iron", ["NO ENTRY", "DOG"])}
SHELF = ((-.27, .98, .665), (.27, .98, .665), (-.27, .98, 1.165), (.27, .98, 1.165))


def scratches(m, x, z, r, y=-.004):
    """What a bar leaves on steel: bright lines, no splinters."""
    for k in range(7): a, L = z - .1 + .032 * k, r.uniform(.03, .10); m.face([(x - L, y, a + r.uniform(-.03, .03)), (x, y, a), (x, y, a + .006), (x - L, y, a + .004)], "Chrome")


def torn(m, x, z0, z1, r, way, out=.05, y=-.004):
    """Torn wood along an edge at x: thin slivers of many lengths, all with the grain, some bent out. way: to which side of the edge they lie."""
    for k in range(34):
        z, L, t = r.uniform(z0, z1), r.uniform(.03, .13), r.uniform(.0025, .006); a = x + way * r.uniform(0, .05); lean = way * r.uniform(-.012, .03); e = y - r.uniform(0, out) * (r.random() < .5)
        m.face([(a - t, y, z), (a + t, y, z), (a + lean + .001, e - .002, z + L)], "TwnSplinter"); m.face([(a + t, y, z), (a + lean + .001, e - .002, z + L), (a + t * .5, y + .006, z)], "BldOak")


def carton(m, x0, x1, y0, y1, z0, z1, k):
    """A box of cardboard with a strip of tape and a paper on it."""
    m.box(x0, x1, y0, y1, z0, z1, "TwnCarton"); c = (x0 + x1) / 2; m.box(c - .022, c + .022, y0 - .002, y0, z1 - .09, z1, "BldHide", "b"); m.box(c - .022, c + .022, y0, y1, z1, z1 + .002, "BldHide", "d")
    if k % 2: m.box(x0 + .03, x0 + .11, y0 - .003, y0, z0 + .04, z0 + .09, "BldLinen", "b"); m.box(x0 + .04, x0 + .10, y0 - .004, y0 - .003, z0 + .060, z0 + .066, "BldInk", "b")


def planks(m, w, h, mat, iron):
    m.box(0, w, .034, .046, 0, h, "BldInk")
    for k in range(5): a = k * w / 5; m.box(a + .004, a + w / 5 - .004, 0, .04, 0, h, mat)
    for z in (.28, 1.05, 1.82): m.box(0, w, -.014, 0, z - .045, z + .045, iron); [B.ball(m, .010, (w * (k + .5) / 5, -.014, z), iron, 6, 3) for k in range(5)]


def leaf(name, state):
    """state 0 shut, 1 pried: it stands a hand wide open and the wood at the lock is torn, 2 open."""
    m, (mat, iron, says) = M(f"SM_Back_{name}_{('Shut', 'Pried', 'Open')[state]}"), LOOK[name]; w, h, s = 1.0, 2.07, M("leaf")
    if name == "Scrap":                                    # a gate: an iron frame with waves of sheet, and bars above
        B.frame(s, 0, w, 0, h, .06, 0, .045, "Iron"); s.box(.05, w - .05, .0, .045, 1.02, 1.07, "Iron")
        for k in range(15): a = .06 + k * .0587; s.box(a, a + .0587, .014 if k % 2 else .026, .032 if k % 2 else .040, .05, 1.48, "BldRust" if k in (3, 10) else mat)
        for k in range(8): s.tube([(.12 + .11 * k, .022, 1.48), (.12 + .11 * k, .022, h - .05)], .010, "Iron", 6)
        s.box(.05, w - .05, 0, .045, 1.46, 1.51, "Iron")
    elif name == "Coats":                                  # four panels
        s.box(0, w, .006, .04, 0, h, mat)
        for a, b in ((.10, .46), (.54, .90)):
            for c, d in ((.14, .90), (1.06, 1.92)): B.frame(s, a, b, c, d, .035, -.008, .006, mat); s.box(a + .06, b - .06, -.002, .006, c + .06, d - .06, mat, "b")
    elif name == "Radio":                                  # steel with a peephole
        s.box(0, w, 0, .045, 0, h, mat); [s.box(0, w, -.008, 0, z - .03, z + .03, "Iron", "b") for z in (.10, .72, 1.34, 1.97)]; [B.ball(s, .010, (.06 + .126 * k, -.008, z), "Chrome", 6, 3) for k in range(8) for z in (.10, .72, 1.34, 1.97)]; B.turn(s, [(.018, 0), (.018, .006), (.010, .008), (0, .004)], "Brass", n=12, M=T(w / 2, 0, 1.56, 0, 90))
    else: planks(s, w, h, mat, iron)
    card(s, .5, -.022 if name != "Scrap" else -.004, 1.20 if name != "Radio" else 1.03, says, .46, .19, "BldCreamInk", "PaintRed" if name == "Scrap" else "BldInk", .05)
    if state != 1: s.box(w - .11, w - .05, -.02, 0, .92, 1.10, "Brass"); B.ball(s, .028, (w - .08, -.055, 1.04), "Brass", 10, 6); s.tube([(w - .08, 0, 1.04), (w - .08, -.05, 1.04)], .010, "Brass", 6); s.box(w - .086, w - .074, -.024, -.02, .945, .975, "BldInk", "b")
    else:                                                  # the lock hangs on one screw, the edge is splintered
        t = M("lock"); t.box(-.03, .03, -.016, .0, -.09, .09, "Brass"); B.ball(t, .028, (0, -.05, .03), "Brass", 10, 6); put(s, t, T(w - .10, -.006, 1.00, 0, 0, 24))
        r = random.Random(5); s.box(w - .055, w + .001, -.003, .047, .90, 1.16, "BldInk")
        if name in ("Radio", "Scrap"): scratches(s, w - .02, 1.02, r, -.012)
        else: torn(s, w - .004, .86, 1.10, r, -1); torn(s, w - .004, .90, 1.04, r, -1, .03)
    put(m, s, T(-.5, .13, FLOOR, (0, 13, 99)[state]))
    if state:                                              # what the bar did to the frame
        r = random.Random(9); wood = name not in ("Radio", "Scrap"); m.box(.50, .535, .02, .13, .93, 1.13, "BldInk")
        if not wood: scratches(m, .56, 1.02, r, .024)
        else: torn(m, .505, .84, 1.10, r, 1, .05, .024); torn(m, .505, .90, 1.04, r, 1, .03, .024)
        for k in range(7): a = r.uniform(0, PI); x, y = r.uniform(-.1, .6), r.uniform(-.55, -.06); L = r.uniform(.03, .09); m.box(x, x + L, y, y + .012, 0, .008, "TwnSplinter" if wood else "BldRust")
    return m


def frame(name, lit=False):
    """The frame, the step, the window over the door and the lamp beside it; at Halloran's the bell too. lit: only the window, with somebody awake behind it."""
    mat, iron, _ = LOOK[name]; x0, x1, z0, z1 = HOLE; a, b, c, d = -.50, .50, 2.46, 3.02
    if lit:
        m = M(f"SM_Back_{name}_Awake"); m.box(a + .03, b - .03, -.020, -.014, c + .03, d - .03, "BldShadeGlow", "b"); m.box(a + .03, a + .24, -.024, -.020, c + .03, d - .03, "BldDrapeLit", "b"); m.box(b - .20, b - .03, -.024, -.020, c + .03, d - .03, "BldDrapeLit", "b")
        for x in (0,): m.box(x - .014, x + .014, -.030, -.024, c + .03, d - .03, "BldLimeDark", "b")
        m.box(a + .03, b - .03, -.030, -.024, 2.72, 2.745, "BldLimeDark", "b"); return m
    m = M(f"SM_Back_{name}_Frame"); wood = "BldOak" if name in ("Hardware", "Coats") else "Iron"
    B.reveal(m, x0, x1, z0, z1, .30, "BldBrickSoot" if name != "Radio" else "BldPlasterWarm"); B.frame(m, x0, x1, FLOOR, z1, .055, .03, .14, wood); m.box(x0 - .10, x1 + .10, -.16, .30, 0, FLOOR, "BldLimeDark"); m.box(x0 - .12, x1 + .12, -.05, .02, z1, z1 + .16, "BldLimeDark")
    B.frame(m, a, b, c, d, .05, -.035, 0, "BldLimeDark"); m.box(a - .06, b + .06, -.07, 0, c - .07, c, "BldLimeDark"); m.box(a + .03, b - .03, -.012, 0, c + .03, d - .03, "BldVitro", "b"); m.box(-.014, .014, -.02, -.012, c + .03, d - .03, "BldLimeDark", "b"); m.box(a + .03, b - .03, -.02, -.012, 2.72, 2.745, "BldLimeDark", "b")
    m.tube([(-.86, 0, 2.52), (-.86, -.16, 2.56), (-.86, -.26, 2.46)], .012, "Iron", 6); B.turn(m, [(.02, .12), (.05, .08), (.13, 0), (.12, .005), (.04, .07)], "Iron", (-.86, -.26, 2.34), 16); B.ball(m, .035, (-.86, -.26, 2.36), "BldBulb", 8, 5); m.box(-.89, -.83, -.02, 0, 2.47, 2.57, "Iron")
    if name == "Radio":                                    # the bell above the door at the right, its wire runs over the door and down at the left
        B.turn(m, [(.13, 0), (.125, .03), (.09, .06), (.03, .075), (0, .075)], "PaintRed", n=22, M=T(.82, -.02, 2.62, 0, 90)); m.box(.76, .88, -.05, 0, 2.38, 2.48, "BldVitro"); m.tube([(.82, -.04, 2.48), (.82, -.07, 2.53)], .008, "Chrome", 5); B.ball(m, .014, (.82, -.075, 2.54), "Chrome", 6, 4)
        m.tube([(.76, -.012, 2.42), (.62, -.012, 2.36), (-.70, -.012, 2.36), (-1.10, -.012, 2.36), (-1.10, -.012, 1.56)], .009, "BldInk", 5); m.tube([(-1.10, -.012, 1.24), (-1.10, -.012, .35), (-1.10, .02, .30)], .009, "BldInk", 5)
        for p in ((-.3, 2.36), (.3, 2.36), (-1.1, 2.0), (-1.1, .8)): m.box(p[0] - .018, p[0] + .018, -.024, 0, p[1] - .012, p[1] + .012, "Chrome")
        m.box(-1.15, -1.05, -.035, 0, 1.56, 1.68, "Iron"); m.box(-1.14, -1.06, -.030, 0, 1.18, 1.25, "Iron")
    return m


def wire(cut):
    m = M("SM_Back_Radio_Wire" + ("_Cut" if cut else ""))
    if not cut: m.tube([(-1.10, -.018, 1.57), (-1.10, -.026, 1.40), (-1.10, -.018, 1.24)], .011, "PaintRed", 6); return m
    for z0, z1, g in ((1.57, 1.44, 1), (1.24, 1.35, -1)): m.tube([(-1.10, -.018, z0), (-1.10 + .015 * g, -.04, (z0 + z1) / 2), (-1.10 + .05 * g, -.085, z1)], .011, "PaintRed", 6); m.tube([(-1.10 + .05 * g, -.085, z1), (-1.10 + .062 * g, -.105, z1 - .012 * g)], .005, "BldGold", 5)
    return m


def niche(name):
    """Halloran's store room and the lock-up of the yard: 1.2 m deep, seen from the door."""
    m, r = M(f"SM_Back_{name}_Room"), random.Random(name); walls, wood = ("BldPlasterWarm", "BldOak") if name == "Radio" else ("BldBrickSoot", "BldRust")
    B.inbox(m, -1.15, 1.15, .30, 1.21, FLOOR, 2.5, walls, walls, "BldOak" if name == "Radio" else "BldTar", walls)
    if name == "Scrap": m.box(-1.17, 1.17, .02, 1.23, 0, 2.52, "BldOak", "fd")  # its outside, seen from within the garage
    for z in (.64, 1.14, 1.66): m.box(-1.13, 1.13, .78, 1.20, z, z + .025, wood); [m.box(x - .02, x + .02, .80, .84, FLOOR, 1.66, wood) for x in (-.56, .56)] if z < 1 else None
    for x in (-.86, .86):                                  # what nobody takes, at the sides and above
        for z in (.665, 1.165): carton(m, x - .2, x + .18, .84, 1.16, z, z + r.uniform(.2, .36), int(z * 10 + x))
    for k in range(6): a = -1.05 + .36 * k; m.box(a, a + r.uniform(.24, .33), .84, 1.18, 1.685, 1.685 + r.uniform(.18, .42), ["BldHide", "BldOak", "TwnCarton"][k % 3] if name == "Radio" else ["BldRust", "PaintGreen", "BldRust"][k % 3])
    for x in (-.5, .05, .55): m.box(x - .2, x + .22, .84, 1.17, FLOOR, FLOOR + r.uniform(.25, .42), "BldOak" if name == "Radio" else "BldRust")
    m.tube([(0, .62, 2.5), (0, .62, 2.28)], .006, "Iron", 5); B.ball(m, .035, (0, .62, 2.25), "BldBulb", 10, 6)
    return m


def goods(name, k):
    """One piece; its front looks to -y, origin under its middle."""
    m = M(f"SM_Back_{name}_{k + 1}")
    if name == "Radio":
        if k < 2: r = B.radio(1 + k); r.mats = ["TwnTune" if q == "BldDial" else q for q in r.mats]; put(m, r, T(0, 0, 0, 0, 0, 0, 1.15))
        else:                                              # a set of walnut, .45 x .25 x .30
            B.rbox(m, -.225, .225, -.125, .125, .012, .30, .02, "BldWalnut"); m.box(-.23, .23, -.13, .13, 0, .018, "BldOak"); m.box(-.19, .02, -.131, -.125, .07, .25, "BldFelt", "b"); [m.box(-.17 + .045 * i, -.16 + .045 * i, -.138, -.131, .06, .26, "BldOak", "b") for i in range(5)]
            m.box(.05, .20, -.131, -.125, .15, .25, "TwnTune", "b"); B.frame(m, .045, .205, .145, .255, .010, -.136, -.125, "Brass"); [B.turn(m, [(.018, 0), (.016, .02), (0, .022)], "BldBake", n=10, M=T(.085 + .08 * i, -.125, .085, 0, 90)) for i in range(2)]
    elif k == 0:                                           # a brass lamp of a car
        B.turn(m, [(0, -.12), (.05, -.11), (.10, -.05), (.125, .02), (.13, .05), (.12, .055)], "Brass", n=22, M=T(0, 0, .16, 0, 90)); B.turn(m, [(.118, .05), (.06, .065), (0, .068)], "BldPrismDim", n=22, M=T(0, 0, .16, 0, 90)); m.box(-.05, .05, -.04, .06, 0, .05, "Iron")
    elif k == 1:                                           # a coil of copper pipe
        for i in range(5): q = .17 - .012 * (i % 2); m.tube([(q * math.cos(a * PI / 10), q * math.sin(a * PI / 10) * .75, .02 + .036 * i) for a in range(21)], .017, "TwnCopper", 7)
    elif k == 2:                                           # a ship's bell
        B.turn(m, [(.15, 0), (.155, .012), (.135, .05), (.105, .13), (.095, .20), (.06, .235), (0, .24)], "Brass", n=24); B.turn(m, [(.136, .046), (.140, .052), (.136, .058)], "BldGold", n=24, top=False); m.tube([(-.03, 0, .235), (-.025, 0, .275), (.025, 0, .275), (.03, 0, .235)], .010, "Brass", 6)
    else:                                                  # a starter motor
        B.turn(m, [(0, -.17), (.05, -.17), (.055, -.15), (.085, -.145), (.085, .10), (.06, .11), (.05, .15), (0, .15)], "BldTin", n=20, M=T(0, 0, .09, 0, 0, 90)); B.turn(m, [(.022, .15), (.030, .16), (.030, .20), (0, .20)], "Chrome", n=10, M=T(0, 0, .09, 0, 0, 90)); m.box(-.10, .06, -.05, .05, .165, .215, "Iron"); m.tube([(-.05, -.03, .215), (-.05, -.03, .245)], .008, "TwnCopper", 6)
    return m
