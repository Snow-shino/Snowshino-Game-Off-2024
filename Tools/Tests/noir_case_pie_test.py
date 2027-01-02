# Scripted PIE check of the solve-the-case rules in L_CaseTest (Docs/Features/cases.md).
#   UnrealEditor.exe GameOff24.uproject /Game/Levels/Test/L_CaseTest -userdir=<own dir> -ExecCmds="py <repo>/Tools/Tests/noir_case_pie_test.py"
# Run 1 (killer forced to "lefty" = horns + hooves): suspects hold fire, clue 1 clears 2 suspects, clue 2 exposes the killer,
#   the exposed killer shoots, kill gunmen + killer -> CASE CLOSED, finish -> result Closed, no penalty.
# Run 2 (level reloaded, killer "deacon"): kill an innocent -> CASE COLD, killer gone, exit opens after the gunmen,
#   result Cold with +10 s in the time.
# Writes <saved>/Tests/case/results.json, out.txt and NN_*.png (1280x720 with UI), then quits.
import json
import math
import os
import traceback
import unreal

D = os.path.join(unreal.Paths.project_saved_dir(), "Tests", "case") + "/"
os.makedirs(D, exist_ok=True)
RESULTS = {}
LOG = []
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
state = {"gen": None, "wait": 0.0}
S = unreal.NoirSuspectState
O = unreal.NoirCaseOutcome


def p(*a):
    s = " ".join(str(x) for x in a)
    LOG.append(s)
    unreal.log("NOIR_CASE_PIE: " + s)
    open(D + "out.txt", "w").write("\n".join(LOG))


def result(name, ok, detail):
    RESULTS[name] = {"pass": bool(ok), "detail": str(detail)}
    p("RESULT", name, "PASS" if ok else "FAIL", detail)


def world():
    return ues.get_game_world()


def gm():
    return unreal.GameplayStatics.get_game_mode(world())


def pawn():
    return unreal.GameplayStatics.get_player_pawn(world(), 0)


def shot(name):
    yield 0.05
    size = unreal.NoirTestLibrary.save_viewport_with_ui(world(), D + name + ".png")
    p("screenshot", name, "%dx%d" % (size.x, size.y) if size.x else "FAILED")


def look_at(target):
    cam = pawn().get_editor_property("camera").get_world_location()
    d = target - cam
    pawn().get_controller().set_control_rotation(
        unreal.Rotator(0, math.degrees(math.atan2(d.z, math.hypot(d.x, d.y))), math.degrees(math.atan2(d.y, d.x))))


def teleport(loc):
    pawn().set_actor_location(loc, False, True)
    pawn().get_editor_property("character_movement").set_editor_property("velocity", unreal.Vector(0, 0, 0))


def wait_for_pawn(old=None, timeout=60.0):
    t = 0.0
    while t < timeout:
        w = world()
        pw = unreal.GameplayStatics.get_player_pawn(w, 0) if w else None
        if pw and pw != old and isinstance(unreal.GameplayStatics.get_game_mode(w), unreal.NoirGameMode):
            return True
        yield 0.2
        t += 0.2
    return False


def enemies():
    return list(unreal.GameplayStatics.get_all_actors_of_class(world(), unreal.NoirEnemy))


def suspects():
    return [e for e in enemies() if e.is_suspect()]


def gunmen():
    return [e for e in enemies() if not e.is_suspect()]


def clues():
    return sorted(unreal.GameplayStatics.get_all_actors_of_class(world(), unreal.NoirClue), key=lambda c: c.get_name())


def kill(e, use_revolver=True):
    """Stand near e, shoot it with the revolver; fall back to damage (reported) if 6 shots miss."""
    cards = pawn().get_editor_property("card_component")
    revolver = unreal.load_asset("/Game/BPS/Player/Cards/DA_Card_Revolver")
    target = e.get_editor_property("capsule").get_world_location()
    teleport(target + unreal.Vector(-400, 0, 50))
    yield 0.1
    for _ in range(6 if use_revolver else 0):
        if e.is_dead():
            break
        cards.try_add_card(revolver)
        look_at(e.get_editor_property("capsule").get_world_location())
        cards.start_attack()
        yield 0.0
        cards.stop_attack()
        yield 0.35
    forced = not e.is_dead()
    if forced:
        unreal.GameplayStatics.apply_damage(e, 1000.0, pawn().get_controller(), pawn(), unreal.DamageType)
        yield 0.1
    return forced


def overview():
    """Stand back from the suspects' row and look at it."""
    teleport(unreal.Vector(-2100, 0, pawn().get_actor_location().z))
    yield 0.1
    look_at(unreal.Vector(-900, 0, pawn().get_actor_location().z + 20))
    yield 0.2


