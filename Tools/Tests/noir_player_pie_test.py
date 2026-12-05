# Scripted PIE test for BP_NoirPlayer in L_MoveTest. Run in a full editor:
# UnrealEditor.exe GameOff24.uproject -nosound /Game/Levels/Test/L_MoveTest -userdir=<own dir> -ExecCmds="py <this file>"
# (not -ExecutePythonScript: that quits the editor right after the script registers its tick).
# Writes Saved/ClaudeScripts/pie_out.txt + pie_results.json and screenshots to Saved/ClaudeTransfer/screens,
# then ends PIE and closes the editor it runs in.
import json
import math
import os
import traceback
import unreal

D = "E:/GAMEDEV/NoirRunner/Saved/ClaudeScripts/"
SHOTS = "E:/GAMEDEV/NoirRunner/Saved/ClaudeTransfer/screens/"
os.makedirs(SHOTS, exist_ok=True)
os.makedirs(D, exist_ok=True)
RESULTS = {}
LOG = []
def p(*a):
    s = " ".join(str(x) for x in a)
    LOG.append(s)
    unreal.log("CLAUDE_PIE: " + s)
    open(D + "pie_out.txt", "w").write("\n".join(LOG))

def result(name, ok, detail):
    RESULTS[name] = {"pass": bool(ok), "detail": detail}
    p("RESULT", name, "PASS" if ok else "FAIL", detail)

les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)

state = {"world": None, "pawn": None, "hold": None, "track": None, "time": 0.0}

def V(x, y, z):
    return unreal.Vector(x, y, z)

def R(yaw=0.0, pitch=0.0):
    r = unreal.Rotator()
    r.yaw, r.pitch = yaw, pitch
    return r

def pawn():
    return state["pawn"]

def move():
    return pawn().get_noir_movement()

def cards():
    return pawn().get_editor_property("card_component")

def loc():
    return pawn().get_actor_location()

def h2(v):
    return math.hypot(v.x, v.y)

def h3(v):
    return math.sqrt(v.x * v.x + v.y * v.y + v.z * v.z)

def vel():
    return move().get_editor_property("velocity")

def teleport(x, y, z, yaw=0.0):
    pawn().set_actor_location_and_rotation(V(x, y, z), R(yaw), False, True)
    move().set_editor_property("velocity", V(0, 0, 0))
    pawn().get_controller().set_control_rotation(R(yaw))

def shot(name):
    path = SHOTS + name + ".png"
    unreal.AutomationLibrary.take_high_res_screenshot(1280, 720, path)
    p("screenshot", path)

def active_name():
    c = cards().get_active_card()
    return c.get_name() if c else None

HALF = 92.0
def ramp_surface(angle, x):
    return max(0.0, (x + 1000.0) * math.tan(math.radians(angle)))

def speed_jump(mode, shot_name=None):
    """Jump on flat ground standing still, at run speed, or out of a slide. Records apex and distance."""
    teleport(-3200, -300, 120)
    yield 0.3
    if mode != "standing":
        state["hold"] = V(1, 0, 0)
        t0 = unreal.GameplayStatics.get_time_seconds(state["world"])
        while unreal.GameplayStatics.get_time_seconds(state["world"]) - t0 < 0.7:
            yield 0.0
        if mode == "slide":
            move().set_editor_property("wants_to_slide", True)
            pawn().crouch()
            t0 = unreal.GameplayStatics.get_time_seconds(state["world"])
            while unreal.GameplayStatics.get_time_seconds(state["world"]) - t0 < 0.1:
                yield 0.0
    takeoff = loc()
    speed = h2(vel())
    sliding = move().is_sliding()
    pawn().jump()
    if mode == "slide":
        move().set_editor_property("wants_to_slide", False)
        pawn().un_crouch()
    yield 0.0
    vz = vel().z
    best = takeoff.z
    air = 0.0
    shot_taken = False
    while True:
        yield 0.0
        air += state["dt"]
        best = max(best, loc().z)
        if shot_name and not shot_taken and air > 0.3:
            shot_taken = True
            shot(shot_name)
        if (move().is_moving_on_ground() and air > 0.1) or air > 4.0:
            break
    land = loc()
    state["hold"] = None
    state["last"] = {"mode": mode, "speed": round(speed), "sliding_at_takeoff": sliding, "vz": round(vz),
                     "apex": round(best - takeoff.z, 1), "distance": round(land.x - takeoff.x, 1)}
    if not shot_name:
        p("SPEEDJUMP", state["last"])

