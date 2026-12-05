# Moves a level from the old Blueprint systems to the C++ ones (2026-12-05). Re-runnable: a level with no old
# actors left only gets its game mode checked.
#   UnrealEditor.exe GameOff24.uproject -nosound -userdir=<own dir> -ExecCmds="py Tools/Setup/noir_migrate_level.py /Game/Levels/Ch0/L_0-1 [more levels]"
# Per level:
#   World Settings GameMode Override -> NoirGameMode (pawn BP_NoirPlayer comes from Project Settings > Noir Runner)
#   CBP_Enemy             -> BP_NoirEnemy       same spot and facing, feet on the same floor (capsule heights differ)
#   BP_FinishLine         -> BP_NoirFinishLine  trigger = the old Box (world transform and extent), visual = the old Cube
#   BP_Clues              -> BP_NoirClue        new UNoirClueData DA_NoirClue_<level> (the old DA_Clue_* are empty)
#   PBP_PickupAbility(TUT)-> BP_CardPickup      card matching the old DA_* weapon; TUT ones get bShowTutorial
#   BP_TutorialSlide      -> NoirTutorialTrigger same spot, sphere and flipbook, the old slide tip text
# Old actors are deleted only after their replacement is placed. The old Blueprint classes are not touched.
# Pickup and clue spheres keep the old radius so pickups are grabbed from the same distance as before.
# Writes <saved>/ClaudeScripts/migrate_<level>.txt (the saved dir follows -userdir) and quits the editor.
import os
import sys
import traceback
import unreal

OUT = os.path.join(unreal.Paths.project_saved_dir(), "ClaudeScripts")
os.makedirs(OUT, exist_ok=True)

eal = unreal.EditorAssetLibrary
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
tools = unreal.AssetToolsHelpers.get_asset_tools()

CARD_FOR_WEAPON = {
    "DA_Revolver": "/Game/BPS/Player/Cards/DA_Card_Revolver",
    "DA_BrassKnuckle": "/Game/BPS/Player/Cards/DA_Card_BrassKnuckles",
    "DA_Switchblade": "/Game/BPS/Player/Cards/DA_Card_Switchblade",
    "DA_TommyGun": "/Game/BPS/Player/Cards/DA_Card_TommyGun",
}
# Text of the old TBP_SlideTut widget.
SLIDE_TIP = "When running, hit C or Ctrl to slide!\nYou got this!"


class Log:
    def __init__(self, name):
        self.path = os.path.join(OUT, "migrate_%s.txt" % name)
        self.lines = []

    def __call__(self, *a):
        s = " ".join(str(x) for x in a)
        self.lines.append(s)
        unreal.log("NOIR_MIGRATE: " + s)
        with open(self.path, "w") as f:
            f.write("\n".join(self.lines))


def cls(path):
    return unreal.load_class(None, path)


def comp(actor, klass, name=None):
    for c in actor.get_components_by_class(klass):
        if name is None or c.get_name() == name:
            return c
    return None


def clue_data(level_name, p):
    folder = "/Game/BPS/Clues"
    name = "DA_NoirClue_" + level_name.replace("-", "_")
    path = folder + "/" + name
    if eal.does_asset_exist(path):
        return eal.load_asset(path)
    f = unreal.DataAssetFactory()
    f.set_editor_property("data_asset_class", unreal.NoirClueData)
    da = tools.create_asset(name, folder, None, f)
    # The old DA_Clue_0_0 that every BP_Clues uses has no name, description or art set: placeholder text, for Taylor to write.
    da.set_editor_property("clue_name", unreal.Text("Evidence"))
    da.set_editor_property("clue_description", unreal.Text("Found at the scene (%s)." % level_name))
    eal.save_loaded_asset(da)
    p("created", path)
    return da


