"""The hands of the player, the guns, masks, bags, tools and gadgets, and the pictures of the effects: from Art/unreal/hands into /Game/NickelRain/Hands.
Source/NickelRain/Game/NRHands.cpp and NRFx.cpp load all of it by name; the other parts may use SM_Gun_*, SM_Mask_*, SM_T_*, SM_Gadget_*, SM_Torch and SM_Coin.
Called by nr_game.py. Safe to run again: only what changed comes in anew."""
import glob
import hashlib
import inspect
import json
import os
import unreal
import nr_assets as art
from nr_assets import GAME, MEL, ROOT, check, feed, node, picture, put, scalar, tally, times, wire

HERE = os.path.join(ROOT, "Art", "unreal", "hands")
HOME = f"{GAME}/Hands"
RECIPE = "2"  # change it when a material below changes
BARE = ("SM_Coin", "SM_Torch")  # as the gadgets, these have no dark corners in the browser either: all white in the file
FAR = ("gun", "mask", "thing", "gadget")  # what other people carry and what lies in the street gets simpler versions for far away
# surface: (picture of the grain, strength of its slope). The size of each grain in metres stands in the manifest; the first picture frame of a model counts 4 m from edge to edge
GRAIN = {"Hands_Hard": ("Steel_N", "steel", .13), "Hands_Leather": ("Leather_N", "leather", .4), "Hands_Cloth": ("Twill_N", "twill", .8), "Hands_Wood": ("Walnut_N", "walnut", .5), "Hands_Mask": ("Steel_N", "steel", .12)}
SLOTS = {"FX_Puff": "FX_Smoke", "FX_Brass": "FX_Brass", "FX_Hull": "FX_Hull", "FX_Cord": "FX_Cord", "FX_Chip": "FX_Chip"}  # slot of a model: material


def mine(work, *args):
    """The helpers of nr_assets report under names of their own; here those names get the hands in front."""
    before = art.report["checks"]
    now = art.report["checks"] = {}
    try:
        return work(*args)
    finally:
        art.report["checks"] = before
        before.update({k if k.startswith("hands_") else "hands_" + k: v for k, v in now.items()})


# ---------------------------------------------------------------- pictures
def pictures():
    kind, still = unreal.TextureCompressionSettings, unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS

    def finish(t):
        name = str(t.get_name())
        if "Palette" in name:  # one square for each colour: neither squeezed nor blended
            put(t, compression_settings=kind.TC_EDITOR_ICON, filter=unreal.TextureFilter.TF_NEAREST, mip_gen_settings=still, srgb=name.endswith("_C"))
        elif name.endswith("_N"):  # made with green pointing up; Unreal expects it pointing down
            put(t, srgb=False, compression_settings=kind.TC_NORMALMAP, flip_green_channel=True)
        elif name.endswith("_R"):
            put(t, srgb=False, compression_settings=kind.TC_MASKS)
        elif name == "T_FX_Marks":  # half grey has to stay half grey, or every mark would have a visible frame
            put(t, srgb=False, compression_settings=kind.TC_EDITOR_ICON)
    files = sorted(glob.glob(os.path.join(HERE, "T_*.png")) + glob.glob(os.path.join(HERE, "T_*.jpg")))
    return art.family("pictures", files, HOME, finish=finish, kind=unreal.Texture2D)


# ---------------------------------------------------------------- materials
def usage(m, *names):
    for n in names:
        MEL.set_material_usage(m, getattr(unreal.MaterialUsage, "MATUSAGE_" + n))