def jump_test(label, start, angle, trigger_rise, boost=True):
    """Run +X, jump (on the ramp once risen trigger_rise), return max clearance above the floor/ramp."""
    move().set_editor_property("slope_jump_boost", boost)
    teleport(*start)
    yield 0.2
    state["hold"] = V(1, 0, 0)
    z0 = loc().z
    t = 0.0
    while trigger_rise == 0 or loc().z < z0 + trigger_rise or not move().is_moving_on_ground():
        yield 0.0
        t += state["dt"]
        if t > 4.0:
            result(label, False, "never reached takeoff point, z=%.0f" % loc().z)
            return
        if trigger_rise == 0 and t > 0.8 and move().is_moving_on_ground():
            break
    speed = h2(vel())
    takeoff = loc()
    pawn().jump()
    yield 0.0
    vz = vel().z
    best = -1e9
    air = 0.0
    while True:
        yield 0.0
        air += state["dt"]
        l = loc()
        best = max(best, (l.z - HALF) - ramp_surface(angle, l.x))
        if (move().is_moving_on_ground() and air > 0.1) or air > 3.0:
            break
    state["hold"] = None
    move().set_editor_property("slope_jump_boost", True)
    state["last"] = {"label": label, "speed": round(speed), "takeoff_z": round(takeoff.z), "vz": round(vz),
                     "clearance": round(best, 1), "air_time": round(air, 2)}
    p("JUMP", state["last"])

