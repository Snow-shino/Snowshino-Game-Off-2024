# Card pickups must keep their colours through the B&W post process: Sprite renders custom depth, stencil 2
# (set in ANoirCardPickup's constructor). This finds any Blueprint child or placed pickup that overrides it,
# resets it, and saves. Usage (editor): py Tools/Setup/noir_pickup_stencil_check.py [fix]
import sys
import unreal

FIX = "fix" in sys.argv[1:]
LEVELS = ["/Game/Levels/Ch0/L_0-0", "/Game/Levels/Ch0/L_0-1", "/Game/Levels/Ch0/L_0-2", "/Game/Levels/Ch0/L_0-3",
          "/Game/Levels/Ch1/L_1-0", "/Game/Levels/Ch1/L_1-1", "/Game/Levels/Ch1/L_1-2", "/Game/Levels/Ch1/L_1-3",
          "/Game/Levels/Ch1/L_1-4", "/Game/Levels/Ch1/L_1-5", "/Game/Levels/Ch2/L_2-0", "/Game/Levels/Ch3/L_3-0",
          "/Game/Levels/Test/L_RunTest", "/Game/Levels/Test/L_CaseTest", "/Game/Levels/Test/L_BossTest"]
OUT = unreal.Paths.project_saved_dir() + "Tests/pickup_stencil.txt"
lines = []
base = unreal.load_class(None, "/Script/GameOff24.NoirCardPickup")


def check(sprite, label):
    depth = sprite.get_editor_property("render_custom_depth")
    stencil = sprite.get_editor_property("custom_depth_stencil_value")
    ok = depth and stencil == 2
    lines.append("%s %s depth=%s stencil=%s" % ("OK " if ok else "BAD", label, depth, stencil))
    if not ok and FIX:
        sprite.set_editor_property("render_custom_depth", True)
        sprite.set_editor_property("custom_depth_stencil_value", 2)
    return ok


# Blueprint children
bp = unreal.load_asset("/Game/BPS/Player/BP_CardPickup")
if bp:
    gen = unreal.load_object(None, bp.get_path_name() + "_C")
    cdo = unreal.get_default_object(gen)
    lines.append("BP_CardPickup is child of NoirCardPickup: %s" % unreal.MathLibrary.class_is_child_of(gen, base))
    sprites = cdo.get_components_by_class(unreal.PaperSpriteComponent) if hasattr(cdo, "get_components_by_class") else []
    for s in sprites:
        if not check(s, "BP_CardPickup CDO " + s.get_name()) and FIX:
            unreal.EditorAssetLibrary.save_loaded_asset(bp)

ell = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for lvl in LEVELS:
    ell.load_level(lvl)
    bad = 0
    n = 0
    for a in eas.get_all_level_actors():
        if not isinstance(a, unreal.NoirCardPickup):
            continue
        for s in a.get_components_by_class(unreal.PaperSpriteComponent):
            n += 1
            if not check(s, "%s %s" % (lvl.split("/")[-1], a.get_actor_label())):
                bad += 1
    lines.append("LEVEL %s pickups %d bad %d" % (lvl, n, bad))
    if bad and FIX:
        ell.save_current_level()

with open(OUT, "w") as f:
    f.write("\n".join(lines) + "\nDONE\n")
unreal.SystemLibrary.quit_editor()
