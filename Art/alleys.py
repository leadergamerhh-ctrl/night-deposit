"""What hangs over the alleys, which were bare brick from the ground to the roof: fire escapes with the windows they belong to, washing on lines, vents and cables, a lamp on a wire.
All of it is higher than 2.6 m or flat on the wall, so the rules know nothing new. 0 is the wall at the ground, looking towards -y; the washing goes from y 0 across to y -5.62. Places: alley_things() in Content/Python/nr_plan.py."""
import math
import random
from kit import buildings as B
T, put, M, PI = B.T, B.put, B.Mesh, math.pi
WIDE = 5.62                                                  # from the side of a corner house to the backs of the row


def window(m, x, z, lit, r):
    """A sash window flat on the wall, with a sill, and a life behind it when it is lit."""
    w, h = .46, 1.5; m.box(x - w - .10, x + w + .10, -.07, 0, z - .10, z, "BldLimeDark", "b"); m.box(x - w - .08, x + w + .08, -.05, 0, z + h, z + h + .16, "BldLimeDark", "b"); B.frame(m, x - w, x + w, z, z + h, .05, -.045, 0, "BldSash")
    g = "BldBlindLit" if lit else "GlassDark"; m.face([(x - w, -.012, z), (x + w, -.012, z), (x + w, -.012, z + h), (x - w, -.012, z + h)], g); m.box(x - w, x + w, -.05, -.012, z + h * .5 - .02, z + h * .5 + .02, "BldSash", "b")
    if lit:
        for g in (-1, 1): m.face([(x + g * w, -.016, z), (x + g * (w - .16), -.016, z), (x + g * (w - .09), -.016, z + h), (x + g * w, -.016, z + h)][::g], "BldCurtain")
    elif r.random() < .6: m.face([(x - w, -.016, z + h * r.uniform(.45, .7)), (x + w, -.016, z + h * r.uniform(.45, .7)), (x + w, -.016, z + h), (x - w, -.016, z + h)], "BldLinen")


def escape(k, floors):
    m, r = M(f"SM_Alley_Escape_{k}"), random.Random(70 + k); W, D, I, up = 2.05, .95, "Iron", 3.3; L = [3.45 + up * f for f in range(floors)]
    for f, z in enumerate(L):
        for g in range(20): v = -.06 - (D - .1) * g / 19; m.box(-W, W, v - .014, v + .014, z - .03, z, I, "lr")
        for v in (-.05, -D): m.box(-W, W, v - .025, v + .025, z - .09, z - .03, I)
        for x in (-W, -.7, .7, W): m.box(x - .02, x + .02, -D, -.04, z - .09, z - .03, I); m.bar((x, -.02, z - .75), (x, -D + .08, z - .08), .03, I)
        for h in (.5, 1.0): m.tube([(-W, -.02, z + h), (-W, -D, z + h), (W, -D, z + h), (W, -.02, z + h)], .017, I, 6)
        for q in range(23): x = -W + 2 * W * q / 22; m.tube([(x, -D, z), (x, -D, z + 1.0)], .008 if q % 11 else .018, I, 5)
        for q in range(1, 5): [m.tube([(x, -D * q / 5, z), (x, -D * q / 5, z + 1.0)], .008, I, 4) for x in (-W, W)]
        for x in (-1.15, 1.15): window(m, x, z + .42, r.random() < (.55 if k % 2 else .4), r)
        if f + 1 < floors:                                   # the steps to the next one, along the rail
            a, b = (-1.75, 1.35) if f % 2 == 0 else (1.75, -1.35); z2 = L[f + 1]
            for v in (-.50, -D + .06): m.bar((a, v, z), (b, v, z2 - .03), .035, I); m.tube([(a, v, z + .8), (b, v, z2 + .75)], .013, I, 5)
            for q in range(1, 13): t = q / 13; x, h = a + (b - a) * t, z + (z2 - z) * t; m.box(x - .09, x + .09, -D + .06, -.50, h - .012, h + .012, I)
        # what people put out there
        s = -1 if f % 2 == 0 else 1
        for _ in range(r.randrange(1, 4)):
            x, y, c = s * r.uniform(.2, 1.8) * -1, r.uniform(-.34, -.20), r.randrange(4)
            if c < 2:
                B.turn(m, [(.07, 0), (.10, .17), (.11, .18), (.08, .17), (0, .165)], "BldClay", (x, y, z), 12); [B.ball(m, r.uniform(.05, .09), (x + r.uniform(-.07, .07), y + r.uniform(-.06, .06), z + r.uniform(.22, .42)), "BldLeaf", 7, 4) for _ in range(7)]
            elif c == 2: m.box(x - .2, x + .2, y - .13, y + .13, z, z + .24, "BldOak"); [B.turn(m, [(.035, 0), (.035, .12), (.016, .18), (.018, .22), (0, .22)], "BldChina", (x - .12 + .12 * q, y, z + .24), 9) for q in range(3)]
            else: B.turn(m, [(.16, 0), (.2, .22), (.21, .225), (.18, .21), (0, .05)], "BldGalv", (x, y, z), 14)
        if f == 1 + k % 2: m.tube([(-W, -D - .01, z + 1.02), (-.6, -D - .01, z + 1.02)], .004, "BldLinen", 3); cloth(m, r, [(-W + .15, -D - .012, z + 1.04), (-W + 1.05, -D - .012, z + 1.04)], .75, "BldRedSeat")
    z, x = L[0], W - .45                                     # the last ladder, pulled up: nobody gets on it from below
    for q in (-.19, .19): m.tube([(x + q, -D - .05, z - .55), (x + q, -D - .05, z + 1.9)], .018, I, 6)
    for q in range(9): m.tube([(x - .19, -D - .05, z - .45 + .28 * q), (x + .19, -D - .05, z - .45 + .28 * q)], .011, I, 5)
    z, x = L[-1], -W + .5                                    # and the one to the roof
    for q in (-.2, .2): m.tube([(x + q, -.16, z), (x + q, -.16, z + 4.6)], .018, I, 6)
    for q in range(15): m.tube([(x - .2, -.16, z + .25 + .3 * q), (x + .2, -.16, z + .25 + .3 * q)], .011, I, 5)
    for q in (1.2, 2.8, 4.4): m.box(x - .22, x + .22, -.17, 0, z + q, z + q + .03, I, "b")
    return m


