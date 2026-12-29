"""Proves what can be proven about the street of the Unreal test without Unreal:  python3 Tools/check_street.py [--save places.json]
Files, places against the collision boxes of the rules, and a full run of Content/Python with a stand-in for Unreal.
It says nothing about whether Unreal compiles, how the street looks or how fast it is."""
import json
import math
import os
import re
import struct
import sys
import tempfile
import types
sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(HERE)
sys.path[:0] = [HERE, os.path.join(ROOT, "Content", "Python")]
import nr_plan as plan
import unreal_stand_in as stand_in

ART, bad = os.path.join(ROOT, "Art", "unreal"), 0


def say(ok, name, detail=""):
    global bad
    bad += not ok
    print("PASS" if ok else "FAIL", name, detail if ok or ":" in detail[:9] or "wrong" in detail else f"wanted: {detail}")


def tell(wrong, name, right):
    say(not wrong, name, right if not wrong else f"{len(wrong)} wrong: " + "; ".join(map(str, wrong[:8])))


man, d = json.load(open(os.path.join(ART, "manifest.json"))), plan.load()
meshes = man["meshes"]; things, later = plan.known(plan.things(d), meshes)
blocks, lights = plan.blocks(d, meshes, things), plan.lights(d)

# ---------------------------------------------------------------- files
CARS = set()
for body, whole, front, back in re.findall(r'\{"[^"]*", "(\w*)", "(\w+)", "(\w*)", "(\w*)"', open(os.path.join(ROOT, "Source", "NickelRain", "Trial", "NRTrialView.h")).read()):
    CARS |= {body, front, back} if body else {whole}  # the cars are shown by the code, see Docs/UNREAL_TEST.md
say(len(CARS) >= 8, "cars_of_the_code", ", ".join(sorted(CARS)))
have = {f[:-4] for f in os.listdir(ART) if f.endswith(".fbx")}
used = {t["n"] for t in things} | CARS | {"SM_Rain"}
tell(sorted((CARS | {"SM_Rain"}) - set(meshes)), "models_named", f"{len(used)} models for the street and the cars" + (", not used any more: " + ", ".join(sorted(set(meshes) - used)) if set(meshes) - used else ""))
if later: print("LATER", "models_not_made_yet", ", ".join(later) + ". What is solid of them stands as a plain block. When the town has settled:  cd Art && ./bl unreal/make_pieces.py " + " ".join(later))
tell(sorted(have ^ set(meshes)), "models_there", f"{len(have)} files, none too many")
wrong, total = [], 0
for n in sorted(have & set(meshes)):
    path, m = os.path.join(ART, n + ".fbx"), meshes[n]; size = os.path.getsize(path); total += size
    if not 10_000 < size < 2_000_000: wrong.append(f"{n} has {size} bytes"); continue
    s = stand_in.shape(path); lo, hi = m["lo"], m["hi"]
    off = max(abs(a - b * 100) for a, b in zip((*s["lo"], *s["hi"]), (lo[0], -hi[1], lo[2], hi[0], -lo[1], hi[2])))
    if off > .2: wrong.append(f"{n} is {off:.1f} cm off")
    if s["turned"]: wrong.append(f"{n} is turned in its file")
    if s["slots"] != m["materials"]: wrong.append(f"{n} has other slots")
    if s["tris"] != m["tris"]: wrong.append(f"{n} has {s['tris']} triangles, not {m['tris']}")
    if s["axes"] != (2, 1, 1, -1, 0, 1) or s["unit"] != 1: wrong.append(f"{n} axes {s['axes']} unit {s['unit']}")
    if not s["normals"] or s["uv"] != 1: wrong.append(f"{n} lacks normals or has {s['uv']} UV sets")
