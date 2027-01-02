# Scripted PIE check that a real level runs on the C++ systems (after Tools/Setup/noir_migrate_level.py).
#   UnrealEditor.exe GameOff24.uproject -nosound <level path> -userdir=<own dir> -ExecCmds="py Tools/Tests/noir_level_pie_test.py <level path>"
# Checks: NoirGameMode + BP_NoirPlayer, enemies counted = enemies placed, no old Blueprint actors left, run starts,
# every enemy killed with the revolver (teleport to a clear spot near it, aim, shoot), every clue collected,
# finish reached -> Completed. Teleporting makes this a functional check, not a movement check; the log notes how
# high each enemy/clue/finish sits above the floor under it, as a hint for spots normal movement can't reach.
# Writes <saved>/Tests/levels/<level>/results.json, out.txt and 01_start / 02_kill / 03_complete .png, then quits.
import json
import math
import os
import sys
import traceback
import unreal

LEVEL = next((a for a in sys.argv[1:] if a.startswith("/Game/")), "/Game/Levels/Ch0/L_0-0")
NAME = LEVEL.split("/")[-1]
D = os.path.join(unreal.Paths.project_saved_dir(), "Tests", "levels", NAME) + "/"
os.makedirs(D, exist_ok=True)
RESULTS = {}
LOG = []
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
state = {"gen": None, "wait": 0.0, "events": []}
OLD_CLASSES = ("CBP_Enemy_C", "BP_FinishLine_C", "BP_Clues_C", "PBP_PickupAbility_C", "PBP_PickupAbilityTUT_C", "BP_TutorialSlide_C")


def p(*a):
    s = " ".join(str(x) for x in a)
    LOG.append(s)
    unreal.log("NOIR_LEVEL_PIE: " + s)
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
    yield 0.0
    size = unreal.NoirTestLibrary.save_viewport_with_ui(world(), D + name + ".png")
    p("screenshot", D + name + ".png", "%dx%d" % (size.x, size.y) if size.x else "FAILED")


def actors_of(cls):
    return list(unreal.GameplayStatics.get_all_actors_of_class(world(), cls))


def by_class_name(name):
    return [a for a in unreal.GameplayStatics.get_all_actors_of_class(world(), unreal.Actor) if a.get_class().get_name() == name]


def trace(a, b, ignore):
    hit = unreal.SystemLibrary.line_trace_single(world(), a, b, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, ignore,
                                                 unreal.DrawDebugTrace.NONE, True)
    if hit is None:  # no blocking hit
        return (False, None, None)
    t = hit.to_tuple()
    return (t[0], t[4], t[9] if len(t) > 9 else None)


def height_above_floor(loc, ignore):
    blocked, at, _ = trace(loc, loc - unreal.Vector(0, 0, 5000), ignore)
    return (loc.z - at.z) if blocked else None


def look_at(target):
    cam = pawn().get_editor_property("camera").get_world_location()
    d = target - cam
    yaw = math.degrees(math.atan2(d.y, d.x))
    pitch = math.degrees(math.atan2(d.z, math.hypot(d.x, d.y)))
    pawn().get_controller().set_control_rotation(unreal.Rotator(0, pitch, yaw))


def clear_spot_near(target_actor, target_loc, distances=(400., 250., 600., 150., 900., 1500.)):
    """A spot 150-1500 cm from the target, standing on a floor, with room for the capsule and a clear line
    from the camera (eye) height to the target."""
    ignore = [pawn(), target_actor]
    half = pawn().get_editor_property("capsule_component").get_editor_property("capsule_half_height")
    eye = pawn().get_editor_property("camera").get_world_location().z - pawn().get_actor_location().z
    for dist in distances:
        for k in range(16):
            ang = math.radians(k * 22.5)
            for dz in (0.0, 300.0, -300.0):
                probe = target_loc + unreal.Vector(math.cos(ang) * dist, math.sin(ang) * dist, dz + 150.0)
                down, floor, _ = trace(probe, probe - unreal.Vector(0, 0, 800), ignore)
                if not down:
                    continue
                center = unreal.Vector(probe.x, probe.y, floor.z + half + 5.0)
                if trace(unreal.Vector(probe.x, probe.y, floor.z + 5.0), center + unreal.Vector(0, 0, half), ignore)[0]:
                    continue  # no headroom
                if trace(center + unreal.Vector(0, 0, eye), target_loc, ignore)[0]:
                    continue  # can't see the target
                return center
    return None


def teleport(loc):
    pawn().set_actor_location(loc, False, True)
    mc = pawn().get_editor_property("character_movement")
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


def check_pressure(g, enemies, role):
    guard, = [e for e in enemies if e.get_editor_property("enemy_data").get_name() == "DA_Enemy_" + role]
    target = guard.get_actor_location()
    distances = (3000., 2400., 1800., 1500., 1200., 900., 600.) if role == "Sniper" else (1500., 1200., 900., 600., 400.)
    spot = clear_spot_near(guard, target, distances)
    result("pressure_sightline", spot is not None, str(spot))
    if not spot:
        return
    teleport(spot)
    yield .1
    look_at(target)
    seen = {}
    peak = 0
    speed = 0.
    start = g.get_run_time()
    for _ in range(600):
        now = g.get_run_time()
        if now - start >= 4.0:
            break
        for bullet in actors_of(unreal.NoirEnemyProjectile):
            if bullet.get_owner() == guard:
                seen.setdefault(bullet.get_path_name(), now)
                speed = max(speed, bullet.get_velocity().length())
        peak = max(peak, sum(now - t <= .6 for t in seen.values()))
        if peak >= 4 or (role == "Sniper" and seen):
            break
        yield 0.0
    yield from shot("01_" + role)
    if role == "Typewriter":
        result("four_round_burst", peak == 4, "%d distinct rounds within 0.6 s" % peak)
    else:
        result("sniper_shot", speed >= 5900, "%.1f cm/s" % speed)


