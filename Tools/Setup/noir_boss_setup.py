# Editor setup for the boss system (2026-12-05). Safe to re-run: assets are reused, the test map is rebuilt.
# Needs the C++ boss classes loaded (build, then a fresh editor) and noir_systems_setup.py run before.
#   UnrealEditor.exe GameOff24.uproject -userdir=<own dir> -ExecCmds="py <repo>/Tools/Setup/noir_boss_setup.py"
#
# Creates:
#   /Game/BPS/Bosses/DA_Enemy_Stitch      UNoirEnemyData: The Coroner's stitched-up dead (don't count toward the clear)
#   /Game/BPS/Bosses/DA_Boss_Coroner      UNoirBossData: prototype boss, 9 hits, 3 phases
#   /Game/BPS/Bosses/BP_NoirBoss          ANoirBoss child (placeholder art: the gunman flipbooks, bigger)
#   /Game/BPS/Bosses/BP_NoirBossArena     ANoirBossArena child
#   /Game/Levels/Test/L_BossTest          greybox morgue arena (flat cubes/planes), B&W post process copied
#                                         from L_0-0, boss + arena, respawning card pickups
# Log: <saved>/ClaudeScripts/boss_setup_out.txt
import os
import traceback
import unreal

OUT = os.path.join(unreal.Paths.project_saved_dir(), "ClaudeScripts")
os.makedirs(OUT, exist_ok=True)
LOG = []


def p(*a):
    s = " ".join(str(x) for x in a)
    LOG.append(s)
    unreal.log("NOIR_BOSS_SETUP: " + s)
    with open(os.path.join(OUT, "boss_setup_out.txt"), "w") as f:
        f.write("\n".join(LOG))


tools = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
FOLDER = "/Game/BPS/Bosses"
MAP = "/Game/Levels/Test/L_BossTest"


def load(path):
    a = eal.load_asset(path)
    if not a:
        p("MISSING", path)
    return a


def data_asset(name, cls):
    path = FOLDER + "/" + name
    if eal.does_asset_exist(path):
        return load(path)
    f = unreal.DataAssetFactory()
    f.set_editor_property("data_asset_class", cls)
    a = tools.create_asset(name, FOLDER, None, f)
    p("created", path)
    return a


def blueprint(name, parent):
    path = FOLDER + "/" + name
    if eal.does_asset_exist(path):
        return load(path)
    f = unreal.BlueprintFactory()
    f.set_editor_property("parent_class", parent)
    bp = tools.create_asset(name, FOLDER, None, f)
    p("created", path)
    return bp


def cdo(bp):
    return unreal.get_default_object(bp.generated_class())


def finish_bp(bp):
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    eal.save_loaded_asset(bp)


def attack(kind, windup=0.6, recovery=1.0, count=3, interval=0.2, spread=40.0, speed=0.0, minions=2, callout=""):
    a = unreal.NoirBossAttack()
    a.set_editor_property("type", kind)
    a.set_editor_property("windup", windup)
    a.set_editor_property("recovery", recovery)
    a.set_editor_property("count", count)
    a.set_editor_property("interval", interval)
    a.set_editor_property("spread_degrees", spread)
    a.set_editor_property("projectile_speed", speed)
    a.set_editor_property("minion_count", minions)
    if callout:
        a.set_editor_property("callout", unreal.Text(callout))
    return a


def phase(name, starts_at, attacks, minions_on_enter=0, shielded=False, relocate=True, tempo=1.0, random_order=False):
    ph = unreal.NoirBossPhase()
    ph.set_editor_property("phase_name", unreal.Text(name))
    ph.set_editor_property("starts_at_health_fraction", starts_at)
    ph.set_editor_property("attacks", attacks)
    ph.set_editor_property("minions_on_enter", minions_on_enter)
    ph.set_editor_property("shielded_while_minions_alive", shielded)
    ph.set_editor_property("relocate_on_hit", relocate)
    ph.set_editor_property("tempo", tempo)
    ph.set_editor_property("random_order", random_order)
    return ph


T = unreal.NoirBossAttackType


