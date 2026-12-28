"""Ground and interior surface textures (tileable, made from maths) and their materials.
Import this module to use the materials; the loader skips it. Rebuild the files:  Art/bl kit/_surfaces.py"""
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import numpy as np
from nr_mesh import MATS
from nr_textures import N, TILE, mix, save, ss

OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "textures")
TILE.update({"Road": 4.0, "RoadPaint": 4.0, "Cobble": 2.0, "Tile": 1.6, "Concrete": 3.0, "Paving": 3.0, "Roof": 2.0, "Wallpaper": 1.0})
MATS.update({
    "GndRoad": ("Road", (1, 1, 1), 1, 0, 0), "GndRoadPatch": ("Road", (.62, .63, .66), 1, 0, 0), "GndRoadPaint": ("RoadPaint", (1, 1, 1), 1, 0, 0),
    "GndCobble": ("Cobble", (1, 1, 1), 1, 0, 0), "GndTile": ("Tile", (1, 1, 1), 1, 0, 0), "GndWallpaper": ("Wallpaper", (1, 1, 1), 1, 0, 0),
    "GndConcrete": ("Concrete", (1, 1, 1), 1, 0, 0), "GndConcreteDark": ("Concrete", (.34, .36, .38), 1, 0, 0), "GndKerb": ("Paving", (.86, .92, 1.0), 1, 0, 0),
    "GndPaving": ("Paving", (1, 1, 1), 1, 0, 0), "GndPavingB": ("Paving", (.80, .81, .83), 1, 0, 0), "GndJoint": (None, (.012, .012, .013), .55, 0, 0),
    "GndRoof": ("Roof", (1, 1, 1), 1, 0, 0), "GndTar": (None, (.0065, .0068, .0078), .3, 0, 0), "GndFelt": ("Concrete", (.10, .105, .115), 1, 0, 0),
    "GndIron": (None, (.030, .031, .034), .46, .75, 0), "GndIronWorn": (None, (.095, .096, .10), .30, .9, 0), "GndRust": (None, (.055, .024, .012), .8, .15, 0),
    "GndBrickWet": ("Brick", (.46, .60, .68), 1, 0, 0), "GndBrickSlime": ("Brick", (.17, .50, .30), 1, 0, 0),
    "GndWater": (None, (.004, .006, .006), .05, 0, 0), "GndVoid": (None, (.0015, .0015, .002), .9, 0, 0),
})


def field(seed, power=1.8, lo=1, hi=N, stretch=(1, 1)):
    """Tiling noise with a uniform 0..1 spread, so a threshold is also a coverage."""
    f = np.fft.fft2(np.random.default_rng(seed).standard_normal((N, N)))
    ky, kx = np.meshgrid(np.fft.fftfreq(N) * N * stretch[0], np.fft.fftfreq(N) * N * stretch[1], indexing="ij")
    k = np.hypot(kx, ky)
    a = np.fft.ifft2(f * np.where((k < lo) | (k > hi), 0, 1 / np.maximum(k, .5) ** power)).real.ravel()
    out = np.empty(N * N)
    out[np.argsort(a)] = np.linspace(0, 1, N * N)
    return out.reshape(N, N)


def pools(seed, power=2.5, lo=2, hi=24, cover=.25, stretch=(1, 1)):
    """Water patches spread evenly over the tile, so repeats do not line up into stripes."""
    def stripe(f):
        w = (f > 1 - cover).astype(float)
        return blur(w, 40).std() + 2 * w.mean(0).std() + 2 * w.mean(1).std()
    return min((field(seed * 100 + i, power, lo, hi, stretch) for i in range(14)), key=stripe)


def blur(a, px):
    f = np.fft.fftfreq(N)
    g = np.exp(-2 * (np.pi * px * f) ** 2)
    return np.fft.ifft2(np.fft.fft2(a) * g[:, None] * g[None]).real


def line(f, level=.5):
    """Distance in pixels to a contour of f: even-width winding lines."""
    gy, gx = (np.roll(f, -1, 0) - np.roll(f, 1, 0)) / 2, (np.roll(f, -1, 1) - np.roll(f, 1, 1)) / 2
    return np.abs(f - level) / (blur(np.hypot(gx, gy), 2) + 1e-5)


