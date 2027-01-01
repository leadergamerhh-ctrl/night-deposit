"""Where the crew works with what it has (phase 4, step 2): the shooting lane with three targets that fall, the car on the lift and the four parts one can see on it, and the car wash in the yard.
Only the models. Places and when they are seen: home_things() in Content/Python/nr_plan.py, Source/NickelRain/Game/NRTownHome.cpp. What would stop him needs boxes in the rules first; docs: Docs/PC_RUN_4.md."""
import math
import random
from kit import buildings as B
import hideout as H
import home_steps as K
T, put, M, PI = B.T, B.put, B.Mesh, math.pi


# ---------------------------------------------------------------- the lane
def range_foot(far):
    """A steel foot with a spring; its number on a small sign. Origin: the ground under the hinge, the shooter stands at -y."""
    m = M(f"SM_Range_Foot_{far}"); m.box(-.34, .34, -.16, .20, 0, .03, "Iron", "d"); [m.box(x - .03, x + .03, -.05, .05, .03, .17, "Iron", "d") for x in (-.24, .24)]; m.tube([(-.30, 0, .13), (.30, 0, .13)], .018, "Chrome", 8)
    for x in (-.15, .15): m.tube([(x + .030 * math.cos(a * PI / 4), .05 + .030 * math.sin(a * PI / 4), .035 + .0032 * a) for a in range(33)], .006, "BldGalv", 4)
    m.box(-.30, .30, -.17, -.155, .0, .11, "Iron"); s = M("n"); s.box(-.11, .11, -.012, 0, 0, .20, "BldCreamInk"); B.letters(s, str(far), 0, -.014, .035, .13, "PaintRed", w=.07, gap=.3, t=.022); put(m, s, T(.47, -.06, .03)); m.box(.46, .48, -.055, -.04, 0, .06, "Iron", "d")
    return m


def range_plate():
    """A man of steel, white with a red ring. Origin: the hinge; he stands up along z."""
    m = M("SM_Range_Plate"); [m.box(x - .025, x + .025, -.012, .012, -.02, .62, "Iron") for x in (-.16, .16)]; m.box(-.27, .27, -.008, .008, .52, 1.72, "BldChina"); B.frame(m, -.27, .27, .52, 1.72, .012, -.014, .010, "Iron", skip="")
    s = M("man"); B.poly(s, [(a, z * 1.05) for a, z in B.SIL["hat"]], 0, "BldVitro"); put(m, s, T(0, -.0095, .54) @ B.Matrix.Scale(.94, 4))
    for r, c, y in ((.105, "PaintRed", -.012), (.072, "BldChina", -.0135), (.038, "PaintRed", -.015)): B.turn(m, [(r, 0), (0, .001)], c, n=22, M=T(0, y, .96, 0, 90))
    r = random.Random(4)
    for _ in range(9): B.turn(m, [(.012, 0), (.006, .002), (0, .0005)], "Chrome", n=8, M=T(r.uniform(-.17, .17), -.016, r.uniform(.72, 1.42), 0, 90))
    return m


def range_slate():
    """Three lines for chalk: hits, rounds a minute, spread. Origin: the ground, it looks to the shooter at -y."""
    m = M("SM_Range_Slate"); [m.box(x - .03, x + .03, .0, .05, 0, 1.95, "BldOak", "d") for x in (-.36, .36)]; m.box(-.42, .42, -.03, 0, 1.08, 1.92, "BldSash", ""); B.frame(m, -.42, .42, 1.08, 1.92, .04, -.05, .0, "BldOak", skip="")
    for k, t in enumerate(("HITS", "A MINUTE", "SPREAD")): z = 1.72 - .25 * k; B.letters(m, t, -.17, -.033, z, .065, "BldCreamInk", w=.028, gap=.4, t=.009); m.box(-.36, .36, -.033, -.031, z - .055, z - .051, "BldCreamInk")
    m.box(-.38, .38, -.09, -.05, 1.05, 1.07, "BldOak"); m.tube([(-.1, -.07, 1.078), (-.02, -.07, 1.078)], .007, "BldChina", 6); m.box(.1, .22, -.085, -.055, 1.07, 1.105, "BldWalnut"); return m


# ---------------------------------------------------------------- the lift and the car on it; x ahead, y to the left
UP = 1.05                                                    # so high stand its wheels


