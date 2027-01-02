# Standalone -game, -nosound, isolated userdir, -ExecCmds="py <path>".
# Controller events go only to the Unreal Slate application in this test process.
import os
import traceback
import unreal

out = os.path.join(unreal.Paths.project_saved_dir(), "Tests", "Controls")
os.makedirs(out, exist_ok=True)
state = {"wait": 0.0, "done": False, "checks": 0, "fail": 0}


def log(text):
    unreal.log("NOIR_CONTROLS: " + text)
    with open(os.path.join(out, "results.txt"), "a") as f:
        f.write(text + "\n")


def check(name, ok):
    state["checks"] += 1
    state["fail"] += int(not ok)
    log(("PASS " if ok else "FAIL ") + name)


def world():
    return next((w for w in unreal.ObjectIterator(unreal.World)
                 if unreal.GameplayStatics.get_player_controller(w, 0)), None)


def controller():
    return unreal.GameplayStatics.get_player_controller(world(), 0)


def widget(cls):
    return next((w for w in unreal.ObjectIterator(cls) if w.is_in_viewport()), None)


def key(name, value):
    return unreal.NoirTestLibrary.test_gamepad_key("Gamepad_" + name, value)


def tap(name):
    key(name, 1)
    yield 0.05
    key(name, 0)
    yield 0.15


def shot(name):
    size = unreal.NoirTestLibrary.save_viewport_with_ui(world(), os.path.join(out, name + ".png"))
    log("frame %s %dx%d" % (name, size.x, size.y))


def run():
    yield 6.0
    menu = widget(unreal.NoirMainMenuWidget)
    check("Main menu", bool(menu))

    yield 0.3
    shot("01_main")
    log("Focused: " + str(menu.has_any_user_focus()))
    yield from tap("DPad_Down")
    shot("01b_select")
    yield from tap("FaceButton_Bottom")
    panel = widget(unreal.NoirSettingsWidget)
    check("Settings visible", bool(panel))
    shot("02_settings")
    if panel:
        yield from tap("DPad_Down")
        yield from tap("DPad_Left")
        settings = unreal.GameUserSettings.get_game_user_settings()
        yield 0.6
        shot("03_display")
        size = settings.get_screen_resolution()
        check("Native borderless %dx%d" % (size.x, size.y), size.x == 1920 and size.y == 1080)
        yield from tap("DPad_Up")
        yield from tap("DPad_Right")
        yield 1.5
        shot("03a_4k")
        size = settings.get_screen_resolution()
        check("4K display %dx%d" % (size.x, size.y), size.x == 3840 and size.y == 2160)
        yield from tap("DPad_Left")
        yield 0.8
        yield from tap("DPad_Down")
        yield from tap("DPad_Right")
        yield 0.6
        yield from tap("DPad_Down")
        yield from tap("DPad_Right")
        yield 0.5
        shot("03b_window")
        yield from tap("FaceButton_Right")
        yield 0.5
        check("Back retains 1280x720", not widget(unreal.NoirSettingsWidget) and settings.get_screen_resolution().x == 1280)
    yield from tap("DPad_Up")
    yield from tap("FaceButton_Bottom")
    yield 1.0
    check("All 21 cases", len(menu.get_level_entries()) == 21)
    shot("04_cases")
    yield from tap("FaceButton_Bottom")
    yield 4.5
    check("Loaded First Night", world().get_name() == "L_T-1")
    if world().get_name() != "L_T-1": return
    pc = controller()
    gm = unreal.GameplayStatics.get_game_mode(world())
    pawn = unreal.GameplayStatics.get_player_pawn(world(), 0)
    shot("05_start")
    x = pawn.get_actor_location().x
    for i in range(20):
        key("LeftY", 1)
        yield 0.0
        if pc.is_tutorial_showing():
            break
    key("LeftY", 0)
    yield 0.25
    check("Stick starts timer and moves", gm.is_running() and pawn.get_actor_location().x > x)
    if pc.is_tutorial_showing():
        shot("06_tip")
        x = pawn.get_actor_location().x
        t = gm.get_run_time()
        for i in range(8):
            key("LeftY", 1)
            yield 0.0
        key("LeftY", 0)
        check("Continued movement and time during tip", pawn.get_actor_location().x > x and gm.get_run_time() > t)
    else:
        check("Tip visible", False)
    yaw = pc.get_control_rotation().yaw
    for i in range(12):
        key("RightX", 0.65)
        yield 0.0
    key("RightX", 0)
    yield 0.2
    angle = abs((pc.get_control_rotation().yaw - yaw + 180) % 360 - 180)
    check("Right stick aim %.2f degrees" % angle, 1 < angle < 18)
    yield from tap("FaceButton_Bottom")
    check("A jumps", pawn.get_noir_movement().is_falling())
    shot("07_jump")
    yield 1.2
    yield from tap("Special_Right")
    check("Menu pauses", pc.is_menu_paused())
    shot("08_pause")
    if pc.is_menu_paused():
        yield from tap("DPad_Down")
        yield from tap("FaceButton_Bottom")
        check("Pause settings", bool(widget(unreal.NoirSettingsWidget)))
        shot("09_pause_settings")
        yield from tap("FaceButton_Right")
        check("Back preserves pause", pc.is_menu_paused())
        yield from tap("FaceButton_Right")
        check("B resumes", not pc.is_menu_paused())
    yield from tap("Special_Left")
    yield 3.0
    log("Restart phase: " + str(unreal.GameplayStatics.get_game_mode(world()).get_phase()))
    check("View restarts", unreal.GameplayStatics.get_game_mode(world()).get_phase() == unreal.NoirRunPhase.WAITING_TO_START)
    shot("10_restart")


def tick(dt):
    if state["done"]:
        return
    state["wait"] -= dt
    if state["wait"] > 0:
        return
    try:
        state["wait"] = next(state["run"]) or 0.0
        return
    except StopIteration:
        pass
    except Exception:
        log(traceback.format_exc())
        check("Script completed", False)
    state["done"] = True
    log("DONE %d/%d" % (state["checks"] - state["fail"], state["checks"]))
    unreal.unregister_slate_post_tick_callback(state["handle"])
    unreal.SystemLibrary.quit_game(world(), None, unreal.QuitPreference.QUIT, False)


state["run"] = run()
state["handle"] = unreal.register_slate_post_tick_callback(tick)
