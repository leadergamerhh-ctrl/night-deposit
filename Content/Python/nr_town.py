"""The whole town in Unreal: imports what stands in it and lays out two maps, L_PortSorrow (city, pawnshop, hideout) and L_TestRoom. Called by nr_game.py.
Everything comes from Art/kit_data and Art/unreal, nothing is placed by hand. What repeats stands in groups (ANRTownGroup), so that a thousand things cost some hundred draws.
What moves or breaks is only marked here with tags; Source/NickelRain/Game/NRTown.cpp moves it. The tags stand in Docs/UNREAL_GAME.md and at tag() below."""
import ast
import os
import unreal
import nr_assets as art
import nr_plan as plan
import nr_town_looks as looks
from nr_assets import GAME, ROOT, check, put, step, tally

HOME = f"{GAME}/Town"
GROUP, FACTS = "/Script/NickelRain.NRTownGroup", "/Script/NickelRain.NRTownFacts"
PLAIN = {"M_TwnRain", "M_TwnSplash", "M_TwnPuff", "M_TwnBeam", "M_TwnDust", "M_TwnWayChalk", "M_TwnCellPane"}  # Nanite cannot draw these
LIT = {"cage_lamp": 0, "desk_lamp": 1}  # which circuit a lamp on a table hangs on; the pendants say it themselves
FAR_IN_SHOP = 60.0  # metres; nobody sees the goods from farther away


def street(*names):
    """Numbers of nr_street.py that hold for the game too. That file runs at once when imported, so it is only read: one place for the owner's light."""
    with open(os.path.join(ROOT, "Content", "Python", "nr_street.py"), encoding="utf-8") as f:
        tree = ast.parse(f.read())
    have = {}
    for n in tree.body:
        if isinstance(n, ast.Assign):
            for t in n.targets:
                pairs = zip(t.elts, n.value.elts) if isinstance(t, ast.Tuple) and isinstance(n.value, ast.Tuple) and len(t.elts) == len(n.value.elts) else [(t, n.value)]
                for a, v in pairs:
                    try:
                        have[getattr(a, "id", "")] = ast.literal_eval(v)
                    except ValueError:
                        pass
    return [have[n] for n in names]


def mine(work, *args):
    """The helpers of nr_assets report under names of their own; here those names get the town in front."""
    before = art.report["checks"]
    now = art.report["checks"] = {}
    try:
        return work(*args)
    finally:
        art.report["checks"] = before
        before.update({k if k.startswith("town_") else "town_" + k: v for k, v in now.items()})


# ---------------------------------------------------------------- what is needed
def distances(mesh):
    """What Nanite cannot draw gets simpler versions for far away."""
    steps = [unreal.StaticMeshReductionSettings(percent_triangles=p, screen_size=s) for p, s in ((1.0, 1.0), (.4, .25), (.12, .08))]
    unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem).set_lods(mesh, unreal.StaticMeshReductionOptions(auto_compute_lod_screen_size=False, reduction_settings=steps))


FINE = {"SM_House_VelvetHour"}  # houses with print on them


def fine(mesh):
    """Nanite rounds the corners of a big model to a coarse grid, and thin layers of print sink into each other. These keep steps of a tenth of a millimetre."""
    if str(mesh.get_name()) in FINE:
        s = mesh.get_editor_property("nanite_settings")
        put(s, position_precision=7)
        mesh.set_editor_property("nanite_settings", s)


def pictures(man):
    names = sorted({m["texture"] for m in man["materials"].values() if m.get("texture")} | {"Asphalt", "Brick"})
    files = [os.path.join(ROOT, "Art", "textures", f"T_{t}_{k}.png") for t in names for k in "CNR"] + [os.path.join(ROOT, "Art", "unreal", f) for f in ("T_Flat_C.png", "T_Flat_N.png", "T_Flat_R.png", "T_Rain.png")]
    tex = art.textures(files)

    def exact(t):
        """One row of colours: neither squeezed nor blended."""
        name = str(t.get_name())
        if name.startswith("T_WayTone"):
            put(t, compression_settings=unreal.TextureCompressionSettings.TC_VECTOR_DISPLACEMENTMAP, filter=unreal.TextureFilter.TF_NEAREST, mip_gen_settings=unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS, srgb=name.endswith("_C"))
        elif name.endswith("_R"):
            put(t, srgb=False, compression_settings=unreal.TextureCompressionSettings.TC_MASKS)
    tex.update(art.family("town_pictures", [os.path.join(ROOT, "Art", "unreal", "town", n + ".png") for n in looks.NIGHT], f"{HOME}/Pictures", finish=exact, kind=unreal.Texture2D))
    return tex


