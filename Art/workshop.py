"""The things on and above the workbench and on the kit shelves of the garage, for eyes that stand right before them.
Same places and outer sizes as the plain blocks they take the place of; Art/hideout.py puts them there. B is Art/kit/buildings.py."""
import math


def tools(B):
    """The twelve tools of the board. Each hangs from (0, 0, 0), drawn facing -y, its back on the board."""
    T, put, M = B.T, B.put, B.Mesh; out = []; Y = -.022
    def new(peg=.0): s = M("tool"); s.tube([(0, 0, peg), (0, -.045, peg + .006)], .004, "Iron", 6); out.append(s); return s
    def arc(cx, cz, r, a, b, n=8): return [(cx + r * math.cos(math.radians(a + (b - a) * k / n)), cz + r * math.sin(math.radians(a + (b - a) * k / n))) for k in range(n + 1)]
    across = lambda x, z, y=Y: T(x, y, z, 0, 0, 90)                       # a lathe along x
    down = lambda x, z, y=Y: T(x, y, z, 0, 180)                           # a lathe that grows downwards
    outward = lambda x, z, y=0: T(x, y, z, 0, 90)                         # a lathe that grows towards the eye
    def ring(s, x, z, R, r, mat): B.turn(s, [(R + r * math.cos(math.tau * k / 8), r * math.sin(math.tau * k / 8)) for k in range(9)], mat, n=18, M=outward(x, z, Y), top=False)
    def shaft(s, z0, z1, mat="BldHide", fat=.0165): L = z0 - z1; B.turn(s, [(.0095, 0), (.011, L * .1), (.0105, L * .45), (fat, L * .7), (fat * .95, L * .93), (fat * .7, L), (0, L)], mat, n=12, M=down(0, z0))
    # claw hammer and ball hammer
    for ball in (0, 1):
        s = new(-.045); shaft(s, -.02, -.38 + .05 * ball)
        B.turn(s, [(.0165, 0), (.018, .004), (.018, .02), (.012, .027), (.0115, .045), (.0145, .055), (.0145, .085)], "BldGalv", n=14, M=across(-.07, -.02))
        if ball: B.turn(s, [(.0105, .0), (.0105, .012), (.017, .02), (.0195, .034), (.016, .048), (.008, .055), (0, .057)], "BldGalv", n=14, M=across(.012, -.02))
        else: B.slab(s, [(.012, -.006), (.04, -.002), (.066, -.014), (.09, -.045), (.082, -.047), (.058, -.03), (.036, -.028), (.012, -.034)], Y - .013, Y + .013, "BldGalv", back=True)
    # the big adjustable wrench
    s = new(-.012); B.slab(s, [(-.012, -.02), (-.02, -.06), (-.013, -.12), (-.011, -.30), (-.019, -.335), (-.036, -.36), (-.043, -.41), (-.030, -.44), (-.022, -.40), (.004, -.392), (.016, -.372), (.040, -.372), (.032, -.345), (.018, -.325), (.012, -.30), (.013, -.12), (.02, -.06), (.012, -.02)], Y - .008, Y + .008, "BldGalv", back=True)
    B.slab(s, [(.010, -.396), (.038, -.380), (.041, -.40), (.030, -.436), (.012, -.428)], Y - .0065, Y + .0065, "Chrome", back=True); B.turn(s, [(.009, 0), (.0095, .003), (.0095, .017), (.009, .02)], "Brass", n=10, M=across(.0, -.357, Y - .004))
    # three spanners, a ring at one end and a fork at the other
    for L, k in ((.36, 1.0), (.30, .84), (.24, .68)):
        s = new(-.004); R = .021 * k; ring(s, 0, -R, R, .0062 * k, "Chrome")
        B.slab(s, [(-.0085 * k, -2 * R), (-.0065 * k, -L * .5), (-.009 * k, -L + .055 * k), (.009 * k, -L + .055 * k), (.0065 * k, -L * .5), (.0085 * k, -2 * R)], Y - .0045, Y + .0045, "Chrome", back=True)
        c = -L + .034 * k; B.slab(s, arc(0, c, .027 * k, 158, 22, 8) + [(.031 * k, c - .022 * k), (.016 * k, c - .030 * k), (.0125 * k, c - .004 * k), (0, c + .004 * k), (-.0125 * k, c - .004 * k), (-.016 * k, c - .030 * k), (-.031 * k, c - .022 * k)], Y - .0065, Y + .0065, "Chrome", back=True)
    # pliers, red handles down
    s = new(-.018)
    for e in (-1, 1):
        B.slab(s, [(e * .001, -.005), (e * .011, -.012), (e * .017, -.045), (e * .012, -.072), (-e * .012, -.085), (-e * .008, -.062), (e * .001, -.045)], Y - .004 - .003 * e, Y + .005 - .003 * e, "BldGalv", back=True)
        s.tube([(e * .010, Y, -.078), (e * .024, Y, -.115), (e * .027, Y, -.16), (e * .019, Y, -.225)], .0075, "PaintRed", 8); B.ball(s, .0085, (e * .019, Y, -.226), "PaintRed", 8, 5)
    B.turn(s, [(.0095, 0), (.0085, .010), (0, .0115)], "Iron", n=10, M=outward(0, -.070, Y))
    # two screwdrivers, handles up
    for L, mat in ((.30, "PaintRed"), (.23, "BldWalnut")):
        s = new(-.008); g = .11 if L > .25 else .092; B.turn(s, [(0, 0), (.011, .003), (.016, .014), (.0165, g * .62), (.0115, g * .80), (.0135, g * .92), (.012, g)], mat, n=12, M=down(0, -.004)); B.turn(s, [(.0095, 0), (.0095, .012), (.0048, .016), (.0045, L - g - .03)], "Chrome", n=8, M=down(0, -.004 - g))
        for a in range(6): c, d = math.cos(a * math.tau / 6) * .0162, math.sin(a * math.tau / 6) * .0162; s.tube([(c, Y + d, -.022), (c, Y + d, -.004 - g * .6)], .0022, mat, 5)
        z = -.004 - L + .014; B.slab(s, [(-.0045, z + .016), (-.0068, z), (-.0062, z - .012), (.0062, z - .012), (.0068, z), (.0045, z + .016)], Y - .0016, Y + .0016, "Chrome", back=True)
    # hacksaw, hung by its bow
    s = new(-.012); s.tube([(-.055, Y, -.335), (-.055, Y, -.03), (-.045, Y, -.012), (.030, Y, -.012), (.045, Y, -.03), (.045, Y, -.05)], .0055, "BldGalv", 8); s.box(.040, .053, Y - .0012, Y + .0012, -.325, -.045, "Chrome", ""); [B.ball(s, .0075, (.046, Y, z), "Brass", 8, 5) for z in (-.05, -.322)]
    B.slab(s, [(-.062, -.325), (.058, -.325), (.060, -.345), (.040, -.352), (.034, -.40), (.044, -.442), (.018, -.452), (-.018, -.40), (-.030, -.356), (-.060, -.345)], Y - .011, Y + .011, "BldCast", back=True)
    # wooden mallet and file
    s = new(-.045); shaft(s, -.05, -.36, "BldHide", .0155); B.rbox(s, -.062, .062, -.052, -.002, -.078, -.006, .007, "BldHide"); [s.box(x, x + .006, -.0535, -.0005, -.079, -.0045, "BldGalv", "") for x in (-.052, .046)]
    s = new(-.008); B.turn(s, [(0, 0), (.010, .003), (.0165, .02), (.015, .06), (.011, .09), (.009, .10)], "BldHide", n=12, M=down(0, -.004)); B.turn(s, [(.0098, 0), (.0098, .014)], "Brass", n=12, M=down(0, -.095)); B.slab(s, [(-.004, -.105), (-.013, -.135), (-.013, -.345), (-.009, -.352), (.009, -.352), (.013, -.345), (.013, -.135), (.004, -.105)], Y - .0035, Y + .0035, "BldGalv", back=True)
    order = [2, 0, 3, 6, 4, 9, 5, 7, 1, 8, 10, 11]; return [out[k] for k in order]