def cloth(m, r, P, drop, mat, n=7):
    """A cloth over a line between two points, with folds; both sides."""
    (ax, ay, az), (bx, by, bz) = P; d = math.hypot(bx - ax, by - ay); u, v = -(by - ay) / d, (bx - ax) / d; f, g = r.uniform(0, 6), r.uniform(.02, .05); k = 4
    at = lambda i, j: (ax + (bx - ax) * i / n + u * g * math.sin(f + i * 1.7) * j / k, ay + (by - ay) * i / n + v * g * math.sin(f + i * 1.7) * j / k, az + (bz - az) * i / n - drop * j / k)
    for i in range(n):
        for j in range(k): q = [at(i, j), at(i + 1, j), at(i + 1, j + 1), at(i, j + 1)]; m.face(q, mat); m.face(q[::-1], mat)


def garment(m, at, e, x, kind, mat):
    """Shirts and trousers as flat shapes in the plane of the line. e: along the line; x: a small turn out of it."""
    S = {"shirt": [(-.20, 0), (.20, 0), (.44, -.30), (.33, -.40), (.21, -.24), (.23, -.72), (-.23, -.72), (-.21, -.24), (-.33, -.40), (-.44, -.30)],
         "trousers": [(-.20, 0), (.20, 0), (.25, -1.0), (.06, -1.0), (0, -.34), (-.06, -1.0), (-.25, -1.0)],
         "long": [(-.18, 0), (.18, 0), (.42, -.34), (.33, -.40), (.19, -.26), (.19, -.62), (.21, -1.28), (.05, -1.28), (0, -.74), (-.05, -1.28), (-.21, -1.28), (-.19, -.62), (-.19, -.26), (-.33, -.40), (-.42, -.34)]}[kind]
    T3 = {"shirt": [(0, 1, 4, 7), (4, 5, 6, 7), (1, 2, 3, 4), (7, 8, 9, 0)], "trousers": [(0, 1, 4), (1, 2, 3, 4), (0, 4, 5, 6)], "long": [(0, 1, 4, 12), (4, 5, 11, 12), (1, 2, 3, 4), (12, 13, 14, 0), (5, 6, 7, 8), (5, 8, 11), (8, 9, 10, 11)]}[kind]
    P = [(at[0] + x * (-b) ** 1.5, at[1] + a, at[2] + b) for a, b in S]
    for t in T3: q = [P[i] for i in t]; m.face(q, mat); m.face(q[::-1], mat)
    for g in (-.16, .16): m.box(at[0] - .012, at[0] + .012, at[1] + g - .008, at[1] + g + .008, at[2] - .05, at[2] + .025, "BldOak", "")


def line(k):
    """Two lines over pulleys; 0 is the wall of the corner house at the height of the line."""
    m, r = M(f"SM_Alley_Line_{k}"), random.Random(20 + k); sag = lambda y: -.30 * (1 - ((-y - WIDE / 2) / (WIDE / 2)) ** 2)
    for y, g in ((0, -1), (-WIDE, 1)): m.box(-.03, .03, min(y, y + g * .14), max(y, y + g * .14), -.03, .03, "Iron"); B.turn(m, [(.055, -.012), (.045, 0), (.055, .012)], "Chrome", n=14, M=T(0, y + g * .17, 0, 0, 0, 90))
    for h in (0, -.10): m.tube([(0, -.17 - (WIDE - .34) * q / 14, h * .5 + sag(-.17 - (WIDE - .34) * q / 14) * (1 if h == 0 else .6)) for q in range(15)], .006, "BldLinen", 4)
    y = -.65; kinds = (("sheet", "shirt", "shirt", "trousers"), ("long", "shirt", "sheet", "long"), ("towel", "trousers", "trousers", "shirt", "towel"))[k]
    for c in kinds:
        w = {"sheet": 1.45, "towel": .55}.get(c, .92)
        if c in ("sheet", "towel"): a, b = y, y - w; cloth(m, r, [(0, a, sag(a)), (0, b, sag(b))], 1.25 if c == "sheet" else .8, "BldChina" if c == "sheet" else r.choice(["BldRedSeat", "BldDenim", "BldGold"]), 8)
        else: garment(m, (0, y - w / 2, sag(y - w / 2)), 0, r.uniform(-.14, .14), c, {"shirt": r.choice(["BldChina", "BldLinen", "BldDenim"]), "trousers": r.choice(["BldDenim", "BldInk", "BldHide"]), "long": "BldRedSeat" if k == 1 else "BldLinen"}[c])
        y -= w + .12
    return m


