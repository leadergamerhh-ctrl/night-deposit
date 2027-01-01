"""The telephone tap (phase 4, step 3): the line on the back wall of Moreau's and behind the bank, the grey box he hangs there, and the booth whose receiver can be taken. Metres; on a wall the front looks to -y, the wall is y 0."""
import math
from kit import buildings as B
from kit import props as P
from nr_mesh import MATS
MATS.setdefault("TwnTapGrey", (None, (.115, .125, .13), .5, .4, 0)); MATS.setdefault("TwnWireRed", (None, (.28, .015, .010), .5, 0, 0))
T, put, PM, cb = B.T, B.put, P.PM, P.cb
STEEL, INK, IRON = "PR_Steel", "PR_Ink", "Iron"
ENDS = ((.095, -.030, -.028), (.095, -.030, -.058))      # the two screws in the open box of the line, seen from the middle of the tap


def line():
    """0 is where the tap hangs, 1.5 m over the ground: a hook, beside it the iron pipe of the telephone with its little box, the lid hangs open."""
    m = PM("SM_Spy_Line")
    P.pipe(m, [(0, 0, .072), (0, -.022, .072), (0, -.028, .078), (0, -.028, .088)], .0032, STEEL, 8); cb(m, -.012, .012, -.004, 0, .055, .092, STEEL, .001)
    for a, b in ((-1.45, -.10), (.02, 1.75)): P.pipe(m, [(.125, -.020, a), (.125, -.020, b)], .013, "PR_Galv", 10)
    for z in (-1.1, -.45, .55, 1.3): m.box(.100, .150, -.0355, -.0005, z - .009, z + .009, IRON)
    for a, b, c, d in ((.070, .180, -.105, -.100), (.070, .180, .020, .025), (.070, .075, -.105, .025), (.175, .180, -.105, .025)): m.box(a, b, -.045, 0, c, d, "PR_Galv")
    m.box(.072, .178, -.006, -.002, -.103, .023, INK); m.box(.082, .168, -.022, -.006, -.072, -.014, "BldCreamInk")
    for x in (.095, .125, .155):
        for z in (-.028, -.058): B.turn(m, [(.0055, 0), (.0055, .004), (.002, .005), (.002, .009), (0, .009)], "Brass", (0, 0, 0), 10, M=T(x, -.022, z, 0, 90))
    for k, x in enumerate((.095, .125, .155)): P.pipe(m, [(x, -.024, -.060), (x, -.030, -.082), (.118 + .007 * k, -.020, -.098)], .0018, (INK, "TwnWireRed", "BldLinen")[k], 6)
    s = PM("l"); cb(s, 0, .112, -.004, 0, -.064, .064, "PR_Galv", .002); B.ball(s, .005, (.095, -.005, 0), STEEL, 8, 5); put(m, s, T(.180, -.045, -.040, 18)); return m


def tap():
    """The grey box, .12 x .08 x .05, hangs on the hook; 0 is the middle of its back. Two wires with clips go to the screws."""
    m = PM("SM_Spy_Tap"); cb(m, -.060, .060, -.050, -.004, -.040, .040, "TwnTapGrey", .004); cb(m, -.0615, .0615, -.046, -.0425, -.0415, .0415, "TwnTapGrey", .001)
    for x in (-.05, .05):
        for z in (-.031, .031): B.turn(m, [(.0042, 0), (.0042, .0012), (0, .002)], STEEL, n=8, M=T(x, -.050, z, 0, 90))
    m.box(-.034, .010, -.0508, -.0498, .004, .022, "BldCreamInk"); B.turn(m, [(.011, 0), (.011, .006), (.009, .008), (0, .008)], INK, n=18, M=T(-.030, -.050, -.016, 0, 90)); m.box(-.0308, -.0292, -.0588, -.0578, -.016, -.006, "BldCreamInk"); B.ball(m, .0045, (.026, -.051, .014), "TwnCamRed", 8, 5)
    P.pipe(m, [(0, -.006, .040), (-.010, -.006, .060), (0, -.010, .080), (.010, -.006, .060), (0, -.006, .040)], .0022, STEEL, 6)
    for (x, y, z), c, z0 in zip(ENDS, ("TwnWireRed", INK), (-.012, -.026)):
        P.pipe(m, P.bez((.058, -.028, z0), (.075, -.062, z0 - .030), (.080, -.070, z + .004), (x - .012, y - .012, z), 10), .0021, c, 6)
        s = PM("c"); [s.box(-.017, .012, -.0035, .0035, a, b, c if q == 0 else STEEL) for q, a, b in ((0, .0008, .0052), (0, -.0052, -.0008))]; [s.box(.010, .021, -.0028, .0028, *sorted((k * .0006, k * .0032)), STEEL) for k in (-1, 1)]; put(m, s, T(x - .010, y - .006, z, 28))
    return m


def empty_booth():
    """The booth of the street without its receiver: that one is a thing of its own, so that he can take it off."""
    P.HANDSET = False
    try: m = P.phone_booth()
    finally: P.HANDSET = True
    m.name = "SM_Booth_Empty"; return m


def on_hook():
    m = PM("SM_Booth_Receiver")
    with m.at(0, .215, 1.2): P.handset(m)
    return m


def in_hand():
    """0 is where the hand closes, z is its length, both shells look to -y."""
    m = PM("SM_Spy_Receiver")
    with m.at(0, -.034, 0): P.receiver(m)
    P.pipe(m, P.bez((0, -.020, -.115), (.01, .00, -.20), (.10, .05, -.34), (.30, -.10, -.46), 14), .0045, INK, 6); return m


def models(): return [line(), tap(), empty_booth(), on_hook(), in_hand()]