def lift():
    """The two rails of the floor, lifted on a chromed ram. Origin: the floor under the middle."""
    m = M("SM_Lift_Up")
    for y in (-.805, .805):
        m.box(-2.35, 2.35, y - .22, y + .22, UP - .10, UP - .012, "PaintRed"); m.box(-2.35, 2.35, y - .20, y + .20, UP - .012, UP, "BldTin", "d"); [m.box(x, x + .035, y - .2, y + .2, UP, UP + .008, "Iron", "d") for x in [-2.2 + .2 * k for k in range(23)]]
        for x in (-2.36, 2.33): m.box(x, x + .03, y - .2, y + .2, UP - .012, UP + .09, "Iron")
        for x in (-1.62 - .40, -1.62 + .36, 1.62 - .40, 1.62 + .36): B.slab(m, [(x - .05, UP), (x + .09, UP), (x + .02, UP + .09)], y - .12, y + .12, "BldGold", smooth=False, back=True)
    for x in (-1.3, 1.3): m.box(x - .07, x + .07, -.60, .60, UP - .22, UP - .10, "PaintRed")
    m.box(-1.4, 1.4, -.10, .10, UP - .24, UP - .11, "PaintRed"); B.turn(m, [(.13, .02), (.13, UP - .24)], "Chrome", n=24); B.turn(m, [(.24, .016), (.24, .05), (.17, .09), (.14, .09)], "Iron", n=24); m.tube([(.24, .0, .03), (.5, .25, .03), (.9, .62, .03), (1.5, .9, .03)], .016, "TwnRubber", 6); return m


def part_wheel():
    """Coarse tyres on a red wheel, for rain and cobbles. Origin: the hub, the axle along y."""
    m = M("SM_Part_Wheel"); R = lambda y=0: T(0, y, 0, 0, 90)
    B.turn(m, [(.225, -.10), (.30, -.118), (.335, -.10), (.345, -.05), (.345, .05), (.335, .10), (.30, .118), (.225, .10)], "TwnRubber", n=36, M=R(), top=False)
    for k in range(26):
        for g in (-1, 1): a = 2 * PI * (k + (.5 if g > 0 else 0)) / 26; s = M("s"); s.box(-.022, .022, .012 if g > 0 else -.118, .118 if g > 0 else -.012, .335, .366, "TwnRubber", "d"); put(m, s, B.Matrix.Rotation(a, 4, "Y"))
    for g in (-1, 1):
        f = T(0, 0, 0, 90 - 90 * g, 90); B.turn(m, [(.228, .100), (.215, .095), (.20, .06), (.10, .05), (.085, .085), (0, .09)], "PaintRed", n=30, M=f); B.turn(m, [(.075, .088), (.07, .112), (.03, .122), (0, .123)], "Chrome", n=20, M=f); B.turn(m, [(.229, .096), (.229, .104), (.216, .104), (.216, .096)], "Chrome", n=30, M=f, top=False)
        for k in range(5): a = 2 * PI * k / 5; B.turn(m, [(.014, 0), (.014, .018), (0, .02)], "Chrome", n=6, M=f @ T(.13 * math.cos(a), .13 * math.sin(a), .052))
    return m