def vent(k):
    """On the backs of the row: a fan in its box with a short pipe, cables on cleats, a meter. 0 is the ground."""
    m, r = M(f"SM_Alley_Vent_{k}"), random.Random(5 + k); I = "Iron"
    for j, z in enumerate((3.30, 3.37, 3.46)): m.tube([(-3.0 + 6.0 * q / 16, -.045 - .004 * j, z - .035 * math.sin(q * PI / 4) ** 2) for q in range(17)], .013 + .004 * (j == 1), "BldSash", 5)
    for q in range(5): x = -3.0 + 1.5 * q; m.box(x - .035, x + .035, -.065, 0, 3.24, 3.52, "BldChina" if k else I, "b")
    if k == 0:
        m.box(-.42, .42, -.34, 0, 3.60, 4.44, "BldGalv", "b"); B.frame(m, -.42, .42, 3.60, 4.44, .05, -.36, -.34, I); m.face([(-.37, -.342, 3.65), (.37, -.342, 3.65), (.37, -.342, 4.39), (-.37, -.342, 4.39)], "BldSash"); B.turn(m, [(.33, 0), (.35, .03), (.33, .05)], I, n=26, M=T(0, -.34, 4.02, 0, 90), top=False)
        for q in range(5): a = 2 * PI * q / 5; m.face([(.05 * math.cos(a), -.355, 4.02 + .05 * math.sin(a)), (.30 * math.cos(a - .3), -.345, 4.02 + .30 * math.sin(a - .3)), (.30 * math.cos(a + .3), -.37, 4.02 + .30 * math.sin(a + .3))][::-1], "BldTin")
        B.turn(m, [(.06, 0), (.05, .03), (0, .035)], I, n=12, M=T(0, -.355, 4.02, 0, 90)); [m.box(-.35, .35, -.375, -.367, 3.70 + .08 * q, 3.706 + .08 * q, I) for q in range(9)]
        for q in range(5): m.box(-.08 + .3 * (q % 2) - .1 * q, -.06 + .3 * (q % 2) - .1 * q, -.012, 0, 3.6 - .22 - .05 * q, 3.6, "BldRust", "b")      # grease on the bricks
    else:
        m.tube([(.2, -.20, 2.75), (.2, -.20, 4.5), (.2, -.14, 4.75), (.2, 0, 4.85)], .11, "BldRust", 12); [B.turn(m, [(.12, 0), (.14, .01), (.14, .05), (.12, .06)], I, (.2, -.20, z), 14) for z in (2.75, 3.6, 4.4)]; B.turn(m, [(.11, 0), (.18, -.10), (.17, -.11), (.10, -.02)], "BldRust", (.2, -.20, 2.75), 14)
        B.rbox(m, -1.1, -.72, -.17, 0, 2.75, 3.22, .02, "BldGalv"); B.turn(m, [(.12, 0), (.12, .04), (.10, .05), (0, .055)], "BldChina", n=18, M=T(-.91, -.17, 3.03, 0, 90)); m.tube([(-.91, -.08, 3.22), (-.91, -.08, 3.40)], .022, I, 6)
    return m


def lamp():
    """A lamp on a wire over the middle of the alley. 0 is the wall of the corner house at the height of the wire."""
    m = M("SM_Alley_Lamp"); mid = -3.35; m.tube([(0, 0, .25), (0, mid / 2, .05), (0, mid, 0), (0, (mid - WIDE) / 2, .05), (0, -WIDE, .25)], .009, "BldSash", 5); m.tube([(0, 0, .25), (0, mid / 2, .09), (0, mid, .03)], .013, "BldSash", 5); m.tube([(0, mid, .02), (0, mid, -.14)], .02, "Iron", 6)
    B.turn(m, [(.04, -.12), (.07, -.16), (.12, -.20), (.33, -.30), (.34, -.325), (.32, -.315), (.10, -.215), (0, -.20)], "PaintGreen", (0, mid, 0), 26); B.turn(m, [(.025, -.20), (.045, -.25), (.055, -.30), (.03, -.345), (0, -.35)], "BldBulb", (0, mid, 0), 12)
    for y in (0, -WIDE): m.box(-.04, .04, min(y, y - .05 if y == 0 else y + .05), max(y, y - .05 if y == 0 else y + .05), .19, .31, "Iron")
    return m


def models(): return [escape(0, 4), escape(1, 4), line(0), line(1), line(2), vent(0), vent(1), lamp()]
