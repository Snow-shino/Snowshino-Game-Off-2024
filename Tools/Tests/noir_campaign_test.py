# Standalone functional test. Use an empty isolated -userdir with -nosteam -nosound.
# Start /Game/Levels/ChT/L_T-1 -game -benchmark -fps=60 -ExecCmds="py Tools/Tests/noir_campaign_test.py"
# Teleports, invulnerability and direct damage test progression only.
import os
import re
import traceback
import unreal

gs = unreal.GameplayStatics
args = unreal.SystemLibrary.get_command_line().lower()
assert "-nosteam" in args and "-userdir=" in args and "-nosound" in args
out = os.path.join(unreal.Paths.project_saved_dir(), "Campaign")
os.makedirs(out, exist_ok=True)
with open(os.path.join(unreal.Paths.project_dir(), "Config", "DefaultGame.ini"), encoding="utf-8-sig") as f:
    names = re.findall(r'^\+Levels=\(Map="[^"]+\.([^"]+)"', f.read(), re.M)


def active_world(name):
    return next(w for w in unreal.ObjectIterator(unreal.World)
                if w.get_name() == name and gs.get_player_controller(w, 0))


def capture(w, name):
    assert unreal.NoirTestLibrary.save_viewport_with_ui(w, os.path.join(out, name + ".png")).x > 0


def complete(name):
    w = active_world(name)
    pc = gs.get_player_controller(w, 0)
    pawn = gs.get_player_pawn(w, 0)
    gm = gs.get_game_mode(w)
    pawn.get_editor_property("health").set_editor_property("invulnerable", True)
    clues = gs.get_all_actors_of_class(w, unreal.NoirClue)
    finishes = gs.get_all_actors_of_class(w, unreal.NoirFinishLine)
    assert finishes, name + " missing exit"
    finish = finishes[0]
    gm.start_run()
    yield .15
    capture(w, name + "_start")
    for clue in clues:
        pawn.set_actor_location(clue.get_actor_location(), False, True)
        yield .1
    assert gm.get_clues_found() == len(clues), name + " clues"
    case = gm.get_editor_property("case")
    killer = case.get_culprit_enemy() if case else None
    if killer:
        gs.apply_damage(killer, 1000.0, pc, pawn, unreal.DamageType)
        yield .15
        assert case.get_outcome() == unreal.NoirCaseOutcome.CLOSED, name + " case"
    for enemy in gs.get_all_actors_of_class(w, unreal.NoirEnemy):
        if not enemy.is_dead():
            gs.apply_damage(enemy, 1000.0, pc, pawn, unreal.DamageType)
    yield .25
    assert gm.is_level_cleared(), name + " enemies"
    pawn.set_actor_location(finish.get_actor_location(), False, True)
    yield .7
    capture(w, name + "_result")
    assert gm.get_phase() == unreal.NoirRunPhase.COMPLETED, name + " finish"
    unreal.log("CAMPAIGN PASS " + name + " clues=" + str(len(clues)))
    pc.go_to_next_level()


def run():
    assert names
    for name in names:
        yield 1.25
        yield from complete(name)
    yield 1.5
    capture(active_world("L_MainMenu"), "end_menu")
    unreal.log("CAMPAIGN DONE " + str(len(names)))


def tick(dt):
    global wait
    wait -= dt
    if wait > 0:
        return
    try:
        wait = next(gen)
        return
    except StopIteration:
        pass
    except Exception:
        unreal.log_error("CAMPAIGN FAIL " + traceback.format_exc())
    unreal.unregister_slate_post_tick_callback(handle)
    current = next(w for w in unreal.ObjectIterator(unreal.World) if gs.get_player_controller(w, 0))
    unreal.SystemLibrary.execute_console_command(current, "quit")


wait = 0
gen = run()
handle = unreal.register_slate_post_tick_callback(tick)
