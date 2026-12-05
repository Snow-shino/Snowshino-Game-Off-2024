# Scripted PIE test for the four weapon cards (Taylor, 2026-12-05) in L_RunTest.
# UnrealEditor.exe GameOff24.uproject /Game/Levels/Test/L_RunTest -userdir=<own dir> -ExecCmds="py <this file>"
# Run Tools/Setup/noir_weapon_setup.py once first (sets the DA_Card_* tuning).
# Checks, per card: Tommy gun ground/air-forward/air-backward recoil and hover; Brass Knuckles punch lunge,
# 8 punches -> burn, air slam -> ring + kill; Switchblade stab kill, straight-line dash, dash-through kill;
# Revolver 6 shots -> burn, double jump.
# Writes <saved dir>/Tests/weapons/weapons_out.txt + weapons_results.json and NN_*.png there, then quits.
import json
import math
import os
import traceback
import unreal

D = os.path.join(unreal.Paths.project_saved_dir(), "Tests", "weapons") + "/"
os.makedirs(D, exist_ok=True)
RESULTS = {}
LOG = []
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
state = {"gen": None, "wait": 0.0, "hold": None, "dt": 0.016}
CARDS = "/Game/BPS/Player/Cards/"


def p(*a):
    s = " ".join(str(x) for x in a)
    LOG.append(s)
    unreal.log("NOIR_WEAPONS_PIE: " + s)
    open(D + "weapons_out.txt", "w").write("\n".join(LOG))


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


def card(name):
    return unreal.load_asset(CARDS + name)


def active():
    c = cards().get_active_card()
    return c.get_name() if c else None


def give(name):
    """Empty the hands (finish any burn), then hold just this card."""
    t = 0.0
    while cards().is_burning() and t < 3.0:
        yield 0.05
        t += 0.05
    cards().try_add_card(card(name))
    yield 0.05


def wait(sec):
    t0 = now()
    while now() - t0 < sec:
        yield 0.0


def until_ground(limit=4.0):
    t0 = now()
    yield 0.0
    while not move().is_moving_on_ground() and now() - t0 < limit:
        yield 0.0


def enemies():
    return [a for a in unreal.GameplayStatics.get_all_actors_of_class(world(), unreal.NoirEnemy)]


def rings():
    return list(unreal.GameplayStatics.get_all_actors_of_class(world(), unreal.NoirInkSlamEffect))


LANE = V(-3200, 0, 120)  # flat run lane in L_MoveTest / L_RunTest, +X


def run_and_jump(run_time=0.6):
    teleport(LANE, 0)
    yield 0.2
    state["hold"] = V(1, 0, 0)
    yield from wait(run_time)
    pawn().jump()
    yield 0.0
    state["hold"] = None


def air_flight(fire, yaw_while_firing, fire_time=1.0, shot_name=None):
    """Run, jump, (optionally) turn and hold fire. Returns dict of numbers."""
    yield from give("DA_Card_TommyGun")
    yield from run_and_jump()
    yield from wait(0.12)
    v0 = vel()
    z0 = loc().z
    x0 = loc().x
    aim(yaw_while_firing)
    if fire:
        cards().start_attack()
    t0 = now()
    min_vz = 1e9
    took = False
    while now() - t0 < fire_time and not move().is_moving_on_ground():
        yield 0.0
        min_vz = min(min_vz, vel().z)
        if shot_name and not took and now() - t0 > 0.5:
            took = True
            yield from shot(shot_name)
    v1 = vel()
    z1 = loc().z
    airborne = not move().is_moving_on_ground()
    cards().stop_attack()
    out = {"vx_before": round(v0.x), "vx_after": round(v1.x), "vz_before": round(v0.z), "vz_after": round(v1.z),
           "min_vz": round(min_vz), "dz": round(z1 - z0), "dx": round(loc().x - x0), "still_airborne": airborne,
           "ammo_left": cards().get_active_ammo()}
    yield from until_ground()
    aim(0)
    state["last"] = out


