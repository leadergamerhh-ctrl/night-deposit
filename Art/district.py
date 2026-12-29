"""The open district of Port Sorrow, laid out in the rules frame (metres, x east, y north, shop floor at 0).
One plan makes everything: Art/kit_data/district.json for the picture, Core/NRDistrictMap.h for collision, sight, paths, roads and spots.
Run:  python3 Art/district.py          (needs no Blender)"""
import json
import math
import os
import random
HERE = os.path.dirname(os.path.abspath(__file__))
CORE = os.path.join(HERE, "..", "Source", "NickelRain", "Core")

# Street centres and the blocks between them. Blocks end where the pavements end.
VX, HY = (-96.16, -27.72, 52.72, 109.16), (-78.54, -10.1, 58.34)
BLOCK = {"A": (-85.94, -37.94), "B": (-17.5, 42.5), "C": (62.94, 98.94)}
ROWS = {"S": (-68.44, -20.2), "N": (0.0, 48.24)}
EDGE, WALK, KERB = 10.1, 1.5, 6.22           # centre of the road to the walls; pavement walkers' line from the wall; kerb line
WIDTH = {"Tenement": 13.0, "Hotel": 12.0, "VelvetHour": 14.0, "Cafe": 10.0, "Pawnshop": 9.0, "Garage": 14.0}
TOPS = {"Tenement": 22.3, "Hotel": 24.8, "VelvetHour": 18.0, "Cafe": 19.1, "Pawnshop": 15.7, "Garage": 6.4}
DEPTH = 12.0
rnd = random.Random(1952)
P = {"boxes": [], "buildings": [], "tiles": [], "props": [], "cars": [], "lamps": [], "lights": [], "lanes": [], "cover": [], "spawns": [], "posts": [], "places": [], "roads": [], "yards": [], "doors": []}
LOW, TALL = 1, 2


def rot(x, y, deg):
    a = math.radians(deg); return x * math.cos(a) - y * math.sin(a), x * math.sin(a) + y * math.cos(a)


def at(o, x, y):
    dx, dy = rot(x, y, o["yaw"]); return o["x"] + dx, o["y"] + dy


def box(x, y, yaw, hx, hy, h, z0=0.0, kind=0, see=False):
    """kind 0 building, 1 prop, 2 thin post; see: does not hide anybody"""
    P["boxes"].append([round(v, 3) for v in (x, y, yaw, hx, hy, z0, h)] + [kind, int(see)])


def building(kind, x, y, yaw, variant=0, solid=True, **k):
    """x, y: middle of the front wall; yaw 0 looks south, 90 east, 180 north, -90 west."""
    b = {"kind": kind, "x": round(x, 3), "y": round(y, 3), "yaw": yaw, "v": variant, **k}; P["buildings"].append(b)
    for q in ROOMS[k["room"]] if "room" in k else [(-WIDTH[kind] / 2, WIDTH[kind] / 2, 0, DEPTH, 0, TOPS[kind], 0, 0)] if solid else ():
        cx, cy = at(b, (q[0] + q[1]) / 2, (q[2] + q[3]) / 2); box(cx, cy, yaw, (q[1] - q[0]) / 2, (q[3] - q[2]) / 2, q[5], q[4], q[6], q[7])
    for x0, x1, y0, h, kd, see in FRONT[kind if k.get("room") != "hotel" else "Lobby"]: cx, cy = at(b, (x0 + x1) / 2, y0 / 2); box(cx, cy, yaw, (x1 - x0) / 2, -y0 / 2, h, 0, kd, see)
    return b


# What stands on the pavement in front of a house, as it is drawn: x0, x1, how far out, height, kind, see-through. Nobody walks into it and no eye looks out of it.
FRONT = {"Tenement": [(-1.24, 1.24, -1.2, 1.0, 1, 1), (4.06, 5.32, -1.0, .52, 1, 1)], "Hotel": [(-1.64, 1.64, -.94, .6, 1, 1), (-1.62, -1.3, -.9, 1.04, 1, 1), (1.3, 1.62, -.9, 1.04, 1, 1)], "Lobby": [], "Cafe": [], "Pawnshop": [(-3.78, 1.18, -.32, 2.66, 3, 1)],
         "VelvetHour": [(-4.42, -3.58, -.46, 3.2, 1, 1), (3.58, 4.42, -.46, 3.2, 1, 1), (-1.36, -1.2, -.42, 1.02, 2, 1), (1.2, 1.36, -.42, 1.02, 2, 1)], "Garage": [(-5.32, -5.04, -.56, .84, 2, 1), (-.96, -.68, -.56, .84, 2, 1)]}


# Houses one can walk into, as boxes in the house's own frame: x0, x1, y0, y1, bottom, top, kind, see-through.
ROOMS = {
    "cafe": [(-5, 5, 4, 12, 0, 19.1, 0, 0), (-5, 5, 0, 4, 3.3, 19.1, 0, 0), (-5, -4.7, 0, 4, 0, 3.3, 0, 0), (4.7, 5, 0, 4, 0, 3.3, 0, 0), (-4.7, -3.12, -.06, .16, 0, .67, 1, 0), (-1.68, 4.7, -.06, .16, 0, .67, 1, 0), (-4.7, -3.12, 0, .12, .67, 3.3, 1, 1), (-1.68, 4.7, 0, .12, .67, 3.3, 1, 1),
             (-3.2, -3.1, .16, .85, 0, .67, 1, 0), (-1.7, -1.6, .16, .85, 0, .67, 1, 0), (-.8, 4.7, 1.95, 2.62, 0, 1.05, 1, 0), (-4.7, -3.52, .75, 2.9, 0, 1.12, 1, 0), (-.6, 4.7, 3.5, 4, 0, .95, 1, 0)] + [(-.42 + .82 * k, -.08 + .82 * k, 1.35, 1.69, 0, .74, 1, 0) for k in range(6)],
    "hotel": [(-6, 6, 4.6, 12, 0, 24.8, 0, 0), (-6, 6, 0, 4.6, 3.2, 24.8, 0, 0), (-6, -5.75, 0, 4.6, 0, 3.2, 0, 0), (5.75, 6, 0, 4.6, 0, 3.2, 0, 0), (-5.75, -1.0, -.05, .36, 0, .7, 1, 0), (1.0, 5.75, -.05, .36, 0, .7, 1, 0), (-5.75, -5.35, 0, .3, .7, 3.2, 1, 0), (-3.85, -3.35, 0, .3, .7, 3.2, 1, 0), (-1.85, -1.0, 0, .8, .7, 3.2, 1, 0), (1.0, 1.85, 0, .8, .7, 3.2, 1, 0), (3.35, 3.85, 0, .3, .7, 3.2, 1, 0), (5.35, 5.75, 0, .3, .7, 3.2, 1, 0),
              (-1.64, -1.02, -.94, .0, 0, 1.04, 1, 0), (1.02, 1.64, -.94, .0, 0, 1.04, 1, 0), (1.62, 5.18, 2.62, 3.3, 0, 1.1, 1, 0), (-5.2, -4.2, 1.8, 2.8, 0, .8, 1, 0), (-3.1, -2.1, 2.0, 3.0, 0, .8, 1, 0), (-3.95, -3.3, 1.95, 2.6, 0, .55, 1, 0), (-4.1, -3.1, 3.5, 4.4, 0, .8, 1, 0), (-5.5, -5.1, .9, 1.3, 0, 1.6, 1, 0), (5.1, 5.5, .8, 1.2, 0, 1.6, 1, 0), (-1.65, -1.25, 3.7, 4.1, 0, 1.6, 1, 0)],
    "hideout": [(-7, 7, 11.7, 12, 0, 6.4, 0, 0), (-7, -6.7, 0, 11.7, 0, 6.4, 0, 0), (6.7, 7, 0, 11.7, 0, 6.4, 0, 0), (-6.7, -5.4, 0, .35, 0, 6.4, 0, 0), (-.6, 6.7, 0, .35, 0, 6.4, 0, 0), (-5.4, -.6, 0, .35, 3.7, 6.4, 0, 0), (-6.7, 6.7, .35, 11.7, 4.7, 6.4, 0, 0), (.4, 5.6, 11.0, 11.7, 0, .95, 1, 0), (5.9, 6.7, 6.0, 9.4, 0, 1.9, 1, 0), (2.6, 4.6, 6.4, 7.4, 0, .8, 1, 0), (-6.6, -6.0, 10.6, 11.6, 0, .9, 1, 0), (5.6, 6.6, 1.2, 2.4, 0, 1.0, 1, 0)],
}


