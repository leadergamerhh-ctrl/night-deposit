"""The small folding camera of 1952 that he carries (phase 4, step 3). Metres, 0 in the middle of the body, the lens looks to +x, up is z.
body: all that does not move. knob: the wheel that turns the film, its axis is z, at KNOB. The hands that hold it are in Game/NRHandsHeld.cpp."""
import math
from kit import buildings as B
from kit import props as P
from nr_mesh import MATS
MATS.setdefault("TwnCamLeather", (None, (.018, .016, .015), .78, 0, 0)); MATS.setdefault("TwnCamRed", (None, (.30, .012, .008), .55, 0, .25)); MATS.setdefault("TwnCamGlass", (None, (.012, .018, .035), .04, 0, 0))
T, put, PM, cb = B.T, B.put, P.PM, P.cb
L, C, K = "TwnCamLeather", "Chrome", "PR_Ink"
KNOB = (0, -.047, .0405)


def body():
    m = PM("SM_Spy_Camera")
    cb(m, -.0145, .0145, -.066, .066, -.036, .030, L, .005); cb(m, -.0150, .0150, -.0665, .0665, .029, .0395, C, .003); cb(m, -.0150, .0150, -.0665, .0665, -.0385, -.0345, C, .0015)
    # on top: the finder, the shutter's button, a wheel for the distance, the shoe
    cb(m, -.0135, .0135, -.019, .019, .039, .0555, C, .003); m.box(-.0150, -.0135, -.0085, .0085, .0425, .0520, K); m.box(.0133, .0142, -.0120, .0120, .0420, .0530, "TwnCamGlass"); m.box(-.0154, -.0150, -.0055, .0055, .0445, .0500, "TwnCamGlass")
    B.turn(m, [(.0055, 0), (.0055, .003), (.0035, .0035), (.0035, .007), (0, .0075)], C, (.002, -.030, .0395), 14); B.turn(m, [(.0105, 0), (.0105, .0045), (.0095, .0055), (0, .0055)], C, (0, .046, .0395), 22); B.turn(m, [(.0060, 0), (.0060, .0012), (0, .0012)], L, (0, .046, .0450), 16)
    for k in range(16): a = k * math.pi / 8; m.box(*sorted((.0098 * math.cos(a) - .0006, .0098 * math.cos(a) + .0006)), *sorted((.046 + .0098 * math.sin(a) - .0006, .046 + .0098 * math.sin(a) + .0006)), .0449, .0453, K)
    # the back, which he sees: a door with a hinge, a pressed frame, the red window with the number of the picture
    cb(m, -.0168, -.0140, -.0600, .0560, -.0320, .0260, L, .0015); P.pipe(m, [(-.0150, -.0630, -.032), (-.0150, -.0630, .026)], .0022, C, 8); m.box(-.0175, -.0150, .0560, .0620, -.010, .006, C)
    for y0, y1, z0, z1 in ((-.053, .049, .0205, .0213), (-.053, .049, -.0273, -.0265), (-.0538, -.053, -.0273, .0213), (.049, .0498, -.0273, .0213)): m.box(-.0172, -.0166, y0, y1, z0, z1, K)
    s = PM("w"); B.turn(s, [(.0062, 0), (.0062, .0012), (.0046, .0014), (.0046, .0006), (0, .0006)], C, n=18); B.turn(s, [(.0045, .0007), (0, .0009)], "TwnCamRed", n=16); put(m, s, T(-.0168, -.004, -.003, -90, 90))
    # the front: the board folded down, the bellows, the plate with the lens
    cb(m, .0140, .0790, -.034, .034, -.0370, -.0345, L, .001); m.box(.018, .076, -.026, -.0235, -.0345, -.0330, C); m.box(.018, .076, .0235, .026, -.0345, -.0330, C)
    n = 7
    for k in range(n):
        x0, x1, q = .014 + .007 * k, .014 + .007 * (k + 1), .0285 - .0016 * k; r = q - .0030; s = PM("b"); mid = (x0 + x1) / 2
        ring = lambda x, h: [(x, -h, -h - .002), (x, h, -h - .002), (x, h, h - .002), (x, -h, h - .002)]
        for a, b in ((ring(x0, r), ring(mid, q)), (ring(mid, q), ring(x1, r - .0016))): [m.face([a[i], a[(i + 1) % 4], b[(i + 1) % 4], b[i]], K) for i in range(4)]
    cb(m, .0630, .0665, -.0210, .0210, -.0345, .0225, C, .002)
    f = lambda prof, mat, x, n_=24: (B.turn(s_ := PM("t"), prof, mat, n=n_), put(m, s_, T(x, 0, -.003, 90, 90)))
    f([(.0175, 0), (.0175, .005), (.0160, .007), (.0125, .007), (.0125, .0115), (.0105, .0125), (.0085, .0105)], C, .0665); f([(.0178, .0015), (.0178, .0035)], K, .0665); f([(.0086, .0100), (.005, .0112), (0, .0116)], "TwnCamGlass", .0665)
    for s in (-1, 1): P.pipe(m, [(.016, s * .0325, .022), (.0640, s * .0225, -.030)], .0012, C, 6); P.pipe(m, [(0, s * .0665, .022), (0, s * .0715, .022), (0, s * .0715, .012), (0, s * .0665, .012)], .0012, C, 6)
    return m


def knob():
    m = PM("SM_Spy_Knob"); B.turn(m, [(.0035, -.002), (.0035, .001), (.0095, .001), (.0095, .0065), (.0085, .0075), (.0035, .0075), (.0030, .0070), (0, .0070)], C, n=24)
    for k in range(20): a = k * math.pi / 10; s = m; x, y = .0096 * math.cos(a), .0096 * math.sin(a); m.box(x - .0005, x + .0005, y - .0005, y + .0005, .0015, .0062, K)
    m.box(-.0006, .0006, .002, .008, .0074, .0078, "TwnCamRed"); return m


def models(): return [body(), knob()]
