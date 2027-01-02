"""Runs nr_town.py to its end where there is no Unreal, twice, and compares the two maps with the data:  python3 Content/Python/nr_town_check.py [other checkout with another town]
Uses Tools/unreal_stand_in.py and, for what only the town needs, the names in nr_town_check.json. Proves names, places and numbers; nothing about looks or speed."""
import json
import math
import os
import re
import shutil
import sys
import tempfile
sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path[:0] = [ROOT + "/Tools", HERE]
import unreal_stand_in as st

bad = []


def say(name, ok, detail=""):
    print("PASS" if ok else "FAIL", name, detail)
    if not ok:
        bad.append(name)


def api():
    have = json.load(open(ROOT + "/Tools/unreal_api.json", encoding="utf-8")); more = json.load(open(HERE + "/nr_town_check.json", encoding="utf-8"))
    for n, c in more["classes"].items():
        have["classes"].setdefault(n, c)
    for n, c in more["more"].items():
        have["classes"][n]["consts"] += [k for k in c.pop("consts", []) if k not in have["classes"][n]["consts"]]
        for part, rows in c.items():
            for k, v in rows.items():
                have["classes"][n][part].setdefault(k, v)
    # our own classes, as Source/NickelRain/Game/NRTownGroup.h has them
    head = open(ROOT + "/Source/NickelRain/Game/NRTownGroup.h", encoding="utf-8").read()
    kinds = {"TArray<FVector4>": "Array[Vector4]", "TArray<FVector>": "Array[Vector]", "FVector4": "Vector4", "float": "float"}
    for n, body in re.findall(r"class NICKELRAIN_API A(\w+) : public AActor\n\{(.*?)\n\};", head, re.S):
        props = {re.sub(r"(?<!^)(?=[A-Z])", "_", v).lower(): [kinds[t], "Read-Write"] for t, v in re.findall(r"UPROPERTY\(EditAnywhere[^)]*\)\s+([\w<>]+) (\w+)[ ;=]", body)}
        have["classes"][n] = {"bases": ["Actor"], "props": props, "attrs": list(props), "consts": [], "methods": {}}
    return have


class Engine(st.Engine):
    """The stand-in with groups of copies and boxes of shader code."""
    imports = 0

    def do_AssetTools_import_asset_tasks(self, me, import_tasks): self.imports += len(import_tasks); return super().do_AssetTools_import_asset_tasks(me, import_tasks)
    def do_Actor_get_component_by_class(self, me, component_class=None): return me._v.setdefault("_part", component_class())
    def do_InstancedStaticMeshComponent_add_instances(self, me, instance_transforms, should_return_indices, world_space=False, update_navigation=True):
        me._v.setdefault("_all", []).extend(dict(t=t, data=[0.0] * me._v.get("num_custom_data_floats", 0)) for t in instance_transforms); return []
    def do_InstancedStaticMeshComponent_get_instance_count(self, me): return len(me._v.get("_all", []))
    def do_InstancedStaticMeshComponent_set_custom_data_value(self, me, instance_index, custom_data_index, custom_data_value, mark_render_state_dirty=False): me._v["_all"][instance_index]["data"][custom_data_index] = custom_data_value; return True
    def do_InstancedStaticMeshComponent_set_cull_distances(self, me, start_cull_distance, end_cull_distance): me._v["_far"] = end_cull_distance
    def do_PrimitiveComponent_set_cull_distance(self, me, new_cull_distance): me._v["_far"] = new_cull_distance
    def do_MaterialEditingLibrary_connect_material_expressions(self, _, from_expression, from_output_name, to_expression, to_input_name):
        if type(to_expression).__name__ != "MaterialExpressionCustom": return super().do_MaterialEditingLibrary_connect_material_expressions(_, from_expression, from_output_name, to_expression, to_input_name)
        ok = to_input_name in [i._v["input_name"] for i in to_expression._v["inputs"]]; to_expression._v.setdefault("_in", {})[to_input_name] = from_expression; self.wires += 1; return ok and type(from_expression).__name__ != "MaterialExpressionWorldPosition"  # shader code cannot read it bare, see place() in nr_town_looks.py
    def module(self):
        m = super().module(); plain = m.load_class
        m.load_class = lambda outer, name, type=None: None if name in self.missing_classes else self.cls(name.rsplit(".", 1)[1]) if name.rsplit(".", 1)[1] in self.api["classes"] else plain(outer, name, type)
        return m


st.INPUTS.update({"VertexInterpolator": ("",), "PerInstanceCustomData": (), "Time": (), "PixelDepth": (), "PixelNormalWS": (), "TransformPosition": ("",), "Add": ("A", "B"), "AppendVector": ("A", "B"), "TruncateLWC": ("",), "TextureSample": ("UVs", "Tex")})


def link(a, b):
    """A second way to a folder. Windows lets everybody make a junction, a symlink only some."""
    try: os.symlink(a, b)
    except OSError:
        import _winapi
        _winapi.CreateJunction(os.path.abspath(a), os.path.abspath(b))


def project(tree):
    """A folder that looks like the repository, with the town of `tree`."""
    p = tempfile.mkdtemp(prefix="nr town "); os.makedirs(p + "/Art"); shutil.copytree(HERE, p + "/Content/Python", ignore=shutil.ignore_patterns("__pycache__"))
    for n in ("textures", "unreal", "export"):
        if os.path.exists(f"{ROOT}/Art/{n}"): link(f"{ROOT}/Art/{n}", f"{p}/Art/{n}")
    link(tree + "/Art/kit_data", p + "/Art/kit_data"); link(f"{ROOT}/Source", p + "/Source"); return p