def crack(seed, lo=1, hi=4, rag=.05, width=1.6, share=.4):
    """Long wandering cracks: a smooth contour with ragged detail, present on only part of the surface."""
    d = line(field(seed, 2.2, lo, hi) + rag * (field(seed + 500, 1.5, 8, 140) - .5), .5)
    return (1 - ss(.35, width, d)) * ss(1 - share, 1 - share + .1, field(seed + 600, 2.6, 1, 5))


def cells(n, seed, jitter=.8):
    """Rounded pebbles: distance to nearest and second nearest point (in cells) and an id per pebble."""
    r = np.random.default_rng(seed)
    p, ident = .5 + (r.random((n, n, 2)) - .5) * jitter, r.random((n, n))
    v, u = np.meshgrid(np.arange(N) * n / N, np.arange(N) * n / N, indexing="ij")
    iv, iu = v.astype(int), u.astype(int)
    a, b, c = np.full((N, N), 9.), np.full((N, N), 9.), np.zeros((N, N))
    for dy in (-1, 0, 1):
        for dx in (-1, 0, 1):
            y, x = (iv + dy) % n, (iu + dx) % n
            d = np.hypot(iv + dy + p[y, x, 0] - v, iu + dx + p[y, x, 1] - u)
            near = d < a
            b = np.where(near, a, np.minimum(b, d)); c = np.where(near, ident[y, x], c); a = np.where(near, d, a)
    return a, b, c


def uv():
    return np.meshgrid(np.arange(N) / N, np.arange(N) / N, indexing="ij")


def grey(v, tint=(1, 1, 1)):
    return np.asarray(tint) * v[..., None]


def road():
    v, _ = uv()
    grit, pebble = field(101, .3, 80, 512), field(102, 0, 130, 400)
    slow, mid, pool = field(103, 2.2, 1, 12), field(104, 1.6, 4, 60), pools(105, 2.4, 1.2, 26, .10, (.55, 1.3))
    # Wheel paths 1.5 m apart: they line up with both driving lanes of the 12 m wide street.
    rut = sum(np.exp(-((v - c) / .055) ** 2) for c in (.3125, .6875)) * (.55 + .45 * field(106, 1.2, 1, 300, (.06, 1)))
    oil = np.exp(-((v - .5) / .06) ** 2) * ss(.45, .95, field(107, 1.7, 3, 60))
    wet = ss(.84, 1.03, pool + .05 * rut + .05 * (mid - .5))       # standing water, long soft shore
    damp = ss(.0, 1.0, pool + .16 * rut + .25 * (mid - .5))      # the rest is a rain film, thicker in the hollows
    h = (.65 * grit + .65 * pebble ** 2) * (1 - .45 * rut)
    stone = ss(.86, .99, pebble) * (.35 + .65 * field(114, .9, 20, 400)) * (1 - .4 * rut)
    tone = .150 + .030 * (mid - .5) + .024 * (slow - .5) + .040 * (grit - .5) + .115 * stone - .016 * rut - .030 * oil
    tone = tone * (1 - .08 * damp - .08 * wet)
    seal = line(field(108, 2.6, 1, 3) + .035 * (field(113, 1.8, 6, 60) - .5), .62)
    tar = (1 - ss(3.6, 6.2, seal + 3.0 * (field(110, 1.4, 10, 90) - .5))) * ss(.56, .66, field(109, 2.6, 1, 4))
    fine = crack(111, 1, 5, .06, 1.6, .5) * (1 - tar)
    tone = tone * (1 - .5 * fine)
    col = grey(tone, (.97, 1.0, 1.07)) + grey(stone * .02 * (1 - wet), (1.2, 1.0, .7))
    col = mix(col, (.062, .064, .070), tar * .9)
    height = h * .34 * (1 - .55 * damp) * (1 - .93 * wet) * (1 - .7 * tar) + .13 * blur(tar, 2.6) - .35 * fine * (1 - wet)
    rough = .37 - .04 * rut + .10 * (grit - .5) - .11 * damp - .04 * oil + .05 * (mid - .5)
    rough = (rough * (1 - tar) + (.30 + .06 * mid) * tar) * (1 - wet) + .13 * wet
    return col, height, rough, dict(grit=grit, pebble=pebble, wet=wet, tar=tar, rut=rut, h=h)


