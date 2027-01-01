"""The open district of Port Sorrow, laid out in the rules frame (metres, x east, y north, shop floor at 0).
One plan makes everything: Art/kit_data/district.json for the picture, Core/NRDistrictMap.h for collision, sight, paths, roads and spots.
Run:  python3 Art/district.py          (needs no Blender)"""
import json
import math
import os
import random
import hideout as home
HERE = os.path.dirname(os.path.abspath(__file__))
CORE = os.path.join(HERE, "..", "Source", "NickelRain", "Core")

# Street centres and the blocks between them. Blocks end where the pavements end.
VX, HY = (-96.16, -27.72, 52.72, 109.16), (-78.54, -10.1, 58.34)
BLOCK = {"A": (-85.94, -37.94), "B": (-17.5, 42.5), "C": (62.94, 98.94)}
ROWS = {"S": (-68.44, -20.2), "N": (0.0, 48.24)}
EDGE, WALK, KERB = 10.1, 1.5, 6.22           # centre of the road to the walls; pavement walkers' line from the wall; kerb line
WIDTH = {"Tenement": 13.0, "Hotel": 12.0, "VelvetHour": 14.0, "Cafe": 10.0, "Pawnshop": 9.0, "Garage": 14.0, "Bank": 19.0, "Ferry": 18.0, "Power": 26.0, "Radio": 14.0, "Pier": 20.0}
TOPS = {"Tenement": 22.3, "Hotel": 24.8, "VelvetHour": 18.0, "Cafe": 19.1, "Pawnshop": 15.7, "Garage": 6.4, "Bank": 18.0, "Ferry": 10.0, "Power": 16.0, "Radio": 16.0, "Pier": 9.0}
DEPTH = 12.0
TOWER = {"bank": (3.5, 6.0, 46.0), "ferry": (0.0, 8.0, 40.0), "power": (0.0, 16.0, 50.0), "radio": (0.0, 6.0, 54.0), "pier": (0.0, 18.0, 38.0)}    # what is seen from afar, in the house's own frame: x, y, height
rnd = random.Random(1952)
P = {"boxes": [], "buildings": [], "tiles": [], "props": [], "cars": [], "lamps": [], "lights": [], "lanes": [], "cover": [], "spawns": [], "posts": [], "places": [], "roads": [], "yards": [], "doors": [], "ways": [], "landmarks": [], "teach": []}
NAMES = {"H": ("Cannery Street", "Canal Street", "Chandler Street"), "V": ("Quay Road", "Union Avenue", "Railway Avenue", "Foundry Road")}
CUT, COURT = 12.5, -53.2                     # where one drives through the two openings in the rows on Canal Street
LOW, TALL = 1, 2


def rot(x, y, deg):
    a = math.radians(deg); return x * math.cos(a) - y * math.sin(a), x * math.sin(a) + y * math.cos(a)


def at(o, x, y):
    dx, dy = rot(x, y, o["yaw"]); return o["x"] + dx, o["y"] + dy


def box(x, y, yaw, hx, hy, h, z0=0.0, kind=0, see=False):
    """kind 0 building, 1 prop, 2 thin post; see: does not hide anybody"""
    P["boxes"].append([round(v, 3) for v in (x, y, yaw, hx, hy, z0, h)] + [kind, int(see)])


STEP3 = bool(os.environ.get("NR_STEP3"))   # the coat shop of Ackerly and Canal Hardware as rooms one walks into (Art/coats.py, Art/hardware.py). Set it to True when the rules want them; until then the map stays as it is
SHOPS = {(24.0, -20.2): "coats", (-68.94, -20.2): "hardware"}


def building(kind, x, y, yaw, variant=0, solid=True, wide=0, **k):
    """x, y: middle of the front wall; yaw 0 looks south, 90 east, 180 north, -90 west."""
    if STEP3 and (round(x, 2), y) in SHOPS: k.update(room=SHOPS[round(x, 2), y], id=SHOPS[round(x, 2), y]); solid = True
    b = {"kind": kind, "x": round(x, 3), "y": round(y, 3), "yaw": yaw, "v": variant, **k}; P["buildings"].append(b)
    w, top = WIDTH[kind] / 2 + wide, TOPS[kind]; whole = (-w, w, 0, DEPTH, 0, top, 0, 0); a, c, d, z = PORCH.get(kind, (0, 0, 0, 0)); first = len(P["boxes"])
    for q in ROOMS[k["room"]] if "room" in k else () if not solid else [whole] if not d else [(-w, a, 0, DEPTH, 0, top, 0, 0), (c, w, 0, DEPTH, 0, top, 0, 0), (a, c, d, DEPTH, 0, top, 0, 0), (a, c, 0, d, z, top, 0, 0)]:
        cx, cy = at(b, (q[0] + q[1]) / 2, (q[2] + q[3]) / 2); box(cx, cy, yaw + (q[8] if len(q) > 8 else 0), (q[1] - q[0]) / 2, (q[3] - q[2]) / 2, q[5], q[4], q[6], q[7])
    if d and solid and "room" not in k: WHOLE.update({first + i: [*map(lambda v: round(v, 3), at(b, 0, DEPTH / 2)), yaw, w, DEPTH / 2, 0, top, 0, 0] if not i else None for i in range(4)})
    booth = [(-.60, .60, -.36, 2.5, 1, 1, .86)] if STEP3 and kind == "VelvetHour" and abs(x - 13.7) < .1 and abs(y) < .1 else []  # its ticket box, Art/ticketbox.py
    for x0, x1, y0, h, kd, see, *y1 in FRONT[kind if k.get("room") not in ("hotel", "coats") else "Lobby"] + booth: y1 = y1[0] if y1 else 0; cx, cy = at(b, (x0 + x1) / 2, (y0 + y1) / 2); box(cx, cy, yaw, (x1 - x0) / 2, (y1 - y0) / 2, h, 0, kd, see)
    return b


# Doors that lie back from the street: from where to where, how deep, how high the opening. One can step in as far as the door.
PORCH = {"VelvetHour": (-1.56, 1.56, 1.5, 3.0), "Cafe": (-3.12, -1.68, .78, 3.0)}
WHOLE = {}   # the first piece of a house with such a door stands for all of it when cover is looked for, the others for nothing


# What stands on the pavement in front of a house, as it is drawn: x0, x1, how far out, height, kind, see-through, and how far in if not to the wall. Nobody walks into it and no eye looks out of it.
FRONT = {"Tenement": [(-1.24, 1.24, -1.2, 1.0, 1, 1), (4.06, 5.32, -1.0, .52, 1, 1), (-6.4, -6.0, -.29, .8, 2, 1), (6.1, 6.2, 12.0, 21, 2, 1, 12.09)], "Hotel": [(-1.64, 1.64, -.94, .6, 1, 1), (-1.62, -1.3, -.9, 1.04, 1, 1), (1.3, 1.62, -.9, 1.04, 1, 1)], "Lobby": [], "Cafe": [], "Pawnshop": [(-3.78, 1.18, -.32, 2.66, 3, 1)],
         "VelvetHour": [(-4.42, -3.58, -.46, 3.2, 1, 1), (3.58, 4.42, -.46, 3.2, 1, 1), (-1.36, -1.2, -.42, 1.02, 2, 1, 1.05), (1.2, 1.36, -.42, 1.02, 2, 1, 1.05)], "Garage": [(-5.32, -5.04, -.56, .84, 2, 1), (-.96, -.68, -.56, .84, 2, 1)], "Bank": [(-7.2, 7.2, -.9, .6, 1, 1), (-9.9, 9.9, -.4, 17, 0, 0)], "Ferry": [], "Power": [(-13.05 + 3.6 * k, -12.15 + 3.6 * k, -.3, 13.0, 0, 0) for k in range(8)], "Radio": [], "Pier": []}


