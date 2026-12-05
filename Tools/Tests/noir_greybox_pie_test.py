# Scripted PIE pass over a greybox level built by Tools/Setup/greybox/noir_greybox_build.py (2026-12-05).
#   UnrealEditor.exe GameOff24.uproject <map> -userdir=<own dir> -ExecCmds="py Tools/Tests/noir_greybox_pie_test.py L_2-0"
# Checks: NoirGameMode + BP_NoirPlayer, the player spawns at the layout's start, enemies / cards / clues / finish
# placed = layout, the case is bound (suspects = layout), then:
#   screenshots from every camera spot in the layout (flying, invulnerable, run started so the HUD shows),
#   clue pickups reveal hints (suspects left goes down), killing the killer closes the case, the rest of the
#   enemies die (damage, not aim: Tools/Tests/noir_level_pie_test.py checks shooting), the finish completes the run.
# Writes <saved>/Tests/greybox/<level>/results.json, out.txt and NN_<view>.png, then quits.
import json
import os
import sys
import traceback
import unreal

sys.path.insert(0, os.path.join(unreal.Paths.project_dir(), "Tools", "Setup", "greybox"))
import greybox_levels  # noqa: E402

LEVEL_ID = next((a for a in sys.argv[1:] if a.startswith("L_")), "L_2-0")
LAYOUT = greybox_levels.build(LEVEL_ID)
D = os.path.join(unreal.Paths.project_saved_dir(), "Tests", "greybox", LEVEL_ID) + "/"
os.makedirs(D, exist_ok=True)
RESULTS = {}
LOG = []
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
state = {"gen": None, "wait": 0.0, "events": []}


def p(*a):
    s = " ".join(str(x) for x in a)
    LOG.append(s)
    unreal.log("NOIR_GREYBOX_PIE: " + s)
    open(D + "out.txt", "w").write("\n".join(LOG))


def result(name, ok, detail):
    RESULTS[name] = {"pass": bool(ok), "detail": str(detail)}
    p("RESULT", name, "PASS" if ok else "FAIL", detail)


def world():
    return ues.get_game_world()


def pawn():
    return unreal.GameplayStatics.get_player_pawn(world(), 0)


def V(xyz):
    return unreal.Vector(xyz[0] * 100.0, -xyz[1] * 100.0, xyz[2] * 100.0)


def shot(name):
    yield 0.0
    size = unreal.NoirTestLibrary.save_viewport_with_ui(world(), D + name + ".png")
    p("screenshot", name, "%dx%d" % (size.x, size.y) if size.x else "FAILED")


def actors_of(cls):
    return list(unreal.GameplayStatics.get_all_actors_of_class(world(), cls))


def fly_to(eye, yaw, pitch):
    pw = pawn()
    mc = pw.get_editor_property("character_movement")
    mc.set_movement_mode(unreal.MovementMode.MOVE_FLYING)
    mc.set_editor_property("velocity", unreal.Vector(0, 0, 0))
    cam_off = pw.get_editor_property("camera").get_world_location().z - pw.get_actor_location().z
    pw.set_actor_location(unreal.Vector(eye.x, eye.y, eye.z - cam_off), False, True)
    pw.get_controller().set_control_rotation(unreal.Rotator(roll=0.0, pitch=pitch, yaw=-yaw))


