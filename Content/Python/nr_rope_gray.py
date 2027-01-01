"""The gray house of the Ropewalk Savings Bank (Docs/PHASE4_STEP5.md, sections 5, 12.1 and 15): plain boxes to walk through, no art.
Makes the map /Game/NickelRain/Trial/L_RopeGray. u goes east, w goes north, both from the south-west outer corner; z 0 is the pavement.
Run: UnrealEditor-Cmd.exe NickelRain.uproject -ExecutePythonScript=Content/Python/nr_rope_gray.py -unattended -nosplash"""
import unreal

EAL, LIB = unreal.EditorAssetLibrary, unreal.MaterialEditingLibrary
MAP, STOREY, SLAB, RAIL = "/Game/NickelRain/Trial/L_RopeGray", 3.4, .3, 1.0
LEVELS, ACTORS = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem), unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def gray(name, color, rough=.85):
    path = f"/Game/NickelRain/Gray/{name}"
    if EAL.does_asset_exist(path):
        return EAL.load_asset(path)
    m = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, "/Game/NickelRain/Gray", unreal.Material, unreal.MaterialFactoryNew())
    c = LIB.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -300, 0)
    c.set_editor_property("constant", unreal.LinearColor(*color, 1))
    LIB.connect_material_property(c, "", unreal.MaterialProperty.MP_BASE_COLOR)
    r = LIB.create_material_expression(m, unreal.MaterialExpressionConstant, -300, 200)
    r.set_editor_property("r", rough)
    LIB.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
    LIB.recompile_material(m); EAL.save_asset(path)
    return m


FLOOR, WALL, THING, STEP, EDGE, MAN = (gray("M_Rope" + n, c) for n, c in (("Floor", (.16, .17, .18)), ("Wall", (.42, .43, .44)), ("Thing", (.27, .24, .2)), ("Step", (.3, .31, .34)), ("Edge", (.5, .22, .05)), ("Man", (.1, .2, .42))))
CUBE, ROUND, BALL = (EAL.load_asset("/Engine/BasicShapes/" + n) for n in ("Cube", "Cylinder", "Sphere"))
made = 0


def spawn(cls, u, w, z, yaw=0., pitch=0., label=""):
    a = ACTORS.spawn_actor_from_class(cls, unreal.Vector(u * 100, -w * 100, z * 100), unreal.Rotator(roll=0, pitch=pitch, yaw=yaw))
    a.tags = ["NR"]
    label and a.set_actor_label(label)
    return a


def box(u0, u1, w0, w1, z0, z1, mat=WALL, mesh=None, label=""):
    global made
    if u1 - u0 < .001 or w1 - w0 < .001 or z1 - z0 < .001:
        return
    a = spawn(unreal.StaticMeshActor, (u0 + u1) / 2, (w0 + w1) / 2, (z0 + z1) / 2, label=label)
    a.static_mesh_component.set_static_mesh(mesh or CUBE); a.static_mesh_component.set_material(0, mat)
    a.set_actor_scale3d(unreal.Vector(u1 - u0, w1 - w0, z1 - z0)); made += 1
    if label: a.tags = ["NR", label]


def slab(u0, u1, w0, w1, top, holes=(), thick=SLAB):
    us, ws = sorted({u0, u1, *[v for h in holes for v in h[:2]]}), sorted({w0, w1, *[v for h in holes for v in h[2:]]})
    for a, b in zip(us, us[1:]):
        run = None
        for c, d in zip(ws, ws[1:]):
            mu, mw = (a + b) / 2, (c + d) / 2
            if any(h[0] < mu < h[1] and h[2] < mw < h[3] for h in holes):
                if run: box(a, b, *run, top - thick, top, FLOOR)
                run = None
            else:
                run = (run[0] if run else c, d)
        if run: box(a, b, *run, top - thick, top, FLOOR)


def wall(z, along, at, a, b, doors=(), high=3.1, thick=.15):
    """along 'u': at is its middle in w. Doors are (from, to), 2.1 high, with an orange edge, standing open."""
    def piece(p, q, z0, z1, mat=WALL, t=thick):
        box(p, q, at - t / 2, at + t / 2, z0, z1, mat) if along == "u" else box(at - t / 2, at + t / 2, p, q, z0, z1, mat)
    last = a
    for p, q in sorted(doors):
        piece(last, p, z, z + high); piece(p, q, z + 2.1, z + high); last = q
        for e in (p, q - .04): piece(e, e + .04, z, z + 2.1, EDGE, thick + .04)
        piece(p, q, z + 2.06, z + 2.1, EDGE, thick + .04)
    piece(last, b, z, z + high)


