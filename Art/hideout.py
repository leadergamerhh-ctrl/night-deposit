"""Bell and Son, Motor Repairs: the crew's garage as a room to walk and drive in, with a shooting lane behind it.
Everything is in the house's own frame, metres: x along the front (the gate lies left of the middle), y into the house from the front wall, z up.
One plan makes the room: SOLID is what stops bodies, sight and shots and also what models() draws, PLACES is what the crew uses.
Art/district.py:  import hideout as home;  ROOMS["hideout"] = home.build()["boxes"];  models(): out += home.models(P)
Run:  python3 Art/hideout.py     checks the plan by itself (needs no Blender)"""
import math
W, D, TOP, ROOF, IN = 14.0, 12.0, 6.4, 4.7, 6.7          # outside width and depth, parapet, ceiling, inner side walls
GATE, DOOR, SIDE, BACK = (-5.4, -.6, 3.7), (1.2, 2.3, 2.35), (2.3, 3.4, 2.35), (5.2, 6.3, 2.35)   # openings: from, to, height. GATE in the front and once more straight behind in the back wall, DOOR in the front, SIDE in the right wall (y), BACK in the back wall
LANE = (3.22, 6.88, 12.0, 30.0)                           # the shooting lane inside its fence: x0, x1, y0, y1
BAY = (-3.0, 7.6)                                         # where the car stands, on the lift, between the two gates

# name: x0, x1, y0, y1, bottom, top, kind (0 house, 1 prop, 2 thin post), see-through
SOLID = {
    "back wall, left": (-7, GATE[0], 11.7, 12, 0, TOP, 0, 0), "back wall": (GATE[1], BACK[0], 11.7, 12, 0, TOP, 0, 0), "over the back gate": (GATE[0], GATE[1], 11.7, 12, GATE[2], TOP, 0, 0), "back corner": (BACK[1], 7, 11.7, 12, 0, TOP, 0, 0), "over the back door": (BACK[0], BACK[1], 11.7, 12, BACK[2], TOP, 0, 0),
    "left wall": (-7, -IN, 0, 11.7, 0, TOP, 0, 0), "right wall, front": (IN, 7, 0, SIDE[0], 0, TOP, 0, 0), "right wall": (IN, 7, SIDE[1], 11.7, 0, TOP, 0, 0), "over the side door": (IN, 7, SIDE[0], SIDE[1], SIDE[2], TOP, 0, 0),
    "front, left": (-IN, GATE[0], 0, .35, 0, TOP, 0, 0), "front": (GATE[1], DOOR[0], 0, .35, 0, TOP, 0, 0), "front, right": (DOOR[1], IN, 0, .35, 0, TOP, 0, 0), "over the front door": (DOOR[0], DOOR[1], 0, .35, DOOR[2], TOP, 0, 0), "over the gate": (GATE[0], GATE[1], 0, .35, GATE[2], TOP, 0, 0), "ceiling": (-IN, IN, .35, 11.7, ROOF, TOP, 0, 0),
    **{f"iron {n}": (x - .07, x + .07, *y, 0, GATE[2], 1, 0) for n, (x, y) in enumerate((x, y) for x in GATE[:2] for y in ((-.05, .3), (11.7, 12.05)))},   # the posts of the two gates
    "side leaf": (7.0, 7.06, 3.42, 4.5, 0, 2.3, 1, 0), "back leaf": (4.1, 5.18, 12.0, 12.06, 0, 2.3, 1, 0), "front leaf": (.1, 1.18, .35, .41, 0, 2.3, 1, 0),   # the doors stand open, flat on the wall
    "bench": (1.2, 4.6, 10.9, 11.7, 0, .95, 1, 0), "toolbox": (3.7, 4.3, 11.25, 11.55, .95, 1.2, 1, 0), "vice": (1.5, 1.86, 11.0, 11.42, .95, 1.15, 1, 0), "safe": (-.25, .65, 10.95, 11.7, 0, 1.25, 1, 0), "shelves": (5.95, IN, 4.4, 7.2, 0, 1.95, 1, 0), "mask wall": (6.45, IN, 7.8, 10.2, 0, 2.35, 1, 0),
    "table": (2.55, 4.25, 4.55, 6.95, 0, 1.08, 1, 0), "bed": (4.6, 6.54, .4, 1.36, 0, .56, 1, 0), "bed head": (6.54, 6.62, .4, 1.36, 0, .95, 1, 0), "radio": (3.5, 4.4, .37, .83, 0, .52, 1, 0), "radio set": (3.64, 4.06, .45, .75, .52, 1.0, 1, 0), "air tank": (-6.68, -6.12, 7.0, 8.5, 0, 1.15, 1, 0),
    "tyres": (-6.64, -5.94, 10.5, 11.2, 0, .76, 1, 0), "oil drum": (-6.62, -6.02, .5, 1.1, 0, .9, 1, 0), "lever": (-.58, -.32, 11.5, 11.7, 0, 1.45, 1, 0),
    # behind the house: fence, shooting bench, three targets, earth behind them
    "lane fence, left": (3.1, 3.22, 12, 30.1, 0, 2.6, 1, 0), "lane fence, right": (6.88, 7.0, 12, 30.1, 0, 2.6, 1, 0), "lane end": (3.22, 6.88, 29.9, 30.1, 0, 3.1, 1, 0), "sandbags": (3.22, 6.88, 29.0, 29.9, 0, 2.3, 1, 0),
    "shooting bench": (3.22, 5.5, 14.4, 14.9, 0, 1.0, 1, 0), "on the shooting bench": (3.59, 4.11, 14.49, 14.81, 1.0, 1.13, 1, 0), "target 5": (3.72, 4.22, 19.07, 19.13, 0, 1.85, 1, 0), "target 10": (5.75, 6.25, 24.07, 24.13, 0, 1.85, 1, 0), "target 14": (4.75, 5.25, 28.37, 28.43, 0, 1.85, 1, 0),
}
# id, name, where one stands, which way one looks, reach in metres, what it is: 0 a thing of the garage, 1 a crew member's place, 2 a way in or out
PLACES = [
    ("home_bench", "Workbench", 2.9, 10.4, 0, 1, 1.2, 0), ("home_range", "Shooting lane", 4.4, 13.95, 0, 1, 1.2, 0), ("home_lift", "Car lift", -1.35, 7.6, -1, 0, 1.4, 0), ("home_shelves", "Kit shelves", 5.4, 5.8, 1, 0, 1.2, 0),
    ("home_masks", "Mask wall", 5.75, 9.0, 1, 0, 1.2, 0), ("home_table", "Planning table", 1.95, 5.75, 1, 0, 1.3, 0), ("home_safe", "Safe", .2, 10.4, 0, 1, 1.0, 0), ("home_radio", "Radio", 3.95, 1.4, 0, -1, 1.0, 0), ("home_bed", "Bed", 5.35, 1.9, 0, -1, 1.0, 0),
    ("home_dot", "Dot's place", 3.4, 8.6, 0, -1, 1.5, 1), ("home_sal", "Sal's place", 2.6, 2.9, -1, 0, 1.5, 1), ("home_augie", "Augie's place", -.7, 9.3, -1, 0, 1.5, 1),
    ("home_gate", "Garage gate", -3.0, 1.2, 0, -1, 1.5, 2), ("home_yard", "Gate to the yard", -3.0, 10.8, 0, 1, 1.5, 2), ("home_front", "Front door", 1.75, 1.1, 0, -1, 1.0, 2), ("home_side", "Side door to the alley", 6.0, 2.85, 1, 0, 1.0, 2), ("home_back", "Back door to the lane", 5.75, 11.0, 0, 1, 1.0, 2),
]
LAMPS = [(-3, 3.2, 3.5, .5), (-3, 8.6, 3.5, .5), (3.4, 5.75, 3.05, .26), (2.9, 9.9, 3.2, .24), (5.2, 9.0, 3.2, .22), (5.0, 2.1, 3.0, .24)]   # x, y, height, strength: pendants
OUTSIDE = [(7.35, 2.85, 2.75, .3), (-3.0, 12.7, 4.7, .7), (5.0, 12.7, 2.6, .6), (5.05, 18.2, 2.75, .6), (5.05, 23.2, 2.75, .6), (5.05, 27.4, 2.75, .7)]                                     # over the side door, over the back gate, over the shooting bench, on the targets


