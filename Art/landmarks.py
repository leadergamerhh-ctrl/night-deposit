"""The big marks of Port Sorrow: the bank on Lantern Square and the four houses that close the long streets, and the rug rack in the Cut.
Each stands in its own frame: middle of the front wall at 0, front looks to -y, metres. Sizes come from district.py (WIDTH, TOPS, TOWER)."""
import math
import random
from kit import buildings as B
T, put, M, PI = B.T, B.put, B.Mesh, math.pi


def panes(s, spots, w, h, rnd, lit=.4, bars=(2, 4), y=.16, sash="BldSash", rev="BldLimeDark", glass=True):
    """Plain windows for tall fronts: a hole of its own for each spot (middle, sill), glass, and bars. Returns the holes for wall()."""
    holes = []
    for x, z in spots:
        a, b, c = x - w / 2, x + w / 2, z + h; holes.append((a, b, z, c)); B.reveal(s, a, b, z, c, y, rev); g = rnd.random()
        if glass: s.face([(a, y, z), (b, y, z), (b, y, c), (a, y, c)], ("BldBlindLit" if g < lit * .6 else "BldWallLit") if g < lit else "GlassDark")
        for k in range(bars[0] + 1): u = a + w * k / bars[0]; s.box(max(a, u - .04), min(b, u + .04), y - .06, y, z, c, sash, "btd")
        for k in range(bars[1] + 1): u = z + h * k / bars[1]; s.box(a, b, y - .05, y, max(z, u - .035), min(c, u + .035), sash, "blr")
    return holes


def block(m, x, y, w, d, z0, z1, mat, rnd, cols, sill, h, step, ww=1.0, piers=.34, lit=.4, trim="BldLime", sides="fblr", roof=True):
    """One stage of a stepped tower, middle at x, y: windows in strips between piers, a stepped edge on top."""
    for f, a, L, D in (("f", 0, w, d), ("r", 90, d, w), ("b", 180, w, d), ("l", -90, d, w)):
        if f not in sides: continue
        s = M("side"); n = cols if L >= w else max(1, round(cols * L / w)); xs = [-L / 2 + L * (k + .5) / n for k in range(n)]; zs = []; z = z0 + sill
        while z + h < z1 - .5: zs.append(z); z += step
        B.wall(s, -L / 2, L / 2, z0, z1, panes(s, [(u, v) for u in xs for v in zs], ww, h, rnd, lit), mat)
        for k in range(n + 1): u = -L / 2 + L * k / n; p = piers * (1.3 if k in (0, n) else 1); s.box(max(-L / 2 - .1, u - p / 2), min(L / 2 + .1, u + p / 2), -.16, .02, z0, z1 + (.5 if k in (0, n) else .28), trim, "bd")
        for v in zs[1:]: [s.box(u - ww / 2, u + ww / 2, -.05, 0, v - (step - h) + .12, v - .12, "BldBronze", "b") for u in xs]
        put(m, s, T(x, y, 0, a) @ T(0, -D / 2))
    if roof: m.box(x - w / 2 + .1, x + w / 2 - .1, y - d / 2 + .1, y + d / 2 - .1, z1 - .3, z1 + .1, "BldTar", "d"); B.frame(m, 0, 0, 0, 0, 0, 0, 0, trim) if 0 else None


def sill_light(m, x, y, w, d, z, mat="NeonAmber", t=.07):
    """A line of light round a ledge; it draws the steps of a tower at night."""
    for a, L, D in ((0, w, d), (90, d, w), (180, w, d), (-90, d, w)): s = M("l"); s.box(-L / 2, L / 2, -.12, 0, z, z + t, mat, "b"); put(m, s, T(x, y, 0, a) @ T(0, -D / 2))


def gate_lamp(s, x, z, y=0.0):
    """A big enamel lamp on an arm over a gate; z: where the arm leaves the wall."""
    s.tube([(x, y - .02, z), (x, y - .55, z + .35), (x, y - 1.25, z + .35), (x, y - 1.45, z + .13)], .035, "Iron", 8); B.turn(s, [(.05, z + .15), (.12, z + .07), (.30, z - .11), (.31, z - .15), (.27, z - .12), (.05, z + .03)], "BldCast", (x, y - 1.45, 0), 20); B.ball(s, .075, (x, y - 1.45, z - .09), "BldBulb", 12, 7)