def road_paint(col, height, rough, k):
    wear = .50 * field(120, 1.1, 3, 400) + .22 * field(121, 1.0, 10, 300, (.2, 1)) + .28 * k["grit"]
    paint = ss(.26, .44, wear) * (1 - .8 * k["tar"])
    tone = .50 + .10 * (field(122, 1.4, 2, 120) - .5) + .05 * (k["grit"] - .5)
    c = mix(col, grey(tone, (1.0, .965, .87)) * (1 - .22 * k["wet"])[..., None], paint * .93)
    return c, height * (1 - .35 * paint) + .10 * paint, rough * (1 - paint) + (.40 - .22 * k["wet"] + .1 * k["grit"]) * paint


COB = (8, 16)  # stones per texture tile: 0.25 x 0.125 m, running bond


def cobble():
    cols, rows = COB
    v, u = uv()
    wob = [(field(s, 1.9, 4, 60) - .5) * 9 for s in (130, 131)]
    y, x = v * rows + wob[0] * rows / N, u * cols + wob[1] * cols / N
    ri = np.floor(y).astype(int)
    x = x + (ri % 2) * .5
    ci = np.floor(x).astype(int)
    ri, ci = ri % rows, ci % cols
    r = np.random.default_rng(13)
    tone, tilt_a, tilt_b, warm = (r.random((rows, cols))[ri, ci] for _ in range(4))
    fx, fy = (x % 1 - .5) * N / cols, (y % 1 - .5) * N / rows      # pixels from the stone's centre
    hx, hy, rad = N / cols / 2 - 5, N / rows / 2 - 5, 13
    qx, qy = np.abs(fx) - hx + rad, np.abs(fy) - hy + rad
    d = rad - np.hypot(np.maximum(qx, 0), np.maximum(qy, 0)) - np.minimum(np.maximum(qx, qy), 0)   # inside distance to edge
    m = ss(-1.5, 3.0, d)
    dome = ss(0, 24, d) ** .7
    fine, mid, pool = field(132, .5, 60, 380), field(133, 1.6, 6, 120), pools(134, 2.6, 1.5, 14, .4)
    face = grey(.265 + .150 * (tone - .5) + .06 * (mid - .5) + .065 * (fine - .5), (1, 1, 1)) * mix((.95, 1.0, 1.06), (1.09, 1.0, .91), warm)
    face = face * (.72 + .28 * dome)[..., None]
    moss = ss(.62, .9, field(135, 1.8, 2, 40))
    joint = mix((.060, .058, .055), (.060, .078, .042), moss) * (.7 + .6 * fine)[..., None]
    wet = ss(.45, .85, pool)
    col = mix(joint, face, m) * (1 - .22 * wet)[..., None]
    h = m * (.8 + 1.7 * dome + .010 * (tilt_a - .5) * fx + .02 * (tilt_b - .5) * fy) + .14 * m * (mid - .5) + .10 * (fine - .5) * m + .1 * fine * (1 - m)
    rough = (.42 + .16 * (fine - .5) + .10 * (tone - .5)) * m + (.62 - .5 * wet) * (1 - m)
    return col, h, rough * (1 - .45 * wet) + .03