def part_boot():
    """A big travelling trunk over the tail, strapped down."""
    m = M("SM_Part_Boot"); W = .52; P = [(-2.71, .80), (-2.02, .92), (-1.94, 1.18), (-1.98, 1.30), (-2.07, 1.385), (-2.20, 1.425), (-2.36, 1.43), (-2.50, 1.41), (-2.61, 1.36), (-2.69, 1.27), (-2.73, 1.14), (-2.735, .97)]
    # the leather as a skin with two dents: somebody once drove backwards
    hit = lambda y, z, x: .055 * math.exp(-((y + .27) / .15) ** 2 - ((z - 1.02) / .10) ** 2) * (x < -2.6) + .030 * math.exp(-((y - .36) / .12) ** 2 - ((x + 2.30) / .13) ** 2) * (z > 1.3); ring = []
    for (a, b), (c, d) in zip(P, P[1:] + P[:1]): n = max(1, round(math.hypot(c - a, d - b) / .06)); ring += [(a + (c - a) * k / n, b + (d - b) * k / n) for k in range(n)]
    N, at = 20, lambda q, k: (q[0] + hit(-W + 2 * W * k / 20, q[1], q[0]) * (q[0] < -2.6), -W + 2 * W * k / 20, q[1] - hit(-W + 2 * W * k / 20, q[1], q[0]) * (q[1] > 1.3))
    for p, q in zip(ring, ring[1:] + ring[:1]):
        for k in range(N): m.face([at(p, k), at(p, k + 1), at(q, k + 1), at(q, k)], "BldHide", True)
    m.face([(x, -W, z) for x, z in P], "BldHide"); m.face([(x, W, z) for x, z in P][::-1], "BldHide")
    up = P[1:]                                   # from the front edge over the lid to the back
    def strap(y, w, mat, out, thick):
        """A band that lies on the trunk from the front over the lid to the back."""
        o = [(x + (out + thick) * (x + 2.33) / max(.01, math.hypot(x + 2.33, z - 1.12)), z + (out + thick) * (z - 1.12) / max(.01, math.hypot(x + 2.33, z - 1.12))) for x, z in up]; i = [(x + (-.004) * (x + 2.33), z) for x, z in up]
        for (a, b), (c, d), (e, f), (g, h) in zip(o, o[1:], i, i[1:]): m.face([(a, y - w, b), (c, y - w, d), (c, y + w, d), (a, y + w, b)][::-1], mat); m.face([(a, y - w, b), (e, y - w, f), (g, y - w, h), (c, y - w, d)][::-1], mat); m.face([(a, y + w, b), (c, y + w, d), (g, y + w, h), (e, y + w, f)][::-1], mat)
        return o[-1]
    for y in (-.17, .17): strap(y, .022, "BldOak", .0, .016)                                                # two laths of oak
    for y in (-.335, .335):                                                                                 # two belts with buckles
        strap(y, .026, "BldSash", .004, .010); m.box(-2.775, -2.745, y - .040, y + .040, 1.03, 1.10, "Brass", ""); m.box(-2.782, -2.765, y - .022, y + .022, 1.045, 1.085, "BldSash", ""); m.box(-2.785, -2.76, y - .004, y + .004, 1.06, 1.10, "Brass", ""); m.box(-2.765, -2.742, y - .024, y + .024, .90, 1.03, "BldSash", "")
    for g in (-1, 1):                                                                                       # edges of brass, caps on the corners, a handle at each side
        y = g * (W + .002); m.tube([(x, y, z) for x, z in P + P[:1]], .012, "Brass", 6)
        for x, z in (P[0], P[1], P[3], P[9]): B.ball(m, .040, (x + .012 * (1 if x < -2.3 else -1), g * (W - .012), z - .008 * (1 if z > 1.1 else -1)), "Brass", 10, 6)
        m.tube([(-2.44, y, 1.16), (-2.43, y + g * .04, 1.13), (-2.23, y + g * .04, 1.13), (-2.22, y, 1.16)], .012, "BldSash", 6); [m.box(x - .025, x + .025, min(y, y + g * .014), max(y, y + g * .014), 1.13, 1.19, "Brass", "") for x in (-2.44, -2.22)]
        m.face([(-2.70, y + g * .001, 1.235), (-1.955, y + g * .001, 1.235), (-1.955, y + g * .001, 1.247), (-2.70, y + g * .001, 1.247)][::-g], "BldSash")                                                              # where the lid opens
    m.box(-2.748, -2.70, -W, W, 1.140, 1.150, "BldSash", ""); m.box(-2.775, -2.735, -.05, .05, 1.10, 1.20, "Brass", ""); m.box(-2.782, -2.77, -.008, .008, 1.12, 1.15, "BldSash", "")
    m.tube([(-2.735, -.1, .96), (-2.79, -.08, .95), (-2.79, .08, .95), (-2.735, .1, .96)], .013, "BldSash", 7)
    for y, z, w, h, c, t in ((.245, 1.00, .055, .045, "Paper", 7), (.44, .93, .050, .034, "PaintRed", -9), (-.44, 1.17, .045, .035, "BldGold", 5)):   # labels of hotels
        a = math.radians(t); m.face([(-2.743 + hit(y, z, -2.7), y + u * math.cos(a) - v * math.sin(a), z + u * math.sin(a) + v * math.cos(a)) for u, v in ((w, -h), (-w, -h), (-w, h), (w, h))], c)
    for y in (-.42, .42): m.bar((-2.66, y, .84), (-2.50, y, .56), .035, "Iron")
    m.box(-2.70, -2.30, -.50, .50, .80, .835, "Iron"); return m