# Houses one can walk into, as boxes in the house's own frame: x0, x1, y0, y1, bottom, top, kind, see-through.
ROOMS = {
    "cafe": [(-5, 5, 4, 12, 0, 19.1, 0, 0), (-5, 5, 0, 4, 3.3, 19.1, 0, 0), (-5, -4.7, 0, 4, 0, 3.3, 0, 0), (4.7, 5, 0, 4, 0, 3.3, 0, 0), (-4.7, -3.12, -.06, .16, 0, .67, 1, 0), (-1.68, 4.7, -.06, .16, 0, .67, 1, 0), (-4.7, -3.12, 0, .12, .67, 3.3, 1, 1), (-1.68, 4.7, 0, .12, .67, 3.3, 1, 1),
             (-3.2, -3.1, .16, .85, 0, .67, 1, 0), (-1.7, -1.6, .16, .85, 0, .67, 1, 0), (-3.18, -2.98, .79, .88, 0, 3.3, 1, 1), (-1.82, -1.62, .79, .88, 0, 3.3, 1, 1), (-.8, 4.7, 1.95, 2.62, 0, 1.05, 1, 0), (-4.7, -3.52, .75, 2.9, 0, 1.12, 1, 0), (-.6, 4.7, 3.5, 4, 0, 1.7, 1, 0)] + [(-.42 + .82 * k, -.08 + .82 * k, 1.35, 1.69, 0, .74, 1, 0) for k in range(6)] + [(-1.33, -1.23, 2.81, 2.91, 0, 1.97, 2, 1)],
    "hotel": [(-6, 6, 4.6, 12, 0, 24.8, 0, 0), (-6, 6, 0, 4.6, 3.2, 24.8, 0, 0), (-6, -5.75, 0, 4.6, 0, 3.2, 0, 0), (5.75, 6, 0, 4.6, 0, 3.2, 0, 0), (-5.75, -1.0, -.05, .36, 0, .7, 1, 0), (1.0, 5.75, -.05, .36, 0, .7, 1, 0), (-5.75, -5.35, 0, .46, .7, 3.2, 1, 0), (-3.85, -3.35, 0, .46, .7, 3.2, 1, 0), (-1.85, -1.0, 0, .62, .7, 3.2, 1, 0), (1.0, 1.85, 0, .62, .7, 3.2, 1, 0), (3.35, 3.85, 0, .46, .7, 3.2, 1, 0), (5.35, 5.75, 0, .46, .7, 3.2, 1, 0),
              (-1.64, -1.02, -.94, .0, 0, 1.04, 1, 0), (1.02, 1.64, -.94, .0, 0, 1.04, 1, 0), (1.62, 5.18, 2.62, 3.3, 0, 1.6, 1, 0), (2.02, 2.3, 2.76, 3.02, 1.6, 2.15, 1, 0), *((x, x + 1.5, -.02, .2, .7, 3.2, 1, 1) for x in (-5.35, -3.35, 1.85, 3.85)), (-5.11, -4.27, 1.88, 2.68, 0, .8, 1, 0, 40), (-3.03, -2.19, 1.8, 2.56, 0, .8, 1, 0, -37), (-3.95, -3.3, 1.95, 2.6, 0, .55, 1, 0), (-4.1, -3.1, 3.5, 4.4, 0, .8, 1, 0), *((x - .42, x + .42, y - .42, y + .42, 0, 1.6, 1, 0, a) for x, y in ((-5.3, 1.1), (5.3, 1.0), (-1.45, 3.9)) for a in (0, 45))],
    # Ackerly, Coats and Furs, house at (24, -20.2): a shop of 8.4 x 6.7 m, behind it the workroom with the back door at x -2.4
    "coats": [(-6.5, 6.5, 0, 12, 3.34, 22.3, 0, 0), (-6.5, -3.05, 0, .17, 0, 3.34, 0, 0), (-1.75, -1.5, 0, .17, 0, 3.34, 0, 0), (-1.55, 2.05, -.10, 1.20, 0, .51, 1, 0), (-1.55, 2.05, -.10, .05, .51, 3.34, 1, 1), (-1.4, 1.9, .3, 1.2, .51, 2.3, 1, 1), (2.0, 2.2, 0, .17, 0, 3.34, 0, 0), (2.2, 6.5, 0, 12, 0, 3.34, 0, 0), (-6.5, -6.2, .17, 7.0, 0, 3.34, 0, 0),
              (-6.5, -3.1, 7.0, 7.15, 0, 3.34, 0, 0), (-3.1, -2.74, 6.98, 7.17, 0, 2.3, 1, 0), (-1.9, 2.2, 7.0, 7.15, 0, 3.34, 0, 0), (-3.18, -3.04, .17, .88, 0, 3.34, 1, 1), (-1.76, -1.62, .17, .88, 0, 3.34, 1, 1), (-2.99, -2.83, .88, 2.05, 0, 2.42, 2, 1), (-6.2, -3.48, .17, .66, 0, 1.15, 1, 1),
              (-1.05, 1.75, 5.0, 5.62, 0, 1.03, 1, 0), (1.05, 1.75, 5.0, 5.62, 1.03, 1.7, 2, 1), (1.5, 2.2, 1.5, 4.5, 0, 1.75, 1, 0), (-6.2, -5.56, 1.45, 3.6, 0, 1.75, 1, 0), (-4.91, -4.09, 4.34, 5.16, 0, .46, 1, 0), (-5.3, -5.0, 3.9, 4.2, 0, 1.6, 2, 1), (-1.5, 2.0, 6.66, 7.0, 1.4, 2.9, 1, 0),
              (-6.5, -4.6, 7.15, 12, 0, 3.34, 0, 0), (-.9, 2.2, 7.15, 12, 0, 3.34, 0, 0), (-4.6, -.9, 11.7, 12, 0, 3.34, 0, 0), (-1.4, -.9, 7.6, 10.2, 0, 2.5, 1, 0), (-4.5, -3.85, 8.4, 9.6, 0, 1.1, 1, 0), (-4.1, -3.7, 10.3, 10.7, 0, 1.6, 1, 0)],
    # Canal Hardware, the cafe house at (-68.94, -20.2): a shop of 9.4 x 7.1 m, behind it the storeroom with the back door at x -2.4
    "hardware": [(-5, 5, 0, 12, 3.34, 19.1, 0, 0), (-5, -4.6, 0, 12, 0, 3.34, 0, 0), (4.6, 5, 0, 12, 0, 3.34, 0, 0), (-4.7, -4.6, .31, 7.4, 0, 3.34, 0, 0), (-4.62, -3.38, -.08, 1.0, 0, .67, 1, 0), (-4.62, -3.38, -.08, .17, .67, 3.34, 1, 1), (-4.6, -3.42, .17, .95, .67, 2.3, 1, 1), (-3.44, -2.98, -.12, .90, 0, 3.34, 0, 1), (-1.82, -1.36, -.12, .90, 0, 3.34, 0, 1),
                 (-1.42, 4.62, -.08, 1.0, 0, .67, 1, 0), (-1.42, 4.62, -.08, .17, .67, 3.34, 1, 1), (-1.36, 4.6, .17, .95, .67, 2.3, 1, 1), (-2.99, -2.83, .88, 2.07, 0, 2.42, 2, 1), (-4.69, -4.22, 1.27, 5.64, 0, 2.4, 1, 0), (4.20, 4.69, 1.3, 4.6, 0, 1.9, 1, 0), (.15, 3.05, 2.2, 3.1, 0, 1.3, 1, 0), (.22, 1.84, 3.36, 3.88, 0, .62, 1, 0), (-.68, 3.28, 4.98, 5.72, 0, 1.05, 1, 0),
                 (-5, -3.1, 7.4, 7.55, 0, 3.34, 0, 0), (-3.1, -2.98, 7.34, 7.55, 0, 2.3, 1, 0), (-1.9, 5, 7.4, 7.55, 0, 3.34, 0, 0), (-1.72, 4.69, 6.93, 7.4, 0, 1.54, 1, 0), (3.70, 4.24, 6.74, 7.0, 0, 2.7, 2, 1), (-5, -4.6, 7.55, 12, 0, 3.34, 0, 0), (-.9, 5, 7.55, 12, 0, 3.34, 0, 0), (-4.6, -.9, 11.7, 12, 0, 3.34, 0, 0), (-1.37, -.9, 7.68, 10.62, 0, 2.5, 1, 0), (-4.6, -3.92, 8.28, 9.82, 0, 1.15, 1, 0)],
    "hideout": home.build()["boxes"],
}


