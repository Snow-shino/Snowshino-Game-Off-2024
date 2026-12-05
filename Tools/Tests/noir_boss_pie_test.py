# Scripted PIE test for the boss system in L_BossTest (made by Tools/Setup/noir_boss_setup.py).
# UnrealEditor.exe GameOff24.uproject /Game/Levels/Test/L_BossTest -userdir=<own dir> -ExecCmds="py <this file>"
# Checks: boss dormant until the arena, bar at the bottom, attacks, revolver hits, relocate on hit, phase 2
# shield + minions, revive, phase 3 ring, defeat -> level complete, death mid-fight resets the boss.
# Writes <saved>/Tests/boss/boss_out.txt + boss_results.json and screenshots NN_*.png, then quits.
import json
import math
import os
import traceback
import unreal

D = os.path.join(unreal.Paths.project_saved_dir(), "Tests", "boss") + "/"
os.makedirs(D, exist_ok=True)
RESULTS = {}
LOG = []
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
state = {"gen": None, "wait": 0.0}
S = unreal.NoirBossState


def p(*a):
    s = " ".join(str(x) for x in a)
    LOG.append(s)
    unreal.log("NOIR_BOSS_PIE: " + s)
    open(D + "boss_out.txt", "w").write("\n".join(LOG))


def result(name, ok, detail):
    RESULTS[name] = {"pass": bool(ok), "detail": str(detail)}
    p("RESULT", name, "PASS" if ok else "FAIL", detail)


def shot(name):
    yield 0.0
    size = unreal.NoirTestLibrary.save_viewport_with_ui(world(), D + name + ".png")
    p("screenshot", D + name + ".png", "%dx%d" % (size.x, size.y) if size.x else "FAILED")


def world():
    return ues.get_game_world()


def gm():
    return unreal.GameplayStatics.get_game_mode(world())


def pawn():
    return unreal.GameplayStatics.get_player_pawn(world(), 0)


def pc():
    return unreal.GameplayStatics.get_player_controller(world(), 0)


def all_of(cls):
    return list(unreal.GameplayStatics.get_all_actors_of_class(world(), cls))


def boss():
    b = all_of(unreal.NoirBoss)
    return b[0] if b else None


def arena():
    a = all_of(unreal.NoirBossArena)
    return a[0] if a else None


def boss_bullets(b):
    return [x for x in all_of(unreal.NoirEnemyProjectile) if x.get_owner() == b]


def minions():
    return [e for e in all_of(unreal.NoirEnemy) if not e.is_dead()]


def teleport(loc, yaw=0.0):
    pawn().set_actor_location_and_rotation(loc, unreal.Rotator(0, 0, yaw), False, True)
    pawn().get_controller().set_control_rotation(unreal.Rotator(0, 0, yaw))


def look_at(target):
    cam = pawn().get_editor_property("camera").get_world_location()
    d = target - cam
    yaw = math.degrees(math.atan2(d.y, d.x))
    pitch = math.degrees(math.atan2(d.z, math.hypot(d.x, d.y)))
    pawn().get_controller().set_control_rotation(unreal.Rotator(0, pitch, yaw))


def stand_near(b, dist=450.0):
    """Stand on the boss's level with a clear line to it."""
    loc = b.get_actor_location()
    if b.get_point_index() == 0:  # on the slab: stand beside it on the slab
        spot = loc + unreal.Vector(0, dist, -60)
    else:
        d = unreal.Vector(-loc.x, -loc.y, 0)
        n = max(1.0, math.hypot(d.x, d.y))
        spot = loc + unreal.Vector(d.x / n * dist, d.y / n * dist, -60)
    teleport(spot)
    look_at(b.get_editor_property("capsule").get_world_location())


def wait_for_world(timeout=60.0):
    t = 0.0
    while t < timeout:
        w = world()
        if w and unreal.GameplayStatics.get_player_pawn(w, 0):
            return True
        yield 0.2
        t += 0.2
    return False


def game_time():
    w = world()
    return unreal.GameplayStatics.get_time_seconds(w) if w else 0.0


def wait_until(cond, timeout):
    """Timeout in game seconds: on the first fight after startup, shader hitches made game time run ~10x
    slower than wall time and wall-clock waits gave up before the boss had attacked (2026-12-05)."""
    start = game_time()
    wall = 0.0
    while game_time() - start < timeout and wall < timeout * 15.0:
        if cond():
            return True
        yield 0.05
        wall += 0.05
    return cond()


def hit_with_revolver(b, tries=5):
    """Fire the revolver at the boss until one hit lands. Returns True if the revolver did it."""
    cards = pawn().get_editor_property("card_component")
    revolver = unreal.load_asset("/Game/BPS/Player/Cards/DA_Card_Revolver")
    before = b.get_hits_left()
    yield from wait_until(lambda: b.is_vulnerable(), 3.0)
    for _ in range(tries):
        cards.try_add_card(revolver)
        stand_near(b)
        yield 0.05
        look_at(b.get_editor_property("capsule").get_world_location())
        cards.start_attack()
        yield 0.0
        cards.stop_attack()
        yield 0.15
        if b.get_hits_left() < before:
            return True
        yield from wait_until(lambda: b.is_vulnerable(), 1.0)
    return False


