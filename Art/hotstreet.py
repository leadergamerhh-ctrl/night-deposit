"""Streets that are still hot, and the stage door (phase 4, step 3, points 11 and 12). Metres.
notice: a sheet of A3 tied to a lamp post, 0 is the middle of the post at the height of the sheet's middle (1.7 m). Nobody's face: a hat, a collar, and a question mark where the face would be.
roller, news_half, box_half: what hangs half or fully down before the small places. The cafe: frame of its house, out to -y. The newsstand and the ticket box: as Art/ticketbox.py.
stage: the door behind the theater with its lamp, 0 is the middle of the door on the outer face of the wall, out to -y. rack: a rail on wheels with costumes."""
import math
import random
from kit import buildings as B
from kit import props  # its ink
from nr_mesh import MATS
from stores import card
import coats
import ticketbox as tb
MATS.setdefault("TwnNotice", (None, (.46, .41, .31), .9, 0, 0)); MATS.setdefault("TwnSatin", (None, (.050, .075, .19), .35, 0, 0)); MATS.setdefault("TwnSequin", (None, (.40, .25, .06), .22, .8, 0))
T, put, M, PI = B.T, B.put, B.Mesh, math.pi
PAPER, INK = "TwnNotice", "BldInk"
B.G.setdefault("?", [[(.05, .78), (.25, 1), (.75, 1), (.95, .78), (.9, .6), (.5, .42), (.5, .24)], [(.5, .10), (.5, 0)]])


def notice():
    m, W, H, R = M("SM_Heat_Notice"), .297, .42, .078
    at = lambda x, z: (x, -R - .006 + .050 * (abs(x) / (W / 2)) ** 1.7 - (.016 if z < -.17 and x > .09 else 0), z)      # it bends round the post; one corner has come loose
    X = [-W / 2 + W * k / 12 for k in range(13)]; Z = [-H / 2, -.17, 0, H / 2]
    for a, b in zip(X, X[1:]):
        for c, d in zip(Z, Z[1:]): m.face([at(a, c), at(b, c), at(b, d), at(a, d)], PAPER); m.face([at(a, d), at(b, d), at(b, c), at(a, c)], "BldLinen")
    flat = lambda x, z, e=.0012: (at(x, 0)[0], at(x, 0)[1] - e, z)
    def patch(pts, mat=INK, e=.0012): m.face([flat(x, z, e) for x, z in pts], mat)
    def bar(x0, x1, z0, z1, mat=INK, e=.0012):
        n = max(1, int((x1 - x0) / .024)); q = [x0 + (x1 - x0) * k / n for k in range(n + 1)]; [patch([(a, z0), (b, z0), (b, z1), (a, z1)], mat, e) for a, b in zip(q, q[1:])]
    def under(line, low):                                   # black from a line of points down to low, in narrow strips, for the sheet is bent
        for (a, p), (b, q) in zip(line, line[1:]):
            n = max(1, int(abs(b - a) / .012)); Q = [(a + (b - a) * k / n, p + (q - p) * k / n) for k in range(n + 1)]; [patch([(u, low), (v, low), (v, y), (u, x)]) for (u, x), (v, y) in zip(Q, Q[1:])]
    def words(text, z, h, w, mat=INK, t=.16):              # letters that follow the bend of the sheet
        s = M("w"); B.letters(s, text, 0, 0, 0, h, mat, w=w, gap=.34, t=h * t); s.v = [(x, at(x, 0)[1] - .0014 + y, z + k) for x, y, k in s.v]; put(m, s, T())
    bar(-.138, .138, .196, .202); bar(-.138, .138, -.202, -.196)
    words("WANTED", .132, .052, .034); words("FOR ROBBERY", .102, .018, .0115)
    # a hat, a collar, and nothing between them
    bar(-.070, .070, .046, .054); under([(-.044, .056), (-.036, .087), (-.012, .090), (.008, .084), (.036, .088), (.044, .056)], .050); bar(-.046, .046, .056, .064, PAPER, .0018)
    under([(-.086, -.072), (-.078, -.028), (-.040, -.010), (0, -.050), (.040, -.010), (.078, -.028), (.086, -.072)], -.072); words("?", -.004, .038, .024)
    words("A MAN IN A LONG COAT", -.096, .0145, .0092); words("TELL ANY OFFICER", -.122, .0165, .0112); words("50 DOLLARS REWARD", -.150, .0165, .0102); bar(-.10, .10, -.164, -.161); words("PRECINCT 9", -.186, .012, .0085)
    for z in (.165, -.150): m.tube([(.086 * math.cos(2 * PI * k / 16), .086 * math.sin(2 * PI * k / 16), z + .004 * math.sin(k)) for k in range(17)], .0022, "BldHide", 5)   # string round the post
    return m