def banking_hall(m, W, D):
    """Meridian Bank behind its tall windows: tellers under a gallery, the stairs up to it, and on it the round door of the vault. One looks in from two streets and from the square."""
    e, X, yb, z0, h, BR, WA = .56, W / 2 - .56, 11.3, .6, 12.4, "BldDoorBrass", "BldWalnut"; PL = "BldPlasterWarm"
    def inner(L_, spots, at, w):                        # the wall from inside, with the same windows
        s = M("in"); hs = [(x - w_ / 2, x + w_ / 2, a, b) for x, w_, a, b in spots]; B.wall(s, -w, w, z0, h, hs, PL); [B.reveal(s, *q, e - .34, "BldLimeDark") for q in hs]
        for a, b in zip([-w] + [q[1] for q in hs], [q[0] for q in hs] + [w]): s.box(a, b, -.05, 0, 2.3, 2.38, BR, "b"); s.box(a, b, -.04, 0, z0, 2.3, WA, "b")
        put(m, s, at)
    inner(W, [(-7.6, 1.9, 2.6, 11), (-3.8, 1.9, 2.6, 11), (0, 3.0, 6.6, 11), (3.8, 1.9, 2.6, 11), (7.6, 1.9, 2.6, 11)], T(0, e, 0, 180), X)
    for g in (-1, 1): inner(D, [(y, 2.0, 2.6, 11) for y in (-4, 0, 4)], T(g * X, D / 2, 0, -90 * g), D / 2 - e)
    s = M("bw"); B.wall(s, -X, X, z0, h, [], PL); put(m, s, T(0, yb, 0))
    m.face([(-X, e, z0), (X, e, z0), (X, yb, z0), (-X, yb, z0)], "BldTileDark"); checker(m, -X, X, e, yb, z0 + .004, .9); m.face([(-X, e, h), (-X, yb, h), (X, yb, h), (X, e, h)], "BldLime")
    for x in (-X + .2, -5.7, -1.9, 1.9, 5.7, X - .2): m.box(x - .2, x + .2, e, yb, h - .5, h, PL, "t"); m.box(x - .07, x + .07, e, yb, h - .54, h - .5, "BldGold", "t")
    for y in (e + .2, 3.4, 5.8, 8.2, yb - .2): m.box(-X, X, y - .2, y + .2, h - .42, h, PL, "t")
    for x in (-5.7, 5.7):                               # columns
        for y in (3.4, 8.2): m.box(x - .6, x + .6, y - .6, y + .6, z0, z0 + .5, "BldVitro"); B.turn(m, [(.52, 1.1), (.55, 1.22), (.44, 1.4), (.40, 10.9), (.46, 10.95), (.62, 11.45)], "BldTile", (x, y, 0), 20); B.turn(m, [(.47, 10.8), (.47, 10.95)], "BldGold", (x, y, 0), 20); m.box(x - .66, x + .66, y - .66, y + .66, 11.45, h - .5, "BldGold")
    # the gallery, and the tellers under it
    gz, gy = 5.0, 8.7; m.box(-X, X, gy, yb, gz - .5, gz, WA); m.box(-X, X, gy - .05, gy, gz - .08, gz, BR); m.box(-X, X, gy - .05, gy, gz - .5, gz - .44, BR)
    for g, t in ((-1, "PAYING"), (1, "RECEIVING")):
        B.letters(m, t, g * 5.6, gy - .04, gz - .4, .26, "BldGold", w=.18, gap=.42, t=.04, dep=.02); a, b = sorted((g * 1.75, g * X)); m.box(a, b, gy - .5, gy + .3, z0, 1.75, WA); m.box(a, b, gy - .58, gy + .36, 1.75, 1.82, "BldVitro"); m.box(a, b, gy - .45, gy - .41, 3.4, 3.46, BR)
        for k in range(int((b - a) / .2)): x = a + .1 + k * .2; m.box(x - .012, x + .012, gy - .44, gy - .42, 1.82, 3.4, BR, "bd")
        for k in range(3): x = g * (2.9 + k * 2.2); B.lampstand(m, x, gy - .1, 1.82, 1.0)
        m.box(a, b, gy - .03, gy + .0, gz + .95, gz + 1.02, BR)
        for k in range(int((b - a) / .24)): x = a + .12 + k * .24; m.box(x - .012, x + .012, gy - .025, gy - .005, gz, gz + .95, BR, "bd")
        m.box(*sorted((g * 4.0, g * 5.4)), yb - .08, yb, gz, gz + 2.5, WA, "b"); B.frame(m, *sorted((g * 3.9, g * 5.5)), gz, gz + 2.6, .1, yb - .12, yb, BR); B.ball(m, .05, (g * 4.15, yb - .12, gz + 1.1), "BldGold", 8, 5)
        B.frame(m, *sorted((g * 6.4, g * 8.2)), gz + 1.0, gz + 2.5, .09, yb - .09, yb, "BldGold"); m.box(*sorted((g * 6.48, g * 8.12)), yb - .04, yb, gz + 1.08, gz + 2.42, "BldFelt" if g < 0 else "BldCoat", "b"); B.poly(m, [(g * 7.3 + .3 * math.cos(2 * PI * k / 18), gz + 1.85 + .36 * math.sin(2 * PI * k / 18)) for k in range(18)], yb - .05, "BldHide"); B.poly(m, [(g * 7.3 - .55, gz + 1.08), (g * 7.3 + .55, gz + 1.08), (g * 7.3 + .3, gz + 1.5), (g * 7.3 - .3, gz + 1.5)], yb - .048, "BldVitro")
    for k in range(22): y = 4.3 + k * .2; m.box(-1.5, 1.5, y, gy, z0 + k * .2, z0 + (k + 1) * .2, "BldTile" if k % 2 else "BldLime", "db")
    m.box(-.9, .9, 4.28, 4.3, z0, z0 + .2, "BldRedSeat"); [m.box(-.9, .9, 4.29 + k * .2, 4.5 + k * .2, z0 + (k + 1) * .2, z0 + (k + 1) * .2 + .012, "BldRedSeat", "d") for k in range(22)]
    for g in (-1.6, 1.6): m.tube([(g, 4.2, z0 + 1.0), (g, gy, gz + 1.0)], .05, BR, 8); [m.bar((g, 4.3 + k * .4, z0 + k * .4), (g, 4.3 + k * .4, z0 + 1.1 + k * .4), .03, BR) for k in range(11)]; m.box(g - .14, g + .14, 4.06, 4.34, z0, z0 + 1.3, "BldVitro"); B.ball(m, .2, (g, 4.2, z0 + 1.5), "BldGlobe", 16, 9)
    # the round door of the vault
    vz, V = gz + 2.05, T(0, yb, gz + 2.05, 0, 90); B.turn(m, [(2.02, 0), (2.02, .14), (1.86, .22), (1.80, .1)], BR, n=40, M=V, top=False); B.turn(m, [(1.80, 0), (1.80, .26), (1.70, .36), (1.34, .36), (1.30, .42), (.62, .42), (.58, .5), (0, .5)], "BldGalv", n=40, M=V); B.turn(m, [(1.34, .355), (1.32, .375), (1.26, .43)], "BldGold", n=40, M=V, top=False)
    for k in range(16): a = 2 * PI * (k + .5) / 16; B.ball(m, .07, (1.52 * math.cos(a), yb - .37, vz + 1.52 * math.sin(a)), "Chrome", 8, 5)
    for k in range(5): a = 2 * PI * k / 5 + .3; m.tube([(0, yb - .62, vz), (.5 * math.cos(a), yb - .62, vz + .5 * math.sin(a))], .03, "BldGold", 6); B.ball(m, .06, (.56 * math.cos(a), yb - .62, vz + .56 * math.sin(a)), "BldGold", 8, 5)
    m.tube([(.5 * math.cos(2 * PI * k / 24), yb - .62, vz + .5 * math.sin(2 * PI * k / 24)) for k in range(25)], .028, "BldGold", 6); m.tube([(0, yb - .45, vz), (0, yb - .66, vz)], .09, "Chrome", 10)
    for g in (-1, 1): m.box(1.6, 2.2, yb - .34, yb, vz + g * .8 - .16, vz + g * .8 + .16, "Chrome")
    B.letters(m, "SAFE DEPOSIT", 0, yb - .03, 9.4, .42, "BldGold", w=.27, gap=.42, t=.07, dep=.04); B.clock_face(m, .55, yb, 10.75, 8.9, BR)
    for x in (-3.4, 3.4):                               # two chandeliers
        y, z = 5.6, 8.9; m.tube([(x + 1.0 * math.cos(2 * PI * k / 24), y + 1.0 * math.sin(2 * PI * k / 24), z) for k in range(25)], .05, BR, 6); m.tube([(x, y, z + .9), (x, y, h)], .03, BR, 6); B.turn(m, [(0, z - .35), (.16, z - .2), (.1, z + .3), (.14, z + .9)], BR, (x, y, 0), 12)
        for k in range(8): a = 2 * PI * k / 8; c, d = x + math.cos(a), y + math.sin(a); m.tube([(x, y, z + .7), (x + .5 * math.cos(a), y + .5 * math.sin(a), z + .35), (c, d, z)], .018, BR, 5); B.ball(m, .15, (c, d, z + .2), "BldGlobe", 14, 8)
    for x in (-3.6, 3.6): m.box(x - .9, x + .9, 2.5, 3.5, z0 + .72, z0 + .8, WA); [m.box(x + a, x + a + .1, b, b + .1, z0, z0 + .72, WA) for a in (-.85, .75) for b in (2.55, 3.35)]; B.lampstand(m, x, 3.0, z0 + .8, .8)
    for x, y in ((-8.2, 1.3), (8.2, 1.3), (-2.4, 7.6), (2.4, 7.6)): put(m, B.palm(random.Random(int(x * 10 + y))), T(x, y, z0, x * 20))