# name: half length, half width, height, z0, kind, see through
SOLID = {"SM_StreetLamp": (.2, .2, 3.4, 0, 2, 0), "SM_PhoneBooth": (.5, .5, 2.6, 0, 1, 0), "SM_Mailbox": (.28, .26, 1.22, 0, 1, 0), "SM_Hydrant": (.2, .2, .79, 0, 1, 0), "SM_TrashCan": (.3, .3, .89, 0, 1, 0),
         "SM_Crate": (.4, .4, .74, 0, 1, 0), "SM_Newsstand": (1.88, .76, 2.7, 0, 1, 0), "SM_Dumpster_Period": (1.42, .52, 1.21, 0, 1, 0), "SM_Bench": (.88, .35, .85, 0, 1, 0), "SM_FireAlarmBox": (.17, .17, 1.97, 0, 2, 0),
         "SM_TrafficSignal": (.18, .18, 3.7, 0, 2, 0), "SM_StreetClock": (.22, .22, 4.2, 0, 2, 0), "SM_CrateStack": (.52, .37, 1.0, 0, 1, 0), "SM_TrunkStack": (.54, .32, 1.15, 0, 1, 0), "SM_SteamVent": (.27, .27, 1.71, 0, 2, 1), "SM_AlleyPipes": (1.47, .16, 2.2, 0, 1, 1), "SM_PosterSet": None}
OFFSET = {"SM_SteamVent": (.26, .03), "SM_AlleyPipes": (.03, -.14), "SM_Newsstand": (0, -.22), "SM_Dumpster_Period": (.15, -.09)}


def prop(name, x, y, yaw=0, z=0.0, **k):
    e = {"n": name, "x": round(x, 3), "y": round(y, 3), "z": round(z, 3), "yaw": yaw, **k}; P["props"].append(e); s = SOLID.get(name)
    if s and z < 1:
        hx, hy, h, z0, kind, see = s; cx, cy = at(e, *OFFSET.get(name, (0, 0))); box(cx, cy, yaw, hx, hy, h, z0, kind, bool(see))
    return e


def car(model, x, y, yaw, **k):
    P["cars"].append({"n": model, "x": round(x, 3), "y": round(y, 3), "yaw": yaw, **k})


def light(x, y, z, colour, power, r=.2, kind="lamp"):
    P["lights"].append({"at": [round(x, 2), round(y, 2), round(z, 2)], "c": colour, "p": power, "r": r, "k": kind})


AMBER, RED, TEAL, COLD, WARM = (1, .56, .24), (1, .07, .07), (.15, .8, .8), (.6, .8, 1), (1, .72, .42)


# ---------------------------------------------------------------- blocks
def row(kinds, x0, y, yaw):
    """Buildings side by side; x0 is the west (yaw 0/180) or south end."""
    x = x0
    for k in kinds:
        kind, v = (k.split(":") + ["0"])[:2]; w = WIDTH[kind]
        building(kind, *((x + w / 2, y) if yaw in (0, 180) else (y, x + w / 2)), yaw, int(v)); x += w
    return x


def blocks():
    A, B, C = BLOCK["A"], BLOCK["B"], BLOCK["C"]; S, N = ROWS["S"], ROWS["N"]
    # the pawnshop's block
    building("Tenement", -11, 0, 0, 0)
    building("Pawnshop", 0, -.3, 0, 0, solid=False, hollow=True)
    building("VelvetHour", 13.7, 0, 0, 0); building("Hotel", 26.7, 0, 0, 0, room="hotel", id="hotel"); building("Cafe", 37.7, 0, 0, 0, room="cafe", id="cafe")
    row(["Hotel:1", "Tenement:1", "Tenement:2", "Cafe:1", "Hotel:2"], B[0] + .5, N[1], 180)
    # block A, north: the hideout stands in its west side
    row(["Cafe:2", "Tenement:1", "Tenement:2", "Hotel:1"], A[0], 0, 0); row(["VelvetHour:1", "Hotel:2", "Hotel:0", "Cafe:0"], A[0], N[1], 180)
    row(["Tenement:0", "Tenement:2", "Cafe:1"], C[0], 0, 0); row(["VelvetHour:2", "Hotel:1", "Cafe:2"][::-1], C[0], N[1], 180)
    row(["Hotel:1", "Cafe:1", "VelvetHour:1", "Hotel:0"], A[0], S[1], 180); row(["Tenement:2", "Cafe:0", "Hotel:2", "Tenement:0"], A[0], S[0], 0)
    row(["Tenement:0", "Hotel:2", "Cafe:2", "Tenement:1", "Hotel:0"], B[0], S[1], 180); row(["Tenement:1", "Tenement:2", "Hotel:0", "Cafe:0", "Hotel:1"], B[0], S[0], 0)
    row(["Tenement:1", "Hotel:2"], C[0] + 11, S[1], 180); row(["Cafe:1", "Tenement:0", "Tenement:2"], C[0], S[0], 0)
    building("Garage", 6.2, 16.4, 0, 2); building("Garage", 13, S[0] + 16.4, 0, 0)
    # between the two rows of every block: side houses on the avenues, alleys, yards
    for b, (x0, x1) in BLOCK.items():
        for r, (y0, y1) in ROWS.items():
            m = (y0 + y1) / 2; a = b + r
            west = {"AN": "Garage:1", "BN": "Tenement:2", "CN": "Tenement:1", "AS": "Tenement:0", "BS": "VelvetHour:2", "CS": "Garage:0"}[a]
            east = {"AN": "Tenement:0", "BN": "Hotel:2", "CN": None, "AS": "Garage:0", "BS": "Tenement:2", "CS": None}[a]
            for k, x, yaw in ((west, x0, -90), (east, x1, 90)):
                if k: kind, v = k.split(":"); building(kind, x, m, yaw, int(v), **({"id": "hideout", "room": "hideout"} if a == "AN" and yaw == -90 else {}))
            P["yards"].append({"x0": x0, "x1": x1, "y0": y0 + 12, "y1": y1 - 12, "block": a})


blocks()


# ---------------------------------------------------------------- roads
def lanes():
    L, key = P["lanes"], {}
    def add(k, a, b, speed, walk=0, junction=-1, ns=0, kind=0):
        key[k] = len(L); L.append({"a": [round(v, 3) for v in a], "b": [round(v, 3) for v in b], "next": [], "speed": speed, "walk": walk, "j": junction, "ns": ns, "kind": kind}); return key[k]
    O, G = 1.9, 10.3   # lane middle from the road middle; stop line from the junction middle
    J = lambda i, k: k * 4 + i
    for k, y in enumerate(HY):
        for i in range(3):
            a, b = VX[i] + G, VX[i + 1] - G
            add(("E", i, k), (a, y - O), (b, y - O), 11, 0, J(i + 1, k), 0); add(("W", i + 1, k), (b, y + O), (a, y + O), 11, 0, J(i, k), 0)
    for i, x in enumerate(VX):
        for k in range(2):
            a, b = HY[k] + G, HY[k + 1] - G
            add(("N", i, k), (x + O, a), (x + O, b), 9, 0, J(i, k + 1), 1); add(("S", i, k + 1), (x - O, b), (x - O, a), 9, 0, J(i, k), 1)
    D = {"E": (1, 0), "W": (-1, 0), "N": (0, 1), "S": (0, -1)}; right = {"E": "S", "S": "W", "W": "N", "N": "E"}; left = {v: k for k, v in right.items()}
    for d, i, k in [q for q in key]:
        l = L[key[(d, i, k)]]; ji, jk = (i + D[d][0], k) if d in "EW" else (i, k + D[d][1]); c = (VX[ji], HY[jk]); t = []
        for turn, nd in (("s", d), ("l", left[d]), ("r", right[d])):
            to = key.get((nd, ji, jk))
            if to is None: t.append(-1); continue
            a, b = l["b"], L[to]["a"]; pts = [a, b]
            if turn != "s":
                f, g = D[d], D[nd]; pts = []
                for q in range(6 if turn == "l" else 5):
                    u = q / (5 if turn == "l" else 4); m = (a[0] * abs(g[0]) + b[0] * abs(f[0]) if 0 else (b[0] if d in "EW" else a[0]), a[1] if d in "EW" else b[1])
                    pts.append(tuple((1 - u) ** 2 * a[w] + 2 * u * (1 - u) * m[w] + u * u * b[w] for w in (0, 1)))
            ids = [add((d, i, k, turn, q), pts[q], pts[q + 1], {"s": 10, "l": 6, "r": 5}[turn], 0, -1, 0, 1) for q in range(len(pts) - 1)]
            for p, q in zip(ids, ids[1:]): L[p]["next"] = [q]
            L[ids[-1]]["next"] = [to]; t.append(ids[0])
        l["next"] = t
    return key


KEY = lanes()


