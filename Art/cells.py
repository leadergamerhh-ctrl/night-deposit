"""The cells of the police station (phase 4, step 4), looks only: three cells under the street, the corridor before them and the sergeant's corner. It stands by itself far outside the town.
Frame: x along the corridor, y into the cells, the floor at 0; the street outside lies at STREET. Only the models. Where and when: home_things() in Content/Python/nr_plan.py, nr.Cell in Game/NRTownHome.cpp. The sizes below are for the rules, which take them over later."""
import math
import random
from kit import buildings as B
from nr_mesh import MATS
T, put, M, PI = B.T, B.put, B.Mesh, math.pi
MATS.update({"JailCream": ("Plaster", (.82, .76, .58), 1, 0, 0), "JailGreen": ("Plaster", (.13, .22, .17), .8, 0, 0), "JailFloor": ("Sidewalk", (.62, .60, .58), .9, 0, 0), "JailBar": (None, (.030, .034, .036), .42, .55, 0), "JailRub": (None, (.15, .15, .15), .3, .8, 0),
             "JailBlanket": (None, (.085, .088, .080), .95, 0, 0), "JailStripe": (None, (.035, .05, .09), .95, 0, 0), "JailTick": (None, (.40, .37, .29), .95, 0, 0), "JailHole": (None, (.004, .004, .004), 1, 0, 0), "JailDust": (None, (.17, .15, .12), .95, 0, 0), "JailOak": (None, (.135, .062, .026), .38, 0, 0), "JailBrick": (None, (.115, .043, .027), .9, 0, 0), "JailBrickDark": (None, (.075, .034, .026), .9, 0, 0), "JailBrickPale": (None, (.15, .068, .042), .9, 0, 0), "JailMortar": (None, (.135, .125, .105), .98, 0, 0), "JailWet": (None, (.016, .017, .018), .08, 0, 0)})
CELLS = ((.3, 2.7), (3.0, 5.4), (5.7, 8.1))                  # x from and to, inside
GRILLE, BACK, TOP, WALL = 2.2, 5.3, 3.1, .45                 # y of the bars and of the back wall, the ceiling, how thick the wall to the street is
DOOR = (.55, 1.45)                                          # the door in the bars, from the left wall of each cell
WIN = (.50, 2.20, 2.78)                                    # half width of a window, its sill and its head; always in the middle of the cell
STREET = 1.78                                               # so high lies the pavement outside: one sees shoes pass
SGT = (8.4, 12.8, 0, 5.3)                                   # the sergeant's corner
DESK = (10.3, 11.05, 1.5, 3.9)                              # he sits behind it and looks along the corridor
LOOSE = (1.767, .6805, .235, .075, .20)                       # the loose brick in the back wall of the middle cell: x from its left wall, z of its middle, width, height, how deep the hole is


def side(m, at, turn, u0, u1, holes=(), top=TOP):
    """One painted wall, green below and cream above. turn 0 looks to -y, 90 to +x, -90 to -x, 180 to +y."""
    s = M("s"); B.wall(s, u0, u1, .14, 1.28, holes, "JailGreen"); B.wall(s, u0, u1, 1.34, top, holes, "JailCream")
    edges = sorted({u0, u1} | {v for h in holes if h[2] < 1.3 for v in h[:2]})
    for a, b in zip(edges, edges[1:]):
        if any(h[0] < (a + b) / 2 < h[1] and h[2] < .1 for h in holes): continue
        s.box(a, b, -.022, 0, 0, .14, "BldVitro", "bdlr"); s.box(a, b, -.006, 0, 1.28, 1.34, "BldVitro", "blr")
    put(m, s, T(*at, 0, turn))


BARE = (.80, 2.32, .20, 1.24)                               # in this field of the middle cell's back wall the plaster came off: x from its left wall, z


