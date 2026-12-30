"""Runs the making of the whole game to its end where there is no Unreal, twice:  python3 Tools/check_game.py [other checkout with another town]
First nr_setup.py and nr_street.py as Tools/setup.ps1 does, which end with nr_game.py, then everything again. Every name the compiled game loads has to be there afterwards.
Uses Tools/unreal_stand_in.py with the names in unreal_api.json (5.5.4) and Content/Python/nr_town_check.json (5.6). Proves names, places and numbers; nothing about looks or speed, and nothing about Unreal 5.8."""
import collections
import json
import os
import re
import shutil
import sys
import time
sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(HERE)
sys.path[:0] = [HERE, os.path.join(ROOT, "Content", "Python")]
import nr_town_check as town
import unreal_stand_in as st

st.INPUTS.update({"VertexInterpolator": ("",), "PerInstanceCustomData3Vector": (), "DepthFade": ("InOpacity", "FadeDistance"), "VertexColor": (), "SceneTexture": ("Coordinates",), "TextureObjectParameter": ()})
bad = []


def say(name, ok, detail=""):
    print("PASS" if ok else "FAIL", name, detail, flush=True)
    if not ok: bad.append(name)


def slots(path):
    return [n[1][1].split(b"\0")[0].decode() for n in next(n for n in st.fbx(path) if n[0] == "Objects")[2] if n[0] == "Material"]


class Engine(town.Engine):
    """The stand-in with everything people, hands, screen and sound need besides."""
    def __init__(self, project, api):
        super().__init__(project, api); self.boxes = {}
        for part in ("people", "hands"): self.boxes.update({n: m for n, m in json.load(open(f"{ROOT}/Art/unreal/{part}/manifest.json", encoding="utf-8"))["meshes"].items() if n.startswith("SK_")})

    def out_ok(self, x, out): return super().out_ok(x, out) or type(x).__name__ == "MaterialExpressionVectorParameter" and out in "RGBA"
    def do_AssetTools_import_asset_tasks(self, me, import_tasks):
        plain = []
        for t in import_tasks:
            file = t._v["filename"]
            if not file.endswith(".jpg"): plain.append(t); continue
            if os.path.isfile(file) and not open(file, "rb").read(20).startswith(b"version https"): t._v["_objects"] = [self.new_asset("Texture2D", f'{t._v["destination_path"]}/{t._v["destination_name"]}')]
        self.imports += len(import_tasks) - len(plain); super().do_AssetTools_import_asset_tasks(me, plain)
        for t in plain:
            name = os.path.basename(t._v["filename"])[:-4]
            if name not in self.boxes or not t._v.get("_objects"): continue
            a, o, row = t._v["_objects"][0], t._v["options"], []
            for n in slots(t._v["filename"]): q = self.cls("SkeletalMaterial")(); q._v["imported_material_slot_name"] = n; row.append(q)
            k = o._v.get("skeleton"); a._v.update(materials=row, _box=self.boxes[name], skeleton=k if k is not None else self.new_asset("Skeleton", f'{t._v["destination_path"]}/{t._v["destination_name"]}_Skeleton'))
    def do_StaticMeshEditorSubsystem_has_vertex_colors(self, me, static_mesh): return True
    def do_StaticMeshEditorSubsystem_get_num_uv_channels(self, me, static_mesh, lod_index): return 2
    def do_SkeletalMesh_get_imported_bounds(self, me):
        b, V, m = self.cls("BoxSphereBounds")(), self.cls("Vector"), me._v["_box"]; lo, hi = m["lo"], m["hi"]
        b._v["origin"], b._v["box_extent"] = V((lo[0] + hi[0]) * 50, -(lo[1] + hi[1]) * 50, (lo[2] + hi[2]) * 50), V(*((hi[k] - lo[k]) * 50 for k in range(3))); return b


def wanted(source):
    """Every asset the C++ names, without the engine's own: the lists of the parts, read from the files that hold them."""
    read = lambda n: open(os.path.join(ROOT, "Source", "NickelRain", "Game", n), encoding="utf-8").read(); out = set()
    look = read("NRPeopleLook.h"); figures = re.findall(r'"(SK_P_\w+)"', look.split("FigureNames[] =")[1].split("}")[0])
    out |= {f"People/{f}{x}" for f in figures for x in ("", "_L1", "_L2")} | {f"People/{n}" for n in re.findall(r'"(SM_P_\w+)"', look.split("PieceNames[] =")[1].split("}")[0])}
    for f in os.listdir(os.path.join(ROOT, "Source", "NickelRain", "Game")):
        if not f.endswith((".cpp", ".h", ".inl")): continue
        text = read(f); out |= {f"{a}/{b}" for a, b in re.findall(r'/Game/NickelRain/(\w+)/(\w+)', text) if not b.endswith("_")}
    return out