# name: half length, half width, height, z0, kind, see through
SOLID = {"SM_StreetLamp": (.2, .2, 3.4, 0, 2, 0), "SM_PhoneBooth": (.5, .5, 2.6, 0, 1, 0), "SM_Mailbox": (.28, .26, 1.22, 0, 1, 0), "SM_Hydrant": (.2, .2, .79, 0, 1, 0), "SM_TrashCan": (.3, .3, .89, 0, 1, 0),
         "SM_Crate": (.4, .4, .74, 0, 1, 0), "SM_Newsstand": (1.4, .76, 2.7, 0, 1, 0), "SM_Dumpster_Period": (1.42, .52, 1.21, 0, 1, 0), "SM_Bench": (.88, .35, .85, 0, 1, 0), "SM_FireAlarmBox": (.17, .17, 1.97, 0, 2, 0),
         "SM_TrafficSignal": (.18, .18, 3.7, 0, 2, 0), "SM_StreetClock": (.22, .22, 4.2, 0, 2, 0), "SM_CrateStack": (.52, .37, 1.0, 0, 1, 0), "SM_TrunkStack": (.54, .32, 1.15, 0, 1, 0), "SM_SteamVent": (.27, .27, 1.71, 0, 2, 1), "SM_AlleyPipes": (1.47, .16, 2.2, 0, 1, 1), "SM_RugRack": (1.45, .1, 2.3, 1.2, 1, 0), "SM_PosterSet": None}
OFFSET = {"SM_SteamVent": (.26, .03), "SM_AlleyPipes": (.03, -.14), "SM_Newsstand": (0, -.22), "SM_Dumpster_Period": (.15, -.09)}


# What sticks out of a thing beyond its one box: middle, turn, half sizes, bottom, top. The open leaves of the newsstand, the ladder of the water tower.
MORE = {"SM_Newsstand": [(-1.63, -.70, 28.6, .33, .07, 0, 1.95), (1.63, -.70, -28.6, .33, .07, 0, 1.95)], "SM_WaterTower": [(0, 0, 0, 1.5, 1.5, 0, 3.4, 1), (0, -1.95, 0, .3, .06, 0, 3.4)]}


def prop(name, x, y, yaw=0, z=0.0, **k):
    e = {"n": name, "x": round(x, 3), "y": round(y, 3), "z": round(z, 3), "yaw": yaw, **k}; P["props"].append(e); s = SOLID.get(name)
    if s and z < 1:
        hx, hy, h, z0, kind, see = s; cx, cy = at(e, *OFFSET.get(name, (0, 0))); box(cx, cy, yaw, hx, hy, h, z0, kind, bool(see))
    for x_, y_, a, hx, hy, z0, h, *see in MORE.get(name, ()) if z < 1 else (): cx, cy = at(e, x_, y_); box(cx, cy, yaw + a, hx, hy, h, z0, 1, bool(see))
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
        if k.startswith("gap"): x += float(k[4:]); continue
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
    row(["Tenement:1", "Tenement:2", "gap:10", "Hotel:1"], A[0], 0, 0); row(["VelvetHour:1", "Hotel:2", "Hotel:0", "Cafe:0"], A[0], N[1], 180)
    row(["Tenement:0", "Tenement:2", "Cafe:1"], C[0], 0, 0); row(["Cafe:2", "Tenement:1", "Tenement:0"], C[0], N[1], 180)
    row(["Hotel:1", "Cafe:1", "Tenement:2", "Tenement:0"], A[0], S[1], 180); row(["Tenement:2", "Cafe:0", "Hotel:2", "Tenement:0"], A[0], S[0], 0)
    row(["Tenement:0", "Hotel:2", "gap:10", "Tenement:1", "Hotel:0"], B[0], S[1], 180); row(["Tenement:1", "Tenement:2", "Hotel:0", "Cafe:0", "Hotel:1"], B[0], S[0], 0)
    building("Bank", C[1] - 9.5, S[1], 180, 0, wide=.4, id="bank"); row(["Cafe:1", "Tenement:0", "Tenement:2"], C[0], S[0], 0)
    building("Garage", 6.2, 16.4, 0, 2); building("Garage", 13, S[0] + 16.4, 0, 0)
    # between the two rows of every block: side houses on the avenues, alleys, yards
    for b, (x0, x1) in BLOCK.items():
        for r, (y0, y1) in ROWS.items():
            m = (y0 + y1) / 2; a = b + r
            west = {"AN": "Garage:1", "BN": "Tenement:2", "CN": "Tenement:1", "AS": "Tenement:0", "BS": "Tenement:1", "CS": "Garage:0"}[a]
            east = {"AN": "Tenement:0", "BN": "Hotel:2", "CN": None, "AS": "Garage:0", "BS": "Tenement:2", "CS": None}[a]
            for k, x, yaw in ((west, x0, -90), (east, x1, 90)):
                if k: kind, v = k.split(":"); building(kind, x, m, yaw, int(v), **({"id": "hideout", "room": "hideout"} if a == "AN" and yaw == -90 else {}))
            P["yards"].append({"x0": x0, "x1": x1, "y0": y0 + 12, "y1": y1 - 12, "block": a})


blocks()


# ---------------------------------------------------------------- roads
# Ways for cars from one alley to the other, through the yards: block and x. The two openings on Canal Street end in the nearer alley.
GATE = (ROWS["N"][0] + ROWS["N"][1]) / 2 + 3    # the garage's gates: one line from Quay Road through the house into the yard
LINKS = {"AN": [COURT, -58.0], "BN": [27.0], "CN": [79.4], "AS": [-60.0], "BS": [CUT, 27.2], "CS": [81.0]}
ONLY = {("BS", CUT): round(ROWS["S"][1] - 14.15, 3), ("AN", COURT): round(ROWS["N"][0] + 14.15, 3), ("AN", -58.0): round(ROWS["N"][1] - 14.15, 3)}       # these join only the alley nearer to Canal Street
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