def damage(target, amount=100.0):
    unreal.GameplayStatics.apply_damage(target, amount, pc(), pawn(), unreal.DamageType)


def kill_minions():
    for e in minions():
        damage(e)


def run():
    yield from wait_for_world()
    unreal.SystemLibrary.execute_console_command(world(), "DisableAllScreenMessages")
    g = gm()
    b = boss()
    a = arena()
    result("setup", isinstance(g, unreal.NoirGameMode) and b is not None and a is not None,
           "game mode %s, boss %s, arena %s" % (g.get_class().get_name() if g else None, b, a))
    if not b:
        return
    yield 1.0
    result("dormant_before_arena", b.get_boss_state() == S.DORMANT and b.get_bar_widget() is None,
           "state %s, bar %s" % (b.get_boss_state(), b.get_bar_widget()))
    yield from shot("01_corridor")

    # Walk into the arena -> fight starts, bar shows.
    g.start_run()
    pawn().get_editor_property("health").set_editor_property("invulnerable", True)
    teleport(unreal.Vector(-1700, 0, 120))
    started = yield from wait_until(lambda: b.get_boss_state() != S.DORMANT, 1.0)
    via = "arena trigger"
    if not started:
        a.trigger_enter()
        via = "TriggerEnter() (overlap did not fire on teleport)"
    yield 0.2
    look_at(b.get_actor_location())
    bar = b.get_bar_widget()
    result("arena_starts_fight", b.get_boss_state() in (S.INTRO, S.FIGHTING) and bar is not None,
           "via %s, state %s, bar %s" % (via, b.get_boss_state(), bar))
    yield from shot("02_intro_bar")

    # First attack.
    yield from wait_until(lambda: b.get_boss_state() == S.FIGHTING, 3.0)
    look_at(b.get_actor_location())
    seen = yield from wait_until(lambda: len(boss_bullets(b)) > 0, 5.0)
    yield 0.1
    yield from shot("03_boss_shoots")
    result("boss_attacks", seen and b.get_phase_index() == 0, "bullets %d, phase %d" % (len(boss_bullets(b)), b.get_phase_index()))

    # Phase 1: two revolver hits, relocating each time.
    loc0 = b.get_actor_location()
    ok1 = yield from hit_with_revolver(b)
    loc1 = b.get_actor_location()
    yield 0.1
    yield from shot("04_hit_relocated")
    result("revolver_hits_boss", ok1 and b.get_hits_left() == 8, "hits left %d" % b.get_hits_left())
    result("relocates_on_hit", (loc1 - loc0).length() > 300.0, "moved %.0f cm to point %d" % ((loc1 - loc0).length(), b.get_point_index()))
    result("bar_tracks_hits", bar.get_shown_hits() == b.get_hits_left(), "bar %d, boss %d" % (bar.get_shown_hits(), b.get_hits_left()))
    ok2 = yield from hit_with_revolver(b)
    if not ok2:
        damage(b)
    ok3 = yield from hit_with_revolver(b)
    if not ok3:
        damage(b)

    # Phase 2: shield + minions.
    yield from wait_until(lambda: b.get_boss_state() == S.FIGHTING, 3.0)
    yield 0.3
    stand_near(b, 900.0)
    n = b.get_minions_alive()
    result("phase2_shield_and_minions", b.get_phase_index() == 1 and b.is_shielded() and n >= 3,
           "phase %d, shielded %s, minions %d, hits %d" % (b.get_phase_index(), b.is_shielded(), n, b.get_hits_left()))
    yield from shot("05_phase2_shielded")
    before = b.get_hits_left()
    damage(b)
    yield 0.1
    result("shield_blocks_hits", b.get_hits_left() == before, "hits %d -> %d" % (before, b.get_hits_left()))

    # Kill one minion, wait: it gets stitched back up.
    m = minions()
    alive_before = b.get_minions_alive()
    if m:
        damage(m[0])
    yield 0.2
    dropped = b.get_minions_alive() == alive_before - 1
    revive = unreal.load_asset("/Game/BPS/Bosses/DA_Boss_Coroner").get_editor_property("revive_delay")
    back = yield from wait_until(lambda: b.get_minions_alive() >= alive_before, revive + 1.5)
    result("minion_revived", dropped and back, "alive %d -> %d -> %d after %.1f s" % (alive_before, alive_before - 1, b.get_minions_alive(), revive))
    look_at(b.get_actor_location())
    yield from shot("06_minion_revived")

    # Phase 2 bullet hell: the room fills up (spirals, alternating-height rings, curtains).
    # Stand well back so the screenshot shows the pattern, not the boss filling the frame.
    stand_near(b, 1600.0)
    hell = {"n": 0, "dt": []}

    def hell_seen():
        look_at(b.get_actor_location())
        n = len(boss_bullets(b))
        hell["n"] = max(hell["n"], n)
        if n >= 20:
            hell["dt"].append(unreal.GameplayStatics.get_world_delta_seconds(world()))
        return hell["n"] >= 40
    seen_hell = yield from wait_until(hell_seen, 20.0)
    yield 0.1
    yield from shot("06b_phase2_bullet_hell")
    result("phase2_bullet_hell", seen_hell, "most boss bullets at once: %d" % hell["n"])
    if hell["dt"]:
        p("FRAME phase 2 with 20+ boss bullets: %d samples, avg %.1f ms, worst %.1f ms" % (
            len(hell["dt"]), 1000.0 * sum(hell["dt"]) / len(hell["dt"]), 1000.0 * max(hell["dt"])))

    # Clear them fast, then hit him through phase 2.
    kill_minions()
    yield 0.1
    result("shield_drops_when_clear", not b.is_shielded(), "shielded %s, minions %d" % (b.is_shielded(), b.get_minions_alive()))
    yield from shot("07_shield_down")
    guard = 0
    while b.get_phase_index() == 1 and guard < 12:
        guard += 1
        kill_minions()
        yield 0.05
        if not (yield from hit_with_revolver(b, tries=2)):
            kill_minions()
            yield from wait_until(lambda: b.is_vulnerable(), 1.0)
            damage(b)
        yield 0.1
    p("phase 2 done after", guard, "rounds, hits", b.get_hits_left())

    # Phase 3: watch for a dense pattern.
    yield from wait_until(lambda: b.get_boss_state() == S.FIGHTING, 3.0)
    result("phase3_reached", b.get_phase_index() == 2, "phase %d, hits %d" % (b.get_phase_index(), b.get_hits_left()))
    teleport(unreal.Vector(-1500, 0, 120))
    ring = {"n": 0}
    frames = []
    # A picked-up Tommy Gun's burst kept firing after stop_attack and killed him mid-watch (2026-12-05):
    # let it run out aimed away, then watch with the aim over his head (his bullets stay in frame below).
    pawn().get_editor_property("card_component").stop_attack()
    pawn().get_controller().set_control_rotation(unreal.Rotator(0, 0, 90))
    yield 1.0

    def ring_seen():
        kill_minions()
        look_at(b.get_actor_location() + unreal.Vector(0, 0, 350))
        n = len(boss_bullets(b))
        ring["n"] = max(ring["n"], n)
        frames.append(unreal.GameplayStatics.get_world_delta_seconds(world()))
        return ring["n"] >= 20
    seen_ring = yield from wait_until(ring_seen, 15.0)
    yield 0.15
    yield from shot("08_phase3_bullet_hell")
    result("phase3_bullet_hell", seen_ring, "most boss bullets at once: %d" % ring["n"])
    if frames:
        p("FRAME phase 3: %d samples, avg %.1f ms, worst %.1f ms" % (
            len(frames), 1000.0 * sum(frames) / len(frames), 1000.0 * max(frames)))

    # Finish him.
    guard = 0
    while not b.is_defeated() and guard < 10:
        guard += 1
        kill_minions()
        if not (yield from hit_with_revolver(b, tries=2)):
            yield from wait_until(lambda: b.is_vulnerable(), 1.0)
            damage(b)
        yield 0.1
    yield 0.2
    result("boss_defeated", b.is_defeated() and len(minions()) == 0, "state %s, minions left %d" % (b.get_boss_state(), len(minions())))
    yield from shot("09_defeated")
    done = yield from wait_until(lambda: g.get_phase() == unreal.NoirRunPhase.COMPLETED, 4.0)
    yield 0.5
    res = g.get_last_result()
    result("defeat_completes_level", done, "phase %s, time %s ms" % (g.get_phase(), res.time_milliseconds))
    yield from shot("10_level_complete")

    # Dying mid-fight reloads the level with a fresh boss.
    pc().restart_run()
    yield 1.0
    yield from wait_for_world()
    yield 1.0
    g = gm()
    g.start_run()
    b = boss()
    arena().trigger_enter()
    yield 2.0
    hits_mid = b.get_hits_left()
    pawn().get_editor_property("health").kill(None)  # player takes several hits now; kill outright
    yield 0.2
    died = g.get_phase() == unreal.NoirRunPhase.FAILED
    yield 2.0
    yield from wait_for_world()
    yield 0.5
    b2 = boss()
    result("death_resets_boss", died and b2 and b2.get_boss_state() == S.DORMANT and b2.get_hits_left() == b2.get_hits_total(),
           "died %s (boss had %d), after reload %s %d/%d" % (died, hits_mid, b2.get_boss_state() if b2 else None,
                                                             b2.get_hits_left() if b2 else -1, b2.get_hits_total() if b2 else -1))


def tick(dt):
    if state.get("busy") or state.get("done"):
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
        result("script_ran_to_end", False, traceback.format_exc().strip().splitlines()[-1])
        finish()
    finally:
        state["busy"] = False


def finish():
    state["done"] = True
    json.dump(RESULTS, open(D + "boss_results.json", "w"), indent=2)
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