def alley_lanes():
    """Slow lanes through the alleys, for the getaway car and for chases. Traffic does not use them."""
    L = P["lanes"]
    near = lambda p, d: min((i for i, l in enumerate(L) if not l["walk"] and l["kind"] == 0 and (l["b"][1] - l["a"][1]) * d > 0), key=lambda i: abs(L[i]["a"][0] - p[0]) + max(0, min(L[i]["a"][1], L[i]["b"][1]) - p[1], p[1] - max(L[i]["a"][1], L[i]["b"][1])))
    for a in P["alleys"]:
        if a["axis"] != "x": continue
        y, x0, x1 = a["c"], a["a"] - EDGE - .12, a["b"] + EDGE + .12
        for p, q in (((x0 - 1.9 if 0 else x0 + 1.9, y), (x1 - 1.9, y)), ((x1 - 1.9, y), (x0 + 1.9, y))):
            L.append({"a": [round(p[0], 3), y], "b": [round(q[0], 3), y], "next": [near(q, 1), near(q, -1)], "speed": 5, "walk": 0, "j": -1, "ns": 0, "kind": 2})


def walks():
    """Pavement loops round every block, both ways, with crossings at the junctions."""
    L, corner = P["lanes"], {}
    for b, (x0, x1) in BLOCK.items():
        for r, (y0, y1) in ROWS.items():
            e = WALK
            for s, o in ((1, 0.0), (-1, .45)):   # inner loop one way, outer loop the other
                c = [(x0 - e - o, y0 - e - o), (x1 + e + o, y0 - e - o), (x1 + e + o, y1 + e + o), (x0 - e - o, y1 + e + o)]
                order = [0, 1, 2, 3] if s > 0 else [0, 3, 2, 1]; n = len(L)
                for q in range(4):
                    a, d = order[q], order[(q + 1) % 4]; corner[(b, r, d, s)] = n + q
                    L.append({"a": [round(v, 3) for v in c[a]], "b": [round(v, 3) for v in c[d]], "next": [n + (q + 1) % 4], "speed": 1.35, "walk": 1, "j": -1, "ns": 0, "kind": 0, "s": s, "end": (b, r, d)})
    B, R = list(BLOCK), list(ROWS); base = [l for l in L if l["walk"]]
    start = {(l["end"][0], l["end"][1], tuple(l["a"]), l["s"]): i for i, l in enumerate(L) if l["walk"]}
    for i, l in list(enumerate(L)):
        if not l["walk"]: continue
        b, r, d = l["end"]; bi, ri = B.index(b), R.index(r)
        for nb, nr, nd, ns in ((bi + (1 if d in (1, 2) else -1), ri, {0: 1, 1: 0, 2: 3, 3: 2}[d], 0), (bi, ri + (1 if d in (2, 3) else -1), {0: 3, 3: 0, 1: 2, 2: 1}[d], 1)):
            if not (0 <= nb < 3 and 0 <= nr < 2): continue
            to = next(k for k, q in enumerate(L) if q["walk"] and q.get("s") == l["s"] and q["end"][:2] == (B[nb], R[nr]) and corner_at(q, B[nb], R[nr], nd, l["s"]))
            j = (nb if nb > bi else bi) + 4 * 1 if ns == 0 else None
            vi = max(bi, nb) if nb != bi else (bi if d in (0, 3) else bi + 1); hi = 1 if nr != ri else (ri if d in (0, 1) else ri + 1)
            n = len(L); L.append({"a": l["b"], "b": L[to]["a"], "next": [to], "speed": 1.5, "walk": 1, "j": hi * 4 + vi, "ns": ns, "kind": 1}); l["next"].append(n)
    for l in [l for l in L if l["walk"] and l["kind"] == 0 and len(l["next"]) < 3]:   # room to turn round
        b, r, d = l["end"]; to = next(k for k, q in enumerate(L) if q["walk"] and q["kind"] == 0 and q["s"] != l["s"] and q["end"][:2] == (b, r) and corner_at(q, b, r, d, -l["s"]))
        l["next"].append(len(L)); L.append({"a": l["b"], "b": L[to]["a"], "next": [to], "speed": 1.2, "walk": 1, "j": -1, "ns": 0, "kind": 1})


def corner_at(q, b, r, d, s):
    x0, x1 = BLOCK[b]; y0, y1 = ROWS[r]; o = WALK + (0 if s > 0 else .45)
    c = [(x0 - o, y0 - o), (x1 + o, y0 - o), (x1 + o, y1 + o), (x0 - o, y1 + o)][d]
    return abs(q["a"][0] - c[0]) < .01 and abs(q["a"][1] - c[1]) < .01


# ---------------------------------------------------------------- alleys and what stands about
P["alleys"] = []
for b, (x0, x1) in BLOCK.items():
    for r, (y0, y1) in ROWS.items():
        for y in (y0 + 14.15, y1 - 14.15): P["alleys"].append({"axis": "x", "c": round(y, 3), "a": x0, "b": x1, "block": b + r})
walks(); alley_lanes()
P["roads"] = [{"x0": VX[0] - 6, "x1": VX[3] + 6, "y0": y - 6, "y1": y + 6} for y in HY] + [{"x0": x - 6, "x1": x + 6, "y0": HY[0] - 6, "y1": HY[2] + 6} for x in VX]
P["bounds"] = [VX[0] - EDGE - .12, HY[0] - EDGE - .12, VX[3] + EDGE + .12, HY[2] + EDGE + .12]


def segments():
    """Every stretch of pavement: start, direction, length, side of the road the wall is on, street id."""
    for k, y in enumerate(HY):
        for i in range(3):
            for s in (-1, 1): yield (VX[i] + 10.22, y), (1, 0), VX[i + 1] - VX[i] - 20.44, s, ("H", k, i)
    for i, x in enumerate(VX):
        for k in range(2):
            for s in (-1, 1): yield (x, HY[k] + 10.22), (0, 1), 48.0, s, ("V", i, k)


def on(seg, u, d):
    """Point u metres along a stretch, d metres from the middle of the road on its side; and the way that faces the road."""
    (x, y), (dx, dy), n, s, _ = seg; nx, ny = (0, s) if dx else (s, 0); return x + dx * u + nx * d, y + dy * u + ny * d


def yaw_at(seg, facing="road"):
    (_, _), (dx, dy), _, s, _ = seg; a = {(1, 1): 0, (1, -1): 180, (0, 1): -90, (0, -1): 90}[(1 if dx else 0, s)]; return a if facing == "road" else a + 180


MOUTHS = [(x, a["c"]) for a in P["alleys"] for x in (a["a"], a["b"])]
def clear_of(x, y, r, *, mouth=True, props=True):
    if mouth and any(abs(y - c) < 3.6 and abs(x - m) < 12 for m, c in MOUTHS): return False
    h = next(b for b in P["buildings"] if b.get("id") == "hideout"); gx, gy = at(h, -3, -4)
    if abs(x - gx) < 8 and abs(y - gy) < 5.5: return False
    return not props or all(math.hypot(x - q["x"], y - q["y"]) > r for q in P["props"])


def lamp(x, y, yaw):
    prop("SM_StreetLamp", x, y, yaw); P["lamps"].append([round(x, 2), round(y, 2)])
    light(x, y, 4.35, AMBER, 1.0, .35)