def patch(m, a, seed):
    """Plaster with a broken edge, mortar behind it, and bricks one by one. The wall looks to -y; a is its left end."""
    r = random.Random(seed); x0, x1, z0, z1 = a + BARE[0], a + BARE[1], BARE[2], BARE[3]; cx, cz, lx, lz = (x0 + x1) / 2, (z0 + z1) / 2, a + LOOSE[0], LOOSE[1]; W, H, gap, n = LOOSE[2], LOOSE[3], .012, 72
    out, rim = [], []
    for k in range(n):                                        # the same direction on the frame and on the broken edge
        q = 2 * PI * k / n; c, s = math.cos(q), math.sin(q); f = min((x1 - x0) / 2 / max(1e-6, abs(c)), (z1 - z0) / 2 / max(1e-6, abs(s)))
        out.append((cx + c * f, cz + s * f)); e = .80 + .10 * math.sin(3 * q + 1) + .05 * math.sin(7 * q) + r.uniform(-.045, .045); rim.append((cx + c * e * (x1 - x0) / 2, cz + s * e * (z1 - z0) / 2))
    for sx in (-1, 1):                                        # the corners of the frame belong to it
        for sz in (-1, 1): k = min(range(n), key=lambda k: math.dist(out[k], (cx + sx * (x1 - x0) / 2, cz + sz * (z1 - z0) / 2))); out[k] = (cx + sx * (x1 - x0) / 2, cz + sz * (z1 - z0) / 2)
    for k in range(n):
        o, p, u, v = out[k], out[(k + 1) % n], rim[(k + 1) % n], rim[k]
        m.face([(o[0], 0, o[1]), (p[0], 0, p[1]), (u[0], 0, u[1]), (v[0], 0, v[1])], "JailGreen"); m.face([(v[0], 0, v[1]), (u[0], 0, u[1]), (u[0], .03, u[1]), (v[0], .03, v[1])], "JailDust")
    B.wall(m, x0, x1, z0, z1, [(lx - W / 2 - .006, lx + W / 2 + .006, lz - H / 2 - .005, lz + H / 2 + .005)], "JailMortar", .021)
    for j in range(-1, 12):
        z = lz + (j - 4) * (H + gap)
        for i in range(-5, 6):
            x = lx + (i + .5 * (j % 2)) * (W + gap)
            if not (x0 < x - W / 2 and x + W / 2 < x1 and z0 < z - H / 2 and z + H / 2 < z1) or (i == 0 and j == 4): continue
            s = M("b"); d = r.uniform(.006, .013); B.rbox(s, -W / 2, W / 2, -H / 2, H / 2, -.03, -d, .004, r.choice(("JailBrick", "JailBrick", "JailBrickDark", "JailBrickPale")))
            put(m, s, T(x + r.uniform(-.002, .002), 0, z + r.uniform(-.0015, .0015), 0, 90))
    o = M("o"); w, h = W / 2 + .006, H / 2 + .005; B.reveal(o, lx - w, lx + w, lz - h, lz + h, LOOSE[4], "JailHole", .021); B.wall(o, lx - w, lx + w, lz - h, lz + h, [], "JailHole", .021 + LOOSE[4]); put(m, o, T())


def tilt(m):
    """It was put back in a hurry: a little askew."""
    q = M(m.name); put(q, m, T(0, 0, 0, 0, 0, 2.6)); return q


def brick():
    """The loose one, a model of its own: it can be drawn out. Origin: the middle of its front; it lies behind, along +y."""
    m = M("SM_Cell_Brick"); _, _, w, h, _ = LOOSE; s = M("b"); B.rbox(s, -w / 2 + .003, w / 2 - .003, -h / 2 + .003, h / 2 - .002, -.14, .016, .006, "JailBrickPale"); put(m, s, T(rz=0, rx=90)); m = tilt(m)
    for k in range(4): m.tube([(-.108 + .006 * k, -.0166, -.018 + .011 * k), (-.082 + .007 * k, -.0166, -.014 + .0105 * k)], .0014, "JailDust", 3)        # somebody has pried here before
    return m


def bunk(m, x):
    """Iron leaf on two chains, a thin mattress, a folded blanket. It hangs on the wall at x, its length along y."""
    y0, y1, z = BACK - 2.05, BACK - .12, .46
    m.box(x, x + .03, y0, y1, z - .05, z, "JailBar", "l"); m.box(x + .66, x + .69, y0, y1, z - .05, z, "JailBar"); [m.box(x + .03, x + .66, y, y + .03, z - .05, z, "JailBar", "lr") for y in (y0, y1 - .03)]
    for k in range(10): y = y0 + .12 + k * .19; m.box(x + .03, x + .66, y, y + .035, z - .018, z - .008, "JailRub", "lr")
    for y in (y0 + .12, y1 - .12):
        a, b = (x + .675, y, z), (x + .012, y, z + .74)
        for k in range(19): t = (k + .5) / 19; p = [a[i] + (b[i] - a[i]) * t for i in range(3)]; s = M("l"); s.tube([(.021 * math.cos(q * PI / 4), .011 * math.sin(q * PI / 4), 0) for q in range(9)], .0038, "JailRub", 5); put(m, s, T(*p, 0, 90 * (k % 2), 48))
        m.box(x, x + .02, y - .03, y + .03, z + .69, z + .78, "JailBar", "l")
    def pad(a, b, c, d, z0, z1, mat, r=.03, n=12):            # soft: round edges and a little hollow in the middle
        P = lambda q, zz: [(a + q + (b - a - 2 * q) * u, c + q + (d - c - 2 * q) * v, zz - (.012 if zz == z1 and .2 < v < .8 else 0)) for u, v in [(k / n, 0) for k in range(n)] + [(1, k / n) for k in range(n)] + [(1 - k / n, 1) for k in range(n)] + [(0, 1 - k / n) for k in range(n)]]
        m.loft([P(r, z0), P(0, z0 + r), P(0, z1 - r), P(r * .4, z1 - r * .3), P(r * 1.3, z1)], mat)
    pad(x + .05, x + .65, y0 + .05, y1 - .05, z, z + .085, "JailTick")
    for k in range(7): u = x + .11 + k * .08; m.box(u, u + .016, y0 + .10, y1 - .10, z + .078, z + .0868, "JailStripe", "d")
    pad(x + .10, x + .58, y1 - .42, y1 - .10, z + .08, z + .17, "JailTick", .04)
    for k in range(3): pad(x + .07, x + .63, y0 + .10 - .005 * k, y0 + .48 + .008 * k, z + .083 + .032 * k, z + .117 + .032 * k, "JailBlanket", .014)
    m.box(x + .072, x + .628, y0 + .20, y0 + .235, z + .177, z + .1815, "JailStripe", "d")


