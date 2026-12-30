"""A trial for phase 4, not part of the game: can the city go from night through a grey morning to day and back at 30 pictures a second? Docs/PC_RUN_4.md says what came out.
Make the map (run it twice, first the copy, then its sky):   UnrealEditor-Cmd.exe NickelRain.uproject -ExecutePythonScript="nr_day_trial.py"   -> /Game/NickelRain/Trial/L_DayTrial, a copy of the city with a sky of its own. nr_game.py knows nothing of it.
In the running map:    py import nr_day_trial as d; d.hour(8)      stands at that hour
                       py import nr_day_trial as d; d.play(5, 12, 60)   goes from 5 to 12 o'clock in 60 seconds
                       py import nr_day_trial as d; d.sun("none"|"still"|"steps"|"moving")   how the sun throws shadows"""
import math
import unreal

HOME = "/Game/NickelRain/Trial"
MAP = f"{HOME}/L_DayTrial"
CITY = "/Game/NickelRain/Maps/L_PortSorrow"

# hour: daylight 0..1 of the dome, warmth of the horizon, strength of the sun, strength of the sky light (3.4 is the night the owner approved), mist (its thickness, and its glow), lamps and signs 0..1
DAY = {
    0.0: dict(day=.0, warm=.0, sun=.0, sky=3.4, thick=.035, mist=(.026, .032, .053), lamps=1.0),
    5.0: dict(day=.0, warm=.0, sun=.0, sky=3.4, thick=.035, mist=(.026, .032, .053), lamps=1.0),
    6.0: dict(day=.16, warm=.55, sun=.0, sky=6.7, thick=.042, mist=(.066, .054, .070), lamps=1.0),
    6.8: dict(day=.42, warm=.80, sun=1.4, sky=9.6, thick=.050, mist=(.19, .135, .12), lamps=.5),
    7.6: dict(day=.68, warm=.35, sun=2.6, sky=10.4, thick=.050, mist=(.24, .25, .275), lamps=.0),
    9.0: dict(day=.88, warm=.10, sun=4.0, sky=10.4, thick=.038, mist=(.30, .32, .35), lamps=.0),
    12.0: dict(day=1.0, warm=.0, sun=6.5, sky=10.8, thick=.022, mist=(.33, .355, .39), lamps=.0),
    16.0: dict(day=.90, warm=.10, sun=5.0, sky=10.4, thick=.024, mist=(.30, .315, .34), lamps=.0),
    18.0: dict(day=.50, warm=.85, sun=2.6, sky=9.6, thick=.034, mist=(.23, .15, .125), lamps=.3),
    19.2: dict(day=.13, warm=.50, sun=.0, sky=6.1, thick=.036, mist=(.045, .045, .066), lamps=1.0),
    20.0: dict(day=.0, warm=.0, sun=.0, sky=3.4, thick=.035, mist=(.026, .032, .053), lamps=1.0),
    24.0: dict(day=.0, warm=.0, sun=.0, sky=3.4, thick=.035, mist=(.026, .032, .053), lamps=1.0),
}