def furnish():
    # ground: road tiles, junctions, alleys
    T = P["tiles"]; tile = lambda n, x, y, yaw, sx=1, z=0: T.append({"n": n, "x": round(x, 3), "y": round(y, 3), "yaw": yaw, "sx": round(sx, 4), "z": z})
    for k, y in enumerate(HY):
        for i in range(3):
            n = round((VX[i + 1] - VX[i] - 20.44) / 12)
            for q in range(n): tile("SM_Street_12m", VX[i] + 16.22 + 12 * q, y, 180 * ((q + i) % 2))
    for i, x in enumerate(VX):
        for k in range(2):
            for q in range(4): tile("SM_Street_12m", x, HY[k] + 16.22 + 12 * q, 90 + 180 * ((q + k) % 2))
    for i, x in enumerate(VX):
        for k, y in enumerate(HY):
            we, ns = {0: -1, 3: 1}.get(i, 0), {0: -1, 2: 1}.get(k, 0)
            if i == 2: ns = 0
            if we and ns: tile("SM_Junction_L", x, y, {(-1, 1): 0, (-1, -1): 90, (1, -1): 180, (1, 1): -90}[(we, ns)])
            elif we or ns: tile("SM_Junction_T", x, y, {(0, 1): 0, (-1, 0): 90, (0, -1): 180, (1, 0): -90}[(we, ns)])
            else: tile("SM_Intersection", x, y, 90 * ((i + k) % 4))
    for s in (-1, 1):
        for q in range(4): tile("SM_Street_12m", VX[2], (HY[2] if s > 0 else HY[0]) + s * (16.22 + 12 * q), 90)
    for a in P["alleys"]:
        L = a["b"] - a["a"]; n = round(L / 6)
        for q in range(n): tile("SM_Alley_6m", a["a"] + 1 + (L - 2) * (q + .5) / n, a["c"], 180 * (q % 2), (L - 2) / n / 6)
        tile("SM_Alley_Mouth_1m", a["a"] + .5, a["c"], 0); tile("SM_Alley_Mouth_1m", a["b"] - .5, a["c"], 180)
    # the elevated railway over the eastern avenue
    pitch = (HY[1] - HY[0]) / 5
    for q in range(-9, 11):
        y = HY[1] + pitch * (q + .5) - pitch; prop("SM_Elevated_Bay", VX[2], y, 90, -.165, sx=round(pitch / 12, 4))
        for sx in (-4.6, 4.6):
            if P["bounds"][1] < y < P["bounds"][3]: box(VX[2] + sx, y, 0, .36, .36, 6.2, 0, 2)
    P["rail"] = {"x": VX[2], "y0": HY[0] - 70, "y1": HY[2] + 70, "z": 7.37, "gap": 1.88}
    # the far sides of the outer streets, never reached on foot
    out_ = lambda kinds, a, fixed, yaw: [building(k.split(":")[0], *((x, fixed) if yaw in (0, 180) else (fixed, x)), yaw, int((k + ":0").split(":")[1]), solid=False, outer=1) for k, x in fill(kinds, a)]
    def fill(kinds, a):
        x, r = a[0], []
        while x < a[1] - 5:
            left = a[1] - x; k = next((q for q in [kinds[(len(r) * 7 + int(a[0])) % len(kinds)]] + kinds if WIDTH[q.split(":")[0]] <= left + .6), "Cafe:1"); w = WIDTH[k.split(":")[0]]; r.append((k, x + w / 2)); x += w
        return r
    K = ["Tenement:1", "Hotel:1", "Tenement:2", "Cafe:2", "Hotel:2", "Tenement:0", "VelvetHour:1", "Tenement:1", "Cafe:1", "Hotel:0", "VelvetHour:2"]
    for y, yaw in ((HY[2] + EDGE, 0), (HY[0] - EDGE, 180)): out_(K, (VX[0] - 22, VX[2] - 10.2), y, yaw); out_(K[3:] + K[:3], (VX[2] + 10.2, VX[3] + 22), y, yaw)
    out_(K[2:] + K[:2], (HY[0] - 10, HY[2] + 10), VX[0] - EDGE, 90); out_(K[5:] + K[:5], (HY[0] - 10, HY[2] + 10), VX[3] + EDGE, -90)
    for s, y in ((1, HY[2] + EDGE), (-1, HY[0] - EDGE)):
        for q, (l, r) in enumerate((("Tenement:2", "Tenement:0"), ("Hotel:1", "Tenement:1"))):
            for k, sx in ((l, -1), (r, 1)): kind, v = k.split(":"); building(kind, VX[2] + sx * EDGE, y + s * (12 + 6.5 + 13 * q), 90 if sx < 0 else -90, int(v), solid=False, outer=1)
        for x in (-4.3, -1.4, 1.5, 4.4): prop("SM_Barricade", VX[2] + x, y + s * 1.4, 180 if s > 0 else 0, -.13)
    # street lamps, parked cars and street furniture
    furn = [("SM_Hydrant", .12), ("SM_Mailbox", .1), ("SM_TrashCan", .3), ("SM_Bench", .12), ("SM_PhoneBooth", .06), (None, .3)]
    hand = [("SM_PhoneBooth", 5.7, -3.45, 0), ("SM_Mailbox", -2.3, -3.45, 0), ("SM_Hydrant", 9.4, -3.6, 0), ("SM_Newsstand", 11.1, -16.96, 0), ("SM_Bench", -7.1, -3.2, 180), ("SM_TrashCan", -5.0, -.62, 0), ("SM_TrashCan", -5.65, -.55, 40), ("SM_StreetClock", 12.7, -3.3, 90), ("SM_Bench", 17.6, -3.3, 180), ("SM_Mailbox", 2.2, -16.85, 180),
            ("SM_Crate", 4.92, 6.3, 6), ("SM_TrashCan", 6.3, 9.6, 0), ("SM_TrashCan", 4.86, 9.0, 40), ("SM_CrateStack", -3.55, 11.75, 0), ("SM_Dumpster_Period", .1, 11.75, 0), ("SM_Crate", 6.95, 11.95, 9), ("SM_TrashCan", -6.4, 12.5, 0), ("SM_CrateStack", 14.4, 12.45, 180), ("SM_Dumpster_Period", 20.0, 15.7, 180), ("SM_TrashCan", 25.4, 12.45, 20),
            ("SM_FireAlarmBox", -16.4, -3.4, 0), ("SM_FireAlarmBox", 41.4, -16.8, 180)]
    for h in hand: prop(*h)
    lamps_by = {}
    for seg in segments():
        (x, y), (dx, dy), n, s, sid = seg; m = max(2, round(n / 15)); first = n / m / 2 + (1.4 if s > 0 else -1.4)
        for q in range(m):
            u = first + n / m * q; lx, ly = on(seg, u, 6.72)
            while not clear_of(lx, ly, 1.7): u += .5; lx, ly = on(seg, u, 6.72)
            lamp(lx, ly, 0 if dx else 90)
    main = [("SM_Taxi", 3.2, 1), ("SM_Sedan", -3.6, 1), ("SM_Sedan_Maroon", 13.6, 1), ("SM_Sedan", 20.6, 1), ("SM_Sedan", 35.0, 1), ("SM_Sedan", -12.2, 1), ("SM_Sedan", -.6, -1), ("SM_Sedan_Maroon", 6.4, -1), ("SM_Taxi", 17.2, -1), ("SM_Sedan", 25.4, -1), ("SM_Sedan_Maroon", 32.8, -1), ("SM_Sedan", -8.9, -1)]
    for n, x, s in main: car(n, x, HY[1] + s * 4.8, 180 if s > 0 else 0)
    kinds = ["SM_Sedan", "SM_Sedan", "SM_Sedan_Maroon", "SM_Taxi", "SM_Sedan", "SM_DeliveryTruck", "SM_Sedan_Maroon", "SM_Sedan"]
    for seg in segments():
        (x, y), (dx, dy), n, s, sid = seg
        if sid[:3] == ("H", 1, 1) or sid[:2] == ("V", 2): continue
        u, dense = 5.5, .34 if sid[0] == "H" else .28
        while u < n - 5:
            cx, cy = on(seg, u, 4.8)
            if rnd.random() < dense and clear_of(cx, cy, 0, props=False): car(kinds[rnd.randrange(8)], cx, cy, (180 if s > 0 else 0) if dx else (90 if s > 0 else -90)); u += 7.4 + rnd.random() * 2
            else: u += 3.2
    for seg in segments():
        (x, y), (dx, dy), n, s, sid = seg
        if sid == ("H", 1, 1): continue
        for q in range(int(n / 9)):
            u = 5 + 9 * q + rnd.uniform(-1, 3); r = rnd.random(); k = None
            for name, w in furn:
                if r < w: k = name; break
                r -= w
            d = {"SM_Bench": 6.85, "SM_TrashCan": 9.75}.get(k, 6.75); px, py = on(seg, min(u, n - 3), d)
            if k and clear_of(px, py, 2.3, mouth=True): prop(k, px, py, yaw_at(seg) + (180 if k == "SM_Bench" else 0))
    # signals and corners
    for i, x in enumerate(VX):
        for k, y in enumerate(HY):
            for sx, sy, a in ((1, 1, 90), (-1, 1, 180), (-1, -1, -90), (1, -1, 0)): prop("SM_TrafficSignal", x + sx * 7.35, y + sy * 7.35, a, j=k * 4 + i)
    c = P["yards"][5]; px, py = BLOCK["C"][0], ROWS["S"][1]    # the small square under the tracks
    for n, x, y, r in (("SM_Newsstand", 7.0, -9.3, 180), ("SM_Bench", 2.4, -4.2, 90), ("SM_Bench", 2.4, -7.4, 90), ("SM_StreetClock", 5.4, -3.0, 0), ("SM_PhoneBooth", 9.9, -2.4, 0), ("SM_TrashCan", 9.9, -6.4, 0), ("SM_Hydrant", 1.2, -1.0, 0), ("SM_Crate", 10.2, -10.6, 12)): prop(n, px + x, py + y, r)
    lamp(px + 5.4, py - 6.2, 0)
    # alleys and yards
    for a in P["alleys"]:
        near_shop = a["block"] == "BN" and a["c"] < 20
        for q in range(int((a["b"] - a["a"]) / 7)):
            if near_shop: break
            x = a["a"] + 5 + 7 * q + rnd.uniform(0, 3); s = 1 if rnd.random() < .5 else -1; k = rnd.choice(["SM_TrashCan", "SM_TrashCan", "SM_CrateStack", "SM_Crate", "SM_TrashCan", "SM_TrunkStack", None, "SM_Dumpster_Period"])
            if k == "SM_Dumpster_Period": continue
            y = a["c"] + s * 1.72
            if k and x < a["b"] - 4 and clear_of(x, y, 1.6, mouth=False): prop(k, x, y, 0 if s < 0 else 180)
        for q in range(int((a["b"] - a["a"]) / 16)):
            x = a["a"] + 9 + 16 * q + rnd.uniform(-2, 2); prop("SM_Laundry" if q % 2 == 0 else "SM_CablesSpan", x, a["c"], 90, 6.9 + (q % 3) * 3.4 if q % 2 == 0 else 8.6, sx=.78 if q % 2 == 0 else .52)
            light(x + 4, a["c"] - 1.75, 2.6, WARM, .22, .1, "door")
    for x, y, a, z in ((-8.8, 12.02, 180, 0), (16.6, 12.02, 180, 0), (30.2, 12.02, 180, 0)): prop("SM_AlleyPipes", x, y, a, z)
    for b in P["buildings"]:
        if not b.get("outer") and b["kind"] in ("Tenement", "Hotel", "VelvetHour") and rnd.random() < .5: x, y = at(b, -2.2 if b["kind"] != "Hotel" else 2.2, 12.02); prop("SM_AlleyPipes", x, y, b["yaw"] + 180)
    y = ROWS["N"][0] + 24
    for n, x, yy, r in (("SM_CrateStack", 17.6, 20.5, 0), ("SM_CrateStack", 18.75, 20.6, 12), ("SM_Crate", 17.7, 22.0, 5), ("SM_Dumpster_Period", 28.9, 24.0, -90), ("SM_TrashCan", 29.9, 27.6, 0), ("SM_TrunkStack", 16.2, 30.6, 180), ("SM_Crate", -3.8, 19.5, 0), ("SM_Crate", -3.9, 20.4, 20), ("SM_TrashCan", -4.9, 22.8, 0), ("SM_Bench", -2.5, 28.8, 90)): prop(n, x, yy, r)
    car("SM_DeliveryTruck", 23.6, 22.6, 90, id="truck"); car("SM_Sedan", 19.6, 27.6, 90); lamp(15.2, 23.6, 90); lamp(-4.6, 26.2, 90)
    ax = BLOCK["A"][0]
    for n, x, yy, r in (("SM_CrateStack", 14.6, 19, 90), ("SM_Dumpster_Period", 33.8, 24, -90), ("SM_Crate", 16.4, 29.4, 0), ("SM_CrateStack", 24, 29.8, 10), ("SM_TrashCan", 34.4, 20.4, 0), ("SM_TrunkStack", 28, 18.6, 0)): prop(n, ax + x, yy, r)
    car("SM_Sedan", ax + 20, 21.5, 0); car("SM_DeliveryTruck", ax + 28, 26.4, 180); lamp(ax + 24, 24, 0)
    cx = BLOCK["C"][0]
    for q in range(3): car(["SM_Sedan_Maroon", "SM_Sedan", "SM_Taxi"][q], cx + 17.5 + 4.6 * q, 25.6, 90)
    prop("SM_WaterTower", cx + 31.5, 27.5, 0); box(cx + 31.5, 27.5, 0, 1.5, 1.5, 3.4, 0, 1, 1); lamp(cx + 13.6, 23, 90); lamp(cx + 27.4, 18.6, 90)
    for n, x, yy, r in (("SM_Crate", 13.4, 28, 0), ("SM_CrateStack", 13.5, 29.6, 90), ("SM_Bench", 33.6, 20.2, -90), ("SM_Dumpster_Period", 22, 30.9, 180)): prop(n, cx + x, yy, r)
    for b, x0, y0 in (("AS", BLOCK["A"][0], ROWS["S"][0]), ("BS", BLOCK["B"][0], ROWS["S"][0]), ("CS", BLOCK["C"][0], ROWS["S"][0])):
        w = 12.6 if b != "CS" else 12.6
        for n, x, yy, r in (("SM_CrateStack", 1.2, 18.4, 90), ("SM_Crate", 1.3, 20.2, 8), ("SM_TrashCan", .9, 25.5, 0), ("SM_TrunkStack", 3.4, 30.6, 180)): prop(n, x0 + 12.4 + x, y0 + yy, r)
        lamp(x0 + 14, y0 + 23, 90)
    car("SM_Sedan", BLOCK["A"][0] + 17.8, ROWS["S"][0] + 22.8, 90); car("SM_DeliveryTruck", BLOCK["B"][0] + 40.6, ROWS["S"][0] + 23.4, 90); car("SM_Sedan_Maroon", BLOCK["C"][0] + 27, ROWS["S"][0] + 24, 0)
    # signs, posters and roofs
    put = lambda b, n, x, y, z, r=0: prop(n, *at(b, x, y), b["yaw"] + r, z)
    for b in P["buildings"]:
        k = b["kind"]
        if k == "Hotel": put(b, "SM_Sign_Hotel", -5.35, 0, 7)
        if k == "VelvetHour" and b["v"] != 1: put(b, "SM_NeonCocktail", -5.8, -.14, 5.2)
        if b.get("outer"): continue
        side = [sg for sg in (-1, 1) if (q := at(b, sg * (WIDTH[k] / 2 + 3), 6)) and not any(math.hypot(q[0] - c[0], q[1] - c[1]) < 6.4 for c in [at(o, 0, 6) for o in P["buildings"] if o is not b])]
        for sg in side:
            if k in ("Garage", "Pawnshop"): continue
            put(b, "SM_PosterSet", sg * (WIDTH[k] / 2 + .02), 5.6, .0, 90 * sg)
            if k == "Cafe": put(b, "SM_NeonArrow", sg * (WIDTH[k] / 2 + .04), 2.2, 4.6, 90 * sg)
        if rnd.random() < .22 and k == "Tenement": put(b, "SM_WaterTower", 3.2, 4.0, 21.05)
    for i, (x, y) in enumerate(((-9.6, HY[1]), (18.4, HY[1]), (-60, HY[1]), (80, HY[1]))): prop("SM_CablesSpan", x, y, 90, 9.4, sx=2.45)
    for x, y, r in ((5.1, 7.6, -30), (18.0, 14.9, 80), (VX[2] + 12, -30, 10)): prop("SM_AlleyCat", x, y, r)
    for q in range(12): x, y = rnd.uniform(-12, 38), rnd.choice((-1.2, -2.6, -17.6, -18.6)); prop("SM_Pigeon", x, y, rnd.randrange(360))
    for x, y in ((-6.2, HY[1]), (24.6, HY[1]), (VX[1], 20), (VX[2], -27), (70, HY[1]), (-60, HY[1]), (VX[1], -46)): prop("SM_SteamVent", x - .26, y - .03, 0, -.135)   # between the lanes, where nobody drives
    # light from shop fronts and signs
    for b in P["buildings"]:
        k = b["kind"]
        for x, y, z, c, p, r in {"Cafe": [(1.6, -1.2, 2.6, WARM, .55, .6), (.2, -1.0, 3.6, TEAL if b["v"] == 0 else AMBER, .3, .6)], "Hotel": [(0, -1.6, 2.6, WARM, .6, .5), (-5.3, -1.5, 10, AMBER, .3, .8)], "Pawnshop": [(-1.4, -1.0, 3.2, WARM, .45, .6), (2.2, .5, 2.6, WARM, .15, .2)], "Tenement": [(0, -.6, 2.8, WARM, .25, .2)],
                                 "VelvetHour": [(0, -2.4, 3.2, RED if b["v"] != 1 else TEAL, .9, .8), (0, -2.0, 7.0, RED if b["v"] != 1 else TEAL, 1.1, 1), (0, -1.8, 13.5, RED if b["v"] != 1 else TEAL, .7, 1), (-5.8, -1.4, 6.2, TEAL if b["v"] != 1 else WARM, .3, .5)], "Garage": [(-3, -1.1, 3.9, WARM, .5, .2), (2.6, -1.1, 3.4, WARM, .25, .2)]}[k]:
            lx, ly = at(b, x, y); light(lx, ly, z, c, p, r, "neon" if c in (RED, TEAL) else "sign")
        if b.get("room") == "cafe": [light(*at(b, x, y), 2.5, WARM, .38, .3, "room") for x, y in ((-3.9, 1.8), (-1.3, 2.6), (1.2, 1.4), (3.4, 1.4))]
        if b.get("room") == "hotel": [light(*at(b, x, 2.1), 2.9, WARM, .42, .3, "room") for x in (-3.6, 0, 3.6)]
        if b.get("room") == "hideout": [light(*at(b, x, y), 3.5, WARM, .5, .3, "room") for x, y in ((-3, 4), (-3, 9), (3.4, 6.6))]
    for q in P["props"]:
        if q["n"] == "SM_PhoneBooth": light(q["x"], q["y"], 2.2, COLD, .2, .1, "sign")
        if q["n"] == "SM_Newsstand": light(*at(q, 0, -.6), 2.3, WARM, .35, .2, "sign")
    hide = next(b for b in P["buildings"] if b.get("id") == "hideout"); cafe = next(b for b in P["buildings"] if b.get("id") == "cafe"); hot = next(b for b in P["buildings"] if b.get("id") == "hotel")
    P["floors"] = [[*(round(v, 3) for v in at(hot, -5.75, -.05)), *(round(v, 3) for v in at(hot, 5.75, 4.6)), .54], [*(round(v, 3) for v in at(hot, -1.3, -.95)), *(round(v, 3) for v in at(hot, 1.3, -.05)), .54]]
    # the police
    P["spawns"] = [[VX[1] - 3, 21, 0, -1, 0, 0], [VX[1] + 8.6, 30.5, 0, -1, 0, 0], [VX[1] - 8.4, -53, 0, 1, 0, 0], [VX[1] + 3, -39, 0, 1, 0, 0], [VX[2] - 8.4, 29, 0, -1, 0, 0], [VX[2] + 8.4, -39, 0, 1, 0, 0], [VX[2] - 8.4, -40, 0, 1, 0, 0], [-9.0, 34.1, 1, 0, 0, 0], [34, 34.1, -1, 0, 0, 0], [VX[1] - 14, 14.2, 1, 0, 0, 0], [-1.0, 31.2, 0, -1, 0, 0], [22, 31.4, 0, -1, 0, 0],
                   [VX[0] + 1.9, HY[1] - 26, 0, 1, 0, 1], [VX[3] - 1.9, HY[1] + 26, 0, -1, 0, 1], [VX[1] + 1.9, HY[0] + 14, 0, 1, 0, 1], [VX[1] - 1.9, HY[2] - 14, 0, -1, 0, 1], [VX[2] - 1.9, HY[2] - 14, 0, -1, 0, 1], [VX[2] + 1.9, HY[0] + 14, 0, 1, 0, 1]]
    P["posts"] = [[-2.8, -20.05, 0, 1, 6.3, 0], [5.0, -20.05, 0, 1, 9.7, 0], [14.6, -20.05, 0, 1, 6.3, 0], [-9.6, -20.05, 0, 1, 9.7, 0], [9.0, -20.0, 0, 1, 19.6, 1], [24.0, -20.0, 0, 1, 19.6, 1], [6.4, 16.3, 0, -1, 7.1, 1]]
    pl = lambda i, n, p, f, k: P["places"].append([i, n, round(p[0], 3), round(p[1], 3), f[0], f[1], k])
    pl("pawnshop", "Moreau's Loans", (2.2, -1.3), (0, 1), 0); pl("hideout", "Bell and Son, Motor Repairs", at(hide, -3, 5.4), (1, 0), 1)
    pl("cafe_till", "The Caper, till", at(cafe, -1.2, 2.3), (1, 0), 2); pl("hotel_desk", "Hotel Lantern, front desk", at(hot, 3.4, 2.2), (0, 1), 2); pl("newsstand", "Corner newsstand", (11.1, -18.6), (0, 1), 2); pl("truck", "Dray and Cartage truck", (23.6, 18.9), (0, 1), 2)
    pl("callbox_1", "Police call box, Nickel Street west", (-16.4, -2.7), (0, -1), 3); pl("callbox_2", "Police call box, Nickel Street east", (41.4, -17.6), (0, 1), 3)
    pl("secret_1", "A page behind the pipes", (-8.8, 12.7), (0, -1), 4); pl("secret_2", "The cat that wears a key", (5.2, 8.2), (0, -1), 4); pl("secret_3", "Chalk marks under the tracks", (VX[2] + 4.6, HY[1] + pitch * 1.5 - .9), (0, 1), 4); pl("secret_4", "The clock that is always wrong", (px + 5.4, py - 3.7), (0, 1), 4); pl("secret_5", "A bed under the water tower", (cx + 29.6, 27.5), (1, 0), 4)
    pl("garage_door", "The hideout from the street", at(hide, -3, -2.2), (1, 0), 5); pl("alley", "Alley behind the shop", (2.75, 13.4), (0, -1), 5); pl("square", "Lantern Square", (px + 5.4, py - 1.6), (0, -1), 5); pl("yard", "Loading yard", (19.8, 18.2), (0, 1), 5)
    cover()


