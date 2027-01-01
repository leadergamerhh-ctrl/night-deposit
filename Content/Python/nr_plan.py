"""What stands where on the street of the Unreal test. No Unreal in here, so that Tools/check_street.py can prove it anywhere.
Everything comes from Art/kit_data/district.json, which also makes the collision boxes of the rules. Metres, x east, y north, turns in degrees to the left."""
import json
import math
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
CORE = (-40, -36, 72, 72)            # the block of the shop and the streets around it, in full detail
STREET = (-110, -20.3, 120, .1)      # and Nickel Street to both ends, since one looks along it
TOPS = {"SM_Bld_Pawnshop": .958}     # the house is a little shallower on this lot
NAMED = ("Cafe", "Hotel", "VelvetHour")
SHUT = ("Cafe", "Hotel")             # these models have no doors, for the one house of each kind that one can walk into; all others get theirs back
START = (2.2, -3.0, 90)              # on the pavement, looking at the door of the shop: place, and the turn of art that points along +x
SHADOWS = 6                          # so many lamps nearest to the shop throw shadows; the others only shine


def load():
    with open(os.path.join(ROOT, "Art", "kit_data", "district.json"), encoding="utf-8") as f:
        return json.load(f)


def near(x, y):
    return any(a[0] <= x <= a[2] and a[1] <= y <= a[3] for a in (CORE, STREET))


def put(name, x, y, z=0.0, yaw=0.0, sx=1.0, sy=1.0, **more):
    return dict(n=name, x=x, y=y, z=z, yaw=yaw, sx=sx, sy=sy, **more)


def sign(b):
    """Which of its three names a house carries. The cafe with a room is the Comet in all the texts of the game."""
    return 1 if b.get("id") == "cafe" else b["v"] % 3


def things(d):
    """Every detailed model: houses with their names, the ground of the whole town, and what stands on it. No cars: the code shows them."""
    out = [put("SM_Yards", 0, 0)]
    for t in d["tiles"]:
        out.append(put(t["n"], t["x"], t["y"], 0 if "Alley" in t["n"] else -.165, t["yaw"], t["sx"]))
    for b in d["buildings"]:
        if near(b["x"], b["y"]):
            name = "SM_Bld_" + ("Hideout" if b.get("id") == "hideout" else b["kind"])
            out.append(put(name, b["x"], b["y"], 0, b["yaw"], 1, TOPS.get(name, 1)))
            if b["kind"] in NAMED:
                out.append(put(f"SM_Name_{b['kind']}_{sign(b)}", b["x"], b["y"], 0, b["yaw"]))
            if b["kind"] in SHUT and not b.get("room"):
                out.append(put("SM_Shut_" + b["kind"], b["x"], b["y"], 0, b["yaw"]))
    for p in d["props"]:
        if near(p["x"], p["y"]) or p["n"] == "SM_Elevated_Bay":  # the railway runs through
            more = {"j": p["j"]} if "j" in p else {}
            out.append(put(p["n"], p["x"], p["y"], p["z"], p["yaw"], p.get("sx", 1), **more))
    return out


def models():
    """What Art/unreal/make_pieces.py has to write: everything on the street of the test, and what the whole town takes from the same folder."""
    d, own = load(), os.path.join(ROOT, "Art", "unreal", "town", "manifest.json")
    with open(own, encoding="utf-8") as f:
        there = json.load(f)["meshes"]
    return {t["n"] for t in things(d)} | {t["n"] for t in town(d, there)} - set(there)


def known(all_things, meshes):
    """The things that have a model in Art/unreal, and the names of those that have none yet: the town grows faster than the models. What is solid among them stands as a plain block."""
    return [t for t in all_things if t["n"] in meshes], sorted({t["n"] for t in all_things} - set(meshes))


def local(o, x, y):
    """A place seen from a thing that is turned."""
    a = math.radians(-o["yaw"]); x, y = x - o["x"], y - o["y"]
    return (x * math.cos(a) - y * math.sin(a)) / o["sx"], (x * math.sin(a) + y * math.cos(a)) / o["sy"]


def outside(o, m, box):
    """How far the outline of a collision box sticks out of a model that stands there, in metres. 0: it lies inside."""
    if o["z"] + m["lo"][2] > box[5] + .6:
        return 99  # hangs above it
    a, far = math.radians(box[2]), 0
    for u, v in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
        x, y = local(o, box[0] + u * box[3] * math.cos(a) - v * box[4] * math.sin(a), box[1] + u * box[3] * math.sin(a) + v * box[4] * math.cos(a))
        far = max(far, m["lo"][0] - x, x - m["hi"][0], m["lo"][1] - y, y - m["hi"][1])
    return far


GROUND = ("SM_Yards", "SM_Street_", "SM_Junction", "SM_Inter", "SM_Alley_")
SLACK = .22  # a post is a round thing in a square box


def blocks(d, meshes, placed):
    """Every collision box that no model of `placed` fills stands as a plain block. Houses outside the map have no box and get one of their size, or of an ordinary house."""
    solid = [t for t in placed if not t["n"].startswith(GROUND)]
    out = [b[:7] for b in d["boxes"] if max(b[3], b[4]) < 60 and not any(outside(t, meshes[t["n"]], b) < SLACK for t in solid)]
    drawn = {(t["x"], t["y"]) for t in placed if t["n"].startswith("SM_Bld_")}
    for b in d["buildings"]:
        if b.get("outer") and (b["x"], b["y"]) not in drawn:
            m = meshes.get("SM_Bld_" + b["kind"], meshes["SM_Bld_Tenement"]); a = math.radians(b["yaw"])
            out.append([b["x"] - 6 * math.sin(a), b["y"] + 6 * math.cos(a), b["yaw"], (m["hi"][0] - m["lo"][0]) / 2, 6, 0, m["hi"][2] - 1.5])
    return out


def lights(d):
    """Lamps and neon where the street is detailed. Candela, and how far they reach in metres."""
    kinds = {"lamp": (24, 13), "neon": (30, 8), "sign": (12, 6), "door": (12, 6), "room": (12, 6)}  # against windows that glow with 2 to 3, as in the pictures from Blender
    out = []
    for l in d["lights"]:
        x, y, z = l["at"]
        if near(x, y):
            power, radius = kinds[l["k"]]
            out.append(dict(x=x, y=y, z=z, color=l["c"], cd=power * l["p"], radius=radius, kind=l["k"]))
    lamps = sorted((l for l in out if l["kind"] == "lamp"), key=lambda l: math.hypot(l["x"] - START[0], l["y"] - START[1]))
    for l in out:
        l["shadow"] = any(l is k for k in lamps[:SHADOWS])
    return out