def tile():
    """Lobby floor: ivory and near-black marble octagons with small oxblood squares."""
    n = 4
    v, u = uv()
    y, x = v * n, u * n
    iy, ix = np.floor(y).astype(int), np.floor(x).astype(int)
    fx, fy = np.abs(x % 1 - .5), np.abs(y % 1 - .5)
    cut = .5 + .5 - .215                                          # corner cut of the octagon
    oct_d = np.minimum(.5 - np.maximum(fx, fy), (cut - fx - fy) / np.sqrt(2)) * N / n
    dot_d = (fx + fy - cut) / np.sqrt(2) * N / n
    dark = (ix + iy) % 2
    r = np.random.default_rng(21)
    shade = r.random((n, n))[iy, ix]
    vein = np.zeros((N, N))
    for s, lv, w in ((140, .5, 2.6), (141, .35, 1.6), (147, .6, 1.3)):
        q = line(field(s, 2.4, 1, 7, (1, .6)) + .05 * (field(s + 10, 1.6, 6, 120) - .5), lv)
        vein = np.maximum(vein, np.exp(-(q / w) ** 2) * ss(.30, .9, field(s + 20, 1.8, 2, 30)) + .30 * np.exp(-(q / (w * 5)) ** 2))
    cloud, fine = field(142, 1.9, 2, 80), field(143, .6, 60, 400)
    # Every slab is cut from another part of the block, so veins stop at the joints.
    half = (np.maximum(fx + fy - cut, 0) > 0).astype(int)
    qy, qx = (iy + half * (y % 1 > .5)) % n, (ix + half * (x % 1 > .5)) % n
    cy, cx = r.integers(0, N, (2, n, n))[0], r.integers(0, N, (n, n))
    gy, gx = np.meshgrid(np.arange(N), np.arange(N), indexing="ij")
    k = half * 97
    py, px = (gy + cy[qy, qx] + k) % N, (gx + cx[qy, qx] + k) % N
    vein, cloud = vein[py, px], cloud[py, px]
    ivory = grey(.56 + .10 * (cloud - .5) + .06 * (shade - .5), (1.0, .93, .80)) * (1 - .36 * vein)[..., None]
    nero = grey(.070 + .035 * (cloud - .5) + .014 * (shade - .5), (.92, 1.0, 1.12)) + grey(.24 * vein, (1.0, .95, .85))
    ox = grey(.20 + .05 * (cloud - .5), (1.0, .22, .19)) + grey(.10 * vein, (1, .8, .7))
    col = np.where(dark[..., None] == 1, nero, ivory)
    is_dot = dot_d > 0
    col = np.where(is_dot[..., None], ox, col)
    d = np.where(is_dot, dot_d, oct_d)
    m = ss(.6, 1.8, d)
    dirt = ss(.45, .95, field(144, 1.7, 2, 60))
    edge = 1 - .22 * (1 - ss(0, 14, d))                           # grime gathers along the joints
    col = col * (edge * (1 - .20 * dirt))[..., None]
    col = mix((.085, .078, .068), col, m)
    scuff = ss(.80, .97, field(145, 1.1, 8, 200, (.12, 1))) * .5 + ss(.84, .98, field(146, 1.1, 8, 200, (1, .15))) * .5
    rough = (.15 + .16 * dirt + .16 * scuff + .03 * fine) * m + .62 * (1 - m)
    h = m * .8 + .10 * (shade - .5) * m + .10 * (cloud - .5) * m
    return col, h, rough


def concrete():
    fine, grain, mid, slow = field(150, .5, 80, 420), field(151, .9, 20, 300), field(152, 1.6, 4, 60), field(153, 2.3, 1, 10)
    pore = ss(.988, .997, field(154, .8, 40, 160)) * ss(.2, .8, field(158, 1.8, 2, 20))
    split = crack(155, 1, 4, .06, 1.5, .28)
    stain = ss(.35, 1.0, field(157, 1.8, 1.5, 60))
    tone = .36 + .055 * (slow - .5) + .070 * (mid - .5) + .045 * (grain - .5) + .040 * (fine - .5)
    col = grey(tone * (1 - .22 * stain) * (1 - .45 * pore) * (1 - .5 * split), (1.0, .985, .945))
    h = .16 * grain + .10 * fine + .25 * mid - .6 * pore - .5 * split
    return col, h, .74 + .14 * (grain - .5) - .16 * stain + .1 * pore