def stairs(u, w, north, storeys, low):
    """Ten steps of 0.17 x 0.30 up to a landing of 1.2 m, then ten back: one lane always up (west), the other always down (east)."""
    d = 1 if north else -1
    foot = w if north else w + 4.2
    half = u + 1.25
    def strip(a, b, k0, k1, z0, z1, mat): box(a, b, *sorted((foot + d * k0, foot + d * k1)), z0, z1, mat)
    for s in range(storeys):
        z = low + s * STOREY
        for i in range(10):
            t = z + .17 * (i + 1); strip(u, half, .3 * i, .3 * (i + 1), t - .3, t, STEP); strip(half - .05, half, .3 * i, .3 * (i + 1), t, t + .9, EDGE)
            t += 1.7; strip(half, u + 2.5, 3 - .3 * (i + 1), 3 - .3 * i, t - .3, t, STEP); strip(half, half + .05, 3 - .3 * (i + 1), 3 - .3 * i, t, t + .9, EDGE)
        strip(u, u + 2.5, 3, 4.2, z + 1.5, z + 1.7, STEP)


def things(z, rows):
    for u0, u1, w0, w1, h in rows: box(u0, u1, w0, w1, z, z + h, THING)


def lamp(u, w, z, power=3.5, far=9.):
    a = spawn(unreal.PointLight, u, w, z); c = a.point_light_component
    c.set_mobility(unreal.ComponentMobility.MOVABLE); c.set_editor_property("intensity_units", unreal.LightUnits.CANDELAS); c.set_intensity(power); c.set_attenuation_radius(far * 100); c.set_cast_shadows(False)


def man(u, w, z, tall=1.8):
    box(u - .27, u + .27, w - .27, w + .27, z, z + tall - .26, MAN, ROUND, "Man"); box(u - .13, u + .13, w - .13, w + .13, z + tall - .28, z + tall, MAN, BALL)


def ring(z, high, gaps=()):  # the four outer walls; gaps: (side, from, to, low, high)
    for side, u0, u1, w0, w1 in (("n", 0, 23, 11.65, 12), ("s", 0, 23, 0, .35), ("w", 0, .35, .35, 11.65), ("e", 22.65, 23, .35, 11.65)):
        flat = side in "ns"; last = u0 if flat else w0; end = u1 if flat else w1
        for _, p, q, lo, hi in sorted(g for g in gaps if g[0] == side):
            for a, b, c, d in ((last, p, 0, high), (p, q, 0, lo), (p, q, hi, high)):
                box(a, b, w0, w1, z + c, z + d) if flat else box(u0, u1, a, b, z + c, z + d)
            last = q
        box(last, end, w0, w1, z, z + high) if flat else box(u0, u1, last, end, z, z + high)


WEST, BACK, HOLE, HALL = (.35, 2.85, 7.45, 11.65), (13.15, 15.65, .35, 4.55), (7.05, 7.95, 1.75, 2.65), (2.85, 13., 6.15, 11.65)


def cellar(z):
    slab(-1, 24, -1, 13, z)
    for s in ((0, 3.5, 0, 5.6), (3.5, 9.5, 0, .95), (9.5, 10.1, 0, 5.6), (3.5, 5.2, 5., 5.6), (6.4, 9.5, 5., 5.6), (18.6, 23, 6., 12), (20., 23, 4.6, 6.), (15.8, 16.6, .35, 1.45)): box(*s, z, z + 3.1)
    box(5.2, 6.4, 5., 5.6, z + 2., z + 3.1)
    ring(z, 3.1)
    wall(z, "w", 2.9, 7.4, 11.65, thick=.1); things(z, [(2.87, 2.93, 5.6 + .2 * i, 5.63 + .2 * i, 2.2) for i in range(5)]); box(2.85, 2.95, 5.6, 7.4, z + 2.2, z + 3.1)
    wall(z, "w", 13.075, .35, 11.65, [(4.7, 5.7)]); wall(z, "u", 6.075, 13.15, 18.6, [(15., 16.)]); wall(z, "u", 4.525, 15.65, 22.65, [(18.3, 19.3)]); wall(z, "w", 15.725, .35, 4.6)
    for u in (5., 6.5, 8., 9.5): wall(z, "w", u, 9.7, 11.65, high=2.2, thick=.08)
    things(z, [(3., 9.5, 11.3, 11.65, .78), (9.9, 11.2, 11., 11.65, 1.2), (6., 7.2, 8.4, 9., 1.05), (8., 9.6, 7.9, 8.6, 1.05), (3.6, 4.3, 8.6, 9.4, 1.05), (4.9, 5.4, 7.6, 8.1, 3.1), (11., 11.5, 7.6, 8.1, 3.1), (8., 8.5, 5.6, 6.6, 3.1),
               (3.5, 3.95, .95, 4.4, 2.), (9.05, 9.5, .95, 4.6, 2.), (3.95, 9.05, .95, 1.4, 2.), (5.8, 6.9, 2.7, 3.3, .9), (10.1, 10.9, .5, 3.4, 2.), (12.2, 13., .5, 1.3, 1.),
               (14.8, 16.6, 10., 10.8, .78), (13.15, 13.6, 7., 9.4, 2.), (17.7, 18.6, 6.9, 8.9, .5), (17.6, 18.6, 10.6, 11.65, 2.), (16.6, 18., .35, 1.45, 2.4), (19.7, 20.9, 1.8, 2.9, 2.), (15.8, 16.2, 1.8, 4., 1.9), (21.8, 22.65, .35, 1.3, 1.)])
    for p in ((1.6, 6.5), (4.2, 7.), (8., 7.4), (11.6, 9.5), (6.5, 3.4), (11.5, 3.), (15.8, 8.8), (14.5, 5.3), (18.5, 5.3), (18.4, 3.), (21.3, 3.)): lamp(*p, z + 2.8)