def basin(m, x, y):
    """On the wall that looks to -x at x. One tap, a pipe, a bucket below for everything else."""
    s = M("b"); B.turn(s, [(.03, -.10), (.13, -.085), (.18, -.02), (.19, .035), (.20, .04), (.20, .05), (.175, .05), (.165, .0), (.10, -.06), (.02, -.07), (0, -.07)], "BldChina", n=24, top=False); put(m, s, T(x - .215, y, .84))
    m.box(x - .03, x, y - .16, y + .16, .78, 1.08, "BldChina", "r"); m.tube([(x - .02, y, 1.0), (x - .09, y, 1.02), (x - .16, y, 1.0), (x - .17, y, .965)], .011, "JailRub", 8); m.tube([(x - .03, y - .03, 1.035), (x - .03, y + .03, 1.035)], .009, "JailRub", 6)
    m.tube([(x - .215, y, .75), (x - .215, y, .55), (x - .15, y, .48), (x - .0, y, .48)], .02, "JailBar", 8)
    for k, (w, z) in enumerate(((.004, .90), (.006, .84))): m.box(x - .2 - .1 * k, x - .195 - .1 * k, y - .176 + .03 * k, y - .17 + .03 * k, z - .03, z - .03 + w, "BldRust")
    cx, cy = x - .28, y + .62; B.turn(m, [(.105, 0), (.135, .27), (.143, .275), (.143, .285), (.133, .283), (.10, .03), (0, .03)], "BldTin", (cx, cy, 0), 22, top=False); m.tube([(cx + .14 * math.cos(a), cy + .05 * math.sin(a), .275 - .12 * abs(math.sin(a))) for a in [PI * k / 10 for k in range(11)]], .004, "JailRub", 5)


def grille(m, x0, x1):
    """Round bars with flat iron across; the way in is left free for the door."""
    a, b = x0 + DOOR[0], x0 + DOOR[1]; y = GRILLE
    for u, v in ((x0, a), (b, x1)):
        n = max(1, round((v - u) / .115))
        for k in range(1, n): x = u + (v - u) * k / n; m.tube([(x, y, 0), (x, y, 2.5)], .0125, "JailBar", 10)
        for z in (.10, 1.05, 2.12): m.box(u, v, y - .008, y + .008, z - .025, z + .025, "JailBar", "lr")
    for x in (a, b): m.box(x - .022, x + .022, y - .022, y + .022, 0, 2.5, "JailBar", "td")
    for k in range(1, 8): x = a + (b - a) * k / 8; m.tube([(x, y, 2.14), (x, y, 2.5)], .0125, "JailBar", 10)
    m.box(a, b, y - .02, y + .02, 2.10, 2.14, "JailBar", "lr"); m.box(x0, x1, y - .03, y + .03, 2.48, 2.54, "JailBar", "lr"); m.box(a, b, y - .03, y + .03, 0, .012, "JailRub", "lrd")
    m.box(b - .03, b + .03, y - .034, y - .018, .95, 1.17, "JailBar")