def turbine_hall(m, W):
    """Sorrow Electric behind its high windows: three generators, the crane over them, the switchboard on its gallery. The sills are high, so most of it stands high."""
    X, y0, yb, h, BR, GR = W / 2 - .35, .34, 11.6, 15.0, "BldDoorBrass", "PaintGreen"; B.inbox(m, -X, X, y0, yb, .03, h, "BldPlasterWarm", "BldPlasterWarm", "BldTileDark", "BldTin")
    m.box(-X, X, yb - .05, yb, .03, 7.6, "BldTile", "b"); m.box(-X, X, yb - .08, yb, 7.3, 7.6, GR, "b")
    for g in (-1, 1): m.box(*sorted((g * X, g * (X - .05))), y0, yb, .03, 7.6, "BldTile"); m.box(*sorted((g * X, g * (X - .08))), y0, yb, 7.3, 7.6, GR)
    for x in (-10.8, -5.4, 0, 5.4, 10.8):                # roof trusses
        m.bar((x, y0, 13.0), (x, yb, 13.0), .16, "Iron"); m.bar((x, y0, 14.7), (x, yb, 14.7), .16, "Iron"); n = 8; q = (yb - y0) / n
        for k in range(n): a, b = (13.0, 14.7)[::1 if k % 2 else -1]; m.bar((x, y0 + k * q, a), (x, y0 + (k + 1) * q, b), .09, "Iron")
    for x in (-7.2, 0.0, 7.2):                           # the generators
        y = 5.2; B.turn(m, [(2.1, 0), (2.1, .5), (1.75, .6), (1.75, 5.0), (1.95, 5.1), (1.95, 5.5), (1.7, 5.9), (1.0, 6.5), (.95, 7.6), (1.05, 7.7), (1.05, 8.0), (.62, 8.3), (.58, 9.1), (.3, 9.35), (0, 9.4)], GR, (x, y, 0), 28)
        for r, a, b in ((1.97, 5.2, 5.4), (1.77, 3.0, 3.12), (1.07, 7.78, 7.92), (.62, 8.62, 8.72)): B.turn(m, [(r, a), (r, b)], BR, (x, y, 0), 28)
        for k in range(12): t = 2 * PI * k / 12; B.ball(m, .07, (x + 1.83 * math.cos(t), y + 1.83 * math.sin(t), 5.62), "Chrome", 6, 4); m.box(x + .97 * math.cos(t) - .05, x + .97 * math.cos(t) + .05, y + .97 * math.sin(t) - .05, y + .97 * math.sin(t) + .05, 6.7, 7.5, "BldVitro")
        m.tube([(x + .5, y, 8.9), (x + 1.5, y + .3, 9.3), (x + 1.7, y + 2.4, 9.9), (x + 1.7, yb - .3, 10.6), (x + 1.7, yb - .3, 12.6)], .09, "BldCopper", 8)
    for z, r, c in ((12.3, .32, "BldTin"), (11.65, .16, "BldCopper")):
        B.turn(m, [(r, 0), (r, 2 * X)], c, n=16, M=T(-X, yb - .5, z, 90, 90)) if 0 else m.tube([(-X, yb - .5, z), (X, yb - .5, z)], r, c, 14)
        for k in range(9): m.tube([(-X + 1.4 + k * 2.8, yb - .5, z), (-X + 1.55 + k * 2.8, yb - .5, z)], r * 1.25, "BldCast", 14)
    # the switchboard on its gallery: black slate, dials that glow, small lamps
    gz, gy = 7.7, 9.6; m.box(-X, X, gy, yb, gz - .2, gz, "Iron"); m.box(-X, X, gy - .02, gy + .02, gz + .95, gz + 1.0, BR); m.box(-X, X, gy - .01, gy + .01, gz + .48, gz + .51, BR); [m.box(-X + .4 + k * 1.0 - .02, -X + .4 + k * 1.0 + .02, gy - .02, gy + .02, gz, gz + .95, BR, "d") for k in range(25)]
    for k in range(13):
        x = -10.8 + k * 1.8; m.box(x - .84, x + .84, yb - .35, yb, gz, gz + 3.3, "BldVitro", "b"); B.frame(m, x - .86, x + .86, gz, gz + 3.34, .05, yb - .38, yb - .3, BR)
        for a in (-.42, .42): B.turn(m, [(.3, 0), (.3, .03), (.26, .05)], BR, n=20, M=T(x + a, yb - .35, gz + 2.72, 0, 90), top=False); B.poly(m, [(x + a + .26 * math.cos(2 * PI * q / 20), gz + 2.72 + .26 * math.sin(2 * PI * q / 20)) for q in range(20)], yb - .36, "BldDial"); t = (k * 37 + (a > 0) * 61) % 120 - 60; s = M("n"); s.box(-.012, .012, -.005, 0, -.05, .2, "BldVitroRed", "b"); put(m, s, T(x + a, yb - .365, gz + 2.72, ry=t))
        for q in range(5): B.ball(m, .045, (x - .56 + q * .28, yb - .37, gz + 2.2), "NeonRed" if (k * 3 + q) % 4 == 0 else "NeonTeal" if (k + q) % 3 else "BldVitroRed", 8, 5)
        for q in range(3): m.box(x - .5 + q * .42, x - .42 + q * .42, yb - .5, yb - .35, gz + 1.25, gz + 1.33, "BldCopper"); m.bar((x - .46 + q * .42, yb - .5, gz + 1.3), (x - .46 + q * .42, yb - .55, gz + 1.72), .05, "BldCast")
    B.clock_face(m, .7, yb - .03, 13.6, 9.0, BR, x=3.0)
    # the crane that lifts a generator
    for y in (y0 + .9, gy - .6): m.box(-X, X, y - .12, y + .12, 10.75, 11.05, "Iron")
    for x in (-3.9, -2.9): m.box(x - .12, x + .12, y0 + .7, gy - .4, 11.05, 11.75, "BldRedSeat")
    m.box(-4.2, -2.6, 4.4, 6.0, 11.75, 12.35, "BldRedSeat"); B.turn(m, [(.3, 0), (.3, 1.2)], "BldCast", n=14, M=T(-4.0, 5.2, 12.5, 90, 90)) if 0 else None; [m.tube([(-3.4 + g * .14, 5.2, 11.75), (-3.4 + g * .05, 5.2, 9.6)], .018, "Chrome", 6) for g in (-1, 1)]; m.box(-3.6, -3.2, 5.05, 5.35, 9.2, 9.65, "BldGold"); m.tube([(-3.4, 5.2, 9.2), (-3.4, 5.2, 8.95), (-3.22, 5.2, 8.78), (-3.4, 5.2, 8.6), (-3.58, 5.2, 8.75)], .05, "Iron", 8)
    for x in (-10.8, -5.4, 0, 5.4, 10.8): m.tube([(x, 3.4, 13.0), (x, 3.4, 12.2)], .025, "Iron", 6); B.turn(m, [(.08, 12.2), (.14, 12.08), (.5, 11.8), (.52, 11.76), (.46, 11.79), (.06, 12.0)], GR, (x, 3.4, 0), 20); B.ball(m, .15, (x, 3.4, 11.84), "BldBulb", 12, 7)