def unreal_place(x, y, z=0.0):
    """Unreal counts centimetres and its y runs the other way; turns change their sign for the same reason."""
    return x * 100, -y * 100, z * 100


# ---------------------------------------------------------------- the whole town, for the game itself (nr_town.py)
OWN_HOUSES = ("Tenement", "Cafe", "Hotel", "VelvetHour", "Pawnshop", "Garage")  # their windows can be dark one by one: Art/unreal/town
FAR = {"SM_Pigeon": 45, "SM_AlleyCat": 60, "SM_Crate": 90, "SM_CrateStack": 110, "SM_TrunkStack": 90, "SM_TrashCan": 90, "SM_Hydrant": 90, "SM_FireAlarmBox": 90, "SM_Mailbox": 110, "SM_Bench": 110, "SM_PosterSet": 110, "SM_SteamVent": 90, "SM_AlleyPipes": 120, "SM_Dumpster_Period": 130, "SM_RugRack": 90, "SM_Laundry": 160, "SM_CablesSpan": 160}  # metres; beyond, nobody would see them. Everything else is always there
SHOP_LIGHT = (12, 6.5, (1, .64, .33))  # candela, metres, colour of the pendants in the pawnshop. 6.5 m looks like 9 and costs 1.5 ms less a picture
ALIVE = ("SM_Pigeon", "SM_AlleyCat")
SEEN = {"lamp": 39, "neon": 26, "sign": 17, "door": 15, "room": 18}  # so far away a light is still counted, in metres


def made():
    """What stands in Art/unreal and Art/unreal/town: the facts of all models and materials in one."""
    out = {"meshes": {}, "materials": {}}
    for folder in ((), ("town",)):
        path = os.path.join(ROOT, "Art", "unreal", *folder, "manifest.json")
        if os.path.exists(path):
            with open(path, encoding="utf-8") as f:
                d = json.load(f)
            for n, m in d["meshes"].items():
                out["meshes"][n] = dict(m, folder=os.path.join("Art", "unreal", *folder))
            out["materials"].update(d["materials"])
            out.update({k: v for k, v in d.items() if k not in ("meshes", "materials")})
    return out


def grown(d):
    """The town of phase 3 names its landmarks. A few models have a version of their own for it."""
    return bool(d.get("landmarks"))


def seed(b):
    """The number that decides which windows of a house are lit and how its brick looks, the same as in the browser."""
    return round((b["x"] * .137 + b["y"] * .311 + b["v"] * .27) % 1, 4)


def nooks():
    """The pieces he can hide behind. Where they stand is a rule of the game: Core/NRNooks.h, the lines that end with true. The foot of the middle at the wall, the open end along +x."""
    with open(os.path.join(ROOT, "Source", "NickelRain", "Core", "NRNooks.h"), encoding="utf-8") as f:
        rows = re.findall(r'\{(-?[\d.]+)f, (-?[\d.]+)f, ENook::(\w+), "[^"]*", (-?[\d.]+)f, (-?[\d.]+)f, true\}', f.read())
    out = []
    for x, y, kind, a, b in rows:
        x, y, a, b = float(x), float(y), float(a), float(b)
        out.append(put("SM_Nook_" + kind, round(x - b * .38 - a * .51, 3), round(y + a * .38 - b * .51, 3), 0, round(math.degrees(math.atan2(a, -b)), 1)))
    return out


def town(d, meshes):
    """Every thing of the whole town: name of the model, place, turn, and the seed of a house. j: a traffic light of that junction. No cars: the code shows them."""
    new = lambda n: n + "_New" if grown(d) and n + "_New" in meshes else n
    out = [put(new("SM_Yards"), 0, 0)]
    for t in d["tiles"]:
        out.append(put(new(t["n"]), t["x"], t["y"], 0 if "Alley" in t["n"] else -.165, t["yaw"], t["sx"]))
    for b in d["buildings"]:
        s, home = seed(b), b.get("id") == "hideout"
        name = new("SM_Bld_Hideout") if home else ("SM_House_" if b["kind"] in OWN_HOUSES else "SM_Bld_") + b["kind"]
        own = "Comet" if b.get("id") == "cafe" and "SM_House_Cafe_Comet" in meshes else next((q[0] for q in shops(d) if q[5] == (b["x"], b["y"]) and f"SM_House_{b['kind']}_{q[0]}" in meshes), "")  # one of the three shops: a house of its own, Art/stores.py
        if own == "Scrap" and there("Coats", d) and "SM_House_Garage_Yard" in meshes: own = "Yard"  # with the hole for its side gate
        if own:
            name = f"SM_House_{b['kind']}_{own}"
        out.append(put(name, b["x"], b["y"], 0, b["yaw"], 1, TOPS.get("SM_Bld_" + b["kind"], 1) if not home else 1, seed=s))
        if home and "home" in d:
            out += [put(n, b["x"], b["y"], 0, b["yaw"]) for n in ("SM_Hideout_Room", "SM_Hideout_Lane")]
        if b["kind"] in NAMED and own not in ("Tools", "Hardware", "Radio", "Comet"):
            out.append(put(f"SM_Name_{b['kind']}_{sign(b)}", b["x"], b["y"], 0, b["yaw"], seed=s))
        if b["kind"] in SHUT and not b.get("room") and own not in ("Tools", "Radio"):
            out.append(put("SM_Shut_" + b["kind"], b["x"], b["y"], 0, b["yaw"]))
    for p in d["props"]:
        out.append(put("SM_Booth_Empty" if listens(p, d) else new(p["n"]), p["x"], p["y"], p["z"], p["yaw"], p.get("sx", 1), **({"j": p["j"]} if "j" in p else {})))
    out += [n for n in nooks() if n["n"] in meshes]
    cafe = next((b for b in d["buildings"] if b.get("id") == "cafe"), None)
    if cafe and "SM_CashRegister" in meshes:  # the till of the small robbery, on the end of the counter next to the door; she works it from behind
        out.append(put("SM_CashRegister", cafe["x"] - .46, cafe["y"] + 2.30, .91, 180, move=None))  # let into the counter: whoever climbs over it passes with his eye at 1.5
    if "home" in d:  # with tags: what the game shows and hides in the garage. They stand alone, never in a group
        out += home_things({"meshes": meshes}, always=True)
    return out