def worked(m, code, **inputs):
    """A few lines of shader, with the names they use."""
    x = node(m, "Custom", code=code, output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    put = []
    for name in inputs:
        i = unreal.CustomInput()
        i.set_editor_property("input_name", name)
        put.append(i)
    x.set_editor_property("inputs", put)
    for name, a in inputs.items():
        wire(a, x, name)
    return x


def coloured(m, name):
    return node(m, "VectorParameter", parameter_name=name, default_value=unreal.LinearColor(0, 0, 0, 0))


def borrowed(m, seen):
    """The sleeves of borrowed clothes: cloth, turned cuff and two lines of braid in colours of their own; the shirt stays. Place: along the arm, 6 to 10 cm is the cuff. The first number behind Dye says whether he wears any."""
    at = wire(node(m, "PreSkinnedPosition"), node(m, "VertexInterpolator"))
    much = node(m, "ScalarParameter", parameter_name="Worn", default_value=0.0)
    return worked(m, "float L = dot(Seen, float3(.3, .6, .1)); float Y = abs(At.y); float3 C = Y < 10.2 ? Trim : Dye; "
                     "if (Braid.r > .001 && ((Y > 11.6 && Y < 12.8) || (Y > 13.8 && Y < 14.4))) C = Braid; "
                     "C *= .55 + .45 * saturate(L / .03); return lerp(Seen, C, Much * (1 - saturate((L - .20) * 8)));",
                  Seen=seen, At=at, Dye=coloured(m, "Dye"), Trim=coloured(m, "Trim"), Braid=coloured(m, "Braid"), Much=much)


def solid(slot, tex, grain):
    """Colour, roughness and metal from the palette (second picture frame), the grain from the first, dark corners from the corners' own colour."""
    name, size, strength = GRAIN[slot]

    def graph(m):
        tile = 4.0 / grain[size]
        fine, spot, shade = node(m, "TextureCoordinate", u_tiling=tile, v_tiling=tile), node(m, "TextureCoordinate", coordinate_index=1), node(m, "VertexColor")
        slope = wire(fine, picture(m, "Grain", tex[f"T_Hands_{name}"], "NORMAL"))
        feed(times(m, slope, node(m, "Constant3Vector", constant=unreal.LinearColor(strength, strength, 1, 1))), "NORMAL")
        if slot == "Hands_Wood":
            colour = wire(fine, picture(m, "Colour", tex["T_Hands_Walnut_C"], "COLOR"))
            feed(wire(fine, picture(m, "Rough", tex["T_Hands_Walnut_R"], "MASKS")), "ROUGHNESS", "R")
        elif slot == "Hands_Mask":
            colour = wire(spot, picture(m, "Colour", tex["T_Hands_Masks_C"], "COLOR"))
            feed(node(m, "Constant", r=.36), "ROUGHNESS")
            feed(node(m, "Constant", r=.12), "METALLIC")
        else:
            colour = wire(spot, picture(m, "Colour", tex["T_Hands_Palette_C"], "COLOR"))
            other = wire(spot, picture(m, "Rough", tex["T_Hands_Palette_R"], "LINEAR_COLOR"))
            feed(other, "ROUGHNESS", "G")
            feed(other, "METALLIC", "B")
        # what lies at his cheek is in the shadow of his own head: without it the stock turned white under a lamp while he aimed
        far = wire(wire(wire(node(m, "PixelDepth"), node(m, "Subtract", const_b=10.0)), node(m, "Multiply", const_b=1 / 26)), node(m, "Saturate"))
        feed(wire(far, node(m, "LinearInterpolate", const_a=.06, const_b=.5), "Alpha"), "SPECULAR")
        seen = times(m, colour, shade)
        if slot == "Hands_Cloth":
            seen = borrowed(m, seen)
        if slot == "Hands_Hard":
            seen = times(m, seen, node(m, "VectorParameter", parameter_name="Tint", default_value=unreal.LinearColor(1, 1, 1, 1)))  # the buttons of his sleeves
        feed(times(m, seen, wire(far, node(m, "LinearInterpolate", const_a=.3, const_b=1.0), "Alpha")), "BASE_COLOR")
        usage(m, "SKELETAL_MESH", "INSTANCED_STATIC_MESHES")
    return graph


def glove(tex):
    """The gloves have pictures of their own: colour with the dark corners in it, seams and creases, roughness."""
    def graph(m):
        skin = picture(m, "Colour", tex["T_Hands_Glove_C"], "COLOR")
        much = node(m, "ScalarParameter", parameter_name="Worn", default_value=0.0)
        feed(worked(m, "float L = dot(Seen, float3(.3, .6, .1)); return lerp(Seen, Dye * (.35 + .65 * saturate(L / .045)), Much);", Seen=skin, Dye=coloured(m, "Dye"), Much=much), "BASE_COLOR")
        feed(picture(m, "Grain", tex["T_Hands_Glove_N"], "NORMAL"), "NORMAL")
        rough = wire(picture(m, "Rough", tex["T_Hands_Glove_R"], "MASKS"), node(m, "Max"), "", "R")
        feed(wire(node(m, "ScalarParameter", parameter_name="Cotton", default_value=0.0), rough, "B"), "ROUGHNESS")  # wool and cotton do not shine
        usage(m, "SKELETAL_MESH")
    return graph


def lamp(tex):
    """The fire behind the furnace mask, and the lantern of a sawhorse."""
    def graph(m):
        colour = wire(node(m, "TextureCoordinate", coordinate_index=1), picture(m, "Colour", tex["T_Hands_Palette_C"], "COLOR"))
        feed(wire(colour, node(m, "Multiply", const_b=.1)), "BASE_COLOR")
        feed(node(m, "Constant", r=.3), "ROUGHNESS")
        feed(times(m, colour, scalar(m, "Glow", 3.0)), "EMISSIVE_COLOR")
    return graph


def each(m, first, count=1):
    """Numbers that every copy has for itself, handed from the corners to the picture points. NRFx.cpp writes them: 0 1 2 colour, 3 how thick, 4 5 which picture on the sheet, 6 which of its colours."""
    if count == 3:
        a = node(m, "PerInstanceCustomData3Vector", data_index=first)
    else:
        a = node(m, "PerInstanceCustomData", data_index=first)
        for k in range(1, count):
            a = wire(node(m, "PerInstanceCustomData", data_index=first + k), wire(a, node(m, "AppendVector")), "B")
    return a


def handed(m, a):
    return wire(a, node(m, "VertexInterpolator"))


def sheet(m, first):
    """The place on a sheet of 4 x 4 pictures."""
    x = wire(each(m, first, 2), wire(node(m, "TextureCoordinate"), node(m, "Add")), "B")
    return handed(m, wire(x, node(m, "Multiply", const_b=.25)))


def either(m, tex, a, b):
    """Colour channel a of the puffs, or b where number 6 is 1."""
    p = wire(sheet(m, 4), picture(m, "Puffs", tex["T_FX_Puff_R"], "MASKS"))
    mix = wire(p, node(m, "LinearInterpolate"), "", a)
    wire(p, mix, "B", b)
    return wire(handed(m, each(m, 6)), mix, "Alpha")


def smoke(tex):
    """Smoke, dust, gas, breath and drops: lit by the lamps around it, soft where it goes into a wall."""
    def graph(m):
        put(m, blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT, translucency_lighting_mode=unreal.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL, two_sided=True)
        feed(handed(m, each(m, 0, 3)), "BASE_COLOR")
        feed(node(m, "Constant", r=1.0), "ROUGHNESS")
        much = times(m, either(m, tex, "R", "B"), handed(m, each(m, 3)))
        feed(wire(wire(much, node(m, "Saturate")), node(m, "DepthFade", fade_distance_default=14.0)), "OPACITY")
        usage(m, "INSTANCED_STATIC_MESHES")
    return graph


def light(tex):
    """Sparks, tracers, the star of a muzzle: they shine by themselves. Power brings the browser's numbers to the exposure of this game."""
    def graph(m):
        put(m, blend_mode=unreal.BlendMode.BLEND_ADDITIVE, shading_model=unreal.MaterialShadingModel.MSM_UNLIT, two_sided=True)
        colour = times(m, handed(m, each(m, 0, 3)), either(m, tex, "B", "G"))
        feed(times(m, times(m, colour, handed(m, each(m, 3))), scalar(m, "Power", .5)), "EMISSIVE_COLOR")
        usage(m, "INSTANCED_STATIC_MESHES")
    return graph


def mark(tex):
    """Bullet holes and stains: twice their colour times what is behind them. Half grey leaves the wall as it is, dark digs in, light is broken plaster. So a hole is as dark or bright as its wall."""
    def graph(m):
        put(m, blend_mode=unreal.BlendMode.BLEND_MODULATE, shading_model=unreal.MaterialShadingModel.MSM_UNLIT, two_sided=True, translucency_pass=unreal.MaterialTranslucencyPass.MTP_BEFORE_DOF, use_translucency_vertex_fog=False)
        feed(wire(wire(sheet(m, 0), picture(m, "Marks", tex["T_FX_Marks"], "LINEAR_COLOR")), node(m, "Multiply", const_b=2.0)), "EMISSIVE_COLOR")
        usage(m, "INSTANCED_STATIC_MESHES")
    return graph


def plain(colour, rough, metal):
    """One colour; None: each copy has its own."""
    def graph(m):
        feed(node(m, "Constant3Vector", constant=unreal.LinearColor(*colour, 1)) if colour else handed(m, each(m, 0, 3)), "BASE_COLOR")
        feed(node(m, "Constant", r=rough), "ROUGHNESS")
        feed(node(m, "Constant", r=metal), "METALLIC")
        usage(m, "INSTANCED_STATIC_MESHES")
    return graph


MIRROR = """
if (Side > 0.5) { float D = length(Uv * 2.0 - 1.0); return lerp(lerp(Cabin * float3(0.2, 0.25, 0.35), Shot.rgb * Gain, Live), float3(0.01, 0.01, 0.012), smoothstep(0.90, 0.97, D)); }
float2 P = abs(Uv * 2.0 - 1.0);
float2 Q = P / float2(0.88, 0.80);
float Pane = 1.0 - smoothstep(0.92, 1.0, pow(pow(Q.x, 5.0) + pow(Q.y, 4.0), 0.22));
Pane *= smoothstep(0.018, 0.032, P.x);
float3 Dark = Cabin * float3(1.0, 0.82, 0.6);
return lerp(Dark, lerp(Cabin * float3(0.2, 0.25, 0.35), Shot.rgb * Gain, Live), Pane);"""  # the back window of the car stands in the glass, in two halves, and the dark inside of the car round it
OVAL = "float2 P = abs(Uv * 2.0 - 1.0); if (Side > 0.5) return dot(P, P) < 1.0 ? 1.0 : 0.0; return pow(P.x, 3.636) + pow(P.y, 2.857) < 1.0 ? 1.0 : 0.0;"  # the outline of the plate in Art/kit/vehicles.py


def mirror(tex):
    """The mirror in the car (NRHandsMirror.cpp gives it its picture)."""
    def graph(m):
        put(m, blend_mode=unreal.BlendMode.BLEND_MASKED, shading_model=unreal.MaterialShadingModel.MSM_UNLIT, two_sided=True)

        def box(body, kind, **come):
            ins = []
            for n in come:
                i = unreal.CustomInput()
                i.set_editor_property("input_name", n)
                ins.append(i)
            x = node(m, "Custom", code=body, inputs=ins, output_type=getattr(unreal.CustomMaterialOutputType, "CMOT_" + kind))
            for n, a in come.items():
                wire(a, x, n)
            return x

        uv = node(m, "TextureCoordinate")
        side = scalar(m, "Side", 0.0)  # 1: the round one at the door, which shows the outer part of the same look back
        turned = box("return Side > 0.5 ? float2(1.0 - (0.02 + 0.287 * Uv.x), Uv.y) : float2(1.0 - Uv.x, Uv.y);", "FLOAT2", Uv=uv, Side=side)  # a mirror: his right stays on the right
        shot = node(m, "TextureSampleParameter2D", parameter_name="Shot", sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR, texture=tex["T_Hands_Palette_R"])
        wire(turned, shot, "UVs")
        feed(box(MIRROR, "FLOAT3", Side=side, Uv=uv, Shot=shot, Cabin=scalar(m, "Cabin", .012), Live=scalar(m, "Live", 0.0), Gain=scalar(m, "Gain", 1.0)), "EMISSIVE_COLOR")
        feed(box(OVAL, "FLOAT1", Uv=uv, Side=side), "OPACITY_MASK")
    return graph


def materials(tex, grain):
    todo = {slot: lambda slot=slot: solid(slot, tex, grain) for slot in GRAIN}
    todo.update(Hands_Mirror=lambda: mirror(tex), Hands_Glove=lambda: glove(tex), Hands_Glow=lambda: lamp(tex), FX_Smoke=lambda: smoke(tex), FX_Light=lambda: light(tex), FX_Mark=lambda: mark(tex), FX_Brass=lambda: plain((.55, .33, .10), .28, 1.0), FX_Hull=lambda: plain((.30, .02, .015), .5, 0.0),
                FX_Cord=lambda: plain((.010, .010, .011), .62, 0.0), FX_Chip=lambda: plain(None, .8, 0.0), FX_Shard=lambda: plain((.40, .52, .50), .08, .4))
    out, wrong = {}, []
    for name, graph in todo.items():
        try:
            m = art.asset("M_" + name, HOME, unreal.Material, unreal.MaterialFactoryNew())
            recipe = RECIPE + (" " + hashlib.md5(("3" + MIRROR + OVAL).encode()).hexdigest() if name == "Hands_Mirror" else " " + hashlib.md5("".join(inspect.getsource(f) for f in (solid, glove, borrowed, worked, coloured)).encode()).hexdigest() if name == "Hands_Glove" or name in GRAIN else "")  # a changed recipe is cooked again
            if not art.signed(m, recipe):
                MEL.delete_all_material_expressions(m)
                graph()(m)
                MEL.recompile_material(m)
                art.sign(m, recipe)
            out[name] = m
        except Exception as e:
            wrong.append(f"{name} ({e})")
    tally("hands_materials", len(todo), wrong)
    return {**out, **{slot: out[name] for slot, name in SLOTS.items() if name in out}}


# ---------------------------------------------------------------- models
def models(man, mats):
    flat = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)

    def finish(m):
        name = str(m.get_name())
        flat.remove_lods(m)
        art.EAL.set_metadata_tag(m, "NRShade", "yes" if flat.has_vertex_colors(m) else "no")  # asked before the simpler versions are made: with them has_vertex_colors stops Unreal 5.8 when the full one is all white
        s = flat.get_lod_build_settings(m, 0)  # the grain repeats up to 110 times along a sleeve: the usual rounding of the picture frame would show as steps
        flat.set_lod_build_settings(m, 0, put(s, use_full_precision_u_vs=True, generate_lightmap_u_vs=False))
        if man[name]["kind"] in FAR and man[name]["tris"] > 1500:
            steps = [unreal.StaticMeshReductionSettings(percent_triangles=p, screen_size=z) for p, z in ((1.0, 1.0), (.4, .22), (.12, .07))]
            flat.set_lods(m, unreal.StaticMeshReductionOptions(auto_compute_lod_screen_size=False, reduction_settings=steps))
    o = art.fbx(False, collision=False)
    put(o.get_editor_property("static_mesh_import_data"), vertex_color_import_option=unreal.VertexColorImportOption.REPLACE)
    here = {n: m for n, m in man.items() if m["kind"] != "arms"}
    for n in here:
        old = art.load(f"{HOME}/{n}")
        if old and not art.EAL.get_metadata_tag(old, "NRShade"):  # came in before that question was asked: once more
            art.EAL.set_metadata_tag(old, "NRSource", "")
    out = art.family("models", [os.path.join(HERE, n + ".fbx") for n in here], HOME, options=o, finish=finish, kind=unreal.StaticMesh)
    art.fitted(out, here, mats)
    poor = [n for n, a in out.items() if here[n]["kind"] != "fx" and ((n not in BARE and here[n]["kind"] != "gadget" and str(art.EAL.get_metadata_tag(a, "NRShade")) != "yes") or flat.get_num_uv_channels(a, 0) < 2)]
    tally("hands_two_picture_frames_and_shade", len(out), poor)