tell(wrong, "models_sound", f"size, slots, triangles, axes, normals and one UV set; {total / 1e6:.1f} MB")
wrong, sheets = [], [os.path.join(ROOT, "Art", "textures", f"T_{t}_{k}.png") for t in {m["texture"] for m in man["materials"].values() if m["texture"]} | {"Asphalt"} for k in "CNR"]
small = [os.path.join(ART, f"T_{n}.png") for n in ("Flat_C", "Flat_N", "Flat_R", "Rain")]
for f in sheets + small:
    head = open(f, "rb").read(33) if os.path.isfile(f) else b""
    if head[:8] != b"\x89PNG\r\n\x1a\n": wrong.append(os.path.basename(f) + " is no picture"); continue
    w, h = struct.unpack(">II", head[16:24])
    if w != h or w & (w - 1): wrong.append(f"{os.path.basename(f)} measures {w} x {h}")
tell(wrong, "textures", f"{len(sheets)} from Art/textures ({sum(map(os.path.getsize, sheets)) / 1e6:.1f} MB, in git already), {len(small)} small ones here")
tell([s for m in meshes.values() for s in m["materials"] if s not in man["materials"] and s != "M_Rain"], "materials", f"{len(man['materials'])}, each slot has one")

# ---------------------------------------------------------------- places
header = open(os.path.join(ROOT, "Source", "NickelRain", "Core", "NRDistrictMap.h")).read()
body = header.split("constexpr BoxDef Boxes[] = {")[1].split("};")[0]
rows = [[float(v.rstrip("f")) for v in r.split(", ")] for r in re.findall(r"\{([^{}]+)\}", body)]
off = max((abs(a - b) for r, b in zip(rows, d["boxes"]) for a, b in zip(r, b)), default=9)
say(len(rows) == len(d["boxes"]) and off < .0011, "same_plan_as_the_rules", f"{len(rows)} boxes in NRDistrictMap.h, {len(d['boxes'])} in district.json, largest difference {off:.4f} m")
x0, y0, x1, y1 = d["bounds"]; EDGE = 61  # the railway and the houses across the last streets stand behind the edge
tell([t["n"] for t in things if not (x0 - EDGE < t["x"] < x1 + EDGE and y0 - EDGE < t["y"] < y1 + EDGE and -.2 <= t["z"] < 30)], "inside_the_map", f"{len(things)} models")
beyond = sum(not (x0 <= t["x"] <= x1 and y0 <= t["y"] <= y1) for t in things)
tell([t["n"] for t in things if not (x0 <= t["x"] <= x1 and y0 <= t["y"] <= y1) and not t["n"].startswith(("SM_Bld", "SM_Name", "SM_Elevated", "SM_Sign", "SM_Neon", "SM_Barricade", *plan.GROUND))], "behind_the_edge", f"{beyond} stand there, only houses, their signs, the railway, the ends of the roads and what closes them")


def corners(b, grow=0.0):
    a = math.radians(b[2]); c, s = math.cos(a), math.sin(a)
    return [(b[0] + u * (b[3] + grow) * c - v * (b[4] + grow) * s, b[1] + u * (b[3] + grow) * s + v * (b[4] + grow) * c) for u, v in ((-1, -1), (1, -1), (1, 1), (-1, 1))]


def in_box(b, x, y, grow=0.0):
    a = math.radians(-b[2]); x, y = x - b[0], y - b[1]
    return abs(x * math.cos(a) - y * math.sin(a)) <= b[3] + grow and abs(x * math.sin(a) + y * math.cos(a)) <= b[4] + grow