def copies():
    """Whatever stands in groups needs shaders for groups. A game started from the editor's files does not make them by itself."""
    use, wrong, names = unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES, [], ("M_NR_Surface", "M_NR_Wet", "M_NR_Glass")
    for n in names:
        m = art.load(f"{GAME}/Materials/{n}")
        if not m:
            wrong.append(n)
        elif not art.EAL.get_metadata_tag(m, "NRCopies"):
            art.MEL.set_material_usage(m, use)
            art.MEL.recompile_material(m)
            art.EAL.set_metadata_tag(m, "NRCopies", "1")
            art.EAL.save_loaded_asset(m, False)
    tally("town_copies", len(names), wrong)


# The name boards in the garage hang right over or beside their lamps. With the shine of enamel some letters drown in the mirrored lamp.
MATT = {"M_BldVitro": ("M_HomeBoard", dict(texture=None, color=[.010, .011, .015], roughness=.85, metallic=0, glow=0)), "M_BldGold": ("M_HomeGold", dict(texture=None, color=[.50, .31, .09], roughness=.85, metallic=0, glow=0)),
        "M_PaintMaroon": ("M_HomeMat", dict(texture=None, color=[.085, .008, .010], roughness=.9, metallic=0, glow=0))}  # the mats of the crew are cloth, not lacquer


def bring_in(man):
    """Pictures, materials, models. Returns model by name, and the materials of this town: swap goes over a slot of a model that the street of the test shares."""
    tex = mine(pictures, man)
    stock = mine(lambda: art.materials({**{k: v for k, v in man["materials"].items() if not v.get("own")}, **dict(MATT.values())}, tex, twins=True, ground=("M_Gnd",)))
    for i, (slot, colour, glow) in enumerate(street("LENSES")[0]):
        stock[slot] = art.parent(f"M_NR_Signal_{i}", art.signal(i, colour, glow), tex)
    stock["M_Rain"] = stock["rain"]
    copies()
    swap, own = mine(looks.make, man, tex, stock)
    out = {}
    for folder, shelf in ((os.path.join("Art", "unreal"), "Models"), (os.path.join("Art", "unreal", "town"), "Town")):
        here = {n: m for n, m in man["meshes"].items() if m["folder"] == folder}
        clear = {n for n, m in here.items() if any("alpha" in man["materials"].get(s, {}) or s in PLAIN or s == "M_Rain" for s in m["materials"])}
        file = lambda names: [os.path.join(ROOT, folder, n + ".fbx") for n in sorted(names)]
        kind = dict(folder=f"{GAME}/{shelf}", kind=unreal.StaticMesh)
        got = mine(lambda: art.family("models_" + shelf.lower(), file(set(here) - clear), options=art.fbx(False, collision=False, nanite=True), finish=fine, **kind))
        got.update(mine(lambda: art.family("clear_" + shelf.lower(), file(clear), options=art.fbx(False, collision=False), finish=lambda m: distances(m) if here[str(m.get_name())]["tris"] > 1500 else None, **kind)))
        if shelf == "Models":
            mats = stock  # as nr_street.py dresses them: both maps share these models
        else:
            mats = {**stock, **own, **swap}
            mats.update({s: stock[s] for s in looks.CAR if s in stock})
        mine(art.fitted, {n: a for n, a in got.items() if here[n]["set"] != "shop"} if shelf == "Town" else got, here, mats)
        if shelf == "Town":  # lamps in the shop go out with their circuit
            mine(lambda: (art.fitted({n: a for n, a in got.items() if here[n]["set"] == "shop"}, here, {**mats, **{s: stock[s + "_Lamp"] for s in list(stock) if s + "_Lamp" in stock}}), [art.report["checks"].update({"shop_" + k: art.report["checks"].pop(k)}) for k in ("model_materials", "model_bounds")]))
        out.update(got)
    return out, swap, own, stock


