"""The Port Sorrow street kit. Every function returns one named object at the origin."""
import math
import random
from nr_mesh import Mesh, ring

# Single-stroke neon lettering on a 0..1 grid, drawn as bent glass tubes.
GLYPH = {
    "A": [[(0, 0), (.5, 1), (1, 0)], [(.2, .36), (.8, .36)]], "C": [[(1, .85), (.75, 1), (.3, 1), (0, .75), (0, .25), (.3, 0), (.75, 0), (1, .15)]],
    "E": [[(1, 1), (0, 1), (0, 0), (1, 0)], [(0, .52), (.8, .52)]], "H": [[(0, 0), (0, 1)], [(1, 0), (1, 1)], [(0, .5), (1, .5)]],
    "L": [[(0, 1), (0, 0), (.9, 0)]], "N": [[(0, 0), (0, 1), (1, 0), (1, 1)]], "O": [[(.3, 0), (0, .3), (0, .7), (.3, 1), (.7, 1), (1, .7), (1, .3), (.7, 0), (.3, 0)]],
    "P": [[(0, 0), (0, 1), (.7, 1), (1, .85), (1, .6), (.7, .45), (0, .45)]], "R": [[(0, 0), (0, 1), (.7, 1), (1, .85), (1, .6), (.7, .45), (0, .45)], [(.5, .45), (1, 0)]],
    "S": [[(1, .85), (.7, 1), (.3, 1), (0, .8), (.1, .6), (.9, .4), (1, .2), (.7, 0), (.3, 0), (0, .15)]], "T": [[(0, 1), (1, 1)], [(.5, 1), (.5, 0)]],
    "U": [[(0, 1), (0, .3), (.3, 0), (.7, 0), (1, .3), (1, 1)]], "V": [[(0, 1), (.5, 0), (1, 1)]], "W": [[(0, 1), (.25, 0), (.5, .8), (.75, 0), (1, 1)]],
}


def neon(m, text, x, y, z, h, mat, w=None, gap=.35, r=.018, vertical=False):
    w = w or h * .6
    for i, ch in enumerate(text):
        ox, oz = (x, z - i * h * 1.3) if vertical else (x + i * w * (1 + gap), z)
        for line in GLYPH.get(ch, []):
            m.tube([(ox + a * w, y, oz + b * h) for a, b in line], r, mat, 6)


def text_width(text, h, w=None, gap=.35):
    w = w or h * .6
    return len(text) * w * (1 + gap) - w * gap