# every wall of the rules is drawn, and every house that is drawn is solid
real = [b for b in d["boxes"] if max(b[3], b[4]) < 60]; solid = [t for t in things if not t["n"].startswith(plan.GROUND)]
plain = {tuple(b) for b in blocks}; left = [b for b in real if tuple(b[:7]) in plain]; c = plan.CORE
waits = [t for t in plan.things(d) if t["n"] in later]
bare = [b for b in left if c[0] + 3 < b[0] < c[2] - 3 and c[1] + 3 < b[1] < c[3] - 3]  # at the border a box may belong to a house that stands just outside
early = [b for b in bare if any(math.hypot(b[0] - t["x"], b[1] - t["y"]) < 3 for t in waits)]
if early: print("LATER", "plain_blocks_near_the_shop", f"{len(early)}, of a thing that has no model yet")
tell([f"box at {b[0]}, {b[1]}" for b in bare if b not in early], "walls_are_drawn", f"{len(real) - len(left)} of {len(real)} boxes lie inside a detailed model (by {plan.SLACK * 100:.0f} cm), the other {len(left)} stand as plain blocks, none of them near the shop{' but those named above' if early else ''}; {len(blocks) - len(left)} more for houses behind the edge")
wrong, houses, outer = [], 0, {(b["x"], b["y"]) for b in d["buildings"] if b.get("outer")}  # nobody gets to those
for t in things:
    if not t["n"].startswith("SM_Bld") or (t["x"], t["y"]) in outer: continue
    houses += 1; W = {"Tenement": 13, "Hotel": 12, "VelvetHour": 14, "Cafe": 10, "Pawnshop": 9, "Garage": 14, "Hideout": 14}[t["n"][7:]]
    for u in (-.47, -.25, 0, .25, .47):  # a row of points 5 m behind the front, and the front's own line
        a = math.radians(t["yaw"]); x, y = t["x"] + u * W * math.cos(a) - 5 * math.sin(a), t["y"] + u * W * math.sin(a) + 5 * math.cos(a)
        if not any(in_box(b, x, y, .02) for b in real): wrong.append(f"{t['n']} at {t['x']}, {t['y']} is open at {u}")
tell(wrong, "houses_are_solid", f"{houses} houses")
SOLID = {"SM_StreetLamp", "SM_PhoneBooth", "SM_Mailbox", "SM_Hydrant", "SM_TrashCan", "SM_Newsstand", "SM_Bench", "SM_TrafficSignal", "SM_StreetClock", "SM_Dumpster_Period", "SM_CrateStack", "SM_TrunkStack", "SM_Crate", "SM_Barricade"}
tell([f"{t['n']} at {t['x']}, {t['y']}" for t in things if t["n"] in SOLID and x0 < t["x"] < x1 and y0 < t["y"] < y1 and not any(in_box(b, t["x"], t["y"], .15) for b in real)], "things_are_solid", f"{sum(t['n'] in SOLID for t in things)} lamps, posts, booths and boxes")
posts = [t for t in things if t["n"] == "SM_StreetLamp"]; lamps = [l for l in lights if l["kind"] == "lamp"]
tell([(l["x"], l["y"]) for l in lamps if min(math.hypot(l["x"] - p["x"], l["y"] - p["y"]) for p in posts) > .02], "lamps_have_posts", f"{len(lamps)} lamps, {len(posts)} posts")
most = max(sum(math.hypot(l["x"] - x, l["y"] - y) < 55 for l in lights) for x in range(-100, 116, 6) for y in range(-85, 66, 6))
say(len(lights) < 160 and sum(l["shadow"] for l in lights) <= 6 and most < 110, "lights", f"{len(lights)} in all, {sum(l['shadow'] for l in lights)} with shadows, at most {most} within 55 m of any place")
sx, sy, _ = plan.START; gap = min((math.hypot(sx - c[0], sy - c[1]) for b in real for c in corners(b)), default=9)
near_car = min(math.hypot(sx - c["x"], sy - c["y"]) for c in d["cars"])
say(not any(in_box(b, sx, sy, .3) for b in real) and x0 < sx < x1 and near_car > 1.4, "start_is_free", f"at {sx}, {sy}: no box within 30 cm, nearest car's middle {near_car:.1f} m away")
on = lambda t, x, y: (lambda m, q: m["lo"][0] - .02 <= q[0] <= m["hi"][0] + .02 and m["lo"][1] - .02 <= q[1] <= m["hi"][1] + .02)(meshes[t["n"]], plan.local(t, x, y))
tiles = [t for t in things if t["n"].startswith(("SM_Street_", "SM_Junction", "SM_Inter"))]
tell([(x, y) for r in d["roads"] for x in range(math.ceil(r["x0"]), int(r["x1"]), 4) for y in range(math.ceil(r["y0"]), int(r["y1"]), 4) if x0 < x < x1 and y0 < y < y1 and not any(on(t, x, y) for t in tiles)], "roads_are_paved", f"{len(tiles)} tiles under every road of the rules")

