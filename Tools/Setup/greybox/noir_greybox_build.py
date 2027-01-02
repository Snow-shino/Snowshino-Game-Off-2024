# Builds the purgatory greybox maps from Tools/Setup/greybox/greybox_levels.py (2026-12-05, Claude).
# Docs/Features/greybox-levels.md.
#   UnrealEditor.exe GameOff24.uproject -userdir=<own dir> -ExecCmds="py <repo>/Tools/Setup/greybox/noir_greybox_build.py L_2-0 L_3-0"
# (no level ids = all of them). Needs the C++ systems + cases loaded (build first, fresh editor).
#
# Per level:
#   - creates /Game/Levels/<folder>/<level> the first time by saving L_0-1 under the new name and deleting everything
#     but its sky, lights, fog and the B&W post process volume (so the look matches the real levels);
#   - deletes the actors an earlier build placed (tag NoirGreybox) and places them again: boxes (engine cube,
#     scaled), art cards, BP_NoirEnemy, BP_CardPickup, BP_NoirClue, BP_NoirFinishLine, the PlayerStart.
#     Anything Taylor adds by hand (no NoirGreybox tag) survives a rebuild;
#   - World Settings: NoirGameMode, kill Z;
#   - writes the case (DA_Case_<level>) with the suspects bound to the placed enemies' actor names, and the clues.
# Materials: /Game/Levels/Greybox/M_Greybox (colour + 1 m / 4 m world grid) and one MI_GB_<kind> per box kind.
# Writes <saved>/ClaudeScripts/greybox_build.txt and quits the editor.
import os
import sys
import traceback
import unreal

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import greybox_layout  # noqa: E402
import greybox_levels  # noqa: E402

OUT = os.path.join(unreal.Paths.project_saved_dir(), "ClaudeScripts")
os.makedirs(OUT, exist_ok=True)
LOG = []
TAG = "NoirGreybox"
TEMPLATE_MAP = "/Game/Levels/Ch0/L_0-1"
MAT_DIR = "/Game/Levels/Greybox"
CASE_DIR = "/Game/BPS/Cases"
CLUE_DIR = "/Game/BPS/Clues"
CUBE = "/Engine/BasicShapes/Cube"
CARDS = {
    "Revolver": "/Game/BPS/Player/Cards/DA_Card_Revolver",
    "Switchblade": "/Game/BPS/Player/Cards/DA_Card_Switchblade",
    "BrassKnuckles": "/Game/BPS/Player/Cards/DA_Card_BrassKnuckles",
    "TommyGun": "/Game/BPS/Player/Cards/DA_Card_TommyGun",
}
# Actor classes kept from the template map (the environment); everything else is removed once.
KEEP_CLASSES = ("WorldSettings", "DirectionalLight", "SkyLight", "SkyAtmosphere", "ExponentialHeightFog",
                "PostProcessVolume", "VolumetricCloud", "SphereReflectionCapture", "BoxReflectionCapture",
                "LevelBounds", "Brush", "WorldDataLayers", "WorldPartitionMiniMap", "AbstractNavData",
                "GameplayDebuggerPlayerManager", "ChaosDebugDrawActor")
# Box kind -> (linear colour, custom depth stencil or 0). Stencil 1..2 keeps the true colour through the
# B&W cel post process (Docs/BW_CEL_POSTPROCESS.md): wall-run walls read red, fire reads orange. Those kinds use
# the UNLIT parent: a lit wall facing the sun came out white (the cel pass takes max(base colour, lit scene)).
UNLIT_KINDS = ("wallrun", "fire", "finish")
LOOK = {
    "floor": ((0.10, 0.10, 0.10), 0),
    "wall": ((0.32, 0.32, 0.32), 0),
    "wallrun": ((0.55, 0.04, 0.03), 2),
    "cover": ((0.22, 0.22, 0.22), 0),
    "ledge": ((0.16, 0.16, 0.20), 0),
    "beam": ((0.55, 0.42, 0.08), 0),
    "art": ((0.75, 0.75, 0.75), 0),
    "water": ((0.01, 0.02, 0.04), 0),
    "fire": ((0.35, 0.07, 0.01), 1),
    "finish": ((0.1, 0.6, 0.15), 1),
}
GRID_HLSL = """
float3 g1 = abs(frac(WP / 100.0 + 0.5) - 0.5) * 100.0;
float3 g4 = abs(frac(WP / 400.0 + 0.5) - 0.5) * 400.0;
float3 m = saturate(1.0 - abs(N) * 1.5);
float l1 = max(max((g1.x < 1.5) * m.x, (g1.y < 1.5) * m.y), (g1.z < 1.5) * m.z);
float l4 = max(max((g4.x < 4.0) * m.x, (g4.y < 4.0) * m.y), (g4.z < 4.0) * m.z);
return C * (1.0 - 0.18 * l1 - 0.35 * l4);
"""

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)


