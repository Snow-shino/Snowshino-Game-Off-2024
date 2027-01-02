# /Game/Levels/ChT/L_T-1 -game -nosound -benchmark -fps=60 -userdir=<isolated>
# -ExecCmds="py <absolute path>/noir_ferry_test.py fast" (omit fast for the normal route).
# Unreal gamepad events from spawn. No damage overrides, position writes or forced velocity.
import math
import os
import traceback
import unreal

fast = "noir_ferry_test.py fast" in unreal.SystemLibrary.get_command_line()
route_name = "fast" if fast else "normal"
out = os.path.join(unreal.Paths.project_saved_dir(), "Tests", "Ferry", route_name)
os.makedirs(out, exist_ok=True)


def log(message):
    unreal.log("NOIR_FERRY: " + message)
    with open(os.path.join(out, "results.txt"), "a", encoding="utf-8") as f:
        f.write(message + "\n")


def key(button, value):
    unreal.NoirTestLibrary.test_gamepad_key("Gamepad_" + button, value)


def screenshot(name):
    size = unreal.NoirTestLibrary.save_viewport_with_ui(world, os.path.join(out, name + ".png"))
    if not size.x:
        raise RuntimeError("Could not capture " + name)


def run():
    global world
    yield 3.0
    world = next(w for w in unreal.ObjectIterator(unreal.World)
                 if unreal.GameplayStatics.get_player_controller(w, 0))
    assert world.get_name() == "L_T-1", world.get_name()
    pawn = unreal.GameplayStatics.get_player_pawn(world, 0)
    gm = unreal.GameplayStatics.get_game_mode(world)
    move = pawn.get_editor_property("character_movement")
    log("First Night " + route_name + " | positions cm, horizontal speeds m/s")
    seen = set()

    def step(name, end, lane=0, jump=False):
        if jump:
            key("FaceButton_Bottom", 1)
        speeds = []
        for frame in range(180):
            p = pawn.get_actor_location()
            v = pawn.get_velocity()
            speeds.append(math.hypot(v.x, v.y) / 100)
            if jump and frame == 3:
                key("FaceButton_Bottom", 0)
            if move.is_wall_running():
                seen.add("wall")
            if move.is_sliding():
                seen.add("slide")
            if p.x >= end or gm.get_phase() == unreal.NoirRunPhase.COMPLETED:
                if jump and frame < 3:
                    key("FaceButton_Bottom", 0)
                log("%s %.3fs x%.0f y%.0f z%.0f speed %.2f min %.2f max %.2f" %
                    (name, gm.get_run_time(), p.x, p.y, p.z, speeds[-1], min(speeds), max(speeds)))
                return
            if p.z < -350:
                break
            key("LeftY", 1)
            key("LeftX", max(-1, min(1, (lane - p.y) / 120)))
            yield 0.0
        raise RuntimeError("Blocked at %s %s" % (name, pawn.get_actor_location()))

    yield from step("approach", 1000)
    screenshot("01_ferry")
    if fast:
        key("FaceButton_Right", 1)
        yield from step("takeoff", 1500, -160)
        key("FaceButton_Right", 0)
        yield from step("cut", 2390, -160, jump=True)
        screenshot("02_gap")
        assert pawn.get_actor_location().z > 140, "did not clear middle landing"
        yield from step("lip", 2750, -160)
        assert pawn.get_actor_location().y < -75, "missed fast lane"
        yield from step("rejoin", 3760, -65)
    else:
        yield from step("takeoff", 1500)
        yield from step("jump1", 2390, jump=True)
        screenshot("02_gap")
        yield from step("rejoin", 3760, jump=True)
    key("FaceButton_Right", 1)
    yield from step("slide", 4500)
    screenshot("03_slide")
    yield from step("approach_wall", 5150, -65)
    key("FaceButton_Right", 0)
    yield from step("wall", 5860, -65, jump=True)
    screenshot("04_wall")
    yield from step("landing", 6940, -65)
    screenshot("05_landing")
    yield from step("zig", 7990, -65)
    yield from step("wall2", 8650, -65, jump=True)
    yield from step("switch", 9230, 105, jump=True)
    screenshot("06_switch")
    yield from step("exit", 9580, 105, jump=True)
    yield from step("goal", 10350)
    assert {"wall", "slide"} <= seen, seen
    assert gm.get_phase() == unreal.NoirRunPhase.COMPLETED, "Did not finish"
    yield 0.25
    screenshot("07_finish")


def tick(dt):
    global wait
    wait -= dt
    if wait > 0:
        return
    try:
        wait = next(route)
        return
    except StopIteration:
        log("DONE PASS")
    except Exception:
        log("FAIL " + traceback.format_exc())
        if world:
            screenshot("blocked")
    finally:
        if route.gi_frame is None:
            unreal.unregister_slate_post_tick_callback(handle)
            if world:
                unreal.SystemLibrary.quit_game(world, None, unreal.QuitPreference.QUIT, False)


world = None
route = run()
wait = 0
handle = unreal.register_slate_post_tick_callback(tick)