def slats(m, a, b, low, high, y, mat="BldGalv"):
    """A roller of steel between two rails: waves of 6 cm, and a bar with a handle at its end."""
    n = max(1, round((high - low) / .06)); h = (high - low) / n
    for k in range(n): z = low + k * h; m.face([(a, y, z), (b, y, z), (b, y - .014, z + h * .5), (a, y - .014, z + h * .5)], mat); m.face([(a, y - .014, z + h * .5), (b, y - .014, z + h * .5), (b, y, z + h), (a, y, z + h)], mat)
    m.face([(b, y + .006, low), (a, y + .006, low), (a, y + .006, high), (b, y + .006, high)], mat); m.box(a, b, y - .022, y + .012, low - .045, low, "Iron"); c = (a + b) / 2; m.tube([(c - .07, y - .022, low - .02), (c - .06, y - .055, low - .02), (c + .06, y - .055, low - .02), (c + .07, y - .022, low - .02)], .007, "Iron", 6)


CAFE = ((-4.60, -3.39, .67, 1.75), (-3.14, -1.66, .05, 2.20), (-1.41, 4.60, .67, 1.75))     # a window, the door, the long window: from, to, sill, and how low the half one hangs


def roller(full):
    m = M("SM_Heat_Cafe_" + ("Full" if full else "Half"))
    for k, (a, b, sill, half) in enumerate(CAFE):
        parts = [(a, b)] if b - a < 3 else [(a, (a + b) / 2 - .02), ((a + b) / 2 + .02, b)]
        for c, d in parts:
            m.box(c, d, -.150, -.045, 3.05, 3.28, "PaintMaroon"); [m.box(x - .018, x + .018, -.095, -.045, sill, 3.06, "Iron") for x in (c + .018, d - .018)]; slats(m, c + .03, d - .03, (sill if full else half) + .045, 3.06, -.066)
        if full and k == 1: card(m, (a + b) / 2, -.096, 1.50, ["CLOSED", "BY ADVICE OF", "THE POLICE"], .62, .36, "BldCreamInk", "PaintRed", .062)
    return m


def news_half():
    m = M("SM_Heat_News_Half"); slats(m, -1.24, 1.24, 1.66, 2.29, -.548, "PaintGreen"); m.box(-1.26, 1.26, -.60, -.535, 2.20, 2.31, "PaintGreen"); [m.box(x - .015, x + .015, -.575, -.53, 1.0, 2.29, "Iron") for x in (-1.245, 1.245)]; return m


def box_half():
    m = M("SM_Heat_Box_Half"); p = tb.out(-.03)            # the blind of the ticket box, half way
    for (ax, ay), (bx, by) in zip(p[1:4], p[2:5]): m.face([(ax, ay + .02, 1.74), (bx, by + .02, 1.74), (bx, by + .02, 2.12), (ax, ay + .02, 2.12)], "BldLinen"); m.tube([(ax, ay + .015, 1.74), (bx, by + .015, 1.74)], .010, "BldOak", 6)
    return m


