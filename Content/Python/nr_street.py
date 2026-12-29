"""Builds the street of the Unreal test, /Game/NickelRain/Maps/L_TrialStreet, from Art/unreal and Art/kit_data/district.json.
Safe to run again: only files that changed are imported again, and the street is laid out anew. Results: Saved/street.json
The names, tags and units shared with the code in Source/NickelRain/Trial stand in Docs/UNREAL_TEST.md."""
import json
import os
import traceback
import unreal
import nr_assets as art
import nr_plan as plan
from nr_assets import EAL, GAME, MEL, ROOT, check, put, step, tally

HOME = os.path.join(ROOT, "Art", "unreal")
MAP, MODE = f"{GAME}/Maps/L_TrialStreet", "/Script/NickelRain.NRTrialGameMode"
LENSES = (("M_PR_NSRed", (1, .022, .015), 3.6), ("M_PR_NSGreen", (.05, 1, .36), 2.2), ("M_PR_EWRed", (1, .022, .015), 3.6), ("M_PR_EWGreen", (.05, 1, .36), 2.2))
EXPOSURE = 1.45  # stops. The one number to change when the whole street is too dark or too bright
SKY, MIST = 3.4, (.026, .032, .053)  # what fills the shadows: sky light, and the glow of the mist, which also colours the sky. Between the two lights tried on the PC, because the owner wants night; see Docs/PC_RUN.md
# With simple lighting the game shows exactly this. With full lighting it takes back what was added here: FullLight in Source/NickelRain/Trial/NRTrialLight.h. Whoever changes the numbers here looks there too.


def distances(mesh):
    """Cars have glass, so Nanite cannot draw them: they get simpler versions for far away."""
    steps = [unreal.StaticMeshReductionSettings(percent_triangles=p, screen_size=s) for p, s in ((1.0, 1.0), (.4, .25), (.12, .08))]
    unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem).set_lods(mesh, unreal.StaticMeshReductionOptions(auto_compute_lod_screen_size=False, reduction_settings=steps))


def bring_in(man):
    """Textures, materials and models. Returns name -> model and slot -> material."""
    pictures = [os.path.join(ROOT, "Art", "textures", f"T_{t}_{k}.png") for t in sorted({m["texture"] for m in man["materials"].values() if m["texture"]} | {"Asphalt"}) for k in "CNR"]
    pictures += [os.path.join(HOME, f) for f in ("T_Flat_C.png", "T_Flat_N.png", "T_Flat_R.png", "T_Rain.png")]
    tex = art.textures(pictures)
    mats = art.materials(man["materials"], tex, twins=False, ground=("M_Gnd",))
    mats["M_Rain"] = mats["rain"]
    for i, (slot, colour, glow) in enumerate(LENSES):
        mats[slot] = art.parent(f"M_NR_Signal_{i}", art.signal(i, colour, glow), tex)
    glass = {n for n, m in man["meshes"].items() if n == "SM_Rain" or any("alpha" in man["materials"].get(s, {}) for s in m["materials"])}
    file = lambda names: [os.path.join(HOME, n + ".fbx") for n in sorted(names)]
    kind = dict(folder=f"{GAME}/Models", kind=unreal.StaticMesh)
    out = art.family("models", file(set(man["meshes"]) - glass), options=art.fbx(False, collision=False, nanite=True), **kind)
    out.update(art.family("models_with_glass", file(glass), options=art.fbx(False, collision=False), finish=lambda m: None if m.get_name() == "SM_Rain" else distances(m), **kind))
    return art.fitted(out, man["meshes"], mats), mats