def arms(facts, mats):
    """38 bones side by side on one root. No moves in the file: the code bends them (NRHandsRig.h)."""
    def finish(m):
        kind = unreal.SkeletalMeshEditorSubsystem
        kind.set_lod_build_settings(m, 0, put(kind.get_lod_build_settings(m, 0), use_full_precision_u_vs=True))
    o = put(art.fbx(True), import_animations=False)
    put(o.get_editor_property("skeletal_mesh_import_data"), vertex_color_import_option=unreal.VertexColorImportOption.REPLACE)
    a = art.bring_in(os.path.join(HERE, "SK_Arms.fbx"), HOME, o, finish)
    if not isinstance(a, unreal.SkeletalMesh):
        raise RuntimeError(f"came in as {type(a).__name__}")
    missing = []
    art.dress(a, mats, "materials", missing)
    skeleton = a.get_editor_property("skeleton")
    if skeleton:
        art.EAL.save_loaded_asset(skeleton, True)
    box = a.get_imported_bounds()
    off = art.misplaced(facts, box.origin - box.box_extent, box.origin + box.box_extent, 5)
    check("hands_arms", not missing and not off, "; ".join(missing + ([off] if off else [])) or f"{len(facts['bones'])} bones")


def build():
    with open(os.path.join(HERE, "manifest.json"), encoding="utf-8") as f:
        man = json.load(f)
    tex = mine(pictures)
    mats = mine(materials, tex, man["grain"])
    mine(models, man["meshes"], mats)
    art.step("hands_arms", arms, man["meshes"]["SK_Arms"], mats)