def make_assets():
    gunman = load("/Game/BPS/Enemies/DA_Enemy_Gunman")
    enemy_bp = load("/Game/BPS/Enemies/BP_NoirEnemy")
    bullet_bp = load("/Game/BPS/Enemies/BP_NoirEnemyBullet")
    burst = load("/Game/Niagra/NS_BulletBurst")
    idle = load("/Game/assets/enemies/first/FB_FirstEnemy_Idle")
    shoot = load("/Game/assets/enemies/first/FB_FirstEnemy_Shoot")

    # The Coroner's stitched dead: slower to shoot than a gunman, don't count toward the clear (the boss is the clear).
    stitch = data_asset("DA_Enemy_Stitch", unreal.NoirEnemyData)
    stitch.set_editor_property("enemy_name", unreal.Text("Stitched corpse"))
    stitch.set_editor_property("counts_toward_clear", False)
    stitch.set_editor_property("first_shot_delay", 1.0)
    stitch.set_editor_property("fire_interval", 2.2)
    stitch.set_editor_property("projectile_speed", 2000.0)
    stitch.set_editor_property("idle_flipbook", idle)
    stitch.set_editor_property("shoot_flipbook", shoot)
    stitch.set_editor_property("death_effect", burst)
    stitch.set_editor_property("death_effect_scale", 0.25)
    if bullet_bp:
        stitch.set_editor_property("projectile_class", bullet_bp.generated_class())
    eal.save_loaded_asset(stitch)

    da = data_asset("DA_Boss_Coroner", unreal.NoirBossData)
    da.set_editor_property("boss_name", unreal.Text("THE CORONER"))
    da.set_editor_property("title", unreal.Text("Suspect in your murder"))
    da.set_editor_property("hits_to_kill", 9)
    da.set_editor_property("hit_invulnerability", 0.5)
    da.set_editor_property("phase_transition_time", 1.2)
    da.set_editor_property("intro_time", 1.5)
    da.set_editor_property("defeat_message", unreal.Text("The Coroner is done. One less suspect."))
    da.set_editor_property("projectile_speed", 2200.0)
    da.set_editor_property("idle_flipbook", idle)
    da.set_editor_property("attack_flipbook", shoot)
    da.set_editor_property("teleport_effect", burst)
    da.set_editor_property("hit_effect", burst)
    da.set_editor_property("death_effect", burst)
    da.set_editor_property("effect_scale", 0.35)
    if bullet_bp:
        da.set_editor_property("projectile_class", bullet_bp.generated_class())
    if enemy_bp:
        da.set_editor_property("minion_class", enemy_bp.generated_class())
    da.set_editor_property("minion_data", stitch)
    da.set_editor_property("max_minions_alive", 4)
    da.set_editor_property("revive_minions", True)
    da.set_editor_property("revive_delay", 6.0)
    da.set_editor_property("phases", [
        # 1: shoots and moves when hit. Learn the telegraph (red flash).
        phase("On the slab", 1.0, [
            attack(T.AIMED_BURST, windup=0.7, recovery=1.0, count=3, interval=0.22),
            attack(T.FAN, windup=0.8, recovery=1.2, count=5, spread=50.0),
        ]),
        # 2: hides behind his stitched dead. Kill them before he sews them back up, then hit him.
        phase("Shielded by his dead. Put them down fast.", 0.66, [
            attack(T.AIMED_BURST, windup=0.6, recovery=1.0, count=3, interval=0.2),
            attack(T.SUMMON, windup=1.0, recovery=1.0, minions=2, callout="Back on your feet."),
            attack(T.FAN, windup=0.7, recovery=1.0, count=7, spread=70.0),
        ], minions_on_enter=3, shielded=True),
        # 3: faster; rings you jump over, and a charge.
        phase("Last cut.", 0.33, [
            attack(T.RING, windup=0.8, recovery=0.8, count=16, speed=1600.0),
            attack(T.AIMED_BURST, windup=0.5, recovery=0.6, count=5, interval=0.15),
            attack(T.CHARGE, windup=0.9, recovery=1.0, callout="Hold still."),
            attack(T.SUMMON, windup=0.8, recovery=0.8, minions=2),
        ], minions_on_enter=0, tempo=0.8, random_order=True),
    ])
    eal.save_loaded_asset(da)

    boss = blueprint("BP_NoirBoss", unreal.NoirBoss)
    b = cdo(boss)
    b.set_editor_property("boss_data", da)
    sprite = b.get_editor_property("sprite")
    scale = unreal.Vector(0.4, 0.4, 0.4)
    if enemy_bp:
        scale = cdo(enemy_bp).get_editor_property("sprite").get_editor_property("relative_scale3d")
    sprite.set_editor_property("relative_scale3d", scale * 1.7)
    sprite.set_editor_property("source_flipbook", idle)
    finish_bp(boss)

    arena = blueprint("BP_NoirBossArena", unreal.NoirBossArena)
    finish_bp(arena)
    return boss, arena