def door():
    """Origin: its hinge at the floor; shut it lies along +x, the lock looks to the corridor at -y."""
    m = M("SM_Cell_Door"); w = DOOR[1] - DOOR[0] - .05
    for x in (.025, w): m.box(x - .018, x + .018, -.018, .018, .02, 2.08, "JailBar")
    for k in range(1, 7): x = .025 + (w - .025) * k / 7; m.tube([(x, 0, .04), (x, 0, 2.06)], .0125, "JailBar", 10)
    for z in (.05, .78, 1.32, 2.055): m.box(.04, w - .018, -.009, .009, z - .025, z + .025, "JailBar", "lr")
    m.box(w - .19, w + .018, -.045, .045, .90, 1.20, "JailBar"); B.frame(m, w - .18, w + .008, .91, 1.19, .012, -.05, -.044, "JailRub", skip="")
    B.turn(m, [(.026, 0), (.024, .006), (.012, .007)], "Brass", n=18, M=T(w - .09, -.045, 1.06, 0, 90), top=False); m.box(w - .094, w - .086, -.0535, -.044, 1.03, 1.062, "JailHole", "b"); B.turn(m, [(.008, 0), (.008, .009), (0, .009)], "JailHole", n=12, M=T(w - .09, -.045, 1.064, 0, 90))
    m.box(w + .012, w + .04, -.012, .012, 1.0, 1.04, "JailRub"); m.tube([(w - .30, -.012, .98), (w - .30, -.07, .98), (w - .30, -.07, 1.14), (w - .30, -.012, 1.14)], .009, "JailRub", 8)
    for z in (.28, 1.84): m.tube([(0, 0, z - .07), (0, 0, z + .07)], .02, "JailRub", 10)
    m.box(.16, w - .22, -.012, -.009, 1.27, 1.37, "JailBar", "b"); return m


def scratches(m, x, z, n, seed):
    """Days, in fives, scratched into the paint of a wall that looks to -y."""
    r = random.Random(seed)
    for k in range(n):
        g, i = divmod(k, 5); u = x + g * .135
        if i < 4: m.tube([(u + i * .02 + r.uniform(-.003, .003), -.001, z + r.uniform(-.006, .006)), (u + i * .02 + r.uniform(-.004, .004), -.001, z + .075 + r.uniform(-.008, .008))], .0016, "JailTick", 3)
        else: m.tube([(u - .014, -.0012, z + .018), (u + .074, -.0012, z + .06)], .0016, "JailTick", 3)


def caged(m, x, y, z):
    """A bulb in a wire cage under the ceiling."""
    B.turn(m, [(.085, 0), (.085, -.02), (.05, -.05), (.04, -.06)], "JailBar", (x, y, z), 18, top=False); B.ball(m, .042, (x, y, z - .115), "BldBulb", 14, 8)
    for k in range(6): a = PI * k / 3; m.tube([(x + .05 * math.cos(a), y + .05 * math.sin(a), z - .05), (x + .085 * math.cos(a), y + .085 * math.sin(a), z - .11), (x + .055 * math.cos(a), y + .055 * math.sin(a), z - .185), (x, y, z - .20)], .0035, "JailRub", 5)
    for q, h in ((.083, .10), (.062, .175)): m.tube([(x + q * math.cos(2 * PI * k / 18), y + q * math.sin(2 * PI * k / 18), z - h) for k in range(19)], .003, "JailRub", 5)