def ground(z):
    slab(0, 23, 0, 12, z, [WEST, BACK, HOLE])
    ring(z, 3.1, [("n", 3.6, 5.6, .9, 3.), ("n", 6.7, 8.1, 0, 2.5), ("n", 8.9, 9.9, .9, 3.), ("n", 11.1, 12.4, .9, 3.), ("n", 14.6, 16.8, .9, 2.4), ("n", 19.4, 21.6, .9, 2.4), ("s", 19.45, 20.55, 0, 2.3), ("w", 1.4, 2.8, 1.2, 2.6), ("w", 4., 5.2, 1.2, 2.6), ("w", 6.3, 7.3, 1.2, 2.6)])
    wall(z, "w", 13.075, .35, 11.65, [(4.7, 5.7), (10., 11.)]); wall(z, "w", 17.975, 6.15, 11.65, [(8.2, 9.2)])
    wall(z, "u", 6.075, 13.15, 22.65, [(14.9, 15.9), (20.2, 21.2)]); wall(z, "u", 4.525, 15.65, 22.65, [(18.6, 19.6)]); wall(z, "w", 15.725, .35, 4.6)
    box(15.8, 18., .35, 1.5, z, z + 3.1); box(2.85, 2.95, 7.45, 11.65, z, z + RAIL, EDGE)
    things(z, [(1.2, 11.4, 5.6, 6.2, 1.05), (4.6, 6.4, 8.9, 9.5, 1.05), (9.2, 11., 8.9, 9.5, 1.05), (12.4, 13., 7.5, 9.2, .5), (2.95, 3.5, 11.1, 11.65, 1.1), (4.35, 4.85, 6.9, 7.4, 6.5), (9.15, 9.65, 6.9, 7.4, 6.5),
               (2., 3.4, 3.3, 4., .78), (5.2, 6.6, 3.3, 4., .78), (8.4, 9.8, 3.3, 4., 1.1), (.35, 4., .35, .8, 1.1), (5., 9., .35, .8, 1.1), (10.4, 13., .35, .8, 1.1),
               (14.4, 16., 8.4, 9.1, 1.1), (13.15, 13.6, 6.6, 8.4, 2.), (14.8, 16.6, 11.2, 11.65, .78), (19.6, 21.2, 8.8, 9.5, 1.1), (18.05, 18.5, 10.1, 11.65, 1.2), (22.2, 22.65, 7.5, 9.5, 2.), (22., 22.65, 4.6, 6., 2.),
               (15.8, 16.4, 2.6, 4.2, 1.2), (17.5, 18.8, 2.6, 3.3, 1.05), (21.6, 22.65, .35, 2.4, 1.2)])
    for p in ((1.6, 6.8), (11.5, 7.5), (2.5, 3.), (7., 3.5), (11.5, 3.5), (15.3, 8.), (20.3, 8.), (14.5, 5.3), (18.5, 5.3), (20., 3.), (14.4, 3.)): lamp(*p, z + 2.8)
    for p in ((5., 9.), (10., 9.)): lamp(*p, z + 5.6, 9., 12.)


