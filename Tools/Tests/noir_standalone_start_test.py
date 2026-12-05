# Standalone start check (packaged-style): the game opens on the default map (L_MainMenu), Play -> first case
# opens the first level with the new player.
#   UnrealEditor.exe GameOff24.uproject -nosound -game -windowed -ResX=1280 -ResY=720 -userdir=<own dir>
#       -ExecCmds="py Tools/Tests/noir_standalone_start_test.py"
# Writes <saved>/Tests/standalone/out.txt, results.json, 01_main_menu.png, 02_after_play.png, then quits.
import json
import os
import traceback
import unreal

D = os.path.join(unreal.Paths.project_saved_dir(), "Tests", "standalone") + "/"
os.makedirs(D, exist_ok=True)
RESULTS = {}
LOG = []
state = {"t": 0.0, "step": 0}


def p(*a):
    s = " ".join(str(x) for x in a)
    LOG.append(s)
    unreal.log("NOIR_STANDALONE: " + s)
    open(D + "out.txt", "w").write("\n".join(LOG))


def result(name, ok, detail):
    RESULTS[name] = {"pass": bool(ok), "detail": str(detail)}
    p("RESULT", name, "PASS" if ok else "FAIL", detail)


def game_world():
    for w in unreal.ObjectIterator(unreal.World):
        try:
            if unreal.GameplayStatics.get_player_controller(w, 0):
                return w
        except Exception:
            pass
    return None


def shot(name):
    size = unreal.NoirTestLibrary.save_viewport_with_ui(game_world(), D + name + ".png")
    p("screenshot", name, "%dx%d" % (size.x, size.y) if size.x else "FAILED")


def done():
    json.dump(RESULTS, open(D + "results.json", "w"), indent=2)
    p("DONE", sum(1 for r in RESULTS.values() if r["pass"]), "/", len(RESULTS), "passed")
    unreal.unregister_slate_post_tick_callback(state["h"])
    unreal.SystemLibrary.quit_game(game_world(), None, unreal.QuitPreference.QUIT, False)


def tick(dt):
    state["t"] += dt
    try:
        if state["step"] == 0 and state["t"] > 6.0:
            state["step"] = 1
            w = game_world()
            gm = unreal.GameplayStatics.get_game_mode(w)
            menus = [m for m in unreal.ObjectIterator(unreal.NoirMainMenuWidget)
                     if m.get_outermost() == w.get_outermost() or m.get_world() == w]
            result("opens_on_main_menu", w.get_name() == "L_MainMenu" and gm.get_class().get_name() == "NoirMenuGameMode" and len(menus) == 1,
                   "map %s, game mode %s, menu widgets %d" % (w.get_name(), gm.get_class().get_name(), len(menus)))
            shot("01_main_menu")
            if menus:
                menus[0].call_method("HandlePlay")  # Play opens the case files (2026-12-05) ...
                menus[0].get_level_entries()[0].handle_clicked()  # ... and the first case swipes into L_0-0
                state["t"] = 0.0
            else:
                done()
        elif state["step"] == 1 and state["t"] > 8.0:
            state["step"] = 2
            w = game_world()
            gm = unreal.GameplayStatics.get_game_mode(w)
            pawn = unreal.GameplayStatics.get_player_pawn(w, 0)
            result("play_opens_first_level", w.get_name() == "L_0-0" and isinstance(gm, unreal.NoirGameMode)
                   and pawn is not None and pawn.get_class().get_name() == "BP_NoirPlayer_C",
                   "map %s, game mode %s, pawn %s" % (w.get_name(), gm.get_class().get_name() if gm else None,
                                                      pawn.get_class().get_name() if pawn else None))
            shot("02_after_play")
            done()
    except Exception:
        p("EXCEPTION", traceback.format_exc())
        result("script_ran_to_end", False, traceback.format_exc().strip().splitlines()[-1])
        state["step"] = 9
        done()


state["h"] = unreal.register_slate_post_tick_callback(tick)
p("registered")