def house():
    """Walls, floor, bars, what stands in the cells."""
    m = M("SM_Cells"); X1, Y1 = SGT[1], BACK
    m.face([(0, 0, 0), (X1, 0, 0), (X1, Y1, 0), (0, Y1, 0)], "JailFloor"); m.face([(0, Y1, TOP), (X1, Y1, TOP), (X1, 0, TOP), (0, 0, TOP)], "JailCream")
    for x in (2.85, 5.55): m.box(x - .004, x + .004, 0, GRILLE - .15, .0, .002, "BldVitro", "d")
    m.box(0, 8.4, GRILLE - .42, GRILLE - .36, 0, .0035, "PaintRed", "d")                                            # nobody stands nearer to the bars than this
    side(m, (0, 0), 180, -X1, 0, [(-4.9, -4.0, .0, 2.1)]); side(m, (0, 0), 90, 0, GRILLE); side(m, (X1, 0), -90, -Y1, 0)
    wins = [((a + b) / 2 - WIN[0], (a + b) / 2 + WIN[0], WIN[1], WIN[2]) for a, b in CELLS]
    for k, (a, b) in enumerate(CELLS):
        hole = [wins[k]]; u, v = wins[k][:2]; lx = a + LOOSE[0]
        if k == 1: hole.append((a + BARE[0], a + BARE[1], BARE[2], BARE[3]))
        side(m, (0, BACK), 0, a, b, hole); side(m, (a, 0), 90, GRILLE - .12, BACK); side(m, (b, 0), -90, -BACK, -GRILLE + .12)
        B.reveal(m, u, v, WIN[1], WIN[2], WALL, "JailCream", BACK); m.box(u - .03, v + .03, BACK - .035, BACK + .01, WIN[1] - .05, WIN[1], "Stone", "b")
        for j in range(8): x = u + .06 + (v - u - .12) * j / 7; m.tube([(x, BACK + .17, WIN[1]), (x, BACK + .17, WIN[2])], .019, "JailBar", 10)
        m.box(u, v, BACK + .162, BACK + .178, 2.47, 2.51, "JailBar", "lr"); m.box(u, v, BACK + .22, BACK + WALL, WIN[1] + .001, WIN[1] + .004, "JailWet", "d")
        bunk(m, a); basin(m, b, BACK - 1.75); grille(m, a, b)
        s = M("n"); B.turn(s, [(.10, 0), (.10, .008), (.088, .012), (0, .012)], "BldCreamInk", n=26, M=T(0, 0, 0, 0, 90)); B.letters(s, str(k + 1), 0, -.0135, -.055, .11, "BldVitro", w=.06, t=.017); put(m, s, T((a + b) / 2, GRILLE - .12, 2.72))
    for a, b in ((0, .3), (2.7, 3.0), (5.4, 5.7), (8.1, 8.4)): s = M("p"); side(m, (0, GRILLE - .12), 0, a, b)
    side(m, (8.4, 0), 90, GRILLE - .12, BACK); side(m, (0, BACK), 0, 8.4, X1, [(9.6, 10.4, WIN[1], WIN[2])])
    u, v = 9.6, 10.4; B.reveal(m, u, v, WIN[1], WIN[2], WALL, "JailCream", BACK); m.box(u - .03, v + .03, BACK - .035, BACK + .01, WIN[1] - .05, WIN[1], "Stone", "b"); [m.tube([(u + .08 + .128 * j, BACK + .17, WIN[1]), (u + .08 + .128 * j, BACK + .17, WIN[2])], .019, "JailBar", 10) for j in range(6)]
    s = M("o"); B.wall(s, -X1 - .3, .3, -.1, 3.6, [(-b, -a, c, d) for a, b, c, d in wins + [(u, v, WIN[1], WIN[2])]], "BldBrickSoot"); put(m, s, T(0, BACK + WALL, 0, 180)); m.face([(-.3, -.3, 3.3), (X1 + .3, -.3, 3.3), (X1 + .3, Y1 + WALL, 3.3), (-.3, Y1 + WALL, 3.3)], "BldTar")      # from outside: without it the lamps of the street shine through the walls
    for a, b in CELLS: B.wall(m, a, b, 2.54, TOP, [], "JailCream", GRILLE - .12); m.face([(a, GRILLE - .12, 2.54), (a, GRILLE + .12, 2.54), (b, GRILLE + .12, 2.54), (b, GRILLE - .12, 2.54)], "JailCream"); s = M("i"); B.wall(s, -b, -a, 2.54, TOP, [], "JailCream"); put(m, s, T(0, GRILLE + .12, 0, 180))
    # the middle cell is his: the wall one can read
    a = CELLS[1][0]; s = M("w"); patch(s, a, 5); put(m, s, T(0, BACK)); r = random.Random(9)
    for k in range(150):                                       # what fell down from the joints
        x, y, q = a + LOOSE[0] + r.gauss(0, .085), BACK - .025 - abs(r.gauss(0, .045)), r.uniform(.003, .011); B.turn(m, [(q, 0), (q * .8, q * .5), (0, q * .7)], "JailDust" if k % 4 else "JailBrickPale", (x, y, 0), 6)
    s = M("t"); scratches(s, a + .86, 1.47, 23, 3); B.letters(s, "TOMMY WAS HERE", a + 1.95, -.001, 1.56, .035, "JailTick", w=.02, gap=.4, t=.003); put(m, s, T(0, BACK)); s = M("t"); scratches(s, CELLS[0][0] + 1.25, 1.44, 8, 6); scratches(s, CELLS[2][0] + .9, 1.5, 41, 8); put(m, s, T(0, BACK))
    for x in (1.5, 4.2, 6.9): caged(m, x, 1.25, TOP)
    for y, z in ((.10, 2.92), (.17, 2.97)): m.tube([(.02, y, z), (X1 - .02, y, z)], .022, "JailBar", 8)         # water and heat run along under the ceiling
    for x in (.9, 3.4, 6.2, 9.4): m.box(x, x + .03, .0, .2, 2.88, 3.01, "JailRub")
    corner(m); street(m); return m