def run_tests():
    w = None
    for _ in range(600):
        w = ues.get_game_world()
        if w and unreal.GameplayStatics.get_player_pawn(w, 0):
            break
        yield 0.1
    state["world"] = w
    pw = unreal.GameplayStatics.get_player_pawn(w, 0) if w else None
    state["pawn"] = pw
    cls = pw.get_class().get_name() if pw else None
    result("spawn_as_BP_NoirPlayer", cls == "BP_NoirPlayer_C", "pawn class %s, GM %s" % (
        cls, unreal.GameplayStatics.get_game_mode(w).get_class().get_name() if w else None))
    if not pw:
        return
    yield 1.0
    shot("01_spawn_cigar")

    # Walk
    teleport(-3200, 0, 120)
    yield 0.2
    a = loc()
    ta = unreal.GameplayStatics.get_time_seconds(state["world"])
    state["hold"] = V(1, 0, 0)
    while unreal.GameplayStatics.get_time_seconds(state["world"]) - ta < 1.0:
        yield 0.0
    state["hold"] = None
    b = loc()
    tb = unreal.GameplayStatics.get_time_seconds(state["world"])
    gt = max(tb - ta, 0.001)
    result("walk", (b.x - a.x) / gt > 600, "moved %.0f cm in %.2f s game time (%.0f cm/s), speed %.0f" % (b.x - a.x, gt, (b.x - a.x) / gt, h2(vel())))

    # Flat jump vs ramp jumps
    yield from jump_test("flat", (-3200, -300, 120), 0, 0)
    flat = state.get("last")
    ramp = {}
    for angle, y in [(40, -1600), (44, -900), (30, -2300)]:
        yield from jump_test("ramp%d" % angle, (-1800, y, 120), angle, 350)
        ramp[angle] = state.get("last")
    yield from jump_test("ramp40_noboost", (-1800, -1600, 120), 40, 350, boost=False)
    noboost = state.get("last")
    jump_ok = flat and flat["clearance"] > 100
    result("jump_flat", jump_ok, flat)
    r40 = ramp.get(40)
    ok40 = bool(flat and r40 and r40["clearance"] >= 0.9 * flat["clearance"])
    result("steep_ramp_full_air_40deg", ok40, {"flat": flat, "ramp40": r40, "ramp40_without_fix": noboost})
    r44 = ramp.get(44)
    result("steep_ramp_full_air_44deg", bool(flat and r44 and r44["clearance"] >= 0.9 * flat["clearance"]), r44)

    # Speed jump: faster = higher and farther (flat ground, lane Y=-300)
    speed = {}
    for mode in ["standing", "run", "slide"]:
        yield from speed_jump(mode, shot_name=None)
        speed[mode] = state.get("last")
    s, r, sl = speed["standing"], speed["run"], speed["slide"]
    result("speed_jump_higher_when_faster", s["apex"] < r["apex"] < sl["apex"],
           "apex standing %.0f / run %.0f / slide-jump %.0f cm" % (s["apex"], r["apex"], sl["apex"]))
    result("speed_jump_farther_when_faster", s["distance"] < r["distance"] < sl["distance"],
           "distance standing %.0f / run %.0f / slide-jump %.0f cm (takeoff speeds %d / %d / %d)" % (
               s["distance"], r["distance"], sl["distance"], s["speed"], r["speed"], sl["speed"]))
    RESULTS["speed_jump_numbers"] = {"pass": True, "detail": {"standing": s, "run": r, "slide": sl, "ramp40": r40}}
    # Pictures (separate runs so the screenshot hitch can't touch the measured jumps)
    for mode in ["run", "slide"]:
        yield from speed_jump(mode, shot_name="02_speedjump_" + mode)

    # Slide
    teleport(-3200, 0, 120)
    yield 0.1
    state["hold"] = V(1, 0, 0)
    yield 0.6
    before = h2(vel())
    move().set_editor_property("wants_to_slide", True)
    pawn().crouch()
    yield 0.15
    sliding = move().is_sliding()
    peak = h2(vel())
    shot("03_slide")
    yield 0.4
    move().set_editor_property("wants_to_slide", False)
    pawn().un_crouch()
    state["hold"] = None
    result("slide", sliding and peak > before + 100, "sliding=%s speed %.0f -> %.0f" % (sliding, before, peak))

    # Wall run on WallRun_A (wall at Y=1780 on the right when facing +X)
    teleport(-400, 1715, 120)
    yield 0.1
    state["hold"] = V(1, 0, 0)
    yield 0.5
    pawn().jump()
    ran = False
    t = 0.0
    z_start = None
    while t < 1.0:
        yield 0.0
        t += state["dt"]
        if move().is_wall_running():
            ran = True
            break
    wall_time = 0.0
    if ran:
        z_start = loc().z
        yield 0.3
        shot("04_wallrun")
        while move().is_wall_running() and wall_time < 3.0:
            yield 0.0
            wall_time += state["dt"]
    result("wall_run", ran and wall_time > 0.3, "started=%s, stayed on wall %.2f s (+0.3), side %s" % (
        ran, wall_time, "right"))
    # Wall jump
    teleport(-400, 1715, 120)
    yield 0.1
    yield 0.5
    pawn().jump()
    t = 0.0
    while t < 1.0 and not move().is_wall_running():
        yield 0.0
        t += state["dt"]
    wj = False
    detail = "no wall run to jump from"
    if move().is_wall_running():
        yield 0.2
        pawn().jump()
        yield 0.0
        v = vel()
        wj = v.y < -300 and v.z > 300
        detail = "velocity after wall jump (%.0f, %.0f, %.0f)" % (v.x, v.y, v.z)
    state["hold"] = None
    result("wall_jump", wj, detail)

    # Coyote time off the ledge (top Z=300, +X edge at X=-2200)
    for label, delay, expect in [("coyote_jump_inside_window", 0.05, True), ("no_jump_after_window", 0.3, False)]:
        teleport(-2600, 3000, 300 + HALF + 5)
        yield 0.2
        state["hold"] = V(1, 0, 0)
        t = 0.0
        while move().is_moving_on_ground() and t < 3.0:
            yield 0.0
            t += state["dt"]
        yield delay
        vz_before = vel().z
        pawn().jump()
        yield 0.0
        vz_after = vel().z
        jumped = vz_after > 300
        state["hold"] = None
        result(label, jumped == expect, "jump %.2f s after leaving ledge: vz %.0f -> %.0f" % (delay, vz_before, vz_after))
        yield 1.0

    # Card pickup -> shoot until empty -> burn -> cigar (Revolver at -3500,-600)
    teleport(-3800, -600, 120)
    yield 0.2
    state["hold"] = V(1, 0, 0)
    t = 0.0
    while active_name() != "DA_Card_Revolver" and t < 2.0:
        yield 0.0
        t += state["dt"]
    state["hold"] = None
    picked = active_name()
    ammo0 = cards().get_active_ammo()
    result("card_pickup", picked == "DA_Card_Revolver" and ammo0 == 10, "active %s, ammo %d" % (picked, ammo0))
    yield 0.5
    shot("05_revolver_held")
    cards().set_editor_property("burn_duration", 3.0)  # slow burn only so the screenshot catches it
    shots = 0
    burn_seen = False
    while shots < 20 and not cards().is_burning():
        cards().start_attack()
        yield 0.0
        cards().stop_attack()
        shots += 1
        yield 0.32
    burn_seen = cards().is_burning()
    yield 1.4
    shot("06_revolver_burning")
    yield 2.2
    cards().set_editor_property("burn_duration", 0.6)
    after = active_name()
    result("shoot_until_empty_burn_cigar", burn_seen and shots == 10 and after == "DA_Card_Cigar" and not cards().is_burning(),
           "attacks %d, burned %s, then active %s" % (shots, burn_seen, after))
    shot("07_back_to_cigar")

    # Ability -> burn: Switchblade dash (pickup at -3500,200)
    for card, y, ability_check in [("DA_Card_Switchblade", 200, "dash"), ("DA_Card_BrassKnuckles", -200, "slam"),
                                   ("DA_Card_TommyGun", 600, "rapid")]:
        teleport(-3800, y, 120)
        yield 0.2
        state["hold"] = V(1, 0, 0)
        t = 0.0
        while active_name() != card and t < 2.0:
            yield 0.0
            t += state["dt"]
        state["hold"] = None
        yield 0.3
        got = active_name()
        v0 = h3(vel())
        cards().use_ability()
        yield 0.05
        v1 = h3(vel())
        burning = cards().is_burning()
        if card == "DA_Card_TommyGun":
            yield 15 * 0.04 + 0.2
            burning = cards().is_burning()
        yield 1.0
        after = active_name()
        extra = ""
        ok = got == card and after == "DA_Card_Cigar"
        if ability_check == "dash":
            ok = ok and v1 > v0 + 500 and burning
            extra = "speed %.0f -> %.0f" % (v0, v1)
        else:
            ok = ok and burning
        result("ability_burn_" + ability_check, ok, "picked %s, burning after ability %s, then %s %s" % (got, burning, after, extra))

    # Double jump (Revolver ability) via direct add: jump, then ability at apex
    teleport(-3200, 0, 120)
    yield 0.2
    cards().try_add_card(unreal.load_asset("/Game/BPS/Player/Cards/DA_Card_Revolver"))
    yield 0.1
    pawn().jump()
    yield 0.35
    vz0 = vel().z
    cards().use_ability()
    yield 0.0
    vz1 = vel().z
    yield 0.2
    shot("08_doublejump_burn")
    yield 1.5
    result("ability_burn_doublejump", vz1 > 800 and active_name() == "DA_Card_Cigar",
           "vz %.0f -> %.0f, then %s" % (vz0, vz1, active_name()))