def migrate(level):
    level_name = level.split("/")[-1]
    p = Log(level_name)
    counts = {"enemy": 0, "finish": 0, "clue": 0, "pickup": 0, "pickup_tut": 0, "tutorial": 0}
    les.load_level(level)
    world = ues.get_editor_world()
    ws = world.get_world_settings()
    ws.set_editor_property("default_game_mode", unreal.NoirGameMode.static_class())
    p("level", level, "game mode", ws.get_editor_property("default_game_mode").get_name())

    enemy_cls = cls("/Game/BPS/Enemies/BP_NoirEnemy.BP_NoirEnemy_C")
    finish_cls = cls("/Game/BPS/Goal/BP_NoirFinishLine.BP_NoirFinishLine_C")
    clue_cls = cls("/Game/BPS/Clues/BP_NoirClue.BP_NoirClue_C")
    pickup_cls = cls("/Game/BPS/Player/BP_CardPickup.BP_CardPickup_C")
    new_half = unreal.get_default_object(enemy_cls).get_editor_property("capsule").get_editor_property("capsule_half_height")

    old = list(eas.get_all_level_actors())
    for a in old:
        c = a.get_class().get_name()
        label = a.get_actor_label()
        folder = a.get_folder_path()
        new = None
        if c == "CBP_Enemy_C":
            cap = comp(a, unreal.CapsuleComponent)
            loc = a.get_actor_location()
            old_half = cap.get_editor_property("capsule_half_height") if cap else 88.0
            loc = unreal.Vector(loc.x, loc.y, loc.z - old_half + new_half)  # same feet height
            rot = unreal.Rotator(0, 0, a.get_actor_rotation().yaw)
            new = eas.spawn_actor_from_class(enemy_cls, loc, rot)
            counts["enemy"] += 1
            p("enemy", label, "->", loc, "yaw %.0f" % rot.yaw)
        elif c == "BP_FinishLine_C":
            box = comp(a, unreal.BoxComponent, "Box") or comp(a, unreal.BoxComponent)
            cube = comp(a, unreal.StaticMeshComponent, "Cube")
            box_tf = box.get_world_transform()
            new = eas.spawn_actor_from_class(finish_cls, box_tf.translation, box_tf.rotation.rotator())
            trig = new.get_editor_property("trigger")
            s = box_tf.scale3d
            ext = box.get_editor_property("box_extent")
            trig.set_box_extent(unreal.Vector(ext.x * s.x, ext.y * s.y, ext.z * s.z), True)
            if cube:
                vis = new.get_editor_property("visual")
                vis.set_static_mesh(cube.get_editor_property("static_mesh"))
                for i, m in enumerate(cube.get_materials()):
                    vis.set_material(i, m)
                vis.set_world_transform(cube.get_world_transform(), False, False)
            counts["finish"] += 1
            p("finish", label, "->", box_tf.translation, "extent", trig.get_editor_property("box_extent"))
        elif c == "BP_Clues_C":
            new = eas.spawn_actor_from_class(clue_cls, a.get_actor_location(), unreal.Rotator(0, 0, a.get_actor_rotation().yaw))
            new.set_editor_property("clue", clue_data(level_name, p))
            old_sphere = comp(a, unreal.SphereComponent)
            if old_sphere:
                new.get_editor_property("pickup_sphere").set_sphere_radius(old_sphere.get_editor_property("sphere_radius"), True)
            counts["clue"] += 1
            p("clue", label, "->", a.get_actor_location())
        elif c in ("PBP_PickupAbility_C", "PBP_PickupAbilityTUT_C"):
            weapon = a.get_editor_property("DAWeapons")
            card_path = CARD_FOR_WEAPON.get(weapon.get_name() if weapon else "", None)
            if not card_path:
                p("SKIP pickup", label, "unknown weapon", weapon)
                continue
            sphere = comp(a, unreal.SphereComponent, "PickupSphere") or comp(a, unreal.SphereComponent)
            loc = sphere.get_world_location() if sphere else a.get_actor_location()
            new = eas.spawn_actor_from_class(pickup_cls, loc, unreal.Rotator(0, 0, a.get_actor_rotation().yaw))
            new.set_editor_property("card", eal.load_asset(card_path))
            tut = c == "PBP_PickupAbilityTUT_C"
            new.set_editor_property("show_tutorial", tut)
            if sphere:
                new.get_editor_property("pickup_sphere").set_sphere_radius(sphere.get_editor_property("sphere_radius"), True)
            counts["pickup_tut" if tut else "pickup"] += 1
            p("pickup", label, weapon.get_name(), "->", card_path.split("/")[-1], "tutorial" if tut else "", loc)
        elif c == "BP_TutorialSlide_C":
            # The old one casts to CBP_Player; the C++ trigger asks ANoirPlayerController to show the tip. Same text.
            sphere = comp(a, unreal.SphereComponent)
            book = comp(a, unreal.PaperFlipbookComponent)
            loc = sphere.get_world_location() if sphere else a.get_actor_location()
            new = eas.spawn_actor_from_class(unreal.NoirTutorialTrigger, loc, unreal.Rotator(0, 0, a.get_actor_rotation().yaw))
            new.set_editor_property("title", unreal.Text("Slide"))
            new.set_editor_property("body", unreal.Text(SLIDE_TIP))
            if sphere:
                r = sphere.get_editor_property("sphere_radius") * sphere.get_world_transform().scale3d.x
                new.get_editor_property("sphere").set_sphere_radius(r, True)
            if book:
                spr = new.get_editor_property("sprite")
                spr.set_flipbook(book.get_flipbook())
                spr.set_world_transform(book.get_world_transform(), False, False)
            counts["tutorial"] += 1
            p("tutorial", label, "->", loc)
        else:
            continue
        if new:
            new.set_actor_label(label.replace("CBP_Enemy", "NoirEnemy").replace("BP_FinishLine", "NoirFinish")
                                .replace("BP_Clues", "NoirClue").replace("PBP_PickupAbilityTUT", "CardPickupTUT")
                                .replace("PBP_PickupAbility", "CardPickup").replace("BP_TutorialSlide", "NoirTutorialSlide"))
            if str(folder) not in ("", "None"):
                new.set_folder_path(folder)
            eas.destroy_actor(a)

    left = [a.get_class().get_name() for a in eas.get_all_level_actors()
            if a.get_class().get_name() in ("CBP_Enemy_C", "BP_FinishLine_C", "BP_Clues_C", "PBP_PickupAbility_C", "PBP_PickupAbilityTUT_C", "BP_TutorialSlide_C")]
    others = sorted(set(a.get_class().get_name() for a in eas.get_all_level_actors()
                        if a.get_class().get_name().endswith("_C") and a.get_class().get_name().startswith(("BP_", "TBP_", "WBP_", "PBP_"))
                        and not a.get_class().get_name().startswith(("BP_Noir", "BP_CardPickup"))))
    les.save_current_level()
    p("COUNTS", counts, "old left", left, "other Blueprint actors", others)
    p("DONE", level)


levels = [a for a in sys.argv[1:] if a.startswith("/Game/")]
for lv in levels:
    try:
        migrate(lv)
    except Exception:
        Log(lv.split("/")[-1])("EXCEPTION", traceback.format_exc())
if "-noquit" not in sys.argv:
    unreal.SystemLibrary.quit_editor()