def run():
    t = 0.0
    while t < 60.0 and not (world() and unreal.GameplayStatics.get_player_pawn(world(), 0)):
        yield 0.2
        t += 0.2
    unreal.SystemLibrary.execute_console_command(world(), "DisableAllScreenMessages")
    g = unreal.GameplayStatics.get_game_mode(world())
    yield 1.0
    if hasattr(g, "start_run"):
        g.start_run()
    pawn().get_editor_property("health").set_editor_property("invulnerable", True)
    yield 0.5
    # One card at a time, a new one replaces it: each check starts from a known hand.
    cards().set_editor_property("max_cards", 1)
    cards().set_editor_property("replace_active_when_full", True)

    for n in ["DA_Card_TommyGun", "DA_Card_BrassKnuckles", "DA_Card_Switchblade", "DA_Card_Revolver"]:
        c = card(n)
        am = c.get_editor_property("attack_movement")
        p("tuning", n, "ammo", c.get_editor_property("ammo"), "ability", c.get_editor_property("ability"),
          "lunge", am.get_editor_property("lunge_speed"), "air_recoil", am.get_editor_property("air_recoil_speed"),
          "hover", am.get_editor_property("hover_max_fall_speed"))

    # ---------------- Tommy gun ----------------
    # Ground: running forward and shooting is fine (no recoil on the ground).
    yield from give("DA_Card_TommyGun")
    teleport(LANE, 0)
    yield 0.2
    state["hold"] = V(1, 0, 0)
    yield from wait(0.7)
    s0 = h2(vel())
    cards().start_attack()
    yield from wait(0.5)
    s1 = h2(vel())
    yield from shot("01_tommy_ground_run_and_gun")
    cards().stop_attack()
    state["hold"] = None
    result("tommy_ground_no_recoil", s1 >= s0 * 0.95, "run speed %.0f -> %.0f while firing" % (s0, s1))

    # Baseline jump (no firing) vs firing forward vs firing backward, same run-up.
    yield from air_flight(False, 0.0)
    base = state["last"]
    yield from air_flight(True, 0.0, shot_name="02_tommy_air_fire_forward")
    fwd = state["last"]
    yield from air_flight(True, 180.0, shot_name="03_tommy_air_fire_backward")
    back = state["last"]
    p("TOMMY", {"baseline": base, "fire_forward": fwd, "fire_backward": back})
    result("tommy_air_forward_pushes_back", fwd["vx_after"] < base["vx_after"] - 300,
           "vx after 1 s: baseline %d, firing forward %d" % (base["vx_after"], fwd["vx_after"]))
    result("tommy_air_backward_pushes_further", back["dx"] > base["dx"] + 100 and back["vx_after"] > base["vx_after"],
           "distance in the window: baseline %d, firing backward %d cm (vx %d vs %d)" % (base["dx"], back["dx"], back["vx_after"], base["vx_after"]))
    result("tommy_air_backward_lifts_and_hovers", back["dz"] > base["dz"] + 50 and back["min_vz"] >= -130,
           "height change: baseline %d, firing backward %d cm; slowest fall %d cm/s" % (base["dz"], back["dz"], back["min_vz"]))
    result("tommy_air_backward_stays_up", back["still_airborne"], back)

    # Strafe while hovering: turn back, fire, then sweep the aim left and right (the hover keeps you up).
    yield from give("DA_Card_TommyGun")
    yield from run_and_jump()
    yield from wait(0.12)
    aim(180)
    cards().start_attack()
    t0 = now()
    min_vz = 1e9
    while now() - t0 < 1.2 and not move().is_moving_on_ground():
        yaw = 180 + 60 * math.sin((now() - t0) * 6.0)
        aim(yaw)
        min_vz = min(min_vz, vel().z)
        yield 0.0
    airborne = not move().is_moving_on_ground()
    cards().stop_attack()
    result("tommy_hover_while_sweeping", airborne and min_vz >= -130, "airborne %s after 1.2 s sweeping fire, slowest fall %.0f" % (airborne, min_vz))
    yield from until_ground()
    aim(0)

    # ---------------- Brass knuckles ----------------
    yield from give("DA_Card_BrassKnuckles")
    teleport(LANE, 0)
    yield 0.3
    ammo0 = cards().get_active_ammo()
    v0 = h2(vel())
    x0 = loc()
    cards().start_attack()
    # Read the speed right after the punch: ground braking stops a standing lunge within ~0.1 s,
    # i.e. inside one or two editor frames, so sampling after a yield read 0.
    v1 = h2(vel())
    yield 0.0
    cards().stop_attack()
    yield 0.3
    moved = h2(loc() - x0)  # distance carried over 0.3 s after the punch
    yield from shot("04_knuckles_punch_lunge")
    result("knuckles_punch_lunges", v1 > v0 + 500 and moved > 80,
           "standing punch: speed %.0f -> %.0f, moved %.0f cm" % (v0, v1, moved))
    punches = 1
    while not cards().is_burning() and punches < 20:
        yield 0.3
        cards().start_attack()
        yield 0.0
        cards().stop_attack()
        punches += 1
    burned = cards().is_burning()
    yield 0.8
    result("knuckles_8_punches_then_burn", ammo0 == 8 and punches == 8 and burned and active() == "DA_Card_Cigar",
           "ammo %d, punches %d, burned %s, then %s" % (ammo0, punches, burned, active()))

    es = enemies()
    p("enemies", len(es), [(e.get_name(), e.get_actor_location()) for e in es])
    # Punch an enemy
    if es:
        e = es[0]
        yield from give("DA_Card_BrassKnuckles")
        target = e.get_editor_property("capsule").get_world_location()
        teleport(target + V(-260, 0, 0), 0)
        yield 0.1
        look_at(target)
        cards().start_attack()
        yield 0.0
        cards().stop_attack()
        yield 0.3
        result("knuckles_punch_kills", e.is_dead(), "enemy dead %s" % e.is_dead())
        yield from until_ground()

    # Ground slam from the air next to an enemy
    if len(es) > 1:
        e = es[1]
        yield from give("DA_Card_BrassKnuckles")
        target = e.get_actor_location()
        teleport(target + V(-300, 0, 700), 0, -35)
        yield 0.15
        cards().use_ability()
        yield 0.0
        vz = vel().z
        before = len(rings())
        t0 = now()
        while not move().is_moving_on_ground() and now() - t0 < 2.0:
            yield 0.0
        yield 0.05
        ring_n = len(rings())
        fx = rings()
        pieces = fx[0].get_piece_count() if fx else 0
        visible = fx[0].get_visible_piece_count() if fx else 0
        yield from shot("05_knuckles_slam_ink_a")
        yield 0.1
        yield from shot("06_knuckles_slam_ink_b")
        yield 0.2
        yield from shot("06b_knuckles_slam_ink_c")
        result("ink_slam_effect_builds", pieces > 20 and visible > 5, "pieces %d, visible right after impact %d" % (pieces, visible))
        slam_at = cards().get_last_slam_location()
        result("knuckles_air_slam", vz < -3000 and ring_n > before and e.is_dead(),
               "slam vz %.0f, ring spawned %s, enemy %.0f cm away dead %s" % (vz, ring_n > before,
               h2(target - slam_at), e.is_dead()))
        yield 2.2
        result("knuckles_slam_burns", active() == "DA_Card_Cigar" and not rings(), "then %s, ink effects left %d" % (active(), len(rings())))

        # Showcase: the same effect seen from the side, 700 cm in front of the camera.
        teleport(LANE, 0, -12)
        yield 0.4
        ground = loc() - V(0, 0, 90)
        xf = unreal.Transform(ground + V(750, 0, 0), unreal.Rotator(0, 0, 0), V(1, 1, 1))
        a = unreal.GameplayStatics.begin_deferred_actor_spawn_from_class(world(), unreal.NoirInkSlamEffect, xf)
        a.set_editor_property("end_radius", 520.0)
        unreal.GameplayStatics.finish_spawning_actor(a, xf)
        for i, wait_s in enumerate([0.04, 0.08, 0.12, 0.3, 0.9]):
            yield wait_s
            yield from shot("06%s_ink_showcase" % "cdefg"[i])

    # ---------------- Switchblade ----------------
    yield from give("DA_Card_Switchblade")
    teleport(LANE, 0)
    yield 0.3
    z0 = loc().z
    x0 = loc().x
    cards().use_ability()
    zs = []
    speeds = []
    t0 = now()
    took = False
    while cards().is_dashing() and now() - t0 < 1.0:
        yield 0.0
        zs.append(loc().z)
        speeds.append(h2(vel()))
        if not took and now() - t0 > 0.08:
            took = True
            yield from shot("07_knife_dash")
    dist = loc().x - x0
    straight = zs and (max(zs) - min(zs)) < 5.0
    result("knife_dash_straight_line", straight and dist > 600 and speeds and max(speeds) > 3000,
           "dash %.0f cm, peak speed %.0f, height wobble %.1f cm (start z %.0f)" % (dist, max(speeds) if speeds else 0,
           (max(zs) - min(zs)) if zs else -1, z0))
    yield 0.8
    result("knife_dash_burns", active() == "DA_Card_Cigar", active())

    if len(es) > 2:
        e = es[2]
        target = e.get_editor_property("capsule").get_world_location()
        # Stab
        yield from give("DA_Card_Switchblade")
        teleport(target + V(-170, 0, 0), 0)
        yield 0.1
        look_at(target)
        cards().start_attack()
        yield 0.0
        cards().stop_attack()
        yield 0.3
        stab_dead = e.is_dead()
        result("knife_stab_kills", stab_dead, "enemy dead %s" % stab_dead)
        cards().use_ability()  # burn the knife so the dash test starts clean
        yield from until_ground()

    # Dash through a live enemy (respawn-free: use any enemy still alive, else skip)
    alive = [e for e in enemies() if not e.is_dead()]
    if alive:
        e = alive[0]
        target = e.get_editor_property("capsule").get_world_location()
        yield from give("DA_Card_Switchblade")
        teleport(target + V(-700, 0, 0), 0)
        yield 0.1
        aim(0, 0)
        cards().use_ability()
        yield 0.4
        result("knife_dash_through_kills", e.is_dead(), "enemy dead %s" % e.is_dead())
    else:
        p("no live enemy left for the dash-through check (all killed above)")

    # ---------------- Revolver ----------------
    yield from give("DA_Card_Revolver")
    teleport(LANE, 0)
    yield 0.3
    ammo0 = cards().get_active_ammo()
    yield from shot("08_revolver_held")
    shots = 0
    while not cards().is_burning() and shots < 20:
        cards().start_attack()
        yield 0.0
        cards().stop_attack()
        shots += 1
        yield 0.3
    burned = cards().is_burning()
    yield 0.8
    result("revolver_6_shots_then_burn", ammo0 == 6 and shots == 6 and burned and active() == "DA_Card_Cigar",
           "ammo %d, shots %d, burned %s, then %s" % (ammo0, shots, burned, active()))

    yield from give("DA_Card_Revolver")
    teleport(LANE, 0)
    yield 0.2
    pawn().jump()
    yield 0.35
    vz0 = vel().z
    z_before = loc().z
    cards().use_ability()
    # LaunchCharacter applies on the next movement tick, which also adds a frame of gravity (a long
    # editor frame cost ~200 cm/s). Read the pending launch if Python exposes it.
    try:
        vz_launch = move().get_editor_property("pending_launch_velocity").z
    except Exception:
        vz_launch = None
    t_launch = now()
    yield 0.0
    vz1 = vel().z
    if vz_launch:
        vz1 = max(vz1, vz_launch)
    else:
        vz1 -= move().get_gravity_z() * (now() - t_launch)  # undo the frame of gravity
    p("double jump: pending launch %s, frame %.3f s" % (vz_launch, now() - t_launch))
    best = loc().z
    t0 = now()
    took = False
    while not move().is_moving_on_ground() and now() - t0 < 3.0:
        yield 0.0
        best = max(best, loc().z)
        if not took and now() - t0 > 0.25:
            took = True
            yield from shot("09_revolver_double_jump")
    result("revolver_double_jump", vz1 > 900 and best - z_before > 200,
           "vz %.0f -> %.0f, rose another %.0f cm" % (vz0, vz1, best - z_before))
    yield 0.6
    result("revolver_double_jump_burns", active() == "DA_Card_Cigar", active())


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
    json.dump(RESULTS, open(D + "weapons_results.json", "w"), indent=2)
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