def cover():
    """Places to hide behind, found from the boxes: long low things on their sides, posts and house corners from two sides."""
    def far(x, y): return math.hypot(x - 1, y + 2)
    def free(x, y, r=.3):
        for q in P["boxes"]:
            if q[5] >= 1.9: continue
            lx, ly = rot(x - q[0], y - q[1], -q[2])
            if math.hypot(max(0, abs(lx) - q[3]), max(0, abs(ly) - q[4])) < r: return False
        return not (abs(x) < 4.6 and -.4 < y < 11.3) and not (20.7 < x < 32.7 and -.5 < y < 4.7)
    C = P["cover"]
    def add(x, y, fx, fy, kind):
        if far(x, y) < 95 and free(x, y) and all(math.hypot(x - c[0], y - c[1]) > .75 for c in C): C.append([round(x, 2), round(y, 2), round(fx, 3), round(fy, 3), 0, kind])
    for q in P["boxes"]:
        x, y, a, hx, hy, z0, h, k, see = q
        if z0 > .1 or see or k == 3 or abs(x) > 130: continue
        if k in (1, 2) and (h > .7 and max(hx, hy) > .34):
            for sx, sy in ((0, 1), (0, -1), (1, 0), (-1, 0)):
                half, other = (hy, hx) if sx == 0 else (hx, hy)
                if other < .3: continue
                for u in ((-.6 * other, .6 * other) if other > 1 else (0,)):
                    dx, dy = rot(*((u, sy * (half + .42)) if sx == 0 else (sx * (half + .42), u)), a); fx, fy = rot(-sx, -sy, a); add(x + dx, y + dy, fx, fy, LOW if h < 1.35 else TALL)
        if k == 0 and h > 5:
            for sx in (-1, 1):
                for sy in (-1, 1):
                    for u, v, fx, fy in ((sx * (hx - .45), sy * (hy + .42), sx, 0), (sx * (hx + .42), sy * (hy - .45), 0, sy)):
                        dx, dy = rot(u, v, a); gx, gy = rot(fx, fy, a); ex, ey = rot(u + fx * 1.6, v + fy * 1.6, a)
                        if free(x + ex, y + ey, .5): add(x + dx, y + dy, gx, gy, TALL)


