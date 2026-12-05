# Scripted PIE check of the tutorial tips with the new player (default level L_0-2, the slide tip).
#   UnrealEditor.exe GameOff24.uproject -nosound <level path> -userdir=<own dir> -ExecCmds="py Tools/Tests/noir_tutorial_pie_test.py <level path>"
# 1. Walks into the first ANoirTutorialTrigger: the tip shows, the game pauses, the run timer holds.
# 2. Continue (what the button calls) closes it and unpauses; the trigger is gone.
# 3. Obstacle past the tip: from the same run-up spot, run straight on for 3 s standing, then again with a slide;
#    records how far each gets. The slide should get further if a low obstacle is there.
# 4. Tutorial card pickups (bShowTutorial) in the level: walking into one shows the card's tip.
# Writes <saved>/Tests/tutorial/<level>/out.txt, results.json, 01_tip.png, 02_slide.png, 03_card_tip.png, then quits.
import json
import math
import os
import sys
import traceback
import unreal

LEVEL = next((a for a in sys.argv[1:] if a.startswith("/Game/")), "/Game/Levels/Ch0/L_0-2")
NAME = LEVEL.split("/")[-1]
D = os.path.join(unreal.Paths.project_saved_dir(), "Tests", "tutorial", NAME) + "/"
os.makedirs(D, exist_ok=True)
RESULTS = {}
LOG = []
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
state = {"gen": None, "wait": 0.0, "hold": None}


def p(*a):
    s = " ".join(str(x) for x in a)
    LOG.append(s)
    unreal.log("NOIR_TUTORIAL: " + s)
    open(D + "out.txt", "w").write("\n".join(LOG))


def result(name, ok, detail):
    RESULTS[name] = {"pass": bool(ok), "detail": str(detail)}
    p("RESULT", name, "PASS" if ok else "FAIL", detail)


def world():
    return ues.get_game_world()


def pawn():
    return unreal.GameplayStatics.get_player_pawn(world(), 0)


def pc():
    return unreal.GameplayStatics.get_player_controller(world(), 0)


def move():
    return pawn().get_editor_property("character_movement")


def trace(a, b, ignore):
    hit = unreal.SystemLibrary.line_trace_single(world(), a, b, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, ignore,
                                                 unreal.DrawDebugTrace.NONE, True)
    if hit is None:
        return (False, None)
    t = hit.to_tuple()
    return (t[0], t[4])


def shot(name):
    yield 0.0
    size = unreal.NoirTestLibrary.save_viewport_with_ui(world(), D + name + ".png")
    p("screenshot", name, "%dx%d" % (size.x, size.y) if size.x else "FAILED")


def floor_spot(loc):
    half = pawn().get_editor_property("capsule_component").get_editor_property("capsule_half_height")
    for dz in (300.0, 800.0, 1500.0):
        hit, at = trace(loc + unreal.Vector(0, 0, dz), loc - unreal.Vector(0, 0, 2000), [pawn()])
        if hit:
            return unreal.Vector(loc.x, loc.y, at.z + half + 5.0)
    return loc


def place(loc, direction):
    pawn().set_actor_location(loc, False, True)
    move().set_editor_property("velocity", unreal.Vector(0, 0, 0))
    pc().set_control_rotation(unreal.Rotator(0, -5.0, math.degrees(math.atan2(direction.y, direction.x))))


def hold_tick(dt):
    h = state["hold"]
    if h and pawn():
        pawn().add_movement_input(h, 1.0, True)


def wait_for_world(timeout=60.0):
    t = 0.0
    while t < timeout:
        w = world()
        if w and unreal.GameplayStatics.get_player_pawn(w, 0):
            return True
        yield 0.2
        t += 0.2
    return False


def tip_widget():
    for w in unreal.ObjectIterator(unreal.NoirTutorialWidget):
        try:
            if w.is_in_viewport():
                return w
        except Exception:
            pass
    return None


