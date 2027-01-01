"""Ackerly, Coats and Furs (phase 4, step 3): the tenement at (24, -20.2) with a shop one walks into. Metres, in the frame of the house: the front looks to -y, the door is at x -2.4.
house: the walls, the window and everything that stays. opened, shut: what changes with the hour. The boxes for the rules are Art/district.py, ROOMS, "coats". HOOKS: where the four furs hang that go one by one (SM_Fur_Mink, SM_Fur_Fox)."""
import math
import random
from kit import buildings as B
import home_steps  # its rug
from nr_mesh import MATS
from stores import card, join
for k, c in {"TwnMink": (.052, .021, .009), "TwnMinkDark": (.024, .010, .005), "TwnFox": (.088, .085, .083)}.items(): MATS.setdefault(k, (None, c, 1, 0, 0))  # as in Art/unreal/make_town.py
T, put, M, PI = B.T, B.put, B.Mesh, math.pi
X0, X1, Y0, Y1, F, C = -6.2, 2.2, .30, 7.0, .05, 3.34       # the room: inner walls, floor, ceiling
DOOR, WIN, SIDE, CURT = (-3.05, -1.75), (-1.5, 2.0), (-6.0, -3.5), (-3.1, -1.9)     # door, big window, the table of hats inside (no window there: a hiding place of the rules stands before that wall, NRNooks.h), the way to the workroom in the back wall
WORK = (-4.6, -.9, 7.15, 11.7)                               # the workroom behind it, up to the back door
GLASS, TRIM, WOOD = "BldVitro", "BldBronze", "BldWalnut"
HOOKS = [(-6.08, y, 2.06, 90, n) for y, n in ((4.15, "SM_Fur_Mink"), (4.80, "SM_Fur_Fox"), (5.45, "SM_Fur_Mink"), (6.10, "SM_Fur_Fox"))]


def coat(m, x, y, z, a, mat, s=1.0):
    """A coat on its hanger under a rail; z is the rail."""
    c = M("c"); B.hung_coat(c, (0, 0, 0), 0, mat); c.tube([(-.17, 0, 1.60), (0, 0, 1.73), (.17, 0, 1.60)], .010, WOOD, 6); c.tube([(0, 0, 1.73), (0, 0, 1.80), (.02, 0, 1.83), (0, 0, 1.855), (-.02, 0, 1.84)], .004, "Chrome", 5); put(m, c, T(x, y, z - 1.845 * s, a, s=s))


