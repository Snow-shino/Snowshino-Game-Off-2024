# Ink ground-slam assets (Taylor, 2026-12-05). Safe to re-run: textures are reimported, the material rebuilt.
# Needs the editor built with ANoirInkSlamEffect. Run in a fresh editor:
#   UnrealEditor.exe GameOff24.uproject -userdir=<own dir> -nosound -ExecCmds="py <path>/Tools/Setup/noir_slam_fx_setup.py"
# Creates in /Game/Niagra/InkSlam/:
#   T_FX_InkSplat_01..04, T_FX_InkRing, T_FX_InkDrop  signed-distance textures from AssetArtwork/FX/InkSlam
#                                                     (made by Tools/Art/gen_ink_fx.py)
#   M_FX_Ink      unlit masked two-sided: visible where Tex > Edge; Tex in [Edge, Edge+OutlineWidth] = OutlineColor,
#                 above = FillColor. Params: Tex, Edge, OutlineWidth, FillColor, OutlineColor.
#   NS_InkSlam    (only if MAKE_NIAGARA) a copy of NS_GroundSlam; ANoirInkSlamEffect spawns it and pushes the green
#                 into User.Color / User.InkColor if the system exposes one.
# Log: <saved>/ClaudeScripts/slam_fx_setup_out.txt
import os
import traceback
import unreal

# False (2026-12-05): NS_GroundSlam is template emitters with the default soft white sprite/ribbon materials and no
# user parameters; on top of the ink it read as grey dots and white light beams, not vector ink.
MAKE_NIAGARA = False
FOLDER = "/Game/Niagra/InkSlam"
SRC = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "AssetArtwork", "FX", "InkSlam")
TEXTURES = ["T_FX_InkSplat_01", "T_FX_InkSplat_02", "T_FX_InkSplat_03", "T_FX_InkSplat_04", "T_FX_InkRing", "T_FX_InkDrop"]

OUT = os.path.join(unreal.Paths.project_saved_dir(), "ClaudeScripts")
os.makedirs(OUT, exist_ok=True)
LOG = []
eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()


def p(*a):
    s = " ".join(str(x) for x in a)
    LOG.append(s)
    unreal.log("NOIR_SLAM_FX: " + s)
    with open(os.path.join(OUT, "slam_fx_setup_out.txt"), "w") as f:
        f.write("\n".join(LOG))


def import_textures():
    tasks = []
    for name in TEXTURES:
        t = unreal.AssetImportTask()
        t.filename = os.path.join(SRC, name + ".png")
        t.destination_path = FOLDER
        t.destination_name = name
        t.replace_existing = True
        t.automated = True
        t.save = False
        tasks.append(t)
    tools.import_asset_tasks(tasks)
    for name in TEXTURES:
        tex = eal.load_asset(FOLDER + "/" + name)
        if not tex:
            p("IMPORT FAILED", name)
            continue
        tex.set_editor_property("srgb", False)
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_GRAYSCALE)
        tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_EFFECTS)
        tex.set_editor_property("never_stream", True)
        eal.save_loaded_asset(tex, False)
        p("texture", name, tex.blueprint_get_size_x(), "x", tex.blueprint_get_size_y())


def expr(mat, cls, x, y):
    return mel.create_material_expression(mat, cls, x, y)


def build_material():
    path = FOLDER + "/M_FX_Ink"
    mat = eal.load_asset(path) if eal.does_asset_exist(path) else None
    if not mat:
        mat = tools.create_asset("M_FX_Ink", FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    mel.delete_all_material_expressions(mat)
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("two_sided", True)
    mat.set_editor_property("opacity_mask_clip_value", 0.5)

    tex = expr(mat, unreal.MaterialExpressionTextureSampleParameter2D, -900, 0)
    tex.set_editor_property("parameter_name", "Tex")
    tex.set_editor_property("texture", eal.load_asset(FOLDER + "/T_FX_InkSplat_01"))
    tex.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_GRAYSCALE)

    edge = expr(mat, unreal.MaterialExpressionScalarParameter, -900, 250)
    edge.set_editor_property("parameter_name", "Edge")
    edge.set_editor_property("default_value", 0.5)
    width = expr(mat, unreal.MaterialExpressionScalarParameter, -900, 350)
    width.set_editor_property("parameter_name", "OutlineWidth")
    width.set_editor_property("default_value", 0.07)
    fill = expr(mat, unreal.MaterialExpressionVectorParameter, -400, -300)
    fill.set_editor_property("parameter_name", "FillColor")
    fill.set_editor_property("default_value", unreal.LinearColor(0.02, 0.85, 0.22, 1))
    outline = expr(mat, unreal.MaterialExpressionVectorParameter, -400, -450)
    outline.set_editor_property("parameter_name", "OutlineColor")
    outline.set_editor_property("default_value", unreal.LinearColor(0, 0, 0, 1))

    # d = Tex - Edge ; mask = d + 0.5
    d = expr(mat, unreal.MaterialExpressionSubtract, -600, 100)
    mel.connect_material_expressions(tex, "R", d, "A")
    mel.connect_material_expressions(edge, "", d, "B")
    mask = expr(mat, unreal.MaterialExpressionAdd, -400, 150)
    mask.set_editor_property("const_b", 0.5)
    mel.connect_material_expressions(d, "", mask, "A")
    mel.connect_material_property(mask, "", unreal.MaterialProperty.MP_OPACITY_MASK)

    # fill alpha = saturate((d - OutlineWidth) * 1000)
    d2 = expr(mat, unreal.MaterialExpressionSubtract, -400, 300)
    mel.connect_material_expressions(d, "", d2, "A")
    mel.connect_material_expressions(width, "", d2, "B")
    sharp = expr(mat, unreal.MaterialExpressionMultiply, -250, 300)
    sharp.set_editor_property("const_b", 1000.0)
    mel.connect_material_expressions(d2, "", sharp, "A")
    sat = expr(mat, unreal.MaterialExpressionSaturate, -120, 300)
    mel.connect_material_expressions(sharp, "", sat, "")
    lerp = expr(mat, unreal.MaterialExpressionLinearInterpolate, -50, -200)
    mel.connect_material_expressions(outline, "", lerp, "A")
    mel.connect_material_expressions(fill, "", lerp, "B")
    mel.connect_material_expressions(sat, "", lerp, "Alpha")
    mel.connect_material_property(lerp, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    mel.recompile_material(mat)
    eal.save_loaded_asset(mat, False)
    p("material", path, "expressions", mel.get_num_material_expressions(mat))


def make_niagara():
    src = "/Game/Niagra/NS_GroundSlam"
    dst = FOLDER + "/NS_InkSlam"
    if not eal.does_asset_exist(src):
        p("no", src, "- skipping Niagara")
        return
    if not eal.does_asset_exist(dst):
        eal.duplicate_asset(src, dst)
    ns = eal.load_asset(dst)
    p("niagara", dst, ns)
    try:
        params = ns.get_editor_property("exposed_parameters")
        p("niagara user params:", params)
    except Exception as e:
        p("niagara params not readable from Python:", e)
    eal.save_loaded_asset(ns, False)


try:
    if not eal.does_directory_exist(FOLDER):
        eal.make_directory(FOLDER)
    import_textures()
    build_material()
    if MAKE_NIAGARA:
        make_niagara()
    p("DONE")
except Exception:
    p("EXCEPTION", traceback.format_exc())