class Street:
    def __init__(self, meshes, mats, man):
        self.meshes, self.mats, self.man = meshes, mats, man
        self.actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
        self.levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
        self.d = plan.load()

    def open(self):
        if EAL.does_asset_exist(MAP):
            if not self.levels.load_level(MAP):
                raise RuntimeError("the street exists but cannot be opened")
            old = [a for a in self.actors.get_all_level_actors() if "NRStreet" in [str(t) for t in a.tags]]
            if old:
                self.actors.destroy_actors(old)
        elif not self.levels.new_level(MAP):
            raise RuntimeError("Unreal could not make the map")

    def spawn(self, kind, x, y, z=0.0, yaw=0.0, label="", folder="", tags=()):
        """Place in metres and a turn to the left, as in the plan."""
        a = self.actors.spawn_actor_from_class(kind, unreal.Vector(*plan.unreal_place(x, y, z)), unreal.Rotator(roll=0, pitch=0, yaw=-yaw))
        if not a:
            raise RuntimeError(f"{label} could not be placed")
        a.tags = ["NRStreet", *tags]
        a.set_actor_label(label)
        a.set_folder_path(folder)
        return a

    def model(self, mesh, x, y, z=0.0, yaw=0.0, scale=(1, 1, 1), label="", folder="", tags=(), shadow=True):
        a = self.spawn(unreal.StaticMeshActor, x, y, z, yaw, label, folder, tags)
        c = a.static_mesh_component
        c.set_static_mesh(mesh)
        c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        if not shadow:
            c.set_cast_shadow(False)
        if tuple(scale) != (1, 1, 1):
            a.set_actor_scale3d(unreal.Vector(*scale))
        return a

    def things(self):
        placed, missing, self.dark, signals = 0, set(), set(), 0
        self.placed, later = plan.known(plan.things(self.d), self.man["meshes"])
        for i, t in enumerate(self.placed):
            mesh = self.meshes.get(t["n"])
            if not mesh:
                missing.add(t["n"])
                continue
            signal = "j" in t
            # the lamp's own globe would shut in the light that burns inside it
            a = self.model(mesh, t["x"], t["y"], t["z"], t["yaw"], (t["sx"], t["sy"], 1), f"{t['n'][3:]}_{i}", "Street/" + ("Ground" if t["n"].startswith(plan.GROUND) else "Houses" if t["n"].startswith(("SM_Bld", "SM_Name")) else "Things"),
                           ("NRSignal", f"J{t['j']}") if signal else (), shadow=t["n"] != "SM_StreetLamp")
            if signal:
                self.lens(a, mesh, round(t["yaw"]) % 180 == 90)
                signals += 1
            placed += 1
        check("street_models", placed and not missing, f"{placed} of {len(self.placed)} stand" + (", missing: " + ", ".join(sorted(missing)) if missing else "") + (", no model made yet: " + ", ".join(later) if later else ""))
        check("street_signals", not self.dark, f"{signals} traffic lights" + (", these lenses were not found on their model and do not switch: " + ", ".join(sorted(self.dark)) if self.dark else ""))

    def lens(self, a, mesh, turned):
        """The numbers of the lenses count in directions of the town, so a turned post swaps them. Without the game north-south has green."""
        a.set_actor_enable_collision(False)
        c = a.static_mesh_component
        c.set_mobility(unreal.ComponentMobility.MOVABLE)
        slots = [str(s.get_editor_property("imported_material_slot_name")) for s in mesh.get_editor_property("static_materials")]
        for i, (slot, _, _) in enumerate(LENSES):
            place = LENSES[(i + 2) % 4][0] if turned else slot
            if place in slots:
                c.set_material(slots.index(place), self.mats[slot])
            else:
                self.dark.add(place)  # one lens is no reason to lose the houses that come after it
            c.set_default_custom_primitive_data_float(i, 1.0 if i in (1, 2) else 0.0)

    def blocks(self):
        cube, stone = art.load("/Engine/BasicShapes/Cube"), art.parent("M_NR_Block", plain, {})
        rows = plan.blocks(self.d, self.man["meshes"], self.placed)
        for i, (x, y, yaw, hx, hy, z0, z1) in enumerate(rows):
            a = self.model(cube, x, y, (z0 + z1) / 2, yaw, (2 * hx, 2 * hy, z1 - z0), f"Block_{i}", "Street/Beyond")
            a.static_mesh_component.set_material(0, stone)
        check("street_blocks", cube and rows, f"{len(rows)} plain blocks beyond the detail")

    def lights(self):
        rows = plan.lights(self.d)
        for i, l in enumerate(rows):
            c = self.spawn(unreal.PointLight, l["x"], l["y"], l["z"], label=f"{l['kind'].title()}_{i}", folder="Street/Light").light_component
            c.set_mobility(unreal.ComponentMobility.MOVABLE)
            put(c, intensity_units=unreal.LightUnits.CANDELAS, intensity=l["cd"], attenuation_radius=l["radius"] * 100, source_radius=12.0, cast_shadows=l["shadow"],
                max_draw_distance=5500.0, max_distance_fade_range=1200.0, volumetric_scattering_intensity=1.0 if l["kind"] == "lamp" else 0.0)
            c.set_light_color(unreal.LinearColor(*l["color"], 1), True)
        check("street_lights", rows, f"{len(rows)} lights, {sum(l['shadow'] for l in rows)} with shadows")

    def air(self):
        """Night sky, a trace of moon, mist and the camera's exposure."""
        x, y = plan.START[:2]
        dome = self.model(art.load("/Engine/BasicShapes/Sphere"), x, y, 0, 0, (4000, 4000, 4000), "Sky", "Street/Air", shadow=False)
        dome.static_mesh_component.set_material(0, self.mats["sky"])
        c = self.spawn(unreal.SkyLight, x, y, 30, label="Sky_Light", folder="Street/Air", tags=("NRSky",)).light_component
        c.set_mobility(unreal.ComponentMobility.MOVABLE)
        put(c, real_time_capture=True, intensity=SKY)
        moon = self.actors.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 5000), unreal.Rotator(roll=0, pitch=-52, yaw=35))
        moon.tags = ["NRStreet"]
        moon.set_actor_label("Moon")
        moon.set_folder_path("Street/Air")
        moon.light_component.set_mobility(unreal.ComponentMobility.MOVABLE)
        put(moon.light_component, intensity=.12, cast_shadows=False, atmosphere_sun_light=False)
        moon.light_component.set_light_color(unreal.LinearColor(.42, .6, 1, 1), True)
        fog = self.spawn(unreal.ExponentialHeightFog, x, y, 0, label="Mist", folder="Street/Air", tags=("NRMist",)).get_editor_property("component")
        put(fog, fog_density=.035, fog_height_falloff=.12, fog_max_opacity=.94, fog_inscattering_luminance=unreal.LinearColor(*MIST, 1),
            enable_volumetric_fog=True, volumetric_fog_distance=6000.0, volumetric_fog_extinction_scale=1.2, volumetric_fog_scattering_distribution=.45)
        eye = self.spawn(unreal.PostProcessVolume, x, y, 0, label="Exposure", folder="Street/Air", tags=("NREye",))
        look = eye.get_editor_property("settings")
        for k, v in dict(auto_exposure_method=unreal.AutoExposureMethod.AEM_MANUAL, auto_exposure_apply_physical_camera_exposure=False, auto_exposure_bias=EXPOSURE, motion_blur_amount=0.0).items():
            put(look, **{"override_" + k: True, k: v})
        put(eye, unbound=True, settings=look)
        check("street_air", True, f"exposure {EXPOSURE} stops, sky {SKY}, mist {MIST}")

    def rain(self):
        mesh = self.meshes.get("SM_Rain")
        if mesh:
            a = self.model(mesh, *plan.START[:2], 1.6, label="Rain", folder="Street/Air", tags=("NRRain",), shadow=False)
            a.static_mesh_component.set_mobility(unreal.ComponentMobility.MOVABLE)
        check("street_rain", mesh)

    def start(self):
        """Where the player begins, and which game runs here."""
        x, y, yaw = plan.START
        self.spawn(unreal.PlayerStart, x, y, 1.0, yaw, "Start", "Street", ("NRStart",))
        mode = unreal.load_class(None, MODE)
        if mode:
            put(unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world().get_world_settings(), default_game_mode=mode)
        check("street_game", mode, MODE if mode else f"{MODE} is not in the compiled code")