# ---------------------------------------------------------------- the city
class Town:
    """tags. NRMover + name, A:<axis>, O:<open>, K:<hinge|slide|turn>, On:<name>: a piece that moves. NRPane + P<n>, On:<name>. NRLamp + L<n>: model, light and cone of one pendant. NRPower + C<0|1>: hangs on a circuit.
    NRCityLight + <kind>. NRNeon: may flicker, custom number 0. NRNight: the dome of the sky. NRMoon. NRSign + Bell|Wheel|Hour|Minute. NRDust. NRHome + place."""

    def __init__(self, lv, man, models, swap, own, stock):
        self.lv, self.man, self.models, self.swap, self.own, self.stock = lv, man, models, swap, own, stock
        self.d = plan.load()
        self.lost = {}

    def slots(self, name):
        return [str(s.get_editor_property("imported_material_slot_name")) for s in self.models[name].get_editor_property("static_materials")]

    def over(self, c, name):
        """Town materials over the ones the model shares with the small test. Tells whether neon is on it."""
        slots = self.slots(name)
        for i, s in enumerate(slots):
            if s in self.swap and s not in looks.CAR and self.man["meshes"][name]["folder"].endswith("unreal"):
                c.set_material(i, self.swap[s])
            if s in MATT and name == "SM_Hideout_Room":
                c.set_material(i, self.stock[MATT[s][0]])
        return any(s in looks.NEON or s == "M_TwnWayNeon" for s in slots)

    def groups(self):
        """Every model once, with all its places."""
        kind = unreal.load_class(None, GROUP)
        everything = [t for t in plan.town(self.d, self.man["meshes"]) if "tags" not in t]
        rows, copies, wrong = plan.together(everything), 0, []
        for name, all_ in sorted(rows.items()):
            if name not in self.models:
                self.lost[name] = len(all_)
                continue
            where = "Town/" + ("Ground" if name.startswith(plan.GROUND) else "Houses" if name.startswith(("SM_House", "SM_Bld", "SM_Name", "SM_Hideout")) else "Things")
            if not kind:  # without the compiled code everything still stands, one by one
                for i, t in enumerate(all_):
                    a = self.lv.model(self.models[name], t["x"], t["y"], t["z"], t["yaw"], (t["sx"], t["sy"], 1), f"{name[3:]}_{i}", where)
                    self.over(a.static_mesh_component, name)
                    copies += 1
                continue
            a = self.lv.spawn(kind, 0, 0, 0, 0, name[3:], where)
            c = a.get_component_by_class(unreal.HierarchicalInstancedStaticMeshComponent)
            c.set_static_mesh(self.models[name])
            c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
            if self.over(c, name):
                a.tags = [*[str(t) for t in a.tags], "NRNeon"]
            put(c, num_custom_data_floats=1)
            c.add_instances([unreal.Transform(location=unreal.Vector(*plan.unreal_place(t["x"], t["y"], t["z"])), rotation=unreal.Rotator(roll=0, pitch=0, yaw=-t["yaw"]), scale=unreal.Vector(t["sx"], t["sy"], 1)) for t in all_], False, True)
            for i, t in enumerate(all_):
                c.set_custom_data_value(i, 0, t.get("seed", round((t["x"] * .137 + t["y"] * .311) % 1, 4)), False)
            if name in plan.FAR:
                c.set_cull_distances(int(plan.FAR[name] * 80), int(plan.FAR[name] * 100))
            if name == "SM_StreetLamp" or name in plan.ALIVE:  # the globe would shut in the light that burns inside it
                c.set_cast_shadow(False)
            if c.get_instance_count() != len(all_):
                wrong.append(f"{name} has {c.get_instance_count()} of {len(all_)}")
            copies += len(all_)
        check("town_groups", copies and not self.lost and not wrong and kind, f"{copies} things in {len(rows)} groups" + (", no model: " + ", ".join(sorted(self.lost)) if self.lost else "") + ("; " + "; ".join(wrong) if wrong else "") + ("" if kind else f"; {GROUP} is not in the compiled code, so they stand one by one"))
        self.signals([t for t in everything if "j" in t])

    def signals(self, rows):
        """Traffic lights as in nr_street.py: the numbers of the lenses count in directions of the town, so a turned post swaps them."""
        lenses, dark = [l[0] for l in street("LENSES")[0]], set()
        for i, t in enumerate(rows):
            a = self.lv.model(self.models[t["n"]], t["x"], t["y"], t["z"], t["yaw"], label=f"Signal_{i}", folder="Town/Signals", tags=("NRSignal", f"J{t['j']}"))
            c, slots = a.static_mesh_component, self.slots(t["n"])
            c.set_mobility(unreal.ComponentMobility.MOVABLE)
            for k, slot in enumerate(lenses):
                place = lenses[(k + 2) % 4] if round(t["yaw"]) % 180 == 90 else slot
                if place in slots:
                    c.set_material(slots.index(place), self.stock[slot])
                else:
                    dark.add(place)
                c.set_default_custom_primitive_data_float(k, 1.0 if k in (1, 2) else 0.0)
        check("town_signals", rows and not dark, f"{len(rows)} traffic lights" + (", lenses not found: " + ", ".join(sorted(dark)) if dark else ""))

    def beyond(self):
        rows = plan.beyond(self.d, self.man["meshes"])
        cube = art.load("/Engine/BasicShapes/Cube")
        for i, (x, y, yaw, hx, hy, z0, z1) in enumerate(rows):
            self.lv.model(cube, x, y, (z0 + z1) / 2, yaw, (2 * hx, 2 * hy, z1 - z0), f"Block_{i}", "Town/Blocks").static_mesh_component.set_material(0, self.own["M_TwnEarth"])
        check("town_solid", True, f"{len(rows)} things that stop somebody have no model and stand as plain blocks" if rows else "everything that stops somebody has its model")

    def lamp(self, l, label, tags=(), far=None):
        shade = "down" in l  # a lamp under a shade: which way it leans, in degrees to the left
        a = self.lv.spawn(unreal.SpotLight if shade else unreal.PointLight, l["x"], l["y"], l["z"], label=label, folder="Town/Light", tags=tags)
        c = a.light_component
        c.set_mobility(unreal.ComponentMobility.MOVABLE)
        if shade:
            a.set_actor_rotation(unreal.Rotator(roll=0, pitch=l.get("pitch", -64), yaw=-l["down"]), False)
            put(c, inner_cone_angle=l.get("cone", (18, 58))[0], outer_cone_angle=l.get("cone", (18, 58))[1])
        far = far or l["far"]
        put(c, intensity_units=unreal.LightUnits.CANDELAS, intensity=l["cd"], attenuation_radius=l["radius"] * 100, source_radius=2.0 if l.get("shadow") else 12.0, cast_shadows=bool(l.get("shadow")), max_draw_distance=far * 100.0, max_distance_fade_range=far * 25.0,
            volumetric_scattering_intensity=1.0 if l.get("kind") == "lamp" else 0.0)
        if l.get("shadow"):  # thin bars, seen from far: a fine shadow close behind them
            put(c, shadow_resolution_scale=4.0, shadow_bias=.12, shadow_slope_bias=.2)
        c.set_light_color(unreal.LinearColor(*l["color"], 1), True)

    def lights(self):
        """None throws a shadow here: the code gives shadows to the nearest ones."""
        rows = plan.town_lights(self.d)
        for i, l in enumerate(rows):
            self.lamp(l, f"{l['kind'].title()}_{i}", ("NRCityLight", l["kind"]) + (("NRNeon",) if l["kind"] == "neon" else ()) + (("NRStore", f"S{l['store']}", l.get("when", "Open")) if "store" in l else ("NRGrows", l["step"]) if "step" in l else ("NRSafeLamp",) if "safe" in l else ()))
        check("town_lights", rows, f"{len(rows)} lamps")

    def signs(self):
        """Landmarks and signs that lead the way."""
        rows, lost = plan.signs(self.d, self.man), []
        for t in rows:
            if t["n"] not in self.models:
                lost.append(t["n"])
                continue
            move = t["move"]
            a = self.lv.model(self.models[t["n"]], t["x"], t["y"], t["z"], t["yaw"], label=t["n"][3:], folder="Town/Signs", tags=("NRSign", move) if move else ("NRSign",))
            if move:
                a.static_mesh_component.set_mobility(unreal.ComponentMobility.MOVABLE)
            if "M_TwnWayNeon" in self.slots(t["n"]):
                a.tags = [*[str(x) for x in a.tags], "NRNeon"]
        for t in plan.stores(self.man) if rows else []:  # the three shops: open or shut, the game shows one of both
            self.lv.model(self.models[t["n"]], t["x"], t["y"], t["z"], t["yaw"], label=t["n"][3:], folder="Town/Stores", tags=("NRStore", f"S{t['store']}", t["when"]))
        for t in plan.home_things(self.man) + plan.dog_things() if rows else []:
            a = self.lv.model(self.models[t["n"]], t["x"], t["y"], t["z"], t["yaw"], label=t["n"][3:], folder="Town/Hideout", tags=t["tags"])
            if {"NRSafeDoor", "NRPlate", "NRDog"} & set(t["tags"]):
                a.static_mesh_component.set_mobility(unreal.ComponentMobility.MOVABLE)
        fits = not rows or self.man.get("ways", {}).get("landmarks") == self.d.get("landmarks")
        check("town_signs", not lost and fits, (f"{len(rows)} landmarks and signs" if rows else "this town has none yet") + ("" if fits else ", painted for other places: run Art/unreal/dump_ways.mjs and make_town.py ways again") + (", missing: " + ", ".join(lost) if lost else ""))
        homes = [p for p in self.d["places"] if str(p[0]).startswith("home_")]
        for p in homes:
            self.lv.spawn(unreal.TargetPoint, p[2], p[3], 0, 0, p[1], "Town/Hideout", ("NRHome", p[0]))
        check("town_hideout", True, f"{len(homes)} places in the hideout" if homes else "the hideout has no places yet, they come with phase 3")

    # ---------------------------------------------------------------- the pawnshop
    def shop(self):
        rows, lost, moving = plan.shop(), [], 0
        for e in rows:
            if e["n"] not in self.models:
                lost.append(e["n"])
                continue
            tags, m = [], e["move"]
            if m:
                tags += ["NRMover", e["id"], f"A:{m['axis']}", f"O:{m['open']}", f"K:{m['type']}"] + ([f"On:{e['on']}"] if e["on"] else [])
            elif e["loot"]:
                tags += ["NRMover", e["id"], "K:loot"]
            pendant = int(e["id"][5:]) if e["light"] else None
            circuit = LIT.get(e["id"], (0 if e["light"]["circuit"] == "shop" else 1) if e["light"] else 0 if e["y"] < 6.8 else 1)
            if pendant is not None:
                tags += ["NRLamp", f"L{pendant}"]
            if any(self.man["materials"].get(s, {}).get("glow") for s in self.slots(e["n"])):
                tags += ["NRPower", f"C{circuit}"]
            a = self.lv.model(self.models[e["n"]], e["x"], e["y"], e["z"], e["yaw"], label=e["id"], folder="Shop/" + ("Moves" if m or e["loot"] else "Stands"), tags=tags)
            c = a.static_mesh_component
            if not e["id"].startswith(("wall", "floor", "ceiling", "street_door", "skylight")):
                c.set_cull_distance(FAR_IN_SHOP * 100)
            if m or e["loot"] or "NRPower" in tags:
                c.set_mobility(unreal.ComponentMobility.MOVABLE)
                moving += bool(m or e["loot"])
            if pendant is not None:
                c.set_cast_shadow(False)
                self.pendant(e, pendant, circuit)
        glass = plan.panes(self.man)
        for i, p in enumerate(glass):
            e = p["piece"]
            c = self.lv.model(self.models[p["n"]], e["x"], e["y"], e["z"], e["yaw"], label=f"Pane_{i}", folder="Shop/Glass", tags=["NRPane", f"P{i}"] + ([f"On:{e['id']}"] if e["move"] else [f"In:{e['id']}"]), shadow=False).static_mesh_component
            c.set_mobility(unreal.ComponentMobility.MOVABLE)
        check("town_shop", rows and glass and not lost, f"{len(rows)} pieces, {moving} of them move or can be taken, {len(glass)} panes" + (", missing: " + ", ".join(lost) if lost else ""))

    def pendant(self, e, n, circuit):
        power, radius, colour = plan.SHOP_LIGHT
        z, tags = e["z"] + e["light"]["offset"][2], ("NRLamp", f"L{n}", "NRPower", f"C{circuit}")
        self.lamp(dict(x=e["x"], y=e["y"], z=z - .05, cd=power, radius=radius, color=colour, kind="shop"), f"Pendant_{n}", tags, far=36)
        for name, more in (("SM_LightCone", ()), ("SM_Dust", ("NRDust",))):
            if name in self.models:
                c = self.lv.model(self.models[name], e["x"], e["y"], z, 0, label=f"{name[3:]}_{n}", folder="Shop/Air", tags=tags + more, shadow=False).static_mesh_component
                c.set_mobility(unreal.ComponentMobility.MOVABLE)
                c.set_cull_distance(2500)
                c.set_default_custom_primitive_data_float(0, 1.0)

    # ---------------------------------------------------------------- what the code asks for
    def facts(self):
        """Numbers of the town that the code needs and that no thing in the map shows."""
        kind = unreal.load_class(None, FACTS)
        if kind:
            a, r = self.lv.spawn(kind, 0, 0, 0, 0, "Facts", "Game"), self.d["rail"]
            put(a, dry=[unreal.Vector4(*b) for b in plan.dry(self.d)], rail=unreal.Vector4(r["x"], r["y0"], r["y1"], r["z"]), rail_gap=r["gap"], steam=[unreal.Vector(p["x"], p["y"], p["z"]) for p in self.d["props"] if p["n"] == "SM_SteamVent"])
        check("town_facts", kind, "roofs, rails and steam" if kind else f"{FACTS} is not in the compiled code: rain falls everywhere, no train, no steam")


