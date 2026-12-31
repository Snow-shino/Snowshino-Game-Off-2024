# Scripted PIE test for player health, the red hit vignette and the strafe snap (Taylor, 2026-12-05) in L_RunTest.
# UnrealEditor.exe GameOff24.uproject -nosound /Game/Levels/Test/L_RunTest -userdir=<own dir> -ExecCmds="py <this file>"
# Checks: a real enemy bullet takes one hit (not a kill); hit grace; MaxHits hits to die; vignette shows on a hit,
# fades, stays on low health; strafe from standing, left/right flip and strafing out of a slide vs. boost off.
# Writes <saved dir>/Tests/health/health_out.txt + health_results.json and NN_*.png there, then quits.
import json
import math
import os
import traceback
import unreal

D = os.path.join(unreal.Paths.project_saved_dir(), "Tests", "health") + "/"
os.makedirs(D, exist_ok=True)
RESULTS = {}
LOG = []
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
state = {"gen": None, "wait": 0.0, "hold": None, "dt": 0.016}
LANE = unreal.Vector(-3200, 0, 120)  # flat run lane in L_RunTest, +X


def p(*a):
    s = " ".join(str(x) for x in a)
    LOG.append(s)
    unreal.log("NOIR_HEALTH_PIE: " + s)
    open(D + "health_out.txt", "w").write("\n".join(LOG))


def result(name, ok, detail):
    RESULTS[name] = {"pass": bool(ok), "detail": str(detail)}
    p("RESULT", name, "PASS" if ok else "FAIL", detail)


def world():
    return ues.get_game_world()


def pawn():
    return unreal.GameplayStatics.get_player_pawn(world(), 0)


def move():
    return pawn().get_noir_movement()


def cards():
    return pawn().get_editor_property("card_component")


def vel():
    return move().get_editor_property("velocity")


def loc():
    return pawn().get_actor_location()


def now():
    return unreal.GameplayStatics.get_time_seconds(world())


def wait(sec):
    start = now()
    while now() - start < sec:
        yield 0.0


def h2(v):
    return math.hypot(v.x, v.y)


def V(x, y, z):
    return unreal.Vector(x, y, z)


def shot(name):
    yield 0.0
    size = unreal.NoirTestLibrary.save_viewport_with_ui(world(), D + name + ".png")
    p("screenshot", D + name + ".png", "%dx%d" % (size.x, size.y) if size.x else "FAILED")


def aim(yaw, pitch=0.0):
    pawn().get_controller().set_control_rotation(unreal.Rotator(0, pitch, yaw))


def teleport(l, yaw=0.0, pitch=0.0):
    pawn().set_actor_location_and_rotation(l, unreal.Rotator(0, 0, yaw), False, True)
    move().set_editor_property("velocity", V(0, 0, 0))
    aim(yaw, pitch)


def look_at(target):
    cam = pawn().get_editor_property("camera").get_world_location()
    d = target - cam
    aim(math.degrees(math.atan2(d.y, d.x)), math.degrees(math.atan2(d.z, math.hypot(d.x, d.y))))


def health():
    return pawn().get_editor_property("health")


def pc():
    return unreal.GameplayStatics.get_player_controller(world(), 0)


def vignette():
    return pc().get_damage_vignette()


def gm():
    return unreal.GameplayStatics.get_game_mode(world())


def hit():
    unreal.GameplayStatics.apply_damage(pawn(), 100.0, None, None, unreal.DamageType)


def wait_for_world(timeout=60.0):
    t = 0.0
    while t < timeout:
        w = world()
        if w and unreal.GameplayStatics.get_player_pawn(w, 0):
            return True
        yield 0.2
        t += 0.2
    return False


def side_speed():
    return vel().y  # facing +X, right = +Y


def strafe_from_still(boost):
    move().set_editor_property("strafe_boost", boost)
    teleport(LANE, 0)
    yield 0.3
    state["hold"] = V(0, 1, 0)
    yield from wait(0.1)
    s = side_speed()
    state["hold"] = None
    yield 0.3
    state["last"] = s


def strafe_flip(boost):
    move().set_editor_property("strafe_boost", boost)
    teleport(LANE, 0)
    yield 0.2
    state["hold"] = V(0, 1, 0)
    yield from wait(0.4)
    state["hold"] = V(0, -1, 0)
    t0 = now()
    while side_speed() > -600 and now() - t0 < 1.5:
        yield 0.0
    state["hold"] = None
    state["last"] = now() - t0
    yield 0.3


def slide_dodge(boost, shot_name=None):
    move().set_editor_property("strafe_boost", boost)
    teleport(LANE, 0)
    yield 0.2
    state["hold"] = V(1, 0, 0)
    yield from wait(0.7)
    move().set_editor_property("wants_to_slide", True)
    yield from wait(0.1)
    sliding = move().is_sliding()
    state["hold"] = V(0, 1, 0)
    y0 = loc().y
    yield from wait(0.25)
    out = {"sliding": sliding and move().is_sliding(), "side_speed": round(side_speed()),
           "fwd_speed": round(vel().x), "side_cm": round(loc().y - y0)}
    if shot_name:
        yield from shot(shot_name)
    state["hold"] = None
    move().set_editor_property("wants_to_slide", False)
    yield 0.5
    state["last"] = out