def vice(B, m, x, y, z):
    """Bench vice: x its middle, y its front, z the top of the bench. 36 cm wide, 42 deep, 20 high, as the solid thing in the plan."""
    T, G = B.T, "BldCast"
    B.turn(m, [(.125, 0), (.125, .014), (.105, .022), (.082, .030), (.078, .045), (0, .045)], G, (x, y + .29, z), 20)
    for a in (45, 135, 225, 315): B.turn(m, [(.013, 0), (.013, .008), (0, .009)], "BldGalv", (x + .108 * math.cos(math.radians(a)), y + .29 + .108 * math.sin(math.radians(a)), z + .014), 6)
    s = B.Mesh("v")                                                       # the fixed half, seen from the side
    B.slab(s, [(-.19, .040), (-.40, .050), (-.40, .115), (-.385, .138), (-.32, .142), (-.27, .122), (-.245, .128), (-.236, .160), (-.196, .160), (-.19, .120)], -.052, .052, G, back=True); B.put(m, s, T(x, y, z, -90))
    B.rbox(m, x - .070, x + .070, y + .30, y + .40, z + .128, z + .152, .008, G)   # the little anvil behind
    B.rbox(m, x - .092, x + .092, y + .188, y + .238, z + .110, z + .192, .008, G); B.rbox(m, x - .088, x + .088, y + .176, y + .189, z + .150, z + .197, .002, "BldGalv")
    B.rbox(m, x - .032, x + .032, y + .055, y + .20, z + .058, z + .108, .006, "BldGalv")                                                                         # the slide
    s = B.Mesh("w"); B.slab(s, [(-.052, .046), (-.052, .100), (-.082, .132), (-.086, .190), (-.128, .190), (-.130, .118), (-.112, .046)], -.046, .046, G, back=True); B.put(m, s, T(x, y, z, -90))
    B.rbox(m, x - .092, x + .092, y + .084, y + .132, z + .124, z + .192, .008, G); B.rbox(m, x - .088, x + .088, y + .131, y + .143, z + .150, z + .197, .002, "BldGalv")
    B.turn(m, [(.015, 0), (.021, .004), (.021, .034), (.0135, .040), (.0135, .075)], "Chrome", n=14, M=T(x, y + .058, z + .082, 0, 90) @ T(0, 0, -.015)); m.tube([(x - .105, y + .026, z + .050), (x + .095, y + .026, z + .118)], .0065, "Chrome", 8)
    for a, b in ((-.105, .050), (.095, .118)): B.ball(m, .0115, (x + a, y + .026, z + b), "Chrome", 10, 6)


