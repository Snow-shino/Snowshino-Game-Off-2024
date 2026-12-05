# Weapon card tuning (Taylor, 2026-12-05). Safe to re-run: it only sets values on the existing DA_Card_* assets.
# Needs the editor built with the FNoirAttackMovement / FNoirDashSettings C++ (fresh editor after the build).
#   UnrealEditor.exe GameOff24.uproject -userdir=<own dir> -ExecCmds="py E:/GAMEDEV/NoirRunner/Tools/Setup/noir_weapon_setup.py"
# or into an open editor: python Tools/Invoke-UnrealPython.py Tools/Setup/noir_weapon_setup.py
# Tweak the numbers below (or in the Data Assets directly; this script would overwrite them if run again).
import os
import traceback
import unreal

OUT = os.path.join(unreal.Paths.project_saved_dir(), "ClaudeScripts")
os.makedirs(OUT, exist_ok=True)
LOG = []


def p(*a):
    s = " ".join(str(x) for x in a)
    LOG.append(s)
    unreal.log("NOIR_WEAPONS: " + s)
    with open(os.path.join(OUT, "weapon_setup_out.txt"), "w") as f:
        f.write("\n".join(LOG))


CARDS = "/Game/BPS/Player/Cards/"

# Attack = left click (ammo), ability = right click (one use, then the card burns).
TUNING = {
    "DA_Card_TommyGun": {
        # Hold to fire. In the air the recoil pushes you away from where you aim; shooting behind you
        # (opposite the way you fly) also lifts you, and you fall slowly while the trigger is held.
        "ammo": 40, "ammo_per_attack": 1, "melee": False, "fully_automatic": True, "fire_interval": 0.08,
        "damage": 50.0,
        "attack_movement": {"air_recoil_speed": 85.0, "ground_recoil_speed": 0.0, "recoil_max_horizontal_speed": 2000.0,
                            "backward_fire_lift": 75.0, "max_lift_speed": 320.0, "hover_max_fall_speed": 120.0},
        "ability": unreal.NoirAbility.RAPID_FIRE,  # right click: Taylor hasn't decided yet; burst for now
    },
    "DA_Card_BrassKnuckles": {
        # 8 punches, each a little dash forward. Right click: ground slam (in the air: slam down, ring on impact).
        "ammo": 8, "ammo_per_attack": 1, "melee": True, "fully_automatic": False, "fire_interval": 0.28,
        "damage": 100.0, "range": 230.0, "melee_radius": 55.0,
        "attack_movement": {"lunge_speed": 1100.0, "lunge_max_pitch_z": 0.25},
        "ability": unreal.NoirAbility.SLAM, "ability_strength": 3600.0, "ability_damage": 100.0, "ability_radius": 520.0,
        "slam_camera_kick": 18.0,
    },
    "DA_Card_Switchblade": {
        # Stab. Right click: big straight-line dash where you look; you stab through enemies on the way.
        "ammo": 10, "ammo_per_attack": 1, "melee": True, "fully_automatic": False, "fire_interval": 0.22,
        "damage": 100.0, "range": 200.0, "melee_radius": 45.0,
        "ability": unreal.NoirAbility.DASH, "ability_strength": 3400.0, "ability_damage": 100.0,
        "dash": {"duration": 0.24, "exit_speed_fraction": 0.5, "max_pitch_z": 0.35, "hit_radius": 90.0},
    },
    "DA_Card_Revolver": {
        # 6 shots. Right click: double jump.
        "ammo": 6, "ammo_per_attack": 1, "melee": False, "fully_automatic": False, "fire_interval": 0.25,
        "damage": 100.0,
        "ability": unreal.NoirAbility.DOUBLE_JUMP, "ability_strength": 1050.0,
    },
}


def apply_struct(da, prop, cls, values):
    s = da.get_editor_property(prop)
    if s is None:
        s = cls()
    for k, v in values.items():
        s.set_editor_property(k, v)
    da.set_editor_property(prop, s)


def run():
    for name, t in TUNING.items():
        path = CARDS + name
        da = unreal.EditorAssetLibrary.load_asset(path)
        if not da:
            p("MISSING", path)
            continue
        for k, v in t.items():
            if k == "attack_movement":
                apply_struct(da, "attack_movement", unreal.NoirAttackMovement, v)
            elif k == "dash":
                apply_struct(da, "dash", unreal.NoirDashSettings, v)
            else:
                da.set_editor_property(k, v)
        unreal.EditorAssetLibrary.save_loaded_asset(da, False)
        am = da.get_editor_property("attack_movement")
        p("set", name, "ammo", da.get_editor_property("ammo"), "ability", da.get_editor_property("ability"),
          "lunge", am.get_editor_property("lunge_speed"), "air recoil", am.get_editor_property("air_recoil_speed"))
    p("DONE")


try:
    run()
except Exception:
    p("EXCEPTION", traceback.format_exc())