def figure(m, x, y, z, a, mat, trim, hat, arm=0):
    """A figure of a shop window: no face, a long coat with a belt, gloves, a hat. About 1.72 m."""
    s, N = M("f"), 28
    def ring(h, w, d, f=0, n=7): return [(w * math.cos(2 * PI * k / N) * (1 + f * math.sin(n * 2 * PI * k / N)), d * math.sin(2 * PI * k / N) * (1 + f * math.sin(n * 2 * PI * k / N)), h) for k in range(N)]
    s.loft([ring(*q) for q in ((.44, .245, .20, .07), (.455, .258, .212, .07), (.70, .222, .178, .055), (.92, .186, .140, .03), (1.03, .140, .104), (1.06, .136, .100), (1.10, .143, .106), (1.24, .176, .128), (1.34, .180, .112), (1.42, .165, .090), (1.455, .105, .070), (1.475, .060, .052))], mat)
    s.loft([ring(*q) for q in ((1.028, .147, .111), (1.034, .150, .114), (1.072, .148, .112), (1.078, .144, .108))], trim); s.box(-.03, .03, -.122, -.104, 1.03, 1.076, "Brass")
    s.loft([ring(*q) for q in ((1.405, .125, .088), (1.43, .140, .112), (1.475, .125, .108), (1.50, .085, .075), (1.495, .055, .05))], trim)                      # a collar of fur
    s.loft([ring(*q) for q in ((1.46, .044, .046), (1.54, .040, .043))], "BldChina"); B.turn(s, [(.0, 0), (.045, .012), (.070, .07), (.076, .13), (.066, .19), (.035, .225), (0, .235)], "BldChina", (0, -.008, 1.51), 18)
    if hat == 0: B.turn(s, [(.185, .0), (.19, .008), (.10, .025), (.092, .085), (.06, .105), (0, .108)], trim, (.01, 0, 1.675), 24)
    elif hat == 1: B.turn(s, [(.10, 0), (.104, .02), (.098, .07), (.06, .09), (0, .093)], trim, (.0, .015, 1.68), 20); s.tube([(.06, -.07, 1.72), (.10, -.03, 1.83), (.12, .03, 1.87)], .006, "BldGold", 5)
    else: B.turn(s, [(.225, .018), (.23, .024), (.13, .012), (.10, .03), (.09, .10), (0, .11)], trim, (-.015, 0, 1.67), 26)
    for g in (-1, 1):
        up = g > 0 and arm; P = [(g * .155, 0, 1.385), (g * .215, .0, 1.22), (g * .225, -.02, 1.08)] + ([(g * .15, -.13, 1.00), (g * .08, -.17, 1.02)] if up else [(g * .215, -.07, .93), (g * .212, -.09, .87)])
        s.tube(P, .046, mat, 12); e, d = P[-1], P[-2]; k = lambda t: tuple(e[i] + (e[i] - d[i]) * t for i in range(3)); s.tube([k(-.15), k(.02)], .052, trim, 12); s.tube([k(.0), k(.55), k(1.1)], .027, "BldHide", 8)
        s.tube([(g * .065, .0, .52), (g * .060, .005, .30), (g * .052, .01, .10)], .038, "BldChina", 10); B.rbox(s, g * .052 - .038, g * .052 + .038, -.13, .07, .03, .10, .02, WOOD)
    B.turn(s, [(.21, 0), (.215, .012), (.20, .03), (0, .032)], TRIM, (0, 0, 0), 26); put(m, s, T(x, y, z, a))


def hatbox(m, x, y, z, r, h, mat, lid): B.turn(m, [(r, 0), (r, h * .78)], mat, (x, y, z), 22); B.turn(m, [(r + .006, h * .74), (r + .008, h), (0, h + .004)], lid, (x, y, z), 22)


def hat_on(m, x, y, z, mat, band, w=.17):
    B.turn(m, [(.06, 0), (.06, .012), (.010, .02), (.010, .20), (.05, .22), (0, .25)], WOOD, (x, y, z), 12); B.turn(m, [(w, .215), (w + .005, .222), (.095, .225), (.085, .32), (.05, .335), (0, .325)], mat, (x, y, z), 22); B.turn(m, [(.098, .226), (.095, .255)], band, (x, y, z), 22, top=False)


