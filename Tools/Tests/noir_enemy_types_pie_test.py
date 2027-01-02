# PIE check of the enemy types (Tools/Setup/noir_enemy_types_setup.py), 2026-12-05.
#   UnrealEditor.exe GameOff24.uproject /Game/Levels/Test/L_RunTest -userdir=<own dir> -nosound -unattended
#       -ExecCmds="py Tools/Tests/noir_enemy_types_pie_test.py"
# Spawns one enemy of each type 12 m in front of the (invulnerable) player in L_RunTest, starts the run and checks:
#   gunman stays put; strafer moves sideways (> 1 m) and stays within its StrafeDistance of its spot;
#   typewriter fires a burst (ShotsPerBurst bullets within ~0.6 s); every type flashes WindUpColor before a shot;
#   sniper bullets are faster. Screenshots: 01_lineup, 02_windup, 03_burst.
# Writes <saved>/Tests/enemy_types/results.json + out.txt, then quits.
import json
import os
import traceback
import unreal

D = os.path.join(unreal.Paths.project_saved_dir(), "Tests", "enemy_types") + "/"
os.makedirs(D, exist_ok=True)
RESULTS = {}
LOG = []
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
state = {"gen": None, "wait": 0.0}
TYPES = ["Gunman", "Strafer", "Typewriter", "Sniper"]


def p(*a):
    s = " ".join(str(x) for x in a)
    LOG.append(s)
    unreal.log("NOIR_ENEMY_TYPES_PIE: " + s)
    open(D + "out.txt", "w").write("\n".join(LOG))


def result(name, ok, detail):
    RESULTS[name] = {"pass": bool(ok), "detail": str(detail)}
    p("RESULT", name, "PASS" if ok else "FAIL", detail)


def world():
    return ues.get_game_world()


def pawn():
    return unreal.GameplayStatics.get_player_pawn(world(), 0)


def shot(name):
    yield 0.0
    size = unreal.NoirTestLibrary.save_viewport_with_ui(world(), D + name + ".png")
    p("screenshot", name, "%dx%d" % (size.x, size.y) if size.x else "FAILED")


def bullets_of(enemy):
    return [b for b in unreal.GameplayStatics.get_all_actors_of_class(world(), unreal.NoirEnemyProjectile)
            if b.get_owner() == enemy]


