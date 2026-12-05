# Scripted reachability check for a real level (stricter than noir_level_pie_test.py, which teleports).
#   UnrealEditor.exe GameOff24.uproject -nosound <level path> -userdir=<own dir> -ExecCmds="py Tools/Tests/noir_reach_pie_test.py <level path>"
# From the player start, a dumb bot walks toward each target in turn (enemies and clues ordered by distance along
# the way to the finish, then the finish): it holds forward toward the target, jumps when it stops making progress
# or a ledge/wall is ahead, and counts a target as reached once it stands within REACH cm of it (enemies: also with a
# clear line to shoot from). If it makes no progress for STUCK_S seconds, or falls far below its last floor, the
# target is marked "not reached by simple steering" and the bot is teleported next to it to go on.
# It is not a player: wall runs, slide jumps and precise platforming are out of its reach, so "not reached" means
# "look at this spot", not "broken". Damage is off (invulnerable); enemies still shoot.
# Writes <saved>/Tests/reach/<level>/out.txt, results.json and NN_<target>.png at each stuck spot, then quits.
import json
import math
import os
import sys
import traceback
import unreal

LEVEL = next((a for a in sys.argv[1:] if a.startswith("/Game/")), "/Game/Levels/Ch0/L_0-1")
NAME = LEVEL.split("/")[-1]
D = os.path.join(unreal.Paths.project_saved_dir(), "Tests", "reach", NAME) + "/"
os.makedirs(D, exist_ok=True)
REACH = 450.0
SHOOT_RANGE = 1500.0
STUCK_S = 6.0
TARGET_S = 60.0
RESULTS = {}
LOG = []
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
state = {"gen": None, "wait": 0.0, "steer": None}


def p(*a):
    s = " ".join(str(x) for x in a)
    LOG.append(s)
    unreal.log("NOIR_REACH: " + s)
    open(D + "out.txt", "w").write("\n".join(LOG))


def world():
    return ues.get_game_world()


def pawn():
    return unreal.GameplayStatics.get_player_pawn(world(), 0)


def pc():
    return unreal.GameplayStatics.get_player_controller(world(), 0)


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


def dist2d(a, b):
    return math.hypot(a.x - b.x, a.y - b.y)


def eye():
    return pawn().get_editor_property("camera").get_world_location()


def can_shoot(target_actor, target_loc):
    return not trace(eye(), target_loc, [pawn(), target_actor])[0]


def reached(kind, actor, loc):
    me = pawn().get_actor_location()
    d = (me - loc).length()
    if kind == "enemy":
        return d < SHOOT_RANGE and can_shoot(actor, loc) and abs(me.z - loc.z) < 600
    return d < REACH


def steer_tick(dt):
    """Each frame while walking: face the target, hold forward, jump when needed."""
    s = state["steer"]
    if not s or not pawn():
        return
    me = pawn().get_actor_location()
    tgt = s["loc"]
    d = tgt - me
    yaw = math.degrees(math.atan2(d.y, d.x))
    pc().set_control_rotation(unreal.Rotator(0, -5.0, yaw))
    fwd = unreal.Vector(math.cos(math.radians(yaw)), math.sin(math.radians(yaw)), 0)
    pawn().add_movement_input(fwd, 1.0, True)
    mc = pawn().get_editor_property("character_movement")
    on_ground = not mc.is_falling()
    if on_ground:
        s["floor_z"] = me.z
        ign = [pawn()]
        half = pawn().get_editor_property("capsule_component").get_editor_property("capsule_half_height")
        ahead = me + fwd * 150.0
        wall = trace(me - unreal.Vector(0, 0, half - 30), ahead - unreal.Vector(0, 0, half - 30), ign)[0]
        gap = not trace(ahead, ahead - unreal.Vector(0, 0, half + 200), ign)[0]
        speed = math.hypot(mc.velocity.x, mc.velocity.y)
        higher = tgt.z - me.z > 120 and dist2d(tgt, me) < 900
        if wall or (gap and d.z > -400) or speed < 150 or higher:
            pawn().jump()


def wait_for_world(timeout=60.0):
    t = 0.0
    while t < timeout:
        w = world()
        if w and unreal.GameplayStatics.get_player_pawn(w, 0):
            return True
        yield 0.2
        t += 0.2
    return False