def outline(B, m, tool, at, y, gap=.008, wide=.0045, cell=.004):
    """The painted line around a tool on its board, so that one sees which is missing. at: where the tool hangs; y: just before the board."""
    import numpy as np
    P = [at @ B.Vector(p) for p in tool.v]; x0, z0 = min(p.x for p in P) - .03, min(p.z for p in P) - .03; nx, nz = (int((max(q) + .03 - o) / cell) + 1 for q, o in (([p.x for p in P], x0), ([p.z for p in P], z0)))
    gx, gz = np.meshgrid(x0 + np.arange(nx) * cell, z0 + np.arange(nz) * cell, indexing="ij"); far = np.full((nx, nz), 9.)
    for f in tool.f:                                                      # how far each point of the board is from the tool, seen from the front
        q = [(P[i].x, P[i].z) for i in f]; inside = np.zeros((nx, nz), bool)
        for (ax, az), (bx, bz) in zip(q, q[1:] + q[:1]):
            L = (bx - ax) ** 2 + (bz - az) ** 2; t = np.clip(((gx - ax) * (bx - ax) + (gz - az) * (bz - az)) / max(L, 1e-12), 0, 1); far = np.minimum(far, np.hypot(gx - ax - t * (bx - ax), gz - az - t * (bz - az)))
            if abs(bz - az) > 1e-9: inside ^= ((az > gz) != (bz > gz)) & (gx < (bx - ax) * (gz - az) / (bz - az) + ax)
        far[inside] = 0
    d = far - gap; s = B.Mesh("line")
    for i in range(nx - 1):
        for k in range(nz - 1):
            c = [(i, k), (i + 1, k), (i + 1, k + 1), (i, k + 1)]; v = [d[p] for p in c]; cut = []
            for a in range(4):
                b = (a + 1) % 4
                if (v[a] < 0) != (v[b] < 0): u = v[a] / (v[a] - v[b]); cut.append((x0 + (c[a][0] + u * (c[b][0] - c[a][0])) * cell, z0 + (c[a][1] + u * (c[b][1] - c[a][1])) * cell))
            for (ax, az), (bx, bz) in zip(cut[::2], cut[1::2]):
                L = math.hypot(bx - ax, bz - az)
                if L < 1e-5: continue
                ux, uz = (bx - ax) / L * wide / 2, (bz - az) / L * wide / 2; ax, az, bx, bz = ax - ux * .4, az - uz * .4, bx + ux * .4, bz + uz * .4
                s.face([(ax + uz, y, az - ux), (bx + uz, y, bz - ux), (bx - uz, y, bz + ux), (ax - uz, y, az + ux)], "BldSashCream")
    B.put(m, s, B.T())


