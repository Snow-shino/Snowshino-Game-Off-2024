# Scripted PIE test for the C++ run flow in L_RunTest (made by Tools/Setup/noir_systems_setup.py).
# UnrealEditor.exe GameOff24.uproject -nosound /Game/Levels/Test/L_RunTest -userdir=<own dir> -ExecCmds="py <this file>"
# Checks: start prompt, timer, finish locked until clear, enemy shoots, card kills enemies, clue, pause,
# level complete + OnLevelCompleted event, death -> restart, main menu.
# Writes <saved dir>/Tests/run_flow/run_out.txt + run_results.json and screenshots NN_*.png there, then quits.
# The saved dir follows -userdir (<userdir>/Saved/...).
# PIE runs in its own 1280x720 window (UNoirTestLibrary::StartPlayInNewWindow) and screenshots are the game
# viewport with its UI (UNoirTestLibrary::SaveViewportWithUI).
import json
import math
import os
import traceback
import unreal

D = os.path.join(unreal.Paths.project_saved_dir(), "Tests", "run_flow") + "/"
os.makedirs(D, exist_ok=True)
RESULTS = {}
LOG = []
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
state = {"gen": None, "wait": 0.0, "events": []}


def p(*a):
    s = " ".join(str(x) for x in a)
    LOG.append(s)
    unreal.log("NOIR_RUN_PIE: " + s)
    open(D + "run_out.txt", "w").write("\n".join(LOG))


def result(name, ok, detail):
    RESULTS[name] = {"pass": bool(ok), "detail": str(detail)}
    p("RESULT", name, "PASS" if ok else "FAIL", detail)


def shot(name):
    """Game viewport screenshot WITH the UI (HighResShot leaves UMG out). Use as `yield from shot(...)`."""
    yield 0.0  # one frame so the UI is laid out
    size = unreal.NoirTestLibrary.save_viewport_with_ui(world(), D + name + ".png")
    p("screenshot", D + name + ".png", "%dx%d" % (size.x, size.y) if size.x else "FAILED")


def world():
    return ues.get_game_world()


def gm():
    return unreal.GameplayStatics.get_game_mode(world())


def pawn():
    return unreal.GameplayStatics.get_player_pawn(world(), 0)


def pc():
    return unreal.GameplayStatics.get_player_controller(world(), 0)


def actors(cls_name):
    out = []
    for a in unreal.GameplayStatics.get_all_actors_of_class(world(), unreal.Actor):
        if a.get_class().get_name() == cls_name or (cls_name == "NoirEnemy" and isinstance(a, unreal.NoirEnemy)):
            out.append(a)
    return out


def teleport(loc, yaw=0.0):
    pawn().set_actor_location_and_rotation(loc, unreal.Rotator(0, 0, yaw), False, True)
    pawn().get_controller().set_control_rotation(unreal.Rotator(0, 0, yaw))


def look_at(target):
    cam = pawn().get_editor_property("camera").get_world_location()
    d = target - cam
    yaw = math.degrees(math.atan2(d.y, d.x))
    pitch = math.degrees(math.atan2(d.z, math.hypot(d.x, d.y)))
    pawn().get_controller().set_control_rotation(unreal.Rotator(0, pitch, yaw))


