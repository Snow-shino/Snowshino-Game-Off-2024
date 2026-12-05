# One-time editor setup for the C++ game systems (2026-12-05). Safe to re-run: existing assets are reused.
# Run in an editor that has the new C++ classes loaded (build first, then a fresh editor):
#   UnrealEditor.exe GameOff24.uproject -nosound -userdir=<own dir> -ExecCmds="py E:/GAMEDEV/NoirRunner/Tools/Setup/noir_systems_setup.py"
# or into an open editor: python Tools/Invoke-UnrealPython.py Tools/Setup/noir_systems_setup.py
#
# Creates (nothing existing is modified except the new test map):
#   /Game/BPS/Enemies/DA_Enemy_Gunman      UNoirEnemyData using the old FB_FirstEnemy_* flipbooks
#   /Game/BPS/Enemies/BP_NoirEnemy         ANoirEnemy child
#   /Game/BPS/Enemies/BP_NoirEnemyBullet   ANoirEnemyProjectile child (NS_BulletBurst on impact)
#   /Game/BPS/Clues/BP_NoirClue            ANoirClue child with FB_clue
#   /Game/BPS/Clues/DA_Clue_Test           UNoirClueData for the test map
#   /Game/BPS/Goal/BP_NoirFinishLine       ANoirFinishLine child (glowing cube)
#   /Game/Levels/L_MainMenu                empty map, game mode ANoirMenuGameMode
#   /Game/Levels/Test/L_RunTest            copy of L_MoveTest, game mode ANoirGameMode, 3 enemies + clue + finish
# Writes a log to Saved/ClaudeScripts/setup_out.txt.
import os
import traceback
import unreal

OUT = os.path.join(unreal.Paths.project_saved_dir(), "ClaudeScripts")
os.makedirs(OUT, exist_ok=True)
LOG = []


def p(*a):
    s = " ".join(str(x) for x in a)
    LOG.append(s)
    unreal.log("NOIR_SETUP: " + s)
    with open(os.path.join(OUT, "setup_out.txt"), "w") as f:
        f.write("\n".join(LOG))


tools = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary


def load(path):
    a = eal.load_asset(path)
    if not a:
        p("MISSING", path)
    return a


def data_asset(name, folder, cls):
    path = folder + "/" + name
    if eal.does_asset_exist(path):
        return load(path)
    f = unreal.DataAssetFactory()
    f.set_editor_property("data_asset_class", cls)
    a = tools.create_asset(name, folder, None, f)
    p("created", path)
    return a


def blueprint(name, folder, parent):
    path = folder + "/" + name
    if eal.does_asset_exist(path):
        return load(path)
    f = unreal.BlueprintFactory()
    f.set_editor_property("parent_class", parent)
    bp = tools.create_asset(name, folder, None, f)
    p("created", path)
    return bp


def cdo(bp):
    return unreal.get_default_object(bp.generated_class())


def finish_bp(bp):
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    eal.save_loaded_asset(bp)


def old_enemy_sprite_scale():
    """Copy the sprite scale the old CBP_Enemy uses, so the new enemy is the same size."""
    try:
        cls = unreal.load_class(None, "/Game/BPS/CBP_Enemy.CBP_Enemy_C")
        old = unreal.get_default_object(cls)
        for comp in old.get_components_by_class(unreal.PaperFlipbookComponent):
            s = comp.get_editor_property("relative_scale3d")
            loc = comp.get_editor_property("relative_location")
            p("old enemy sprite", comp.get_name(), "scale", s, "loc", loc)
            return s, loc
    except Exception:
        p("could not read CBP_Enemy sprite:", traceback.format_exc())
    return unreal.Vector(0.4, 0.4, 0.4), unreal.Vector(0, 0, 0)