def run():
    t = 0.0
    while not (world() and pawn()) and t < 60:
        yield 0.2
        t += 0.2
    unreal.SystemLibrary.execute_console_command(world(), "DisableAllScreenMessages")
    g = unreal.GameplayStatics.get_game_mode(world())
    pw = pawn()
    # Clear the test map's own enemies so only ours count.
    for e in unreal.GameplayStatics.get_all_actors_of_class(world(), unreal.NoirEnemy):
        e.destroy_actor()
    enemy_cls = unreal.load_class(None, "/Game/BPS/Enemies/BP_NoirEnemy.BP_NoirEnemy_C")
    origin = pw.get_actor_location()
    fwd = pw.get_actor_forward_vector()
    right = pw.get_actor_right_vector()
    enemies = {}
    datas = {}
    for i, name in enumerate(TYPES):
        da = unreal.load_asset("/Game/BPS/Enemies/DA_Enemy_" + name)
        if not da:
            result("asset_" + name, False, "missing DA_Enemy_" + name)
            continue
        datas[name] = da
        loc = origin + fwd * 1200.0 + right * ((i - 1.5) * 500.0)
        loc.z = origin.z + 10.0
        # EnemyData must be set before BeginPlay; Python has no deferred spawn, so a C++ test helper does it.
        tf = unreal.Transform(loc, unreal.Rotator(0, 0, 0), unreal.Vector(1, 1, 1))
        e = unreal.NoirTestLibrary.spawn_enemy_with_data(world(), enemy_cls, da, tf)
        enemies[name] = e
    p("spawned", {k: str(v.get_actor_location()) for k, v in enemies.items()})
    homes = {k: v.get_actor_location() for k, v in enemies.items()}
    pw.get_editor_property("health").set_editor_property("invulnerable", True)
    pw.get_controller().set_control_rotation(unreal.Rotator(roll=0.0, pitch=-5.0, yaw=pw.get_actor_rotation().yaw))
    yield 0.3
    yield from shot("01_lineup")
    g.start_run()

    # Watch for ~5 s: wind-up flashes, bullet counts per enemy, strafer movement.
    flashed = {k: False for k in enemies}
    aimed = set()
    fired = set()
    directed = set()
    aligned = set()
    ink = set()
    # Expected lateral and vertical offsets from the Fire cel, in cm.
    barrels = {"Gunman": (2, 24), "Strafer": (16, 19), "Typewriter": (1, 15), "Sniper": (1, 40)}
    first_shot_t = {}
    burst = {k: 0 for k in enemies}
    seen = {k: set() for k in enemies}
    max_side = {k: 0.0 for k in enemies}
    took_windup = False
    took_burst = False
    t = 0.0
    while t < 5.0:
        for k, e in enemies.items():
            c = e.get_editor_property("sprite").get_sprite_color()
            book = e.get_editor_property("sprite").get_flipbook()
            if book == datas[k].get_editor_property("aim_flipbook"):
                aimed.add(k)
            if book == datas[k].get_editor_property("shoot_flipbook") and k not in fired:
                fired.add(k)
                yield from shot("fire_" + k)
            for bullet in bullets_of(e):
                muzzle = e.get_editor_property("muzzle").get_editor_property("relative_location")
                side, height = barrels[k]
                if abs(muzzle.x - 2) < 0.1 and abs(muzzle.y - side) < 1 and abs(muzzle.z - height) < 1:
                    aligned.add(k)
                mesh = bullet.get_editor_property("mesh")
                if mesh.get_material(0).get_base_material().get_name() == "M_FX_Ink":
                    ink.add(k)
                target = pw.get_actor_location() - bullet.get_actor_location()
                velocity = bullet.get_velocity()
                dot = velocity.x * target.x + velocity.y * target.y + velocity.z * target.z
                if dot > 0.95 * target.length() * velocity.length():
                    directed.add(k)
            if c.r > 0.9 and c.g < 0.3 and c.b < 0.3:
                flashed[k] = True
                if not took_windup:
                    took_windup = True
                    yield from shot("02_windup")
            # Count every bullet seen so far: early ones hit the player and are gone before the burst ends.
            seen[k].update(b.get_path_name() for b in bullets_of(e))
            n = len(seen[k])
            if n and k not in first_shot_t:
                first_shot_t[k] = t
            if k in first_shot_t and t - first_shot_t[k] <= 0.6:
                burst[k] = max(burst[k], n)
            d = e.get_actor_location() - homes[k]
            max_side[k] = max(max_side[k], (d.x ** 2 + d.y ** 2) ** 0.5)
        if not took_burst and burst.get("Typewriter", 0) >= 3:
            took_burst = True
            yield from shot("03_burst")
        yield 0.05
        t += 0.05
    p("flashed", flashed, "first shot", first_shot_t, "burst", burst, "moved", max_side)

    if "Gunman" in enemies:
        result("gunman_holds_still", max_side["Gunman"] < 5.0, "%.0f cm" % max_side["Gunman"])
    if "Strafer" in enemies:
        lim = datas["Strafer"].get_editor_property("strafe_distance")
        result("strafer_moves", 100.0 < max_side["Strafer"] <= lim + 60.0, "%.0f cm (limit %.0f)" % (max_side["Strafer"], lim))
    if "Typewriter" in enemies:
        want = datas["Typewriter"].get_editor_property("shots_per_burst")
        result("typewriter_bursts", burst["Typewriter"] >= want, "%d bullets in 0.6 s (want %d)" % (burst["Typewriter"], want))
    result("everyone_shoots", all(k in first_shot_t for k in enemies), first_shot_t)
    result("aim_poses", aimed == set(TYPES), aimed)
    result("firing_poses", fired == set(TYPES), fired)
    result("shots_toward_player", directed == set(TYPES), directed)
    result("fire_cel_barrels", aligned == set(TYPES), aligned)
    result("ink_projectiles", ink == set(TYPES), ink)
    result("windup_flash", all(flashed[k] for k in enemies if datas[k].get_editor_property("wind_up_time") > 0.0), flashed)
    if "Sniper" in enemies:
        result("sniper_bullet_fast", datas["Sniper"].get_editor_property("projectile_speed") >
               datas["Gunman"].get_editor_property("projectile_speed"), "sniper %.0f vs gunman %.0f" % (
                   datas["Sniper"].get_editor_property("projectile_speed"), datas["Gunman"].get_editor_property("projectile_speed")))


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
    json.dump(RESULTS, open(D + "results.json", "w"), indent=2)
    p("DONE", sum(1 for r in RESULTS.values() if r["pass"]), "/", len(RESULTS), "passed")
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
p("registered")