def paving():
    """Pavement concrete in the rain: broom finish, soft wet areas, old gum and drips."""
    fine, broom = field(160, .5, 90, 420), field(161, .6, 60, 420, (1, .10))
    mid, slow, pool = field(162, 1.6, 4, 70), field(163, 2.2, 1, 10), pools(164, 2.4, 1.2, 30, .08)
    gum = np.zeros((N, N)); r = np.random.default_rng(16); v, u = uv()
    for _ in range(46):
        a, b, s = r.random(), r.random(), r.uniform(3.2, 7)
        d = np.hypot(((v - a + .5) % 1 - .5) * r.uniform(.8, 1.2), (u - b + .5) % 1 - .5) * N
        gum = np.maximum(gum, (1 - ss(s - 1.5, s + 1, d)) * r.uniform(.3, .9))
    split = crack(165, 1, 4, .05, 1.5, .22)
    damp, wet = ss(.0, 1.0, pool + .25 * (mid - .5)), ss(.87, 1.04, pool + .07 * (mid - .5))
    tone = .325 + .05 * (slow - .5) + .07 * (mid - .5) + .06 * (fine - .5) + .03 * (broom - .5)
    tone = tone * (1 - .12 * damp - .06 * wet) * (1 - .35 * gum) * (1 - .5 * split)
    col = grey(tone, (.985, .995, 1.0))
    h = (.22 * broom + .20 * fine) * (1 - .5 * damp) * (1 - .9 * wet) + .22 * gum * (1 - wet) - .5 * split
    rough = (.44 + .12 * (fine - .5) - .10 * damp - .1 * gum) * (1 - wet) + .22 * wet
    return col, h, rough


def roof():
    """Built-up roof: pea gravel bedded in tar, swept bare in places, with shallow water."""
    a, b, ident = cells(78, 17, .95)
    a2, b2, id2 = cells(140, 18, .95)
    edge, edge2 = (b - a), (b2 - a2)
    bare = field(170, 2.1, 1.5, 40)
    big = ss(.05, .20, edge) * (ident > .30 + .55 * ss(.62, .82, bare))
    small = ss(.05, .22, edge2) * (id2 > .42 + .5 * ss(.68, .88, bare)) * (1 - big)
    fine, mid, pool = field(171, .5, 90, 420), field(172, 1.7, 3, 60), pools(173, 2.6, 1.5, 14)
    wet = ss(.66, .90, pool)
    dome, dome2 = np.clip(1 - (a / .75) ** 2, 0, 1) * big, np.clip(1 - (a2 / .75) ** 2, 0, 1) * small
    stone = grey(.17 + .20 * ident ** 1.6 + .06 * (fine - .5), (1, 1, 1)) * mix((.90, 1.0, 1.10), (1.16, 1.0, .82), (ident * 7.3) % 1)
    peb = grey(.15 + .16 * id2 ** 1.4 + .06 * (fine - .5), (1, 1, 1)) * mix((.92, 1.0, 1.08), (1.14, 1.0, .84), (id2 * 5.7) % 1)
    tar = grey(.070 + .022 * (mid - .5) + .018 * (fine - .5), (.96, 1.0, 1.07))
    col = mix(mix(tar, peb * (.55 + .45 * dome2)[..., None], small), stone * (.5 + .5 * dome)[..., None], big)
    col = col * (.86 + .28 * (mid - .5) - .32 * wet)[..., None]
    h = (1.5 * dome + .30 * big + .8 * dome2 + .15 * small + .25 * mid + .06 * fine) * (1 - .97 * wet)
    rough = (.62 + .12 * (fine - .5)) * np.maximum(big, small) + (.36 + .14 * mid) * (1 - np.maximum(big, small))
    return col, h, rough * (1 - wet) + .07 * wet