def build():   # also called hideout()
    """boxes: district.py's ROOMS format. places, lamps, outside: as above. home: the two safe areas x0, x1, y0, y1. clear: nothing else of the yard may stand here. car: x, y, way it faces."""
    return {"boxes": list(SOLID.values()), "places": PLACES, "lamps": LAMPS, "outside": OUTSIDE, "home": [(-IN, IN, .1, 11.9), (LANE[0], LANE[1], 11.7, 29.0)], "clear": (2.5, 7.4, 12.0, 30.8), "car": (*BAY, 0, 1), "lights": [(x, y, z, (1, .72, .42), p, r) for L, r in ((LAMPS, .3), (OUTSIDE, .12)) for x, y, z, p in L], "props": [], "doors": [("home_gate", *GATE[:2], 0, GATE[2], "car"), ("home_yard", *GATE[:2], D, GATE[2], "car"), ("home_front", *DOOR[:2], 0, DOOR[2], "foot"), ("home_back", *BACK[:2], D, BACK[2], "foot")],
            "models": ["SM_Hideout_Room", "SM_Hideout_Lane"]}


def gap(x, y, skip=(), low=.32):
    """Metres from a point to the nearest thing a body walks into."""
    return min(math.hypot(max(0, a - x, x - b), max(0, c - y, y - d)) for n, (a, b, c, d, z0, z1, *_) in SOLID.items() if n not in skip and z0 < 1.9 and z1 > low)


hideout = build