def mat(B, m, x0, x1, y0, y1, z):
    """The mat the guns are taken apart on: green cloth with a sewn leather edge."""
    B.rbox(m, x0, x1, y0, y1, z, z + .005, .002, "BldHide"); m.box(x0 + .016, x1 - .016, y0 + .016, y1 - .016, z + .003, z + .0062, "BldFelt", "d")
    n = 46
    for k in range(n):
        x = x0 + .02 + (x1 - x0 - .04) * k / n
        for y in (y0 + .008, y1 - .008): m.box(x, x + .012, y - .0009, y + .0009, z + .0048, z + .0058, "BldSashCream", "d")


def desk(B, m, h):
    """What lies and stands around the mat: oil that ran out over the years, a chest of small drawers, the lamp on its arm, an oil can, screws in a tin, a brush."""
    T = B.T; import random; r = random.Random(11)
    def blot(x, y, R, mat="BldSash", z=.0009, n=40, wild=.22):
        a = [r.uniform(0, math.tau) for _ in range(4)]; m.face([(x + R * (1 + wild * sum(math.sin((j + 2) * t + a[j]) for j in range(4)) / 2) * math.cos(t), y + R * .8 * (1 + wild * sum(math.cos((j + 2) * t + a[j]) for j in range(4)) / 2) * math.sin(t), h + z) for t in [math.tau * k / n for k in range(n)]], mat)
    for x, y, R in ((2.10, 11.10, .062), (2.02, 11.24, .026), (2.16, 11.27, .014), (3.44, 11.08, .045), (3.52, 10.99, .018), (3.47, 11.22, .010), (1.36, 11.05, .05), (2.62, 10.915, .012), (4.42, 11.05, .055), (3.95, 11.02, .03)): blot(x, y, R * 1.25, "BldBake", .0006, wild=.10); blot(x, y, R, wild=.12)
    for x, y, R in ((3.60, 11.12, .034), (1.98, 11.02, .038)):            # rings of a cup and of the can
        for k in range(26): a, b = math.tau * k / 30, math.tau * (k + 1) / 30; m.face([(x + q * math.cos(t), y + q * math.sin(t), h + .0011) for q, t in ((R, a), (R + .003, a), (R + .003, b), (R, b))], "BldBake")
    # chest of eighteen small drawers
    x0, x1, y0, y1, H = 2.12, 3.30, 11.49, 11.65, .235; B.rbox(m, x0, x1, y0 + .01, y1, h, h + H, .004, "BldWalnut"); m.box(x0 - .008, x1 + .008, y0, y1, h + H, h + H + .012, "BldWalnut"); m.box(x0 - .006, x1 + .006, y0 + .002, y1, h, h + .014, "BldWalnut")
    for i in range(6):
        for k in range(3):
            w, g = (x1 - x0 - .02) / 6, (H - .03) / 3; a, b = x0 + .01 + i * w + .005, h + .02 + k * g; out = .012 if (i, k) == (4, 1) else 0; B.rbox(m, a, a + w - .010, y0 + .001 - out, y0 + .02, b, b + g - .008, .002, "BldOak")
            B.turn(m, [(.004, 0), (.004, .006), (.0085, .010), (.0085, .015), (0, .018)], "Brass", n=10, M=T(a + w / 2 - .005, y0 + .001 - out, b + g * .36, 0, 90)); m.box(a + w * .22, a + w * .72, y0 - .0005 - out, y0 + .002, b + g * .56, b + g * .78, "Paper", "b"); m.box(a + w * .30, a + w * (.5 + .16 * r.random()), y0 - .001 - out, y0, b + g * .64, b + g * .68, "BldInk", "b")
    # lamp: a foot at the back edge, two arms with springs, a green shade over the mat
    foot, elbow, head = (3.42, 11.56), (3.60, 11.50, h + .46), (3.02, 11.30, h + .60)
    B.turn(m, [(.07, 0), (.07, .012), (.055, .022), (.02, .030), (.014, .06), (0, .06)], "BldCast", (*foot, h), 24)
    for d in (-.011, .011): m.tube([(foot[0] + d, foot[1] - d, h + .055), (elbow[0] + d, elbow[1] - d, elbow[2])], .0052, "Chrome", 8); m.tube([(elbow[0], elbow[1] + d, elbow[2] + d), (head[0], head[1] + d, head[2] + d + .03)], .0052, "Chrome", 8)
    B.ball(m, .021, elbow, "BldCast", 14, 8); B.ball(m, .017, (head[0], head[1], head[2] + .03), "BldCast", 14, 8); B.turn(m, [(.006, 0), (.016, .003), (.016, .012), (0, .014)], "Brass", n=12, M=T(elbow[0], elbow[1] - .02, elbow[2], 0, 90))
    for k in range(2):
        a, b = B.Vector((foot[0], foot[1], h + .09 + k * .02)), B.Vector((foot[0] + .07, foot[1] - .024, h + .23)); m.tube([tuple(a + (b - a) * (i / 40) + B.Vector((math.cos(i * 1.9) * .006, math.sin(i * 1.9) * .006, 0))) for i in range(41)], .0013, "BldGalv", 4)
    s = B.Mesh("shade"); B.turn(s, [(.096, 0), (.099, .004), (.093, .018), (.070, .062), (.036, .094), (.026, .122), (.022, .130), (0, .131)], "BldCast", n=30, top=False); B.turn(s, [(.030, .088), (.066, .058), (.090, .014), (.095, .001)], "BldChina", n=30, top=False); B.ball(s, .026, (0, 0, .038), "BldBulb", 14, 8); B.put(m, s, T(head[0], head[1], head[2] - .10, 0, 14, 0))
    m.tube([(foot[0], foot[1] + .06, h + .012), (foot[0] + .05, 11.66, h + .006), (foot[0] + .30, 11.67, h + .006), (foot[0] + .32, 11.69, h + .25)], .003, "BldVitro", 6)
    # oil can with a long spout, a tin of screws, a brass brush, a rag
    x, y = 2.07, 11.20; B.turn(m, [(.036, 0), (.037, .003), (.037, .040), (.030, .054), (.012, .062), (.010, .072), (.0065, .075), (0, .075)], "BldTin", (x, y, h), 24); m.tube([(x, y, h + .070), (x + .012, y - .012, h + .105), (x + .050, y - .050, h + .165)], .0032, "Brass", 8)
    x, y = 3.46, 11.33; B.turn(m, [(.040, 0), (.041, .002), (.041, .018), (.039, .018), (.038, .004), (0, .004)], "BldGalv", (x, y, h), 26)
    for k in range(17): a, R = r.uniform(0, math.tau), .031 * r.random() ** .5; q = B.Mesh("screw"); B.turn(q, [(.0038, 0), (.0038, .002), (.0016, .0024), (.0014, .013), (0, .014)], "Brass" if k % 3 else "Chrome", n=8); B.put(m, q, T(x + R * math.cos(a), y + R * math.sin(a), h + .006 + .003 * (k % 3), r.uniform(0, 360), r.choice((78, 90, 102))))
    q = B.Mesh("brush"); B.rbox(q, -.085, .02, -.007, .007, 0, .010, .003, "BldOak"); B.rbox(q, .02, .085, -.0085, .0085, .002, .012, .003, "BldOak")
    for i in range(12):
        for k in (-1, 0, 1): q.tube([(.025 + i * .005, k * .005, .003), (.026 + i * .005, k * .0058, -.010)], .0014, "Brass", 4)
    B.put(m, q, T(3.52, 11.17, h + .011, 68))