def wallpaper():
    """Half-drop deco fans on slim stems, dull gold on blue-black, with age and damp."""
    v, u = uv()
    v = 1 - v                                                     # v up
    cols, rows = 4, 2
    x = u * cols
    ci = np.floor(x).astype(int)
    y = (v * rows + (ci % 2) * .5) % 1
    px, py = (x % 1 - .5) / cols, (y - .5) / rows                 # metres from the motif centre
    aa = 1.1 / N
    L = lambda d, w: 1 - ss(w - aa, w + aa, np.abs(d))
    F = lambda d: 1 - ss(-aa, aa, d)
    by = py + .055
    rr, an = np.hypot(px, by), np.arctan2(px, by)                 # fan rises from its base point
    fan, gold = np.abs(an) < 1.16, np.zeros((N, N))
    ribs = np.abs((an / (2.32 / 9) + 4.5) % 1 - .5) * (2.32 / 9) * rr      # distance to a rib's centre line
    petal_tip = .098 + .010 * np.cos((an / (2.32 / 9)) * 2 * np.pi)
    gold = np.maximum(gold, F(rr - petal_tip) * F(.034 - rr) * F(ribs - np.maximum(.0012, .30 * rr * (2.32 / 9))) * fan)
    gold = np.maximum(gold, L(rr - .1135, .0014) * fan)
    gold = np.maximum(gold, L(rr - .027, .0016) * fan)
    gold = np.maximum(gold, F(rr - .0165) * (by > -.001))
    beads = np.hypot(rr - .1205, ((an / (2.32 / 9) + 4.5) % 1 - .5) * (2.32 / 9) * rr)
    gold = np.maximum(gold, F(beads - .0030) * fan)
    # stem with leaf pairs and a teardrop, below the fan
    sy = by
    gold = np.maximum(gold, L(px, .0016) * (sy < 0) * (sy > -.17))
    for c, s in ((-.050, .034), (-.095, .026), (-.135, .018)):
        for sg in (-1, 1):
            qx, qy = (px * sg - s * .52), (sy - c - s * .42)
            lx, ly = qx * .78 + qy * .62, -qx * .62 + qy * .78
            gold = np.maximum(gold, F(np.abs(ly) - s * .20 * (1 - np.clip(np.abs(lx) / (s * .62), 0, 1) ** 2)) * (np.abs(lx) < s * .62) )
    gold = np.maximum(gold, F(np.hypot(px, (sy + .176) * .62) - .0052))
    pin = np.abs((u * cols * 1.0) % 1)
    pin = np.minimum(pin, 1 - pin) / cols                          # fine double stripe between the columns
    gold = np.maximum(gold, .75 * L(pin - .0032, .0008))
    fine, mid, slow = field(180, .5, 90, 420), field(181, 1.7, 3, 70), field(182, 2.2, 1, 8)
    fibre = field(183, .8, 30, 420, (1, .12))
    fade = ss(.10, .55, field(184, 1.4, 4, 220))                    # printed ink has rubbed thin in places
    base = mix((.075, .105, .125), (.095, .125, .140), mid) * (.92 + .10 * (fibre - .5) + .10 * (fine - .5))[..., None]
    ink = mix((.33, .25, .125), (.42, .325, .17), mid) * (.95 + .12 * (fine - .5))[..., None]
    g = gold * (.58 + .42 * fade)
    col = mix(base, ink, g)
    tide = field(185, 2.5, 1, 14)
    damp = ss(.70, .82, tide)
    ringed = np.exp(-(line(tide, .72) / 7) ** 2)
    col = col * (1 - .16 * damp - .16 * ringed + .10 * (slow - .5))[..., None] + grey(.016 * damp, (1.3, .9, .4))
    seam = np.minimum(u % .5, .5 - u % .5) * N                      # paper drops are half a metre wide
    s = 1 - ss(.4, 1.6, seam)
    col = col * (1 - .35 * s)[..., None]
    h = .10 * fibre + .06 * fine + .22 * g + .5 * blur(mid, 6) - .5 * s
    return col, h, .66 - .20 * g + .08 * (fine - .5) - .10 * damp


def build(out=OUT, only=None):
    want = lambda n: only is None or n in only
    if want("Road") or want("RoadPaint"):
        c, h, r, k = road()
        save(out, "Road", c, h, r, 1.1)
        save(out, "RoadPaint", *road_paint(c, h, r, k), 1.1)
    for n, f, depth in (("Cobble", cobble, 1.0), ("Tile", tile, .9), ("Concrete", concrete, .9), ("Paving", paving, .65), ("Roof", roof, 1.5), ("Wallpaper", wallpaper, .8)):
        if want(n):
            save(out, n, *f(), depth)