def beyond(d, meshes):
    """Boxes of the rules that no model fills, as in blocks(), for the whole town; a check, and plain stand-ins for what has no model yet."""
    placed = [t for t in town(d, meshes) if t["n"] in meshes]
    solid = [t for t in placed if not t["n"].startswith(GROUND)]
    cells = {}
    for t in solid:
        m = meshes[t["n"]]; r = max(map(abs, m["lo"][:2] + m["hi"][:2])) * max(t["sx"], t["sy"]) * 1.5
        for i in range(int((t["x"] - r) // 20), int((t["x"] + r) // 20) + 1):
            for j in range(int((t["y"] - r) // 20), int((t["y"] + r) // 20) + 1):
                cells.setdefault((i, j), []).append(t)
    return [b[:7] for b in d["boxes"] if max(b[3], b[4]) < 60 and not any(outside(t, meshes[t["n"]], b) < SLACK for t in cells.get((int(b[0] // 20), int(b[1] // 20)), []))]


def together(all_things):
    """Things of the same model stand in one group, so that they cost one draw. Name -> list of things. Traffic lights stay single, because each has its own lamps."""
    out = {}
    for t in all_things:
        if "j" not in t:
            out.setdefault(t["n"], []).append(t)
    return out


def area(b, x0, y0, x1, y1):
    """A rectangle in front of or inside a house, in the frame of the town."""
    a = math.radians(b["yaw"]); P = [(b["x"] + x * math.cos(a) - y * math.sin(a), b["y"] + x * math.sin(a) + y * math.cos(a)) for x in (x0, x1) for y in (y0, y1)]
    return [round(f(p[k] for p in P), 3) for f, k in ((min, 0), (min, 1), (max, 0), (max, 1))]


def dry(d):
    """Where no rain falls: under the railway, in the shop, in the hideout, under roofs one can walk below."""
    r, B = d["rail"], d["bounds"]
    out = [[-4.6, -.4, 4.6, 11.6], [r["x"] - 4.9, B[1] - 30, r["x"] + 4.9, B[3] + 30], [9, -1.9, 17.5, 1.6]]
    out.append([CELL[0] - .2, CELL[1] - .4, CELL[0] + 13, CELL[1] + 5.75])
    inside = {"hideout": (-6.9, .1, 6.9, 11.95), "cafe": (-4.8, -1.1, 4.8, 4), "hotel": (-5.8, -1.3, 5.8, 4.7), "coats": (-6.2, .05, 2.2, 11.8), "hardware": (-4.7, -.3, 4.7, 11.8)}
    out += [area(b, *inside[b["id"]]) for b in d["buildings"] if b.get("id") in inside]
    return out + [area(p, -1.85, -1.62, 1.85, .78) for p in d["props"] if p["n"] == "SM_Newsstand"]


def hiding():
    """Where he can hide, from Core/NRNooks.h: a lamp must not hang over such a place."""
    with open(os.path.join(ROOT, "Source", "NickelRain", "Core", "NRNooks.h"), encoding="utf-8") as f:
        return [(float(x), float(y)) for x, y in re.findall(r"\{(-?[\d.]+)f, (-?[\d.]+)f, ENook::", f.read())]


def yard_lamps(d):
    """Lamps for the back yards, which have one street lamp each and were black at night: on the back wall of every other house, over the height of a door and under the windows, and on the blank side of the shed."""
    out, wide = [], {"Tenement": 13, "Cafe": 10, "Hotel": 12}
    for g in d["yards"]:
        for y, yaw in ((g["y0"], 0), (g["y1"], 180)):
            row = sorted((b for b in d["buildings"] if b["kind"] in wide and not b.get("outer") and g["x0"] - 1 < b["x"] < g["x1"] + 1 and abs(b["y"] + 12 * math.cos(math.radians(b["yaw"])) - y) < 1), key=lambda b: b["x"])
            for b in row[yaw // 180::2]:
                a = math.radians(b["yaw"]); u = wide[b["kind"]] * -.2; out.append(put("SM_YardLamp", round(b["x"] + u * math.cos(a) - 12 * math.sin(a), 2), round(b["y"] + u * math.sin(a) + 12 * math.cos(a), 2), 4.3, (b["yaw"] + 180) % 360, move=None))
    for b in d["buildings"]:  # the sheds: both blank sides
        if b["kind"] == "Garage" and not b.get("outer") and not b.get("id"):
            for g in (-1, 1): a = math.radians(b["yaw"]); out.append(put("SM_YardLamp", round(b["x"] + 7 * g * math.cos(a) - 6 * math.sin(a), 2), round(b["y"] + 7 * g * math.sin(a) + 6 * math.cos(a), 2), 4.3, (b["yaw"] + 90 * g) % 360, move=None))
    for l in out if there("Coats", d) else ():  # its pipe would run over the window of a back door
        b = next((b for b in BACKS if math.hypot(l["x"] - b[1], l["y"] - b[2]) < 1), None)
        if b: l["x"] = round(b[1] + (-1.3 if b[3] else 1.3), 2)
    hide = hiding()
    return [l for l in out if all(math.hypot(l["x"] - x, l["y"] - y) > 6.5 for x, y in hide) and all(math.hypot(l["x"] - q["at"][0], l["y"] - q["at"][1]) > 7 for q in d["lights"] if q["k"] in ("lamp", "door"))]


ADS = ((-59.92, 5.6, "Gull", 1), (-49.96, 5.6, "Comet", 1), (-37.92, 5.6, "Radio", 1), (62.92, 5.6, "Owl", 1), (-17.02, 42.64, "Light", 0), (43.02, 42.64, "Fish", 1), (-85.96, 42.64, "Radio", 0), (-37.92, -25.8, "Fish", 0), (7.52, -25.8, "Owl", 0),
       (-37.92, -62.84, "Gull", 0), (42.52, -62.84, "Light", 1), (98.96, -62.84, "Comet", 0))  # the sides of houses that had nothing but a board with posters; the last number: with lamps


def wall_ads(d):
    """Advertisements painted over the posters, where the wall is free: 12 of the 26 sides along the streets. The others carry a way sign, an arrow or the boards of the hideout."""
    out = []
    for x, y, n, lit in ADS:
        q = next((q for q in d["props"] if q["n"] == "SM_PosterSet" and abs(q["x"] - x) + abs(q["y"] - y) < .1), None)
        if q:
            out.append(put("SM_Ad_" + n, x, y, 4.6, q["yaw"], move=None))
            if lit: out.append(put("SM_Ad_Lamps", x, y, 11.35, q["yaw"], move=None))
    return out


def rail_lamps(d):
    """A lamp in the middle of every bay of the railway: below it the street was black."""
    return [put("SM_RailLamp", q["x"], q["y"], 6.3, 90, move=None) for q in d["props"] if q["n"] == "SM_Elevated_Bay" and d["bounds"][1] - 12 < q["y"] < d["bounds"][3] + 12]


BILLS = ("Circus", "Boat", "Mayor", "Soap", "Train")


def bills(d):
    """The same five posters hung on all 40 boards. Four of five get one big bill instead, never the same one twice within sight."""
    out = []
    for i, q in enumerate(q for q in d["props"] if q["n"] == "SM_PosterSet"):
        if i % 5 == 0: continue
        far = {n: min([math.hypot(o["x"] - q["x"], o["y"] - q["y"]) for o in out if o["n"] == "SM_Bill_" + n] or [999]) + .1 * ((i + k) % 5) for k, n in enumerate(BILLS)}
        out.append(put("SM_Bill_" + max(far, key=far.get), q["x"], q["y"], q["z"], q["yaw"], move=None))
    return out


def alley_things(d):
    """Over the alleys (Art/alleys.py). At both ends of each stands the side of a corner house, blank from the boards to the roof: a fire escape on it, washing across to the row. Along the row vents and cables between the back doors. Kept away: the back of the shop, his garage, lamps and signs."""
    out, hide = [], hiding(); taken = [(q["at"][0], q["at"][1]) for q in d["lights"]] + [(l["x"], l["y"]) for l in yard_lamps(d)]; weak = {(q["at"][0], q["at"][1]) for q in d["lights"] if q["k"] == "door" and q["p"] < .5}  # those only light the cobbles under them
    boards = ((-11.2, 14.15),)  # a board that leads the way from the street: nothing may hang before it (Tools/check_ways.py)
    tall = [(b[0] - (b[4] if b[2] % 180 else b[3]), b[0] + (b[4] if b[2] % 180 else b[3]), b[1] - (b[3] if b[2] % 180 else b[4]), b[1] + (b[3] if b[2] % 180 else b[4]), b[6]) for b in d["boxes"] if b[2] % 90 == 0 and b[5] == 0 and b[6] > 6]
    wall = lambda x, y: max([t[4] for t in tall if t[0] - .05 < x < t[1] + .05 and t[2] - .05 < y < t[3] + .05] or [0])
    free = lambda x, y, r: all(math.hypot(x - a, y - b) > (2 if (a, b) in weak else r) for a, b in taken); n = 0
    for k, a in enumerate(d["alleys"]):
        g = next((g for g in (1, -1) if any(wall(x, a["c"] + g * 3.6) for x in (a["a"] + 6, a["b"] - 6)) and wall((a["a"] + a["b"]) / 2, a["c"] - g * 2.4)), 0)  # on which side the corner houses stand
        if not g: continue
        y, row, yaw = round(a["c"] + g * 3.47, 2), round(a["c"] - g * 2.15, 2), 0 if g > 0 else 180
        for e, x0 in enumerate((a["a"], a["b"])):
            s = 1 - 2 * e; h = wall(x0 + s * 6, y + g * .2); home = any(b.get("id") == "hideout" and abs(b["y"] - y) < 9 and abs(b["x"] - x0) < 3 for b in d["buildings"])
            if h < 6 or home or wall(x0 + s * 3, row - g * .2) < 6: continue
            if h > 18: out.append(put(f"SM_Alley_Escape_{n // 2 % 2}", round(x0 + s * 6.6, 2), y, 0, yaw, move=None))
            for dx, z in ((2.6, 5.3), (10.6, 6.1 if h > 18 else 5.5)):
                if any(0 < (q[0] - x0 - s * dx) * s < 5 and abs(q[1] - a["c"]) < 3 for q in boards): continue
                out.append(put(f"SM_Alley_Line_{n % 3}", round(x0 + s * dx, 2), y, z, yaw, move=None)); n += 1
            x = next((x for x in (x0 + s * 11.6, x0 + s * 9.1, x0 + s * 3.9) if free(x, a["c"], 5) and all(math.hypot(x - u, a["c"] - v) > 7 for u, v in hide)), None)  # a hiding place stays dark
            if x is not None and not (abs(x) < 16 and 5 < a["c"] < 20): out.append(put("SM_Alley_Lamp", round(x, 2), y, 4.7, yaw, move=None))
        for i in range(int((a["b"] - a["a"]) // 9)):
            x = round(a["a"] + 7 + 9 * i, 2)
            if x < a["b"] - 4 and min(wall(x + q, row - g * .2) for q in (-3, 0, 3)) > 8 and not (abs(x) < 9 and 5 < a["c"] < 20) and all(abs(x - u) > 3.4 or abs(v - row) > 2.5 for u, v in taken) and all(abs(x - q["x"]) > 2.4 or abs(q["y"] - row) > 1 for q in d["props"] if q["n"] == "SM_AlleyPipes"):
                out.append(put(f"SM_Alley_Vent_{(i + k) % 2}", x, row, 0, (yaw + 180) % 360, move=None))
    return out


# The three shops of phase 4, step 2. Name; where its front or its door stands, and how it is turned; the house it belongs to; its lamps in its own frame: x, y, z, candela, radius.
# Docs/PHASE4_STEP2.md, section 6. The order is that of Game/NRTownStores.h, which knows the hours and who stands behind the counter
STORES = (("Tools", -68.94, -20.2, 180, ((-2.4, 1.5, 2.5, 13, 6), (.6, 1.3, 2.4, 15, 7), (3.3, 1.3, 2.4, 15, 7), (-4.0, 1.5, 2.3, 6, 5), (-2.4, -.25, 2.7, 4, 4)), (-68.94, -20.2)),
          ("Guns", -64.94, -56.44, 180, ((.05, .40, 2.08, 5, 4), (0, .05, 1.75, 2.2, 3)), (-67.94, -68.44)),
          ("Scrap", 62.94, -41.32, -90, ((-1.2, 2.4, 3.05, 26, 8), (1.2, 2.2, 3.05, 26, 8), (.1, 4.2, 2.9, 20, 7)), (62.94, -44.32)),
          ("Coats", 24, -20.2, 180, ((-3.6, 2.6, 2.40, 10, 7), (.1, 2.9, 2.40, 10, 7), (-.2, 5.5, 2.2, 6, 5), (-5.0, 5.2, 2.5, 6, 4.5), (.25, .45, 2.5, 8, 4), (-2.4, .3, 2.7, 4, 4), (-2.7, 9.2, 2.1, 11, 6)), (24, -20.2)),
          ("Radio", 26, 48.24, 180, ((-2.4, 1.5, 2.6, 12, 6), (-.2, 1.9, 2.5, 13, 7), (2.0, 1.9, 2.5, 13, 7), (3.9, 1.9, 2.5, 9, 6), (1.6, .45, 2.5, 6, 4), (-2.4, -.25, 2.7, 4, 4)), (26, 48.24)),
          ("Box", 13.7, 0, 0, ((0, .10, 1.98, 1.8, 2.0), (0, .66, 1.80, .8, 1.4), (0, -.95, 2.0, 2.2, 3)), (13.7, 0)))  # the ticket box: Art/ticketbox.py. Ackerly, step 3: Art/coats.py
FURS = [(-6.08, y, 2.06, n) for y, n in ((4.15, "SM_Fur_Mink"), (4.80, "SM_Fur_Fox"), (5.45, "SM_Fur_Mink"), (6.10, "SM_Fur_Fox"))]   # as HOOKS in Art/coats.py


# The cafe is number 3: it shuts for one hour before six (nrt::CafeDoor in Game/NRTownStores.h). Its own lamps in the plan, those within its walls and before its front, burn while it is open; then, in its own frame, one small lamp at the till and the one over the door, which also falls on the card in the window and the chairs on the table
COMET = ("Comet", 37.7, 0, 0, ((.10, 2.20, 1.42, 5.5, 4.5), (-2.0, -.25, 2.75, 5, 3.6), (-3.3, 1.5, 2.3, 2.2, 3)))


STEP3 = bool(os.environ.get("NR_STEP3"))  # for testers: the stores of step 3 stand there although the map has no room for them yet


TAPS = ((-2.6, 12.0, 180), (86.6, -33.3, 0))  # where the line of a telephone comes down a wall: Core/NRSpy.h, TapSpots


def listens(p, d):
    """The booth in front of Moreau's: its receiver is a thing of its own, he takes it off and listens."""
    return p["n"] == "SM_PhoneBooth" and abs(p["x"] - 8.9) + abs(p["y"] + 2.95) < .2 and there("Box", d)


def there(name, d=None):
    """A store of step 3 comes as soon as the map knows its room (Art/district.py, STEP3); before that he would run into an old stoop nobody sees."""
    return name not in ("Coats", "Hardware", "Radio", "Box") or STEP3 or any(b.get("room") == {"Radio": "coats", "Box": "coats"}.get(name, name.lower()) for b in (d or load())["buildings"])


HARDWARE = ("Hardware", -68.94, -20.2, 180, ((-3.1, 2.6, 2.5, 12, 7), (1.6, 2.65, 2.5, 14, 7.5), (-3.1, 5.6, 2.5, 9, 6), (1.3, 5.35, 2.5, 13, 7), (1.6, .45, 2.45, 7, 4), (-2.4, -.25, 2.7, 4, 4), (-2.7, 9.2, 2.1, 11, 6)), (-68.94, -20.2))  # the same shop as a real room: Art/hardware.py
PIECES = ((-.15, 5.36, 180, "SM_Hard_Till"), (1.62, 5.38, 172, "SM_Hard_Box"), (2.14, 5.40, 185, "SM_Hard_Box"), (2.70, 5.37, 178, "SM_Hard_Box"))   # as in Art/hardware.py


BACKS = (("Hardware", -66.54, -32.2, 0, "E"), ("Coats", 26.4, -32.2, 0, "G"), ("Radio", 28.4, 36.24, 0, "I"), ("Scrap", 69.0, -37.32, 180, "J"))   # the four back doors, PLACES in Art/backdoors.py, and the letter of the door for Game/NRTownHome.cpp
SHELF = ((-.27, .98, .665), (.27, .98, .665), (-.27, .98, 1.165), (.27, .98, 1.165))


DOG = (71.5, -36.5)                                       # where he lies, DogAt in Core/NRStores.h; the ring of his chain is in the wall of the garage


def dog_things(d=None):
    """The dog of the salvage yard in his parts, and what lies round him: Art/dog.py. Game/NRTownDog.cpp moves the parts; here they only have to stand somewhere."""
    if not there("Coats", d): return []
    one = lambda n, tag: put(f"SM_Dog_{n}", *DOG, .3, 0, tags=("NRDog", tag))
    out = [one(n, n) for n in ("Body", "Neck", "Head", "Lids", "Jaw", "Tail", "Tip", "Sausage")] + [one(n, f"{n}{k}") for n in ("Arm", "Fore", "Paw", "Thigh", "Shank", "Foot") for k in (0, 1)] + [one("Chain", f"Link{k}") for k in range(16)]
    return out + [put("SM_Dog_Yard", 73.0, -37.32, 0, 90, tags=("NRDogYard",)), put("SM_Dog_Sack", *DOG, .012, 8, tags=("NRDogYard",))]


def at_back(k, x, y):
    _, X, Y, yaw, _ = BACKS[k]; g = -1 if yaw else 1
    return round(X + g * x, 3), round(Y + g * y, 3)


def shops(d=None):
    """The stores that stand in the town, in the order of nrt::Stores. None in the place of one that still waits for its room."""
    return [HARDWARE if k == 0 and there("Hardware", d) else q if there(q[0], d) else (None,) * 6 for k, q in enumerate(STORES)]


def stores(man):
    """What changes at the three shops and the cafe with the hour: name of the model, place, which shop, open or shut."""
    return [put(f"SM_Store_{n}_{w}", x, y, 0, yaw, store=k, when=w) for k, (n, x, y, yaw) in enumerate([q[:4] for q in shops()] + [COMET[:4]]) for w in ("Open", "Shut") if n and f"SM_Store_{n}_{w}" in man["meshes"]]


# The garage of Bell and Son as it grows (phase 4, step 2; Art/home_steps.py), in the frame of the house. Lamps: from which step on, x, y, z, candela, radius, colour
HOME = (-85.94, 24.12, -90)
HOME_LAMPS = ((2, -5.05, 1.35, .85, 34, 6, (1, .40, .11)), (2, -4.6, 6.1, 2.9, 62, 9, (1, .70, .38)), (2, .3, 5.0, 2.9, 62, 9, (1, .70, .38)), (3, -4.5, 8.7, 2.0, 11, 5, (1, .74, .45)), (4, 3.5, 1.6, 2.1, 13, 5, (1, .62, .32)), (5, 5.6, 2.9, 3.1, 9, 5, (.25, .95, .85)))
LIFT, WASH = ((-3.0, 7.6, 1.05), (-68.5, 27.12))      # the car on the lift (house), the car wash (town)
RANGE = ((6, 4.95), (9, 5.75), (12, 4.35))                  # metres from the shooter, and x in the house


CELL = (400, 300)                                         # the cells of the police station (Art/cells.py), far outside the town, yaw 0. Lamps: x, y, z, candela, radius, colour, and for the street lamp that throws the bars of the window on the floor: to where it looks, its half angle
CELL_LAMPS = ((1.5, 1.25, 2.86, 15, 6, (1, .70, .38)), (4.2, 1.25, 2.86, 34, 7.5, (1, .70, .38), (4.2, 2.9, 1), 80), (4.2, 3.7, 2.5, 2.6, 4, (1, .74, .46)), (1.5, 3.7, 2.5, 2.2, 4, (1, .74, .46)), (6.9, 3.7, 2.5, 2.2, 4, (1, .74, .46)), (6.9, 1.25, 2.86, 15, 6, (1, .70, .38)), (10.33, 1.59, 1.72, 6, 5, (1, .72, .42)), (10.33, 3.81, 1.72, 6, 5, (1, .72, .42)), (10.95, 2.55, 1.50, 2, 2.5, (.55, 1, .62)),
              (7.75, 13.75, 5.3, 1300, 19, (.74, .86, 1), (4.2, 5.5, 2.5), 5.5), (3.4, 8.2, 4.2, 110, 16, (.95, .84, .70), (4.5, 15.2, 5), 70, 0), (11.0, 8.2, 4.2, 110, 16, (.95, .84, .70), (11, 15.2, 5), 70, 0))


def at_home(x, y):
    a = math.radians(HOME[2])
    return round(HOME[0] + x * math.cos(a) - y * math.sin(a), 3), round(HOME[1] + x * math.sin(a) + y * math.cos(a), 3)


def home_things(man, always=False):
    """What the game shows there one after the other: name of the model, place, and its tags. A letter and a number say when: Game/NRTownHome.cpp. always: without what only testers see until the rules know it."""
    out = [put(f"SM_Home_{k}", *HOME[:2], 0, HOME[2], tags=("NRGrows", f"H{k}")) for k in range(2, 6)] + [put(f"SM_Pile_{w}_{k}", *HOME[:2], 0, HOME[2], tags=("NRPile", w, f"H{k}")) for w in ("Dirty", "Clean") for k in range(1, 6)]
    out.append(put("SM_Range_Old", *HOME[:2], 0, HOME[2], tags=("NRGrows", "R0", "Only")))
    if not always:
        show = lambda n, x, y, z, yaw, *tags: out.append(put(n, x, y, z, yaw, tags=("NRGrows",) + tags))
        for k, (far, x) in enumerate(RANGE):
            show(f"SM_Range_Foot_{far}", *at_home(x, 13.95 + far), 0, HOME[2], "R1")
            out.append(put("SM_Range_Plate", *at_home(x, 13.95 + far), .13, HOME[2], tags=("NRPlate", f"R{k}")))
        show("SM_Range_Slate", *at_home(3.78, 16.7), 0, HOME[2] + 10, "R1")
        (cx, cy), up = at_home(*LIFT[:2]), LIFT[2]
        show("SM_Lift_Up", cx, cy, 0, 180, "L1"); show("SM_Sedan_Body", cx, cy, up, 180, "L1")
        for x in (-1.62, 1.62):
            for y in (-.805, .805):
                for n, w in (("SM_Wheel_Sedan", "T0"), ("SM_Part_Wheel", "P0")): show(n, cx - x, cy - y, up + .35, 180 if y < 0 else 0, w)
        for k, n in enumerate(("Boot", "Plates", "Pipes")): show(f"SM_Part_{n}", cx, cy, up, 180, f"P{k + 1}")
        show("SM_Wash", *WASH, 0, 0, "W1"); show("SM_Wash_Lit", *WASH, 0, 0, "W2"); show("SM_Wash_Shut", *WASH, 0, 0, "W1", "Only")
        for k, (x, y, z, n) in enumerate(FURS if there("Coats") else ()): show(n, 24 - x, -20.2 - y, z, 270, f"F{k + 1}")  # the four furs of Ackerly go one by one
        for k, (x, y, a, n) in enumerate(PIECES if there("Hardware") else ()): show(n, -68.94 - x, -20.2 - y, 1.045, 180 + a, f"D{k + 1}")  # the till and three boxes of Canal Hardware
        for k, q in enumerate(q for q in load()["props"] if q["n"] == "SM_Newsstand"):  # the boards of the newsstands, after one at night
            for s, n in ((1, "Shut"), (2, "Pried")): show(f"SM_News_{n}", q["x"], q["y"], 0, q["yaw"], f"Q{s}", "Only")
        if there("Box"):
            out.append(put("SM_Pin_Board", HOME[0] + 5.75, HOME[1] - 4.20, 1.93, 180, tags=("NRPinBoard",)))
            out += [put("SM_Stage_Door", 13.42, 12.0, 0, 180, tags=("NRBack",)), put("SM_Stage_Rack", 12.15, 12.78, 0, 180, tags=("NRBack",))]  # Otto, step 3, point 12: Art/hotstreet.py
            show("SM_Booth_Receiver", 8.9, -2.95, 0, 0, "X0", "Only")
            for k, (x, y, a) in enumerate(TAPS): out.append(put("SM_Spy_Line", x, y, 1.5, a, tags=("NRBack",))); show("SM_Spy_Tap", x, y, 1.5, a, f"V{k + 1}", "Only")
            out.append(put("SM_Ticket_Booth", 13.7, 0, 0, 0, tags=("NRBack",))); out.append(put("SM_Ticket_Roll", 13.7, 0, 0, 0, tags=("NRBack",))); show("SM_Ticket_Money", 13.7, 0, 0, 0, "M1")
        for k, (n, x, y, a, w) in enumerate(BACKS if there("Coats") else ()):
            out.append(put(f"SM_Back_{n}_Frame", x, y, 0, a, tags=("NRBack",))); show(f"SM_Back_{n}_Awake", x, y, 0, a, f"N{k}")
            for s, v in enumerate(("Shut", "Pried", "Open")): show(f"SM_Back_{n}_{v}", x, y, 0, a, f"{w}{s}", "Only")
            if k < 2: continue
            out.append(put(f"SM_Back_{n}_Room", x, y, 0, a, tags=("NRBack",)))
            for s, (u, v, z) in enumerate(SHELF): show(f"SM_Back_{n}_{s + 1}", *at_back(k, u, v), z, a, f"{'OS'[k - 2]}{s + 1}")
        if there("Coats"): show("SM_Back_Radio_Wire", *BACKS[2][1:3], 0, 0, "U0", "Only"); show("SM_Back_Radio_Wire_Cut", *BACKS[2][1:3], 0, 0, "U1", "Only")
        show("SM_Crew_Photo", COMET[1] - 2.45, COMET[2] + 3.955, 1.72, 0, "K1")  # on the back wall, straight ahead of whoever comes in
        (cx, cy), up = CELL, 1.68
        show("SM_Cells", cx, cy, 0, 0, "C1"); show("SM_Cell_Pane", cx, cy, 0, 0, "C1"); show("SM_Cell_Brick", cx + 4.767, cy + 5.3, .6805, 0, "C1"); show("SM_Lamp_Banker", cx + 10.95, cy + 2.55, 1.186, -90, "C1")
        for x, yaw in ((.3, 0), (3.0, 0), (5.7, -76)): show("SM_Cell_Door", cx + x + .55, cy + 2.2, 0, yaw, "C1")
        for x in (-10.3, 2.8, 15.9): show("SM_House_Tenement", cx + x, cy + 16.6, up, 0, "C1")
    return [t for t in out + [put("SM_Home_SafeDoor", *at_home(-.20, 11.01), 0, HOME[2], tags=("NRSafeDoor",))] if t["n"] in man["meshes"] or "Sedan" in t["n"]]


def town_lights(d):
    """Every lamp of the town. Candela and metres as on the street of the test; far: from where on it is left out."""
    kinds = {"lamp": (24, 13), "neon": (30, 8), "sign": (12, 6), "door": (12, 6), "room": (24, 9)}
    out = []
    for l in d["lights"]:
        power, radius = kinds[l["k"]]
        x, y, z = l["at"]
        out.append(dict(x=x, y=y, z=z, color=l["c"], cd=round(power * l["p"], 3), radius=radius, kind=l["k"], far=SEEN[l["k"]]))
    for l in [o for o in out if o["kind"] == "door" or (o["kind"] == "sign" and o["z"] < 4.5)]:  # the lamps of the alleys, and those over a name there: the bare bulb only reached the wall. Under its shade it throws a pool on the cobbles, down and away from the wall, for it has no shadow and would shine into the houses
        way = min((dict(d=abs(l["y" if a["axis"] == "x" else "x"] - a["c"]), a=a) for a in d["alleys"] if a["a"] - 1 <= l["x" if a["axis"] == "x" else "y"] <= a["b"] + 1), key=lambda w: w["d"], default=None)
        if way and way["d"] < (4 if l["kind"] == "door" else 1.5):
            a, s = way["a"], 1 if way["a"]["c"] > l["y" if way["a"]["axis"] == "x" else "x"] else -1
            out.append({**l, "cd": 26, "radius": 9, "far": 30, "kind": "door", "down": 90 * s if a["axis"] == "x" else 90 - 90 * s})
    wide = {"Tenement": 13, "Cafe": 10, "Hotel": 12}  # every house of these has a shaded lamp over its back door (shell() in Art/kit/buildings.py). In the alley behind the shop they have a light of their own; in the other yards they hung there dark
    for b in d["buildings"]:
        if b["kind"] in wide and not b.get("outer"):
            a = math.radians(b["yaw"]); u, v = wide[b["kind"]] * .3, 12.35; x, y = b["x"] + u * math.cos(a) - v * math.sin(a), b["y"] + u * math.sin(a) + v * math.cos(a)
            if all(math.hypot(x - o["x"], y - o["y"]) > 3.5 for o in out if o["kind"] == "door") and all(math.hypot(x - u, y - v) > 3.5 for u, v in hiding()): out.append(dict(x=round(x, 2), y=round(y, 2), z=2.6, color=(1, .72, .42), cd=34, radius=9, kind="door", far=38, down=90 + b["yaw"]))
    for l in yard_lamps(d):  # the pool on the ground, and a little that falls back on the wall, so that one sees where the yard ends
        q = dict(x=round(l["x"] + 1.2 * math.sin(math.radians(l["yaw"])), 2), y=round(l["y"] - 1.2 * math.cos(math.radians(l["yaw"])), 2), z=l["z"] - .1, color=(1, .74, .45), kind="door", far=60)
        out += [{**q, "cd": 110, "radius": 16, "down": l["yaw"] - 90}, {**q, "cd": 16, "radius": 9}]
    for l in wall_ads(d):
        if l["n"] == "SM_Ad_Lamps": a = math.radians(l["yaw"]); out += [dict(x=round(l["x"] + u * math.cos(a) + 1.7 * math.sin(a), 2), y=round(l["y"] + u * math.sin(a) - 1.7 * math.cos(a), 2), z=10.6, color=(1, .76, .50), cd=42, radius=9, kind="sign", far=75) for u in (-2.0, 2.0)]
    for l in alley_things(d):
        if l["n"] == "SM_Alley_Lamp": g = 1 if l["yaw"] == 0 else -1; out.append(dict(x=l["x"], y=l["y"] - g * 3.35, z=4.25, color=(1, .72, .42), cd=48, radius=12, kind="door", far=55))
    if there("Box", d): out.append(dict(x=13.42, y=12.84, z=2.36, color=(1, .72, .42), cd=70, radius=8, kind="door", far=40, down=90))  # over the stage door
    for l in rail_lamps(d): out.append(dict(x=l["x"], y=l["y"], z=5.35, color=(1, .70, .40), cd=60, radius=13, kind="door", far=70))
    for b in d["buildings"]:  # what one sees through the windows of the halls, and the lamps over the gates
        for x, y, z, cd, r in {"ferry": ((-5.8, 2.4, 4.3, 26, 9), (0, 5.2, 4.3, 30, 9), (5.8, 2.4, 4.3, 26, 9)), "radio": ((-4.6, 2.4, 3.0, 12, 6), (.15, 2.6, 3.0, 13, 6), (4.6, 2.5, 3.0, 12, 6)), "pier": ((-2.4, -1.45, 5.7, 60, 11), (2.4, -1.45, 5.7, 60, 11)),
                            "bank": ((-3.4, 5.2, 8.2, 105, 12), (3.4, 5.2, 8.2, 105, 12), (0, 8.9, 8.6, 60, 7), (-5.6, 7.6, 3.6, 26, 7), (5.6, 7.6, 3.6, 26, 7)), "power": ((-8.1, 4.2, 11.3, 120, 13), (0, 4.2, 11.3, 120, 13), (8.1, 4.2, 11.3, 120, 13), (-1.8, -1.75, 4.6, 60, 11), (1.8, -1.75, 4.6, 60, 11), (-9, -1.75, 4.6, 40, 11), (9, -1.75, 4.6, 40, 11))}.get(b.get("id"), ()):
            a = math.radians(b["yaw"]); q = dict(x=round(b["x"] + x * math.cos(a) - y * math.sin(a), 2), y=round(b["y"] + x * math.sin(a) + y * math.cos(a), 2), z=z, color=(1, .74, .45), cd=cd, radius=r, far=130 if b["id"] in ("bank", "power") and y > 0 else 60)  # these two are seen down a whole street
            out.append({**q, "kind": "sign", "cd": cd / 2} if y < 0 else {**q, "kind": "room"})
    if "home" in d:
        for k, (n, x, y, yaw, lamps, _) in enumerate(shops(d)):  # they burn while the shop is open
            if not n: continue
            a = math.radians(yaw)
            out += [dict(x=round(x + u * math.cos(a) - v * math.sin(a), 2), y=round(y + u * math.sin(a) + v * math.cos(a), 2), z=z, color=(1, .55, .28) if k == 1 else (1, .82, .60) if k == 3 else (1, .74, .45), cd=cd, radius=r, kind="room", far=70, store=k) for u, v, z, cd, r in lamps]
        for o in out:
            if o["kind"] in ("room", "sign", "neon") and abs(o["x"] - COMET[1]) < 5 and -1.5 < o["y"] - COMET[2] < 4.2 and o["z"] < 4: o["store"] = len(STORES)
        out.append(dict(x=-66.54, y=-20.30, z=1.98, color=(1, .74, .46), cd=2.6, radius=3, kind="room", far=40, store=0, when="Shut"))  # the globe over the door of the hardware shop, on the card "Closed"
        out += [dict(x=COMET[1] + u, y=COMET[2] + v, z=z, color=(1, .66, .34), cd=cd, radius=r, kind="room", far=40, store=len(STORES), when="Shut") for u, v, z, cd, r in COMET[4]]
        if there("Coats", d): out.append(dict(x=73.0, y=-36.55, z=1.9, color=(1, .70, .40), cd=16, radius=7.5, kind="sign", far=45))  # over the name of the dog
        if there("Coats", d):  # the back doors: the lamp beside each, the bulb in the two store rooms, and the window over the door once somebody is awake
            for k in range(4):
                (x, y), (u, v) = at_back(k, -.86, -.62), at_back(k, 0, -.70)
                out.append(dict(x=x, y=y, z=2.20, color=(1, .70, .40), cd=5, radius=5.5, kind="sign", far=45)); out.append(dict(x=u, y=v, z=2.70, color=(1, .74, .42), cd=6, radius=5, kind="room", far=45, step=f"N{k}"))
                if k < 2:  # the two real rooms at night: the bulb of the storeroom stays on, and a weak one over what there is to take
                    hx, hy = ((-68.94, -20.2), (24, -20.2))[k]
                    for u, v, z, cd, r in ((-2.7, 9.2, 2.1, 8, 6), ((1.3, 5.35, 2.5, 5, 5), (-5.0, 5.2, 2.5, 5, 4.5))[k]): out.append(dict(x=round(hx - u, 2), y=round(hy - v, 2), z=z, color=(1, .74, .46), cd=cd, radius=r, kind="room", far=30, store=(0, 3)[k], when="Shut"))
                if k > 1: (x, y) = at_back(k, 0, .60); out.append(dict(x=x, y=y, z=2.12, color=(1, .74, .46), cd=4, radius=2.4, kind="room", far=25))
        x, y = at_home(.2, 11.12)
        out.append(dict(x=x, y=y, z=1.10, color=(1, .84, .62), cd=1.5, radius=1.6, kind="room", far=12, safe=True))  # burns while the safe stands open
        for k, u, v, z, cd, r, c in HOME_LAMPS:
            x, y = at_home(u, v)
            out.append(dict(x=x, y=y, z=z, color=c, cd=cd, radius=r, kind="room", far=40, step=f"H{k}"))
        for x, y, z, cd, c in ((WASH[0] - 1.5, WASH[1], 3.0, 60, (1, .90, .72)), (WASH[0] + 1.5, WASH[1], 3.0, 60, (1, .90, .72)), (WASH[0] + 4.4, WASH[1], 3.9, 22, (.25, .95, .85))):
            out.append(dict(x=x, y=y, z=z, color=c, cd=cd, radius=8, kind="room", far=60, step="W2"))
        for x, y, z, cd, r, c, *to in CELL_LAMPS:
            l = dict(x=CELL[0] + x, y=CELL[1] + y, z=z, color=c, cd=cd, radius=r, kind="room", far=40, step="C1")
            if to: (u, v, w), wide, *bare = to; l.update(down=round(math.degrees(math.atan2(v - y, u - x)), 2), pitch=round(math.degrees(math.atan2(w - z, math.hypot(u - x, v - y))), 2), cone=(wide * .8, wide), shadow=not bare)
            out.append(l)
    if "home" not in d:  # the strong bulb in the garage, BULBS in Web/src/street.js; phase 3 brings its own lamps
        out.append(dict(x=-77.5, y=23.5, z=3.3, color=(1, .70, .40), cd=80, radius=13, kind="room", far=26))
    else:  # names that have lamps drawn over them and were dark: "Moreau's, at the next corner" three times before Cannery Street, the street lamps stand behind those boards, Meridian Bank, and the four boards on Foundry Road
        out += [dict(x=x, y=y, z=z, color=(1, .72, .42), cd=14, radius=5, kind="sign", far=45) for x, y, z in ((-88.79, -62.9, 9), (-20.35, -62.9, 9), (59.84, -66.4, 6))] + [dict(x=x, y=-18.4, z=14.6, color=(1, .72, .42), cd=14, radius=6, kind="sign", far=70) for x in (86.8, 92.1)] + [dict(x=x, y=y, z=9, color=(1, .72, .42), cd=14, radius=5, kind="sign", far=45) for x, y in ((116.55, -62.9), (116.55, 4.5), (101.85, -25.6), (101.85, 42.9))]
    return out


def shop():
    """The pawnshop piece by piece, in the frame of the rules. move: how it opens. on: the piece it hangs on."""
    with open(os.path.join(ROOT, "Art", "kit_data", "pawnshop_layout.json"), encoding="utf-8") as f:
        rows = json.load(f)["pieces"]
    return [dict(id=e["id"], n=e["asset"], x=e["pos"][0], y=e["pos"][1], z=e["pos"][2], yaw=e["yaw"], move=e.get("move"), on=e.get("rides_on"), loot=e.get("loot", False), light=e.get("light")) for e in rows]


def panes(man):
    """Every sheet of glass in the shop that can break: its model, and the piece it sits in."""
    of = {}
    for n, m in man["meshes"].items():
        if "pane" in m:
            of.setdefault(m["pane"], []).append(n)
    return [dict(n=n, piece=e) for e in shop() for n in sorted(of.get(e["n"], []))]


BY_GAME = ("SM_Way_Ladder", "SM_Way_GrateFrame", "SM_Way_GrateLid")  # the game itself puts these in place: ANRTown::ShowWays


def signs(d, man):
    """Landmarks and signs that lead the way: name of the model, place, turn, and what moves it. Only for the town they were painted for."""
    if not grown(d):
        return []
    out = [q for q in yard_lamps(d) + wall_ads(d) + rail_lamps(d) + bills(d) + alley_things(d) if q["n"] in man["meshes"]]
    for n, m in man["meshes"].items():
        if n.startswith("SM_Way_") and n not in BY_GAME:
            at = m.get("at", (0, 0, 0))
            turns = (0, 90, 180, -90) if m.get("move") in ("Hour", "Minute") else (0,)  # the Ferry House has a dial on every side
            out += [put(n, *at, yaw, move=m.get("move")) for yaw in turns]
    return out