def part_plates():
    """Steel over both doors, with a slit grating before each lamp."""
    m = M("SM_Part_Plates")
    for g in (-1, 1):
        y = lambda a: g * a
        for x0, x1 in ((-.90, -.27), (-.23, .47)):
            m.box(x0, x1, min(y(.815), y(.846)), max(y(.815), y(.846)), .47, .96, "BldTin")
            for x in (x0 + .05, (x0 + x1) / 2, x1 - .05): [B.ball(m, .017, (x, y(.848), z), "Chrome", 8, 4) for z in (.52, .91)]
            m.box(x0 + .02, x1 - .02, min(y(.84), y(.856)), max(y(.84), y(.856)), .70, .735, "Iron")
        c = .69; Q = [(.145 * math.cos(a * PI / 8), .145 * math.sin(a * PI / 8)) for a in range(16)]
        for k in range(5): z = .79 - .10 + .05 * k; w = math.sqrt(max(.135 ** 2 - (z - .79) ** 2, .0004)); m.box(2.505, 2.525, y(c) - w, y(c) + w, z - .010, z + .010, "BldTin", "")
        m.tube([(2.515, y(c) + a, .79 + b) for a, b in Q + Q[:1]], .016, "BldTin", 7); [m.bar((2.515, y(c) + a * .13, .79), (2.38, y(c) + a * .15, .79), .018, "Iron") for a in (-1, 1)]
    return m


def part_pipes():
    """Two pipes as thick as an arm: the big engine."""
    m = M("SM_Part_Pipes")
    for g in (-1, 1):
        y = g * .44; m.tube([(-1.95, y, .27), (-2.45, y, .27), (-2.60, y, .29), (-2.82, y, .30)], .046, "Chrome", 14); B.turn(m, [(.046, 0), (.062, .10), (.064, .115), (.055, .115), (.042, .03), (0, .03)], "Chrome", n=18, M=T(-2.80, y, .30, 90, 90)); m.box(-2.40, -2.36, y - .06, y + .06, .25, .42, "Iron")
        for k in range(4): s = M("v"); s.box(-.10, .10, -.010, .010, -.012, .012, "Chrome", ""); put(m, s, T(1.28 - .0 * k, g * (.655 - .012 * k), .84 + .055 * k, 4 * g))      # louvres on the side of the hood
    return m