def copy_post_process_settings():
    """Read the noir B&W post process from a real level so the test arena looks like the game.

    Returned as exported text: a settings struct held across the level switch points at
    objects from the unloaded level and crashed the editor (2026-12-05)."""
    les.load_level("/Game/Levels/Ch0/L_0-0")
    for a in eas.get_all_level_actors():
        if isinstance(a, unreal.PostProcessVolume) and a.get_editor_property("unbound"):
            s = a.get_editor_property("settings")
            p("copied post process from L_0-0", a.get_name())
            return s.export_text()
    p("no unbound post process in L_0-0; using M-Outlinetest + MI_BNW_Cel")
    return None


def make_post_process_settings(text):
    s = unreal.PostProcessSettings()
    if text:
        s.import_text(text)
        return s
    blend = []
    for path in ("/Game/Mats/M-Outlinetest", "/Game/Mats/MI_BNW_Cel"):
        m = load(path)
        if m:
            wb = unreal.WeightedBlendable()
            wb.set_editor_property("weight", 1.0)
            wb.set_editor_property("object", m)
            blend.append(wb)
    wbs = unreal.WeightedBlendables()
    wbs.set_editor_property("array", blend)
    s.set_editor_property("weighted_blendables", wbs)
    return s


CUBE = "/Engine/BasicShapes/Cube"


def box(label, center, size, folder="Greybox"):
    """Flat greybox block: center and size in cm (the engine cube is 100 cm)."""
    a = eas.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(*center), unreal.Rotator())
    a.static_mesh_component.set_static_mesh(load(CUBE))
    a.set_actor_scale3d(unreal.Vector(size[0] / 100.0, size[1] / 100.0, size[2] / 100.0))
    a.set_actor_label(label)
    a.set_folder_path(folder)
    return a