def toolbox(B, m, x0, x1, y0, y1, z):
    """Red steel box with a sloping lid, 22 cm high and its handle above."""
    P = "PaintRed"; xm = (x0 + x1) / 2; yl = y1 - y0
    B.rbox(m, x0 + .004, x1 - .004, y0 + .004, y1 - .004, z + .006, z + .135, .006, P); m.box(x0, x1, y0, y1, z, z + .012, P, "d"); m.box(x0 + .008, x1 - .008, y0 + .008, y1 - .008, z + .130, z + .140, "Iron", "")
    s = B.Mesh("lid"); B.slab(s, [(0, .138), (yl, .138), (yl, .160), (yl - .075, .215), (yl - .085, .22), (.085, .22), (.075, .215), (0, .160)], 0, x1 - x0, P, back=True); B.put(m, s, B.T(x1, y0, z, 90) @ B.T(0, 0, 0))
    for e in (x0 + .012, x1 - .030): B.rbox(m, e, e + .018, y0 - .003, y0 + .01, z + .012, z + .128, .002, "BldGalv")
    for x in (x0 + .13, x1 - .13):                                       # two catches
        B.rbox(m, x - .017, x + .017, y0 - .007, y0 + .004, z + .098, z + .150, .002, "Chrome"); m.tube([(x - .012, y0 - .011, z + .112), (x + .012, y0 - .011, z + .112)], .0042, "Chrome", 6); B.rbox(m, x - .012, x + .012, y0 - .005, y0 + .004, z + .152, z + .168, .002, "Chrome")
    m.box(xm - .05, xm + .05, y0 - .002, y0 + .002, z + .062, z + .092, "Brass", "b")
    for x in (xm - .105, xm + .105): B.rbox(m, x - .014, x + .014, y0 + yl / 2 - .02, y0 + yl / 2 + .02, z + .217, z + .230, .003, "Chrome")
    y = y0 + yl / 2; m.tube([(xm - .105, y, z + .226), (xm - .105, y, z + .268), (xm - .088, y, z + .284), (xm + .088, y, z + .284), (xm + .105, y, z + .268), (xm + .105, y, z + .226)], .0055, "Chrome", 8); m.tube([(xm - .070, y, z + .284), (xm - .062, y, z + .284), (xm + .062, y, z + .284), (xm + .070, y, z + .284)], .0115, "BldWalnut", 10)