# ---------------------------------------------------------------- the car wash. Origin: the middle of the way from the yard gate, x east, y north
WX, WY0, WY1, TOP = (-3.0, 3.0), -2.65, 2.65, 3.45
def wash():
    m, r = M("SM_Wash"), random.Random(21); a, b = WX
    for x in (a + .1, 0, b - .1):
        for y in (WY0, WY1): m.box(x - .07, x + .07, y - .07, y + .07, 0, TOP, "PaintGreen", "d"); m.box(x - .12, x + .12, y - .12, y + .12, 0, .45, "BldCreamInk", "d")
        m.box(x - .06, x + .06, WY0, WY1, TOP - .16, TOP, "Iron", ""); [m.bar((x, g * 2.58, TOP - .75), (x, g * 1.9, TOP - .12), .06, "Iron") for g in (-1, 1)]
    m.box(a - .3, b + .3, WY0 - .35, WY1 + .25, TOP, TOP + .05, "BldTin"); [m.box(a - .3, b + .3, y, y + .05, TOP + .05, TOP + .085, "BldTin", "d") for y in [WY0 - .3 + .36 * k for k in range(16)]]
    for x in (a - .3, b + .3): g = 1 if x > 0 else -1; m.box(min(x, x + g * .05), max(x, x + g * .05), WY0 - .35, WY1 + .25, TOP - .22, TOP + .20, "PaintGreen"); m.box(min(x, x + g * .06), max(x, x + g * .06), WY0 - .36, WY1 + .26, TOP - .05, TOP + .0, "BldCreamInk", "")
    for y in (WY0 - .35, WY1 + .25): m.box(a - .3, b + .3, y - .03, y + .03, TOP - .22, TOP + .20, "PaintGreen"); m.box(a - .3, b + .3, y - .036, y + .036, TOP - .05, TOP, "BldCreamInk", "")
    # the wall to the lane: tiles below, boards above, a shelf with wax and cloths, the hose on its reel
    y = WY1 + .07; m.box(a + .1, b - .1, y, y + .08, 0, 1.3, "BldCreamInk"); m.box(a + .1, b - .1, y - .012, y, 1.3, 1.36, "PaintGreen"); n = 21
    for k in range(n): x = a + .1 + (b - a - .2) * k / n; m.box(x, x + (b - a - .2) / n - .012, y + .01, y + .05, 1.36, TOP - .16, "BldOak")
    for k in range(1, 20): x = a + .1 + (b - a - .2) * k / 20; m.box(x - .004, x + .004, y - .004, y, 0, 1.3, "BldCurtain", "")
    for z in (.26, .52, .78, 1.04): m.box(a + .1, b - .1, y - .004, y, z - .004, z + .004, "BldCurtain", "")
    s = M("reel"); B.turn(s, [(.30, 0), (.30, .015), (.12, .02), (.12, .14), (.30, .145), (.30, .16), (0, .16)], "PaintRed", n=28, M=T(0, 0, 0, 0, 90)); [B.turn(s, [(.135 + .034 * k, .02), (.15 + .034 * k, .05), (.15 + .034 * k, .11), (.135 + .034 * k, .14)], "TwnRubber", n=26, M=T(0, 0, 0, 0, 90)) for k in range(4)]; put(m, s, T(1.55, y, 1.75))
    m.tube([(1.28, y - .09, 1.72), (1.24, y - .1, 1.2), (1.22, y - .12, .45), (1.15, y - .2, .06), (.8, y - .42, .025), (.3, y - .5, .025), (-.1, y - .33, .025), (-.25, y - .16, .10), (-.28, y - .09, .5), (-.28, y - .07, .98)], .021, "TwnRubber", 8); m.tube([(-.28, y - .07, .98), (-.28, y - .07, 1.22)], .026, "Brass", 10); m.box(-.33, -.23, y - .05, y, .95, 1.0, "Iron")
    m.box(-2.3, -.9, y - .26, y, 1.62, 1.655, "BldOak"); [G_tin(m, x, y - .13, 1.655, c) for x, c in ((-2.18, "BldGold"), (-1.98, "BldGold"), (-1.78, "PaintRed"), (-1.58, "BldCreamInk"))]; [B.rbox(m, -1.42, -1.02, y - .24, y - .04, 1.655 + .045 * k, 1.697 + .045 * k, .015, ("BldLinen", "BldDenim", "BldLinen", "BldGold")[k]) for k in range(4)]
    for x, h in ((-2.5, 1.75), (-2.36, 1.60)): m.tube([(x, y - .05, .05), (x, y - .03, h)], .013, "BldOak", 7); m.box(x - .05, x + .05, y - .13, y - .02, .02, .10, "BldHide")
    import stores as G
    for x, q in ((.55, 1.05), (2.15, .95), (2.5, .85)): G.bucket(m, x, WY1 - .16, .0, q)
    # two arches of pipe with roses, and a channel in the ground with a grating
    for x in (-1.3, 1.3):
        m.tube([(x, -2.3, .05), (x, -2.3, 2.75), (x, -2.1, 2.98), (x, 2.1, 2.98), (x, 2.3, 2.75), (x, 2.3, .05)], .032, "BldGalv", 10)
        for yy in (-1.5, -.75, 0, .75, 1.5): B.turn(m, [(.016, .10), (.02, .05), (.055, .0), (0, -.005)], "Brass", (x, yy, 2.85), 12)
        for z in (.7, 1.3, 1.9): [B.turn(m, [(.014, 0), (.016, .05), (.045, .09), (0, .095)], "Brass", n=12, M=T(x, g * 2.27, z, 0, 90 * g)) for g in (-1, 1)]
    m.box(a + .4, b - .4, -.16, .16, .0155, .022, "BldSash", "d"); [m.box(a + .4 + .13 * k, a + .45 + .13 * k, -.17, .17, .022, .030, "Iron", "d") for k in range(40)]; [m.box(a + .4, b - .4, v - .02, v + .02, .0155, .032, "Iron", "d") for v in (-.18, .18)]
    for x in (a + .1, 0):                                     # big brushes of bristle; the corner with the prices stays free
        for g in (-1, 1): B.turn(m, [(.03, .35), (.16, .37), (.18, .6), (.18, 1.5), (.16, 1.73), (.03, 1.75)], "BldDenim", (x, g * 2.32, 0), 18); m.tube([(x, g * 2.32, .3), (x, g * 2.32, 1.85)], .018, "Chrome", 7); [m.bar((x, g * 2.32, z), (x, g * 2.60, z), .03, "Iron") for z in (.33, 1.82)]
    # the price on a board at the corner where he stands, and the name over the way in
    s = M("board"); s.box(-.52, .52, -.03, 0, 1.15, 2.30, "BldSash"); B.frame(s, -.52, .52, 1.15, 2.30, .04, -.05, .0, "BldGold", skip="")
    for t, z, h, c in (("WASH 1.00", 2.06, .11, "BldCreamInk"), ("WAX 2.00", 1.86, .11, "BldCreamInk"), ("WE ASK", 1.55, .12, "BldGold"), ("NOTHING", 1.35, .12, "BldGold")): B.letters(s, t, 0, -.035, z, h, c, w=.07, gap=.35, t=.018)
    put(m, s, T(b + .02, WY1 - .45, 0, 90)); s = M("name"); s.box(-2.35, 2.35, -.08, 0, 0, .86, "Enamel"); B.frame(s, -2.35, 2.35, 0, .86, .05, -.10, .0, "Chrome", skip=""); [s.bar((x, -.04, -.25), (x, -.04, .02), .05, "Iron") for x in (-2, -.7, .7, 2)]; put(m, s, T(b + .34, -.05, TOP + .22, 90)); return m