def walk_to(loc):
    pw = pawn()
    mc = pw.get_editor_property("character_movement")
    mc.set_movement_mode(unreal.MovementMode.MOVE_WALKING)
    pw.set_actor_location(loc, False, True)
    mc.set_editor_property("velocity", unreal.Vector(0, 0, 0))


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
    g = unreal.GameplayStatics.get_game_mode(world())
    pw = pawn()
    result("game_mode_and_pawn", isinstance(g, unreal.NoirGameMode) and isinstance(pw, unreal.NoirCharacter),
           "%s / %s" % (g.get_class().get_name() if g else None, pw.get_class().get_name() if pw else None))
    if not isinstance(g, unreal.NoirGameMode) or not isinstance(pw, unreal.NoirCharacter):
        return
    yield 1.0
    progress = unreal.NoirProgressSubsystem.get(pawn())
    if progress:
        progress.on_level_completed.add_callable(lambda r: state["events"].append(
            {"level": str(r.level_id), "ms": r.time_milliseconds, "outcome": str(r.case_outcome)}))

    start = V(LAYOUT.start["pos"])
    d = pw.get_actor_location() - start
    result("spawns_at_start", abs(d.x) < 100 and abs(d.y) < 100 and -50 < d.z < 250, "offset %s" % d)
    enemies = actors_of(unreal.NoirEnemy)
    clues = actors_of(unreal.NoirClue)
    cards = actors_of(unreal.NoirCardPickup)
    finishes = actors_of(unreal.NoirFinishLine)
    result("placed_as_layout",
           (len(enemies), len(clues), len(cards), len(finishes)) == (len(LAYOUT.enemies), len(LAYOUT.clues), len(LAYOUT.cards), 1),
           "enemies %d/%d clues %d/%d cards %d/%d finish %d" % (len(enemies), len(LAYOUT.enemies), len(clues), len(LAYOUT.clues),
                                                                len(cards), len(LAYOUT.cards), len(finishes)))
    case = g.get_editor_property("case")
    n_sus = len(LAYOUT.case["suspects"]) if LAYOUT.case else 0
    if n_sus:
        result("case_bound", case is not None and case.has_case() and case.get_suspects_total() == n_sus,
               "suspects %s/%d" % (case.get_suspects_total() if case else None, n_sus))
    else:
        result("no_case", case is None or not case.has_case(), "level has no case")
    tips = list(unreal.GameplayStatics.get_all_actors_of_class(world(), unreal.NoirTutorialTrigger))
    result("tips_placed", len(tips) == len(LAYOUT.tips), "%d/%d" % (len(tips), len(LAYOUT.tips)))
    yield from shot("00_start_screen")

    # Invulnerable before the run starts: an enemy near the start (L_5-0) can kill the player in the first
    # second, which restarts the level and destroys this game mode under the script.
    pw.get_editor_property("health").set_editor_property("invulnerable", True)
    g.start_run()
    yield 0.5
    result("run_started", g.get_phase() == unreal.NoirRunPhase.RUNNING, g.get_phase())

    for v in LAYOUT.views + [LAYOUT.overview()]:
        fly_to(V(v["pos"]), v["yaw"], v["pitch"])
        yield 0.6
        yield from shot("view_" + v["name"])

    # Clues: each pickup should clear suspects.
    before = case.get_suspects_left() if case else 0
    for i, c in enumerate(clues):
        walk_to(c.get_actor_location())
        yield 0.5
        p("clue", c.get_actor_label(), "suspects left", case.get_suspects_left() if case else None,
          "traits", [str(t) for t in case.get_revealed_trait_labels()] if case else None)
        if i == 0:
            yield from shot("10_after_clue")
    result("clues_collected", g.get_clues_found() == len(clues), "%d/%d" % (g.get_clues_found(), len(clues)))
    if case and n_sus:
        result("clues_clear_suspects", case.get_suspects_left() < before, "%d -> %d" % (before, case.get_suspects_left()))

    culprit = case.get_culprit_enemy() if case and n_sus else None
    if culprit:
        walk_to(culprit.get_actor_location() + unreal.Vector(-300, 0, 0))
        unreal.GameplayStatics.apply_damage(culprit, 1000.0, pawn().get_controller(), pawn(), unreal.DamageType)
        yield 0.5
        result("killer_closes_case", case.get_outcome() == unreal.NoirCaseOutcome.CLOSED,
               "%s: %s" % (str(case.get_culprit_name()), case.get_outcome()))
        yield from shot("11_case_closed")
    for e in enemies:
        if not e.is_dead() and e is not culprit:
            unreal.GameplayStatics.apply_damage(e, 1000.0, pawn().get_controller(), pawn(), unreal.DamageType)
            yield 0.05
    yield 0.3
    result("level_cleared", g.is_level_cleared(), "remaining %d" % g.get_enemies_remaining())

    # The tips: walk into the first one so its card is on a screenshot (the tick closes it).
    if tips:
        walk_to(tips[0].get_actor_location())
        yield 1.0
    result("tips_work", not tips or state.get("tips_seen", 0) > 0, "tips shown %d" % state.get("tips_seen", 0))
    walk_to(finishes[0].get_actor_location())
    yield 1.0
    res = g.get_last_result()
    result("level_complete", g.get_phase() == unreal.NoirRunPhase.COMPLETED and len(state["events"]) == 1
           and state["events"][0]["level"] == LEVEL_ID, "phase %s, events %s" % (g.get_phase(), state["events"]))
    yield from shot("12_complete")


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
        pc = unreal.GameplayStatics.get_player_controller(world(), 0) if world() else None
        if pc and hasattr(pc, "is_tutorial_showing") and pc.is_tutorial_showing():
            state["tips_seen"] = state.get("tips_seen", 0) + 1
            if state["tips_seen"] == 1:
                unreal.NoirTestLibrary.save_viewport_with_ui(world(), D + "05_tutorial_tip.png")
            p("tutorial tip showing; closing it")
            pc.hide_tutorial()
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
    json.dump(RESULTS, open(D + "results.json", "w"), indent=2)
    p("DONE", LEVEL_ID, sum(1 for r in RESULTS.values() if r["pass"]), "/", len(RESULTS), "passed")
    state["quit_wait"] = 2.0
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
p("registered", LEVEL_ID)