def models():
    """What the plan needs and the kit does not have, made with the kit's own tools."""
    import bpy
    from kit import buildings as B, ground, props  # noqa: F401  their paints
    from nr_mesh import Mesh as Plain
    T, put, C, out = B.T, B.put, "BldCast", []
    for name, open_ in (("SM_Bld_Garage", 0), ("SM_Bld_Hideout", 1)):
        r, m = random.Random(5 + open_), B.Mesh(name); W, D, top = 14, 12, 5.0
        B.shell(m, W, D, top, "Brick" if open_ else "BrickDark", 1, [".DAD"] if not open_ else [".D.D"], 4 + open_, gh=1.0, fh=3.4, parapet=.5, front_par=False, lot_windows="")
        gate, door, win = (-5.4, -.6, 0, 3.7), (1.2, 2.3, 0, 2.35), (3.2, 6.0, 1.05, 2.75)
        B.wall(m, -7, 7, 0, top + .5, [gate, door, win], "Brick" if open_ else "BrickDark")
        steps = [(-7.0, 7.0, .5, .75), (-5.2, 5.2, .75, 1.05), (-2.6, 2.6, 1.05, 1.4)]   # stepped gable
        for a, b, z0, z1 in steps: m.box(a, b, 0, .32, top + z0, top + z1, "Brick" if open_ else "BrickDark", "d"); m.box(a - .06, b + .06, -.05, .37, top + z1, top + z1 + .09, "BldLimeDark")
        B.mould(m, [(-.05, 4.55), (-.12, 4.62), (-.12, 4.72), (0, 4.8)], -7, 7, "BldLimeDark")
        for x in (-6.72, -.3, .9, 6.72): m.box(x - .24, x + .24, -.09, .02, 0, 4.55, "BldBrickSoot", "bd"); m.box(x - .28, x + .28, -.12, .02, 0, .5, "BldLimeDark", "bd")
        m.box(-5.7, -.35, -.06, .2, 3.7, 3.98, "Iron")                                   # steel over the gate
        for k in range(18): B.ball(m, .02, (-5.55 + k * .3, -.065, 3.84), "BldRust", 6, 3)
        for x in (-5.4, -.6): m.box(x - .07, x + .07, -.05, .3, 0, 3.7, "Iron", "d"); B.turn(m, [(.13, 0), (.13, .75), (.10, .82), (0, .84)], "BldGalv", (x + (.22 if x < -3 else -.22), -.42, 0), 12)
        B.reveal(m, *gate, .35, "BldBrickSoot", floor=False)
        if open_: m.tube([(-5.4, .42, 3.55), (-.6, .42, 3.55)], .20, "BldTin", 14); m.box(-5.35, -.65, .36, .40, 3.05, 3.5, "BldTin", "")   # rolled up
        else:
            for k in range(22): z = .02 + k * .165; m.box(-5.35, -.65, .20 - .02 * (k % 2), .26, z, z + .16, "BldTin", "b")
            m.box(-5.35, -.65, .15, .26, 0, .06, "Iron", "b"); m.box(-3.2, -2.8, .13, .18, .5, .56, "Brass", "b")
        B.reveal(m, *door, .22, "BldBrickSoot", floor=False); B.door_leaf(m, 1.2, 2.3, 0, 2.35, .16, "PaintGreen" if open_ else "BldDoorWorn"); m.face([(1.2, .5, 1), (2.3, .5, 1), (2.3, .5, 2.3), (1.2, .5, 2.3)], "BldBlindLit"); m.box(1.05, 2.45, -.12, .22, 0, .05, "BldLimeDark", "d")
        a, b, z0, z1 = win; B.reveal(m, a, b, z0, z1, .2, "BldBrickSoot"); B.frame(m, a, b, z0, z1, .06, .1, .16, "BldSash"); m.box(a - .1, b + .1, -.1, .1, z0 - .1, z0, "BldLimeDark", "b"); m.box(a - .15, b + .15, -.05, .05, z1, z1 + .2, "BldLimeDark", "b")
        for k in range(1, 5): x = a + (b - a) * k / 5; m.box(x - .015, x + .015, .11, .15, z0, z1, "BldSash", "td")
        for k in range(1, 3): z = z0 + (z1 - z0) * k / 3; m.box(a, b, .11, .15, z - .015, z + .015, "BldSash", "lr")
        for k in range(5):
            for j in range(3): x, z = a + (b - a) * k / 5, z0 + (z1 - z0) * j / 3; m.face([(x, .13, z), (x + (b - a) / 5, .13, z), (x + (b - a) / 5, .13, z + (z1 - z0) / 3), (x, .13, z + (z1 - z0) / 3)], r.choice(["BldBlock", "BldBlock", "GlassDark", "BldPrism", "BldBlindLit"]))
        m.box(-5.9, 6.3, -.11, 0, 4.02, 4.56, "Enamel", "b"); B.frame(m, -5.86, 6.26, 4.06, 4.52, .03, -.13, -.11, "BldGold")
        if open_: B.letters(m, "BELL & SON", -3.0, -.135, 4.13, .32, "BldGold", w=.26, t=.055, dep=.02); B.letters(m, "MOTOR REPAIRS", 3.1, -.13, 4.17, .24, "BldChina", w=.18, t=.04, dep=.018)
        else: B.letters(m, "DRAY & CARTAGE CO.", 0, -.13, 4.15, .29, "BldGold", w=.24, t=.05, dep=.02)
        for x in (-4.4, -1.6, 1.8, 4.6): B.goose_lamp(m, x, -.02, 4.62, .75)
        if open_:   # the room behind the gate
            B.inbox(m, -6.7, 6.7, .35, 11.7, .015, 4.7, "BldRender", "BldRender", "GndConcreteDark", "BldOak"); y = .36
            for p, q in (((-6.7, -5.4), (0, 4.7)), ((-.6, 6.7), (0, 4.7)), ((-5.4, -.6), (3.7, 4.7))): m.face([(p[1], y, q[0]), (p[0], y, q[0]), (p[0], y, q[1]), (p[1], y, q[1])], "BldRender")
            for sg in (-1, 1): m.box(*sorted((sg * 6.7, sg * 6.68)), .4, 11.7, 0, 1.3, "BldCast", "bd")
            m.box(-6.7, 6.7, 11.68, 11.7, 0, 1.3, "BldCast", "bd")
            for k in range(4): yy = 1.6 + k * 2.9; m.box(-6.7, 6.7, yy, yy + .14, 4.42, 4.7, "Iron", "lr"); m.bar((-6.7, yy + .07, 3.7), (-5.7, yy + .07, 4.42), .08, "Iron"); m.bar((6.7, yy + .07, 3.7), (5.7, yy + .07, 4.42), .08, "Iron")
            for x, yy in ((-3, 4), (-3, 9), (3.6, 6.8)): B.pendant(m, x, yy, 4.42, 3.5, .26)
            m.box(.4, 5.6, 11.0, 11.7, .86, .94, "BldOak"); m.box(.5, 5.5, 11.1, 11.68, .1, .16, "BldOak")
            for x in (.45, 2.0, 3.6, 5.45): m.box(x, x + .1, 11.05, 11.65, 0, .86, "BldOak", "td")
            m.box(1.0, 5.0, 11.64, 11.68, 1.25, 2.5, "BldWalnut", "b")                    # tool board
            for k in range(13): x = 1.2 + k * .29; h = r.uniform(.25, .6); m.box(x, x + .05, 11.60, 11.64, 2.3 - h, 2.3, r.choice(["Chrome", "BldGalv", "Iron"]), "b"); m.box(x - .03, x + .08, 11.59, 11.64, 2.3 - h, 2.36 - h, "Chrome", "b")
            m.box(1.0, 1.5, 11.15, 11.5, .94, 1.25, "BldRedSeat"); B.turn(m, [(.06, 0), (.06, .2), (0, .24)], "BldGalv", (2.4, 11.3, .94), 10); m.box(3.0, 3.35, 11.2, 11.45, .94, 1.16, "BldBake"); m.box(3.05, 3.3, 11.19, 11.2, 1.0, 1.12, "BldDial", "b")
            for yy in (6.0, 7.65, 9.3):
                for x in (5.95, 6.6): m.box(x, x + .06, yy, yy + .06, 0, 1.9, "Iron", "d")
            for z in (.25, .8, 1.35, 1.88):
                m.box(5.92, 6.68, 5.98, 9.38, z, z + .03, "BldOak")
                for k in range(6): yy = 6.15 + k * .54; h = r.uniform(.16, .38); m.box(6.05, 6.5, yy, yy + r.uniform(.2, .42), z + .03, z + .03 + h, r.choice(["BldClay", "BldTin", "BldGalv", "PaintGreen", "BldWalnut", "BldLinen"]), "d")
            m.box(2.6, 4.6, 6.4, 7.4, .74, .80, "BldOak"); [m.box(x, x + .07, yy, yy + .07, 0, .74, "BldOak", "td") for x in (2.68, 4.45) for yy in (6.48, 7.25)]   # the planning table
            s = B.Mesh("p"); s.box(-.55, .55, -.36, .36, 0, .004, "BldLinen", "d"); [s.box(-.5 + k * .2, -.485 + k * .2, -.33, .33, .004, .006, "BldVitro", "d") for k in range(6)]; [s.box(-.5, .5, -.3 + k * .2, -.285 + k * .2, .004, .006, "PaintRed" if k == 1 else "BldVitro", "d") for k in range(4)]; put(m, s, T(3.5, 6.9, .80, 8))
            put(m, B.cup(), T(4.3, 7.15, .80)); put(m, B.cup(), T(2.8, 6.6, .80, 70)); put(m, B.radio(1), T(4.35, 6.6, .80, 200))
            for x, yy, c in ((-6.3, 11.1, "BldGalv"), (5.95, 1.6, "PaintGreen"), (6.3, 2.05, "BldRust")): B.turn(m, [(.29, 0), (.29, .02), (.275, .04), (.275, .28), (.29, .30), (.275, .32), (.275, .56), (.29, .58), (.275, .60), (.275, .84), (.29, .86), (.27, .88), (0, .875)], c, (x, yy, .015), 18)
            for k in range(4): B.turn(m, [(.22, 0), (.33, .02), (.34, .09), (.33, .16), (.22, .18), (.20, .09), (.22, 0)], "Rubber", (-6.2, 9.7, .02 + k * .185), 18, top=False)
            m.box(-4.6, -1.4, 2.6, 2.95, .02, .05, "BldTin"); m.box(-6.66, -6.62, 2.5, 5.7, 1.5, 2.9, "BldVitro", "l"); m.box(-6.62, -6.61, 2.7, 5.5, 1.62, 2.78, "BldLinen", "l")  # map of the city
            for k in range(6): m.box(-6.61, -6.605, 2.8 + k * .48, 2.83 + k * .48, 1.66, 2.74, "BldVitro", "l")
            for k in range(3): m.box(-6.61, -6.604, 2.75, 5.45, 1.85 + k * .32, 1.87 + k * .32, "BldVitro" if k != 1 else "PaintRed", "l")
        out.append(B.done(m))
    m = Plain("SM_Barricade")   # sawhorse with a lamp
    for x in (-1.2, 1.2):
        for s in (-1, 1): m.bar((x, s * .32, 0), (x, 0, 1.02), .07, "BldOak")
    for z in (.72, 1.02):
        m.box(-1.45, 1.45, -.05, -.02, z - .09, z + .09, "BldLinen")
        for k in range(5): x = -1.3 + k * .6; m.face([(x, -.054, z - .09), (x + .26, -.054, z - .09), (x + .4, -.054, z + .09), (x + .14, -.054, z + .09)], "PaintRed")
    m.lathe([(.07, 0), (.08, .03), (.08, .06), (.06, .08)], "Iron", (0, -.02, 1.11), 10); m.lathe([(.055, 0), (.062, .06), (.055, .12)], "TailGlow", (0, -.02, 1.19), 10); m.lathe([(.07, 0), (.03, .05)], "Iron", (0, -.02, 1.31), 10); out.append(m.finish())
    m = Plain("SM_Yards")       # the ground behind the houses, cut round the alleys
    z = -.004
    b = P["bounds"]; m.face([(b[0] - 40, b[1] - 60, -.27), (b[2] + 40, b[1] - 60, -.27), (b[2] + 40, b[3] + 60, -.27), (b[0] - 40, b[3] + 60, -.27)], "GndTar")   # nothing shows through a joint
    for q in P["yards"]:
        x0, x1 = q["x0"], q["x1"]; b = BLOCK[q["block"][0]], ROWS[q["block"][1]]; y0, y1 = b[1]
        for lo, hi in ((y0 + .0, y0 + 12.16), (y0 + 16.14, y1 - 16.14), (y1 - 12.16, y1)):   # each strip reaches over the alley's bed and turns down there
            for e in (lo, hi): m.face([(x0, e, z), (x1, e, z), (x1, e, z - .06), (x0, e, z - .06)], "GndConcreteDark")
            n, k = round((x1 - x0) / 6), max(1, round((hi - lo) / 6))
            for i in range(n):
                for j in range(k): a, c, e, g = x0 + (x1 - x0) * i / n, x0 + (x1 - x0) * (i + 1) / n, lo + (hi - lo) * j / k, lo + (hi - lo) * (j + 1) / k; m.face([(a, e, z), (c, e, z), (c, g, z), (a, g, z)], "GndConcreteDark")
    out.append(m.finish())
    for o in out: o.location = (0, 0, 0)
    return out