def seams():
    """Worst jump over each border, against the typical jump inside. 1.0 means the border cannot be told apart."""
    from PIL import Image
    for n in ("Road", "RoadPaint", "Cobble", "Tile", "Concrete", "Paving", "Roof", "Wallpaper"):
        row = []
        for s in "CNR":
            a = np.asarray(Image.open(f"{OUT}/T_{n}_{s}.png")).astype(float).reshape(N, N, -1)
            assert a.shape[:2] == (1024, 1024)
            for ax in (0, 1):
                d = np.abs(np.diff(a, axis=ax)).mean(axis=(1 - ax, 2))
                e = np.abs(a.take(0, ax) - a.take(-1, ax)).mean()
                row.append(f"{s}{'vu'[ax]} {e:5.2f}/{d.mean():5.2f}/{d.max():5.2f}")
        print(f"{n:10} border/mean/max  " + "  ".join(row))


if not os.path.exists(f"{OUT}/T_Wallpaper_R.png") and __name__ != "__main__":
    build()


def _crop(spec):
    """Preview only: "Crop:SM_Intersection:76:76:20" shows the part of an asset within 2 m of (7.6, 7.6)."""
    import bmesh
    import bpy
    from kit import ground as G
    name, x, y, rad = spec.split(":")[1:5]
    x, y, rad = float(x) / 10, float(y) / 10, float(rad) / 10   # decimetres, because names cannot hold dots
    o = {"SM_Intersection": G.intersection, "SM_Street_Crossing": lambda: G.street("SM_Street_Crossing", crossing=True, seed=4), "SM_Street_12m": lambda: G.street("SM_Street_12m"),
         "SM_Street_12m_Access": lambda: G.street("SM_Street_12m_Access", access=True, seed=2), "SM_Alley_6m": G.alley, "SM_Sewer_6m": G.sewer, "SM_Sewer_Shaft_6m": lambda: G.sewer("SM_Sewer_Shaft_6m", True, 6)}[name]()
    b = bmesh.new(); b.from_mesh(o.data)
    cuts = [((x, y, 0), (0, -1, 0)), ((x, 0, 0), (-1, 0, 0))] if name.startswith("SM_Sewer") else [((x + i * rad, y + j * rad, 0), (i, j, 0)) for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1))]
    for co, no in cuts:   # a sewer is cut open along its side instead
        bmesh.ops.bisect_plane(b, geom=b.verts[:] + b.edges[:] + b.faces[:], plane_co=co, plane_no=no, clear_outer=True)
    b.to_mesh(o.data); b.free()
    o.name = spec
    return o


def _entry(which):
    """Preview only: EntryHatch or EntryManhole, the two ways down, put together at their stated positions."""
    import math
    import bpy
    from kit import ground as G
    root = bpy.data.objects.new(which, None)
    bpy.context.scene.collection.objects.link(root)
    if which == "EntryHatch":
        parts = [(_crop("Crop:SM_Street_12m_Access:-15:86:18"), (0, 0, 0), (0, 0, 0)), (G.hatch(), (-1.5, 9.42, .165), (0, 0, 0)),
                 (G.leaf(-1), (-2.26, 9.42, .175), (0, math.radians(-104), 0)), (G.leaf(1), (-.74, 9.42, .175), (0, 0, 0))]
    else:
        parts = [(_crop("Crop:SM_Street_12m_Access:20:-20:11"), (0, 0, 0), (0, 0, 0)), (G.manhole_cover(), (2.62, -1.72, .125), (math.radians(4), math.radians(5), .6))]
    for o, at, rot in parts:
        o.location, o.rotation_euler, o.parent = at, rot, root
    return root