def building(name, width, floors, brick="Brick", bays=5, seed=1, shop=None, depth=12.0, escape=False):
    m, rnd = Mesh(name), random.Random(seed)
    gh, fh, x0 = 4.4, 3.4, -width / 2
    top = gh + floors * fh
    m.box(x0, -x0, .45, depth, 0, top, brick, "fd")
    # Upper wall: solid pieces around each opening, so the windows are really recessed.
    bw, ww, wh = width / bays, min(1.25, width / bays * .5), 2.0
    for f in range(floors):
        z = gh + f * fh
        s, t = z + .75, z + .75 + wh
        m.face([(x0, 0, z), (-x0, 0, z), (-x0, 0, s), (x0, 0, s)], brick)
        m.face([(x0, 0, t), (-x0, 0, t), (-x0, 0, z + fh), (x0, 0, z + fh)], brick)
        edge = x0
        for b in range(bays):
            cx = x0 + bw * (b + .5)
            l, r = cx - ww / 2, cx + ww / 2
            m.face([(edge, 0, s), (l, 0, s), (l, 0, t), (edge, 0, t)], brick)
            edge = r
            d = .28
            m.face([(l, 0, s), (l, d, s), (l, d, t), (l, 0, t)], brick)
            m.face([(r, d, s), (r, 0, s), (r, 0, t), (r, d, t)], brick)
            m.face([(l, 0, t), (l, d, t), (r, d, t), (r, 0, t)], brick)
            glass = rnd.choices(["GlassDark", "GlassLit", "GlassDim", "GlassCool"], [66, 13, 15, 6])[0]
            m.face([(l, d, s), (r, d, s), (r, d, t), (l, d, t)], glass)
            for a, c, e, g in ((l, l + .06, s, t), (r - .06, r, s, t), (l, r, s, s + .07), (l, r, t - .07, t), (l, r, s + wh * .5 - .03, s + wh * .5 + .04), (cx - .018, cx + .018, s, t)):
                m.box(a, c, d - .06, d, e, g, "Wood", "b")
            if glass != "GlassDark" and rnd.random() < .7:  # blind pulled part way
                m.box(l + .05, r - .05, d - .025, d - .01, t - wh * rnd.uniform(.15, .6), t - .06, "Paper")
            m.box(l - .12, r + .12, -.12, d, s - .12, s, "Stone")
            m.box(l - .1, r + .1, -.05, .02, t, t + .24, "Stone")
            m.box(cx - .11, cx + .11, -.09, .02, t - .02, t + .32, "Stone")
        m.face([(edge, 0, s), (-x0, 0, s), (-x0, 0, t), (edge, 0, t)], brick)
    for s in (x0, -x0):  # returns that close the gap between facade and body
        q = [(s, .45, gh), (s, 0, gh), (s, 0, top), (s, .45, top)]
        m.face(q if s < 0 else q[::-1], brick)
    # Cornice with brackets, parapet and roof furniture
    for dz, out in ((0, .12), (.16, .28), (.34, .46), (.5, .54)):
        m.box(x0 - .02, -x0 + .02, -out, .5, top + dz - .1, top + dz + .08, "Stone")
    k = int(width / .7)
    for i in range(k + 1):
        cx = x0 + .15 + (width - .3) * i / k
        m.box(cx - .07, cx + .07, -.36, 0, top - .36, top + .08, "Stone")
    for a in ((x0, -x0, .1, .4), (x0, -x0, depth - .3, depth), (x0, x0 + .3, .4, depth - .3), (-x0 - .3, -x0, .4, depth - .3)):
        m.box(*a, top, top + 1.1, brick)
        m.box(a[0] - .05, a[1] + .05, a[2] - .05, a[3] + .05, top + 1.1, top + 1.2, "Stone")
    m.box(-1.2, 1.2, depth * .6, depth * .6 + 2.2, top, top + 2.5, brick)
    m.box(x0, -x0, -.14, .45, gh - .3, gh, "Stone")
    m.tube([(x0 + .18, -.1, gh), (x0 + .18, -.1, top - .2)], .06, "Iron")
    ground(m, x0, gh - .3, shop or {}, bays)
    if escape:
        fire_escape(m, x0 + bw * (bays // 2 + .5), gh, fh, floors, bw)
    return m.finish()


def ground(m, x0, h, shop, bays):
    """Street level: a shopfront when `shop` is given, else a stone base with a stoop."""
    W = -x0
    if not shop:
        m.face([(x0, 0, 0), (-1, 0, 0), (-1, 0, h), (x0, 0, h)], "Stone")
        m.face([(1, 0, 0), (W, 0, 0), (W, 0, h), (1, 0, h)], "Stone")
        m.face([(-1, 0, 3), (1, 0, 3), (1, 0, h), (-1, 0, h)], "Stone")
        m.box(-1, 1, .4, .5, .54, 3, "Wood"); m.box(-.62, .62, .36, .4, 1.6, 2.7, "GlassDim")
        for s in (-1, 1):
            m.box(s * 1.12 - .12, s * 1.12 + .12, -.12, .45, 0, 3.15, "Stone")
        m.box(-1.4, 1.4, -.35, .45, 3.0, 3.25, "Stone")
        for i in range(3):
            m.box(-1.3, 1.3, -.9 + i * .3, .45, i * .18, (i + 1) * .18, "Stone")
        for s in (-1, 1):
            for c in (.32, .72):
                cx = s * W * c
                if abs(cx) < 1.9: continue
                m.box(cx - .6, cx + .6, -.03, .04, 1.1, 2.9, "GlassDark")
                for b in range(7):
                    m.bar((cx - .54 + b * .18, -.09, 1.05), (cx - .54 + b * .18, -.09, 2.95), .022, "Iron")
        for s in (x0, W):
            q = [(s, .45, 0), (s, 0, 0), (s, 0, h), (s, .45, h)]
            m.face(q if s < 0 else q[::-1], "Stone")
        return
    trim, glow = shop.get("trim", "PaintGreen"), shop.get("glass", "GlassDim")
    door = shop.get("door", 0.0)
    for s in (x0 + .3, W - .3, door - .85, door + .85):
        m.box(s - .16, s + .16, -.12, .45, 0, h - .75, trim)
        m.box(s - .2, s + .2, -.17, .45, 0, .35, "Stone")
    for a, b in ((x0 + .46, door - 1.01), (door + 1.01, W - .46)):
        if b - a < .4: continue
        m.box(a, b, -.03, .4, 0, .75, trim)
        m.box(a, b, .1, .14, .75, h - .75, glow)
        n = max(1, round((b - a) / 1.3))
        for i in range(n + 1):
            x = a + (b - a) * i / n
            m.box(x - .025, x + .025, .05, .11, .75, h - .75, "Brass")
        m.box(a, b, .05, .11, h - 1.45, h - 1.4, "Brass")
    m.box(door - .69, door + .69, .7, .78, .05, h - .95, "Wood"); m.box(door - .48, door + .48, .66, .7, .9, h - 1.2, glow)
    m.box(door + .52, door + .56, .56, .66, .95, 1.35, "Brass")
    m.box(door - .69, door + .69, 0, .7, 0, .05, "Stone")
    m.box(x0, W, -.2, .45, h - .75, h, "Enamel")
    m.box(x0, W, -.24, -.18, h - .77, h - .72, "Brass"); m.box(x0, W, -.24, -.18, h - .05, h, "Brass")
    t = shop["name"]; lh = .42
    neon(m, t, shop.get("x", 0) - text_width(t, lh) / 2, -.27, h - .59, lh, shop.get("neon", "NeonAmber"))
    if shop.get("awning"):
        a, b, n = x0 + .4, W - .4, 14
        for i in range(n):
            l, r = a + (b - a) * i / n, a + (b - a) * (i + 1) / n
            mt = shop["awning"] if i % 2 else "Paper"
            m.face([(l, -1.35, h - 1.3), (r, -1.35, h - 1.3), (r, -.2, h - .8), (l, -.2, h - .8)], mt)
            m.face([(l, -.2, h - .82), (r, -.2, h - .82), (r, -1.35, h - 1.32), (l, -1.35, h - 1.32)], mt)
            m.face([(l, -1.35, h - 1.52), (r, -1.35, h - 1.52), (r, -1.35, h - 1.3), (l, -1.35, h - 1.3)], mt)
    if shop.get("pawn"):  # three hanging brass balls
        m.tube([(door, -.2, h + .5), (door, -1.1, h + .5)], .03, "Iron")
        for dx, dz in ((-.2, .12), (.2, .12), (0, -.2)):
            r = .16
            m.lathe([(max(.004, r * math.sin(math.pi * k / 10)), -r * math.cos(math.pi * k / 10)) for k in range(11)], "Brass", (door + dx, -1.05, h + dz), 18)
    if shop.get("canopy"):
        c = shop["canopy"]
        for s in (-1, 1):
            m.lathe([(.07, 0), (.07, .1), (.035, .14), (.035, 2.8)], "Brass", (door + s * 1.35, -2.9, 0), 12)
        arc = [(door + 1.45 * math.cos(math.pi * k / 12), 2.75 + .6 * math.sin(math.pi * k / 12)) for k in range(13)]
        for (ax, az), (bx, bz) in zip(arc, arc[1:]):
            m.face([(ax, -3, az), (ax, -.2, az), (bx, -.2, bz), (bx, -3, bz)], c, True)
            m.face([(bx, -3, bz - .02), (bx, -.2, bz - .02), (ax, -.2, az - .02), (ax, -3, az - .02)], c, True)
        m.face([(x, -3, z) for x, z in arc][::-1], c)
        m.box(door - 1.45, door + 1.45, -3.02, -.2, 2.6, 2.76, c)
        m.tube([(x, -3.04, z + .02) for x, z in arc], .014, shop.get("neon", "NeonAmber"), 6)


def fire_escape(m, cx, gh, fh, floors, bw):
    hw = min(2.6, bw * 1.05)
    for f in range(floors):
        z = gh + f * fh + .6
        for i in range(9):
            y = -.12 - i * .135
            m.bar((cx - hw, y, z), (cx + hw, y, z), .03, "Iron")
        for x in (cx - hw, cx, cx + hw):
            m.bar((x, 0, z - .03), (x, -1.25, z - .03), .05, "Iron"); m.bar((x, 0, z - .75), (x, -1.15, z - .05), .035, "Iron")
        for h in (.5, 1.0):
            m.tube([(cx - hw, 0, z + h), (cx - hw, -1.25, z + h), (cx + hw, -1.25, z + h), (cx + hw, 0, z + h)], .02, "Iron", 6)
        for i in range(19):
            x = cx - hw + 2 * hw * i / 18
            m.bar((x, -1.25, z), (x, -1.25, z + 1), .018, "Iron")
        if f < floors - 1:
            s = 1 if f % 2 else -1
            a, b = cx - s * hw * .75, cx + s * hw * .55
            for y in (-.45, -.98):
                m.bar((a, y, z), (b, y, z + fh), .05, "Iron")
            for i in range(1, 12):
                t = i / 12
                m.box(a + (b - a) * t - .1, a + (b - a) * t + .1, -.98, -.45, z + fh * t - .015, z + fh * t + .01, "Iron")
    for x in (cx + hw - .55, cx + hw - .1):
        m.bar((x, -1.18, gh - 1.7), (x, -1.18, gh + 1.4), .035, "Iron")
    for i in range(10):
        m.bar((cx + hw - .55, -1.18, gh - 1.6 + i * .3), (cx + hw - .1, -1.18, gh - 1.6 + i * .3), .022, "Iron")


def blade_sign():
    m = Mesh("SM_Sign_Hotel")
    m.box(-.12, .12, -1.35, -.25, 0, 5.2, "Enamel")
    for z in (.6, 4.6):
        m.bar((0, 0, z), (0, -.3, z), .07, "Iron")
    for s in (-1, 1):
        for i, ch in enumerate("HOTEL"):
            for line in GLYPH[ch]:
                m.tube([(s * .15, -.8 + s * (a - .5) * .55, 4.1 - i * .92 + b * .68) for a, b in line], .02, "NeonRed", 6)
        m.tube([(s * .14, -1.28, .1), (s * .14, -1.28, 5.1), (s * .14, -.32, 5.1), (s * .14, -.32, .1), (s * .14, -1.28, .1)], .014, "NeonAmber", 6)
    return m.finish()


def lamp():
    m = Mesh("SM_StreetLamp")
    m.lathe([(.26, 0), (.26, .12), (.2, .2), (.17, .5), (.2, .58), (.11, .75), (.085, 1.1), (.07, 3.6), (.1, 3.68), (.06, 3.78), (.05, 4.0)], "Iron", n=16)
    for s in (-1, 1):
        m.tube([(0, 0, 3.7), (s * .25, 0, 3.78), (s * .5, 0, 4.0), (s * .62, 0, 4.12)], .028, "Iron", 8)
        m.lathe([(.03, 0), (.12, .03), (.13, .09), (.09, .1)], "Iron", (s * .62, 0, 4.1), 16)
        r = .2
        m.lathe([(max(.01, r * math.sin(math.pi * k / 12)), r - r * math.cos(math.pi * k / 12)) for k in range(1, 13)], "LampGlow", (s * .62, 0, 4.18), 20)
        m.lathe([(.07, 0), (.04, .06), (.012, .16)], "Iron", (s * .62, 0, 4.57), 12)
    m.lathe([(.05, 0), (.08, .1), (.02, .3)], "Iron", (0, 0, 4.0), 12)
    return m.finish()


def sedan(name="SM_Sedan", paint="PaintBlack"):
    """A late-1930s style saloon of no particular make: long hood, split screen, teardrop fenders."""
    m = Mesh(name)
    #        x     half-w  z0   z1   roundness
    body = [(-2.52, .34, .52, .72, 2.4), (-2.42, .62, .44, .92, 2.6), (-2.1, .74, .40, 1.10, 2.8), (-1.5, .80, .36, 1.17, 3.2), (-.6, .82, .34, 1.17, 3.6),
            (.5, .81, .34, 1.17, 3.6), (.95, .72, .36, 1.18, 3.0), (1.5, .57, .40, 1.14, 2.6), (2.0, .44, .44, 1.08, 2.4), (2.24, .32, .48, 1.0, 2.3), (2.32, .16, .54, .9, 2.2)]
    m.loft([ring(x, w, a, b, p, 32) for x, w, a, b, p in body], paint)
    cabin = [(-1.98, .34, .95, 1.10, 2.4), (-1.78, .55, .95, 1.33, 2.6), (-1.35, .665, .95, 1.60, 2.9), (-.8, .705, .95, 1.71, 3.2), (-.1, .70, .95, 1.70, 3.2), (.35, .665, .95, 1.60, 3.0), (.72, .62, .95, 1.30, 2.8), (.88, .57, .95, 1.12, 2.6)]
    m.loft([ring(x, w, a, b, p, 32) for x, w, a, b, p in cabin], paint)
    # side glass sits just proud of the cabin skin
    def skin(x, z):
        for (xa, wa, _, ta, pa), (xb, wb, _, tb, pb) in zip(cabin, cabin[1:]):
            if xa <= x <= xb:
                t = (x - xa) / (xb - xa)
                w, top, p = wa + (wb - wa) * t, ta + (tb - ta) * t, pa + (pb - pa) * t
                u = min(1, abs((z - (.95 + top) / 2) / ((top - .95) / 2)))
                return w * (1 - u ** p) ** (1 / p)
        return .5
    for s in (-1, 1):
        for xs, tops in (((-1.42, -1.2, -.95, -.72), (1.30, 1.45, 1.52, 1.53)), ((-.64, -.4, -.1, .14), (1.53, 1.54, 1.53, 1.51)), ((.2, .32, .44, .54), (1.49, 1.45, 1.38, 1.30))):
            for i in range(3):
                for j in range(4):
                    P = []
                    for a, b in ((i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1)):
                        z = 1.2 + (tops[a] - 1.2) * b / 4
                        P.append((xs[a], s * (skin(xs[a], z) + .008), z))
                    m.face(P if s < 0 else P[::-1], "GlassDark", True)
        for x in (-.68, .17):
            m.tube([(x, s * (skin(x, z) + .006), z) for z in (1.18, 1.3, 1.42, 1.52)], .012, "Chrome", 6)
        m.tube([(x, s * w, 1.16 if x < .9 else 1.12 - (x - .9) * .05) for x, w in ((-1.9, .62), (-1.2, .735), (-.3, .755), (.5, .745), (.95, .655), (1.5, .50), (2.05, .36))], .014, "Chrome", 6)
        m.box(-1.35, 1.0, min(s * .78, s * .98), max(s * .78, s * .98), .30, .35, "Rubber")
        for x in (-.55, .28):
            m.tube([(x - .09, s * .82, 1.0), (x - .06, s * .86, 1.0), (x + .06, s * .86, 1.0), (x + .09, s * .82, 1.0)], .011, "Chrome", 6)
        # teardrop fenders
        for f in (((2.42, .06, .50, .62), (2.32, .17, .42, .84), (2.05, .23, .40, .96), (1.72, .24, .56, .98), (1.38, .23, .60, .92), (1.05, .18, .40, .74), (.75, .10, .34, .52), (.55, .03, .33, .38)),
                  ((-.78, .03, .34, .44), (-.95, .14, .36, .70), (-1.25, .20, .58, .90), (-1.6, .22, .60, .96), (-1.95, .21, .54, .90), (-2.25, .15, .42, .74), (-2.42, .05, .44, .56))):
            m.loft([ring(x, w, a, b, 2.5, 20, s * .74) for x, w, a, b in (f if f[0][0] < f[-1][0] else f[::-1])], paint)
        for x in (1.62, -1.62):
            wheel(m, x, s * .80, s)
        # headlamps on the fenders
        hx, hy, hz = 2.12, s * .60, .95
        prof = [(-.26, .015), (-.18, .07), (-.05, .115), (.06, .125), (.09, .125)]
        R = lambda x, r: [(hx + x, hy + r * math.cos(2 * math.pi * k / 18), hz + r * math.sin(2 * math.pi * k / 18)) for k in range(18)]
        m.loft([R(*p) for p in prof], paint); m.loft([R(.085, .13), R(.11, .125), R(.11, .105)], "Chrome", False)
        m.loft([R(.09, .11), R(.12, .08), R(.13, .02)], "HeadGlow")
        T = lambda x, r: [(-2.36 + x, s * .56 + r * math.cos(2 * math.pi * k / 12), .82 + r * math.sin(2 * math.pi * k / 12)) for k in range(12)]
        m.loft([T(-.09, .03), T(-.07, .05), T(.12, .05)], "TailGlow")
        # split windscreen, wrapped to the cabin front
        def screen(u, v):
            z = 1.17 + v * .34
            x = .845 - v * .40
            return (x + .035 - .10 * u * u, s * (.02 + u * (.50 - .04 * v)), z + .01)
        for i in range(4):
            q = [screen(i / 4, 0), screen((i + 1) / 4, 0), screen((i + 1) / 4, 1), screen(i / 4, 1)]
            m.face(q if s > 0 else q[::-1], "GlassDark", True)
    # grille: stacked chrome bars around the nose
    for i in range(9):
        z = .52 + i * .055
        w = .15 + .10 * math.sin(math.pi * (i + 1) / 10)
        m.tube([(2.14, -w - .1, z), (2.29, -w * .7, z), (2.36, 0, z), (2.29, w * .7, z), (2.14, w + .1, z)], .012, "Chrome", 6)
    m.tube([(2.36, 0, .5), (2.37, 0, .95), (2.25, 0, 1.07), (1.6, 0, 1.16), (.95, 0, 1.2)], .014, "Chrome", 6)
    for s in (1, -1):
        x = 2.56 if s > 0 else -2.66
        m.tube([(x - s * .22, -.88, .46), (x - s * .05, -.72, .46), (x, -.3, .46), (x, .3, .46), (x - s * .05, .72, .46), (x - s * .22, .88, .46)], .05, "Chrome", 10)
        for y in (-.32, .32):
            m.bar((x - s * .4, y, .46), (x, y, .46), .05, "Iron"); m.lathe([(.03, 0), (.04, .1), (.03, .24)], "Chrome", (x + s * .04, y, .36), 10)
    m.box(-2.0, 2.0, -.6, .6, .26, .42, "Rubber")
    return m.finish()


def wheel(m, x, y, s):
    def rr(prof, mat):
        rings = [[(x + r * math.cos(2 * math.pi * k / 28), y + s * o, .345 + r * math.sin(2 * math.pi * k / 28)) for k in range(28)] for r, o in prof]
        m.loft(rings if s < 0 else [q[::-1] for q in rings], mat)
    rr([(.24, -.09), (.32, -.085), (.345, -.05), (.345, .05), (.32, .085), (.235, .09)], "Rubber")
    rr([(.30, .083), (.29, .092), (.225, .094)], "Paper"); rr([(.225, .07), (.2, .092), (.12, .085)], "Enamel"); rr([(.13, .08), (.11, .105), (.05, .12), (.01, .122)], "Chrome")


def elevated(L=12.0):
    """One bay of the elevated railway; tiles along X every 12 m."""
    m = Mesh("SM_Elevated_Bay")
    H, hw = 6.2, 4.6
    for y in (-hw, hw):
        for dx in (-.16, .16):
            m.box(dx - .03, dx + .03, y - .2, y + .2, 0, H, "Metal")
        m.box(-.13, .13, y - .02, y + .02, 0, H, "Metal")
        m.box(-.35, .35, y - .35, y + .35, 0, .12, "Metal"); m.box(-.5, .5, y - .5, y + .5, -.05, .07, "Stone")
        for z in (.4, .9, 5.2, 5.7):
            for dy in (-.13, .13):
                for sx in (-1, 1):
                    m.box(sx * .205 - .015, sx * .205 + .015, y + dy - .025, y + dy + .025, z - .025, z + .025, "Metal")
        # arched braces along the line
        for s in (-1, 1):
            m.tube([(s * .15, y, H - 1.7), (s * .5, y, H - .8), (s * 1.2, y, H - .25), (s * 1.9, y, H)], .06, "Metal", 6)
        s = -1 if y > 0 else 1
        m.tube([(0, y, H - 1.7), (0, y + s * .4, H - .8), (0, y + s * 1.1, H - .2), (0, y + s * 1.8, H)], .06, "Metal", 6)
        for z0, z1 in ((H, H + .08), (H + .95, H + 1.03)):
            m.box(-L / 2, L / 2, y - .2, y + .2, z0, z1, "Metal")
        n = 12
        for i in range(n):
            a, b = -L / 2 + L * i / n, -L / 2 + L * (i + 1) / n
            m.bar((a, y, H + .06), ((a + b) / 2, y, H + .97), .07, "Metal"); m.bar(((a + b) / 2, y, H + .97), (b, y, H + .06), .07, "Metal")
        m.tube([(-L / 2, y * 1.1, H + 2.1), (L / 2, y * 1.1, H + 2.1)], .025, "Iron", 6)
        for i in range(7):
            x = -L / 2 + L * i / 7 + .5
            m.bar((x, y * 1.1, H + 1), (x, y * 1.1, H + 2.1), .04, "Iron")
        m.box(-L / 2, L / 2, min(y * .84, y * 1.12), max(y * .84, y * 1.12), H + 1.12, H + 1.18, "Wood")
    for i in range(5):
        x = -L / 2 + L * (i + .5) / 5
        m.box(x - .08, x + .08, -hw, hw, H + .3, H + .9, "Metal")
    for i in range(20):  # sleepers with gaps, so light falls through in bars
        x = -L / 2 + L * (i + .5) / 20
        m.box(x - .13, x + .13, -3.7, 3.7, H + 1.0, H + 1.18, "Wood")
    for y in (-2.6, -1.16, 1.16, 2.6):
        m.box(-L / 2, L / 2, y - .035, y + .035, H + 1.18, H + 1.32, "Metal"); m.box(-L / 2, L / 2, y - .03, y + .03, H + 1.32, H + 1.335, "Chrome")
    return m.finish()


def phone_booth():
    m = Mesh("SM_PhoneBooth")
    w = .48
    m.box(-w, w, -w, w, 0, .12, "Wood"); m.box(-w - .04, w + .04, -w - .04, w + .04, 2.15, 2.5, "Wood"); m.box(-w, w, -w, w, 2.5, 2.58, "Metal")
    for x in (-w, w - .07):
        for y in (-w, w - .07):
            m.box(x, x + .07, y, y + .07, .12, 2.15, "Wood")
    for a in ((-w, w, w - .05, w), (-w, -w + .05, -w, w), (w - .05, w, -w, w)):
        m.box(*a, .12, .85, "Wood"); m.box(*a, 1.45, 1.52, "Wood")
    m.box(-w + .02, w - .02, w - .03, w - .02, .85, 2.15, "GlassDark")
    m.box(-.36, .36, -w - .055, -w - .04, 2.22, 2.44, "GlassLit")
    m.box(-.3, .3, -.3, .3, 2.12, 2.15, "LampGlow")
    m.box(-.17, .17, w - .24, w - .05, 1.2, 1.75, "Enamel")
    m.tube([(-.24, w - .2, 1.3), (-.24, w - .24, 1.35), (-.24, w - .24, 1.58), (-.24, w - .2, 1.63)], .025, "Rubber")
    m.lathe([(.075, 0), (.07, .02), (.03, .03)], "Brass", (0, w - .25, 1.45), 16)
    return m.finish()


def props():
    out = [phone_booth(), blade_sign(), lamp()]
    m = Mesh("SM_Hydrant")
    m.lathe([(.17, 0), (.17, .05), (.12, .08), (.11, .5), (.14, .52), (.14, .56), (.115, .6), (.09, .7), (.03, .76), (.03, .8)], "PaintRed", n=18)
    for s in (-1, 1):
        m.tube([(0, 0, .42), (s * .17, 0, .42)], .05, "PaintRed", 10); m.tube([(s * .16, 0, .42), (s * .2, 0, .42)], .062, "Metal", 8)
    m.tube([(0, 0, .38), (0, -.19, .38)], .065, "PaintRed", 10)
    out.append(m.finish())
    m = Mesh("SM_TrashCan")
    m.lathe([(.235 + .008 * (k % 2) + .035 * k / 24, .76 * k / 24) for k in range(25)], "Metal", n=26)
    m.lathe([(.30, .74), (.30, .78), (.2, .85), (.05, .875)], "Metal", n=26)
    m.tube([(-.07, 0, .86), (-.06, 0, .92), (.06, 0, .92), (.07, 0, .86)], .012, "Iron", 6)
    out.append(m.finish())
    m = Mesh("SM_Mailbox")
    for x in (-.2, .2):
        for y in (-.17, .17):
            m.box(x - .03, x + .03, y - .03, y + .03, 0, .32, "PaintGreen")
    arc = [(-.23, .3), (.23, .3), (.23, 1.0)] + [(.23 * math.cos(math.pi * k / 10), 1.0 + .23 * math.sin(math.pi * k / 10)) for k in range(1, 10)] + [(-.23, 1.0)]
    m.loft([[(x, y, z) for y, z in arc] for x in (-.26, .26)], "PaintGreen", True, False)
    m.box(-.2, .2, -.26, -.2, .98, 1.1, "PaintGreen")
    out.append(m.finish(.008))
    m = Mesh("SM_Crate")
    m.box(-.36, .36, -.36, .36, .03, .69, "Wood")
    for s in (-1, 1):
        for a, b in ((-.4, .4),):
            for z in (0, .62):
                m.box(a, b, s * .38 - .03, s * .38 + .03, z, z + .1, "Wood"); m.box(s * .38 - .03, s * .38 + .03, a, b, z, z + .1, "Wood")
        for c in (-.35, .35):
            m.box(c - .05, c + .05, s * .385 - .025, s * .385 + .025, .1, .62, "Wood")
    out.append(m.finish(.006))
    m = Mesh("SM_WaterTower")
    for a in range(4):
        x, y = 1.25 * (1 if a in (0, 3) else -1), 1.25 * (1 if a < 2 else -1)
        m.bar((x * 1.15, y * 1.15, 0), (x, y, 3), .14, "Metal")
        nx, ny = 1.25 * (1 if (a + 1) % 4 in (0, 3) else -1), 1.25 * (1 if (a + 1) % 4 < 2 else -1)
        m.bar((x * 1.15, y * 1.15, .1), (nx, ny, 2.9), .05, "Metal"); m.bar((nx * 1.15, ny * 1.15, .1), (x, y, 2.9), .05, "Metal")
    m.box(-1.7, 1.7, -1.7, 1.7, 3, 3.2, "Wood")
    m.lathe([(1.6, 3.2), (1.6, 6.2)], "Wood", n=28)
    for z in (3.5, 4.0, 4.6, 5.3, 6.0):
        m.lathe([(1.62, z), (1.64, z + .02), (1.62, z + .05)], "Iron", n=28, caps=False)
    m.lathe([(1.8, 6.15), (1.8, 6.22), (.08, 7.4), (.03, 7.7)], "Metal", n=28)
    out.append(m.finish())
    return out


def citizen(name="SM_Citizen_Trench", coat="Cloth"):
    """Hat-and-coat silhouette for crowds and distance. Guards get a rigged body later."""
    m = Mesh(name)
    def R(z, rx, ry, dy=0, dx=0, n=24, wob=0):
        return [(dx + rx * math.cos(a) * (1 + wob * math.sin(a * 6)), dy + ry * math.sin(a) * (1 + wob * math.sin(a * 6)), z) for a in (2 * math.pi * k / n for k in range(n))]
    m.loft([R(.40, .27, .21, 0, wob=.05), R(.6, .25, .19, wob=.035), R(.9, .205, .155, wob=.01), R(1.02, .175, .13), R(1.1, .18, .135), R(1.3, .225, .15), R(1.42, .22, .14), R(1.5, .14, .11), R(1.53, .08, .08)], coat)
    m.loft([R(1.02, .182, .138), R(1.07, .182, .14)], "ClothDark", False)
    m.box(-.03, .03, -.155, -.135, 1.015, 1.075, "Brass")
    for s in (-1, 1):
        m.tube([(s * .10, .03, .5), (s * .105, .02, .08)], .062, "ClothDark", 12)
        m.loft([[(s * .11 + dx * w, y, z * h) for dx, z in ((-1, 0), (1, 0), (1, .6), (.5, 1), (-.5, 1), (-1, .6))] for y, w, h in ((.09, .04, .1), (0, .05, .11), (-.12, .05, .07), (-.19, .025, .045))][::-1], "Rubber")
        m.tube([(s * .2, .0, 1.41), (s * .27, .02, 1.2), (s * .275, -.02, 1.02), (s * .22, -.10, .88)], .06, coat, 12)
        m.tube([(s * .13, -.05, 1.56), (s * .10, -.12, 1.42), (s * .04, -.155, 1.28)], .028, coat, 6)
        m.tube([(s * .10, .06, 1.6), (s * .115, -.04, 1.56)], .035, coat, 8)
    m.loft([R(1.5, .055, .06), R(1.57, .06, .065, -.01), R(1.61, .068, .08, -.025), R(1.68, .078, .095, -.015), R(1.76, .078, .095, -.01), R(1.82, .05, .06)], "Skin")
    m.loft([[(x, y * 1.12 - .02, z + .035 * (x / .17) ** 2 - .02 * max(0, -y / .17)) for x, y, z in R(1.755, .172, .172)], [(x, y * 1.12 - .02, z + .035 * (x / .17) ** 2 - .02 * max(0, -y / .17)) for x, y, z in R(1.767, .165, .165)], R(1.77, .098, .115, -.012), R(1.82, .094, .11, -.012), R(1.87, .085, .10, -.01), R(1.885, .05, .075, -.005)], "ClothDark")
    m.loft([R(1.772, .1, .117, -.012), R(1.80, .098, .115, -.012)], "Enamel", False)
    return m.finish()


def ground_tile(L=12.0, half=6.0):
    """Road centred on X with kerbs and pavements; tiles every 12 m."""
    m = Mesh("SM_Street_12m")
    prof = [(-half, 0), (-half * .5, .06), (0, .08), (half * .5, .06), (half, 0)]
    for (a, za), (b, zb) in zip(prof, prof[1:]):
        for i in range(4):
            x0, x1 = -L / 2 + L * i / 4, -L / 2 + L * (i + 1) / 4
            m.face([(x0, a, za), (x1, a, za), (x1, b, zb), (x0, b, zb)], "Asphalt", True)
    for s in (-1, 1):
        a, b = sorted((s * half, s * (half + .22))); m.box(-L / 2, L / 2, a, b, -.1, .17, "Stone")
        a, b = sorted((s * (half + .22), s * (half + 4))); m.box(-L / 2, L / 2, a, b, -.1, .165, "Sidewalk")
    return m.finish()


def street_buildings():
    return [
        building("SM_Bld_Pawnshop", 9, 3, "Brick", 4, 11, dict(name="PAWN", neon="NeonAmber", trim="PaintGreen", glass="GlassDim", pawn=True, door=2.2, x=-1), escape=True),
        building("SM_Bld_VelvetHour", 14, 4, "BrickDark", 6, 5, dict(name="VELVET HOUR", neon="NeonRed", trim="Enamel", glass="GlassDim", canopy="PaintMaroon")),
        building("SM_Bld_Hotel", 12, 6, "BrickTan", 5, 21),
        building("SM_Bld_Cafe", 10, 4, "Brick", 5, 31, dict(name="CAPER", neon="NeonTeal", trim="PaintMaroon", glass="GlassLit", awning="PaintRed", door=-2.4), escape=True),
        building("SM_Bld_Tenement", 13, 5, "BrickDark", 6, 41, escape=True),
    ]