SKY = """
struct FNight { float3 Main(float3 V, float T, float Bolt, float Dir) { %s } };
FNight S;
float3 night = S.Main(V, T, 0.0, Dir);
float y = max(V.z, 0.0), c = 0.0;
float2 q = V.xy / (y + 0.30);
float3 often = float3(0.9, 2.3, 5.6), much = float3(0.52, 0.31, 0.17), drift = float3(0.010, -0.014, 0.018);
for (int o = 0; o < 3; o++) {
	float2 p = q * often[o] + T * drift[o], i = floor(p), f = frac(p);
	f = f * f * (3.0 - 2.0 * f);
	float s = 0.0;
	for (int k = 0; k < 4; k++) {
		float2 e = float2(k %% 2, k / 2), g = frac((i + e) * float2(123.34, 456.21));
		g += dot(g, g + 45.32);
		s += frac(g.x * g.y) * lerp(1.0 - f.x, f.x, e.x) * lerp(1.0 - f.y, f.y, e.y);
	}
	c += s * much[o];
}
c = smoothstep(0.18, 0.82, c);
float up = smoothstep(0.0, 0.7, y);
float3 grey = lerp(float3(0.29, 0.31, 0.335), float3(0.155, 0.18, 0.22), up) * (0.55 + 0.95 * c);
float near = saturate(dot(V, Sun));
grey += float3(0.30, 0.28, 0.24) * pow(near, 14.0) * (0.35 + 0.5 * c);
grey = lerp(grey, float3(1.25, 0.50, 0.22) * (0.35 + 0.9 * c), Warm * exp(-y * 2.6) * (0.40 + 0.60 * pow(0.5 + 0.5 * dot(normalize(V.xy + 1e-4), normalize(Sun.xy + 1e-4)), 2.0)));
float a = atan2(V.y, V.x) * 13.0, i = floor(a), f = frac(a);
float2 one = frac(float2(i, 3.0) * float2(123.34, 456.21)), two = frac(float2(i, 8.0) * float2(123.34, 456.21));
one += dot(one, one + 45.32); two += dot(two, two + 45.32);
float high = 0.05 + 0.085 * frac(one.x * one.y) + 0.05 * step(0.8, frac(two.x * two.y)) * step(0.3, f) * step(f, 0.6);
if (V.z < high) grey = lerp(float3(0.17, 0.183, 0.205), float3(0.25, 0.265, 0.29), saturate(1.0 - V.z / high) * 0.8);
return lerp(night, grey * Day, saturate(Day * 6.0)) + night * (1.0 - saturate(Day * 2.0)) * saturate(Day * 6.0);
"""


# ---------------------------------------------------------------- the map
def build():
    import nr_assets as art
    import nr_town_looks as looks
    lib, MEL = unreal.EditorAssetLibrary, unreal.MaterialEditingLibrary
    levels, actors = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem), unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    here = lambda: unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()  # noqa: E731
    if not lib.does_asset_exist(MAP):  # first run: only the copy. Unreal 5.8 cannot open it in the same run
        ok = levels.load_level(CITY) and unreal.EditorLoadingAndSavingUtils.save_map(here(), MAP)
        unreal.log(f"NR DAY copy {'saved, now run this once more' if ok else 'NOT saved'}")
        return
    if not levels.load_level(MAP) or "L_DayTrial" not in here().get_path_name():  # never write into the city itself
        raise RuntimeError(f"still in {here().get_path_name()}")
    if lib.does_asset_exist(f"{HOME}/M_DaySky"):  # made by this script and nobody else
        for a in actors.get_all_level_actors():
            if a.actor_has_tag("DayDome"):
                a.static_mesh_component.set_material(0, None)
        lib.delete_asset(f"{HOME}/M_DaySky")
    m = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_DaySky", HOME, unreal.Material, unreal.MaterialFactoryNew())
    art.put(m, shading_model=unreal.MaterialShadingModel.MSM_UNLIT, two_sided=True, is_sky=True)
    ins = []
    for n in ("V", "T", "Dir", "Day", "Warm", "Sun"):
        i = unreal.CustomInput()
        i.set_editor_property("input_name", n)
        ins.append(i)
    x = art.node(m, "Custom", code=(SKY % looks.CODE["sky"][2]).strip(), inputs=ins, description="day", output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    art.wire(art.wire(art.node(m, "CameraVectorWS"), art.node(m, "Multiply", const_b=-1.0)), x, "V")
    art.wire(art.node(m, "Time"), x, "T")
    for n, v in (("Dir", .6), ("Day", 0.0), ("Warm", 0.0)):
        art.wire(art.scalar(m, n, v), x, n)
    way = art.node(m, "VectorParameter", parameter_name="Sun", default_value=unreal.LinearColor(.6, .3, .5, 1))
    art.wire(art.wire(way, art.node(m, "ComponentMask", r=True, g=True, b=True, a=False)), x, "Sun")
    art.feed(x, "EMISSIVE_COLOR")
    MEL.recompile_material(m)
    lib.save_loaded_asset(m)
    for a in actors.get_all_level_actors():
        t = [str(k) for k in a.tags]
        new = [k.replace("NRSky", "DaySky").replace("NRMist", "DayMist").replace("NRMoon", "DayMoon").replace("NRNight", "DayDome") for k in t]  # so that the game's own code leaves them alone
        if new != t:
            a.tags = new
        if "DayDome" in new:
            a.static_mesh_component.set_material(0, m)
        if "NRGame" in new and a.get_actor_label() == "Earth":
            a.tags = [*new, "DayEarth"]
    old = [a for a in actors.get_all_level_actors() if a.actor_has_tag("DaySun")]
    sun = old[0] if old else actors.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 6000), unreal.Rotator(roll=0, pitch=-40, yaw=30))
    sun.tags = ["NRGame", "DaySun"]
    sun.set_actor_label("Sun")
    c = sun.light_component
    c.set_mobility(unreal.ComponentMobility.MOVABLE)
    art.put(c, intensity=0.0, cast_shadows=True, atmosphere_sun_light=False, light_source_angle=2.5, forward_shading_priority=1, dynamic_shadow_distance_movable_light=12000.0)
    ok = unreal.EditorLoadingAndSavingUtils.save_map(here(), MAP)
    unreal.log(f"NR DAY map {'saved' if ok else 'NOT saved'}")