def bank(top, tower):
    m, r = M("SM_Bld_Bank"), random.Random(77); W, D, L, LD, BR = 19.0, 12.0, "BldLime", "BldLimeDark", "BldDoorBrass"; tx, ty, tz = tower
    def flank(s, L_, n, door=None):                     # tall windows between flat pillars
        bw = L_ / n; xs = [-L_ / 2 + bw * (k + .5) for k in range(n)]; spots = [(x, 2.6) for x in xs if door is None or abs(x - door) > bw * .4]; holes = panes(s, spots, bw * .5, 8.4, r, .75, (4, 9), .34, BR, glass=False); hole = [(door - 1.5, door + 1.5, .6, 5.2)] if door is not None else []
        if hole: holes += panes(s, [(door, 6.6)], 3.0, 4.4, r, 1, (6, 5), .34, BR, glass=False)
        up = [(x, 14.4) for x in xs]; B.wall(s, -L_ / 2, L_ / 2, 0, top, holes + hole + panes(s, up, bw * .42, 1.7, r, .35, (2, 2), .2), L); s.box(-L_ / 2 - .06, L_ / 2 + .06, -.14, 0, 0, 1.1, "BldVitro", "bd"); s.box(-L_ / 2 - .1, L_ / 2 + .1, -.2, 0, 1.1, 1.3, LD, "b")
        for k in range(n + 1):
            x = -L_ / 2 + bw * k; p = .52
            for q, (f, o, z) in enumerate(((1, .16, 12.3), (.7, .28, 12.6), (.4, .38, 12.9))): s.box(max(-L_ / 2 - .12, x - p * f), min(L_ / 2 + .12, x + p * f), -o, 0, 1.3, z, L, "bd")
            s.box(max(-L_ / 2 - .16, x - p * 1.15), min(L_ / 2 + .16, x + p * 1.15), -.42, 0, 12.0, 12.25, BR, "b") if 0 < k < n else None
        for z, o, h, c in ((12.9, .34, .3, LD), (13.2, .26, .9, L), (17.0, .3, .28, LD), (17.28, .42, .3, L), (17.58, .28, .42, L)): s.box(-L_ / 2 - o, L_ / 2 + o, -o, 0, z, z + h, c, "b")
        return bw
    s = M("front"); flank(s, W, 5, 0.0)
    for k in range(3): s.box(-7.2 + k * .3, 7.2 - k * .3, -.9 + .3 * k, 0, .2 * k, .2 * (k + 1), LD, "bd")
    B.reveal(s, -1.5, 1.5, .6, 5.2, .5, "BldBronze"); s.face([(-1.5, .5, .6), (1.5, .5, .6), (1.5, .5, 5.2), (-1.5, .5, 5.2)], "BldBronze")
    for sg in (-1, 1):
        a, b = sorted((sg * 1.44, sg * .03)); s.box(a, b, .4, .5, .62, 4.0, BR, "bd")
        for i in range(2):
            for j in range(5): s.box(a + .1 + i * .64, a + .66 + i * .64, .35, .4, .78 + j * .64, 1.3 + j * .64, "BldBronze", "b"); B.ball(s, .06, (a + .38 + i * .64, .34, 1.04 + j * .64), "BldGold", 8, 4)
        s.tube([(sg * .16, .36, 1.6), (sg * .16, .28, 1.65), (sg * .16, .28, 2.5), (sg * .16, .36, 2.55)], .03, "BldGold", 6)
        B.turn(s, [(.3, 0), (.3, .1), (.14, .2), (.1, 2.2), (.2, 2.3), (.2, 2.36)], "BldBronze", (sg * 2.05, -.62, .4), 12); B.ball(s, .3, (sg * 2.05, -.62, 3.0), "BldShadeGlow", 32, 16)
    s.box(-1.5, 1.5, .3, .5, 4.0, 4.16, BR, "b"); s.box(-1.8, 1.8, -.5, 0, 5.2, 5.5, BR, "b"); s.box(-1.7, 1.7, -.42, -.1, 5.14, 5.2, "BldFoot", "t")
    for k in range(9): q = -80 + 20 * k; f = M("ray"); B.slab(f, [(-.03, .5), (.03, .5), (.1, 1.05), (-.1, 1.05)], -.06, 0, "BldGold" if k % 2 == 0 else BR); put(s, f, T(0, -.02, 5.5, ry=q))
    B.poly(s, [(.44 * math.cos(PI * k / 12), 5.5 + .44 * math.sin(PI * k / 12)) for k in range(13)], -.09, "BldGold")
    B.letters(s, "MERIDIAN BANK", 0, -.33, 13.3, .72, "BldGold", w=.62, gap=.42, t=.12, dep=.07); [B.goose_lamp(s, x, -.26, 14.2, .8) for x in (-5.4, -1.8, 1.8, 5.4)]
    put(m, s, T())
    for sg in (1, -1):
        s = M("side"); flank(s, D, 3)
        if sg > 0:                                      # night safe on the square
            s.box(-.62, .62, -.3, 0, .7, 2.3, "BldBronze", "b"); B.frame(s, -.62, .62, .7, 2.3, .08, -.34, -.3, "BldGold"); s.box(-.36, .36, -.33, -.3, 1.15, 1.55, "Chrome", "b"); s.tube([(-.2, -.35, 1.3), (0, -.4, 1.3), (.2, -.35, 1.3)], .02, "BldGold", 6); B.letters(s, "NIGHT SAFE", 0, -.335, 1.86, .13, "BldGold", w=.08, t=.02); B.goose_lamp(s, 0, -.3, 2.6, .4)
        put(m, s, T(sg * W / 2, D / 2, 0, 90 * sg))
    banking_hall(m, W, D)
    s = M("rear"); door = (1.7, 4.3, 0, 3.0); B.wall(s, -W / 2, W / 2, 0, top, [door] + panes(s, [(x, z) for x in (-7.6, -4.6, -1.6, 7.4) for z in (4.6, 8.4, 12.2)], 1.1, 2.0, r, .3), "BrickTan"); B.reveal(s, *door, .25, LD, floor=False)   # delivery door in the alley
    for k in range(17): s.box(1.72, 4.28, .16, .2, .02 + k * .175, .185 + k * .175, "BldGalv", "b")
    s.box(1.5, 4.5, -.1, .1, 3.0, 3.25, "Iron", "b"); B.letters(s, "DELIVERIES", 3, -.02, 3.4, .26, "BldChina", w=.17, t=.04); B.goose_lamp(s, 3, -.02, 3.9, .7); put(m, s, T(0, D, 0, 180))
    m.face([(-W / 2, 0, top - .4), (W / 2, 0, top - .4), (W / 2, D, top - .4), (-W / 2, D, top - .4)], "BldTar"); [m.box(*q, top - .5, top, L, "d") for q in ((-W / 2, W / 2, 0, .4), (-W / 2, W / 2, D - .4, D), (-W / 2, -W / 2 + .4, .4, D - .4), (W / 2 - .4, W / 2, .4, D - .4))]
    for w, d, z0, z1, n in ((10.4, 9.6, top - .4, 27.2, 5), (7.8, 7.4, 27.2, 34.4, 4), (5.4, 5.2, 34.4, 39.4, 3)): block(m, tx, ty, w, d, z0, z1, L, r, n, .9, 1.9, 2.75, w / n * .5, lit=.45); sill_light(m, tx, ty, w + .1, d + .1, z1 + .18)
    for w, z0, z1 in ((4.2, 39.4, 40.5), (3.0, 40.5, 41.5), (1.8, 41.5, 42.3)): m.box(tx - w / 2, tx + w / 2, ty - w / 2, ty + w / 2, z0, z1, L, "d"); sill_light(m, tx, ty, w, w, z1 - .25)
    B.ball(m, .95, (tx, ty, 43.2), "BldGlobe", 20, 12)                                     # a globe in its meridian ring
    for a in (0, 60, 120): s = M("ring"); s.tube([(1.12 * math.cos(2 * PI * k / 24), 0, 1.12 * math.sin(2 * PI * k / 24)) for k in range(25)], .06, "BldGold", 5); put(m, s, T(tx, ty, 43.2, a))
    B.turn(m, [(.12, 0), (.05, 1.0), (0, tz - 44.3)], "BldGold", (tx, ty, 44.3), 8); return B.done(m)


def dial(m, r, x, y, z, turn):
    """A clock face that glows, without hands: whoever runs the clock adds them."""
    s = M("dial"); B.turn(s, [(r * 1.1, 0), (r * 1.1, .14), (r * 1.0, .2), (r * .98, .06)], "BldBronze", n=36, M=T(0, 0, 0, 0, 90), top=False); B.turn(s, [(r, .06), (0, .07)], "BldDial", n=36, M=T(0, 0, 0, 0, 90))
    for k in range(12): q = M("t"); q.box(-.05 * r, .05 * r, -.09, -.075, r * (.66 if k % 3 == 0 else .74), r * .92, "BldVitro", "b"); put(s, q, T(ry=30 * k))
    put(m, s, T(x, y, z, turn))


def checker(m, x0, x1, y0, y1, z, q):
    """A chequered floor: the light fields over a dark ground."""
    for i in range(int((x1 - x0) / q)):
        for j in range(int((y1 - y0) / q)):
            if (i + j) % 2: a, b = x0 + i * q, y0 + j * q; m.face([(a, b, z), (a + q, b, z), (a + q, b + q, z), (a, b + q, z)], "BldTile")


def hall_lamp(m, x, y, z, top, r=.2):
    """A round glass lamp on a rod."""
    B.ball(m, r, (x, y, z), "BldGlobe", 20, 10); B.turn(m, [(r * .5, z + r * .84), (r * .55, z + r * 1.05), (.02, z + r * 1.2)], "BldDoorBrass", (x, y, 0), 14); m.tube([(x, y, z + r), (x, y, top)], .014, "BldDoorBrass", 6)


def bench(m, x, y, z, w=2.4):
    """A double bench of a waiting hall: two seats back to back."""
    for e in (-w / 2, w / 2 - .07): m.box(x + e, x + e + .07, y - .5, y + .5, z, z + .62, "BldWalnut", "d")
    m.box(x - w / 2, x + w / 2, y - .04, y + .04, z + .2, z + 1.02, "BldWalnut"); m.box(x - w / 2 - .03, x + w / 2 + .03, y - .06, y + .06, z + 1.02, z + 1.07, "BldOak")
    for g in (-1, 1):
        for k in range(4): a, b = sorted((y + g * (.08 + k * .1), y + g * (.16 + k * .1))); m.box(x - w / 2 + .07, x + w / 2 - .07, a, b, z + .42, z + .455, "BldOak")