def corner(m):
    """The sergeant: a high desk, the keys behind him, a board with faces, the clock, a door, the bench."""
    x0, x1, y0, y1 = DESK; h = 1.14; W = "BldWalnut"
    m.box(x0 - .10, x1 + .9, y0 - .12, y1 + .12, 0, .16, "JailOak", "d"); m.box(x0, x0 + .05, y0, y1, .16, h, W, "d"); m.box(x0 + .05, x1, y0, y0 + .05, .16, h, W, "dl"); m.box(x0 + .05, x1, y1 - .05, y1, .16, h, W, "dl")
    for k in range(4): a = y0 + .08 + k * .575; s = M("p"); B.frame(s, -a - .51, -a, .30, 1.0, .05, -.018, 0, W); m_ = T(x0, 0, 0, -90); put(m, s, m_)
    B.rbox(m, x0 - .07, x1 + .04, y0 - .06, y1 + .06, h, h + .045, .012, "JailOak"); m.box(x0 + .10, x1 + .01, y0 - .03, y1 + .03, h + .045, h + .0458, "BldOak", "dfblr"); m.box(x0 - .05, x0 + .10, y0, y1, h + .045, h + .15, W, "d"); m.box(x0 - .07, x0 + .12, y0 - .02, y1 + .02, h + .15, h + .172, "JailOak")
    top = h + .046; r = random.Random(12)
    for y in (y0 + .09, y1 - .09): m.tube([(x0 + .03, y, h + .17), (x0 + .03, y, h + .44)], .012, "Brass", 8); B.turn(m, [(.035, 0), (.03, .02), (.0, .02)], "Brass", (x0 + .03, y, h + .172), 14); B.ball(m, .085, (x0 + .03, y, h + .52), "BldGlobe", 16, 10)
    # the bail book lies open before him
    s = M("k"); s.box(-.24, .24, -.17, .17, 0, .012, "PaintMaroon", "d")
    for g in (-1, 1):
        L = [(g * .004, .016), (g * .03, .040), (g * .10, .043), (g * .18, .034), (g * .225, .024)]
        for (a, za), (b, zb) in zip(L, L[1:]): q = [(a, -.155, za), (b, -.155, zb), (b, .155, zb), (a, .155, za)]; s.face(q if g > 0 else q[::-1], "Paper", True)
        for k in range(11): z = .0445; v = .125 - .024 * k; s.box(min(g * .03, g * .11), max(g * .03, g * .11), v, v + .0035, .0425, .0442, "BldInk", "d"); s.box(min(g * .125, g * .175), max(g * .125, g * .175), v, v + .0035, .041, .0425, "BldInk" if k % 3 else "PaintRed", "d")
    put(m, s, T(x0 + .46, 2.55, top, -88)); s = M("n"); s.tube([(-.07, 0, 0), (.07, 0, .004)], .0045, "BldVitro", 7); s.tube([(.07, 0, .004), (.088, 0, .0)], .002, "Brass", 5); put(m, s, T(x0 + .52, 2.27, top + .005, 70))
    B.turn(m, [(.05, 0), (.05, .006), (.044, .03), (.02, .048), (0, .05)], "Brass", (x0 + .28, 2.02, top), 20); B.turn(m, [(.007, .05), (.007, .062), (0, .064)], "Brass", (x0 + .28, 2.02, top), 8)
    B.turn(m, [(.03, 0), (.032, .04), (.022, .05), (.018, .05), (.018, .03), (0, .03)], "GlassDark", (x0 + .30, 2.27, top), 14)
    for k in range(5): s = M("f"); s.box(-.11, .11, -.155, .155, 0, .007, ("BldHide", "Paper", "BldOak")[k % 3], "d"); put(m, s, T(x0 + .42, 1.72, top + .0075 * k, 90 + r.uniform(-9, 9)))
    put(m, B.cup(), T(x0 + .55, 3.05, top)); m.box(x0 + .20, x0 + .215, 2.66, 3.02, top, top + .07, "BldWalnut"); q = M("n"); B.letters(q, "SERGEANT", -2.70, -.0015, 0, .035, "BldGold", w=.024, gap=.4, t=.006); put(m, q, T(x0 - .05, 0, h + .08, -90))
    # his chair
    s = M("c"); B.rbox(s, -.22, .22, -.21, .21, .60, .65, .03, "BldHide"); B.turn(s, [(.03, .2), (.03, .60)], "JailBar", (0, 0, 0), 12)
    for k in range(5): a = 2 * PI * k / 5; s.tube([(0, 0, .24), (.26 * math.cos(a), .26 * math.sin(a), .19)], .016, "BldWalnut", 7)
    for y in (-.16, 0, .16): s.tube([(.20, y, .65), (.25, y, 1.02)], .012, "BldWalnut", 7)
    s.box(.225, .262, -.22, .22, 1.0, 1.11, "BldWalnut"); put(m, s, T(x1 + .42, 2.62, 0, 12))
    # the wall behind him, it looks to -x: keys, clock, bills, rules of the house
    s = M("w"); u = -2.70                                     # u = -y
    s.box(u - .36, u + .36, -.025, 0, 1.42, 2.02, "BldWalnut", "b"); B.frame(s, u - .36, u + .36, 1.42, 2.02, .03, -.04, -.02, "BldGold"); B.letters(s, "KEYS", u, -.027, 1.90, .06, "BldCreamInk", w=.036, gap=.5, t=.009)
    for k in range(3):
        x = u - .20 + .20 * k; s.tube([(x, -.025, 1.80), (x, -.055, 1.80), (x, -.06, 1.815)], .004, "Brass", 6); B.letters(s, str(k + 1), x, -.027, 1.825, .036, "BldCreamInk", w=.02, t=.006)
        s.tube([(x + .030 * math.cos(2 * PI * q / 16), -.05 - .004 * math.sin(2 * PI * q / 16), 1.772 + .030 * math.sin(2 * PI * q / 16)) for q in range(17)], .0032, "JailRub", 6)
        for d, l in ((-.012, .11), (.010, .095)):
            kx = x + d; s.tube([(kx, -.05 - d * .3, 1.742), (kx + d * .6, -.046, 1.742 - l)], .0045, "Brass" if d < 0 else "JailRub", 7); s.tube([(kx + .011 * math.cos(2 * PI * q / 10), -.05, 1.742 + .011 * math.sin(2 * PI * q / 10)) for q in range(11)], .0032, "Brass" if d < 0 else "JailRub", 5); s.box(kx + d * .6, kx + d * .6 + .018, -.048, -.044, 1.742 - l, 1.742 - l + .018, "Brass" if d < 0 else "JailRub")
    B.clock_face(s, .17, 0, 2.48, 11.2, "BldWalnut", u)
    s.box(-1.62, -.62, -.02, 0, 1.25, 2.15, "BldOak", "b"); B.frame(s, -1.62, -.62, 1.25, 2.15, .035, -.03, -.015, "BldWalnut"); r = random.Random(3)
    for k, (x, z, t, c) in enumerate(((-1.36, 1.86, "WANTED", "PaintRed"), (-.92, 1.88, "WANTED", "PaintRed"), (-1.37, 1.46, "REWARD", "BldVitro"), (-.91, 1.45, "LOST DOG", "BldVitro"))):
        q = M("b"); q.box(-.15, .15, -.003, 0, -.19, .19, "Paper" if k % 2 else "BldCreamInk", "b"); B.letters(q, t, 0, -.0045, .115, .045, c, w=.022, gap=.35, t=.008)
        if k < 3: q.box(-.085, .085, -.0045, -.003, -.09, .095, "BldCoatTrim", "b"); B.poly(q, [(.052 * math.cos(a * PI / 10), .028 + .062 * math.sin(a * PI / 10)) for a in range(20)], -.0055, "JailTick"); B.poly(q, [(-.08, -.088), (.08, -.088), (.05, -.045), (-.05, -.045)], -.0055, "JailTick"); q.box(-.075, .075, -.007, -.0055, .052, .062, "BldVitro", "b"); q.box(-.048, .048, -.007, -.0055, .062, .092, "BldVitro", "b"); q.box(-.05, .05, -.007, -.0055, .028, .040, "BldVitro", "b")
        else: B.poly(q, [(-.09, -.06), (.06, -.06), (.06, -.01), (.10, .03), (.075, .075), (.03, .06), (.02, .01), (-.075, .01), (-.10, .05), (-.09, -.01)], -.005, "BldHide")
        for g in range(3): q.box(-.11, .11 - .05 * (g == 2), -.0045, -.003, -.118 - .022 * g, -.110 - .022 * g, "BldVitro", "b")
        B.turn(q, [(.007, 0), (.006, .005), (0, .006)], "PaintRed", n=8, M=T(0, -.003, .175, 0, 90)); put(s, q, T(x, -.0205, z, 0, 0, r.uniform(-5, 5)))
    s.box(-4.95, -4.05, -.03, 0, 0, 2.1, "BldDoorWorn", "bd"); B.frame(s, -5.02, -3.98, 0, 2.17, .07, -.05, .0, "BldWalnut"); [B.frame(s, -4.86, -4.14, a, b, .03, -.04, -.03, "BldDoorWorn") for a, b in ((.16, .95), (1.08, 1.98))]; B.ball(s, .03, (-4.14, -.07, 1.0), "Brass", 12, 7); B.letters(s, "CAPTAIN", -4.5, -.032, 1.62, .07, "BldGold", w=.045, gap=.35, t=.011)
    put(m, s, T(SGT[1], 0, 0, -90))
    # the way in, a heavy door with a slit, in the wall that looks to +y
    s = M("d"); s.box(4.0, 4.9, .02, .06, 0, 2.1, "JailBar", "bd"); B.frame(s, 3.93, 4.97, 0, 2.17, .07, -.03, .06, "JailRub"); [s.box(4.0, 4.9, .01, .02, z, z + .07, "JailRub", "b") for z in (.25, 1.0, 1.85)]; s.box(4.30, 4.60, .005, .02, 1.50, 1.60, "JailHole", "b"); B.frame(s, 4.28, 4.62, 1.48, 1.62, .02, -.005, .02, "JailRub")
    [B.turn(s, [(.012, 0), (.008, .006), (0, .008)], "JailRub", n=7, M=T(4.05 + .114 * k, .01, z + .035, 0, 90)) for k in range(8) for z in (.25, 1.0, 1.85)]; put(m, s, T(8.9, 0, 0, 180))
    # the bench for those who wait, and the rules
    for z, a, b in ((.44, .06, .17), (.44, .18, .29), (.44, .30, .41)): m.box(5.9, 8.0, a, b, z, z + .035, "JailOak")
    for z in (.62, .78): m.box(5.9, 8.0, .025, .05, z, z + .11, "JailOak")
    for x in (6.05, 7.80): m.box(x, x + .05, .05, .41, .40, .44, "JailBar"); m.tube([(x + .025, .36, .40), (x + .025, .38, 0)], .016, "JailBar", 8); m.tube([(x + .025, .05, 0), (x + .025, .05, .88)], .016, "JailBar", 8)
    m.tube([(7.0 + .05 * math.cos(2 * PI * k / 16), .07, .36 + .05 * math.sin(2 * PI * k / 16)) for k in range(17)], .007, "JailRub", 7)        # a ring to lock somebody to
    s = M("r"); s.box(-7.5, -6.4, -.015, 0, 1.45, 2.15, "BldCreamInk", "b"); B.frame(s, -7.5, -6.4, 1.45, 2.15, .03, -.025, 0, "BldVitro")
    for k, (t, q) in enumerate((("NO SPITTING", .062), ("NO SINGING", .062), ("NO SAWING", .062), ("BAIL IS CASH ONLY", .05))): B.letters(s, t, -6.95, -.017, 2.00 - .155 * k, q, "PaintRed" if k == 2 else "BldVitro", w=q * .62, gap=.35, t=.009)
    put(m, s, T(0, 0, 0, 180))