def stage():
    m, w, h = M("SM_Stage_Door"), .40, 2.06; B.frame(m, -w - .06, w + .06, 0, h + .07, .07, -.05, .02, "Iron"); m.box(-w, w, -.012, .01, .04, h, "PaintMaroon", "b")
    for z in (.10, .70, 1.34, 1.98): m.box(-w, w, -.022, -.012, z - .028, z + .028, "Iron", "b"); [B.ball(m, .009, (-.34 + .136 * k, -.022, z), "Iron", 6, 3) for k in range(6)]
    m.box(-w - .05, w + .05, -.16, .02, 0, .045, "Stone"); m.box(.27, .33, -.03, -.012, .93, 1.11, "Brass"); B.ball(m, .027, (.30, -.062, 1.03), "Brass", 10, 6); m.tube([(.30, -.012, 1.03), (.30, -.05, 1.03)], .009, "Brass", 6)
    card(m, 0, -.034, 1.66, ["STAGE", "DOOR"], .50, .25, "BldCreamInk", INK, .085); card(m, -.03, -.027, 1.18, ["ARTISTS ONLY"], .40, .07, "BldLinen", "PaintRed", .034)
    m.tube([(0, 0, 2.42), (0, -.20, 2.66), (0, -.62, 2.70), (0, -.80, 2.56)], .013, "Iron", 7); m.box(-.05, .05, -.02, 0, 2.34, 2.50, "Iron");   # a lamp on a long arm, so that it lights whoever stands there
    B.turn(m, [(.035, .11), (.05, .08), (.155, 0), (.160, -.012), (.145, 0), (.04, .07)], "PaintGreen", (0, -.80, 2.44), 20); B.ball(m, .042, (0, -.80, 2.445), "BldBulb", 10, 6)
    return m


def gown(m, x, mat, trim, flare, long):
    """A dress on its hanger under the rail at 1.72: thin shoulders, a waist, many folds."""
    s, N = M("g"), 40
    ring = lambda z, w, d, f, p: [((w * (1 + f * math.sin(9 * a + p))) * math.cos(a), (d * (1 + f * math.sin(9 * a + p))) * math.sin(a), z) for a in (2 * PI * k / N for k in range(N))]
    R = [ring(1.60, .035, .020, 0, 0), ring(1.575, .150, .035, .02, 0), ring(1.46, .165, .060, .04, 0), ring(1.30, .140, .060, .05, .2), ring(1.20, .115, .055, .06, .3)] + [ring(1.20 - (1.20 - long) * t, .115 + flare * t, .055 + flare * .55 * t, .06 + .16 * t, .3 + t) for t in (.15, .35, .6, .85, 1)]
    s.loft(R[::-1], mat); s.loft([ring(1.165, .121, .061, .05, .3), ring(1.225, .121, .061, .05, .3)], trim); s.tube([(-.16, 0, 1.56), (0, 0, 1.64), (.16, 0, 1.56)], .009, "BldWalnut", 6); s.tube([(0, 0, 1.64), (0, 0, 1.70), (.018, 0, 1.735), (0, 0, 1.755)], .0035, "Chrome", 5); return s


def rack():
    m = M("SM_Stage_Rack"); r = random.Random(4)
    m.tube([(-.66, 0, 1.72), (.66, 0, 1.72)], .014, "Chrome", 10)
    for x in (-.64, .64):
        m.tube([(x, 0, .12), (x, 0, 1.72)], .014, "Chrome", 10); m.tube([(x, -.26, .11), (x, .26, .11)], .016, "Chrome", 8)
        for y in (-.25, .25): B.turn(m, [(.040, -.010), (.040, .010), (0, .012)], "Iron", n=12, M=T(x, y, .042, 90, 90)); m.tube([(x, y, .05), (x, y, .11)], .008, "Chrome", 6)
    for k, (x, mat, trim, fl, lo) in enumerate(((-.50, "TwnSatin", "TwnSequin", .16, .34), (-.28, "BldVelvet", "BldGold", .20, .28), (.14, "TwnSequin", "BldInk", .10, .52), (.46, "BldChina", "TwnSatin", .22, .30))): put(m, gown(m, x, mat, trim, fl, lo), T(x, 0, 0, 78 + r.uniform(-8, 8)))
    coats.coat(m, -.08, 0, 1.755, 82, "PaintRed", .96)     # the coat of a general, with gold at its shoulders
    for s in (-1, 1): B.turn(m, [(.055, 0), (.050, .018), (0, .022)], "BldGold", (-.08 + .02 * s, .135 * s, 1.515), 12)
    coats.hatbox(m, .34, .02, .135, .17, .20, "BldCream" if "BldCream" in MATS else "BldLinen", "PaintRed"); B.turn(m, [(.115, 0), (.118, .012), (.085, .016), (.080, .15), (.083, .155), (0, .155)], "BldInk", (.34, .02, .345), 22); return m


def models(): return [notice(), roller(False), roller(True), news_half(), box_half(), stage(), rack()]