def phase():
    return gm().get_phase()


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
    unreal.SystemLibrary.execute_console_command(world(), "DisableAllScreenMessages")  # "lighting needs rebuild"
    g = gm()
    result("game_mode_is_NoirGameMode", isinstance(g, unreal.NoirGameMode), g.get_class().get_name() if g else None)
    if not isinstance(g, unreal.NoirGameMode):
        return
    yield 1.0
    progress = unreal.NoirProgressSubsystem.get(pawn())
    p("progress subsystem", progress)
    if progress:
        progress.on_level_completed.add_callable(lambda r: state["events"].append(
            {"level": str(r.level_id), "ms": r.time_milliseconds, "clues": r.clues_found}))

    enemies = actors("NoirEnemy")
    result("waiting_to_start", phase() == unreal.NoirRunPhase.WAITING_TO_START and g.get_run_time() == 0.0,
           "phase %s, time %.3f, enemies %d/%d" % (phase(), g.get_run_time(), g.get_enemies_remaining(), g.get_enemies_total()))
    result("enemies_registered", g.get_enemies_total() == len(enemies) and len(enemies) > 0,
           "game mode counts %d, level has %d" % (g.get_enemies_total(), len(enemies)))
    yield from shot("01_start_prompt")

    # Any key -> run starts (the controller calls StartRun; call it the same way)
    g.start_run()
    yield 1.0
    t = g.get_run_time()
    result("timer_runs", phase() == unreal.NoirRunPhase.RUNNING and 0.8 < t < 2.0, "after ~1 s: %.3f s" % t)
    yield from shot("02_hud_running")

    # Finish refused while enemies live
    pawn().get_editor_property("health").set_editor_property("invulnerable", True)
    finish = actors("BP_NoirFinishLine_C")
    if finish:
        teleport(finish[0].get_actor_location() + unreal.Vector(-400, 0, 0))
        yield 0.3
        teleport(finish[0].get_actor_location())
        yield 0.5
        result("finish_locked_until_clear", phase() == unreal.NoirRunPhase.RUNNING,
               "phase %s with %d enemies left" % (phase(), g.get_enemies_remaining()))
        yield from shot("03_finish_locked")
    else:
        result("finish_locked_until_clear", False, "no BP_NoirFinishLine in the map")

    # Enemy spots and shoots
    e0 = enemies[0]
    teleport(e0.get_actor_location() + unreal.Vector(-900, 0, 0))
    look_at(e0.get_actor_location())
    # Bullets fired at the spawn point when the run started may still be flying: wait for a new one.
    old_bullets = set(b.get_name() for b in actors("BP_NoirEnemyBullet_C"))
    seen_bullet = False
    waited = 0.0
    new_bullets = []
    while waited < 4.0:
        yield 0.0
        waited += unreal.GameplayStatics.get_world_delta_seconds(world())
        new_bullets = [b for b in actors("BP_NoirEnemyBullet_C") if b.get_name() not in old_bullets]
        if new_bullets:
            seen_bullet = True
            break
    yield 0.1  # bullet a little way out of the muzzle
    for b in new_bullets:
        m = b.get_editor_property("mesh")
        p("bullet at", b.get_actor_location(), "player at", pawn().get_actor_location(), "mesh",
          m.get_editor_property("static_mesh"), "visible", m.is_visible(), "scale", m.get_world_scale())
    yield from shot("04_enemy_shooting")
    result("enemy_shoots", seen_bullet and e0.is_alerted(), "alerted %s, bullet seen %s" % (e0.is_alerted(), seen_bullet))

    # Kill every enemy with the revolver
    cards = pawn().get_editor_property("card_component")
    revolver = unreal.load_asset("/Game/BPS/Player/Cards/DA_Card_Revolver")
    for i, e in enumerate(enemies):
        cards.try_add_card(revolver)
        teleport(e.get_actor_location() + unreal.Vector(-600, 0, 0))
        yield 0.1
        for _ in range(5):
            if e.is_dead():
                break
            look_at(e.get_editor_property("capsule").get_world_location())
            cards.start_attack()
            yield 0.0
            cards.stop_attack()
            yield 0.35
        p("enemy", i, "dead", e.is_dead(), "left", g.get_enemies_remaining())
        if i == 0:
            yield 0.2
            yield from shot("05_enemy_killed")
    result("card_kills_enemies", all(e.is_dead() for e in enemies) and g.is_level_cleared(),
           "dead %d/%d, remaining %d" % (sum(1 for e in enemies if e.is_dead()), len(enemies), g.get_enemies_remaining()))

    # Clue
    clues = actors("BP_NoirClue_C")
    if clues:
        teleport(clues[0].get_actor_location())
        yield 0.5
        result("clue_collected", g.get_clues_found() == 1, "%d/%d" % (g.get_clues_found(), g.get_clues_total()))
        yield from shot("06_clue")

    # Pause
    pc().set_menu_paused(True)
    yield 0.5
    t0 = g.get_run_time()
    yield from shot("07_pause")
    yield 0.5
    paused_ok = pc().is_menu_paused() and abs(g.get_run_time() - t0) < 0.01
    pc().set_menu_paused(False)
    yield 0.2
    result("pause_stops_timer", paused_ok and not pc().is_menu_paused(), "time held at %.3f" % t0)

    # Finish
    if finish:
        teleport(finish[0].get_actor_location() + unreal.Vector(-400, 0, 0))
        yield 0.3
        teleport(finish[0].get_actor_location())
        yield 1.0
        res = g.get_last_result()
        result("level_complete", phase() == unreal.NoirRunPhase.COMPLETED and res.time_milliseconds > 0,
               "phase %s, time %s ms, clues %d/%d" % (phase(), res.time_milliseconds, res.clues_found, res.clues_total))
        result("level_completed_event_fired", len(state["events"]) == 1, state["events"])
        yield from shot("08_level_complete")

    # Death -> restart
    pc().restart_run()
    yield 1.0
    yield from wait_for_world()
    yield 1.0
    g = gm()
    g.start_run()
    yield 0.3
    # The player takes MaxHits hits now (Taylor, 2026-12-05); kill outright here, hits are in noir_health_pie_test.py.
    pawn().get_editor_property("health").kill(None)
    yield 0.2
    died = phase() == unreal.NoirRunPhase.FAILED
    yield from shot("09_dead")
    yield 2.0
    yield from wait_for_world()
    yield 0.5
    result("death_restarts_level", died and gm().get_phase() == unreal.NoirRunPhase.WAITING_TO_START,
           "failed=%s, after reload phase %s" % (died, gm().get_phase()))

    # Main menu
    pc().go_to_main_menu()
    yield 3.0
    menu_gm = unreal.GameplayStatics.get_game_mode(world())
    result("main_menu_opens", menu_gm and menu_gm.get_class().get_name() == "NoirMenuGameMode",
           menu_gm.get_class().get_name() if menu_gm else None)
    yield from shot("10_main_menu")


def tick(dt):
    if state.get("busy") or state.get("done"):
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
        result("script_ran_to_end", False, traceback.format_exc().strip().splitlines()[-1])
        finish()
    finally:
        state["busy"] = False


def finish():
    state["done"] = True
    json.dump(RESULTS, open(D + "run_results.json", "w"), indent=2)
    p("DONE", sum(1 for r in RESULTS.values() if r["pass"]), "/", len(RESULTS), "passed")
    state["quit_wait"] = 3.0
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
        unreal.NoirTestLibrary.start_play_in_new_window(1280, 720)
        state["gen"] = run()


state["handle"] = unreal.register_slate_post_tick_callback(lambda dt: (boot_tick(dt), tick(dt)))
p("registered")