def street(m):
    """What one sees through the high window: wet stones at eye height, a lamp, a house. The house itself is one of the town's."""
    y0, y1, z = BACK + WALL, 15.2, STREET
    m.face([(-9, y0, z + .02), (21, y0, z + .02), (21, y0 + 2.2, z), (-9, y0 + 2.2, z)], "Sidewalk"); m.box(-9, 21, y0 + 2.2, y0 + 2.36, z - .14, z + .004, "Stone", "fd"); m.face([(-9, y0 + 2.36, z - .12), (21, y0 + 2.36, z - .12), (21, y1, z - .10), (-9, y1, z - .10)], "Asphalt")
    r = random.Random(4)
    for x, y, q in ((3.2, y0 + .55, .34), (4.9, y0 + 1.1, .5), (1.3, y0 + .8, .4), (6.9, y0 + .7, .45), (4.0, y0 + 3.4, 1.1), (8.0, y0 + 3.0, .9)): pts = [(x + q * (1 + .22 * math.sin(3 * a + x)) * math.cos(a), y + .5 * q * math.sin(a), z + (.022 if y < y0 + 2 else -.112)) for a in [2 * PI * k / 26 for k in range(26)]]; m.face(pts, "JailWet")
    for x, y in ((7.9, 14.1), (14.0, 14.1)):                   # across the street; the first throws the bars of the window on the wall over the bunk
        B.turn(m, [(.15, 0), (.15, .10), (.10, .22), (.075, .5), (.05, .62), (.042, 3.3), (.07, 3.36), (.05, 3.42), (.05, 3.5)], "BldCast", (x, y, z - .1), 16, top=False); B.ball(m, .19, (x, y, z + 3.58), "BldGlobe", 18, 10); B.turn(m, [(.10, 0), (.06, .05), (.012, .09), (0, .14)], "BldCast", (x, y, z + 3.75), 12)
    for x in (4.72, 9.3):                                     # the two low lamps beside the steps of the station: one sees them from below
        B.turn(m, [(.13, 0), (.13, .08), (.07, .16), (.045, .3), (.04, 1.45), (.075, 1.52), (.05, 1.58)], "BldCast", (x, y0 + 1.75, z), 16, top=False); B.ball(m, .15, (x, y0 + 1.75, z + 1.72), "BldGlobe", 18, 10)


def models(): return [house(), door(), brick()]
