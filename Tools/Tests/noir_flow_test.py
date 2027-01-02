# Standalone -game -nosound -benchmark -fps=60, separate userdir.
# Run with -ExecCmds="py Tools/Tests/noir_flow_test.py" on L_T-1 or L_2-0.
# Add "fast" to the Python arguments for the gallery and dash route.
# No teleports. Intake uses controller input. Roll Call uses directional movement,
# a real revolver shot against the killer and proximity damage for other enemies.
import math
import os
import traceback
import unreal

out = os.path.join(unreal.Paths.project_saved_dir(), "Tests", "Flow")
os.makedirs(out, exist_ok=True)


def log(text):
    unreal.log("NOIR_FLOW: " + text)
    with open(os.path.join(out, "results.txt"), "a") as f:
        f.write(text + "\n")


def key(name, value):
    unreal.NoirTestLibrary.test_gamepad_key("Gamepad_" + name, value)


def run():
    yield 3.0
    world = next(w for w in unreal.ObjectIterator(unreal.World)
                 if unreal.GameplayStatics.get_player_controller(w, 0))
    pc = unreal.GameplayStatics.get_player_controller(world, 0)
    pawn = unreal.GameplayStatics.get_player_pawn(world, 0)
    gm = unreal.GameplayStatics.get_game_mode(world)
    move = pawn.get_editor_property("character_movement")
    cards = pawn.get_editor_property("card_component")
    pawn.get_editor_property("health").set_editor_property("invulnerable", True)
    fast = "noir_flow_test.py fast" in unreal.SystemLibrary.get_command_line()
    log("route: " + ("fast" if fast else world.get_name()))
    seen = set()
    enemies = unreal.GameplayStatics.get_all_actors_of_class(world, unreal.NoirEnemy)

    def clear_ahead():
        # Control combat variance while testing movement and the real exit gate.
        case = gm.get_editor_property("case")
        for enemy in enemies:
            if enemy.is_dead() or (enemy.get_actor_location() - pawn.get_actor_location()).length() > 1100:
                continue
            if enemy.get_suspect_state() == unreal.NoirSuspectState.CLEARED:
                continue
            if enemy == case.get_culprit_enemy():
                continue
            unreal.GameplayStatics.apply_damage(enemy, 1000.0, pc, pawn, unreal.DamageType)

    def shot(name):
        size = unreal.NoirTestLibrary.save_viewport_with_ui(world, os.path.join(out, name + ".png"))
        if not size.x:
            raise RuntimeError("capture failed: " + name)

    def step(name, end, lane=0, turn=False, jump=False):
        if jump:
            key("FaceButton_Bottom", 1)
        for frame in range(180):
            pos = pawn.get_actor_location()
            if enemies:
                clear_ahead()
            along, side = (-pos.y, pos.x) if turn else (pos.x, pos.y)
            if frame == 3 and jump:
                key("FaceButton_Bottom", 0)
            if move.is_wall_running():
                seen.add("wall")
            if move.is_sliding():
                seen.add("slide")
            if pc.is_tutorial_showing():
                seen.add("tip")
            if along >= end or gm.get_phase() == unreal.NoirRunPhase.COMPLETED:
                v = pawn.get_velocity()
                log("%s %.2fs x%.0f y%.0f z%.0f speed %.0f clues %d" %
                    (name, gm.get_run_time(), pos.x, pos.y, pos.z, math.hypot(v.x, v.y), gm.get_clues_found()))
                return
            if pos.z < -350:
                break
            steer = min(1, max(-1, (lane - side) / 120))
            if enemies:
                pc.set_control_rotation(unreal.Rotator(roll=0, pitch=0, yaw=-90 if turn else 0))
                pawn.add_movement_input(unreal.Vector(steer, -1, 0) if turn else unreal.Vector(1, steer, 0), 1, True)
            else:
                key("LeftY", 1)
                key("LeftX", steer)
            yield 0.0
        shot("blocked_" + name)
        raise RuntimeError("%s at %s" % (name, pawn.get_actor_location()))

    def slide(on):
        key("FaceButton_Right", int(on))

    if world.get_name() == "L_T-1":
        yield from step("start", 600)
        shot("01_tip")
        key("LeftY", 0)
        yield 0.35
        assert pawn.get_velocity().x < 50, "braking"
        yield from step("approach", 1500)
        yield from step("jump1", 2390, jump=True)
        yield from step("jump2", 3760, jump=True)
        slide(True)
        yield from step("slide", 4500)
        shot("02_slide")
        yield from step("approach_wall", 5150, -65)
        slide(False)
        yield from step("wall", 5860, -65, jump=True)
        shot("03_wall")
        yield from step("landing", 6940, -65)
        yield from step("zig", 7990, -65)
        yield from step("wall2", 8650, -65, jump=True)
        yield from step("switch", 9230, 105, jump=True)
        shot("04_switch")
        yield from step("exit", 9580, 105, jump=True)
        yield from step("goal", 10350)
        assert {"tip", "wall", "slide"} <= seen, seen
        assert gm.get_phase() == unreal.NoirRunPhase.COMPLETED
        shot("05_finish")
        return

    gm.start_run()
    yield from step("lobby", 1290)
    yield from step("desk", 2450, -145, jump=True)
    shot("01_desk")
    yield from step("takeoff", 2940, -145)
    yield from step("wall", 3650, -145, jump=True)
    shot("02_wall")
    yield from step("arrival", 4500, -100)
    yield from step("board", 4820, -70)
    yield from step("roster", 4980)
    shot("03_roster")
    assert gm.get_clues_found() == 2
    if fast:
        yield from step("boost", 5030, jump=True)
        key("LeftTrigger", 1)
        yield from step("gallery", 5480)
        key("LeftTrigger", 0)
        assert pawn.get_actor_location().z > 300
    else:
        yield from step("side", 5030, 460, jump=True)
        yield from step("walk", 5770, 460)
    shot("04_route")
    yield from step("suspect_approach", 6170)
    shot("04b_suspects")
    # Use the actual revolver against the exposed suspect during the run.
    case = gm.get_editor_property("case")
    killer = case.get_culprit_enemy()
    assert case.is_culprit_exposed()
    assert "Revolver" in cards.get_active_card().get_name()
    aim = killer.get_actor_location() - pawn.get_editor_property("camera").get_world_location()
    pc.set_control_rotation(unreal.Rotator(roll=0, pitch=math.degrees(math.atan2(aim.z, math.hypot(aim.x, aim.y))),
                                           yaw=math.degrees(math.atan2(aim.y, aim.x))))
    # GetPlayerViewPoint reads the camera manager's last completed frame.
    yield 0.0
    shot("04c_aim")
    cards.start_attack()
    cards.stop_attack()
    pc.set_control_rotation(unreal.Rotator(roll=0, pitch=0, yaw=0))
    assert killer.is_dead(), "revolver missed exposed suspect"
    log("revolver closed case at %.2fs" % gm.get_run_time())
    yield from step("suspects", 6450)
    yield from step("corridor", 6950)
    slide(True)
    yield from step("beam", 7440)
    shot("05_slide")
    yield from step("turn", 7880)
    for frame in range(60):
        if frame == 12:
            slide(False)
        if frame == 28:
            shot("05b_corner")
        yaw = -math.pi * (frame + 1) / 120
        pc.set_control_rotation(unreal.Rotator(roll=0, pitch=0, yaw=math.degrees(yaw)))
        pawn.add_movement_input(unreal.Vector(math.cos(yaw), math.sin(yaw), 0), 1, True)
        yield 0.0
    slide(False)
    shot("05c_arch")
    yield from step("vault", 880, 8650, True)
    shot("06_vault")
    target = 8650 if fast else 8920
    yield from step("edge", 1780, target, True)
    if fast:
        yield from step("launch", 2010, target, True, True)
        key("LeftTrigger", 1)
        yield from step("dash", 2510, target, True)
        key("LeftTrigger", 0)
        assert cards.is_dashing()
    else:
        yield from step("desk1", 2290, target, True, True)
        yield from step("desk2", 2660, target, True, True)
        pawn.jump()
    shot("07_crossing")
    yield from step("finish", 4300, 8650, True)
    assert gm.get_phase() == unreal.NoirRunPhase.COMPLETED
    assert gm.get_last_result().case_outcome == unreal.NoirCaseOutcome.CLOSED
    shot("08_finish")
    assert {"wall", "slide"} <= seen, seen


def tick(dt):
    global wait
    wait -= dt
    if wait > 0:
        return
    try:
        wait = next(route) or 0.0
        return
    except StopIteration:
        log("DONE PASS")
    except Exception:
        log("FAIL " + traceback.format_exc())
    unreal.unregister_slate_post_tick_callback(handle)
    world = next(w for w in unreal.ObjectIterator(unreal.World)
                 if unreal.GameplayStatics.get_player_controller(w, 0))
    unreal.SystemLibrary.quit_game(world, None, unreal.QuitPreference.QUIT, False)


route = run()
wait = 0
handle = unreal.register_slate_post_tick_callback(tick)