def p(*a):
    s = " ".join(str(x) for x in a)
    LOG.append(s)
    unreal.log("NOIR_GREYBOX: " + s)
    with open(os.path.join(OUT, "greybox_build.txt"), "w") as f:
        f.write("\n".join(LOG))


def V(xyz, scale=100.0):
    """Layout metres (Y = left) -> Unreal cm (Y = right)."""
    return unreal.Vector(xyz[0] * scale, -xyz[1] * scale, xyz[2] * scale)


def R(yaw):
    return unreal.Rotator(roll=0.0, pitch=0.0, yaw=-yaw)


def lc(rgb):
    c = unreal.LinearColor()
    c.r, c.g, c.b, c.a = rgb[0], rgb[1], rgb[2], 1.0
    return c


# ------------------------------------------------------------------------------------------- materials
def make_base(name, unlit):
    base_path = MAT_DIR + "/" + name
    if eal.does_asset_exist(base_path):
        return eal.load_asset(base_path)
    if True:
        base = tools.create_asset(name, MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
        if unlit:
            base.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
        col = mel.create_material_expression(base, unreal.MaterialExpressionVectorParameter, -700, -100)
        col.set_editor_property("parameter_name", "Color")
        col.set_editor_property("default_value", lc((0.3, 0.3, 0.3)))
        wp = mel.create_material_expression(base, unreal.MaterialExpressionWorldPosition, -700, 100)
        nrm = mel.create_material_expression(base, unreal.MaterialExpressionVertexNormalWS, -700, 250)
        cus = mel.create_material_expression(base, unreal.MaterialExpressionCustom, -350, 0)
        cus.set_editor_property("code", GRID_HLSL)
        cus.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
        cus.set_editor_property("description", "Greybox grid")
        inputs = []
        for n in ("C", "WP", "N"):
            ci = unreal.CustomInput()
            ci.set_editor_property("input_name", n)
            inputs.append(ci)
        cus.set_editor_property("inputs", inputs)
        mel.connect_material_expressions(col, "", cus, "C")
        mel.connect_material_expressions(wp, "", cus, "WP")
        mel.connect_material_expressions(nrm, "", cus, "N")
        if unlit:
            mel.connect_material_property(cus, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        else:
            mel.connect_material_property(cus, "", unreal.MaterialProperty.MP_BASE_COLOR)
            rough = mel.create_material_expression(base, unreal.MaterialExpressionConstant, -350, 200)
            rough.set_editor_property("r", 0.9)
            mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
        mel.recompile_material(base)
        eal.save_loaded_asset(base)
        p("created", base_path)
    return base


def ensure_materials():
    lit = make_base("M_Greybox", False)
    unlit = make_base("M_GreyboxUnlit", True)
    mis = {}
    for kind, (rgb, _) in LOOK.items():
        path = "%s/MI_GB_%s" % (MAT_DIR, kind.capitalize())
        if eal.does_asset_exist(path):
            mi = eal.load_asset(path)
        else:
            mi = tools.create_asset("MI_GB_" + kind.capitalize(), MAT_DIR, unreal.MaterialInstanceConstant,
                                    unreal.MaterialInstanceConstantFactoryNew())
            p("created", path)
        mel.set_material_instance_parent(mi, unlit if kind in UNLIT_KINDS else lit)
        mel.set_material_instance_vector_parameter_value(mi, "Color", lc(rgb))
        mel.update_material_instance(mi)
        eal.save_loaded_asset(mi)
        mis[kind] = mi
    return mis


# ------------------------------------------------------------------------------------------- map
def open_or_create_map(level):
    path = greybox_levels.map_path(level)
    if eal.does_asset_exist(path):
        les.load_level(path)
        p("opened", path)
        return path
    # Save As from the template (duplicate_asset + load_level of a world crashes the 5.8 editor).
    les.load_level(TEMPLATE_MAP)
    unreal.EditorLoadingAndSavingUtils.save_map(ues.get_editor_world(), path)
    les.load_level(path)
    kept, removed = [], {}
    for a in eas.get_all_level_actors():
        c = a.get_class().get_name()
        if any(c == k or c.startswith(k) for k in KEEP_CLASSES):
            kept.append(c)
            if isinstance(a, unreal.Light):
                comp = a.get_component_by_class(unreal.LightComponent)
                if comp and comp.get_editor_property("mobility") != unreal.ComponentMobility.MOVABLE:
                    p("light", a.get_actor_label(), "mobility", comp.get_editor_property("mobility"), "-> Movable")
                    comp.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
            if isinstance(a, unreal.SkyLight):
                comp = a.get_component_by_class(unreal.SkyLightComponent)
                if comp:
                    comp.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
            continue
        removed[c] = removed.get(c, 0) + 1
        eas.destroy_actor(a)
    # Save now, so a later failure in build_level cannot leave the template's actors in the new map.
    les.save_current_level()
    p("created", path, "from", TEMPLATE_MAP, "kept", sorted(kept), "removed", removed)
    return path


def precinct_materials():
    """Separate flat surfaces from the shared grid used by the other maps."""
    directory = "/Game/Levels/Ch2"
    path = directory + "/M_Precinct"
    base = eal.load_asset(path) if eal.does_asset_exist(path) else None
    if not base:
        base = tools.create_asset("M_Precinct", directory, unreal.Material, unreal.MaterialFactoryNew())
        for i, (name, prop) in enumerate((("Ink", unreal.MaterialProperty.MP_BASE_COLOR),
                                           ("Roughness", unreal.MaterialProperty.MP_ROUGHNESS),
                                           ("Metallic", unreal.MaterialProperty.MP_METALLIC))):
            cls = unreal.MaterialExpressionVectorParameter if i == 0 else unreal.MaterialExpressionScalarParameter
            node = mel.create_material_expression(base, cls, -360, i * 160)
            node.set_editor_property("parameter_name", name)
            node.set_editor_property("default_value", lc((1, 1, 1)) if i == 0 else float(i == 1))
            mel.connect_material_property(node, "", prop)
        mel.recompile_material(base)
        eal.save_loaded_asset(base)
    result = {}
    for name, value, rough, metal in (("Paper", .96, .88, 0.), ("Ink", .002, .94, 0.), ("Flood", .06, .05, 1.)):
        asset = "MI_Precinct" + name
        path = directory + "/" + asset
        mi = eal.load_asset(path) if eal.does_asset_exist(path) else tools.create_asset(
            asset, directory, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        mel.set_material_instance_parent(mi, base)
        mel.set_material_instance_vector_parameter_value(mi, "Ink", lc((value, value, value)))
        mel.set_material_instance_scalar_parameter_value(mi, "Roughness", rough)
        mel.set_material_instance_scalar_parameter_value(mi, "Metallic", metal)
        mel.update_material_instance(mi)
        eal.save_loaded_asset(mi)
        result[name] = mi
    for kind in ("finish", "wallrun"):
        result[kind] = eal.load_asset(MAT_DIR + "/MI_GB_" + kind.capitalize())
    return result


def tagged(actor, label, folder):
    actor.modify()
    actor.set_actor_label(label)
    actor.set_folder_path("Greybox/" + folder)
    actor.tags = [TAG]
    return actor


def spawn_box(b, mis, cube):
    kind = b["kind"]
    a = eas.spawn_actor_from_class(unreal.StaticMeshActor, V(b["center"]), R(b["yaw"]))
    comp = a.static_mesh_component
    comp.set_editor_property("mobility", unreal.ComponentMobility.STATIC)
    if b.get("disc"):
        comp.set_static_mesh(eal.load_asset("/Engine/BasicShapes/Cylinder"))
        a.set_actor_rotation(unreal.Rotator(pitch=90.0, yaw=-b["yaw"], roll=0.0), False)
    else:
        comp.set_static_mesh(cube)
    if "Paper" in mis and kind not in ("finish", "wallrun"):
        surface = "Flood" if kind == "water" else "Ink" if b.get("ink", kind in ("cover", "beam")) else "Paper"
        comp.set_material(0, mis[surface])
    else:
        comp.set_material(0, mis[kind])
    sx, sy, sz = b["size"]
    if b.get("disc"):
        sx, sz = sz, sx
    a.set_actor_scale3d(unreal.Vector(sx, sy, sz))
    if not greybox_layout.KINDS[kind][0]:
        comp.set_collision_profile_name("NoCollision")
        comp.set_editor_property("cast_shadow", kind == "art" and not b.get("backdrop"))
    stencil = LOOK[kind][1]
    if stencil:
        comp.set_render_custom_depth(True)
        comp.set_custom_depth_stencil_value(stencil)
    return tagged(a, b["name"], kind)


def data_asset(path, cls):
    if eal.does_asset_exist(path):
        return eal.load_asset(path)
    folder, name = path.rsplit("/", 1)
    f = unreal.DataAssetFactory()
    f.set_editor_property("data_asset_class", cls)
    a = tools.create_asset(name, folder, None, f)
    p("created", path)
    return a


def colour(hex_rgb):
    r, g, b = (int(hex_rgb[i:i + 2], 16) / 255.0 for i in (0, 2, 4))
    return lc((r ** 2.2, g ** 2.2, b ** 2.2))


def write_case(level, suspect_actor_names):
    spec = level.case
    case = data_asset("%s/DA_Case_%s" % (CASE_DIR, level.id), unreal.NoirCaseData)
    case.set_editor_property("level_id", level.id)
    case.set_editor_property("case_title", unreal.Text(spec["title"]))
    case.set_editor_property("brief", unreal.Text(spec["brief"]))
    case.set_editor_property("closed_line", unreal.Text(spec["closed"]))
    case.set_editor_property("cold_line", unreal.Text(spec["cold"]))
    traits = []
    for tid, (label, hint) in sorted(spec["traits"].items()):
        t = unreal.NoirCaseTrait()
        t.set_editor_property("id", tid)
        t.set_editor_property("label", unreal.Text(label))
        t.set_editor_property("hint_text", unreal.Text(hint))
        traits.append(t)
    case.set_editor_property("traits", traits)
    suspects = []
    for s in spec["suspects"]:
        ss = unreal.NoirCaseSuspect()
        ss.set_editor_property("id", s["id"])
        ss.set_editor_property("enemy_actor_name", suspect_actor_names[s["id"]])
        ss.set_editor_property("display_name", unreal.Text(s["name"]))
        ss.set_editor_property("tint", colour(s["tint"]))
        ss.set_editor_property("traits", s["traits"])
        suspects.append(ss)
        p("  suspect", s["id"], "->", suspect_actor_names[s["id"]], s["traits"])
    case.set_editor_property("suspects", suspects)
    case.set_editor_property("random_culprit", True)
    eal.save_loaded_asset(case)
    p("  case saved", case.get_path_name())


def build_level(level, mis):
    problems = level.check()
    if problems:
        p("LAYOUT PROBLEMS", level.id, problems)
    path = open_or_create_map(level)
    world = ues.get_editor_world()
    if world.get_path_name().split(".")[0] != path:
        raise RuntimeError("Wrong level loaded: " + world.get_path_name())
    actors = eas.get_all_level_actors()
    old = [a for a in actors if TAG in [str(t) for t in a.tags]]
    if any(isinstance(a, unreal.PlayerStart) and a not in old for a in actors):
        raise RuntimeError("Preserving untagged PlayerStart in " + path)
    ws = world.get_world_settings()
    ws.modify()
    ws.set_editor_property("default_game_mode", unreal.NoirGameMode.static_class())
    ws.set_editor_property("kill_z", level.kill_z * 100.0)

    for a in old:
        eas.destroy_actor(a)
    p("level", level.id, "removed", len(old), "old greybox actors")

    cube = eal.load_asset(CUBE)
    for b in level.boxes:
        spawn_box(b, mis, cube)

    enemy_cls = eal.load_asset("/Game/BPS/Enemies/BP_NoirEnemy").generated_class()
    card_cls = eal.load_asset("/Game/BPS/Player/BP_CardPickup").generated_class()
    clue_cls = eal.load_asset("/Game/BPS/Clues/BP_NoirClue").generated_class()
    finish_cls = eal.load_asset("/Game/BPS/Goal/BP_NoirFinishLine").generated_class()
    half = unreal.get_default_object(enemy_cls).get_editor_property("capsule").get_editor_property("capsule_half_height")

    suspect_names = {}
    for e in level.enemies:
        loc = V(e["pos"])
        loc.z += half + 2.0
        a = eas.spawn_actor_from_class(enemy_cls, loc, R(e["yaw"]))
        data_path = "/Game/BPS/Enemies/DA_Enemy_" + greybox_layout.ENEMY_KINDS[e["kind"]]
        if eal.does_asset_exist(data_path):
            a.set_editor_property("enemy_data", eal.load_asset(data_path))
        else:
            p("  MISSING enemy type", data_path, "(run Tools/Setup/noir_enemy_types_setup.py); keeping the default")
        tagged(a, e["name"], "Enemies")
        if e["suspect"]:
            suspect_names[e["suspect"]] = a.get_name()
    for c in level.cards:
        a = eas.spawn_actor_from_class(card_cls, V(c["pos"]) + unreal.Vector(0, 0, 100), R(0))
        a.set_editor_property("card", eal.load_asset(CARDS[c["card"]]))
        tagged(a, c["name"], "Cards")
    for c in level.clues:
        cd = data_asset("%s/DA_NoirClue_%s_%s" % (CLUE_DIR, level.id.replace("-", "_"), c["key"]), unreal.NoirClueData)
        cd.set_editor_property("clue_name", unreal.Text(c["name"]))
        cd.set_editor_property("clue_description", unreal.Text(c["text"]))
        eal.save_loaded_asset(cd)
        a = eas.spawn_actor_from_class(clue_cls, V(c["pos"]) + unreal.Vector(0, 0, 80), R(0))
        a.set_editor_property("clue", cd)
        tagged(a, "Clue_" + c["key"], "Clues")
    for t in level.tips:
        a = eas.spawn_actor_from_class(unreal.NoirTutorialTrigger, V(t["pos"]) + unreal.Vector(0, 0, 100), R(0))
        a.set_editor_property("title", unreal.Text(t["title"]))
        a.set_editor_property("body", unreal.Text(t["body"]))
        sphere = a.get_editor_property("sphere")
        if sphere:
            sphere.set_sphere_radius(t["radius"] * 100.0, True)
        tagged(a, t["name"], "Tutorial")
    fin = level.finish
    a = eas.spawn_actor_from_class(finish_cls, V(fin["pos"]), R(fin["yaw"]))
    ext = unreal.Vector(fin["extent"][0] * 100, fin["extent"][1] * 100, fin["extent"][2] * 100)
    a.get_editor_property("trigger").set_box_extent(ext, True)
    vis = a.get_editor_property("visual")
    if vis:
        vis.set_static_mesh(cube)
        vis.set_world_scale3d(unreal.Vector(fin["extent"][0] * 2, fin["extent"][1] * 2, 0.05))
        vis.set_relative_location(unreal.Vector(0, 0, -fin["extent"][2] * 100 + 3), False, False)
        vis.set_material(0, mis["finish"])
        vis.set_collision_profile_name("NoCollision")
        vis.set_render_custom_depth(True)
        vis.set_custom_depth_stencil_value(1)
    tagged(a, "Finish", "Goal")
    st = level.start
    a = eas.spawn_actor_from_class(unreal.PlayerStart, V(st["pos"]) + unreal.Vector(0, 0, 100), R(st["yaw"]))
    tagged(a, "PlayerStart", "Goal")

    if level.case:
        write_case(level, suspect_names)

    if not les.save_current_level():
        raise RuntimeError("Save failed: " + path)
    p("  saved", path, "boxes", len(level.boxes), "enemies", len(level.enemies), "cards", len(level.cards),
      "clues", len(level.clues), "tips", len(level.tips))


def main():
    ids = [a for a in sys.argv[1:] if a.startswith("L_")] or list(greybox_levels.LEVELS)
    p("building", ids)
    mis = ensure_materials() if any(lid not in ("L_T-1", "L_2-0") for lid in ids) else None
    for lid in ids:
        try:
            palette = mis
            if lid == "L_T-1":
                # Read existing assets without resaving shared material instances.
                palette = {n: eal.load_asset("/Game/Levels/Ch2/MI_Precinct" + n)
                           for n in ("Ink", "Paper", "Flood")}
                for kind in ("finish", "wallrun"):
                    palette[kind] = eal.load_asset(MAT_DIR + "/MI_GB_" + kind.capitalize())
                if not all(palette.values()):
                    raise RuntimeError("Missing First Night materials")
            elif lid == "L_2-0":
                palette = precinct_materials()
            build_level(greybox_levels.build(lid), palette)
        except Exception:
            p("EXCEPTION", lid, traceback.format_exc())
    p("DONE")


try:
    main()
except Exception:
    p("EXCEPTION", traceback.format_exc())
unreal.SystemLibrary.quit_editor()