furnish()
b0 = P["bounds"]
for x, y, hx, hy in ((b0[0] - 1, (b0[1] + b0[3]) / 2, 1, (b0[3] - b0[1]) / 2 + 2), (b0[2] + 1, (b0[1] + b0[3]) / 2, 1, (b0[3] - b0[1]) / 2 + 2), ((b0[0] + b0[2]) / 2, b0[1] - 1, (b0[2] - b0[0]) / 2 + 2, 1), ((b0[0] + b0[2]) / 2, b0[3] + 1, (b0[2] - b0[0]) / 2 + 2, 1)): box(x, y, 0, hx, hy, 20)
# the pawnshop's own walls, round the room that Room knows; the window hides nobody, the wall above it does
for x0, x1, y0, y1, z0, z1, see in ((-4.5, -4.2, -.35, 11.2, 0, 15.7, 0), (4.2, 4.5, -.35, 11.2, 0, 15.7, 0), (-4.2, -3.75, -.35, -.02, 0, 15.7, 0), (-3.75, 1.15, -.35, -.02, 0, 2.66, 1), (1.15, 1.6, -.35, -.02, 0, 15.7, 0), (2.8, 4.2, -.35, -.02, 0, 15.7, 0),
                                    (-3.75, 2.8, -.35, -.02, 2.66, 15.7, 0), (-4.2, 2.3, 11.02, 11.2, 0, 15.7, 0), (3.2, 4.2, 11.02, 11.2, 0, 15.7, 0), (2.3, 3.2, 11.02, 11.2, 2.1, 15.7, 0), (-4.2, 4.2, -.02, 11.02, 3.6, 15.7, 0)):
    box((x0 + x1) / 2, (y0 + y1) / 2, 0, (x1 - x0) / 2, (y1 - y0) / 2, z1, z0, 3, see)