def hall(m):
    """The waiting hall of the ferry behind its three tall windows: benches, tickets, the way to the boats, the board with the next crossings."""
    X, y0, yb, h, BR, W = 8.6, .52, 8.4, 6.9, "BldDoorBrass", "BldWalnut"; B.inbox(m, -X, X, y0, yb, .03, h, "BldPlasterWarm", "BldPlasterWarm", "BldTileDark", "BldPlasterWarm"); checker(m, -X, X, y0, yb, .034, .8)
    m.box(-X, X, yb - .05, yb, .03, 1.5, "BldTile", "b"); m.box(-X, X, yb - .07, yb, 1.5, 1.58, "BldCast", "b"); m.box(-X, X, yb - .06, yb, .03, .2, "BldTileDark", "b"); [s_ for s_ in (m.box(-X, -X + .05, y0, yb, .03, 1.5, "BldTile"), m.box(X - .05, X, y0, yb, .03, 1.5, "BldTile"))]
    for x in (-X + .2, -2.9, 2.9, X - .2): m.box(x - .2, x + .2, yb - .28, yb, .03, h, "BldLime", "bd"); m.box(x - .26, x + .26, yb - .34, yb, h - .7, h - .45, BR, "b"); m.box(x - .26, x + .26, yb - .34, yb, .03, .35, "BldLimeDark", "b")
    for z in (h - .3, h - .12): m.box(-X, X, yb - .4 - (h - z) * .2, yb, z, z + .1, "BldLime", "b")
    # tickets: a walnut front with three lit windows behind brass bars
    m.box(-2.6, 2.6, yb - 1.5, yb - .3, .03, 1.1, W, "d"); m.box(-2.7, 2.7, yb - 1.6, yb - .3, 1.1, 1.16, "BldVitro"); m.box(-2.6, 2.6, yb - 1.42, yb - .3, 2.5, 3.1, W); [m.box(x - .09, x + .09, yb - 1.44, yb - .3, 1.16, 2.5, W) for x in (-2.5, -.85, .85, 2.5)]
    m.box(-2.5, 2.5, yb - .5, yb - .45, 1.16, 2.5, "BldPlasterWarm", "b"); m.box(-2.4, 2.4, yb - 1.36, yb - 1.2, 2.4, 2.47, "BldFoot", "tb"); B.letters(m, "TICKETS", 0, yb - 1.47, 2.64, .34, "BldGold", w=.24, gap=.4, t=.05, dep=.03)
    for c in (-1.67, 0, 1.67):
        for k in range(9): x = c - .64 + k * .16; m.box(x - .009, x + .009, yb - 1.4, yb - 1.38, 1.38, 2.5, BR, "bd")
        m.box(c - .7, c + .7, yb - 1.41, yb - 1.37, 1.36, 1.39, BR, "b")
    for q in (.3, .85): m.box(-2.6, 2.6, yb - 1.52, yb - 1.5, q, q + .03, BR, "b")
    # the board and the clock over it
    m.box(-2.3, 2.3, yb - .42, yb - .3, 3.5, 5.3, "BldVitro"); B.frame(m, -2.36, 2.36, 3.44, 5.36, .08, yb - .46, yb - .40, BR); B.letters(m, "NEXT BOATS", 0, yb - .43, 4.96, .22, "BldGold", w=.15, gap=.42, t=.03)
    for k, (t, o) in enumerate((("OWL ISLAND", "8.15"), ("NORTH SHORE", "8.40"), ("SALT POINT", "9.05"), ("GULL ROCK", "10.20"))):
        B.letters(m, t, -2.1, yb - .43, 4.6 - k * .3, .17, "BldChina", w=.115, gap=.42, t=.022, center=False); B.letters(m, o, 1.25, yb - .43, 4.6 - k * .3, .17, "BldChina", w=.115, gap=.42, t=.022, center=False)
    B.clock_face(m, .48, yb - .3, 6.0, 9.4, BR)
    # left: the gate to the boats. Right: what waits to be taken along
    m.box(-7.4, -4.0, yb - .02, yb - .01, .03, 3.3, "BldVitro", "b"); B.frame(m, -7.5, -3.9, .03, 3.4, .14, yb - .16, yb, "BldCast"); B.letters(m, "TO THE BOATS", -5.7, yb - .1, 3.62, .32, "BldCast", w=.2, gap=.42, t=.055, dep=.03)
    for k in range(13): x = -7.3 + k * .267; m.box(x - .016, x + .016, yb - .12, yb - .09, .1, 2.5, "Iron", "b")
    for z in (.3, 2.3): m.box(-7.36, -4.04, yb - .13, yb - .08, z, z + .05, "Iron")
    for x, t, c, d in ((4.6, "SALT POINT", "BldFelt", "BldGold"), (6.5, "GULL ROCK", "BldRedSeat", "BldChina")):
        m.box(x - .6, x + .6, yb - .03, yb - .01, 2.0, 3.7, c, "b"); B.frame(m, x - .64, x + .64, 1.96, 3.74, .06, yb - .06, yb, W); B.letters(m, t, x, yb - .035, 2.12, .15, d, w=.075, gap=.42, t=.02)
        B.poly(m, [(x + .34 * math.cos(2 * PI * k / 20), 3.15 + .34 * math.sin(2 * PI * k / 20)) for k in range(20)], yb - .035, d); B.poly(m, [(x - .5, 2.5), (x + .5, 2.5), (x + .5, 2.72), (x + .2, 2.95), (x, 2.75), (x - .25, 3.02), (x - .5, 2.78)], yb - .04, "BldCast")
    for x, y, a, w_, h_, c in ((6.9, 7.4, 0, .9, .5, "BldHide"), (6.85, 7.35, 8, .7, .42, "BldWalnut"), (5.9, 7.5, -12, .6, .4, "BldCast")): put(m, B.suitcase(w_, h_, .3, c), T(x, y, .03 + (.5 if c == "BldWalnut" else 0), a))
    for x in (-5.8, 5.8):
        for y in (2.3, 4.5): bench(m, x, y, .03, 3.0)
    for y in (2.3, 4.5): bench(m, 0, y, .03, 3.0)
    for x in (-2.9, 2.9): put(m, B.palm(random.Random(int(x * 10))), T(x, 1.3, .03, x * 20))
    for x in (-5.8, 0, 5.8):
        for y in (2.2, 5.4): hall_lamp(m, x, y, 4.7, h, .26)