def upper(z):
    slab(0, 23, 0, 12, z, [WEST, BACK, HALL])
    ring(z, 3.1, [("n", 3.6, 5.6, 0, 2.6), ("n", 8.9, 9.9, 0, 2.6), ("n", 11.1, 12.4, 0, 2.6), ("n", 14.6, 16.8, .9, 2.4), ("n", 19.4, 21.6, .9, 2.4), ("w", 1.4, 2.8, .9, 2.4), ("w", 4.9, 5.9, .9, 2.4)])
    wall(z, "u", 4.625, .35, 13., [(4.4, 5.4), (8.4, 9.4)]); wall(z, "w", 6.475, .35, 4.55); wall(z, "w", 13.075, .35, 11.65, [(4.7, 5.7)]); wall(z, "w", 17.475, 6.15, 11.65, [(8.2, 9.2)])
    wall(z, "u", 6.075, 13.15, 22.65, [(14.9, 15.9), (20.2, 21.2)]); wall(z, "u", 4.525, 15.65, 22.65, [(18.3, 19.3)]); wall(z, "w", 15.725, .35, 4.6)
    box(2.85, 13., 6.1, 6.15, z, z + RAIL, EDGE, label="Rail"); box(2.8, 2.85, 6.15, 11.65, z, z + RAIL, EDGE); box(.35, 1.6, 7.4, 7.45, z, z + RAIL, EDGE)
    things(z, [(6.2, 7.2, 4.7, 5.1, 2.), (10.5, 11.5, 4.7, 5.1, 2.), (19.3, 21.2, 8.9, 9.7, 1.1), (17.55, 18.4, 9.9, 11.65, 1.2), (22.2, 22.65, 7.2, 9.4, 2.), (14.4, 15.9, 8.7, 9.4, 1.1), (13.15, 13.6, 7., 9.6, 2.), (17., 21.4, 1.9, 3.1, .78), (18., 20.4, .35, .75, 1.1), (22., 22.65, 4.6, 6., 2.),
               (1.2, 2.8, 1.6, 2.3, .78), (3.6, 5.2, 1.6, 2.3, .78), (.35, .8, 2.9, 4.5, 2.), (7.2, 8.6, 2., 2.7, .78), (10.4, 12.4, .35, 1., 1.9), (12.5, 13., 2.4, 4.2, 2.)])
    for p in ((1.6, 6.4), (8., 5.4), (3.3, 3.), (9.5, 3.2), (15., 8.), (20., 7.6), (14.5, 5.3), (18.5, 5.3), (19., 3.8), (14.4, 3.)): lamp(*p, z + 2.8)


def roof(z):
    slab(0, 23, 0, 12, z, [BACK, (5., 10., 7.5, 10.)]); ring(z, .9)
    for s in ((13., 13.15, 0, 4.6), (15.65, 15.8, 0, 4.6), (13.15, 15.65, 0, .35), (13.15, 14.4, 4.45, 4.6)): box(*s, z, z + 2.5)
    box(13., 15.8, 0, 4.6, z + 2.5, z + 2.6)
    for s in ((5., 10., 7.4, 7.5), (5., 10., 10., 10.1), (4.9, 5., 7.4, 10.1), (10., 10.1, 7.4, 10.1)): box(*s, z, z + .4, EDGE)
    things(z, [(2., 2.9, 8.3, 9.5, 2.), (12.8, 13.8, 8.6, 9.4, 1.1), (19., 20.2, 8., 9.2, 1.1), (3.6, 4.8, 2.6, 3.4, 1.1), (9.2, 10.4, 2.6, 3.4, 1.1), (17.5, 18.9, 2., 3.2, 2.)])


def build():
    if EAL.does_asset_exist(MAP):
        LEVELS.load_level(MAP)
        for a in ACTORS.get_all_level_actors():
            if "NR" in [str(t) for t in a.tags]: ACTORS.destroy_actor(a)
    else:
        LEVELS.new_level(MAP)
    box(-20, 0, -15, 25, -.3, 0, FLOOR); box(23, 43, -15, 25, -.3, 0, FLOOR); box(0, 23, 12, 25, -.3, 0, FLOOR); box(0, 23, -15, 0, -.3, 0, FLOOR)
    for z, f in ((-STOREY, cellar), (0., ground), (STOREY, upper), (2 * STOREY, roof)): f(z)
    stairs(WEST[0], WEST[2], True, 2, -STOREY); stairs(BACK[0], BACK[2], False, 3, -STOREY)
    man(.63, 8.8, .85); man(7., 8., 0); man(5.5, 10.2, 0); man(8.5, 5.0, 0); man(10., 4.8, 0); man(15.35, 2., STOREY - .85); man(8., 5.78, STOREY, 1.14); man(10.5, 5.78, STOREY)
    spawn(unreal.PlayerStart, 7.4, 10.3, 1., 90., label="Start")
    k = spawn(unreal.DirectionalLight, 0, 0, 20, 60., -50.).light_component; k.set_mobility(unreal.ComponentMobility.MOVABLE); k.set_editor_property("intensity", 1.6)
    s = spawn(unreal.SkyLight, 0, 0, 20).light_component; s.set_mobility(unreal.ComponentMobility.MOVABLE); s.set_editor_property("real_time_capture", True)
    spawn(unreal.SkyAtmosphere, 0, 0, 0)
    ok = LEVELS.save_current_level()
    unreal.log(f"NR ropewalk gray: {made} boxes, saved {ok} {'NR PASS' if ok else 'NR FAIL'}")


build()