# ---------------------------------------------------------------- in the running map
class Now:
    ready = False
    shadows = "still"
    tick = None
    said = None


def world():
    return unreal.find_object(None, MAP + ".L_DayTrial")


def begin():
    if Now.ready:
        return
    w, all_ = world(), unreal.GameplayStatics.get_all_actors_of_class
    tagged = lambda t: [a for a in all_(w, unreal.Actor) if a.actor_has_tag(t)]  # noqa: E731
    Now.sun, Now.moon = tagged("DaySun")[0].light_component, tagged("DayMoon")[0].light_component
    Now.sky, Now.mist = tagged("DaySky")[0].light_component, tagged("DayMist")[0].get_component_by_class(unreal.ExponentialHeightFogComponent)
    Now.dome = tagged("DayDome")[0].static_mesh_component.create_dynamic_material_instance(0)
    Now.lamps = []  # everything that is out by day: street lamps, signs, neon, the light from windows. Rooms keep theirs
    for a in tagged("NRCityLight"):
        if not a.actor_has_tag("room"):
            c = a.get_component_by_class(unreal.LightComponent)
            Now.lamps.append((c, c.get_editor_property("intensity")))
    Now.neon = [a.get_component_by_class(unreal.PrimitiveComponent) for a in tagged("NRNeon") if a.get_component_by_class(unreal.PrimitiveComponent)]
    Now.glow = []
    for a in all_(w, unreal.Actor):
        if not (str(a.get_class().get_name()).startswith("NRTownGroup") or a.actor_has_tag("NRNeon") or a.actor_has_tag("NRSign")):
            continue
        for c in a.get_components_by_class(unreal.PrimitiveComponent):
            for i in range(c.get_num_materials()):
                m = c.get_material(i)
                g = m.get_scalar_parameter_value("Glow") if isinstance(m, unreal.MaterialInstance) and hasattr(m, "get_scalar_parameter_value") else unreal.MaterialEditingLibrary.get_material_instance_scalar_parameter_value(m, "Glow") if isinstance(m, unreal.MaterialInstanceConstant) else unreal.MaterialEditingLibrary.get_material_default_scalar_parameter_value(m, "Glow") if isinstance(m, unreal.Material) else 0
                if g and g > .01:
                    Now.glow.append((c.create_dynamic_material_instance(i), g))
    Now.ready, Now.pace, Now.angle = True, None, None
    unreal.log(f"NR DAY {len(Now.lamps)} lamps, {len(Now.neon)} neon signs, {len(Now.glow)} glowing surfaces")