def teleport_near(target_actor, loc):
    """Clear floor spot close to the target (same search as noir_level_pie_test.py, shorter)."""
    ignore = [pawn(), target_actor]
    half = pawn().get_editor_property("capsule_component").get_editor_property("capsule_half_height")
    for dist in (250.0, 400.0, 150.0, 600.0):
        for k in range(16):
            ang = math.radians(k * 22.5)
            for dz in (0.0, 300.0, -300.0):
                probe = loc + unreal.Vector(math.cos(ang) * dist, math.sin(ang) * dist, dz + 150.0)
                down, floor = trace(probe, probe - unreal.Vector(0, 0, 800), ignore)
                if not down:
                    continue
                c = unreal.Vector(probe.x, probe.y, floor.z + half + 5.0)
                if trace(unreal.Vector(probe.x, probe.y, floor.z + 5.0), c + unreal.Vector(0, 0, half), ignore)[0]:
                    continue
                pawn().set_actor_location(c, False, True)
                pawn().get_editor_property("character_movement").set_editor_property("velocity", unreal.Vector(0, 0, 0))
                return True
    pawn().set_actor_location(loc + unreal.Vector(0, 0, 100), False, True)
    return False


def run():
    yield from wait_for_world()
    unreal.SystemLibrary.execute_console_command(world(), "DisableAllScreenMessages")
    g = unreal.GameplayStatics.get_game_mode(world())
    yield 1.0
    g.start_run()
    yield 0.3
    pawn().get_editor_property("health").set_editor_property("invulnerable", True)
    start = pawn().get_actor_location()
    finishes = list(unreal.GameplayStatics.get_all_actors_of_class(world(), unreal.NoirFinishLine))
    fin = finishes[0].get_actor_location() if finishes else start
    way = fin - start
    way_len = max(way.length(), 1.0)

    def progress(loc):  # how far along the start -> finish line
        return ((loc - start).dot(way)) / way_len

    targets = []
    for e in unreal.GameplayStatics.get_all_actors_of_class(world(), unreal.NoirEnemy):
        targets.append(("enemy", e, e.get_editor_property("capsule").get_world_location()))
    for c in unreal.GameplayStatics.get_all_actors_of_class(world(), unreal.NoirClue):
        targets.append(("clue", c, c.get_actor_location()))
    targets.sort(key=lambda t: progress(t[2]))
    if finishes:
        targets.append(("finish", finishes[0], fin))
    p("start", start, "finish", fin, "targets", len(targets))

    walked = []
    stuck = []
    for i, (kind, actor, loc) in enumerate(targets):
        label = actor.get_actor_label()
        state["steer"] = {"loc": loc, "floor_z": pawn().get_actor_location().z}
        t = 0.0
        best = (pawn().get_actor_location() - loc).length()
        last_gain = 0.0
        why = None
        while True:
            if pc().is_tutorial_showing():
                p("tutorial tip shown on the way to", label, "- closing it")
                pc().hide_tutorial()
            if reached(kind, actor, loc):
                break
            me = pawn().get_actor_location()
            dcur = (me - loc).length()
            if dcur < best - 50.0:
                best = dcur
                last_gain = t
            if t - last_gain > STUCK_S:
                why = "no progress for %.0f s, closest %.0f cm" % (STUCK_S, best)
                break
            if me.z < state["steer"]["floor_z"] - 1500.0:
                why = "fell (%.0f cm below the last floor)" % (state["steer"]["floor_z"] - me.z)
                break
            if t > TARGET_S:
                why = "timed out after %.0f s, closest %.0f cm" % (TARGET_S, best)
                break
            yield 0.1
            t += 0.1
        state["steer"] = None
        if why:
            stuck.append({"target": label, "kind": kind, "at": str(pawn().get_actor_location()), "why": why})
            p("NOT REACHED", kind, label, loc, why)
            yield from shot("%02d_stuck_%s" % (i, label))
            teleport_near(actor, loc)
            yield 0.3
        else:
            walked.append(label)
            p("reached", kind, label, "in %.1f s" % t)
        if kind == "enemy" and not actor.is_dead():
            unreal.GameplayStatics.apply_damage(actor, 1000.0, pc(), pawn(), unreal.DamageType)
            yield 0.1
        if kind == "finish":
            yield 1.0

    RESULTS["walked"] = walked
    RESULTS["not_reached"] = stuck
    RESULTS["completed"] = str(g.get_phase())
    p("SUMMARY walked %d/%d, not reached %d, phase %s" % (len(walked), len(targets), len(stuck), g.get_phase()))


def tick(dt):
    if state.get("done"):
        return
    try:
        steer_tick(dt)
    except Exception:
        p("STEER EXCEPTION", traceback.format_exc())
        state["steer"] = None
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
        RESULTS["exception"] = traceback.format_exc().strip().splitlines()[-1]
        finish()
    finally:
        state["busy"] = False


def finish():
    state["done"] = True
    state["steer"] = None
    json.dump(RESULTS, open(D + "results.json", "w"), indent=2)
    p("DONE", NAME)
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