# ---------------------------------------------------------------- scripts
wrong = []
for f in sorted(os.listdir(os.path.join(ROOT, "Content", "Python"))):
    if f.endswith(".py"):
        try: compile(open(os.path.join(ROOT, "Content", "Python", f), encoding="utf-8").read(), f, "exec")
        except SyntaxError as e: wrong.append(f"{f}: {e}")
tell(wrong, "python_compiles", "Content/Python")


HOLD = []


def project():
    HOLD.append(tempfile.TemporaryDirectory(prefix="nr street ")); p = HOLD[-1].name  # with a space, as many Windows folders have
    for n in ("Art", "AudioSource"): os.symlink(os.path.join(ROOT, n), os.path.join(p, n))
    return p


def picture(e):
    out = []
    for a in e.levels[e.path]:
        v, c = a._v, a._v.get("static_mesh_component"); at, r, s = v["_at"]._v, v["_turn"]._v, v["_scale"]._v
        out.append(dict(kind=type(a).__name__, label=v.get("_label", ""), tags=v.get("tags", []), at=[at.get(k, 0) for k in "xyz"], yaw=r.get("yaw", 0), pitch=r.get("pitch", 0), scale=[s.get(k, 1) for k in "xyz"], mesh=c._v["_mesh"]._v["_path"] if c else "",
                        light=(lambda l: dict(cd=l._v.get("intensity"), color=[l._v["_color"]._v[k] for k in "rgb"], shadow=l._v.get("cast_shadows")) if l and "_color" in l._v else None)(v.get("light_component"))))
    return out


class Engine(stand_in.Engine):
    """nr_street.py calls nr_game.py at its end. The whole game has its own check, Tools/check_game.py; here it only answers that it is through, or breaks off."""
    ends = True

    def module(self):
        def run():
            if not self.ends: raise RuntimeError("made to fail by check_street.py")
            f = os.path.join(self.project, "Saved", "street.json"); r = json.load(open(f)); r["checks"]["whole_game"] = {"ok": True, "detail": "not looked at here"}; json.dump(r, open(f, "w"))
        sys.modules["nr_game"] = types.SimpleNamespace(run=run)
        return super().module()


