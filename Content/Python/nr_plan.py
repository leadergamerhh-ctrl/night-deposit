"""What stands where on the street of the Unreal test. No Unreal in here, so that Tools/check_street.py can prove it anywhere.
Everything comes from Art/kit_data/district.json, which also makes the collision boxes of the rules. Metres, x east, y north, turns in degrees to the left."""
import json
import math
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
CORE = (-40, -36, 72, 72)            # the block of the shop and the streets around it, in full detail
STREET = (-110, -20.3, 120, .1)      # and Nickel Street to both ends, since one looks along it
TOPS = {"SM_Bld_Pawnshop": .958}     # the house is a little shallower on this lot
NAMED = ("Cafe", "Hotel", "VelvetHour")
START = (2.2, -3.0, 90)              # on the pavement, looking at the door of the shop: place, and the turn of art that points along +x
SHADOWS = 6                          # so many lamps nearest to the shop throw shadows; the others only shine


def load():
    with open(os.path.join(ROOT, "Art", "kit_data", "district.json"), encoding="utf-8") as f:
        return json.load(f)


def near(x, y):
    return any(a[0] <= x <= a[2] and a[1] <= y <= a[3] for a in (CORE, STREET))


def put(name, x, y, z=0.0, yaw=0.0, sx=1.0, sy=1.0, **more):
    return dict(n=name, x=x, y=y, z=z, yaw=yaw, sx=sx, sy=sy, **more)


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
                out.append(put(f"SM_Name_{b['kind']}_{b['v'] % 3}", b["x"], b["y"], 0, b["yaw"]))
    for p in d["props"]:
        if near(p["x"], p["y"]) or p["n"] == "SM_Elevated_Bay":  # the railway runs through
            more = {"j": p["j"]} if "j" in p else {}
            out.append(put(p["n"], p["x"], p["y"], p["z"], p["yaw"], p.get("sx", 1), **more))
    return out


def models():
    return {t["n"] for t in things(load())}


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
