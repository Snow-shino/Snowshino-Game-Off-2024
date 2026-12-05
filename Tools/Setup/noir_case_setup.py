# Editor setup for the solve-the-case prototype (2026-12-05). Safe to re-run. Docs/Features/cases.md.
# Run in an editor that has UNoirCaseData / UNoirCaseComponent loaded (build first, then a fresh editor):
#   UnrealEditor.exe GameOff24.uproject -userdir=<own dir> -ExecCmds="py <repo>/Tools/Setup/noir_case_setup.py"
#
# Creates / rewrites:
#   /Game/Levels/Test/L_CaseTest            copy of L_RunTest: 2 gunmen, 4 suspects, 2 clues, the finish
#   /Game/BPS/Cases/DA_Case_L_CaseTest      the test case ("The Bathtub Gin Job"), suspects bound by actor name
#   /Game/BPS/Clues/DA_NoirClue_CaseTest_A/B
# Real levels: cases for real maps only add DA_Case_<level> and read the map (never save it); see CASES below.
# Then add the case to Config/DefaultGame.ini: +Cases=/Game/BPS/Cases/DA_Case_<level>.DA_Case_<level>
# Writes Saved/ClaudeScripts/case_setup_out.txt.
import os
import sys
import traceback
import unreal

OUT = os.path.join(unreal.Paths.project_saved_dir(), "ClaudeScripts")
os.makedirs(OUT, exist_ok=True)
LOG = []
eal = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
CASE_DIR = "/Game/BPS/Cases"


def p(*a):
    s = " ".join(str(x) for x in a)
    LOG.append(s)
    unreal.log("NOIR_CASE_SETUP: " + s)
    with open(os.path.join(OUT, "case_setup_out.txt"), "w") as f:
        f.write("\n".join(LOG))


def data_asset(path, cls):
    if eal.does_asset_exist(path):
        return eal.load_asset(path)
    folder, name = path.rsplit("/", 1)
    f = unreal.DataAssetFactory()
    f.set_editor_property("data_asset_class", cls)
    a = tools.create_asset(name, folder, None, f)
    p("created", path)
    return a


def colour(hex_rgb):
    c = unreal.LinearColor()
    r, g, b = (int(hex_rgb[i:i + 2], 16) / 255.0 for i in (0, 2, 4))
    # sRGB -> linear, close enough for tints
    c.r, c.g, c.b, c.a = r ** 2.2, g ** 2.2, b ** 2.2, 1.0
    return c


# ---------- Case texts (placeholders, written in Taylor's setting: purgatory, the imp, your own murder) ----------
# Traits must be things a player can read on the suspect at a glance; the label shows over their head until
# Taylor's art carries them.
TRAITS = {
    "horns": ("horns", "Gouges in the doorframe, head-high. Whoever did this has horns."),
    "hooves": ("hooves", "Scorched hoofprints through the spilled gin. The killer walks on hooves."),
    "wings": ("wings", "Black feathers in the drain. The killer has wings."),
    "tail": ("tail", "Something dragged through the ash by the tub. The killer has a tail."),
    # L_0-1
    "key": ("brass key", "The lock wasn't forced. Whoever did this carries a brass key."),
    "halo": ("cracked halo", "A sliver of a broken halo in the wound. The killer wears a cracked halo."),
    "chains": ("chains", "Rust flakes on his collar, links pressed into the skin. The killer drags chains."),
}
CASE_TEST = {
    "level": "L_CaseTest",
    "title": "The Bathtub Gin Job",
    "brief": "Old Moss drowned in 1931. Tonight he drowned again, in a tub of hellfire gin.\n"
             "Four of the damned were drinking with him. One of them held him under.",
    "closed": "The imp fishes a matchbook out of the gin: THE EMBER ROOM.\n"
              "\"Same matchbook they found in your coat, detective. The night you died.\"",
    "cold": "The imp spits. \"Dead men don't stay put, detective. Neither do leads.\"",
    # id, display name, tint, traits; enemy spots on the L_RunTest floor (x, y)
    "suspects": [
        ("lefty", "Lefty Sauer", "E0362B", ["horns", "hooves"], (-900, -900)),
        ("dolores", "Dolores Vane", "1FB5A8", ["horns", "wings"], (-900, -300)),
        ("deacon", "The Deacon", "E8C21A", ["tail", "hooves"], (-900, 300)),
        ("mickey", "Mickey Two-Times", "9B4DE0", ["tail", "wings"], (-900, 900)),
    ],
    "thugs": [(-1500, -500), (-1500, 500)],
    "clues": [("A", "Wet ledger", (-2800, 900)), ("B", "Burnt feather", (-2800, -900))],
}


