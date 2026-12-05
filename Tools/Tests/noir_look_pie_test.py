# Look check for a real level: the same fixed views every run, for before/after comparisons of the B&W cel post
# process (MI_BNW_Cel) and the player's hands.
#   UnrealEditor.exe GameOff24.uproject -nosound <level path> -userdir=<own dir>
#       -ExecCmds="py Tools/Tests/noir_look_pie_test.py <level path> [tag=<name>] [hands=lit|<stencil>] [Param=Value ...] [-savemi]"
# Param=Value sets a scalar parameter of /Game/Mats/MI_BNW_Cel before PIE (in memory only; -savemi saves the
# instance). Logs every MI_BNW_Cel parameter and the hands' custom depth / stencil as placed in PIE.
# Views: 01 player start with the starting card, 02 same with the revolver, 03 near the first enemy (aimed at it),
# 04 near the finish (looking at it). Writes <saved>/Tests/look/<tag>/<level>/NN_*.png, out.txt, then quits.
import math
import os
import sys
import traceback
import unreal

LEVEL = next((a for a in sys.argv[1:] if a.startswith("/Game/")), "/Game/Levels/Ch0/L_0-1")
NAME = LEVEL.split("/")[-1]
TAG = next((a.split("=", 1)[1] for a in sys.argv[1:] if a.startswith("tag=")), "current")
OVERRIDES = {a.split("=", 1)[0]: float(a.split("=", 1)[1]) for a in sys.argv[1:]
             if "=" in a and not a.startswith(("tag=", "/Game/", "hands=", "exec="))}
EXECS = [a.split("=", 1)[1].replace("~", " ") for a in sys.argv[1:] if a.startswith("exec=")]  # console commands in PIE, ~ = space
HANDS = next((a.split("=", 1)[1] for a in sys.argv[1:] if a.startswith("hands=")), None)  # "lit": hands without the stencil (before)
D = os.path.join(unreal.Paths.project_saved_dir(), "Tests", "look", TAG, NAME) + "/"
os.makedirs(D, exist_ok=True)
MI_PATH = "/Game/Mats/MI_BNW_Cel"
LOG = []
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
mel = unreal.MaterialEditingLibrary
state = {"gen": None, "wait": 0.0}


def p(*a):
    s = " ".join(str(x) for x in a)
    LOG.append(s)
    unreal.log("NOIR_LOOK: " + s)
    open(D + "out.txt", "w").write("\n".join(LOG))


def world():
    return ues.get_game_world()


def pawn():
    return unreal.GameplayStatics.get_player_pawn(world(), 0)


def trace(a, b, ignore):
    hit = unreal.SystemLibrary.line_trace_single(world(), a, b, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, ignore,
                                                 unreal.DrawDebugTrace.NONE, True)
    if hit is None:
        return (False, None)
    t = hit.to_tuple()
    return (t[0], t[4])


def shot(name):
    yield 0.3
    size = unreal.NoirTestLibrary.save_viewport_with_ui(world(), D + name + ".png")
    p("screenshot", name, "%dx%d" % (size.x, size.y) if size.x else "FAILED")


def look_at(target):
    cam = pawn().get_editor_property("camera").get_world_location()
    d = target - cam
    pawn().get_controller().set_control_rotation(
        unreal.Rotator(0, math.degrees(math.atan2(d.z, math.hypot(d.x, d.y))), math.degrees(math.atan2(d.y, d.x))))


def clear_spot_near(target_actor, target_loc):
    ignore = [pawn(), target_actor]
    half = pawn().get_editor_property("capsule_component").get_editor_property("capsule_half_height")
    eye = pawn().get_editor_property("camera").get_world_location().z - pawn().get_actor_location().z
    for dist in (600.0, 400.0, 900.0, 250.0, 1500.0):
        for k in range(16):
            ang = math.radians(k * 22.5)
            for dz in (0.0, 300.0, -300.0):
                probe = target_loc + unreal.Vector(math.cos(ang) * dist, math.sin(ang) * dist, dz + 150.0)
                down, floor = trace(probe, probe - unreal.Vector(0, 0, 800), ignore)
                if not down:
                    continue
                c = unreal.Vector(probe.x, probe.y, floor.z + half + 5.0)
                if trace(unreal.Vector(probe.x, probe.y, floor.z + 5.0), c + unreal.Vector(0, 0, half), ignore)[0]:
                    continue
                if trace(c + unreal.Vector(0, 0, eye), target_loc, ignore)[0]:
                    continue
                return c
    return None


def teleport(loc):
    pawn().set_actor_location(loc, False, True)
    pawn().get_editor_property("character_movement").set_editor_property("velocity", unreal.Vector(0, 0, 0))