def pistol(B):
    """The gun on the green cloth, lying on its side: drawn facing -y, 40 cm long, muzzle to -x."""
    s = B.Mesh("gun"); I, Y = "Iron", .015
    B.slab(s, [(-.20, .052), (-.20, .080), (-.194, .084), (.030, .084), (.044, .078), (.048, .052)], -Y, Y, I, back=True); B.slab(s, [(-.135, .030), (-.135, .052), (.052, .052), (.062, .060), (.070, .056), (.058, .036), (.040, .022), (-.020, .022)], -Y * .8, Y * .8, "BldGalv", back=True)
    B.slab(s, [(-.002, .024), (.044, .026), (.056, .034), (.098, -.082), (.090, -.094), (.046, -.094), (.040, -.086)], -Y * .8, Y * .8, I, back=True)
    for e in (-1, 1): B.slab(s, [(.008, .012), (.046, .016), (.080, -.072), (.050, -.078), (.040, -.064)], e * .018 - .004, e * .018 + .004, "BldWalnut", back=True); B.ball(s, .0045, (.030, e * .022, .002), "Brass", 8, 4); B.ball(s, .0045, (.058, e * .022, -.062), "Brass", 8, 4)
    s.tube([(-.040, 0, .024), (-.044, 0, .002), (-.034, 0, -.012), (-.012, 0, -.014), (.006, 0, -.006)], .0042, I, 6); s.tube([(-.012, 0, .024), (-.017, 0, .010), (-.012, 0, -.002)], .0032, "BldGalv", 6)
    B.turn(s, [(.0115, 0), (.0115, .012), (.0065, .0125), (.0065, .004)], "BldGalv", n=12, M=B.T(-.199, 0, .068, 0, 0, -90), top=False); s.box(-.190, -.176, -.002, .002, .083, .092, I, ""); s.box(.022, .036, -.006, .006, .083, .091, I, "")
    for k in range(6): x = .004 + k * .005; s.box(x, x + .002, -Y - .0012, Y + .0012, .056, .080, "BldGalv", "")
    return s