def air(lv, night, earth, x, y, folder="Town/Air"):
    """Night sky, a trace of moon, mist and the camera's exposure, with the light the owner approved for the street."""
    exposure, sky, mist = street("EXPOSURE", "SKY", "MIST")
    dome = lv.model(art.load("/Engine/BasicShapes/Sphere"), x, y, 0, 0, (4000, 4000, 4000), "Sky", folder, tags=("NRNight",), shadow=False).static_mesh_component
    dome.set_material(0, night)
    dome.set_mobility(unreal.ComponentMobility.MOVABLE)
    ground = lv.model(art.load("/Engine/BasicShapes/Plane"), x, y, -.42, 0, (900, 900, 1), "Earth", folder, shadow=False).static_mesh_component
    ground.set_material(0, earth)
    c = lv.spawn(unreal.SkyLight, x, y, 30, label="Sky_Light", folder=folder, tags=("NRSky",)).light_component
    c.set_mobility(unreal.ComponentMobility.MOVABLE)
    put(c, real_time_capture=True, intensity=sky)
    moon = lv.actors.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 5000), unreal.Rotator(roll=0, pitch=-52, yaw=35))
    moon.tags = ["NRGame", "NRMoon"]
    moon.set_actor_label("Moon")
    moon.set_folder_path(folder)
    moon.light_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    put(moon.light_component, intensity=.12, cast_shadows=False, atmosphere_sun_light=False)
    moon.light_component.set_light_color(unreal.LinearColor(.42, .6, 1, 1), True)
    fog = lv.spawn(unreal.ExponentialHeightFog, x, y, 0, label="Mist", folder=folder, tags=("NRMist",)).get_editor_property("component")
    put(fog, fog_density=.035, fog_height_falloff=.12, fog_max_opacity=.94, fog_inscattering_luminance=unreal.LinearColor(*mist, 1), enable_volumetric_fog=True, volumetric_fog_distance=6000.0, volumetric_fog_extinction_scale=1.2, volumetric_fog_scattering_distribution=.45)
    eye = lv.spawn(unreal.PostProcessVolume, x, y, 0, label="Exposure", folder=folder, tags=("NREye",))
    look = eye.get_editor_property("settings")
    for k, v in dict(auto_exposure_method=unreal.AutoExposureMethod.AEM_MANUAL, auto_exposure_apply_physical_camera_exposure=False, auto_exposure_bias=exposure, motion_blur_amount=0.0).items():
        put(look, **{"override_" + k: True, k: v})
    put(eye, unbound=True, settings=look)
    return f"exposure {exposure} stops, sky {sky}, mist {mist}"


def build():
    import nr_game  # here, because nr_game.py is the one that calls
    man = plan.made()
    unreal.log(f"NR importing {len(man['meshes'])} models of the town. The first run takes a while.")
    models, swap, own, stock = bring_in(man)
    lv = nr_game.Level(nr_game.TOWN)
    t = Town(lv, man, models, swap, own, stock)
    for name, part in (("town_groups", t.groups), ("town_solid", t.beyond), ("town_lights", t.lights), ("town_signs", t.signs), ("town_shop", t.shop), ("town_facts", t.facts)):
        step(name, part)
    x, y, yaw = plan.START
    step("town_air", lambda: check("town_air", True, air(lv, own["M_TwnSky"], own["M_TwnEarth"], x, y)))
    lv.start(x, y, yaw, "town_game")
    lv.save("town_saved")
    # the plain test room: the code builds its walls from the boxes of the rules (graymap in Core/NRWorld.h), so only the air is here
    room = nr_game.Level(nr_game.ROOM)
    step("town_room_air", lambda: check("town_room_air", True, air(room, own["M_TwnSky"], own["M_TwnEarth"], 71, 41, "Air")))
    room.start(36, 28, 0, "town_room_game")
    room.save("town_room_saved")