def out():
    json.dump(P, open(os.path.join(HERE, "kit_data", "district.json"), "w"), separators=(",", ":"))
    f = lambda v: (f"{v:.3f}".rstrip("0") + ("0" if f"{v:.3f}".rstrip("0").endswith(".") else "")) + "f"
    T = lambda rows, w=6: ",\n\t".join(", ".join(rows[i:i + w]) for i in range(0, len(rows), w))
    sit = lambda s: "{{" + f(s[0]) + ", " + f(s[1]) + "}, {" + f(s[2]) + ", " + f(s[3]) + "}, " + f(s[4]) + f", {s[5]}" + "}"
    cars = ["{{" + f(c["x"]) + ", " + f(c["y"]) + "}, {" + f(math.cos(math.radians(c["yaw"]))) + ", " + f(math.sin(math.radians(c["yaw"]))) + "}, " + str({"SM_Sedan": 0, "SM_Sedan_Maroon": 1, "SM_Taxi": 2, "SM_PoliceCar": 3, "SM_DeliveryTruck": 4}[c["n"]]) + "}" for c in P["cars"]]
    lane = lambda l: "{{" + f(l["a"][0]) + ", " + f(l["a"][1]) + "}, {" + f(l["b"][0]) + ", " + f(l["b"][1]) + "}, {" + ", ".join(str(v) for v in (l["next"] + [-1] * 3)[:3]) + "}, " + f(l["speed"]) + f", {'true' if l['walk'] else 'false'}, {l['j']}, {l['ns']}, {l['kind']}" + "}"
    b = P["bounds"]
    s = f"""// Generated by Art/district.py from the same plan as the picture. Do not edit by hand.
// Metres in the shop's frame. Boxes: middle, turn in degrees, half sizes, bottom, top, kind (0 building, 1 prop, 2 post, 3 the shop's walls), see-through.
#pragma once
namespace nr {{ namespace district {{

struct XY {{ float X, Y; }};
struct BoxDef {{ float X, Y, Yaw, HX, HY, Z0, Z1; int Kind; int See; }};
struct SpotDef {{ XY At, Face; float Z; int Kind; }};
struct CarDef {{ XY At, Face; int Model; }};                      // 0 black sedan, 1 maroon sedan, 2 taxi, 3 squad car, 4 delivery truck
struct LaneDef {{ XY A, B; int Next[3]; float Speed; bool bWalk; int Junction, NorthSouth, Kind; }};
struct PlaceDef {{ const char* Id; const char* Name; XY At, Face; int Kind; }};
constexpr float MinX = {f(b[0])}, MinY = {f(b[1])}, MaxX = {f(b[2])}, MaxY = {f(b[3])};
constexpr float Floors[][5] = {{{", ".join("{" + ", ".join(f(v) for v in r) + "}" for r in P["floors"])}}}; // x0, y0, x1, y1, height
constexpr XY Roads[][2] = {{{", ".join("{{" + f(r["x0"]) + ", " + f(r["y0"]) + "}, {" + f(r["x1"]) + ", " + f(r["y1"]) + "}}" for r in P["roads"])}}};

constexpr BoxDef Boxes[] = {{
	{T(["{" + ", ".join(f(v) for v in q[:7]) + f", {q[7]}, {q[8]}" + "}" for q in P["boxes"]], 5)}
}};
constexpr CarDef Cars[] = {{
	{T(cars, 5)}
}};
constexpr SpotDef Cover[] = {{
	{T([sit(q) for q in P["cover"]] or ["{{0.f, -1.f}, {0.f, 1.f}, 0.f, 2}"], 5)}
}};
constexpr SpotDef Spawns[] = {{
	{T([sit(q) for q in P["spawns"]], 5)}
}};
constexpr SpotDef Posts[] = {{
	{T([sit(q) for q in P["posts"]], 5)}
}};
constexpr PlaceDef Places[] = {{
	{T(['{"' + q[0] + '", "' + q[1] + '", {' + f(q[2]) + ", " + f(q[3]) + "}, {" + f(q[4]) + ", " + f(q[5]) + f"}}, {q[6]}" + "}" for q in P["places"]], 2)}
}};
constexpr LaneDef Lanes[] = {{
	{T([lane(q) for q in P["lanes"]], 3)}
}};

}} }} // namespace nr::district
"""
    open(os.path.join(CORE, "NRDistrictMap.h"), "w").write(s)
    print("DISTRICT", {k: len(v) for k, v in P.items() if isinstance(v, list)}, "header", len(s) // 1024, "KB")


if __name__ == "__main__": out()