def lobby(m):
    """Ground floor of Radio Sorrow: the studio behind the left window, the desk and the lifts behind the doors, people wait behind the right one."""
    X, y0, yb, h, BR, W = 6.7, .42, 5.2, 4.1, "BldDoorBrass", "BldWalnut"; B.inbox(m, -X, X, y0, yb, .03, h, "BldPlasterWarm", "BldPlasterWarm", "BldTileDark", "BldPlasterWarm"); checker(m, -2.3, X, y0, yb, .034, .6)
    m.box(-2.5, -2.35, y0, yb, .03, h, "BldPlasterWarm"); m.box(-X, -2.5, y0, yb, .03, .05, "BldRedSeat", "d"); m.box(-2.35, X, yb - .05, yb, .03, 1.4, W, "b"); m.box(-2.35, X, yb - .07, yb, 1.4, 1.46, BR, "b")
    for i in range(8):                                  # the studio: padded walls, a lamp that says ON AIR, piano, microphone, chairs
        for j in range(6): x, z = -X + .1 + i * .51, .2 + j * .62; m.box(x + .03, x + .48, yb - .09, yb, z, z + .56, "BldFelt" if (i + j) % 2 else "BldCurtain", "b")
    m.box(-5.1, -4.1, yb - .2, yb - .09, 3.1, 3.5, "BldVitro", "b"); B.letters(m, "ON AIR", -4.6, yb - .23, 3.2, .2, "NeonRed", w=.11, gap=.42, tube=.012)
    m.box(-6.45, -5.0, 3.3, 3.95, .05, 1.3, W, "d"); m.box(-6.5, -4.95, 3.25, 4.0, 1.3, 1.34, "BldVitro"); m.box(-6.4, -5.05, 2.95, 3.3, .72, .80, W); m.box(-6.35, -5.1, 2.97, 3.2, .80, .815, "BldChina", "b"); [m.box(-6.33 + k * .07, -6.30 + k * .07, 3.07, 3.2, .815, .83, "BldVitro", "b") for k in range(17) if k % 7 not in (2, 6)]; m.box(-6.0, -5.5, 2.3, 2.65, .5, .55, "BldVitro"); [m.box(x, x + .04, y, y + .04, .05, .5, W) for x in (-5.98, -5.56) for y in (2.32, 2.59)]
    B.turn(m, [(.2, .05), (.2, .08), (.02, .11), (.015, 1.42)], BR, (-3.7, 2.2, 0), 14); m.box(-3.79, -3.61, 2.14, 2.26, 1.42, 1.72, "Chrome", "b"); [m.box(-3.80, -3.60, 2.13, 2.14, z, z + .012, "BldVitro", "b") for z in (1.47, 1.53, 1.59, 1.65)]
    for x, y in ((-3.2, 3.2), (-4.3, 3.4)): B.turn(m, [(.16, .05), (.02, .08), (.015, 1.05)], "Iron", (x, y, 0), 10); q = M("st"); q.box(-.24, .24, -.01, .01, 0, .34, "BldVitro"); q.box(-.2, .2, -.016, -.01, .03, .3, "BldLinen", "b"); put(m, q, T(x, y, 1.03, 0, -22))
    for x in (-.95, .35): m.box(x - .04, x + 1.0, yb - .1, yb, .03, 2.5, BR, "b"); m.box(x, x + .47, yb - .13, yb - .1, .03, 2.42, "BldBronze", "b"); m.box(x + .49, x + .96, yb - .13, yb - .1, .03, 2.42, "BldBronze", "b"); B.poly(m, [(x + .48 + .28 * math.cos(PI * k / 12), 2.62 + .28 * math.sin(PI * k / 12)) for k in range(13)], yb - .02, "BldDial")
    B.letters(m, "RADIO SORROW", .15, yb - .06, 3.3, .34, "BldGold", w=.2, gap=.42, t=.05, dep=.03); B.letters(m, "1240", .15, yb - .06, 3.02, .18, "BldGold", w=.12, gap=.42, t=.03, dep=.02)
    m.box(-1.9, -1.2, 2.2, 4.0, .03, 1.05, W, "d"); m.box(-1.98, -1.12, 2.1, 4.1, 1.05, 1.1, "BldVitro"); B.lampstand(m, -1.55, 2.6, 1.1, 1.1)
    for x, y, a in ((3.6, 3.9, 0), (5.3, 3.9, 0), (6.0, 2.3, -80)): put(m, B.armchair("BldVelvet"), T(x, y, .03, a))
    B.turn(m, [(.2, 0), (.2, .02), (.03, .05), (.03, .48), (.32, .50), (.32, .53)], W, (4.45, 3.9, .03), 16); put(m, B.radio(1), T(4.45, 3.9, .57)); put(m, B.palm(random.Random(4)), T(2.5, 4.5, .03)); put(m, B.palm(random.Random(9)), T(6.3, 4.6, .03, 70))
    for x, c in ((3.5, "BldFelt"), (5.4, "BldRedSeat")): m.box(x - .42, x + .42, yb - .03, yb - .01, 1.75, 2.95, c, "b"); B.frame(m, x - .46, x + .46, 1.71, 2.99, .05, yb - .06, yb, BR); B.poly(m, [(x + .24 * math.cos(2 * PI * k / 20), 2.5 + .28 * math.sin(2 * PI * k / 20)) for k in range(20)], yb - .035, "BldChina"); m.box(x - .3, x + .3, yb - .04, yb - .03, 1.88, 1.98, "BldGold", "b")
    for x, y in ((-5.4, 2.0), (-3.5, 3.0), (.15, 2.0), (.15, 3.8), (4.5, 2.4)): hall_lamp(m, x, y, 3.25, h, .2)


def ferry(top, tower):
    m, r = M("SM_Bld_Ferry"), random.Random(31); W, D, L, LD = 18.0, 12.0, "BldLime", "BldLimeDark"; tx, ty, tz = tower
    s = M("front"); arches = [-5.8, 0.0, 5.8]; B.wall(s, -W / 2, W / 2, 0, top, [(x - 2, x + 2, 0, 6.4) for x in arches], "BrickTan")
    for x in arches:
        B.reveal(s, x - 2, x + 2, 0, 6.4, .5, LD); B.arch_head(s, 4.0, 5.0, 1.4, "BrickTan", LD, .5) if 0 else None
        for k in range(5): u = x - 2 + k; s.box(max(x - 2, u - .06), min(x + 2, u + .06), .38, .5, 0, 6.4, "Iron", "bd")
        for z in (2.6, 3.9, 5.2): s.box(x - 2, x + 2, .4, .5, z, z + .1, "Iron", "blr")
        s.box(x - 2.4, x + 2.4, -.16, 0, 6.4, 6.9, L, "b"); s.box(x - .35, x + .35, -.3, 0, 6.3, 7.2, L, "b"); [s.box(*sorted((x + g * 2, x + g * 2.4)), -.12, 0, 0, 6.4, L, "bd") for g in (-1, 1)]
    for z, o, h in ((7.5, .12, .16), (9.3, .3, .3), (9.6, .45, .4)): s.box(-W / 2 - o, W / 2 + o, -o, 0, z, z + h, L, "b")
    B.letters(s, "FERRY HOUSE", 0, -.16, 7.95, 1.0, "NeonAmber", w=.72, gap=.5, tube=.06); put(m, s, T()); hall(m)
    for sg in (-1, 1): s = M("side"); B.wall(s, -D / 2, D / 2, 0, top, panes(s, [(x, 3) for x in (-4, 0, 4)], 1.8, 3.6, r, .6), "BrickTan"); put(m, s, T(sg * W / 2, D / 2, 0, 90 * sg))
    m.face([(-W / 2, 0, top), (W / 2, 0, top), (W / 2, D, top), (-W / 2, D, top)], "BldTar")
    block(m, tx, ty, 7.4, 7.4, top, 22.0, "BrickTan", r, 3, 1.2, 2.2, 3.4, 1.0, .5, .5); w = 7.9
    m.box(tx - w / 2, tx + w / 2, ty - w / 2, ty + w / 2, 22, 30, L, "d")                    # the clock stage is the widest part of the tower
    for z, o in ((22, .35), (29.4, .45)): m.box(tx - w / 2 - o, tx + w / 2 + o, ty - w / 2 - o, ty + w / 2 + o, z, z + .6, LD)
    for a in (0, 90, 180, -90): dx, dy = math.sin(math.radians(a)), -math.cos(math.radians(a)); dial(m, 3.0, tx + dx * w / 2, ty + dy * w / 2, 26.0, a)
    sill_light(m, tx, ty, w + .92, w + .92, 30.0)
    for sx in (-1, 1):
        for sy in (-1, 1): m.box(tx + sx * 2.3 - .5, tx + sx * 2.3 + .5, ty + sy * 2.3 - .5, ty + sy * 2.3 + .5, 30, 33.6, L, "d"); B.turn(m, [(.45, 0), (.3, .7), (0, 1.9)], "BldCopper", (tx + sx * 3.5, ty + sy * 3.5, 30), 8)
    B.ball(m, .8, (tx, ty, 31.6), "BldShadeGlow", 14, 8); m.box(tx - 3.1, tx + 3.1, ty - 3.1, ty + 3.1, 33.6, 34.1, LD); c = lambda q, z: [(tx - q, ty - q, z), (tx + q, ty - q, z), (tx + q, ty + q, z), (tx - q, ty + q, z)]; m.loft([c(3.0, 34.1), c(2.0, 35.6), c(.25, 38.6), c(.05, tz)], "BldCopper", True, False)
    return B.done(m)