def setup_mi():
    mi = unreal.load_asset(MI_PATH)
    for name, val in OVERRIDES.items():
        ok = mel.set_material_instance_scalar_parameter_value(mi, name, val)
        p("set", name, val, "ok" if ok else "FAILED (no such scalar?)")
    if OVERRIDES:
        mel.update_material_instance(mi)
    for n in mel.get_scalar_parameter_names(mi):
        p("MI scalar", n, mel.get_material_instance_scalar_parameter_value(mi, n))
    for n in mel.get_vector_parameter_names(mi):
        p("MI vector", n, mel.get_material_instance_vector_parameter_value(mi, n))
    if "-savemi" in sys.argv:
        p("saved MI", unreal.EditorAssetLibrary.save_loaded_asset(mi, False))


def wait_for_world(timeout=60.0):
    t = 0.0
    while t < timeout:
        w = world()
        if w and unreal.GameplayStatics.get_player_pawn(w, 0):
            return True
        yield 0.2
        t += 0.2
    return False


def run():
    yield from wait_for_world()
    unreal.SystemLibrary.execute_console_command(world(), "DisableAllScreenMessages")
    for cmd in EXECS:
        unreal.SystemLibrary.execute_console_command(world(), cmd, pawn().get_controller())
        p("exec", cmd)
    yield 1.5
    hands = pawn().get_editor_property("hands")
    p("hands visible", hands.is_visible(), "hidden in game", hands.get_editor_property("hidden_in_game"),
      "flipbook", hands.get_flipbook().get_name() if hands.get_flipbook() else None,
      "materials", [m.get_name() for m in hands.get_materials()],
      "rel loc", hands.get_editor_property("relative_location"))
    for comp_name in ("hands", "hot_hands"):
        c = pawn().get_editor_property(comp_name)
        if HANDS == "lit":
            c.set_render_custom_depth(False)
            c.set_custom_depth_stencil_value(0)
        elif HANDS and HANDS.isdigit():
            c.set_render_custom_depth(True)
            c.set_custom_depth_stencil_value(int(HANDS))
        p("PIE", comp_name, "render_custom_depth", c.get_editor_property("render_custom_depth"),
          "stencil", c.get_editor_property("custom_depth_stencil_value"))
    cards = pawn().get_editor_property("card_component")
    p("starting card", cards.get_active_card().get_name() if cards.get_active_card() else None)
    yield from shot("01_start_" + (cards.get_active_card().get_name() if cards.get_active_card() else "nocard"))
    g = unreal.GameplayStatics.get_game_mode(world())
    g.start_run()
    pawn().get_editor_property("health").set_editor_property("invulnerable", True)
    cards.try_add_card(unreal.load_asset("/Game/BPS/Player/Cards/DA_Card_Revolver"))
    yield 0.5
    yield from shot("02_start_revolver")
    enemies = list(unreal.GameplayStatics.get_all_actors_of_class(world(), unreal.NoirEnemy))
    if enemies:
        e = enemies[0]
        tgt = e.get_editor_property("capsule").get_world_location()
        spot = clear_spot_near(e, tgt)
        if spot:
            teleport(spot)
            yield 0.2
            look_at(tgt)
            yield from shot("03_enemy")
    fins = list(unreal.GameplayStatics.get_all_actors_of_class(world(), unreal.NoirFinishLine))
    if fins:
        f = fins[0]
        spot = clear_spot_near(f, f.get_actor_location())
        if spot:
            teleport(spot)
            yield 0.2
            look_at(f.get_actor_location())
            yield from shot("04_finish")


def tick(dt):
    if state.get("done") or state.get("busy"):
        return
    state["busy"] = True
    try:
        if state["wait"] > 0.0:
            state["wait"] -= dt
            return
        if state["gen"] is None:
            return
        state["wait"] = next(state["gen"]) or 0.0
    except StopIteration:
        finish()
    except Exception:
        p("EXCEPTION", traceback.format_exc())
        finish()
    finally:
        state["busy"] = False


def finish():
    state["done"] = True
    p("DONE", NAME, TAG)
    state["quit_wait"] = 1.0
    state["h2"] = unreal.register_slate_post_tick_callback(quit_tick)


def quit_tick(dt):
    state["quit_wait"] -= dt
    if state["quit_wait"] <= 0 and not state.get("quitting"):
        state["quitting"] = True
        les.editor_request_end_play()
        unreal.SystemLibrary.quit_editor()


def boot_tick(dt):
    state["boot"] = state.get("boot", 0.0) + dt
    if state["boot"] > 15.0 and not state.get("started"):
        state["started"] = True
        try:
            setup_mi()
        except Exception:
            p("MI EXCEPTION", traceback.format_exc())
        unreal.NoirTestLibrary.start_play_in_new_window(1280, 720)
        state["gen"] = run()


state["handle"] = unreal.register_slate_post_tick_callback(lambda dt: (boot_tick(dt), tick(dt)))
p("registered", LEVEL, "tag", TAG, "overrides", OVERRIDES)