# ---------------------------------------------------------------- what is drawn; every solid piece takes its numbers from SOLID
def models(P):
    import random
    from kit import buildings as B
    T, put, M, r = B.T, B.put, B.Mesh, random.Random(6); S = lambda n: SOLID[n][:6]
    def full(m, n, mat, skip="d"): m.box(*S(n), mat, skip)
    def plate(m, text, at, h=.16):                      # a name board, drawn facing -y and put where it hangs
        s = M("plate"); w = len(text) * h * .8 + .16; s.box(-w / 2, w / 2, -.03, 0, -h * .85, h * .85, "Enamel", "b"); B.letters(s, text, 0, -.034, -h / 2, h, "BldGold", w=h * .6, t=h * .17); put(m, s, at)
    def paint(m, text, x, y, h, turn=0, mat="BldGold"): s = M("paint"); B.letters(s, text, 0, 0, -h / 2, h, mat, w=h * .62, t=h * .15); put(m, s, T(x, y, .021, turn, -90))
    def line(m, x0, x1, y0, y1, mat, z=.02): m.face([(x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z)], mat)
    gate, door, win, br, soot = (*GATE[:2], 0, GATE[2]), (*DOOR[:2], 0, DOOR[2]), (3.2, 6.0, 1.05, 2.75), "Brick", "BldBrickSoot"
    neg = lambda o: (-o[1], -o[0], 0, o[2]); fwd = lambda o: (o[0], o[1], 0, o[2])

    # ---- the house
    m = M("SM_Bld_Hideout"); top, UP = 5.0, 4.0
    B.shell(m, W, D, top, br, 1, ["...."], 5, gh=1.0, fh=3.4, parapet=.5, front_par=False, side_z0=UP, lot_windows="")
    rear, right = [neg(GATE), neg(BACK)], [fwd(SIDE)]
    for holes, at, a, b in ((rear, T(0, D, 0, 180), -7, 7), (right, T(7, 0, 0, 90), 0, D), ([], T(-7, 0, 0, -90), -D, 0)):
        s = M("wall"); B.wall(s, a, b, 0, UP, holes, br)
        for h in holes: B.reveal(s, *h, .3, soot, floor=False)
        put(m, s, at)
    B.wall(m, -7, 7, 0, top + .5, [gate, door, win], br)
    for a, b, z0, z1 in ((-7.0, 7.0, .5, .75), (-5.2, 5.2, .75, 1.05), (-2.6, 2.6, 1.05, 1.4)): m.box(a, b, 0, .32, top + z0, top + z1, br, "d"); m.box(a - .06, b + .06, -.05, .37, top + z1, top + z1 + .09, "BldLimeDark")   # stepped gable
    B.mould(m, [(-.05, 4.55), (-.12, 4.62), (-.12, 4.72), (0, 4.8)], -7, 7, "BldLimeDark")
    for x in (-6.72, -.3, .9, 6.72): m.box(x - .24, x + .24, -.09, .02, 0, 4.55, soot, "bd"); m.box(x - .28, x + .28, -.12, .02, 0, .5, "BldLimeDark", "bd")
    def portal(m, posts):                               # steel round a car gate, its shutter rolled up inside
        m.box(-5.7, -.35, -.06, .2, 3.7, 3.98, "Iron"); m.tube([(-5.4, .42, 3.55), (-.6, .42, 3.55)], .20, "BldTin", 14); m.box(-5.35, -.65, .36, .40, 3.05, 3.5, "BldTin", "")
        for k in range(18): B.ball(m, .02, (-5.55 + k * .3, -.065, 3.84), "BldRust", 6, 3)
        for x in GATE[:2]:
            m.box(x - .07, x + .07, -.05, .3, 0, 3.7, "Iron", "d")
            if posts: B.turn(m, [(.13, 0), (.13, .75), (.10, .82), (0, .84)], "BldGalv", (x + (.22 if x < -3 else -.22), -.42, 0), 12)
    portal(m, True); s = M("rear"); portal(s, False); put(m, s, T(-6, D, 0, 180))
    B.reveal(m, *gate, .35, soot, floor=False); B.reveal(m, *door, .35, soot, floor=False); m.box(1.05, 2.45, -.12, .0, 0, .05, "BldLimeDark", "d")
    a, b, z0, z1 = win; B.reveal(m, a, b, z0, z1, .2, soot); B.frame(m, a, b, z0, z1, .06, .1, .16, "BldSash"); m.box(a - .1, b + .1, -.1, .1, z0 - .1, z0, "BldLimeDark", "b"); m.box(a - .15, b + .15, -.05, .05, z1, z1 + .2, "BldLimeDark", "b")
    for k in range(1, 5): x = a + (b - a) * k / 5; m.box(x - .015, x + .015, .11, .15, z0, z1, "BldSash", "td")
    for k in range(1, 3): z = z0 + (z1 - z0) * k / 3; m.box(a, b, .11, .15, z - .015, z + .015, "BldSash", "lr")
    for k in range(5):
        for j in range(3): x, z = a + (b - a) * k / 5, z0 + (z1 - z0) * j / 3; m.face([(x, .13, z), (x + (b - a) / 5, .13, z), (x + (b - a) / 5, .13, z + (z1 - z0) / 3), (x, .13, z + (z1 - z0) / 3)], r.choice(["BldBlock", "BldBlock", "GlassDark", "BldPrism", "BldBlindLit"]))
    m.box(-5.9, 6.3, -.11, 0, 4.02, 4.56, "Enamel", "b"); B.frame(m, -5.86, 6.26, 4.06, 4.52, .03, -.13, -.11, "BldGold")
    B.letters(m, "BELL & SON", -3.0, -.135, 4.13, .32, "BldGold", w=.26, t=.055, dep=.02); B.letters(m, "MOTOR REPAIRS", 3.1, -.13, 4.17, .24, "BldChina", w=.18, t=.04, dep=.018)
    for x in (-4.4, -1.6, 1.8, 4.6): B.goose_lamp(m, x, -.02, 4.62, .75)
    s = M("side"); B.door_leaf(s, 3.42, 4.5, 0, 2.3, -.055, "PaintGreen", hand=1); B.goose_lamp(s, 2.85, -.02, 2.75, .35); plate(s, "BELL", T(2.85, 0, 2.62), .12); put(m, s, T(7, 0, 0, 90))
    s = M("back"); B.door_leaf(s, -5.18, -4.1, 0, 2.3, -.055, "PaintGreen", hand=-1); B.goose_lamp(s, -5.0, -.02, 2.62, .7); put(m, s, T(0, D, 0, 180))
    s = M("front"); B.door_leaf(s, -1.18, -.1, 0, 2.3, .005, "PaintGreen", hand=1); put(m, s, T(0, .41, 0, 180))
    out = [B.done(m)]

    # ---- the room
    m = M("SM_Hideout_Room"); wal, low, F, Z = "BldRender", "BldCast", .35, .015
    for holes, at, a, b in (([fwd(GATE), fwd(BACK)], T(0, 11.7), -IN, IN), ([neg(GATE), neg(DOOR), (-win[1], -win[0], win[2], win[3])], T(0, F, 0, 180), -IN, IN), ([neg(SIDE)], T(IN, 0, 0, -90), -11.7, -F), ([], T(-IN, 0, 0, 90), F, 11.7)):
        s = M("in"); B.wall(s, a, b, 1.3, ROOF, holes, wal); B.wall(s, a, b, 0, 1.3, holes, low); xs = sorted([a, b] + [v for h in holes if h[2] < 1.34 for v in h[:2]])
        for p, q in zip(xs[::2], xs[1::2]): s.box(p, q, -.02, 0, 1.28, 1.34, "BldOak", "b")
        put(m, s, at)
    s = M("in"); B.reveal(s, -win[1], -win[0], win[2], win[3], .2, wal); [s.box(-win[1] + k * .56, -win[1] + k * .56 + .54, .19, .2, win[2] + j * .567, win[2] + j * .567 + .55, "GlassDark", "b") for k in range(5) for j in range(3)]; s.box(-win[1], -win[0], .2, .21, win[2], win[3], "Iron", "blrtd"); put(m, s, T(0, F, 0, 180))
    line(m, -IN, IN, 0, 12, "GndConcreteDark", Z); m.face([(-IN, F, ROOF), (-IN, 11.7, ROOF), (IN, 11.7, ROOF), (IN, F, ROOF)], "BldOak")
    for x0, x1 in ((-5.4, -.6),): line(m, x0, x1, 0, 12, "GndConcreteDark", Z)
    for k in range(4): y = 1.6 + k * 2.9; m.box(-IN, IN, y, y + .14, 4.42, ROOF, "Iron", "lr"); m.bar((-IN, y + .07, 3.7), (-5.7, y + .07, 4.42), .08, "Iron"); m.bar((IN, y + .07, 3.7), (5.7, y + .07, 4.42), .08, "Iron")
    for x, y, z, p in LAMPS: B.pendant(m, x, y, 4.6, z, .26 if p > .45 else .2)
    for x in (-4.45, -1.55): line(m, x - .05, x + .05, .4, 11.6, "BldGold")                                                   # the way through for a car
    for y in (BAY[1] - 2.95, BAY[1] + 2.95): line(m, -4.4, -1.6, y - .05, y + .05, "BldGold", .019)
    for x in (-3.72, -2.28): m.box(x - .2, x + .2, BAY[1] - 2.3, BAY[1] + 2.3, 0, .035, "BldTin", "d"); [m.box(x - .2, x + .2, BAY[1] - 2.2 + k * .4, BAY[1] - 2.16 + k * .4, .035, .045, "Iron", "d") for k in range(12)]   # the lift lies in the floor
    B.turn(m, [(.24, 0), (.24, .03), (0, .032)], "Chrome", (-3, BAY[1], 0), 16); paint(m, "LIFT", -5.05, BAY[1], .5, 90)
    m.box(-IN, IN, 5.9, 6.02, 4.2, 4.42, "PaintRed", "lr"); m.box(-5.0, -4.6, 5.84, 6.08, 3.95, 4.2, "BldCast"); m.tube([(-4.8, 5.96, 3.95), (-4.8, 5.96, 3.1)], .012, "Chrome", 5); m.tube([(-4.8, 5.96, 3.1), (-4.72, 5.96, 3.02), (-4.8, 5.96, 2.94), (-4.88, 5.96, 3.0)], .022, "Brass", 6)   # hoist
    full(m, "lever", low); s = M("l"); s.box(-.09, .09, -.012, 0, .75, 1.35, "BldTin", "b"); s.tube([(0, -.01, .95), (0, -.12, 1.25)], .018, "Chrome", 6); B.ball(s, .035, (0, -.12, 1.27), "PaintRed"); put(m, s, T(-.45, 11.5))
    # workbench
    x0, x1, y0, y1, _, h = S("bench"); m.box(x0, x1, y0, y1, h - .08, h, "BldOak"); m.box(x0 + .1, x1 - .1, y0 + .12, y1, .12, .18, "BldOak"); m.box(x0 + 2.2, x1 - .12, y0 + .04, y1, .18, h - .08, "BldWalnut", "bt")
    for x in (x0 + .05, x0 + 1.1, x0 + 2.1, x1 - .15): m.box(x, x + .1, y0 + .05, y1 - .05, 0, h - .08, "BldOak", "td")
    for k in range(3): m.box(x0 + 2.26, x1 - .18, y0 + .025, y0 + .04, .24 + k * .21, .41 + k * .21, "BldOak", "b"); B.ball(m, .02, ((x0 + x1) / 2 + 1.05, y0 + .02, .325 + k * .21), "Brass", 6, 4)
    m.box(1.35, 4.45, 11.66, 11.7, 1.25, 2.45, "BldWalnut", "b")
    for k in range(12): x = 1.55 + k * .25; e = r.uniform(.25, .6); m.box(x, x + .05, 11.62, 11.66, 2.25 - e, 2.25, r.choice(["Chrome", "BldGalv", "PaintRed"]), "b"); m.box(x - .03, x + .08, 11.61, 11.66, 2.25 - e, 2.31 - e, "Chrome", "b")
    m.box(1.5, 1.86, 11.2, 11.42, h, h + .2, "BldGalv"); m.box(1.6, 1.76, 11.0, 11.2, h + .1, h + .2, "BldGalv"); m.tube([(1.68, 10.98, h + .13), (1.68, 11.2, h + .13)], .02, "Chrome", 6); m.box(3.7, 4.3, 11.25, 11.55, h, h + .22, "PaintRed"); m.tube([(3.85, 11.4, h + .22), (3.85, 11.4, h + .29), (4.15, 11.4, h + .29), (4.15, 11.4, h + .22)], .012, "Chrome", 5)
    m.box(2.3, 3.3, 11.0, 11.4, h, h + .008, "BldFelt", "d"); m.box(2.45, 2.95, 11.15, 11.2, h + .01, h + .05, "Iron"); m.box(2.9, 3.15, 11.13, 11.22, h + .01, h + .06, "BldWalnut"); plate(m, "WORKBENCH", T(2.9, 11.7, 2.75))
    # safe
    x0, x1, y0, y1, _, h = S("safe"); B.rbox(m, x0, x1, y0 + .06, y1, .08, h, .03, low); m.box(x0 + .04, x1 - .04, y0 + .1, y1, 0, .08, "Iron", "d"); B.frame(m, x0 + .07, x1 - .07, .16, h - .08, .015, y0 + .045, y0 + .06, "BldGold")
    B.turn(m, [(.075, 0), (.07, .03), (.03, .05), (0, .052)], "Brass", n=16, M=T(.2, y0 + .055, .82, 0, 90)); s = M("w"); [s.box(-.13, .13, -.045, -.02, -.012, .012, "Chrome", "") for _ in (0,)]; [put(m, s, T(.2, y0 + .05, .52, ry=60 * k)) for k in range(3)]; plate(m, "SAFE", T(.2, 11.7, 1.75))
    # kit shelves
    x0, x1, y0, y1, _, h = S("shelves")
    for y in (y0, (y0 + y1) / 2 - .03, y1 - .06): [m.box(x, x + .06, y, y + .06, 0, h, "Iron", "d") for x in (x0, x1 - .06) if x > x0 or abs(y - (y0 + y1) / 2) > .1]
    for z in (.12, .68, 1.24, h - .04): m.box(x0, x1, y0, y1, z, z + .04, "BldOak")
    for z in (.16, .72, 1.28):
        y = y0 + .12
        while y < y1 - .5: w, e, c = r.uniform(.24, .46), r.uniform(.2, .4), r.choice(["BldHide", "BldTin", "BldGalv", "PaintGreen", "BldWalnut", "BldGhost", "PaintMaroon"]); m.box(x0 + .08, x1 - .1, y, y + w, z, z + e, c, "d"); m.box(x0 + .065, x1 - .1, y - .012, y + w + .012, z + e - .05, z + e + .012, "BldWalnut" if c != "BldWalnut" else "BldHide", "r"); m.box(x0 + .068, x0 + .08, y + w / 2 - .06, y + w / 2 + .06, z + .06, z + .13, "Paper", "r"); y += w + r.uniform(.06, .14)
    plate(m, "KIT", T(IN, (y0 + y1) / 2, 2.35, -90), .2)
    # four masks over a cabinet: heron, moon, furnace, clock
    x0, x1, y0, y1, _, h = S("mask wall"); m.box(x0, x1, y0, y1, 0, .9, "BldWalnut", "d"); m.box(x0 - .02, x1, y0 - .02, y1 + .02, .9, .95, "BldOak"); m.box(x1 - .05, x1, y0, y1, .95, h - .08, "BldFelt", "r"); m.box(x0 + .1, x1, y0, y1, h - .08, h, "BldOak")
    for k in range(4): y = y0 + (y1 - y0) * (k + .5) / 4; m.box(x0 - .012, x0, y - .26, y + .26, .12, .8, "BldOak", ""); B.ball(m, .018, (x0 - .015, y + .2, .5), "Brass", 6, 4)
    for y in (y0, y1 - .05): m.box(x0 + .1, x1, y, y + .05, .95, h - .08, "BldOak", "td")
    disc = lambda s, R, mat, z=0, y=0: B.turn(s, [(R, 0), (R * .9, .05), (R * .55, .085), (0, .1)], mat, n=20, M=T(0, y, z, 0, 90))
    def eyes(s, z, w=.075, mat="BldVitro", y=-.1): [B.ball(s, .032, (e * w, y, z), mat, 8, 5) for e in (-1, 1)]
    k = M("heron"); disc(k, .19, "BldGalv"); k.loft([[(-.055, -.08, .05), (.055, -.08, .05), (.055, -.11, .0), (-.055, -.11, .0)][::-1], [(-.008, -.15, -.33), (.008, -.15, -.33), (.008, -.16, -.34), (-.008, -.16, -.34)][::-1]], "BldGold", True, False); [k.box(e * .05 - .01, e * .05 + .01, -.03, -.01, .15, .32, "BldVitro") for e in (-1, 0, 1)]; eyes(k, .07, .085, "BldGold")
    n = M("moon"); disc(n, .23, "BldChina"); n.box(-.09, .09, -.1, -.085, -.12, -.1, "BldVitro"); eyes(n, .04); [B.ball(n, .025, (x, -.07, z), "BldGalv", 8, 4) for x, z in ((.12, .13), (-.15, -.06), (.13, -.09))]
    u = M("furnace"); B.rbox(u, -.19, .19, -.1, 0, -.23, .21, .03, "Iron"); u.box(-.13, .13, -.112, -.1, -.17, -.02, "BldFoot"); [u.box(-.12 + q * .06, -.1 + q * .06, -.125, -.112, -.18, -.01, "Iron") for q in range(5)]; eyes(u, .1, .08, "BldFoot"); u.box(-.05, .05, -.08, -.02, .21, .3, "BldRust")
    c = M("clock"); B.clock_face(c, .2, -.02, 0, 9.2); c.box(-.03, .03, -.06, 0, .22, .3, "Brass")
    for q, (s, t) in enumerate(((k, "HERON"), (n, "MOON"), (u, "FURNACE"), (c, "CLOCK"))): y = y1 - (y1 - y0) * (q + .5) / 4; put(m, s, T(x1 - .05, y, 1.72, -90)); plate(m, t, T(x1 - .05, y, 1.13, -90), .062)
    plate(m, "MASKS", T(IN, (y0 + y1) / 2, 2.72, -90), .2)
    # planning table: the district at one scale, turned the way it really lies; red is the shop, gold is this garage, the red cord is the way home
    x0, x1, y0, y1, _, h = S("table"); z = .84; m.box(x0 + .1, x1 - .1, y0 + .1, y1 - .1, 0, z - .07, "BldWalnut", "td"); m.box(x0, x1, y0, y1, z - .07, z, "BldOak"); B0 = P["bounds"]; k = min((y1 - y0 - .12) / (B0[2] - B0[0]), (x1 - x0 - .12) / (B0[3] - B0[1])); cx, cy = (B0[0] + B0[2]) / 2, (B0[1] + B0[3]) / 2
    on = lambda wx, wy: ((x0 + x1) / 2 - (wy - cy) * k, (y0 + y1) / 2 + (wx - cx) * k); a, b = on(B0[0], B0[3]), on(B0[2], B0[1]); m.box(a[0], b[0], a[1], b[1], z, z + .006, "BldInk", "d")
    def flat(wx0, wx1, wy0, wy1, za, zb, mat):
        p, q = on(max(wx0, B0[0]), min(wy1, B0[3])), on(min(wx1, B0[2]), max(wy0, B0[1]))
        if q[0] - p[0] > .004 and q[1] - p[1] > .004: m.box(p[0], q[0], p[1], q[1], za, zb, mat, "d")
    for R in P["roads"]: flat(R["x0"], R["x1"], R["y0"], R["y1"], z + .006, z + .009, "BldCurtain")
    seen, home = set(), (-79.94, 24.12)
    for q in P["boxes"]:
        X, Y, yaw, hx, hy, bz, bt = q[:7]
        if yaw % 180 == 90: hx, hy = hy, hx
        if q[7] or bt < 4.2 or min(hx, hy) < 2 or (round(X), round(Y)) in seen or not (B0[0] + 2 < X < B0[2] - 2 and B0[1] + 2 < Y < B0[3] - 2): continue
        seen.add((round(X), round(Y))); shop, me = abs(X) < 6 and 0 < Y < 12, math.hypot(X - home[0], Y - home[1]) < 3
        if not shop: flat(X - hx + .3, X + hx - .3, Y - hy, Y + hy, z + .006, min(z + .006 + bt * k * .5, h), "BldGold" if me else ("BldHide", "BldGhost", "BldClay", "BldGhost")[(round(X) * 7 + round(Y)) % 4])
    flat(-5.5, 5.5, 0, 12, z + .006, z + .006 + 22 * k, "PaintRed"); B.tag(m, *on(4, -3), z + .2)
    way = [(0, -5), (0, -10.1), (-96.2, -10.1), (-96.2, 27.1), (-86, 27.1)]; m.tube([(*on(*p), z + .018) for p in way], .009, "PaintRed", 6); [B.turn(m, [(.018, 0), (.004, .02), (.004, .05), (.014, .055), (0, .065)], "Brass", (*on(*p), z + .01), 8) for p in way[1:4]]
    for p in ((x0, x0 + .03, y0, y1), (x1 - .03, x1, y0, y1), (x0 + .03, x1 - .03, y0, y0 + .03), (x0 + .03, x1 - .03, y1 - .03, y1)): m.box(*p, z, z + .035, "BldWalnut", "d")
    for a in (90, -90): plate(m, "PLAN", T(3.4 + a * .0004, 5.75, 2.45, a), .2)
    for y in (5.4, 6.1): m.tube([(3.4, y, 2.6), (3.4, y, 4.7)], .008, "Iron", 5)
    # map of the town on the left wall
    m.box(-IN, -IN + .04, 2.95, 5.25, 1.42, 3.06, "BldVitro", "l"); m.box(-IN + .04, -IN + .05, 3.0, 5.2, 1.47, 3.01, "BldGhost", "l")
    kx = min(2.1 / (B0[2] - B0[0]), 1.46 / (B0[3] - B0[1]))
    for R in P["roads"]: y, e = [4.1 + (v - cx) * kx for v in (R["x0"], R["x1"])], [2.24 + (v - cy) * kx for v in (R["y0"], R["y1"])]; m.box(-IN + .05, -IN + .054, *y, *e, "BldInk", "l")
    for X, Y, mat in ((0, 6, "PaintRed"), (*home, "BldGold")): m.box(-IN + .054, -IN + .062, 4.1 + (X - 6) * kx, 4.1 + (X + 6) * kx, 2.24 + (Y - 6) * kx, 2.24 + (Y + 6) * kx, mat, "l")
    # radio on its cabinet, bed, air tank, tyres, drum
    x0, x1, y0, y1, _, h = S("radio"); m.box(x0, x1, y0, y1 - .02, 0, .52, "BldOak", "d"); m.box(x0 + .04, x0 + .43, y1 - .02, y1, .06, .48, "BldWalnut", "b"); m.box(x1 - .43, x1 - .04, y1 - .02, y1, .06, .48, "BldWalnut", "b"); put(m, B.radio(0), T((x0 + x1) / 2 - .1, (y0 + y1) / 2, .52, 180)); put(m, B.cup(), T(x0 + .14, .6, .52, 30)); plate(m, "RADIO", T(3.95, .35, 2.98, 180), .11)
    x0, x1, y0, y1, _, h = S("bed"); m.box(x0, x1, y0, y1, .24, .3, "Iron"); B.rbox(m, x0 + .02, x1, y0 + .02, y1 - .02, .3, .46, .04, "BldLinen"); B.rbox(m, x0, x1 - .55, y0, y1, .33, .5, .04, "PaintMaroon"); B.rbox(m, x1 - .46, x1 - .04, y0 + .16, y1 - .16, .44, h, .045, "BldChina")
    for y in (y0, y1 - .05): m.box(x0, x0 + .05, y, y + .05, 0, h, "Iron", "d"); m.box(x1, x1 + .06, y, y + .05, 0, .95, "Iron", "d")
    for z in (.62, .9): m.box(x1 + .01, x1 + .05, y0 + .05, y1 - .05, z, z + .05, "Iron", "lr")
    for q in range(5): y = y0 + .16 + q * .15; m.box(x1 + .02, x1 + .04, y, y + .02, .3, .9, "Iron", "td")
    plate(m, "BED", T(5.6, .35, 2.98, 180), .11)
    x0, x1, y0, y1, _, h = S("air tank"); s = M("tank"); s.loft([[(.26 * R * math.cos(math.tau * j / 14), .26 * R * math.sin(math.tau * j / 14), e) for j in range(14)] for e, R in ((0, .5), (.08, 1), (1.42, 1), (1.5, .5))], "PaintGreen"); put(m, s, T((x0 + x1) / 2, y1, .56, 0, 90)); [m.box(x0 + .06, x1 - .06, y, y + .06, 0, .4, "Iron", "d") for y in (y0 + .2, y1 - .3)]; m.box(x0 + .1, x1 - .1, y0 + .3, y0 + .8, .8, h, "Iron"); B.turn(m, [(.16, 0), (.16, .05), (0, .055)], "BldRust", n=16, M=T((x0 + x1) / 2, y0 + .3, .97, 0, 90))
    x0, x1, y0, y1, _, h = S("tyres"); [B.turn(m, [(.22, 0), (.33, .02), (.345, .09), (.33, .16), (.22, .18), (.20, .09), (.22, 0)], "Rubber", ((x0 + x1) / 2, (y0 + y1) / 2, .015 + k * .185), 18, top=False) for k in range(4)]
    x0, x1, y0, y1, _, h = S("oil drum"); B.turn(m, [(.29, 0), (.29, .02), (.275, .04), (.275, .28), (.29, .30), (.275, .32), (.275, .56), (.29, .58), (.275, .60), (.275, .84), (.29, .86), (.27, .88), (0, .875)], "BldRust", ((x0 + x1) / 2, (y0 + y1) / 2, .015), 18)
    # where the crew stand: a mat with a name each
    for i, _, x, y, fx, fy, _, what in PLACES:
        if what != 1: continue
        t = {"home_dot": "DOT", "home_sal": "SAL", "home_augie": "AUGIE"}[i]; s = M("mat"); s.box(-.55, .55, -.45, .45, 0, .012, "PaintMaroon", "d"); [s.box(*p, .012, .014, "BldGold", "d") for p in ((-.5, .5, -.41, -.38), (-.5, .5, .38, .41))]; g = M("g"); B.letters(g, t, 0, 0, -.11, .22, "BldGold", w=.13, t=.035); put(s, g, T(0, -.2, .016, 0, -90)); put(m, s, T(x, y, .016, math.degrees(math.atan2(fx, -fy))))
    s = M("exit"); plate(s, "LANE", T(5.75, 0, 2.62), .15); put(m, s, T(0, 11.7)); plate(m, "ALLEY", T(IN, 2.85, 2.62, -90), .15); plate(m, "STREET", T(1.75, F, 2.62, 180), .15); plate(m, "YARD", T(-3, 11.7, 4.05), .2)
    out.append(B.done(m))

    # ---- the lane
    m = M("SM_Hideout_Lane"); X0, X1, Y0, Y1 = LANE; line(m, X0, X1, Y0, Y1, "GndConcreteDark", .012)
    for n, x in (("lane fence, left", 0), ("lane fence, right", 0)):
        x0, x1, y0, y1, _, h = S(n); xm = (x0 + x1) / 2
        for k in range(10): y = y0 + (y1 - y0 - .12) * k / 9; m.box(x0, x1, y, y + .12, 0, h, "BldOak", "d")
        m.box(xm - .02, xm + .02, y0, y1, .06, h - .06, "BldTin", "d"); m.box(x0, x1, y0, y1, h - .06, h, "BldOak", ""); m.box(x0 + .02, x1 - .02, y0, y1, 1.0, 1.08, "BldOak", "")
    full(m, "lane end", "BldOak"); x0, x1, y0, y1, _, h = S("sandbags"); m.box(x0, x1, y0 + .2, y1, 0, h - .05, "Cloth", "d")
    for k in range(9):
        for q in range(6): w = (x1 - x0) / 6; a = x0 + q * w + (w / 2 if k % 2 and q < 5 else 0); e = k * .255; B.rbox(m, a + .01, min(a + w - .01, x1), y0 + r.uniform(0, .05), y0 + .4, e, min(e + .25, h), .07, r.choice(["BldLinen", "BldGhost", "BldLinen", "BldCurtain"]))
    x0, x1, y0, y1, _, h = S("shooting bench"); m.box(x0, x1, y0, y1, h - .07, h, "BldOak"); m.box(x0 + .05, x1 - .05, y0 + .08, y1 - .08, 0, h - .07, "BldWalnut", "td"); m.box(3.6, 4.1, y0 + .1, y1 - .1, h, h + .1, "PaintGreen"); m.box(3.59, 4.11, y0 + .09, y1 - .09, h + .1, h + .13, "BldCast"); m.box(3.75, 3.95, y0 + .095, y0 + .1, h + .03, h + .07, "Paper", ""); m.box(4.5, 5.2, y0 + .06, y1 - .06, h, h + .008, "BldFelt", "d")
    for k, n in ((5, "target 5"), (10, "target 10"), (14, "target 14")):
        x0, x1, y0, y1, _, h = S(n); xm = (x0 + x1) / 2; [m.box(x, x + .05, y0 + .01, y1, 0, .7, "BldOak", "d") for x in (x0 + .05, x1 - .1)]; m.box(x0, x1, y0 + .01, y1, .7, h, "BldChina"); s = M("man"); B.poly(s, [(a, z * 1.05) for a, z in B.SIL["hat"]], 0, "BldVitro"); put(m, s, T(xm, y0 + .006, .72, s=1) @ B.Matrix.Scale(.9, 4)); s = M("ring"); B.turn(s, [(.085, 0), (0, .001)], "PaintRed", n=16, M=T(0, 0, 0, 0, 90)); put(m, s, T(xm, y0 + .003, 1.12))
        y = 13.95 + k; line(m, X0, X1, y - .04, y + .04, "BldGold"); paint(m, str(k), X1 - .5 if k != 10 else X0 + .5, y - .4, .45)
    for _, y, z, _ in OUTSIDE[3:]: m.tube([(3.16, y, 2.5), (3.16, y, z + .35), (5.05, y, z + .35), (5.05, y, z + .15)], .022, "Iron", 6); B.turn(m, [(.22, 0), (.23, .012), (.12, .12), (.045, .18), (0, .19)], "BldCast", (5.05, y, z), 14); B.ball(m, .05, (5.05, y, z + .02), "BldBulb", 8, 5)
    out.append(B.done(m)); return out