MOUTH, NEAR, FAR = 8.3, 6.4, 10.2            # where an alley's lane ends, from the middle of the street; the two turns from there onto its lanes
def back_lanes():
    """Slow lanes through alleys, openings, yards and the garage, joined to one another and to both lanes of every street they meet. Traffic does not use them.
    A lane that ends on a street lane, or leaves one (its last number, From), does so anywhere along it."""
    L, E, node = P["lanes"], [], {}; V = lambda i, y, s: ("V", i, y, s); H = lambda k, x, s: ("H", k, x, s)
    def n(x, y): k = (round(x, 3), round(y, 3)); node.setdefault(k, []); return k
    for a in P["alleys"]:
        i = list(BLOCK).index(a["block"][0]); stops = [V(i, a["c"], 1)] + [n(x, a["c"]) for x in LINKS[a["block"]] if (a["block"], x) not in ONLY or a["c"] == ONLY[a["block"], x]] + [V(i + 1, a["c"], -1)]; E += list(zip(stops, stops[1:]))
    for b, xs in LINKS.items():
        y0, y1 = ROWS[b[1]]; lo, hi = y0 + 14.15, y1 - 14.15
        for x in xs:
            if x == COURT: E += [(n(-56.9, GATE), V(0, GATE, 1))]
            elif (b, x) not in ONLY: E.append((n(x, lo), n(x, hi)))
    E += [(H(1, CUT, -1), n(CUT, ROWS["S"][1] - 14.15)), (H(1, COURT, 1), n(COURT, ROWS["N"][0] + 14.15))]
    for a, b in E:
        for p, q in ((a, b), (b, a)):
            if p in node: node[p].append(q)
    def spot(s): t, i, u, side = s; return (VX[i] + side * MOUTH, u) if t == "V" else (u, HY[i] + side * MOUTH)
    unit = lambda a, b: (lambda d: ((b[0] - a[0]) / d, (b[1] - a[1]) / d))(math.dist(a, b)); add = lambda a, d, r: (a[0] + d[0] * r, a[1] + d[1] * r)
    where = lambda s: s if s in node else spot(s); R = 6.0; edge = {}
    def lane(a, b, nxt, speed, turn, frm=-1): L.append({"a": [round(v, 3) for v in a], "b": [round(v, 3) for v in b], "next": nxt, "speed": speed, "walk": 0, "j": -1, "ns": 0, "kind": 2, "from": frm, "turn": turn}); return len(L) - 1
    def bend(a, da, b, db, to, frm=-1):
        """From a, driving da, to b, driving db. Returns the first piece."""
        r = abs((b[0] - a[0]) * da[0] + (b[1] - a[1]) * da[1]); straight = abs(da[0] * db[0] + da[1] * db[1]) > .5; m = 1 if straight else 3; c = add(a, db, r); pts = [a] + [add(add(c, db, -r * math.cos(math.pi * q / 6)), da, r * math.sin(math.pi * q / 6)) for q in (1, 2)] + [b] if not straight else [a, b]
        first = len(L); [lane(pts[q], pts[q + 1], [first + q + 1] if q < m - 1 else [to], 5 if straight else 4, 1, frm if q == 0 else -1) for q in range(m)]; return first
    for a, b in E:
        for p, q in ((a, b), (b, a)): d = unit(where(p), where(q)); edge[p, q] = lane(add(where(p), d, R) if p in node else where(p), add(where(q), d, -R) if q in node else where(q), [], 6, 0)
    for (p, q), k in list(edge.items()):
        d = unit(where(p), where(q)); end = tuple(L[k]["b"])
        if q in node:
            for o in node[q]:
                if o != p: e = unit(q, where(o)); L[k]["next"].append(bend(end, d, add(q, e, R), e, edge[q, o]))
            continue
        t, i, u, side = q; k2 = 0 if u < HY[1] else 1; i2 = max(j for j in range(3) if VX[j] < u) if t == "H" else 0   # the street it meets
        both = [(("N", i, k2), (0, 1), 1.9), (("S", i, k2 + 1), (0, -1), -1.9)] if t == "V" else [(("E", i2, i), (1, 0), -1.9), (("W", i2 + 1, i), (-1, 0), 1.9)]
        for key, e, off in both:
            r = NEAR if off * side > 0 else FAR; z = (VX[i] + off, u) if t == "V" else (u, HY[i] + off); L[k]["next"].append(bend(end, d, add(z, e, r), e, KEY[key]))
            bend(add(z, e, -r), e, end, (-d[0], -d[1]), edge[q, p], KEY[key])
        over = (t, i, u, -side)
        if (o := next((o for o in edge if o[0] == over), None)): L[k]["next"].append(bend(end, d, spot(over), d, edge[o]))
    # from the northern alley into the garage's yard and out again: a bend one way, then the other
    hi = ROWS["N"][1] - 14.15; a = math.acos(1 - (hi - GATE) / 12); xe = -52.0; S = [(xe, hi)] + [(xe - 6 * math.sin(a * k / 3), hi - 6 + 6 * math.cos(a * k / 3)) for k in (1, 2, 3)]; S += [(2 * S[3][0] - q[0], 2 * S[3][1] - q[1]) for q in S[2::-1]]
    ends = {(round(l["a"][0], 1), round(l["a"][1], 1), l["b"][0] > l["a"][0]): i for i, l in enumerate(L) if l["kind"] == 2 and not l["turn"]}; into = {(round(l["b"][0], 1), round(l["b"][1], 1), l["b"][0] > l["a"][0]): i for i, l in enumerate(L) if l["kind"] == 2 and not l["turn"]}
    for pts, k, to in ((S, into[-52.0, round(hi, 1), False], ends[-62.9, round(GATE, 1), False]), (S[::-1], into[-62.9, round(GATE, 1), True], ends[-52.0, round(hi, 1), True])):
        i = len(L); L[k]["next"].append(i); [lane(pts[q], pts[q + 1], [i + q + 1] if q < 5 else [to], 4, 1) for q in range(6)]
    P["ways"] = [[*l["a"], *l["b"], l.pop("turn")] for l in L if l["kind"] == 2]


def tight(x, y, r, straight=False):
    """Is a car on a back lane closer than r to this point? The long straight alleys count only when asked: what stands along their walls belongs there."""
    for x0, y0, x1, y1, turn in P["ways"]:
        if not straight and not turn and abs(y0 - y1) < .01 and any(abs(y0 - a["c"]) < .01 for a in P["alleys"]): continue
        dx, dy = x1 - x0, y1 - y0; t = max(0, min(1, ((x - x0) * dx + (y - y0) * dy) / (dx * dx + dy * dy)))
        if math.hypot(x - x0 - dx * t, y - y0 - dy * t) < r: return True
    return False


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
walks(); back_lanes()
P["roads"] = [{"x0": VX[0] - 6, "x1": VX[3] + 6, "y0": y - 6, "y1": y + 6} for y in HY] + [{"x0": x - 6, "x1": x + 6, "y0": HY[0] - (EDGE if i == 2 else 6), "y1": HY[2] + (EDGE if i == 2 else 6)} for i, x in enumerate(VX)]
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
def room(x, y, yaw):
    """May a car stand here without closing a back lane? A truck turning in needs the space as well."""
    return not any(tight(*[a + b for a, b in zip((x, y), rot(u, 0, yaw))], 2.7) for u in (-3, -1.5, 0, 1.5, 3))
def clear_of(x, y, r, *, mouth=True, props=True):
    if mouth and any(abs(y - c) < 3.6 and abs(x - m) < 12 for m, c in MOUTHS) or tight(x, y, 2.0): return False
    return not props or all(math.hypot(x - q["x"], y - q["y"]) > r for q in P["props"])


def on_steps(x, y, r=.3):
    """Would a thing at the wall stand in somebody's front steps?"""
    return any(q[5] < .9 and q[7] < 2 and abs(X) < q[3] + r and abs(Y) < q[4] + r for q in P["boxes"] for X, Y in [rot(x - q[0], y - q[1], -q[2])])


def at_door(x, y):
    """Would it stand before one of the doors that lie back from the street, and shut somebody in there?"""
    return any(a - .9 < X < c + .9 and -1.6 < Y < 1 for b in P["buildings"] if b["kind"] in PORCH and "room" not in b for a, c, *_ in [PORCH[b["kind"]]] for X, Y in [rot(x - b["x"], y - b["y"], -b["yaw"])])


