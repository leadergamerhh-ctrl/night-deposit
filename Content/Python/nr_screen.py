"""The screen: two pictures and three materials in /Game/NickelRain/Screen. Called by nr_game.py; safe to run again.
M_Opening: the first shot, wall, sign, puddle and nickel. M_Mood: what he feels, over the finished picture. M_Print: photos on the board and in the newspaper.
The shader texts are Art/unreal/screen/opening.hlsl and moods.hlsl; Source/NickelRain/Game/NRScreen.cpp sets the numbers. The letters are plain files in Content/Slate/Fonts and need no import."""
import glob
import hashlib
import os
import unreal
import nr_assets as art
from nr_assets import GAME, MEL, ROOT, family, feed, node, put, scalar, wire

HERE = os.path.join(ROOT, "Art", "unreal", "screen")
FOLDER = f"{GAME}/Screen"
FONTS = ("BarlowCondensed-Medium", "BarlowCondensed-SemiBold", "BarlowCondensed-Bold", "Limelight-Regular", "OldStandardTT-Regular", "OldStandardTT-Bold", "OldStandardTT-Italic")

# How the picture behind is read. After the tone curve it holds values as they look on the screen; moods.hlsl counts with light.
LOOK = """float3 Look(float2 uv)
{
	uv = clamp(float2(uv.x, 1.0 - uv.y), 0.001, 0.999);
	return pow(max(SceneTextureLookup(ViewportUVToSceneTextureUV(uv, 14), 14, true).rgb, 0.0), float3(2.2, 2.2, 2.2));
}
"""
PRINT = """float3 c = Shot.rgb;
float l = pow(max(dot(c, float3(0.3, 0.59, 0.11)), 0.0), 0.8) * 1.15;
return lerp(c, float3(0.030, 0.026, 0.020) + float3(0.74, 0.69, 0.56) * saturate(l), Grey);"""


def text(name):
    with open(os.path.join(HERE, name), encoding="utf-8") as f:
        return f.read()


def code(m, name, body, **come):
    """A box with shader code. Everything in `come` goes into the input of the same name; a pair is (node, its output)."""
    ins = []
    for n in come:
        i = unreal.CustomInput()
        i.set_editor_property("input_name", n)
        ins.append(i)
    x = node(m, "Custom", code=body, inputs=ins, description=name, output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    for n, a in come.items():
        a, out = a if isinstance(a, tuple) else (a, "")
        wire(a, x, n, out)
    return x


def numbers(m, **start):
    return {n: scalar(m, n, v) for n, v in start.items()}


OPENING = "struct FShot\n{\n%s\n};\nFShot S;\nreturn S.Main(Sign, SignSampler, Coin, CoinSampler, Uv, Clock, On, Hit, Shape, Calm, Zoom, Soft, float4(At, AtW), Spin, Fine);"
MOOD = "struct FMood\n{\n%s%s\n};\nFMood S;\nreturn S.Main(GetViewportUV(Parameters), Clock, Shape, Hurt, Noir, Focus, Mask, Wet, Rush, Grain);"


def opening(m, tex):
    put(m, material_domain=unreal.MaterialDomain.MD_UI, blend_mode=unreal.BlendMode.BLEND_OPAQUE)
    flat = lambda n: node(m, "TextureObjectParameter", parameter_name=n, texture=tex["T_" + n], sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    at = node(m, "VectorParameter", parameter_name="At", default_value=unreal.LinearColor(0, 0, 0, 0))
    spin = node(m, "VectorParameter", parameter_name="Spin", default_value=unreal.LinearColor(0, 0, 0, 0))
    feed(code(m, "Opening", OPENING % text("opening.hlsl"), Sign=flat("Sign"), Coin=flat("Coin"), Uv=node(m, "TextureCoordinate"), At=at, AtW=(at, "A"), Spin=spin,
              **numbers(m, Clock=0.0, On=1.0, Hit=9.0, Shape=1.7778, Calm=1.0, Zoom=0.0, Soft=0.9, Fine=0.0009)), "EMISSIVE_COLOR")


def mood(m, tex):
    put(m, material_domain=unreal.MaterialDomain.MD_POST_PROCESS, blendable_location=unreal.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)
    behind = node(m, "SceneTexture", scene_texture_id=unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0)  # tells Unreal that the code reads the picture
    feed(code(m, "Mood", MOOD % (LOOK, text("moods.hlsl")), Behind=behind, Clock=node(m, "Time"),
              **numbers(m, Shape=1.7778, Hurt=0.0, Noir=0.0, Focus=0.0, Mask=0.0, Wet=0.0, Rush=0.0, Grain=1.0)), "EMISSIVE_COLOR")


def photo(m, tex):
    put(m, material_domain=unreal.MaterialDomain.MD_UI, blend_mode=unreal.BlendMode.BLEND_OPAQUE)
    shot = node(m, "TextureSampleParameter2D", parameter_name="Shot", sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)  # the engine's own picture until the game puts its photo in
    feed(code(m, "Print", PRINT, Shot=shot, Grey=scalar(m, "Grey", 0.0)), "EMISSIVE_COLOR")


def pinned(m, tex):
    """What hangs on the pin board in the garage: the same drawing as on the page, lit by the lamps there."""
    put(m, material_domain=unreal.MaterialDomain.MD_SURFACE, blend_mode=unreal.BlendMode.BLEND_OPAQUE)
    shot = node(m, "TextureSampleParameter2D", parameter_name="Shot", sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    dim = node(m, "Multiply", const_b=.7)  # the lamp over the table stands close
    unreal.MaterialEditingLibrary.connect_material_expressions(shot, "RGB", dim, "A")
    feed(dim, "BASE_COLOR")
    feed(node(m, "Constant", r=.82), "ROUGHNESS")
    feed(node(m, "Constant", r=.25), "SPECULAR")


def make(name, graph, tex):
    with open(__file__, "rb") as f:
        mark = hashlib.md5((f.read().decode("utf-8") + text("opening.hlsl") + text("moods.hlsl")).replace("\r", "").encode()).hexdigest()
    m = art.asset(name, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    if not m:
        raise RuntimeError("Unreal could not make it")
    if not art.signed(m, mark):
        MEL.delete_all_material_expressions(m)
        graph(m, tex)
        MEL.recompile_material(m)
        art.sign(m, mark)
    return m


def build():
    def plain(t):  # numbers, not colours
        put(t, srgb=False, compression_settings=unreal.TextureCompressionSettings.TC_BC7, never_stream=True, address_x=unreal.TextureAddress.TA_CLAMP, address_y=unreal.TextureAddress.TA_CLAMP)

    tex = family("screen_pictures", [os.path.join(HERE, f"T_{n}.png") for n in ("Coin", "Sign")], FOLDER, finish=plain, kind=unreal.Texture2D)
    wrong = []
    for name, graph in (("M_Opening", opening), ("M_Mood", mood), ("M_Print", photo), ("M_Pinned", pinned)):
        try:
            make(name, graph, tex)
        except Exception as e:
            wrong.append(f"{name} ({type(e).__name__}: {e})")
    art.tally("screen_materials", 4, wrong)
    there = [os.path.basename(f)[:-4] for f in glob.glob(os.path.join(ROOT, "Content", "Slate", "Fonts", "*.ttf"))]
    art.tally("screen_letters", len(FONTS), [f for f in FONTS if f not in there])
