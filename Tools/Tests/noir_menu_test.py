# Main menu check (2026-12-05): noir buttons, splatter hover, Play -> case files slide, case -> side swipe into the level.
# Run standalone with a fixed 30 fps step so the captured frames match real timing even though saving them is slow:
#   UnrealEditor.exe GameOff24.uproject -game -windowed -ResX=1280 -ResY=720 -benchmark -fps=30 -userdir=<own dir>
#       -ExecCmds="py Tools/Tests/noir_menu_test.py"
# Hover is forced with UNoirMenuButton::SetForceHover (no simulated mouse). Writes <saved>/Tests/menu/:
#   results.json, out.txt, 01_menu.png, 02_hover_play.png, 03_case_files.png, 04_hover_case.png, 05_swipe_cover.png,
#   06_level.png and frames/NNN_*.png (every frame of each animation, for a GIF).
import json
import os
import traceback
import unreal

D = os.path.join(unreal.Paths.project_saved_dir(), "Tests", "menu") + "/"
os.makedirs(D + "frames", exist_ok=True)
RESULTS = {}
LOG = []
S = {"t": 0.0, "step": 0, "frame": 0, "rec": None}


def p(*a):
    s = " ".join(str(x) for x in a)
    LOG.append(s)
    unreal.log("NOIR_MENU: " + s)
    open(D + "out.txt", "w").write("\n".join(LOG))


def result(name, ok, detail):
    RESULTS[name] = {"pass": bool(ok), "detail": str(detail)}
    p("RESULT", name, "PASS" if ok else "FAIL", detail)


def world():
    for w in unreal.ObjectIterator(unreal.World):
        try:
            if unreal.GameplayStatics.get_player_controller(w, 0):
                return w
        except Exception:
            pass
    return None


def shot(name):
    size = unreal.NoirTestLibrary.save_viewport_with_ui(world(), D + name + ".png")
    p("screenshot", name, "%dx%d" % (size.x, size.y) if size.x else "FAILED")


def frame(tag):
    unreal.NoirTestLibrary.save_viewport_with_ui(world(), D + "frames/%03d_%s.png" % (S["frame"], tag))
    S["frame"] += 1


def live(cls):
    w = world()
    return [o for o in unreal.ObjectIterator(cls) if o.get_world() == w] if w else []


def menu():
    m = live(unreal.NoirMainMenuWidget)
    return m[0] if m else None


def button(label):
    for b in live(unreal.NoirMenuButton):
        if str(b.get_label()) == label:
            return b
    return None


def done():
    json.dump(RESULTS, open(D + "results.json", "w"), indent=2)
    p("DONE", sum(1 for r in RESULTS.values() if r["pass"]), "/", len(RESULTS), "passed")
    unreal.unregister_slate_post_tick_callback(S["h"])
    unreal.SystemLibrary.quit_game(world(), None, unreal.QuitPreference.QUIT, False)


def next_step(dt_reset=True):
    S["step"] += 1
    if dt_reset:
        S["t"] = 0.0


def tick(dt):
    S["t"] += dt
    try:
        st, t = S["step"], S["t"]
        if S["rec"]:
            frame(S["rec"])
        if st == 0 and t > 4.0:
            w = world()
            m = menu()
            result("opens_on_main_menu", w.get_name() == "L_MainMenu" and m is not None, "map %s, menu %s" % (w.get_name(), m))
            play = button("PLAY")
            result("buttons_built", play is not None and button("QUIT") is not None,
                   [str(b.get_label()) for b in live(unreal.NoirMenuButton)])
            shot("01_menu")
            S["frame_start"] = S["frame"]
            S["rec"] = "hover"
            play.set_force_hover(True)
            next_step()
        elif st == 1 and t > 0.4:
            S["rec"] = None
            play = button("PLAY")
            result("hover_lights_button", play.is_lit(), "PLAY lit=%s" % play.is_lit())
            shot("02_hover_play")
            S["rec"] = "slide"
            m = menu()
            m.call_method("HandlePlay")  # what the PLAY button calls
            next_step()
        elif st == 2 and t > 0.25:
            play = button("PLAY")
            play.set_force_hover(False)
            if t > 0.7:
                S["rec"] = None
                m = menu()
                entries = m.get_level_entries()
                result("play_opens_case_files", m.is_level_select_open() and len(entries) == 21,
                       "open=%s, entries=%d" % (m.is_level_select_open(), len(entries)))
                shot("03_case_files")
                entries[0].get_menu_button().set_force_hover(True)
                S["rec"] = "hovercase"
                next_step()
        elif st == 3 and t > 0.4:
            S["rec"] = None
            shot("04_hover_case")
            S["rec"] = "swipe"
            S["menu_world"] = world().get_name()
            menu().get_level_entries()[0].handle_clicked()
            next_step()
        elif st == 4:
            # One shot once the wipe covers the screen (a 0.04 s window can fall between two 30 fps ticks).
            if t > 0.30 and not S.get("shot05"):
                S["shot05"] = True
                shot("05_swipe_cover")
            w = world()
            if w and w.get_name() == "L_T-1" and unreal.GameplayStatics.get_player_pawn(w, 0):
                S["loaded_at"] = t
                next_step()
            elif t > 30.0:
                result("case_opens_level", False, "still on %s after 30 s" % (w.get_name() if w else None))
                S["rec"] = None
                done()
        elif st == 5 and t > 1.2:
            S["rec"] = None
            w = world()
            pawn = unreal.GameplayStatics.get_player_pawn(w, 0)
            result("case_opens_level", w.get_name() == "L_T-1" and isinstance(pawn, unreal.NoirCharacter),
                   "map %s, pawn %s, load %.2f s" % (w.get_name(), pawn.get_class().get_name() if pawn else None, S["loaded_at"]))
            wipes = live(unreal.NoirScreenWipeWidget)
            result("swipe_reveals_and_cleans_up", len([x for x in wipes if x.is_in_viewport()]) == 0,
                   "wipe widgets still in viewport: %d" % len([x for x in wipes if x.is_in_viewport()]))
            shot("06_level")
            done()
    except Exception:
        p("EXCEPTION", traceback.format_exc())
        result("script_ran_to_end", False, traceback.format_exc().strip().splitlines()[-1])
        S["rec"] = None
        done()


S["h"] = unreal.register_slate_post_tick_callback(tick)
p("registered")