# Real level: suspects are the 3 placed enemies nearest the finish (the last room), so the route passes the clue
# first. One trait each: one clue singles out the killer (tutorial case). The map is read, never saved.
CASE_L01 = {
    "level": "L_0-1",
    "map": "/Game/Levels/Ch0/L_0-1",
    "title": "The Welcome Wagon",
    "brief": "The doorman of the Waiting Room let every soul in for ninety years.\n"
             "Tonight somebody let themselves in, and shoved his own key down his throat.",
    "closed": "The imp flips through the doorman's ledger and stops on your name.\n"
              "\"Says here you arrived early, detective. Somebody booked you.\"",
    "cold": "The imp shrugs. \"Plenty of doors down here. They'll use another.\"",
    "suspects": [
        ("brass", "Ma Brass", "E0362B", ["key"], None),
        ("saint", "Saint Ignatz", "E8C21A", ["halo"], None),
        ("rattle", "Rattling Pete", "1FB5A8", ["chains"], None),
    ],
}


def setup_real_level(spec):
    les.load_level(spec["map"])
    actors = eas.get_all_level_actors()
    enemies = [a for a in actors if isinstance(a, unreal.NoirEnemy)]
    finishes = [a for a in actors if isinstance(a, unreal.NoirFinishLine)]
    if len(enemies) < len(spec["suspects"]) + 1 or not finishes:
        p("SKIP", spec["level"], "needs", len(spec["suspects"]) + 1, "enemies and a finish; has", len(enemies), len(finishes))
        return
    fin = finishes[0].get_actor_location()
    enemies.sort(key=lambda e: (e.get_actor_location() - fin).length())
    picked = enemies[:len(spec["suspects"])]
    for e in enemies:
        p(spec["level"], "enemy", e.get_name(), e.get_actor_label(), e.get_actor_location(),
          "to finish %.0f" % (e.get_actor_location() - fin).length(), "SUSPECT" if e in picked else "")
    build_case_asset(spec, [e.get_name() for e in picked])


def build_case_asset(spec, actor_names):
    case = data_asset("%s/DA_Case_%s" % (CASE_DIR, spec["level"]), unreal.NoirCaseData)
    case.set_editor_property("level_id", spec["level"])
    case.set_editor_property("case_title", unreal.Text(spec["title"]))
    case.set_editor_property("brief", unreal.Text(spec["brief"]))
    case.set_editor_property("closed_line", unreal.Text(spec["closed"]))
    case.set_editor_property("cold_line", unreal.Text(spec["cold"]))
    used = sorted({t for s in spec["suspects"] for t in s[3]})
    traits = []
    for tid in used:
        t = unreal.NoirCaseTrait()
        t.set_editor_property("id", tid)
        t.set_editor_property("label", unreal.Text(TRAITS[tid][0]))
        t.set_editor_property("hint_text", unreal.Text(TRAITS[tid][1]))
        traits.append(t)
    case.set_editor_property("traits", traits)
    suspects = []
    for (sid, name, tint, tr, _), actor_name in zip(spec["suspects"], actor_names):
        s = unreal.NoirCaseSuspect()
        s.set_editor_property("id", sid)
        s.set_editor_property("enemy_actor_name", actor_name)
        s.set_editor_property("display_name", unreal.Text(name))
        s.set_editor_property("tint", colour(tint))
        s.set_editor_property("traits", tr)
        suspects.append(s)
        p("suspect", sid, "->", actor_name, tr)
    case.set_editor_property("suspects", suspects)
    case.set_editor_property("random_culprit", True)
    eal.save_loaded_asset(case)
    p("saved", case.get_path_name())
    return case