def tick(dt):
    if state.get("busy"):
        return
    state["busy"] = True
    try:
        state["dt"] = dt
        if state["pawn"] is not None and state["hold"] is not None:
            try:
                state["pawn"].add_movement_input(state["hold"], 1.0, False)
            except Exception:
                pass
        if state.get("wait", 0.0) > 0.0:
            state["wait"] -= dt
            return
        if state.get("gen") is None:
            return
        state["wait"] = next(state["gen"])
    except StopIteration:
        finish()
    except Exception:
        p("EXCEPTION", traceback.format_exc())
        finish()
    finally:
        state["busy"] = False

def finish():
    if state.get("done"):
        return
    state["done"] = True
    state["gen"] = None
    json.dump(RESULTS, open(D + "pie_results.json", "w"), indent=2)
    p("DONE", sum(1 for r in RESULTS.values() if r["pass"]), "/", len(RESULTS), "passed")
    unreal.unregister_slate_post_tick_callback(state["handle"])
    state["handle2"] = unreal.register_slate_post_tick_callback(quit_tick)
    state["quit_wait"] = 3.0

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
        p("begin play, world", ues.get_editor_world().get_name())
        les.editor_request_begin_play()
        state["gen"] = run_tests()

state["handle"] = unreal.register_slate_post_tick_callback(lambda dt: (boot_tick(dt), tick(dt)))
p("registered")