def crate(B, m, x0, x1, y0, y1, z, h, mat, kind):
    """A box on the kit shelves, its front to -x. kind 0: tin box with a pressed lid, 1: small trunk with straps, 2: wooden case with corners."""
    ym, t = (y0 + y1) / 2, z + h; dark = "BldHide" if mat == "BldWalnut" else "BldWalnut"; lid = max(.05, h * .22)
    B.rbox(m, x0, x1, y0, y1, z, t - lid, .008, mat); m.box(x0 + .006, x1 - .006, y0 + .006, y1 - .006, t - lid - .004, t - lid + .004, "Iron", ""); B.rbox(m, x0 - .006, x1, y0 - .006, y1 + .006, t - lid + .003, t, .012, mat)
    def label(zc, w=.052, k=.026): m.box(x0 - .003, x0 + .001, ym - w, ym + w, zc - k, zc + k, "Paper", "r"); s = B.Mesh("f"); B.frame(s, -w - .006, w + .006, zc - k - .006, zc + k + .006, .007, -.0055, 0, "Brass"); B.put(m, s, B.T(x0, ym, 0, -90))
    if kind == 0:
        for q in (.22, .60): m.box(x0 - .004, x0 + .001, y0 + .012, y1 - .012, z + (h - lid) * q, z + (h - lid) * q + .010, mat, "r")
        label(z + (h - lid) * .43, .046, .022); m.tube([(x0 - .008, ym - .032, t - lid * .5), (x0 - .020, ym - .028, t - lid * .5), (x0 - .020, ym + .028, t - lid * .5), (x0 - .008, ym + .032, t - lid * .5)], .0042, "Chrome", 6)
    elif kind == 1:
        for y in (y0 + (y1 - y0) * .2, y1 - (y1 - y0) * .2):
            m.box(x0 - .010, x0 + .001, y - .013, y + .013, z + .002, t - .010, dark, "r"); m.box(x0 - .008, x1, y - .013, y + .013, t - .002, t + .004, dark, "d"); s = B.Mesh("b"); B.frame(s, -.018, .018, -.014, .014, .005, -.005, 0, "Brass"); B.put(m, s, B.T(x0 - .010, y, t - lid - .02, -90))
        label(z + (h - lid) * .36, .040, .020); m.tube([(x0 - .004, ym - .045, z + (h - lid) * .80), (x0 - .024, ym - .034, z + (h - lid) * .74), (x0 - .024, ym + .034, z + (h - lid) * .74), (x0 - .004, ym + .045, z + (h - lid) * .80)], .0060, dark, 8)
    else:
        for y in (y0 - .004, y1 - .024):
            for a, b in ((z, z + .032), (t - lid - .034, t - lid - .004)): B.rbox(m, x0 - .004, x0 + .030, y, y + .028, a, b, .003, "BldGalv")
        label(z + (h - lid) * .5); B.rbox(m, x0 - .013, x0, ym - .013, ym + .013, t - lid - .022, t - lid + .024, .003, "Brass")