def between(x, y):
    """Are there tall walls on both sides of an alley, to tie a line to?"""
    return all(any(TOPS[b["kind"]] > 14 and abs(q[0]) < WIDTH[b["kind"]] / 2 - 1 and -.5 < q[1] < DEPTH + .5 for b in P["buildings"] for q in [rot(x - b["x"], y + s * 2.6 - b["y"], -b["yaw"])]) for s in (-1, 1))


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
        for q in range(7): tile("SM_Street_12m", VX[2], (HY[2] if s > 0 else HY[0]) + s * (16.22 + 12 * q), 90)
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
    def fill(kinds, a):   # from a[0] towards a[1], either way; what is left over lies at the far end, round the corner
        x, r, g = a[0], [], 1 if a[1] > a[0] else -1
        while (left := (a[1] - x) * g) > 5:
            k = next((q for q in [kinds[(len(r) * 7 + int(abs(a[0]))) % len(kinds)]] + kinds if WIDTH[q.split(":")[0]] <= left + .6), "Cafe:1"); w = WIDTH[k.split(":")[0]]; r.append((k, x + g * w / 2)); x += g * w
        return r
    K = ["Tenement:1", "Hotel:1", "Tenement:2", "Cafe:2", "Hotel:2", "Tenement:0", "Tenement:2", "Cafe:1", "Hotel:0", "Tenement:0"]
    N_, S_, W_, E_ = HY[2] + EDGE, HY[0] - EDGE, VX[0] - EDGE, VX[3] + EDGE
    ends = [("Ferry", "ferry", "Ferry House", W_, HY[1], 90), ("Power", "power", "Sorrow Electric", E_, HY[1], -90), ("Radio", "radio", "Radio Sorrow", VX[1], N_, 0), ("Pier", "pier", "Pier 9", VX[1], S_, 180)]   # what closes the long views; Tools/check_closed.py asks from everywhere
    for kind, i, _, x, y, yaw in ends: building(kind, x, y, yaw, solid=False, outer=1, id=i)
    for y, yaw, w in ((N_, 0, 7), (S_, 180, 10)): out_(K, (VX[1] - w, VX[0] - 22), y, yaw); out_(K[2:] + K[:2], (VX[1] + w, VX[2] - 10.2), y, yaw); out_(K[3:] + K[:3], (VX[2] + 10.2, VX[3] + 22), y, yaw)
    for x, yaw, w in ((W_, 90, 9), (E_, -90, 13)): out_(K[2:] + K[:2], (HY[1] - w, HY[0] - 16), x, yaw); out_(K[5:] + K[:5], (HY[1] + w, HY[2] + 10), x, yaw)
    for s, y in ((1, HY[2] + EDGE), (-1, HY[0] - EDGE)):
        for q, (l, r) in enumerate((("Tenement:2", "Tenement:0"), ("Hotel:1", "Tenement:1"), ("Tenement:0", "Hotel:2"), ("Cafe:2", "Tenement:2"), ("Tenement:1", "Hotel:0"))):
            for k, sx in ((l, -1), (r, 1)): kind, v = k.split(":"); building(kind, VX[2] + sx * EDGE, y + s * (12 + 6.5 + 13 * q), 90 if sx < 0 else -90, int(v), solid=False, outer=1)
        for kind, v, x in (("Hotel", 1, -4.1), ("Cafe", 1, 6.9)): building(kind, VX[2] + x, y + s * 77, 0 if s > 0 else 180, v, solid=False, outer=1)   # the street under the tracks ends here, or one would look out of the town
        for x, w in ((-10.1, .9), (-7.465, .9), (-4.65, 1), (-1.55, 1), (1.55, 1), (4.65, 1), (8.25, 1)): prop("SM_Barricade", VX[2] + x, y + s * .33, 180 if s > 0 else 0, 0 if abs(x) > 6 else -.13, sx=w)   # right where he is stopped, from house to house
    # street lamps, parked cars and street furniture
    furn = [("SM_Hydrant", .12), ("SM_Mailbox", .1), ("SM_TrashCan", .3), ("SM_Bench", .12), ("SM_PhoneBooth", .06), (None, .3)]
    hand = [("SM_PhoneBooth", 8.9, -2.95, 0), ("SM_Mailbox", -2.3, -3.1, 0), ("SM_Hydrant", 10.6, -3.1, 0), ("SM_Newsstand", 21.6, -17.0, 0), ("SM_Bench", -7.1, -3.0, 180), ("SM_TrashCan", -5.0, -.62, 0), ("SM_TrashCan", -5.65, -.55, 40), ("SM_StreetClock", 12.7, -3.1, 90), ("SM_Bench", 17.6, -3.0, 180), ("SM_Mailbox", 2.2, -17.1, 180),
            ("SM_Crate", 4.92, 6.3, 6), ("SM_TrashCan", 4.86, 9.0, 40), ("SM_CrateStack", -3.55, 11.75, 0), ("SM_Dumpster_Period", .1, 11.75, 0), ("SM_Crate", 9.3, 12.5, 9), ("SM_TrashCan", -6.4, 12.5, 0), ("SM_CrateStack", 14.4, 12.45, 180), ("SM_Dumpster_Period", 20.0, 16.2, 180), ("SM_TrashCan", 25.4, 12.45, 20),
            ("SM_Crate", -9.4, -3.0, 14), ("SM_CrateStack", -13.2, 12.43, 180), ("SM_Crate", 22.2, 30.7, 9), ("SM_CrateStack", 8.15, -22.6, 90), ("SM_RugRack", 9.15, -26, 0), ("SM_Dumpster_Period", 8.2, -30.0, 90), ("SM_CrateStack", 16.85, -24.0, 90), ("SM_Crate", 16.8, -25.2, 8), ("SM_TrunkStack", 16.9, -29.0, -90), ("SM_FireAlarmBox", -16.4, -3.1, 0), ("SM_FireAlarmBox", 41.4, -17.1, 180)]
    for h in hand: prop(*h)
    for x in (-1.42, 1.42): box(9.15 + x, -26, 0, .05, .05, 2.3, 0, 2)   # the legs of the rug rack
    lamp(16.75, -21.6, 90); lamp(8.1, -28.2, 90); lamp(-59.3, 4.6, 90); lamp(-50.5, 9.6, 90)     # the two openings
    for seg in segments():
        (x, y), (dx, dy), n, s, sid = seg; m = max(2, round(n / 15)); first = n / m / 2 + (1.4 if s > 0 else -1.4)
        for q in range(m):
            u = first + n / m * q; lx, ly = on(seg, u, 6.96)
            while not clear_of(lx, ly, 1.7): u += .5; lx, ly = on(seg, u, 6.96)
            lamp(lx, ly, 0 if dx else 90)
    main = [("SM_Taxi", 3.2, 1), ("SM_Sedan", -3.6, 1), ("SM_Sedan_Maroon", 13.6, 1), ("SM_Sedan", 20.6, 1), ("SM_Sedan", 35.0, 1), ("SM_Sedan", -12.2, 1), ("SM_Sedan", -.6, -1), ("SM_Sedan_Maroon", 5.4, -1), ("SM_Taxi", 21.6, -1), ("SM_Sedan", 28.4, -1), ("SM_Sedan_Maroon", 35.2, -1), ("SM_Sedan", -8.9, -1)]
    for n, x, s in main: car(n, x, HY[1] + s * 4.8, 180 if s > 0 else 0)
    kinds = ["SM_Sedan", "SM_Sedan", "SM_Sedan_Maroon", "SM_Taxi", "SM_Sedan", "SM_DeliveryTruck", "SM_Sedan_Maroon", "SM_Sedan"]
    for seg in segments():
        (x, y), (dx, dy), n, s, sid = seg
        if sid[:3] == ("H", 1, 1) or sid[:2] == ("V", 2): continue
        u, dense = 5.5, .34 if sid[0] == "H" else .28
        while u < n - 5:
            cx, cy = on(seg, u, 4.8)
            if rnd.random() < dense and room(cx, cy, 0 if dx else 90): car(kinds[rnd.randrange(8)], cx, cy, (180 if s > 0 else 0) if dx else (90 if s > 0 else -90)); u += 7.4 + rnd.random() * 2
            else: u += 3.2
    next(c for c in P["cars"] if math.hypot(c["x"] + 72.26, c["y"] + 73.74) < .1)["x"] = -75.2   # where it stood, a car on the pavement behind it could not turn out between the posts
    for seg in segments():
        (x, y), (dx, dy), n, s, sid = seg
        if sid == ("H", 1, 1): continue
        for q in range(int(n / 9)):
            u = 5 + 9 * q + rnd.uniform(-1, 3); r = rnd.random(); k = None
            for name, w in furn:
                if r < w: k = name; break
                r -= w
            d = {"SM_Bench": 7.12, "SM_TrashCan": 9.75}.get(k, 7.0); px, py = on(seg, min(u, n - 3), d)
            while k == "SM_TrashCan" and at_door(px, py): px, py = px + .5 * abs(dx), py + .5 * abs(dy)
            if k and clear_of(px, py, 2.3, mouth=True) and not (k == "SM_TrashCan" and on_steps(px, py)) and not (k == "SM_Bench" and any(math.hypot(px - c["x"], py - c["y"]) < 4.8 for c in P["cars"])): prop(k, px, py, yaw_at(seg) + (180 if k == "SM_Bench" else 0))
    # signals and corners
    for i, x in enumerate(VX):
        for k, y in enumerate(HY):
            for sx, sy, a in ((1, 1, 90), (-1, 1, 180), (-1, -1, -90), (1, -1, 0)): prop("SM_TrafficSignal", x + sx * 7.35, y + sy * 7.35, a, j=k * 4 + i)
    px, py = BLOCK["C"][0], ROWS["S"][1]    # Lantern Square: open to Canal Street, to the tracks and to the alley, the bank on its east side
    for n, x, y, r in (("SM_StreetClock", 8.4, -5.4, 0), ("SM_Bench", 6.6, -5.4, 90), ("SM_Bench", 10.2, -5.4, -90), ("SM_Newsstand", 3.4, -10.6, 180), ("SM_PhoneBooth", 15.7, -1.7, 0), ("SM_TrashCan", 15.9, -3.4, 0), ("SM_Hydrant", 1.2, -1.0, 0), ("SM_Crate", 16.2, -10.8, 12), ("SM_CrateStack", 15.1, -11.2, 0), ("SM_Mailbox", 1.1, -3.4, 90)): prop(n, px + x, py + y, r)
    lamp(px + 2.6, py - 6.6, 0); lamp(px + 14.0, py - 8.2, 0)
    # alleys and yards
    for a in P["alleys"]:
        near_shop = a["block"] == "BN" and a["c"] < 20
        for q in range(int((a["b"] - a["a"]) / 7)):
            if near_shop: break
            x = a["a"] + 5 + 7 * q + rnd.uniform(0, 3); s = 1 if rnd.random() < .5 else -1; k = rnd.choice(["SM_TrashCan", "SM_TrashCan", "SM_CrateStack", "SM_Crate", "SM_TrashCan", "SM_TrunkStack", None, "SM_Dumpster_Period"])
            if k == "SM_Dumpster_Period": continue
            y = a["c"] + s * 1.75
            if k and x < a["b"] - 4 and clear_of(x, y, 1.6, mouth=False): prop(k, x, y, 0 if s < 0 else 180)
        for q in range(int((a["b"] - a["a"]) / 16)):
            x = a["a"] + 9 + 16 * q + rnd.uniform(-2, 2); between(x, a["c"]) and prop("SM_Laundry" if q % 2 == 0 else "SM_CablesSpan", x, a["c"], 90, 6.9 + (q % 3) * 3.4 if q % 2 == 0 else 8.6, sx=.8 if q % 2 == 0 else .52)
    for x, y, w in ((5.6, 1.4, .3), (5.6, 5.4, .3), (5.6, 9.6, .34), *((x, 12.7, .34) for x in (-15.5, -8.5, 8.2, 16, 24, 32, 40, -40, -48, -64, -72, -80))): light(x, y, 3.5, WARM, w, .15, "door")   # one line of lamps from the shop to the hideout
    for x, y, z, w in ((-20.3, -63, 7.2, .2), (59.8, -63, 7.2, .2), (12.5, -38.6, 4.8, .3), (29.1, 21.6, 7.4, .3), (15.2, 34.8, 4.8, .3), (-88.74, -63, 10.2, .2), (-12.6, 14.15, 6.1, .3)): light(x, y, z, WARM, w, .2, "sign")   # under the boards of ways.js turns(), the last two of make_town.py boards()
    light(0, -2.6, 9, AMBER, .8, .8, "sign"); light(-88.5, 24, 9, AMBER, .9, .8, "sign")
    for x, y, a, z in ((-8.8, 12.02, 180, 0), (16.6, 12.02, 180, 0), (33.6, 12.02, 180, 0)): prop("SM_AlleyPipes", x, y, a, z)
    for b in P["buildings"]:
        if not b.get("outer") and b["kind"] in ("Tenement", "Hotel", "VelvetHour") and rnd.random() < .5: x, y = at(b, -2.2 if b["kind"] != "Hotel" else 2.2, 12.02); tight(x, y, 3.4) or prop("SM_AlleyPipes", x, y, b["yaw"] + 180)
    y = ROWS["N"][0] + 24
    for n, x, yy, r in (("SM_CrateStack", 17.6, 20.5, 0), ("SM_CrateStack", 18.75, 20.6, 12), ("SM_Crate", 17.7, 22.0, 5), ("SM_Dumpster_Period", 29.85, 24.4, -90), ("SM_TrashCan", 29.9, 27.6, 0), ("SM_TrunkStack", 16.2, 30.6, 180), ("SM_Crate", -3.8, 19.5, 0), ("SM_Crate", -3.9, 20.4, 20), ("SM_TrashCan", -4.9, 22.8, 0), ("SM_Bench", -2.5, 28.8, 90)): prop(n, x, yy, r)
    car("SM_DeliveryTruck", 23.6, 22.6, 90, id="truck"); car("SM_Sedan", 19.6, 27.6, 90); lamp(15.2, 23.6, 90); lamp(-4.6, 26.2, 90)
    ax = BLOCK["A"][0]
    for n, x, yy, r in (("SM_Dumpster_Period", 31.75, 18.6, 0), ("SM_CrateStack", 35.4, 18.6, 0), ("SM_CrateStack", 35.4, 26.4, 90), ("SM_Crate", 35.4, 27.5, 12), ("SM_TrashCan", 35.5, 21.4, 0), ("SM_TrunkStack", 14.0, 22.3, 180)): prop(n, ax + x, yy, r)   # feet pass from Bell's Court into the yard, cars come round by the northern alley
    car("SM_DeliveryTruck", ax + 26.2, 23.1, 180); lamp(ax + 19.6, 22.3, 0); lamp(ax + 35.3, 30.0, 90)
    cx = BLOCK["C"][0]
    for q in range(3): car(["SM_Sedan_Maroon", "SM_Sedan", "SM_Taxi"][q], cx + 20.6 + 3.5 * q, 25.6, 90)
    prop("SM_WaterTower", cx + 31.5, 27.5, 0); lamp(cx + 13.6, 23, 90); lamp(cx + 27.4, 18.6, 90)
    for n, x, yy, r in (("SM_Crate", 13.4, 28, 0), ("SM_CrateStack", 13.5, 29.6, 90), ("SM_Bench", 33.6, 20.2, -90), ("SM_Dumpster_Period", 22, 30.9, 180)): prop(n, cx + x, yy, r)
    for b, x0, y0 in (("AS", BLOCK["A"][0], ROWS["S"][0]), ("BS", BLOCK["B"][0], ROWS["S"][0]), ("CS", BLOCK["C"][0], ROWS["S"][0])):
        w = 12.6 if b != "CS" else 12.6
        for n, x, yy, r in (("SM_CrateStack", 1.2, 18.4, 90), ("SM_Crate", 1.3, 20.2, 8), ("SM_TrashCan", .9, 25.5, 0), ("SM_TrunkStack", 1.6, 30.6, 180)): prop(n, x0 + 12.4 + x, y0 + yy, r)
        lamp(x0 + 14, y0 + 23, 90)
    car("SM_Sedan", BLOCK["A"][0] + 17.8, ROWS["S"][0] + 22.8, 90); car("SM_DeliveryTruck", BLOCK["B"][0] + 40.6, ROWS["S"][0] + 23.4, 90); car("SM_Sedan_Maroon", BLOCK["C"][0] + 27, ROWS["S"][0] + 24, 0)
    # signs, posters and roofs
    put = lambda b, n, x, y, z, r=0: prop(n, *at(b, x, y), b["yaw"] + r, z)
    for b in P["buildings"]:
        k = b["kind"]
        if k == "Hotel" and not b.get("outer"): put(b, "SM_Sign_Hotel", -5.35, 0, 7)
        if k == "VelvetHour" and b["v"] != 1: put(b, "SM_NeonCocktail", -5.8, -.14, 5.2)
        if b.get("outer") or b["kind"] == "Bank": continue
        side = [sg for sg in (-1, 1) if (q := at(b, sg * (WIDTH[k] / 2 + 3), 6)) and not any(math.hypot(q[0] - c[0], q[1] - c[1]) < 6.4 for c in [at(o, 0, 6) for o in P["buildings"] if o is not b])]
        for sg in side:
            if k in ("Garage", "Pawnshop"): continue
            put(b, "SM_PosterSet", sg * (WIDTH[k] / 2 + .02), 5.6, .0, 90 * sg)
            if k == "Cafe": put(b, "SM_NeonArrow", sg * (WIDTH[k] / 2 + .04), 2.2, 4.6, 90 * sg)
        if rnd.random() < .22 and k == "Tenement": put(b, "SM_WaterTower", 3.2, 4.0, 21.05)
    for i, (x, y) in enumerate(((-9.6, HY[1]), (25.0, HY[1]), (-62.5, HY[1]), (80, HY[1]))): prop("SM_CablesSpan", x, y, 90, 9.4, sx=2.45)
    for x, y, r in ((5.1, 7.6, -30), (18.0, 14.9, 80), (VX[2] + 12, -30, 10)): prop("SM_AlleyCat", x, y, r)
    for q in range(12): x, y = rnd.uniform(-12, 38), rnd.choice((-1.2, -2.6, -17.6, -18.6)); prop("SM_Pigeon", x, y, rnd.randrange(360))
    for x, y in ((-6.2, HY[1]), (24.6, HY[1]), (VX[1], 24.1), (VX[2], -21), (70, HY[1]), (-66, HY[1]), (VX[1], -44.3)): prop("SM_SteamVent", x - .26, y - .03, 0, -.135)   # between the lanes, where nobody drives
    # light from shop fronts and signs
    for b in P["buildings"]:
        k = b["kind"]
        if not P["bounds"][1] - 34 < b["y"] < P["bounds"][3] + 34: continue   # too far out to light anything
        for x, y, z, c, p, r in {"Cafe": [(1.6, -1.2, 2.6, WARM, .55, .6), (.2, -1.0, 3.6, TEAL if b["v"] == 0 else AMBER, .3, .6)], "Hotel": [(0, -1.6, 2.6, WARM, .6, .5), (-5.3, -1.5, 10, AMBER, .3, .8)], "Pawnshop": [(-1.4, -1.0, 3.2, WARM, .45, .6), (2.2, .5, 2.6, WARM, .15, .2)], "Tenement": [(0, -.6, 2.8, WARM, .25, .2)],
                                 "VelvetHour": [(0, -2.4, 3.2, RED if b["v"] != 1 else TEAL, .9, .8), (0, -2.0, 7.0, RED if b["v"] != 1 else TEAL, 1.1, 1), (0, -1.8, 13.5, RED if b["v"] != 1 else TEAL, .7, 1), (-5.8, -1.4, 6.2, TEAL if b["v"] != 1 else WARM, .3, .5)], "Garage": [(-3, -1.1, 3.9, WARM, .5, .2), (2.6, -1.1, 3.4, WARM, .25, .2)]}.get(k, ()):
            lx, ly = at(b, x, y); light(lx, ly, z, c, p, r, "neon" if c in (RED, TEAL) else "sign")
        if b.get("room") == "cafe": [light(*at(b, x, y), 2.5, WARM, .38, .3, "room") for x, y in ((-3.9, 1.8), (-1.3, 2.6), (1.2, 1.4), (3.4, 1.4))]
        if b.get("room") == "hotel": [light(*at(b, x, 2.1), 2.9, WARM, .42, .3, "room") for x in (-3.6, 0, 3.6)]
        if b.get("room") == "hideout": [light(*at(b, x, y), z, c, p, r, "room") for x, y, z, c, p, r in home.build()["lights"]]
    for q in P["props"]:
        if q["n"] == "SM_PhoneBooth": light(q["x"], q["y"], 2.2, COLD, .2, .1, "sign")
        if q["n"] == "SM_Newsstand": light(*at(q, 0, -.6), 2.3, WARM, .35, .2, "sign")
    bank = next(b for b in P["buildings"] if b.get("id") == "bank"); hide = next(b for b in P["buildings"] if b.get("id") == "hideout"); cafe = next(b for b in P["buildings"] if b.get("id") == "cafe"); hot = next(b for b in P["buildings"] if b.get("id") == "hotel")
    P["floors"] = [[*(round(v, 3) for v in at(hot, -5.75, -.05)), *(round(v, 3) for v in at(hot, 5.75, 4.6)), .54], [*(round(v, 3) for v in at(hot, -1.3, -.95)), *(round(v, 3) for v in at(hot, 1.3, -.05)), .54]]
    # the police
    P["spawns"] = [[VX[1] - 3, 21, 0, -1, 0, 0], [VX[1] + 8.6, 30.5, 0, -1, 0, 0], [VX[1] - 8.4, -53, 0, 1, 0, 0], [VX[1] + 3, -39, 0, 1, 0, 0], [VX[2] - 8.4, 29, 0, -1, 0, 0], [VX[2] + 8.4, -39, 0, 1, 0, 0], [VX[2] - 8.4, -40, 0, 1, 0, 0], [-9.0, 34.1, 1, 0, 0, 0], [34, 34.1, -1, 0, 0, 0], [VX[1] - 14, 14.2, 1, 0, 0, 0], [-1.0, 31.2, 0, -1, 0, 0], [22, 31.4, 0, -1, 0, 0],
                   [VX[0] + 1.9, HY[1] - 26, 0, 1, 0, 1], [VX[3] - 1.9, HY[1] + 26, 0, -1, 0, 1], [VX[1] + 1.9, HY[0] + 14, 0, 1, 0, 1], [VX[1] - 1.9, HY[2] - 14, 0, -1, 0, 1], [VX[2] - 1.9, HY[2] - 14, 0, -1, 0, 1], [VX[2] + 1.9, HY[0] + 14, 0, 1, 0, 1]]
    P["posts"] = [[-2.8, -20.05, 0, 1, 6.3, 0], [5.0, -20.05, 0, 1, 9.7, 0], [19.9, -20.05, 0, 1, 6.3, 0], [-9.6, -20.05, 0, 1, 9.7, 0], [3.0, -20.0, 0, 1, 18.6, 1], [24.0, -20.0, 0, 1, 22.6, 1], [6.4, 16.3, 0, -1, 7.1, 1]]
    pl = lambda i, n, p, f, k: P["places"].append([i, n, round(p[0], 3), round(p[1], 3), round(f[0], 3), round(f[1], 3), k])
    pl("pawnshop", "Moreau's Loans", (2.2, -1.3), (0, 1), 0); pl("hideout", "Bell and Son, Motor Repairs", at(hide, -3, 5.4), (1, 0), 1)
    pl("cafe_till", "The Caper, till", at(cafe, -1.2, 2.3), (1, 0), 2); pl("hotel_desk", "Hotel Lantern, front desk", at(hot, 3.4, 2.2), (0, 1), 2); pl("newsstand", "Corner newsstand", (21.6, -18.7), (0, 1), 2); pl("truck", "Dray and Cartage truck", (23.6, 18.9), (0, 1), 2)
    pl("callbox_1", "Police call box, Canal Street west", (-16.4, -2.4), (0, -1), 3); pl("callbox_2", "Police call box, Canal Street east", (41.4, -17.8), (0, 1), 3)
    pl("secret_1", "A page behind the pipes", (-8.8, 12.7), (0, -1), 4); pl("secret_2", "The cat that wears a key", (5.2, 8.2), (0, -1), 4); pl("secret_3", "Chalk marks under the tracks", (VX[2] + 4.6, HY[1] + pitch * 1.5 - .9), (0, 1), 4); pl("secret_4", "The clock that is always wrong", (px + 8.4, py - 4.6), (0, -1), 4); pl("secret_5", "A bed under the water tower", (cx + 29.6, 27.5), (1, 0), 4)
    pl("garage_door", "The hideout from the street", at(hide, -3, -2.2), (1, 0), 5); pl("back_gate", "The hideout from the yard", at(hide, -3, 14.4), (-1, 0), 5); pl("court", "Bell's Court", (COURT - 1.8, 3.0), (0, 1), 5); pl("cut", "The Cut", (CUT, -26), (0, -1), 5); pl("phone_booth", "Telephone booth", (8.9, -2.0), (0, -1), 5)
    pl("bank_front", "Meridian Bank, front doors", at(bank, 0, -1.5), (0, -1), 6); pl("bank_side", "Meridian Bank, night safe on the square", at(bank, 9.5 + .95, 6), (1, 0), 6); pl("bank_back", "Meridian Bank, delivery door in the alley", at(bank, -3, 12.7), (0, 1), 6)
    for i, n, x, y, fx, fy, *_ in home.build()["places"]: pl(i, n, at(hide, x, y), rot(fx, fy, hide["yaw"]), 8)
    for i, n, x, y, f in (("crew_dot", "Dot at the walkway's end", 7.6, 13.2, (-1, 0)), ("crew_sal", "Sal by the car", 1.6, 13.4, (1, 0)), ("crew_augie", "Augie at the back door", 3.4, 13.2, (0, -1))): pl(i, n, (x, y), f, 7)
    P["home"] = [[*(round(v, 3) for v in (min(a[0], c[0]), min(a[1], c[1]), max(a[0], c[0]), max(a[1], c[1])))] for x0, x1, y0, y1 in home.build()["home"] for a, c in [(at(hide, x0, y0), at(hide, x1, y1))]]
    P["teach"] = [["climb", -9.4, -3.0, .74], ["climb", 4.92, 6.3, .74], ["slide", 9.15, -26.0, 1.2]]   # safe places to try a move for the first time: what, where, how high
    pl("alley", "Alley behind the shop", (2.75, 13.4), (0, -1), 5); pl("square", "Lantern Square", (px + 8.4, py - 2.2), (0, -1), 5); pl("yard", "Loading yard", (19.8, 18.2), (0, 1), 5)
    P["landmarks"] = [[i, n, *(round(v, 2) for v in at(next(b for b in P["buildings"] if b.get("id") == i), *TOWER[i][:2])), TOWER[i][2]] for i, n in [("bank", "Meridian Bank")] + [e[1:3] for e in ends]]
    P["streets"] = [[NAMES["H"][k], VX[0], y, VX[3], y] for k, y in enumerate(HY)] + [[NAMES["V"][i], x, HY[0], x, HY[2]] for i, x in enumerate(VX)]
    P["junctions"] = [[f"{NAMES['H'][k]} and {NAMES['V'][i]}", x, y] for k, y in enumerate(HY) for i, x in enumerate(VX)]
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
    for i, q in enumerate(P["boxes"]):
        q = WHOLE.get(i, q)
        if not q: continue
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
    for name, open_ in (("SM_Bld_Garage", 0),):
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
        out.append(B.done(m))
    import landmarks; out += home.models(P) + landmarks.models(globals())
    m = Plain("SM_Barricade")   # sawhorse with a lamp
    for x in (-1.2, 1.2):
        for s in (-1, 1): m.bar((x, s * .32, 0), (x, 0, 1.02), .07, "BldOak")
    for z in (.72, 1.02):
        m.box(-1.45, 1.45, -.05, -.02, z - .09, z + .09, "BldLinen")
        for k in range(5): x = -1.3 + k * .6; m.face([(x, -.054, z - .09), (x + .26, -.054, z - .09), (x + .4, -.054, z + .09), (x + .14, -.054, z + .09)], "PaintRed")
    m.lathe([(.07, 0), (.08, .03), (.08, .06), (.06, .08)], "Iron", (0, -.02, 1.11), 10); m.lathe([(.055, 0), (.062, .06), (.055, .12)], "TailGlow", (0, -.02, 1.19), 10); m.lathe([(.07, 0), (.03, .05)], "Iron", (0, -.02, 1.31), 10); out.append(m.finish())
    m = Plain("SM_Yards")       # the ground behind the houses, cut round the alleys
    z = -.004
    b = P["bounds"]; m.face([(b[0] - 40, b[1] - 95, -.27), (b[2] + 40, b[1] - 95, -.27), (b[2] + 40, b[3] + 95, -.27), (b[0] - 40, b[3] + 95, -.27)], "GndTar")   # nothing shows through a joint
    for q in P["yards"]:
        x0, x1 = q["x0"], q["x1"]; b = BLOCK[q["block"][0]], ROWS[q["block"][1]]; y0, y1 = b[1]
        for lo, hi in ((y0 + .0, y0 + 12.16), (y0 + 16.14, y1 - 16.14), (y1 - 12.16, y1)):   # each strip reaches over the alley's bed and turns down there
            for e in (lo, hi): m.face([(x0, e, z), (x1, e, z), (x1, e, z - .06), (x0, e, z - .06)], "GndConcreteDark")
            n, k = round((x1 - x0) / 6), max(1, round((hi - lo) / 6))
            for i in range(n):
                for j in range(k): a, c, e, g = x0 + (x1 - x0) * i / n, x0 + (x1 - x0) * (i + 1) / n, lo + (hi - lo) * j / k, lo + (hi - lo) * (j + 1) / k; m.face([(a, e, z), (c, e, z), (c, g, z), (a, g, z)], "GndRoad" if y0 + 13 < lo < y1 - 13 else "GndPaving")   # tar between the alleys, slabs in the openings to the street
    out.append(m.finish())
    for o in out: o.location = (0, 0, 0)
    return out