def plain(m, tex):
    art.feed(art.node(m, "Constant3Vector", constant=unreal.LinearColor(.045, .04, .04, 1)), "BASE_COLOR")
    art.feed(art.node(m, "Constant", r=.7), "ROUGHNESS")


def build():
    with open(os.path.join(HOME, "manifest.json"), encoding="utf-8") as f:
        man = json.load(f)
    art.classic()
    unreal.log(f"NR importing {len(man['meshes'])} models. The first run takes a while.")
    meshes, mats = bring_in(man)
    s = Street(meshes, mats, man)
    s.open()
    # a part that breaks off is reported under the name of its own check, because Tools/setup.ps1 decides by these names whether to stop
    for name, part in (("street_models", s.things), ("street_blocks", s.blocks), ("street_lights", s.lights), ("street_air", s.air), ("street_rain", s.rain), ("street_game", s.start)):
        step(name, part)
    check("street_saved", s.levels.save_current_level(), MAP)


try:
    build()
except Exception:
    check("street_script_finished", False, traceback.format_exc())
else:
    check("street_script_finished", True)
os.makedirs(os.path.join(ROOT, "Saved"), exist_ok=True)
art.report["checks"]["whole_game"] = {"ok": False, "detail": "Unreal stopped before it was through. Saved/game.json tells how far it came"}  # nr_game.py writes over this at its end
with open(os.path.join(ROOT, "Saved", "street.json"), "w", encoding="utf-8") as f:
    json.dump(art.report, f, indent=1)
step("whole_game", lambda: __import__("nr_game").run())  # the whole game, after the street and its report: if Unreal should stop here, the street is told already
