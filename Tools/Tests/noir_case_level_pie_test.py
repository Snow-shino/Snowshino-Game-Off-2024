# Scripted PIE check of a real level's case (Docs/Features/cases.md), e.g. L_0-1.
#   UnrealEditor.exe GameOff24.uproject <level path> -userdir=<own dir> -ExecCmds="py <repo>/Tools/Tests/noir_case_level_pie_test.py <level path>"
# Random killer (as in play). Checks: case bound with every suspect, enemy total = gunmen + 1, every clue collected,
# killer exposed after the clues (if the clues suffice), gunmen + killer killed with the revolver (teleport) -> Closed,
# finish -> Completed with case outcome Closed. Teleporting: a functional check, not a route check.
# Writes <saved>/Tests/case_levels/<level>/results.json, out.txt, 01_start / 02_clue / 03_exposed / 04_complete .png.
import json
import math
import os
import sys
import traceback
import unreal

LEVEL = next((a for a in sys.argv[1:] if a.startswith("/Game/")), "/Game/Levels/Ch0/L_0-1")
NAME = LEVEL.split("/")[-1]
D = os.path.join(unreal.Paths.project_saved_dir(), "Tests", "case_levels", NAME) + "/"
os.makedirs(D, exist_ok=True)
RESULTS = {}
LOG = []
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
state = {"gen": None, "wait": 0.0}
O = unreal.NoirCaseOutcome


def p(*a):
    s = " ".join(str(x) for x in a)
    LOG.append(s)
    unreal.log("NOIR_CASE_LEVEL_PIE: " + s)
    open(D + "out.txt", "w").write("\n".join(LOG))


def result(name, ok, detail):
    RESULTS[name] = {"pass": bool(ok), "detail": str(detail)}
    p("RESULT", name, "PASS" if ok else "FAIL", detail)


def world():
    return ues.get_game_world()


def pawn():
    return unreal.GameplayStatics.get_player_pawn(world(), 0)


def shot(name):
    yield 0.05
    size = unreal.NoirTestLibrary.save_viewport_with_ui(world(), D + name + ".png")
    p("screenshot", name, "%dx%d" % (size.x, size.y) if size.x else "FAILED")


def trace(a, b, ignore):
    hit = unreal.SystemLibrary.line_trace_single(world(), a, b, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, ignore,
                                                 unreal.DrawDebugTrace.NONE, True)
    if hit is None:
        return (False, None)
    t = hit.to_tuple()
    return (t[0], t[4])


def look_at(target):
    cam = pawn().get_editor_property("camera").get_world_location()
    d = target - cam
    pawn().get_controller().set_control_rotation(
        unreal.Rotator(0, math.degrees(math.atan2(d.z, math.hypot(d.x, d.y))), math.degrees(math.atan2(d.y, d.x))))


def teleport(loc):
    pawn().set_actor_location(loc, False, True)
    pawn().get_editor_property("character_movement").set_editor_property("velocity", unreal.Vector(0, 0, 0))


def clear_spot_near(target_actor, target_loc, dists=(400.0, 250.0, 600.0, 150.0, 900.0, 1500.0)):
    ignore = [pawn(), target_actor]
    half = pawn().get_editor_property("capsule_component").get_editor_property("capsule_half_height")
    eye = pawn().get_editor_property("camera").get_world_location().z - pawn().get_actor_location().z
    for dist in dists:
        for k in range(16):
            ang = math.radians(k * 22.5)
            for dz in (0.0, 300.0, -300.0):
                probe = target_loc + unreal.Vector(math.cos(ang) * dist, math.sin(ang) * dist, dz + 150.0)
                down, floor = trace(probe, probe - unreal.Vector(0, 0, 800), ignore)
                if not down:
                    continue
                center = unreal.Vector(probe.x, probe.y, floor.z + half + 5.0)
                if trace(unreal.Vector(probe.x, probe.y, floor.z + 5.0), center + unreal.Vector(0, 0, half), ignore)[0]:
                    continue
                if trace(center + unreal.Vector(0, 0, eye), target_loc, ignore)[0]:
                    continue
                return center
    return None


def kill(e):
    cards = pawn().get_editor_property("card_component")
    revolver = unreal.load_asset("/Game/BPS/Player/Cards/DA_Card_Revolver")
    target = e.get_editor_property("capsule").get_world_location()
    spot = clear_spot_near(e, target)
    if spot:
        teleport(spot)
        yield 0.1
        for _ in range(6):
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