def _tunnel():
    """Preview only: three sewer pieces in a row, lit from inside."""
    import bpy
    from kit import ground as G
    root = bpy.data.objects.new("Tunnel", None)
    bpy.context.scene.collection.objects.link(root)
    a, b = G.sewer(), G.sewer("SM_Sewer_Shaft_6m", True, 6)
    c = a.copy(); bpy.context.scene.collection.objects.link(c)
    for o, x in ((a, -6), (b, 0), (c, 6)):
        o.location.x, o.parent = x, root
    for x, y, z, e, col in ((0, -1.25, 3.7, 60, (.5, .68, 1)), (-4.2, 1.2, 2.0, 55, (1, .56, .24)), (4.6, -1.2, 2.0, 55, (1, .56, .24)), (8.6, .4, 2.0, 40, (1, .56, .24))):
        d = bpy.data.lights.new("l", "POINT"); d.energy, d.color, d.shadow_soft_size = e, col, .12
        o = bpy.data.objects.new("l", d); bpy.context.scene.collection.objects.link(o); o.location, o.parent = (x, y, z), root
    return root


def _scene():
    """Preview only: junction, streets, alley and lamps assembled by night."""
    import math
    import bpy
    from kit import ground as G
    import nr_kit
    root = bpy.data.objects.new("Assembly", None)
    bpy.context.scene.collection.objects.link(root)
    def put(o, x=0, y=0, z=0, r=0, copy=True):
        o = o.copy() if copy else o
        if o.name not in bpy.context.scene.collection.objects:
            bpy.context.scene.collection.objects.link(o)
        o.location, o.rotation_euler, o.parent = (x, y, z), (0, 0, math.radians(r)), root
    st, cr, ac, lamp = G.street("SM_Street_12m"), G.street("SM_Street_Crossing", crossing=True, seed=4), G.street("SM_Street_12m_Access", access=True, seed=2), nr_kit.lamp()
    put(G.intersection(), copy=False)
    for k in (0, 1):
        put(st, 16.22 + 12 * k); put(st, 0, 16.22 + 12 * k, 0, 90); put(st, -40.22 + 12 * k)
    put(cr, -16.22, copy=False); put(ac, 0, -16.22, 0, 90, copy=False)
    hx, hy, _ = (0, 0, 0)
    a, m = G.alley(), G.alley("SM_Alley_Mouth_1m", 1.0, True, 4)
    put(m, 12, 10.72, .165, 90, copy=False); put(a, 12, 14.22, .165, 90, copy=False)
    for x, y in ((-6.9, -12), (6.9, 12), (-12, 6.9), (12, -6.9), (-24, -6.9), (-24, 6.9), (24, 6.9), (-6.9, 24)):
        put(lamp, x, y, .165)
        d = bpy.data.lights.new("l", "POINT"); d.energy, d.color, d.shadow_soft_size = 420, (1, .56, .24), .2
        o = bpy.data.objects.new("l", d); bpy.context.scene.collection.objects.link(o); o.location, o.parent = (x, y, 4.4), root
    for o in (st, a, lamp):
        bpy.data.objects.remove(o)
    return root


def assets():
    """Flat swatches for looking at each surface: Art/bl preview.py _surfaces Swatch_Road out.png"""
    from nr_mesh import Mesh
    out = []
    for n in ("Road", "RoadPaint", "Cobble", "Tile", "Concrete", "Paving", "Roof", "Wallpaper"):
        m, s = Mesh("Swatch_" + n), TILE[n] * 1.0
        if n == "Wallpaper":
            m.face([(-s, 0, 0), (s, 0, 0), (s, 0, 2 * s), (-s, 0, 2 * s)], "GndWallpaper")
        else:
            m.face([(-s, -s, 0), (s, -s, 0), (s, s, 0), (-s, s, 0)], "Gnd" + n)
        out.append(m.finish())
    out += [_crop(a) for a in sys.argv if a.startswith("Crop:")]
    out += [_entry(a) for a in sys.argv if a in ("EntryHatch", "EntryManhole")]
    return out + ([_tunnel()] if "Tunnel" in sys.argv else []) + ([_scene()] if "Assembly" in sys.argv else [])


if __name__ == "__main__":
    build(only=sys.argv[1:] or None)
    seams()