if __name__ == "__main__":
    from collections import deque
    S, R = .05, .27; free = lambda i, j: gap(i * S, j * S) >= R; start = (round(-3 / S), round(-1 / S)); seen, todo = {start}, deque([start])
    while todo:
        i, j = todo.popleft()
        for a, b in ((i + 1, j), (i - 1, j), (i, j + 1), (i, j - 1)):
            if (a, b) not in seen and -9 / S < a < 9 / S and -2 / S < b < 31 / S and free(a, b): seen.add((a, b)); todo.append((a, b))
    for p in PLACES: g = gap(p[2], p[3]); print(f"{p[0]:14}{p[1]:26}room round him {g:.2f} m", "reached" if (round(p[2] / S), round(p[3] / S)) in seen else "NOT REACHED")
    import os, re, json; js = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "../Web/src/hideout.js")).read(); arr = lambda n: json.loads(re.sub(r"(?<![0-9])\.", "0.", re.search(rf"const {n} = (\[\[.*?\]\]);", js)[1])); rj = dict(re.findall(r"(home_\w+): ([\d.]+)", js))
    same = [list(map(float, a)) for a in arr("AREAS")] == [list(map(float, a)) for a in build()["home"]], [list(map(float, a)) for a in arr("LAMPS")] == [list(map(float, a)) for a in LAMPS], all(float(rj.get(p[0], 1.2)) == p[6] for p in PLACES)
    print("areas, lamps and reach in Web/src/hideout.js:", *("the same" if q else "NOT THE SAME" for q in same))
