"""Everybody but the player: figures in three steps of detail, masks, what the police wear, what people hold, and their colours. From Art/unreal/people into /Game/NickelRain/People.
Source/NickelRain/Game/NRPeople.cpp loads all of it by name and bends the bones itself, so no moves come in. Made by Art/unreal/people/make_people.py.
Called by nr_game.py. Safe to run again: only what changed comes in anew."""
import glob
import json
import os
import unreal
import nr_assets as art
from nr_assets import GAME, MEL, ROOT, check, feed, node, picture, put, scalar, tally, times, wire

HERE = os.path.join(ROOT, "Art", "unreal", "people")
HOME = f"{GAME}/People"
RECIPE = "1"  # change it when a material below changes
FIRST = "SK_P_Officer"  # its bones are those of all
TWILL = .045  # metres of cloth on one picture of the weave


def mine(work, *args):
    """The helpers of nr_assets report under names of their own; here those names get the people in front."""
    before = art.report["checks"]
    now = art.report["checks"] = {}
    try:
        return work(*args)
    finally:
        art.report["checks"] = before
        before.update({k if k.startswith("people_") else "people_" + k: v for k, v in now.items()})


# ---------------------------------------------------------------- pictures and materials
def pictures():
    kind, still = unreal.TextureCompressionSettings, unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS

    def finish(t):
        name = str(t.get_name())
        if name in ("T_People_C", "T_People_R"):  # the palette, one square for each colour: neither squeezed nor blended
            put(t, compression_settings=kind.TC_EDITOR_ICON, filter=unreal.TextureFilter.TF_NEAREST, mip_gen_settings=still, srgb=name.endswith("_C"))
        elif name.endswith("_N"):  # made with green pointing up; Unreal expects it pointing down
            put(t, srgb=False, compression_settings=kind.TC_NORMALMAP, flip_green_channel=True)
    files = sorted(glob.glob(os.path.join(HERE, "T_*.png")) + glob.glob(os.path.join(HERE, "T_*.jpg")))
    return art.family("pictures", files, HOME, finish=finish, kind=unreal.Texture2D)


def usage(m, *names):
    for n in names:
        MEL.set_material_usage(m, getattr(unreal.MaterialUsage, "MATUSAGE_" + n))


def people(m, tex):
    """The second picture frame says which column of the palette, the parameter Row which person's colours. The game writes Row: (1, height in the palette)."""
    row = wire(node(m, "VectorParameter", parameter_name="Row", default_value=unreal.LinearColor(1, .5 / 128, 0, 0)), node(m, "ComponentMask", r=True, g=True, b=False, a=False))
    spot = times(m, node(m, "TextureCoordinate", coordinate_index=1), row)
    feed(wire(spot, picture(m, "Colour", tex["T_People_C"], "COLOR")), "BASE_COLOR")
    other = wire(spot, picture(m, "Rough", tex["T_People_R"], "LINEAR_COLOR"))  # R roughness, G metal, B cloth
    feed(times(m, other, scalar(m, "Wet", .86), "R"), "ROUGHNESS")  # everybody has been out in the rain
    feed(other, "METALLIC", "G")
    weave = wire(node(m, "Constant3Vector", constant=unreal.LinearColor(0, 0, 1, 1)), node(m, "LinearInterpolate"))
    wire(wire(node(m, "TextureCoordinate", u_tiling=1 / TWILL, v_tiling=1 / TWILL), picture(m, "Weave", tex["T_People_Twill_N"], "NORMAL")), weave, "B")
    feed(wire(other, weave, "Alpha", "B"), "NORMAL")
    usage(m, "SKELETAL_MESH")


def mask(m, tex):
    """Painted papier mache under varnish."""
    feed(picture(m, "Colour", tex["T_People_Masks_C"], "COLOR"), "BASE_COLOR")
    feed(node(m, "Constant", r=.36), "ROUGHNESS")
    feed(node(m, "Constant", r=.12), "METALLIC")


def bulb(m, tex):
    """The glass of a torch that is lit."""
    warm = node(m, "Constant3Vector", constant=unreal.LinearColor(1, .82, .55, 1))
    feed(warm, "BASE_COLOR")
    feed(node(m, "Constant", r=.2), "ROUGHNESS")
    feed(times(m, warm, scalar(m, "Glow", 6.0)), "EMISSIVE_COLOR")