def one_run(killer, wrong_kill):
    tag = "cold" if wrong_kill else "closed"
    g = gm()
    case = g.get_editor_property("case")
    unreal.SystemLibrary.execute_console_command(world(), "DisableAllScreenMessages")
    sus = suspects()
    result(tag + "_suspects_bound", case.has_case() and len(sus) == 4 and case.get_suspects_total() == 4,
           "has_case %s, bound %d, suspect enemies %d" % (case.has_case(), case.get_suspects_total(), len(sus)))
    result(tag + "_enemy_count", g.get_enemies_total() == 3, "total %d (2 gunmen + the killer)" % g.get_enemies_total())
    if not wrong_kill:
        yield from overview()
        yield from shot("01_start_brief")
    case.set_forced_culprit(killer)
    g.start_run()
    yield 0.3
    pawn().get_editor_property("health").set_editor_property("invulnerable", True)
    culprit = case.get_culprit_enemy()
    result(tag + "_killer_forced", culprit is not None and culprit.get_actor_label() == "Suspect_" + killer,
           culprit.get_actor_label() if culprit else None)

    if not wrong_kill:
        # Suspects hold fire: stand in front of them for 2.5 s.
        yield from overview()
        yield 2.5
        result("suspects_hold_fire", not any(s.is_alerted() for s in sus) and not pawn().get_editor_property("health").is_dead(),
               "alerted: %s" % [s.get_actor_label() for s in sus if s.is_alerted()])
        yield from shot("02_suspects")

        cl = clues()
        teleport(cl[0].get_actor_location())
        yield 0.4
        left1 = case.get_suspects_left()
        traits1 = [str(t) for t in case.get_revealed_trait_labels()]
        yield from overview()
        yield from shot("03_clue1")
        result("clue1_clears_two", left1 == 2, "left %d, revealed %s" % (left1, traits1))
        teleport(cl[1].get_actor_location())
        yield 0.4
        traits2 = [str(t) for t in case.get_revealed_trait_labels()]
        result("clue2_exposes_killer", case.is_culprit_exposed() and case.get_suspects_left() == 1
               and culprit.get_suspect_state() == S.EXPOSED,
               "left %d, revealed %s, killer state %s" % (case.get_suspects_left(), traits2, culprit.get_suspect_state()))
        innocents = [s for s in sus if s != culprit]
        result("innocents_cleared", all(s.get_suspect_state() == S.CLEARED for s in innocents),
               [str(s.get_suspect_state()) for s in innocents])
        # The wide overview lines up the left gunman with Lefty. Test a clear lane.
        target = culprit.get_actor_location()
        teleport(target + unreal.Vector(-450, 0, 0))
        yield 0.1
        look_at(target)
        fired = False
        for _ in range(60):
            if any(b.get_owner() == culprit for b in unreal.GameplayStatics.get_all_actors_of_class(
                    world(), unreal.NoirEnemyProjectile)):
                fired = True
                break
            yield 0.0
        result("exposed_killer_shoots", fired, "projectile observed %s" % fired)
        yield from shot("04_exposed")
        health = pawn().get_editor_property("health")
        before = pawn().get_hits_left()
        health.set_editor_property("invulnerable", False)
        yield 0.25
        health.set_editor_property("invulnerable", True)
        after = pawn().get_hits_left()
        result("projectile_damage", after == before - 1, "hits %d -> %d" % (before, after))
        yield from shot("04b_hit")

        forced = []
        for e in gunmen() + [culprit]:
            if (yield from kill(e)):
                forced.append(e.get_actor_label())
        result("case_closed", case.get_outcome() == O.CLOSED and g.is_level_cleared(),
               "outcome %s, remaining %d, forced kills %s" % (case.get_outcome(), g.get_enemies_remaining(), forced))
        yield from shot("05_closed")
    else:
        innocent = [s for s in sus if s != culprit][0]
        yield from kill(innocent)
        yield 0.2
        result("wrong_kill_goes_cold", case.get_outcome() == O.COLD and culprit.get_suspect_state() == S.FLED
               and not culprit.get_actor_enable_collision(), "outcome %s, killer state %s, collision %s" % (
                   case.get_outcome(), culprit.get_suspect_state(), culprit.get_actor_enable_collision()))
        result("cold_exit_waits_for_gunmen", not g.is_level_cleared() and g.get_enemies_remaining() == 2,
               "remaining %d" % g.get_enemies_remaining())
        yield from overview()
        yield from shot("06_cold")
        for e in gunmen():
            yield from kill(e)
        result("cold_then_cleared", g.is_level_cleared(), "remaining %d" % g.get_enemies_remaining())

    run_time = g.get_run_time()
    fin = unreal.GameplayStatics.get_all_actors_of_class(world(), unreal.NoirFinishLine)[0]
    teleport(fin.get_actor_location())
    yield 1.0
    r = g.get_last_result()
    want = O.COLD if wrong_kill else O.CLOSED
    pen = 10.0 if wrong_kill else 0.0
    result(tag + "_result", g.get_phase() == unreal.NoirRunPhase.COMPLETED and r.case_outcome == want
           and abs(r.penalty_seconds - pen) < 0.01 and r.time_seconds >= run_time + pen - 0.01
           and str(r.culprit_name) != "",
           "phase %s, outcome %s, killer %s, penalty %.1f, time %.2f (run %.2f)" % (
               g.get_phase(), r.case_outcome, r.culprit_name, r.penalty_seconds, r.time_seconds, run_time))
    yield from shot("07_complete_cold" if wrong_kill else "05b_complete_closed")


def run():
    ok = yield from wait_for_pawn()
    if not ok:
        result("pie_started", False, "no pawn / NoirGameMode")
        return
    yield 1.0
    yield from one_run("lefty", wrong_kill=False)
    old = pawn()
    gm().restart_level()
    ok = yield from wait_for_pawn(old)
    result("reloaded", ok, "level reloaded for the cold run")
    yield 1.0
    yield from one_run("deacon", wrong_kill=True)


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
    json.dump(RESULTS, open(D + "results.json", "w"), indent=2)
    p("DONE", sum(1 for r in RESULTS.values() if r["pass"]), "/", len(RESULTS), "passed")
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
p("registered")