def power(top, tower):
    m, r = M("SM_Bld_Power"), random.Random(8); W, D = 26.0, 12.0; _, ty, tz = tower; BK = "BrickDark"
    s = M("front"); xs = [-10.8, -7.2, -3.6, 0, 3.6, 7.2, 10.8]; gate = (-2.0, 2.0, 0, 4.4); B.wall(s, -W / 2, W / 2, 0, top, [gate] + panes(s, [(x, 5.4) for x in xs], 2.0, 6.6, r, .8, (4, 8), .3, "Iron", glass=False), BK); turbine_hall(m, W); B.reveal(s, *gate, .3, "BldBrickSoot"); [s.box(-2, 2, .22, .28, .02 + k * .22, .23 + k * .22, "BldTin", "b") for k in range(20)]
    for k in range(8): x = -12.6 + k * 3.6; s.box(x - .45, x + .45, -.3, 0, 0, 13.0, "BldBrickSoot", "bd"); s.box(x - .55, x + .55, -.4, 0, 13.0, 13.5, "BldLimeDark", "b")
    s.box(-13.1, 13.1, -.35, 0, top - .6, top, "BldLimeDark", "b"); s.box(-9.6, 9.6, -.5, -.3, 13.3, 15.3, "BldSash", "b"); B.letters(s, "SORROW ELECTRIC", 0, -.56, 13.65, 1.3, "NeonTeal", w=.82, gap=.42, tube=.07)
    for x in (-9.0, -1.8, 1.8, 9.0): gate_lamp(s, x, 4.9, -.3)                             # the foot of the house: the gate with its number, the door of the night shift, a warning
    B.letters(s, "1", 0, .212, 1.9, 1.7, "BldChina", w=.8, gap=.3, t=.2); [B.poly(s, [(a, .02), (a + .2, .02), (a + .32, .24), (a + .12, .24)], .21, "BldGold") for a in [-1.32 + k * .4 for k in range(6)]]
    s.box(-4.15, -3.05, -.05, 0, 0, 2.25, "PaintGreen", "bd"); B.frame(s, -4.25, -2.95, 0, 2.35, .1, -.08, 0, "BldCast"); B.ball(s, .045, (-3.2, -.07, 1.05), "BldGold", 8, 5); s.box(-3.95, -3.25, -.06, -.05, 1.35, 1.95, "BldWallLit", "b"); [s.box(-3.95, -3.25, -.07, -.06, z, z + .03, "BldCast", "b") for z in (1.54, 1.73)]; [s.box(x, x + .03, -.07, -.06, 1.35, 1.95, "BldCast", "b") for x in (-3.73, -3.5)]; B.letters(s, "NIGHT SHIFT", -3.6, -.03, 2.5, .2, "BldChina", w=.1, gap=.42, t=.03)
    s.box(2.7, 4.5, -.05, 0, 1.2, 2.6, "BldChina", "b"); B.frame(s, 2.7, 4.5, 1.2, 2.6, .07, -.07, 0, "BldRedSeat"); [B.letters(s, t, 3.6, -.058, z, h_, c, w=w_, gap=.42, t=t_) for t, z, h_, c, w_, t_ in (("DANGER", 2.1, .28, "BldRedSeat", .17, .05), ("HIGH VOLTAGE", 1.77, .17, "BldVitro", .09, .025), ("KEEP OUT", 1.42, .17, "BldVitro", .1, .025))]
    put(m, s, T())
    for sg in (-1, 1): s = M("side"); B.wall(s, -D / 2, D / 2, 0, top, [], BK); put(m, s, T(sg * W / 2, D / 2, 0, 90 * sg))
    m.face([(-W / 2, 0, top), (W / 2, 0, top), (W / 2, D, top), (-W / 2, D, top)], "BldTar")
    for q, x in enumerate((-8.2, 0.0, 8.2)):
        h = tz - (2.5 if q == 2 else 0 if q == 1 else 5); B.turn(m, [(2.5, 0), (2.5, top + 1), (2.2, top + 1.4), (1.6, h - 3.2), (1.95, h - 2.9), (1.95, h - 2.1), (1.65, h - 1.8), (1.7, h), (1.3, h), (1.3, h - 1)], "BrickDark", (x, ty, 0), 20)
        wide = lambda z: 2.2 + (1.6 - 2.2) * (z - top - 1.4) / (h - 4.6 - top)                                     # soot of forty winters at the top, hoops of iron, a ladder
        B.turn(m, [(wide(h - 5.4) + .02, h - 5.4), (1.62, h - 3.2), (1.97, h - 2.92), (1.97, h - 2.08), (1.67, h - 1.8), (1.72, h + .02)], "BldBrickSoot", (x, ty, 0), 20)
        for k in range(1, 9):
            z = top + 1.4 + k * (h - 10.5 - top - 1.4) / 8; B.turn(m, [(wide(z), z), (wide(z) + .07, z + .02), (wide(z) + .07, z + .24), (wide(z), z + .26)], "Iron", (x, ty, 0), 20)
        for g in (-.24, .24): m.bar((x + g, ty - wide(top + 2) - .16, top + 1), (x + g, ty - 1.60 - .16, h - 3.4), .05, "Iron")
        for k in range(int((h - 4.4 - top) / .6)):
            z = top + 1.3 + k * .6; m.bar((x - .24, ty - wide(z) - .15, z), (x + .24, ty - wide(z) - .15, z), .035, "Iron")
        for z in (h - 6, h - 9): B.turn(m, [(1.86, 0), (1.86, 1.1)], "BldLinen", (x, ty, z), 20)                   # white bands, red lamps
        [B.ball(m, .28, (x + 2.05 * math.cos(a), ty + 2.05 * math.sin(a), h - 1.9), "TailGlow", 8, 5) for a in (PI * 1.25, PI * 1.75, PI * .5)]
    for x in (-4.1, 4.1): B.turn(m, [(1.5, 0), (1.5, 2.2), (1.1, 2.6), (0, 2.7)], "BldTin", (x, 6, top), 14)
    return B.done(m)