api = json.load(open(sys.argv[sys.argv.index("--api") + 1])) if "--api" in sys.argv else None
P = project(); E = Engine(P, api); script = os.path.join(ROOT, "Content", "Python", "nr_street.py")
E.run(os.path.join(ROOT, "Content", "Python", "nr_setup.py")); r = json.load(open(os.path.join(P, "Saved", "pipeline_proof.json")))["checks"]
say(r["script_finished"]["ok"] and r["gray_room_saved"]["ok"], "nr_setup_runs_through", f"{sum(c['ok'] for c in r.values())} of {len(r)} checks" + ("" if r["script_finished"]["ok"] else "\n" + r["script_finished"]["detail"]))
PC = {"none": (100, 200), "all": (1, 2), "cm": (1, 200)}  # scale of the root and height. The first two were measured in Unreal 5.8.2, the third is what is hoped for
rigs = {v: stand_in.rig(os.path.join(ROOT, "Art", "proof", f"SK_Proof_{v}.fbx")) for v in PC}
tell([f"{v}: scale {x['scale']}, height {x['height']:.1f}" for v, x in rigs.items() if abs(x["scale"][0] - PC[v][0]) > .001 or abs(x["height"] - PC[v][1]) > .1], "test_rigs", "the files of the two old test rigs explain what Unreal measured (scale 100 and height 200; scale 1 and height 2); the third has scale 1 and height 200")
x = rigs["cm"]; b = x["bones"]
say(x["unit"] == 1 and all(abs(s - 1) < 1e-6 for m in b.values() for s in m["scale"]) and list(b) == ["root", "lower", "upper"] and abs(b["lower"]["at"][1] - 20) < .01 and abs(b["upper"]["at"][1] - 80) < .01 and abs(x["seconds"] - 1) < .01, "rig_in_centimetres", f"unit {x['unit']:g}, nothing scaled, bones 20 and 80 long, {x['seconds']:.2f} s of animation")
say(r["rig_for_people"]["ok"] and [k for k in r if k.endswith("_root_scale_1")] == ["rig_cm_root_scale_1"] and all(c["ok"] for k, c in r.items() if k.startswith("rig_")), "rig_is_chosen", r["rig_for_people"]["detail"])
true_rig = stand_in.rig
for scale, height, hope in ((100, 200, None), (1, 2, None)):  # no file with both: setup.ps1 must hear it and must not be given a favourite
    stand_in.rig = lambda path: {**true_rig(path), **({"scale": [scale] * 3, "height": height} if path.endswith("_cm.fbx") else {})}
    Q = project(); Engine(Q, api).run(os.path.join(ROOT, "Content", "Python", "nr_setup.py")); q = json.load(open(os.path.join(Q, "Saved", "pipeline_proof.json")))["checks"]
    say(not q["rig_for_people"]["ok"] and not any(k.endswith("_root_scale_1") for k in q) and q["script_finished"]["ok"], f"no_rig_fits_{scale}_{height}", "told, none recommended")
stand_in.rig = true_rig
E.run(script); r = json.load(open(os.path.join(P, "Saved", "street.json")))["checks"]
for k, c in r.items(): print("    ", "ok " if c["ok"] else "NOT", k, c["detail"])
say(all(c["ok"] for c in r.values()) and len(r) > 12, "nr_street_runs_through", f"{len(r)} of its own checks pass with the stand-in, {E.wires} material wires")
first = picture(E)
want = {(t["n"], round(t["x"] * 100, 2), round(-t["y"] * 100, 2), round(-t["yaw"], 2)) for t in things}
got = {(a["mesh"].rsplit("/", 1)[1], round(a["at"][0], 2), round(a["at"][1], 2), round(a["yaw"], 2)) for a in first if a["label"] not in ("Rain", "Sky") and a["mesh"].startswith("/Game")}
say(want == got, "placed_as_planned", f"{len(got)} places in centimetres, y and turns mirrored")
tags = [t for a in first for t in a["tags"]]
say(all("NRStreet" in a["tags"] for a in first) and tags.count("NRStart") == 1 and tags.count("NRRain") == 1 and tags.count("NRSignal") == sum("j" in t for t in things), "tags", f"NRStreet on all {len(first)}, one NRStart, one NRRain, {tags.count('NRSignal')} NRSignal")
code = open(os.path.join(ROOT, "Source", "NickelRain", "Trial", "NRTrialStreet.cpp"), encoding="utf-8").read()
tell([t for t in ("NRSky", "NRMist", "NREye") if tags.count(t) != 1 or f'TEXT("{t}")' not in code], "light_tags", "sky, mist and exposure stand once in the map, under the tags the code looks for")
A = {a._v["_label"]: a._v for a in E.levels[E.path] if a._v.get("_label") in ("Sky_Light", "Mist", "Exposure")}
lit = (A["Exposure"]["settings"]._v["auto_exposure_bias"], A["Sky_Light"]["light_component"]._v["intensity"], tuple(A["Mist"]["component"]._v["fog_inscattering_luminance"]._v[k] for k in "rgb"))
say(lit == (1.45, 3.4, (.026, .032, .053)), "light_as_planned", f"exposure, sky and mist are those planned for the night the owner asked for, {lit}. Change this line together with nr_street.py")
say("AndroidFileServer" not in open(os.path.join(ROOT, "Config", "DefaultEngine.ini"), encoding="utf-8", errors="replace").read(), "no_token", "Unreal's own section with a security token is not in Config/DefaultEngine.ini")
E.run(script); second = picture(E)
say(first == second and len(E.assets) == len(set(E.assets)), "second_run_changes_nothing", f"{len(second)} actors again")
E.missing_classes.add("/Script/NickelRain.NRTrialGameMode"); E.run(script); r = json.load(open(os.path.join(P, "Saved", "street.json")))["checks"]
say(not r["street_game"]["ok"], "missing_code_is_told", r["street_game"]["detail"])
E.missing_classes.clear()