def ground(world, x, y, lift):
    hit = unreal.SystemLibrary.line_trace_single(world, unreal.Vector(x, y, 3000), unreal.Vector(x, y, -3000),
                                                 unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [],
                                                 unreal.DrawDebugTrace.NONE, True)
    z = 0.0
    if hit:
        t = hit.to_tuple()
        if t[0]:
            z = t[4].z
    return unreal.Vector(x, y, z + lift)


def setup_case_test():
    spec = CASE_TEST
    path = "/Game/Levels/Test/L_CaseTest"
    # Save As from L_RunTest (duplicate_asset + load_level of a world crashes the 5.8 editor).
    if not eal.does_asset_exist(path):
        les.load_level("/Game/Levels/Test/L_RunTest")
        unreal.EditorLoadingAndSavingUtils.save_map(ues.get_editor_world(), path)
        p("created", path)
    les.load_level(path)
    world = ues.get_editor_world()
    world.get_world_settings().set_editor_property("default_game_mode", unreal.NoirGameMode.static_class())

    enemy_bp = eal.load_asset("/Game/BPS/Enemies/BP_NoirEnemy").generated_class()
    clue_bp = eal.load_asset("/Game/BPS/Clues/BP_NoirClue").generated_class()
    for a in eas.get_all_level_actors():
        if a.get_class().get_name() in ("BP_NoirEnemy_C", "BP_NoirClue_C"):
            eas.destroy_actor(a)

    for i, (x, y) in enumerate(spec["thugs"]):
        a = eas.spawn_actor_from_class(enemy_bp, ground(world, x, y, 100), unreal.Rotator(0, 0, 180))
        a.set_actor_label("Gunman_%d" % i)
    names = []
    for sid, name, _, _, (x, y) in spec["suspects"]:
        a = eas.spawn_actor_from_class(enemy_bp, ground(world, x, y, 100), unreal.Rotator(0, 0, 180))
        a.set_actor_label("Suspect_" + sid)
        names.append(a.get_name())
    for key, cname, (x, y) in spec["clues"]:
        cd = data_asset("/Game/BPS/Clues/DA_NoirClue_CaseTest_" + key, unreal.NoirClueData)
        cd.set_editor_property("clue_name", unreal.Text(cname))
        cd.set_editor_property("clue_description", unreal.Text("Placeholder clue for L_CaseTest."))
        eal.save_loaded_asset(cd)
        a = eas.spawn_actor_from_class(clue_bp, ground(world, x, y, 60), unreal.Rotator())
        a.set_editor_property("clue", cd)
        a.set_actor_label("Clue_" + key)
    les.save_current_level()
    p("L_CaseTest saved; suspect actor names", names)
    build_case_asset(spec, names)


# Which cases to (re)build: script args, e.g. -ExecCmds="py noir_case_setup.py L_0-1". Default: all.
# Re-running L_CaseTest respawns its actors (new names) and rewrites its case; real maps are never saved.
TARGETS = [a for a in sys.argv[1:] if a.startswith("L_")] or ["L_CaseTest", "L_0-1"]
try:
    if "L_CaseTest" in TARGETS:
        setup_case_test()
    if "L_0-1" in TARGETS:
        setup_real_level(CASE_L01)
    p("DONE")
except Exception:
    p("EXCEPTION", traceback.format_exc())