def G_tin(*a):
    import stores as G
    G.tin(*a)


def wash_lit():
    """What burns once it is his."""
    m = M("SM_Wash_Lit"); a, b = WX; s = M("n"); B.letters(s, "CAR WASH", 0, -.13, .24, .44, "NeonTeal", w=.27, gap=.34, tube=.019, post=-.08); [s.tube([(-2.2, -.12, z), (2.2, -.12, z)], .014, "NeonRed", 6) for z in (.13, .76)]; put(m, s, T(b + .34, -.05, TOP + .22, 90))
    for y in (-1.6, 1.6): B.trough(m, a + .5, b - .5, y, TOP - .20, 20)
    for x in (a - .36, b + .37): [B.ball(m, .035, (x, WY0 - .2 + .30 * k, TOP - .13), "BldBulb" if k % 2 else "BldGlobe", 8, 5) for k in range(19)]
    r = random.Random(8)                                      # a little foam that was not rinsed away
    for _ in range(16):
        x, y, n = r.uniform(-2.0, 2.2), r.choice((-1, 1)) * (.28 + .9 * r.random() ** 2), r.randrange(5, 14)
        for _ in range(n): q = r.uniform(.012, .042); B.turn(m, [(q, 0), (q * .8, q * .5), (0, q * .7)], "BldLinen", (x + r.gauss(0, .11), y + r.gauss(0, .05), .016), 7)
    return m


def wash_shut():
    """A chain and a board: nobody's yet."""
    m = M("SM_Wash_Shut"); x = WX[1] - .1
    for g in (-1, 1): m.tube([(x, g * (2.5 - 2.5 * k / 10), 1.0 - .28 * (1 - (1 - k / 10) ** 2)) for k in range(11)], .013, "BldGalv", 6)
    s = M("b"); s.box(-.38, .38, -.02, 0, -.22, .22, "BldCreamInk"); B.frame(s, -.38, .38, -.22, .22, .025, -.03, .005, "Iron", skip=""); B.letters(s, "FOR SALE", 0, -.022, .02, .12, "PaintRed", w=.058, gap=.35, t=.018); B.letters(s, "ASK SAL", 0, -.022, -.15, .09, "BldVitro", w=.05, gap=.35, t=.013); put(m, s, T(x + .03, 0, .62, 90)); return m


def models(): return [range_foot(k) for k in (6, 9, 12)] + [range_plate(), range_slate(), lift(), part_wheel(), part_boot(), part_plates(), part_pipes(), wash(), wash_lit(), wash_shut()]