# what goes wrong has to reach Tools/setup.ps1 under a name it knows, or it opens a street with half its houses as if nothing were wrong
setup = open(os.path.join(ROOT, "Tools", "setup.ps1"), encoding="utf-8").read()
known = set(re.findall(r"(\w+) = \"", re.search(r"\$words = @\{(.*?)\n\}", setup, re.S)[1])); stop = set(re.findall(r"'(\w+)'", re.search(r"\$stop = (.*)", setup)[1]))
OWN = {"street_signals", "whole_game"}  # setup.ps1 shows this one under its own name and goes on


def again():
    E.run(script)
    return json.load(open(os.path.join(P, "Saved", "street.json")))["checks"]


good = again()
tell(sorted(stop - set(good)) + sorted(set(good) - known - OWN), "setup_knows_the_checks", f"{len(good)} checks, all {len(stop)} that stop setup.ps1 are among them")
tell([k for k, c in good.items() if not c["ok"]], "whole_again", "after the missing code came back")
E.ends = False; broken = again(); E.ends = True
say([k for k, c in broken.items() if not c["ok"]] == ["whole_game"], "broken_game_is_told", broken["whole_game"]["detail"])
PARTS = {"street_models": "StreetLamp_", "street_blocks": "Block_", "street_lights": "Lamp_", "street_air": "Sky", "street_rain": "Rain", "street_game": "Start"}  # each part, and something it places
for names in [[n] for n in PARTS] + [list(PARTS)]:
    def stumble(me, new_actor_label, mark_dirty=True, _heads=tuple(PARTS[n] for n in names)):
        if new_actor_label.startswith(_heads): raise stand_in.Refused("made to fail by check_street.py")
        me._v["_label"] = new_actor_label
    E.do_Actor_set_actor_label = stumble
    r = again(); del E.do_Actor_set_actor_label
    failed = {k for k, c in r.items() if not c["ok"]}
    tell(sorted(failed ^ set(names)) + sorted(set(r) - known - OWN), "broken_" + (names[0] if len(names) == 1 else "everywhere"), "told under the name setup.ps1 knows: " + (", it stops" if failed & stop else "it notes it and goes on").strip(", "))
lens = E.assets["/Game/NickelRain/Models/SM_TrafficSignal"]._v["static_materials"]; one = next(s for s in lens if s._v["imported_material_slot_name"] == "M_PR_NSRed")
one._v["imported_material_slot_name"] = "M_PR_NSRed_1"; r = again(); one._v["imported_material_slot_name"] = "M_PR_NSRed"
say({k for k, c in r.items() if not c["ok"]} == {"street_signals", "model_materials"} and [(a["label"], a["at"], a["yaw"]) for a in picture(E)] == [(a["label"], a["at"], a["yaw"]) for a in first], "lost_lens_costs_only_the_lens", r["street_signals"]["detail"])
say(all(c["ok"] for c in again().values()) and picture(E) == first, "and_whole_again", "the street is as it was at first")
if "--save" in sys.argv: json.dump(first, open(sys.argv[sys.argv.index("--save") + 1], "w"))
if "--touched" in sys.argv: json.dump(sorted(E.touched), open(sys.argv[sys.argv.index("--touched") + 1], "w"))
print("STREET CHECK", "FAILED" if bad else "OK", bad or "")
sys.exit(bad > 0)