def radio(top, tower):
    m, r = M("SM_Bld_Radio"), random.Random(12); W, D, L = 14.0, 12.0, "BldLime"; tx, ty, tz = tower
    block(m, 0, D / 2, W, D, 4.6, top, "BrickTan", r, 7, .9, 2.0, 3.4, 1.15, .3, .45); s = M("gf"); door = (-1.3, 1.3, 0, 3.0); B.wall(s, -W / 2, W / 2, 0, 4.6, [door] + panes(s, [(x, .9) for x in (-4.8, 4.8)], 3.2, 2.5, r, 1, (4, 2), .3, "BldDoorBrass", glass=False), L); lobby(m)
    B.reveal(s, *door, .4, "BldBronze"); s.box(-1.3, 1.3, .3, .4, 0, .3, "BldDoorBrass"); s.box(-1.3, 1.3, .3, .4, 2.5, 2.6, "BldDoorBrass"); [s.tube([(g * .12, .3, .95), (g * .12, .22, 1.0), (g * .12, .22, 1.5), (g * .12, .3, 1.55)], .02, "Chrome", 8) for g in (-1, 1)]; [s.box(x - .04, x + .04, .3, .4, 0, 3, "BldDoorBrass", "bd") for x in (-1.26, 0, 1.26)]; s.box(-2.2, 2.2, -1.0, 0, 3.2, 3.6, "BldBronze", "b"); s.box(-7.1, 7.1, -.2, 0, 4.3, 4.7, L, "b"); put(m, s, T())
    for sg in (-1, 1): s = M("side"); B.wall(s, -D / 2, D / 2, 0, 4.6, [], L); put(m, s, T(sg * W / 2, D / 2, 0, 90 * sg))
    s = M("sign"); B.letters(s, "RADIO SORROW", 0, 0, 0, 1.3, "NeonRed", w=.76, gap=.36, tube=.07); put(m, s, T(0, .3, top + .9)); [m.bar((x, .4, top), (x, .4, top + 2.2), .08, "Iron") for x in (-6, -3, 0, 3, 6)]; [m.bar((-6.2, .4, top + z), (6.2, .4, top + z), .06, "Iron") for z in (.9, 2.2)]
    w = lambda z: 1.9 + (.22 - 1.9) * (z - top) / (tz - 2 - top); zs = [top]
    while zs[-1] < tz - 4: zs.append(min(tz - 2, zs[-1] + max(1.4, w(zs[-1]) * 1.9)))
    P = lambda k, z: (tx + w(z) * (1, 1, -1, -1)[k % 4], ty + w(z) * (-1, 1, 1, -1)[k % 4], z)
    for a, b in zip(zs, zs[1:]):
        for k in range(4): m.bar(P(k, a), P(k, b), .16, "PaintRed" if zs.index(a) % 2 else "BldLinen"); m.bar(P(k, a), P(k + 1, b), .08, "BldGalv"); m.bar(P(k + 1, a), P(k, b), .08, "BldGalv"); m.bar(P(k, b), P(k + 1, b), .08, "BldGalv")
    m.bar((tx, ty, tz - 2), (tx, ty, tz), .1, "BldGalv"); B.ball(m, .42, (tx, ty, tz - 1.6), "TailGlow", 12, 8)
    for z in (zs[len(zs) // 3], zs[2 * len(zs) // 3]): [B.ball(m, .24, P(k, z), "TailGlow", 8, 5) for k in range(4)]
    return B.done(m)


def pier(top, tower):
    m, r = M("SM_Bld_Pier"), random.Random(5); W, D, BK = 20.0, 12.0, "BldTin"; tx, ty, tz = tower
    s = M("front"); gate = (-4, 4, 0, 5.6); B.wall(s, -W / 2, W / 2, 0, top, [gate] + panes(s, [(x, 4.2) for x in (-8, -5.6, 5.6, 8)], 1.6, 1.8, r, .6), "BrickDark"); B.reveal(s, *gate, .4, "BldBrickSoot"); [s.box(-4 + k * .5, -3.52 + k * .5, .3 - .03 * (k % 2), .4, 0, 5.6, "PaintGreen", "bd") for k in range(16)]
    B.slab(s, [(-10, top), (10, top), (3.4, top + 2.6), (-3.4, top + 2.6)], 0, .4, "BrickDark", back=True); s.box(-4.4, 4.4, -.2, 0, 5.6, 6.1, "Iron", "b"); s.box(-3.4, 3.4, -.24, 0, 7.0, 9.6, "Enamel", "b"); B.letters(s, "PIER 9", 0, -.3, 7.4, 1.8, "NeonAmber", w=1.0, gap=.34, tube=.08); [B.goose_lamp(s, x, -.02, 6.3, .8) for x in (-7, 7)]
    for x in (-2.4, 2.4): gate_lamp(s, x, 5.95)   # two big lamps over the gate
    for g in (-1, 1): B.letters(s, "9", g * 2.0, .262, 2.6, 1.7, "BldChina", w=1.0, gap=.3, t=.2); s.box(g * .05 - .03, g * .05 + .03, .2, .27, 0, 5.6, "Iron", "bd"); [s.box(*sorted((g * .1, g * 3.9)), .23, .27, z, z + .14, "BldCast", "b") for z in (.25, 4.9)]; s.box(g * .32 - .05, g * .32 + .05, .18, .27, 1.15, 1.45, "Iron", "b")
    for k in range(20): a = -3.96 + k * .4; B.poly(s, [(a, .02), (a + .2, .02), (a + .32, .22), (a + .12, .22)], .258, "BldGold")   # a striped foot, so that no truck backs into it
    for x in (-4.45, 4.45): B.turn(s, [(.15, 0), (.15, .75), (.11, .86), (0, .9)], "BldCast", (x, -.03, 0), 18); B.turn(s, [(.155, .45), (.155, .6)], "BldGold", (x, -.03, 0), 18)   # close to the wall: the rules know only the wall
    s.box(-6.9, -5.5, -.05, 0, 1.3, 2.7, "BldVitro", "b"); B.frame(s, -6.94, -5.46, 1.26, 2.74, .06, -.08, 0, "BldCast"); [B.letters(s, t, -6.2, -.06, z, .17, "BldChina", w=.1, gap=.42, t=.022) for t, z in (("SORROW", 2.4), ("FREIGHT", 2.14), ("LINES", 1.88), ("NO ENTRY", 1.5))]
    put(m, s, T())
    for sg in (-1, 1): m.face([(sg * 10, 0, top), (sg * 3.4, 0, top + 2.6), (sg * 3.4, D, top + 2.6), (sg * 10, D, top)][::sg], BK); s = M("side"); B.wall(s, -D / 2, D / 2, 0, top, [], "BrickDark"); put(m, s, T(sg * W / 2, D / 2, 0, 90 * sg))
    m.face([(-3.4, 0, top + 2.6), (3.4, 0, top + 2.6), (3.4, D, top + 2.6), (-3.4, D, top + 2.6)], BK)
    for sx in (-3, 3):                                   # harbour crane: portal, house, long jib over the roofs
        for sy in (-3, 3): m.bar((tx + sx, ty + sy, 0), (tx + sx * .7, ty + sy * .7, 17), .5, "PaintGreen")
        m.bar((tx + sx, ty - 3, 4), (tx + sx * .7, ty + 3 * .7, 17), .2, "PaintGreen"); m.bar((tx + sx, ty + 3, 4), (tx + sx * .7, ty - 3 * .7, 17), .2, "PaintGreen")
    m.box(tx - 3, tx + 3, ty - 3, ty + 3, 17, 17.8, "Iron"); m.box(tx - 2.2, tx + 2.2, ty - 2.4, ty + 3.4, 17.8, 22, "PaintGreen", "d"); m.box(tx - 2.4, tx + 2.4, ty - 2.6, ty + 3.6, 22, 22.3, "BldTar"); m.box(tx - 1.6, tx + 1.6, ty - 2.44, ty - 2.4, 19.4, 21.2, "BldWallLit", "b")
    a, b = (tx - 1.0, ty - 1, 22.3), (tx - 15.0, ty - 4.5, tz - .6)
    for o in (-.7, .7): m.bar((a[0], a[1] + o, a[2]), (b[0], b[1] + o * .3, b[2]), .26, "PaintGreen")
    for k in range(12): u, v = k / 12, (k + 1) / 12; p = lambda t, o: tuple(a[i] + (b[i] - a[i]) * t + (o * (1 - .7 * t) if i == 1 else 0) for i in range(3)); m.bar(p(u, -.7), p(v, .7), .12, "BldGalv"); m.bar(p(u, .7), p(v, -.7), .12, "BldGalv")
    m.bar((tx + 1.6, ty, 22.3), (tx + 1.6, ty, 30), .4, "PaintGreen"); [m.bar((tx + 1.6, ty, 30), (b[0], b[1], b[2]), .08, "Iron") for _ in (0,)]; m.bar((b[0], b[1], b[2]), (b[0], b[1], 14), .06, "Iron"); m.box(b[0] - .4, b[0] + .4, b[1] - .3, b[1] + .3, 13.2, 14, "BldRust"); B.ball(m, .4, (b[0], b[1], b[2] + .6), "TailGlow", 10, 6); B.ball(m, .3, (tx + 1.6, ty, 30.3), "BldShadeGlow", 10, 6)
    return B.done(m)


def rug_rack():
    """Three rugs hung out over a pipe: too high to climb, 1.2 m free below, so one slides."""
    m, r = M("SM_RugRack"), random.Random(3)
    for x in (-1.42, 1.42): m.tube([(x, 0, 0), (x, 0, 2.3)], .035, "Iron", 8); B.turn(m, [(.2, 0), (.2, .03), (.06, .07), (.05, .1)], "Iron", (x, 0, 0), 12); B.ball(m, .05, (x, 0, 2.32), "Brass", 8, 5)
    for z in (2.24, 1.22): m.tube([(-1.42, 0, z), (1.42, 0, z)], .03, "Iron", 8)
    for k, (c, e) in enumerate((("BldVelvet", "BldGold"), ("PaintGreen", "BldLinen"), ("BldHide", "BldVelvet"))):
        a, b = -1.33 + k * .9, -.47 + k * .9
        for sg in (-1, 1):
            lo = 1.24 + r.uniform(0, .14); y = sg * .045; w = lambda p, z0, z1, mat, o: m.face([(p[0], y + sg * o, z0), (p[1], y + sg * o, z0), (p[1], y + sg * o, z1), (p[0], y + sg * o, z1)][::-sg], mat); w((a, b), lo, 2.28, c, 0); w((a + .07, b - .07), lo + .07, 2.2, e, .003); w((a + .13, b - .13), lo + .13, 2.16, c, .006); w(((a + b) / 2 - .13, (a + b) / 2 + .13), lo + .3, 2.0, e, .009)
        m.face([(a, -.045, 2.28), (b, -.045, 2.28), (b, .045, 2.28), (a, .045, 2.28)], c)
    return B.done(m)


def models(plan):
    out = [rug_rack()]
    for kind, make in (("Bank", bank), ("Ferry", ferry), ("Power", power), ("Radio", radio), ("Pier", pier)): out.append(make(plan["TOPS"][kind], plan["TOWER"][kind.lower()]))
    return out