def build_map(boss_bp, arena_bp):
    pp = copy_post_process_settings()
    if eal.does_asset_exist(MAP):
        les.load_level(MAP)
        for a in eas.get_all_level_actors():
            eas.destroy_actor(a)
        p("cleared", MAP)
    else:
        les.new_level(MAP)
        p("created", MAP)
    world = ues.get_editor_world()
    world.get_world_settings().set_editor_property("default_game_mode", unreal.NoirGameMode.static_class())

    # Light and look.
    sun = eas.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 2000), unreal.Rotator(-20, -50, 0))
    sun.set_actor_label("Sun")
    sky = eas.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 2000), unreal.Rotator())
    sky.light_component.set_editor_property("real_time_capture", True)
    sky.set_actor_label("SkyLight")
    eas.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0), unreal.Rotator()).set_actor_label("SkyAtmosphere")
    ppv = eas.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0), unreal.Rotator())
    ppv.set_editor_property("unbound", True)
    ppv.set_editor_property("settings", make_post_process_settings(pp))
    ppv.set_actor_label("NoirPostProcess")

    # Greybox (Taylor draws the real buildings as flat planes later). Room: x,y -2000..2000, walls 900 high.
    box("Floor", (0, 0, -25), (4000, 4000, 50))
    box("Corridor_Floor", (-2800, 0, -25), (1600, 800, 50))
    box("Corridor_WallN", (-2800, 425, 300), (1600, 50, 700))
    box("Corridor_WallS", (-2800, -425, 300), (1600, 50, 700))
    box("Wall_E", (2025, 0, 450), (50, 4100, 900))
    box("Wall_N", (0, 2025, 450), (4100, 50, 900))
    box("Wall_S", (0, -2025, 450), (4100, 50, 900))
    box("Wall_W_N", (-2025, 1225, 450), (50, 1650, 900))  # doorway gap 800 wide at y -400..400
    box("Wall_W_S", (-2025, -1225, 450), (50, 1650, 900))
    box("Wall_W_Top", (-2025, 0, 750), (50, 800, 300))
    # The Coroner's raised slab at the far end, and steps up to it.
    box("Slab_Platform", (1500, 0, 150), (800, 1400, 300))
    box("Slab_Step", (950, 0, 75), (300, 800, 150))
    # Morgue tables for cover (low: slide or jump them).
    for i, (x, y) in enumerate([(-800, 900), (-800, -900), (200, 700), (200, -700), (-200, 0)]):
        box("Table_%d" % i, (x, y, 50), (300, 140, 100))
    # Wall-run panels in the middle of each side.
    box("RunWall_N", (-200, 1500, 400), (1400, 40, 600))
    box("RunWall_S", (-200, -1500, 400), (1400, 40, 600))

    start = eas.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(-3300, 0, 120), unreal.Rotator(0, 0, 0))
    start.set_actor_label("PlayerStart")

    arena = eas.spawn_actor_from_class(arena_bp.generated_class(), unreal.Vector(0, 0, 300), unreal.Rotator())
    arena.set_actor_label("BossArena")
    arena.get_editor_property("trigger").set_box_extent(unreal.Vector(1950, 1950, 600), False)
    # Boss stands with its capsule centre 160 above the floor; the arena sits at z 300.
    arena.set_editor_property("boss_points", [
        unreal.Vector(1500, 0, 160),     # on the slab
        unreal.Vector(300, 1200, -140),  # north side
        unreal.Vector(300, -1200, -140),  # south side
        unreal.Vector(-1000, 0, -140),   # near the door
    ])
    arena.set_editor_property("minion_points", [
        unreal.Vector(900, 900, -200), unreal.Vector(900, -900, -200),
        unreal.Vector(-400, 1100, -200), unreal.Vector(-400, -1100, -200),
    ])

    boss = eas.spawn_actor_from_class(boss_bp.generated_class(), unreal.Vector(1500, 0, 460), unreal.Rotator(0, 180, 0))
    boss.set_actor_label("TheCoroner")
    boss.set_editor_property("arena", arena)

    # Cards: in the corridor and around the room. Boss arena pickups respawn (Claude's default, 2026-12-05).
    pickup = load("/Game/BPS/Player/BP_CardPickup")
    cards = {
        "Revolver": load("/Game/BPS/Player/Cards/DA_Card_Revolver"),
        "TommyGun": load("/Game/BPS/Player/Cards/DA_Card_TommyGun"),
        "BrassKnuckles": load("/Game/BPS/Player/Cards/DA_Card_BrassKnuckles"),
        "Switchblade": load("/Game/BPS/Player/Cards/DA_Card_Switchblade"),
    }
    spots = [("Revolver", (-2900, 0)), ("TommyGun", (-2500, 200)), ("Revolver", (-1200, 1300)), ("Revolver", (-1200, -1300)),
             ("BrassKnuckles", (0, 0)), ("Switchblade", (-1500, 0)), ("TommyGun", (700, 1500)), ("Revolver", (700, -1500))]
    if pickup:
        for i, (name, (x, y)) in enumerate(spots):
            a = eas.spawn_actor_from_class(pickup.generated_class(), unreal.Vector(x, y, 90), unreal.Rotator())
            a.set_editor_property("card", cards[name])
            a.set_editor_property("respawns", True)
            a.set_editor_property("respawn_delay", 4.0)
            a.set_actor_label("Card_%s_%d" % (name, i))
    les.save_current_level()
    p("L_BossTest built:", len(eas.get_all_level_actors()), "actors")


def main():
    boss, arena = make_assets()
    build_map(boss, arena)


try:
    main()
    p("DONE")
except Exception:
    p("EXCEPTION", traceback.format_exc())