furnish()
b0 = P["bounds"]
for x, y, hx, hy in ((b0[0] - 1, (b0[1] + b0[3]) / 2, 1.15, (b0[3] - b0[1]) / 2 + 2), (b0[2] + 1, (b0[1] + b0[3]) / 2, 1.15, (b0[3] - b0[1]) / 2 + 2), ((b0[0] + b0[2]) / 2, b0[1] - 1, (b0[2] - b0[0]) / 2 + 2, 1.15), ((b0[0] + b0[2]) / 2, b0[3] + 1, (b0[2] - b0[0]) / 2 + 2, 1.15)): box(x, y, 0, hx, hy, 20)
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
    lane = lambda l: "{{" + f(l["a"][0]) + ", " + f(l["a"][1]) + "}, {" + f(l["b"][0]) + ", " + f(l["b"][1]) + "}, {" + ", ".join(str(v) for v in (l["next"] + [-1] * 3)[:3]) + "}, " + f(l["speed"]) + f", {'true' if l['walk'] else 'false'}, {l['j']}, {l['ns']}, {l['kind']}, {l.get('from', -1)}" + "}"
    b = P["bounds"]
    s = f"""// Generated by Art/district.py from the same plan as the picture. Do not edit by hand.
// Metres in the shop's frame. Boxes: middle, turn in degrees, half sizes, bottom, top, kind (0 building, 1 prop, 2 post, 3 the shop's walls), see-through.
#pragma once
namespace nr {{ namespace district {{

struct XY {{ float X, Y; }};
struct BoxDef {{ float X, Y, Yaw, HX, HY, Z0, Z1; int Kind; int See; }};
struct SpotDef {{ XY At, Face; float Z; int Kind; }};
struct CarDef {{ XY At, Face; int Model; }};                      // 0 black sedan, 1 maroon sedan, 2 taxi, 3 squad car, 4 delivery truck
struct LaneDef {{ XY A, B; int Next[3]; float Speed; bool bWalk; int Junction, NorthSouth, Kind, From; }};
struct LandmarkDef {{ const char* Id; const char* Name; XY At; float Top; }};      // seen from afar, not reached
struct StreetDef {{ const char* Name; XY A, B; }};
struct PlaceDef {{ const char* Id; const char* Name; XY At, Face; int Kind; }};
constexpr float MinX = {f(b[0])}, MinY = {f(b[1])}, MaxX = {f(b[2])}, MaxY = {f(b[3])};
constexpr float Floors[][5] = {{{", ".join("{" + ", ".join(f(v) for v in r) + "}" for r in P["floors"])}}}; // x0, y0, x1, y1, height
constexpr float Home[][4] = {{{", ".join("{" + ", ".join(f(v) for v in r) + "}" for r in P["home"])}}}; // where the crew is safe: x0, y0, x1, y1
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
constexpr LandmarkDef Landmarks[] = {{
	{T(['{"' + q[0] + '", "' + q[1] + '", {' + f(q[2]) + ", " + f(q[3]) + "}, " + f(q[4]) + "}" for q in P["landmarks"]], 3)}
}};
constexpr StreetDef Streets[] = {{
	{T(['{"' + q[0] + '", {' + f(q[1]) + ", " + f(q[2]) + "}, {" + f(q[3]) + ", " + f(q[4]) + "}}" for q in P["streets"]], 3)}
}};
constexpr LaneDef Lanes[] = {{
	{T([lane(q) for q in P["lanes"]], 3)}
}};

}} }} // namespace nr::district
"""
    open(os.path.join(CORE, "NRDistrictMap.h"), "w").write(s)
    print("DISTRICT", {k: len(v) for k, v in P.items() if isinstance(v, list)}, "header", len(s) // 1024, "KB")


if __name__ == "__main__": out()