def run():
    yield from wait_for_world()
    unreal.SystemLibrary.execute_console_command(world(), "DisableAllScreenMessages")
    yield 1.0
    gm().start_run()
    yield 0.5
    max_hits = pawn().get_editor_property("max_hits")
    result("max_hits_tunable", max_hits >= 3 and health().get_health() == max_hits and pawn().get_hits_left() == max_hits,
           "MaxHits %d, health %.0f, hits left %d" % (max_hits, health().get_health(), pawn().get_hits_left()))
    result("vignette_exists_and_clear", vignette() is not None and vignette().get_current_opacity() < 0.01,
           "opacity %.2f" % (vignette().get_current_opacity() if vignette() else -1))
    yield from shot("00_full_health")

    # A real enemy bullet: one hit, not a kill.
    enemies = list(unreal.GameplayStatics.get_all_actors_of_class(world(), unreal.NoirEnemy))
    real_hit = False
    if enemies:
        e = enemies[0]
        teleport(e.get_actor_location() + V(-900, 0, 0))
        look_at(e.get_actor_location())
        t0 = now()
        while now() - t0 < 8.0 and pawn().get_hits_left() == max_hits:
            yield 0.0
        real_hit = pawn().get_hits_left() == max_hits - 1
        health().set_editor_property("invulnerable", True)
        yield from wait(0.15)
        op = vignette().get_current_opacity()
        yield from shot("01_enemy_bullet_hit")
        result("enemy_bullet_is_one_hit", real_hit and not health().is_dead() and gm().get_phase() == unreal.NoirRunPhase.RUNNING,
               "hits left %d/%d after the enemy fired, phase %s" % (pawn().get_hits_left(), max_hits, gm().get_phase()))
        result("vignette_on_hit", op > 0.5, "opacity %.2f just after the hit" % op)
        yield from wait(1.6)
        op_after = vignette().get_current_opacity()
        result("vignette_fades_to_wounded", 0.0 < op_after < op, "opacity %.2f a moment later (wounded tint stays)" % op_after)
        yield from shot("02_after_fade_wounded")
        # Enemies out of the way so only the scripted hits below count.
        for e in enemies:
            e.get_editor_property("health").kill(None)
        teleport(LANE, 0)
        health().set_editor_property("invulnerable", False)
        yield 0.5
    else:
        result("enemy_bullet_is_one_hit", False, "no NoirEnemy in the map")

    # Hit grace: two hits in the same moment count once.
    left = pawn().get_hits_left()
    hit()
    yield 0.05
    hit()
    yield 0.0
    result("hit_grace", pawn().get_hits_left() == left - 1, "two hits 0.05 s apart: %d -> %d" % (left, pawn().get_hits_left()))
    grace = pawn().get_editor_property("hit_invulnerable_time")
    yield from wait(grace + 0.1)

    # Down to the last hit: heartbeat vignette.
    while pawn().get_hits_left() > 1:
        hit()
        yield from wait(grace + 0.1)
    yield from wait(0.9)
    beats = []
    for _ in range(30):
        yield 0.0
        beats.append(vignette().get_current_opacity())
    result("last_hit_heartbeat", min(beats) > 0.1 and max(beats) - min(beats) > 0.05 and not health().is_dead(),
           "1 hit left, opacity %.2f..%.2f" % (min(beats), max(beats)))
    yield from shot("03_last_hit")

    # Last hit kills -> level fails and reloads.
    hit()
    yield 0.2
    died = gm().get_phase() == unreal.NoirRunPhase.FAILED
    yield from shot("04_dead")
    result("last_hit_kills", died and health().is_dead(), "phase %s" % gm().get_phase())
    yield 2.0
    yield from wait_for_world()
    yield 1.0
    gm().start_run()
    health().set_editor_property("invulnerable", True)
    yield 0.5
    result("health_full_after_reload", pawn().get_hits_left() == max_hits, "hits left %d" % pawn().get_hits_left())

    # Strafe snap.
    yield from strafe_from_still(False)
    off = state["last"]
    yield from strafe_from_still(True)
    on = state["last"]
    result("strafe_faster_from_standing", on > off + 150 and on > 700,
           "side speed after 0.1 s: boost %.0f vs off %.0f cm/s" % (on, off))
    yield from strafe_flip(False)
    off = state["last"]
    yield from strafe_flip(True)
    on = state["last"]
    result("strafe_flip_faster", on < off, "right->left flip to -600 cm/s: boost %.3f s vs off %.3f s" % (on, off))
    yield from slide_dodge(False)
    off = state["last"]
    yield from slide_dodge(True, "05_slide_dodge")
    on = state["last"]
    result("slide_strafe_faster", on["sliding"] and on["side_cm"] > off["side_cm"] + 40 and on["fwd_speed"] > 500,
           "0.25 s of D in a slide: boost %s vs off %s" % (on, off))


def tick(dt):
    if state.get("busy") or state.get("done"):
        return
    state["busy"] = True
    try:
        state["dt"] = dt
        if state["hold"] is not None and world():
            try:
                pawn().add_movement_input(state["hold"], 1.0, False)
            except Exception:
                pass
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
    json.dump(RESULTS, open(D + "health_results.json", "w"), indent=2)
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