def main():
    # ---- Enemy ----
    bullet = blueprint("BP_NoirEnemyBullet", "/Game/BPS/Enemies", unreal.NoirEnemyProjectile)
    cdo(bullet).set_editor_property("impact_effect", load("/Game/Niagra/NS_BulletBurst"))
    finish_bp(bullet)

    da = data_asset("DA_Enemy_Gunman", "/Game/BPS/Enemies", unreal.NoirEnemyData)
    da.set_editor_property("enemy_name", unreal.Text("Gunman"))
    da.set_editor_property("idle_flipbook", load("/Game/assets/enemies/first/FB_FirstEnemy_Idle"))
    da.set_editor_property("shoot_flipbook", load("/Game/assets/enemies/first/FB_FirstEnemy_Shoot"))
    da.set_editor_property("death_effect", load("/Game/Niagra/NS_BulletBurst"))
    da.set_editor_property("death_effect_scale", 0.25)  # full size threw white flakes across the screen
    da.set_editor_property("projectile_class", bullet.generated_class())
    eal.save_loaded_asset(da)

    enemy = blueprint("BP_NoirEnemy", "/Game/BPS/Enemies", unreal.NoirEnemy)
    e = cdo(enemy)
    e.set_editor_property("enemy_data", da)
    scale, sprite_loc = old_enemy_sprite_scale()
    sprite = e.get_editor_property("sprite")
    sprite.set_editor_property("relative_scale3d", scale)
    sprite.set_editor_property("source_flipbook", da.get_editor_property("idle_flipbook"))
    finish_bp(enemy)

    # ---- Clue ----
    clue_da = data_asset("DA_Clue_Test", "/Game/BPS/Clues", unreal.NoirClueData)
    clue_da.set_editor_property("clue_name", unreal.Text("Torn matchbook"))
    clue_da.set_editor_property("clue_description", unreal.Text("Test clue for L_RunTest."))
    eal.save_loaded_asset(clue_da)

    clue = blueprint("BP_NoirClue", "/Game/BPS/Clues", unreal.NoirClue)
    cdo(clue).get_editor_property("sprite").set_editor_property("source_flipbook", load("/Game/assets/clues/FB_clue"))
    finish_bp(clue)

    # ---- Finish ----
    fin = blueprint("BP_NoirFinishLine", "/Game/BPS/Goal", unreal.NoirFinishLine)
    vis = cdo(fin).get_editor_property("visual")
    vis.set_editor_property("static_mesh", load("/Engine/BasicShapes/Cube"))
    vis.set_editor_property("relative_scale3d", unreal.Vector(2.0, 4.0, 3.0))
    mat = load("/Game/Mats/M_Emmission")
    if mat:
        vis.set_material(0, mat)
    finish_bp(fin)

    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

    # ---- Main menu map ----
    if not eal.does_asset_exist("/Game/Levels/L_MainMenu"):
        les.new_level("/Game/Levels/L_MainMenu")
        p("created /Game/Levels/L_MainMenu")
    les.load_level("/Game/Levels/L_MainMenu")
    world = unreal.EditorLevelLibrary.get_editor_world()
    world.get_world_settings().set_editor_property("default_game_mode", unreal.NoirMenuGameMode.static_class())
    les.save_current_level()

    # ---- Run test map ----
    # Save As from L_MoveTest (duplicate_asset + load_level of a world crashes the editor in 5.8).
    if not eal.does_asset_exist("/Game/Levels/Test/L_RunTest"):
        les.load_level("/Game/Levels/Test/L_MoveTest")
        unreal.EditorLoadingAndSavingUtils.save_map(
            unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world(), "/Game/Levels/Test/L_RunTest")
        p("created /Game/Levels/Test/L_RunTest")
    les.load_level("/Game/Levels/Test/L_RunTest")
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    world.get_world_settings().set_editor_property("default_game_mode", unreal.NoirGameMode.static_class())

    # Fresh copies of the placed system actors each run; drop the old Blueprint enemies L_MoveTest has.
    for a in eas.get_all_level_actors():
        if a.get_class().get_name() in ("BP_NoirEnemy_C", "BP_NoirClue_C", "BP_NoirFinishLine_C", "CBP_Enemy_C"):
            eas.destroy_actor(a)
    for a in eas.get_all_level_actors():
        if isinstance(a, unreal.PlayerStart):
            p("player start", a.get_actor_location(), a.get_actor_rotation())

    def ground(x, y, lift):
        hit = unreal.SystemLibrary.line_trace_single(world, unreal.Vector(x, y, 3000), unreal.Vector(x, y, -3000),
                                                     unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [],
                                                     unreal.DrawDebugTrace.NONE, True)
        z = 0.0
        if hit:
            t = hit.to_tuple()
            if t[0]:
                z = t[4].z  # Location
        return unreal.Vector(x, y, z + lift)

    # Flat open area the player test uses (X -3800..-400, lanes Y -600..600). Adjust after the first screenshot.
    spots = {"enemy": [(-1200, -500), (-1200, 500), (-600, 0)], "clue": (-2800, 900), "finish": (-200, 0)}
    for i, (x, y) in enumerate(spots["enemy"]):
        a = eas.spawn_actor_from_class(enemy.generated_class(), ground(x, y, 100), unreal.Rotator(0, 0, 180))
        a.set_actor_label("NoirEnemy_%d" % i)
        p("enemy", i, a.get_actor_location())
    a = eas.spawn_actor_from_class(clue.generated_class(), ground(*spots["clue"], lift=60), unreal.Rotator())
    a.set_editor_property("clue", clue_da)
    a.set_actor_label("NoirClue_Test")
    a = eas.spawn_actor_from_class(fin.generated_class(), ground(*spots["finish"], lift=150), unreal.Rotator())
    a.set_actor_label("NoirFinish")
    p("finish", a.get_actor_location())
    les.save_current_level()
    p("L_RunTest set up")


try:
    main()
    p("DONE")
except Exception:
    p("EXCEPTION", traceback.format_exc())