def house(clear, bare):
    """The tenement from the first floor up; below it the shop. Ackerly's people live in the house over it, the other door is theirs."""
    import bpy
    q = bare(B.tenement()); me = q.data; clear(q, lambda f: (lambda c: c.z < 4.12 and c.y < 1.6 and abs(c.x) < 6.47)(f.calc_center_median()))
    m, r = M("coats"), random.Random(24); fas = 3.35
    # the front: black glass, thin bronze, gold letters
    B.wall(m, -6.5, 6.5, 0, 4.12, [(DOOR[0], DOOR[1], F, 3.05), (*WIN, .5, 2.72), (3.6, 4.8, .05, 2.75)], GLASS, -.06)
    for a, b, z0, z1 in ((*WIN, .5, 2.72),):
        B.reveal(m, a, b, z0, z1, .22, TRIM, -.06); B.frame(m, a - .05, b + .05, z0 - .05, z1 + .05, .05, -.095, -.055, TRIM, skip="b"); m.box(a, b, .0, .05, 2.36, 2.39, TRIM)
        for k in (1, 2): x = a + (b - a) * k / 3; m.box(x - .010, x + .010, .005, .045, 2.39, z1, TRIM, "td")
    for z in (.16, .22, .28): [m.box(a, b, -.075, -.06, z, z + .018, TRIM, "b") for a, b in ((-6.5, DOOR[0] - .05), (DOOR[1] + .05, 3.5), (4.9, 6.5))]
    m.box(-6.52, 6.52, -.20, .1, 4.04, 4.12, TRIM); m.box(-6.5, 6.5, -.12, .0, fas - .06, fas - .02, TRIM); [m.box(x - .035, x + .035, -.10, -.06, 0, fas - .06, TRIM, "b") for x in (-6.42, 2.46, 6.42)]
    B.letters(m, "ACKERLY", -2.15, -.13, fas + .10, .50, "BldGold", w=.38, gap=.55, t=.075, dep=.06); B.letters(m, "COATS AND FURS", 3.95, -.10, fas + .19, .27, "BldGold", w=.20, gap=.5, t=.034, dep=.03); B.letters(m, "SINCE 1911", .25, -.064, .26, .11, "BldGold", w=.08, gap=.5, t=.014)
    # the doorway, and the door of the people upstairs
    a, b = DOOR; B.reveal(m, a, b, 0, 3.05, .92, GLASS, -.06, False); m.box(a, b, -.05, .9, 0, F, "BldTileDark", "d"); m.face([(a, .0, 3.045), (a, .86, 3.045), (b, .86, 3.045), (b, .0, 3.045)], TRIM); B.frame(m, a, b, F, 3.05, .07, .80, .88, TRIM); m.box(a + .07, b - .07, .80, .88, 2.42, 2.49, TRIM, "lr"); m.box(a + .18, b - .18, .05, .70, F, F + .008, "TwnRug", "d")
    m.box(3.6, 4.8, -.10, .5, 0, .05, "BldLimeDark", "d"); B.reveal(m, 3.6, 4.8, .05, 2.75, .36, GLASS, -.06, False); B.door_leaf(m, 3.68, 4.72, .05, 2.30, .28, WOOD, .9, "Brass", hand=1); B.frame(m, 3.6, 4.8, .05, 2.75, .08, .24, .32, WOOD); m.box(3.68, 4.72, .26, .30, 2.30, 2.36, WOOD); m.box(3.68, 4.72, .27, .28, 2.36, 2.67, "BldPrismDim", "lrtd"); B.letters(m, "88", 4.2, .262, 2.42, .18, "BldGold", w=.11, t=.03, dep=.01)
    m.box(5.05, 5.25, -.085, -.06, 1.30, 1.72, "Brass", "b"); [m.box(5.08, 5.11, -.095, -.085, 1.34 + k * .07, 1.37 + k * .07, WOOD, "b") for k in range(5)]
    # the room: oak floor, walnut up to the breast, warm plaster
    B.reveal(m, X0, X1, F, C, Y1 - Y0, "BldPlasterWarm", Y0, False); m.face([(X0, Y0, F), (X1, Y0, F), (X1, Y1, F), (X0, Y1, F)], "BldOak"); B.wall(m, X0, X1, F, C, [(*CURT, F, 2.25)], "BldPlasterWarm", Y1)
    for x in (X0, X1): m.face([(x, .0, F), (x, Y0, F), (x, Y0, C), (x, .0, C)][::1 if x < 0 else -1], "BldPlasterWarm")
    B.wall(s := M("inner"), X0, X1, F, C, [(*DOOR, F, 3.05), (*WIN, .5, 2.72)], "BldPlasterWarm"); put(m, s, T(0, .17, 0)); m.f[-len(s.f):] = [f[::-1] for f in m.f[-len(s.f):]]; m.face([(X0, 0, F), (X1, 0, F), (X1, Y0, F), (X0, Y0, F)], "BldOak")
    m.face([(X0, 0, C), (X0, Y0, C), (X1, Y0, C), (X1, 0, C)], "BldPlasterWarm")
    def boards(a, b, fixed, along, face):       # the walnut boards along a wall
        n = max(1, round((b - a) / .62)); w = (b - a) / n
        for k in range(n):
            u, v = a + k * w, a + (k + 1) * w; lo, hi = sorted((fixed, fixed + face * .03)); lo2, hi2 = sorted((fixed + face * .03, fixed + face * .042))
            for g, l, h, z0, z1 in ((0, lo, hi, F, 1.12), (.07, lo2, hi2, .26, 1.0)): m.box(u + g, v - g, l, h, z0, z1, WOOD) if along == "x" else m.box(l, h, u + g, v - g, z0, z1, WOOD)
        lo, hi = sorted((fixed, fixed + face * .055)); m.box(a, b, lo, hi, 1.12, 1.17, WOOD) if along == "x" else m.box(lo, hi, a, b, 1.12, 1.17, WOOD)
    boards(X0, CURT[0] - .08, Y1, "x", -1); boards(CURT[1] + .08, X1, Y1, "x", -1); boards(.3, Y1, X0, "y", 1); boards(1.25, Y1, X1, "y", -1)
    for y0, y1, x0, x1 in ((Y1 - .09, Y1, X0, X1), (Y0, Y1, X0, X0 + .09), (Y0, Y1, X1 - .09, X1)): m.box(x0, x1, y0, y1, C - .12, C, "BldSashCream")
    for a, b, y0, y1 in ((-4.9, -1.9, 1.6, 4.2),): m.box(a, b, y0, y1, F, F + .010, "TwnRug", "d"); [m.box(*q, F + .010, F + .0115, "TwnRugEdge", "d") for q in ((a + .08, b - .08, y0 + .08, y0 + .14), (a + .08, b - .08, y1 - .14, y1 - .08), (a + .08, a + .14, y0 + .14, y1 - .14), (b - .14, b - .08, y0 + .14, y1 - .14))]
    # the windows: a stage with three figures, a fur on a stand, and a small one for hats
    m.box(*WIN, .16, 1.18, F, .5, WOOD); m.box(*WIN, .16, 1.18, .5, .512, "BldVelvet", "d"); m.box(WIN[0], WIN[1], 1.15, 1.19, .5, .53, TRIM)
    for x, a, c, t, h, k in ((-.98, 14, "BldVelvet", "TwnMinkDark", 0, 1), (.20, -4, "BldLinen", "TwnFox", 1, 0), (1.38, -16, "BldFelt", "TwnMink", 2, 1)): figure(m, x, .66, .512, a, c, t, h, k)
    B.turn(m, [(.16, 0), (.16, .015), (.016, .03), (.016, .62), (.11, .70), (.13, .80), (.07, .92), (0, .95)], "TwnMink", (-.40, .92, .512), 18); B.turn(m, [(.10, .62), (.15, .66), (.17, .74), (.15, .82), (.10, .86)], "TwnMink", (-.40, .92, .512), 18, top=False)
    card(m, .82, .42, .60, ["NEW FURS"], .46, .13, "BldCreamInk", "BldInk", .062); m.box(SIDE[0], SIDE[1], .16, .62, F, .55, WOOD); m.box(SIDE[0], SIDE[1], .16, .62, .55, .562, "BldVelvet", "d")
    for k, (c, t) in enumerate((("PaintMaroon", "BldGold"), ("BldFelt", "BldInk"), ("BldHide", "BldInk"), ("BldLinen", "PaintMaroon"), ("BldInk", "BldGold"))): hat_on(m, -5.68 + .52 * k, .36 + .06 * (k % 2), .562 + .14 * (k % 2), c, t); k % 2 and hatbox(m, -5.68 + .52 * k, .42, .562, .17, .14, "BldCreamInk", "PaintMaroon")
    # the counter with gloves and scarves under glass, and behind it hats and boxes
    m.box(-1.0, 1.7, 5.06, 5.56, F, .98, WOOD, "d"); B.rbox(m, -1.05, 1.75, 5.0, 5.62, .98, 1.03, .012, WOOD); [m.box(-.92 + k * .66, -.34 + k * .66, 5.045, 5.06, .18, .88, "BldHide", "b") for k in range(4)]; [B.frame(m, -.94 + k * .66, -.32 + k * .66, .16, .90, .025, 5.035, 5.06, TRIM, skip="b") for k in range(4)]; m.box(-1.0, 1.7, 5.04, 5.06, F, .13, GLASS, "b")
    m.box(-.1, .62, 5.10, 5.44, 1.03, 1.036, "BldFelt", "d"); [(B.slab(g := M("g"), [(-.04, 0), (.04, 0), (.045, .12), (.035, .21), (.0, .225), (-.035, .21), (-.045, .12)], -.006, .006, c, back=True), put(m, g, T(-.0 + .14 * k, 5.20 + .03 * (k % 2), 1.045, 12 * (k - 1), -90))) for k, c in enumerate(("BldHide", "BldHide", "BldVitro", "BldVitro", "PaintMaroon"))]
    B.lampstand(m, 1.42, 5.36, 1.03, .9); m.box(-.84, -.50, 5.12, 5.42, 1.03, 1.05, "BldInk"); m.box(-.83, -.51, 5.13, 5.41, 1.05, 1.056, "Paper", "d"); hatbox(m, 1.05, 5.36, 1.03, .15, .17, "BldCreamInk", "PaintMaroon")
    for z in (1.50, 1.98, 2.46):
        m.box(-1.5, 2.0, 6.66, Y1, z, z + .03, WOOD); [m.box(x - .02, x + .02, 6.70, Y1, z - .14, z, TRIM) for x in (-1.3, .25, 1.8)]; x = -1.28
        while x < 1.8:
            k = r.randrange(4)
            if k == 0: hat_on(m, x, 6.83, z + .03, r.choice(["BldFelt", "BldHide", "BldInk", "PaintMaroon", "BldLinen"]), r.choice(["BldGold", "BldInk"]), .15); x += .38
            elif k == 1: [m.box(x - .16, x + .16, 6.72, 6.94, z + .03 + q * .075, z + .10 + q * .075, r.choice(["BldCreamInk", "BldLinen", "BldSashCream"])) for q in range(r.choice((2, 3)))]; x += .40
            else: h = r.uniform(.14, .2); c = r.choice([("BldCreamInk", "PaintMaroon"), ("BldLinen", "BldInk"), ("PaintMaroon", "BldCreamInk"), ("BldSashCream", "BldFelt")]); hatbox(m, x, 6.83, z + .03, .155, h, *c); (hatbox(m, x, 6.83, z + .035 + h, .125, .13, *c[::-1]) if r.random() < .6 and z < 2.4 else None); x += .38
    # two rails of coats
    wool = ["BldCoat", "BldDenim", "BldVelvet", "BldFelt", "BldCurtain", "ClothDark", "BldCoat", "BldLinen", "BldCoatTrim"]
    for x, a, b, t in ((1.78, 1.55, 4.45, 90), (-5.84, 1.5, 3.55, -90)):
        m.tube([(x, a, 1.82), (x, b, 1.82)], .016, "Brass", 8); [(m.tube([(x, y, F + .02), (x, y, 1.82)], .016, "Brass", 8), B.turn(m, [(.03, 0), (.03, .02), (0, .03)], "Brass", (x, y, 1.82), 10), m.box(x - .24, x + .24, y - .025, y + .025, F, F + .03, "Brass")) for y in (a, b)]; n = int((b - a - .2) / .215)
        for k in range(n): coat(m, x, a + .20 + k * .215 + r.uniform(-.02, .02), 1.82, r.uniform(-9, 9), wool[(k * 4 + (x > 0)) % 9] if r.random() < .8 else "BldCoat", r.uniform(.84, .92))
    # a tall round mirror, a round seat to wait on, a lamp
    s = M("mirror"); B.turn(s, [(.62, 0), (.64, .02), (.60, .045), (.56, .03)], "BldGold", n=44, M=T(0, 0, 0, 0, 90), top=False); B.turn(s, [(.57, .022), (0, .0221)], "Chrome", n=44, M=T(0, 0, 0, 0, 90)); put(m, s, T(-4.75, Y1 - .045, 1.95))
    B.turn(m, [(.36, .16), (.40, .20), (.40, .36), (.37, .42), (.28, .45), (0, .455)], "BldVelvet", (-4.5, 4.75, F), 30); B.turn(m, [(.405, .25), (.41, .27), (.405, .29)], "BldGold", (-4.5, 4.75, F), 30); [B.turn(m, [(.022, 0), (.03, .17)], WOOD, (-4.5 + .26 * math.cos(k * PI / 2 + .8), 4.75 + .26 * math.sin(k * PI / 2 + .8), F), 8) for k in range(4)]; m.tube([(-5.15, 4.05, F), (-5.15, 4.05, 1.45)], .014, "Brass", 8); B.turn(m, [(.15, 0), (.15, .02), (0, .03)], "Brass", (-5.15, 4.05, F), 18); B.turn(m, [(.20, 0), (.12, .24)], "BldCreamInk", (-5.15, 4.05, 1.38), 18, top=False)
    # hooks for the furs, and a card over them
    m.box(X0, X0 + .03, 3.85, 6.4, 2.02, 2.14, WOOD); [(m.tube([(X0 + .03, y, 2.08), (X0 + .12, y, 2.07), (X0 + .135, y, 2.10)], .008, "Brass", 6), B.ball(m, .014, (X0 + .135, y, 2.105), "Brass", 8, 5)) for _, y, *_ in HOOKS]; s = M("furs"); card(s, 0, 0, 0, ["FURS"], .62, .20, WOOD, "BldGold", .12); put(m, s, T(X0 + .03, 5.12, 2.44, 90))
    # the way to the workroom: a frame, one curtain tied back; cloth, a dummy and a sewing table behind it
    a, b = CURT; B.frame(m, a - .08, b + .08, F - .08, 2.33, .08, Y1 - .05, Y1 + .01, WOOD); B.reveal(m, a, b, F, 2.25, .15, WOOD, Y1); m.tube([(a, Y1 + .05, 2.2), (b, Y1 + .05, 2.2)], .012, "Brass", 7); B.drape(m, a + .02, a + .62, F + .02, 2.18, Y1 + .06, "BldVelvet", 5, .03, .45)
    wx0, wx1, wy0, wy1 = WORK; B.inbox(m, wx0, wx1, wy0, wy1, F, 2.9, "BldPlasterWarm", "BldPlasterWarm", "BldOak", "BldPlasterWarm"); B.wall(s := M("wf"), wx0, wx1, F, 2.9, [(*CURT, F, 2.25)], "BldPlasterWarm"); put(m, s, T(0, wy0, 0)); m.f[-len(s.f):] = [f[::-1] for f in m.f[-len(s.f):]]
    for z in (.55, 1.05, 1.55, 2.05): m.box(wx1 - .5, wx1, 7.6, 10.2, z, z + .03, WOOD); [B.turn(m, [(.075, 0), (.075, .46)], r.choice(wool), n=12, M=T(wx1 - .48, 7.75 + .19 * k, z + .11, 90, 90)) for k in range(12)]
    m.box(-4.5, -3.85, 8.4, 9.6, .75, .79, WOOD); [m.box(x - .02, x + .02, y - .02, y + .02, F, .75, "Iron") for x in (-4.42, -3.93) for y in (8.5, 9.5)]; B.rbox(m, -4.3, -4.1, 8.75, 9.25, 1.0, 1.10, .03, GLASS); m.box(-4.27, -4.13, 9.12, 9.24, .79, 1.02, GLASS); m.box(-4.24, -4.17, 8.76, 8.84, .84, 1.02, "Chrome"); B.turn(m, [(.07, -.02), (.07, .02), (0, .02)], "Chrome", (-4.2, 9.30, 1.05), 16, M=T(-4.2, 9.30, 1.05, 0, 90))
    B.turn(m, [(.20, 0), (.20, .02), (.02, .04), (.02, .78), (.15, .80), (.17, .95), (.12, 1.10), (.165, 1.30), (.15, 1.42), (.05, 1.48), (.04, 1.54), (0, 1.56)], "BldLinen", (-3.9, 10.5, F), 18); B.pendant(m, -2.7, 9.2, 2.9, 2.2)
    return join(q, bare(B.done(m)))