def run():
    yield from wait_for_world()
    unreal.SystemLibrary.execute_console_command(world(), "DisableAllScreenMessages")
    g = unreal.GameplayStatics.get_game_mode(world())
    yield 1.0
    triggers = list(unreal.GameplayStatics.get_all_actors_of_class(world(), unreal.NoirTutorialTrigger))
    if not triggers:
        p("no tutorial triggers in", NAME, "- card tips only")
        g.start_run()
        yield 0.3
        pawn().get_editor_property("health").set_editor_property("invulnerable", True)
        yield from card_checks()
        return
    result("trigger_present", True, "%d tutorial triggers" % len(triggers))
    trig = triggers[0]
    tloc = trig.get_actor_location()
    radius = trig.get_editor_property("sphere").get_scaled_sphere_radius()
    start = pawn().get_actor_location()
    fins = list(unreal.GameplayStatics.get_all_actors_of_class(world(), unreal.NoirFinishLine))
    ahead = (fins[0].get_actor_location() if fins else tloc) - start
    direction = unreal.Vector(ahead.x, ahead.y, 0)
    direction = direction / max(direction.length(), 1.0)
    p("trigger", trig.get_actor_label(), tloc, "radius %.0f" % radius, "player start", start, "direction to finish", direction)

    g.start_run()
    yield 0.3
    pawn().get_editor_property("health").set_editor_property("invulnerable", True)

    # 1. Walk into the tip.
    runup = floor_spot(tloc - direction * (radius + 500.0))
    place(runup, direction)
    yield 0.2
    state["hold"] = direction
    t = 0.0
    while not pc().is_tutorial_showing() and t < 6.0:
        yield 0.1
        t += 0.1
    state["hold"] = None
    shown = pc().is_tutorial_showing()
    paused = unreal.GameplayStatics.is_game_paused(world())
    t0 = g.get_run_time()
    yield 1.0
    t1 = g.get_run_time()
    w = tip_widget()
    body = str(w.get_editor_property("body_text").get_text()) if w and w.get_editor_property("body_text") else None
    result("tip_shows_on_walk_in", shown and w is not None, "after %.1f s walking, text %r" % (t, body))
    result("game_paused_timer_holds", paused and abs(t1 - t0) < 0.001, "paused %s, run time %.3f -> %.3f over 1 s" % (paused, t0, t1))
    yield from shot("01_tip")

    # 2. Continue.
    if w:
        w.call_method("HandleContinue")
    yield 0.3
    t2 = g.get_run_time()
    yield 0.5
    t3 = g.get_run_time()
    gone = len(unreal.GameplayStatics.get_all_actors_of_class(world(), unreal.NoirTutorialTrigger)) < len(triggers)
    result("continue_closes_and_unpauses", not pc().is_tutorial_showing() and not unreal.GameplayStatics.is_game_paused(world())
           and t3 > t2, "showing %s, paused %s, timer %.3f -> %.3f, trigger gone %s" % (
               pc().is_tutorial_showing(), unreal.GameplayStatics.is_game_paused(world()), t2, t3, gone))

    # 3. Standing run vs slide past the tip spot.
    def along(loc):
        return (loc - tloc).dot(direction)

    out = {}
    for mode in ("run", "slide"):
        place(runup, direction)
        yield 0.3
        state["hold"] = direction
        yield 0.8  # get up to speed
        if mode == "slide":
            move().set_editor_property("wants_to_slide", True)
            pawn().crouch()
        best = along(pawn().get_actor_location())
        sliding_seen = False
        for k in range(30):
            yield 0.1
            best = max(best, along(pawn().get_actor_location()))
            sliding_seen = sliding_seen or move().is_sliding()
            if mode == "slide" and k == 6:
                yield from shot("02_slide")
        state["hold"] = None
        if mode == "slide":
            move().set_editor_property("wants_to_slide", False)
            pawn().un_crouch()
        out[mode] = {"furthest_past_tip_cm": round(best), "sliding_seen": sliding_seen,
                     "end": str(pawn().get_actor_location())}
        p(mode, out[mode])
    blocked = out["run"]["furthest_past_tip_cm"] < out["slide"]["furthest_past_tip_cm"] - 300
    result("slide_starts", out["slide"]["sliding_seen"], out["slide"])
    result("slide_gets_past_where_running_stops", blocked or out["run"]["furthest_past_tip_cm"] > 2000,
           "run %d cm, slide %d cm past the tip%s" % (out["run"]["furthest_past_tip_cm"], out["slide"]["furthest_past_tip_cm"],
                                                     "" if blocked else " (no low obstacle stopped the standing run)"))
    yield from card_checks()


def card_checks():
    """4. Tutorial card pickups."""
    tut_cards = [c for c in unreal.GameplayStatics.get_all_actors_of_class(world(), unreal.NoirCardPickup)
                 if c.get_editor_property("show_tutorial")]
    if tut_cards:
        c = tut_cards[0]
        card = c.get_editor_property("card")
        pawn().set_actor_location(c.get_actor_location(), False, True)
        yield 0.3
        w = tip_widget()
        txt = str(w.get_editor_property("body_text").get_text()) if w else None
        result("tutorial_card_shows_tip", pc().is_tutorial_showing() and bool(txt),
               "%s: %r" % (card.get_name() if card else None, txt))
        yield from shot("03_card_tip")
        pc().hide_tutorial()
        yield 0.2
    else:
        p("no tutorial card pickups in", NAME)


def tick(dt):
    if state.get("done"):
        return
    try:
        hold_tick(dt)
    except Exception:
        state["hold"] = None
    if state.get("busy"):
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
    state["hold"] = None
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