def sun(kind):
    begin()
    Now.shadows = kind
    Now.angle = None
    Now.sun.set_cast_shadows(kind != "none")
    unreal.log(f"NR DAY sun {kind}")


def between(h):
    k = sorted(DAY)
    i = max(j for j in range(len(k) - 1) if k[j] <= h)
    f = (h - k[i]) / (k[i + 1] - k[i])
    f = f * f * (3 - 2 * f)
    mix = lambda a, b: tuple(x + (y - x) * f for x, y in zip(a, b)) if isinstance(a, tuple) else a + (b - a) * f  # noqa: E731
    return {n: mix(DAY[k[i]][n], DAY[k[i + 1]][n]) for n in DAY[k[i]]}


def hour(h):
    """Sets the whole city to this hour."""
    begin()
    h %= 24
    p = between(h)
    along = (h - 5.5) / 13.5 * math.pi  # rises in the east (+x) at half past five, stands in the south (+y), sets in the west
    pitch = max(14.0, 48.0 * math.sin(max(0.0, min(math.pi, along))))
    yaw = math.degrees(along)  # where it stands, seen from above
    grid = {"still": 200.0, "steps": 4.0, "moving": 0.0, "none": 0.0}[Now.shadows]  # a sun that moves makes all shadows anew
    if grid:
        pitch, yaw = (38.0, 60.0) if grid > 100 else (round(pitch / grid) * grid, round(yaw / grid) * grid)
    if (pitch, yaw) != Now.angle:
        Now.angle = pitch, yaw
        Now.sun.get_owner().set_actor_rotation(unreal.Rotator(roll=0, pitch=-pitch, yaw=yaw + 180), False)
        a, b = math.radians(pitch), math.radians(yaw)
        Now.dome.set_vector_parameter_value("Sun", unreal.LinearColor(math.cos(a) * math.cos(b), math.cos(a) * math.sin(b), math.sin(a), 1))
    Now.sun.set_intensity(p["sun"])
    Now.sun.set_visibility(p["sun"] > .01)
    w = p["warm"]
    Now.sun.set_light_color(unreal.LinearColor(1, .93 - .22 * w, .86 - .42 * w, 1), True)
    Now.moon.set_intensity(.12 * max(0.0, 1 - p["day"] * 4))
    Now.sky.set_intensity(p["sky"])
    Now.mist.set_fog_density(p["thick"])
    Now.mist.set_fog_inscattering_color(unreal.LinearColor(*p["mist"], 1))
    Now.dome.set_scalar_parameter_value("Day", p["day"])
    Now.dome.set_scalar_parameter_value("Warm", w)
    k = p["lamps"]
    if k != getattr(Now, "lit", None):
        Now.lit = k
        for i, (c, full) in enumerate(Now.lamps):  # they do not all go out in the same moment
            on = 1.0 if k >= 1 else 0.0 if k <= 0 else float((i * 37 % 100) / 100 < k)
            c.set_intensity(full * on)
            c.set_visibility(on > 0)
        for m, g in Now.glow:
            m.set_scalar_parameter_value("Glow", g * (.012 + .988 * k))
    for c in Now.neon:
        c.set_custom_primitive_data_float(0, k)
    Now.hour = h


def play(a, b, seconds):
    """Lets the clock run from hour a to hour b."""
    begin()
    Now.pace = [a, b, float(seconds), 0.0]

    def on(dt):
        q = Now.pace
        if not q:
            return
        q[3] += dt
        f = min(1.0, q[3] / q[2])
        hour(q[0] + (q[1] - q[0]) * f)
        if f >= 1:
            Now.pace = None
            unreal.log("NR DAY clock done")
    if Now.tick is None:
        Now.tick = unreal.register_slate_post_tick_callback(on)


if __name__ == "__main__":
    try:
        build()
    except Exception as e:
        import traceback
        unreal.log_error(f"NR DAY failed: {e}\n{traceback.format_exc()}")