def run():
    t = 0.0
    while t < 60.0 and not (world() and pawn() and isinstance(unreal.GameplayStatics.get_game_mode(world()), unreal.NoirGameMode)):
        yield 0.2
        t += 0.2
    yield 1.0
    g = unreal.GameplayStatics.get_game_mode(world())
    case = g.get_editor_property("case")
    unreal.SystemLibrary.execute_console_command(world(), "DisableAllScreenMessages")
    enemies = list(unreal.GameplayStatics.get_all_actors_of_class(world(), unreal.NoirEnemy))
    sus = [e for e in enemies if e.is_suspect()]
    gun = [e for e in enemies if not e.is_suspect()]
    n_case = len(case.get_case().get_editor_property("suspects")) if case.get_case() else 0
    result("case_bound", case.has_case() and len(sus) == n_case and n_case >= 2,
           "has_case %s, bound %d of %d" % (case.has_case(), len(sus), n_case))
    result("enemy_count", g.get_enemies_total() == len(gun) + 1, "total %d, gunmen %d" % (g.get_enemies_total(), len(gun)))
    if sus:
        spot = clear_spot_near(sus[0], sus[0].get_actor_location(), (900.0, 600.0, 1500.0))
        if spot:
            teleport(spot)
            yield 0.1
            look_at(sus[0].get_actor_location())
    yield from shot("01_start")

    g.start_run()
    yield 0.3
    pawn().get_editor_property("health").set_editor_property("invulnerable", True)
    if NAME == "L_0-1":
        # The first mover in the long gallery must stay a regular hostile
        # regardless of which suspect is picked as the killer.
        mover, = [e for e in gun if e.get_editor_property("enemy_data").get_name() == "DA_Enemy_Strafer"]
        origin = mover.get_actor_location()
        spot = clear_spot_near(mover, origin, (1250.0, 900.0, 600.0))
        result("gallery_sightline", spot is not None, str(spot))
        if spot:
            teleport(spot)
            yield 0.1
            look_at(origin)
            yield from shot("01_gallery")
            fired = False
            travel = 0.0
            for _ in range(60):
                travel = max(travel, (mover.get_actor_location() - origin).length())
                if not fired and any(b.get_owner() == mover for b in
                                     unreal.GameplayStatics.get_all_actors_of_class(world(), unreal.NoirEnemyProjectile)):
                    fired = True
                    yield from shot("01_pressure")
                yield 0.05
            result("gallery_movement", travel > 100, "%.1f cm from first observation" % travel)
            result("gallery_shot", fired, "projectile observed %s" % fired)
    killer = case.get_culprit_enemy()
    p("killer", killer.get_actor_label() if killer else None, case.get_culprit_name())
    clues = list(unreal.GameplayStatics.get_all_actors_of_class(world(), unreal.NoirClue))
    for c in clues:
        teleport(c.get_actor_location())
        yield 0.4
    yield from shot("02_clue")
    result("clues_collected", g.get_clues_found() == len(clues), "%d/%d, suspects left %d, revealed %s" % (
        g.get_clues_found(), len(clues), case.get_suspects_left(), [str(x) for x in case.get_revealed_trait_labels()]))
    if clues:
        result("killer_exposed_by_clues", case.is_culprit_exposed(), "suspects left %d" % case.get_suspects_left())
    if killer:
        spot = clear_spot_near(killer, killer.get_actor_location(), (900.0, 600.0, 1500.0))
        if spot:
            teleport(spot)
            yield 0.1
            look_at(killer.get_actor_location())
            yield 0.3
            yield from shot("03_exposed")

    forced = []
    for e in gun + ([killer] if killer else []):
        if (yield from kill(e)):
            forced.append(e.get_actor_label())
    result("case_closed_and_cleared", case.get_outcome() == O.CLOSED and g.is_level_cleared(),
           "outcome %s, remaining %d, forced %s" % (case.get_outcome(), g.get_enemies_remaining(), forced))
    result("innocents_alive", all(not s.is_dead() for s in sus if s != killer), "")

    fin = unreal.GameplayStatics.get_all_actors_of_class(world(), unreal.NoirFinishLine)
    if fin:
        teleport(fin[0].get_actor_location())
        yield 1.0
    r = g.get_last_result()
    result("level_complete_closed", g.get_phase() == unreal.NoirRunPhase.COMPLETED and r.case_outcome == O.CLOSED,
           "phase %s, outcome %s, killer %s, time %.2f" % (g.get_phase(), r.case_outcome, r.culprit_name, r.time_seconds))
    yield from shot("04_complete")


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
    p("DONE", NAME, sum(1 for r in RESULTS.values() if r["pass"]), "/", len(RESULTS), "passed")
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
p("registered", LEVEL)