def run():
    yield from wait_for_world()
    unreal.SystemLibrary.execute_console_command(world(), "DisableAllScreenMessages")
    g = gm()
    pw = pawn()
    result("game_mode_and_pawn", isinstance(g, unreal.NoirGameMode) and isinstance(pw, unreal.NoirCharacter),
           "%s / %s" % (g.get_class().get_name() if g else None, pw.get_class().get_name() if pw else None))
    if not isinstance(g, unreal.NoirGameMode) or not isinstance(pw, unreal.NoirCharacter):
        return
    yield 1.0
    progress = unreal.NoirProgressSubsystem.get(pawn())
    if progress:
        progress.on_level_completed.add_callable(lambda r: state["events"].append(
            {"level": str(r.level_id), "ms": r.time_milliseconds, "clues": r.clues_found}))

    enemies = actors_of(unreal.NoirEnemy)
    clues = actors_of(unreal.NoirClue)
    finishes = actors_of(unreal.NoirFinishLine)
    pickups = actors_of(unreal.NoirCardPickup)
    old = [a.get_class().get_name() for a in unreal.GameplayStatics.get_all_actors_of_class(world(), unreal.Actor)
           if a.get_class().get_name() in OLD_CLASSES]
    result("no_old_actors", not old, old or "none")
    # A case's suspects count as one enemy (the killer) in total (Docs/Features/cases.md).
    n_sus = len([e for e in enemies if e.is_suspect()])
    want = len(enemies) - n_sus + (1 if n_sus else 0)
    result("enemies_counted", g.get_enemies_total() == want,
           "game mode %d, placed %d (%d suspects)" % (g.get_enemies_total(), len(enemies), n_sus))
    result("finish_present", len(finishes) > 0, "%d finish, %d clues, %d card pickups" % (len(finishes), len(clues), len(pickups)))
    ign = [pawn()]
    for a in enemies + clues + finishes:
        h = height_above_floor(a.get_actor_location(), ign + [a])
        p("placement", a.get_actor_label(), a.get_class().get_name(), a.get_actor_location(), "above floor", "%.0f" % h if h is not None else "no floor")
    p("player start", pawn().get_actor_location())
    yield from shot("01_start")

    # Invulnerable before the run starts: an enemy near the start can kill the player at once (L_6-0).
    pawn().get_editor_property("health").set_editor_property("invulnerable", True)
    g.start_run()
    yield 0.5
    result("run_started", g.get_phase() == unreal.NoirRunPhase.RUNNING, g.get_phase())

    # Clues first: killing the last enemy can complete the run (a finish next to it), and a completed run
    # takes no clues.
    for c in clues:
        teleport(c.get_actor_location())
        yield 0.4
    result("clues_collected", g.get_clues_found() == len(clues), "%d/%d" % (g.get_clues_found(), len(clues)))

    role = {"L_0-2": "Typewriter", "L_0-3": "Sniper", "L_1-0": "Typewriter", "L_1-1": "Typewriter"}.get(NAME)
    if role:
        yield from check_pressure(g, enemies, role)

    cards = pawn().get_editor_property("card_component")
    revolver = unreal.load_asset("/Game/BPS/Player/Cards/DA_Card_Revolver")
    shot_kill = False
    forced = []
    fled = []
    for i, e in enumerate(enemies):
        target = e.get_editor_property("capsule").get_world_location()
        spot = clear_spot_near(e, target)
        if spot is None:
            p("enemy", i, e.get_actor_label(), "no clear spot found near", target)
        else:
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
        if not e.is_dead() and e.get_suspect_state() == unreal.NoirSuspectState.FLED:
            # Case rule: kill the wrong suspects and the killer flees (hidden, can't be shot). Not a miss.
            p("enemy", i, e.get_actor_label(), "fled (case rule), skipped")
            fled.append(e.get_actor_label())
            continue
        if not e.is_dead():
            forced.append(e.get_actor_label())
            unreal.GameplayStatics.apply_damage(e, 1000.0, pawn().get_controller(), pawn(), unreal.DamageType)
            yield 0.1
        p("enemy", i, e.get_actor_label(), "dead", e.is_dead(), "by revolver", e.get_actor_label() not in forced,
          "left", g.get_enemies_remaining())
        if not shot_kill and e.get_actor_label() not in forced:
            shot_kill = True
            yield 0.15
            yield from shot("02_kill")
    result("revolver_kills_enemies", not forced and all(e.is_dead() or e.get_actor_label() in fled for e in enemies),
           "%d/%d by revolver%s" % (len(enemies) - len(forced) - len(fled), len(enemies) - len(fled),
                                     ((", forced: %s" % forced) if forced else "") + ((", fled: %s" % fled) if fled else "")))
    result("level_cleared", g.is_level_cleared(), "remaining %d" % g.get_enemies_remaining())

    if finishes:
        f = finishes[0]
        teleport(f.get_actor_location())
        yield 1.0
        res = g.get_last_result()
        result("level_complete", g.get_phase() == unreal.NoirRunPhase.COMPLETED,
               "phase %s, time %s ms, clues %d/%d, level id %s" % (g.get_phase(), res.time_milliseconds, res.clues_found,
                                                                   res.clues_total, res.level_id))
        result("level_completed_event", len(state["events"]) == 1 and state["events"][0]["level"] == NAME, state["events"])
        yield from shot("03_complete")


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
            p("tutorial tip popped up (a kill spot is inside a tutorial trigger); closing it")
            pc.hide_tutorial()  # Tools/Tests/noir_tutorial_pie_test.py tests the tips themselves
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