def tags(a): return [str(t) for t in a._v.get("tags", [])]


def look(tree, label):
    p = project(tree); E = Engine(p, api()); script = p + "/run.py"
    open(script, "w").write("import sys\nsys.path.insert(0, 'Content/Python')\nimport nr_game\nnr_game.run(('town',))\n".replace("'Content/Python'", repr(p + "/Content/Python")))
    E.run(script); first = json.load(open(p + "/Saved/game.json"))["checks"]; n = E.imports
    wrong = {k: c["detail"][:900] for k, c in first.items() if not c["ok"]}
    say(f"{label}_first_run", not wrong, f"{len(first)} checks {wrong or ''}")
    if not wrong:
        for k in ("town_groups", "town_lights", "town_signs", "town_shop", "town_hideout", "town_solid"): print("    ", k, first[k]["detail"])
    one = {k: len(v) for k, v in E.levels.items()}; E.run(script); again = json.load(open(p + "/Saved/game.json"))["checks"]
    say(f"{label}_second_run", all(c["ok"] for c in again.values()) and E.imports == n and {k: len(v) for k, v in E.levels.items()} == one, f"{n} imports at first, {E.imports - n} later; things in the maps {one}")
    level = E.levels["/Game/NickelRain/Maps/L_PortSorrow"]; d = json.load(open(tree + "/Art/kit_data/district.json")); spot = lambda a: (a._v["_at"].x / 100, -a._v["_at"].y / 100, a._v["_at"].z / 100)
    # every row of the data must be found again in the map, at its place
    copies = [(a._v["_label"], t["t"]._v["location"].x / 100, -t["t"]._v["location"].y / 100, -t["t"]._v["rotation"].yaw, t["data"]) for a in level if "_part" in a._v for t in a._v["_part"]._v["_all"]]
    near = {}
    for c in copies: near.setdefault((round(c[1], 1), round(c[2], 1)), []).append(c)
    lost = [q for k in ("buildings", "tiles", "props") for q in d[k] if "j" not in q and not any(abs((c[3] - q["yaw"] + 180) % 360 - 180) < .01 for c in near.get((round(q["x"], 1), round(q["y"], 1)), []))]
    say(f"{label}_every_row_stands", not lost, f"{len(copies)} copies for {sum(len(d[k]) for k in ('buildings', 'tiles', 'props'))} rows {lost[:3] or ''}")
    lamps = {tuple(round(c, 2) for c in spot(a)) for a in level if "NRCityLight" in tags(a)}; say(f"{label}_every_lamp_shines", all(tuple(round(c, 2) for c in l["at"]) in lamps for l in d["lights"]), len(lamps))
    J = sorted(t for a in level if "NRSignal" in tags(a) for t in tags(a) if t.startswith("J")); say(f"{label}_signals", len(J) == sum("j" in q for q in d["props"]), len(J))
    names = {t for a in level if "NRMover" in tags(a) for t in tags(a)}; want = "door_office door_stock door_connecting back_door street_door_l street_door_r fusebox_door safe_door skylight_sash grate_cover safe_bolts safe_handle safe_dial fusebox_lever safe_cash_0 safe_cash_1 safe_rings cage_cash".split()
    say(f"{label}_movers", all(w in names for w in want), [w for w in want if w not in names]); say(f"{label}_lamps_of_the_shop", all(sum(f"L{i}" in tags(a) and "NRLamp" in tags(a) for a in level) == 4 for i in range(7)), "model, light, cone and dust each")
    slots = {id(x) for x in E.assets.values()}; bare = [(k, s._v["imported_material_slot_name"]) for k, a in E.assets.items() if type(a).__name__ == "StaticMesh" and "/NickelRain/" in k for s in a._v["static_materials"] if id(s._v.get("material_interface")) not in slots]; say(f"{label}_every_slot_dressed", not bare, bare[:6])
    draws = sum(len(a._v["_part"]._v["_mesh"]._v["static_materials"]) for a in level if "_part" in a._v); say(f"{label}_draws", draws < 900, f"{draws} material slots in {sum('_part' in a._v for a in level)} groups")
    if "home" in d: say(f"{label}_home", sum("NRHome" in tags(a) for a in level) == 17 and any("Bell" in tags(a) for a in level), "17 places, the bell swings")
    # without the compiled code everything still stands, and the check says so
    E.missing_classes = {"/Script/NickelRain.NRTownGroup", "/Script/NickelRain.NRTownFacts"}; E.run(script); c = json.load(open(p + "/Saved/game.json"))["checks"]; say(f"{label}_without_code", not c["town_groups"]["ok"] and c["town_shop"]["ok"] and len(E.levels["/Game/NickelRain/Maps/L_PortSorrow"]) > len(d["props"]), c["town_groups"]["detail"][:120])
    shutil.rmtree(p)


if __name__ == "__main__":
    look(ROOT, "main")
    for t in sys.argv[1:]: look(os.path.abspath(t), "other")
    print("TOWN CHECK", "FAILED: " + ", ".join(bad) if bad else "OK"); sys.exit(bool(bad))
