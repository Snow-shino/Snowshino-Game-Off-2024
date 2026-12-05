# Enemy types (Claude, 2026-12-05, for Taylor: "make the enemies a little hard too", they only stood still).
# Docs/Features/enemies.md. Re-runnable. Needs the editor built with the burst / wind-up / strafe fields on
# UNoirEnemyData (fresh editor after the build).
#   UnrealEditor.exe GameOff24.uproject -userdir=<own dir> -nosound -ExecCmds="py <repo>/Tools/Setup/noir_enemy_types_setup.py"
# Every type is a copy of DA_Enemy_Gunman (same sprite, sounds, effects) with different numbers.
# Writes <saved>/ClaudeScripts/enemy_types_out.txt and quits.
import os
import traceback
import unreal

OUT = os.path.join(unreal.Paths.project_saved_dir(), "ClaudeScripts")
os.makedirs(OUT, exist_ok=True)
LOG = []
eal = unreal.EditorAssetLibrary
DIR = "/Game/BPS/Enemies"
BASE = DIR + "/DA_Enemy_Gunman"


def p(*a):
    s = " ".join(str(x) for x in a)
    LOG.append(s)
    unreal.log("NOIR_ENEMY_TYPES: " + s)
    with open(os.path.join(OUT, "enemy_types_out.txt"), "w") as f:
        f.write("\n".join(LOG))


# name: (display name, settings). Unlisted fields keep the gunman's values.
TYPES = {
    # The base gunman stands still. Now leads its shots a little and flashes red just before it fires.
    "DA_Enemy_Gunman": ("Gunman", {"aim_lead": 0.35, "wind_up_time": 0.25}),
    # Sidesteps across your line of fire, stops to shoot.
    "DA_Enemy_Strafer": ("Strafer", {"strafe_distance": 350.0, "strafe_speed": 420.0, "aim_lead": 0.5,
                                     "wind_up_time": 0.3, "fire_interval": 1.3}),
    # Tommy-gun goon: a 4-round burst with spread, long wind-up so you can get behind cover.
    "DA_Enemy_Typewriter": ("Typewriter", {"shots_per_burst": 4, "burst_interval": 0.1, "spread_degrees": 4.0,
                                           "fire_interval": 2.2, "wind_up_time": 0.45, "aim_lead": 0.3}),
    # Long range, fast bullet, aims where you'll be. Long red flash before each shot: move when you see it.
    "DA_Enemy_Sniper": ("Sniper", {"sight_range": 9000.0, "projectile_speed": 6000.0, "fire_interval": 2.8,
                                   "first_shot_delay": 1.0, "wind_up_time": 0.7, "aim_lead": 1.0}),
}


def main():
    for name, (display, settings) in TYPES.items():
        path = DIR + "/" + name
        if not eal.does_asset_exist(path):
            eal.duplicate_asset(BASE, path)
            p("created", path)
        da = eal.load_asset(path)
        da.set_editor_property("enemy_name", unreal.Text(display))
        for k, v in settings.items():
            da.set_editor_property(k, v)
        eal.save_loaded_asset(da)
        p("set", name, {k: da.get_editor_property(k) for k in settings})
    p("DONE")


try:
    main()
except Exception:
    p("EXCEPTION", traceback.format_exc())
unreal.SystemLibrary.quit_editor()