def panes(m, mat):
    """The small panes over window and door: lit from inside, or dark."""
    m.box(*WIN, .015, .035, 2.39, 2.72, mat, "lrtd"); m.box(DOOR[0] + .07, DOOR[1] - .07, .83, .85, 2.49, 2.98, mat, "lrtd")


def opened():
    """The leaf of the door stands open, the globes burn, the card says so."""
    m = M("SM_Store_Coats_Open"); s = M("leaf"); B.door_leaf(s, 0, 1.14, F, 2.42, 0, WOOD, .8, "Brass", hand=1); put(m, s, T(DOOR[0] + .09, .90, 0, 86)); card(m, -1.625, -.085, 1.52, ["OPEN", "9 TO 7"], .20, .17, "BldCreamInk", "BldInk", .05); panes(m, "BldBoard")
    for x, y in ((-3.6, 2.6), (.1, 2.9), (-3.0, 5.4)):
        m.tube([(x, y, 2.86), (x, y, C)], .010, "Brass", 7); B.turn(m, [(.07, .30), (.075, .33), (.02, .36)], "Brass", (x, y, 2.50), 14); B.turn(m, [(0, 0), (.09, .012), (.16, .06), (.185, .13), (.17, .21), (.12, .27), (.07, .30)], "BldGlobe", (x, y, 2.50), 20)
    B.trough(m, WIN[0] + .1, WIN[1] - .1, .22, 2.66, 25); B.turn(m, [(.16, .27), (.085, .46)], "BldShadeGlow", (1.42, 5.36, 1.03), 12); B.ball(m, .11, (-2.4, .40, 2.9), "BldGlobe", 14, 8); return m


def shut():
    """The door is locked, a grating before the big window, dark globes."""
    m = M("SM_Store_Coats_Shut"); B.door_leaf(m, DOOR[0] + .07, DOOR[1] - .07, F, 2.42, .81, WOOD, .8, "Brass", hand=1); m.box(DOOR[0] + .2, DOOR[1] - .2, .83, .84, .98, 2.28, "BldGhost", ""); panes(m, GLASS); card(m, -2.4, .80, 1.55, ["CLOSED", "OPEN 9 TO 7"], .66, .34, "BldCreamInk", "BldInk", .085)
    for x, y in ((-3.6, 2.6), (.1, 2.9), (-3.0, 5.4)):
        m.tube([(x, y, 2.86), (x, y, C)], .010, "Brass", 7); B.turn(m, [(.07, .30), (.075, .33), (.02, .36)], "Brass", (x, y, 2.50), 14); B.turn(m, [(0, 0), (.09, .012), (.16, .06), (.185, .13), (.17, .21), (.12, .27), (.07, .30)], "BldChina", (x, y, 2.50), 20)
    B.scissor_gate(m, WIN[0] + .02, WIN[1] - .02, .53, 2.36, -.03, 15); return m