def look(tree, label):
    p = town.project(tree); os.symlink(f"{ROOT}/AudioSource", f"{p}/AudioSource"); os.symlink(f"{ROOT}/Art/proof", f"{p}/Art/proof"); os.symlink(f"{ROOT}/Source", f"{p}/Source"); shutil.copytree(f"{ROOT}/Content/Slate", f"{p}/Content/Slate")
    E = Engine(p, town.api()); py = p + "/Content/Python"; counts = []
    for turn in ("first", "second"):
        n, t, E.wires = E.imports, time.time(), 0; E.run(py + "/nr_setup.py"); a = E.imports; E.run(py + "/nr_street.py")
        game, street = (json.load(open(f"{p}/Saved/{f}.json"))["checks"] for f in ("game", "street")); wrong = {k: c["detail"][:700] for k, c in {**street, **game}.items() if not c["ok"]}
        say(f"{label}_{turn}_run", not wrong and "whole_game" in street, f"{len(street)} checks of the street, {len(game)} of the game, {time.time() - t:.0f} s {wrong or ''}"); counts.append((a - n, E.imports - a, len(E.assets), {k.rsplit('/', 1)[1]: len(v) for k, v in E.levels.items() if k}, E.wires))
    say(f"{label}_nothing_made_twice", counts[1][1] == counts[1][4] == 0 and counts[0][2:4] == counts[1][2:4], f"imports after the proof: {counts[0][1]}, then {counts[1][1]}; {counts[0][4]} wires in materials, then {counts[1][4]}; {counts[1][2]} assets; things in the maps {counts[1][3]}")
    have = {k[len("/Game/NickelRain/"):] for k in E.assets if k.startswith("/Game/NickelRain/")}; want = wanted(ROOT)
    say(f"{label}_names_of_the_code", not want - have, f"{len(want)} names read from the files {sorted(want - have)[:9] or ''}")
    bare = [(k, s._v["imported_material_slot_name"]) for k, a in E.assets.items() if type(a).__name__ == "StaticMesh" and "/NickelRain/" in k and "/Proof/" not in k for s in a._v["static_materials"] if not s._v.get("material_interface")]
    say(f"{label}_every_slot_dressed", not bare, bare[:9] or "")
    print("     ", dict(collections.Counter(k.split("/")[0] for k in have))); shutil.rmtree(p); return game


def doors():
    """Every file Unreal compiles meets the rules through Trial/NRTrialRules.h, which switches exact arithmetic on for them and brings <functional> first. Whoever takes a header of Core/ before that gets them without."""
    src = f"{ROOT}/Source/NickelRain"; wrong = {}
    def walk(f, seen, by):
        if f in seen: return
        seen.add(f); own = f[len(src) + 1:]
        if own.startswith("Core/") and not by.startswith("Core/") and by != "Trial/NRTrialRules.h" and own not in ALONE: wrong.setdefault(f"{by} takes {own}", []).append(top)
        for q in re.findall(r'^\s*#\s*include\s*"([^"]+)"', re.sub(r"(?ms)^#ifdef NR_\w+_CHECK.*?^#e(lse|ndif)", "", open(f, encoding="utf-8").read()), re.M):
            n = next((p for d in (os.path.dirname(f), src) if os.path.isfile(p := os.path.normpath(f"{d}/{q}"))), None)
            if n: walk(n, seen, own)
    files = [f"{d}/{n}" for d, _, L in os.walk(src) if "/unfinished" not in d and "/plain" not in d for n in L if n.endswith(".cpp")]
    for top in files: walk(top, set(), "")
    say("rules_by_one_door", not wrong, f"{len(files)} files " + "; ".join(f"{k} in {len(v)} files" for k, v in wrong.items()))


ALONE = ("Core/NRSave.h", "Core/NRSafe.h", "Core/NRSenses.h")  # texts, the dial and hearing: tested alone, no paths and no std::greater

if __name__ == "__main__":
    doors(); look(ROOT, "main")
    for t in sys.argv[1:]: look(os.path.abspath(t), "other")
    print("GAME CHECK", "FAILED: " + ", ".join(bad) if bad else "OK"); sys.exit(bool(bad))