def shade(m, tex):
    """The dark spot below a person, soft towards its edge: u (1 - u) v (1 - v)."""
    put(m, blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT, shading_model=unreal.MaterialShadingModel.MSM_UNLIT)

    def hill(**which):
        a = wire(node(m, "TextureCoordinate"), node(m, "ComponentMask", **{**dict(r=False, g=False, b=False, a=False), **which}))
        return times(m, a, wire(a, node(m, "OneMinus")))
    feed(node(m, "Constant", r=0.0), "EMISSIVE_COLOR")
    round_ = wire(wire(times(m, hill(r=True), hill(g=True)), node(m, "Multiply", const_b=16.0)), node(m, "Power", const_exponent=1.6))
    feed(times(m, round_, scalar(m, "Dark", .55)), "OPACITY")
    usage(m, "INSTANCED_STATIC_MESHES")


def materials(tex):
    todo, out, wrong = {"M_People": people, "M_Mask": mask, "M_Bulb": bulb, "M_PeopleShade": shade}, {}, []
    for name, graph in todo.items():
        try:
            m = art.asset(name, HOME, unreal.Material, unreal.MaterialFactoryNew())
            if not art.signed(m, RECIPE):
                MEL.delete_all_material_expressions(m)
                graph(m, tex)
                MEL.recompile_material(m)
                art.sign(m, RECIPE)
            out[name] = m
        except Exception as e:
            wrong.append(f"{name} ({e})")
    tally("people_materials_made", len(todo), wrong)
    return out


# ---------------------------------------------------------------- models
def pieces(man, mats):
    here = {n: m for n, m in man.items() if not m["rigged"]}
    out = art.family("pieces", [os.path.join(HERE, n + ".fbx") for n in here], HOME, options=art.fbx(False, collision=False), kind=unreal.StaticMesh)
    art.fitted(out, here, mats)


def figures(man, mats):
    """All share the bones of the first. No moves in the files: the code bends them (NRPeopleBody.h)."""
    names = sorted((n for n, m in man.items() if m["rigged"]), key=lambda n: (n != FIRST, n))
    kind, skeleton, wrong, missing, dressed = unreal.SkeletalMeshEditorSubsystem, None, [], [], 0

    def finish(m):
        if isinstance(m, unreal.SkeletalMesh):  # the weave repeats many times along a sleeve: the usual rounding of the picture frame would show as steps
            kind.set_lod_build_settings(m, 0, put(kind.get_lod_build_settings(m, 0), use_full_precision_u_vs=True))
    for n in names:
        try:
            if n != FIRST and not skeleton:
                raise RuntimeError(f"needs the bones of {FIRST}")
            a = art.bring_in(os.path.join(HERE, n + ".fbx"), HOME, put(art.fbx(True, skeleton), import_animations=False), finish)
            if not isinstance(a, unreal.SkeletalMesh):
                raise RuntimeError(f"came in as {type(a).__name__}")
            have = a.get_editor_property("skeleton")
            if n == FIRST:
                skeleton = have
            elif not have or have.get_path_name() != skeleton.get_path_name():
                wrong.append(f"{n} has bones of its own")
            art.dress(a, mats, "materials", missing)
            dressed += 1
            b = a.get_imported_bounds()
            off = art.misplaced(man[n], b.origin - b.box_extent, b.origin + b.box_extent, 5)
            if off:
                wrong.append(f"{n} {off}")
        except Exception as e:
            wrong.append(f"{n} ({e})")
    if skeleton:
        art.EAL.save_loaded_asset(skeleton, True)
    tally("people_figures", len(names), wrong)
    check("people_figures_dressed", dressed == len(names) and not missing, "; ".join([f"{dressed} of {len(names)}"] + missing))


def build():
    with open(os.path.join(HERE, "manifest.json"), encoding="utf-8") as f:
        man = json.load(f)["meshes"]
    tex = mine(pictures)
    mats = mine(materials, tex)
    mine(pieces, man, mats)
    art.step("people_figures", figures, man, mats)
