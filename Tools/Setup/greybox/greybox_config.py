# Writes the greybox levels into Config/DefaultGame.ini (Project Settings > Noir Runner): +Levels lines with the
# chapter, display name and placeholder S/A/B/C rank times from the layout, and +Cases lines. Plain Python.
#   python Tools/Setup/greybox/greybox_config.py [ids...]     (no ids = every level that has a built map)
# Order (Claude, 2026-12-05): the Intake tutorial chapter first, then the jam's chapters 0-1 as they were,
# then the purgatory chapters 2-6. Re-runnable: old greybox lines are replaced.
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, HERE)
import greybox_levels  # noqa: E402

INI = os.path.join(ROOT, "Config", "DefaultGame.ini")


def level_line(L):
    r = L.rank_targets()
    path = greybox_levels.map_path(L)
    return ('+Levels=(Map="%s.%s",DisplayName=NSLOCTEXT("NoirLevels", "%s", "%s"),'
            'Chapter=NSLOCTEXT("NoirLevels", "%s", "%s"),RankTargets=(S=%.1f,A=%.1f,B=%.1f,C=%.1f))'
            % (path, L.id, L.id, L.display_name, L.folder, L.chapter, r["S"], r["A"], r["B"], r["C"]))


def case_line(L):
    return "+Cases=/Game/BPS/Cases/DA_Case_%s.DA_Case_%s" % (L.id, L.id)


def main():
    ids = [a for a in sys.argv[1:] if a.startswith("L_")]
    if not ids:
        ids = [i for i in greybox_levels.LEVELS
               if os.path.exists(os.path.join(ROOT, "Content", greybox_levels.map_path(greybox_levels.build(i))[len("/Game/"):] + ".umap"))]
    levels = [greybox_levels.build(i) for i in ids]
    ini = open(INI, encoding="utf-8").read().splitlines()
    greybox_maps = {greybox_levels.map_path(greybox_levels.build(i)) for i in greybox_levels.LEVELS}
    greybox_cases = {case_line(greybox_levels.build(i)) for i in greybox_levels.LEVELS}

    def is_greybox(line):
        m = re.match(r'\+Levels=\(Map="([^".]+)', line)
        return (m and m.group(1) in greybox_maps) or line.strip() in greybox_cases

    ini = [l for l in ini if not is_greybox(l)]
    level_idx = [i for i, l in enumerate(ini) if l.startswith("+Levels=")]
    case_idx = [i for i, l in enumerate(ini) if l.startswith("+Cases=")]
    tutorial = [level_line(L) for L in levels if L.folder == "ChT"]
    purgatory = [level_line(L) for L in levels if L.folder != "ChT"]
    cases = [case_line(L) for L in levels if L.case]
    # Insert from the bottom up so earlier indices stay valid.
    last_level = level_idx[-1]
    first_level = level_idx[0]
    last_case = case_idx[-1] if case_idx else first_level - 1
    ini[last_level + 1:last_level + 1] = purgatory
    ini[first_level:first_level] = tutorial
    if last_case < first_level:
        ini[last_case + 1:last_case + 1] = cases
    else:
        raise SystemExit("+Cases lines after +Levels lines: unexpected layout, edit by hand")
    open(INI, "w", encoding="utf-8", newline="\n").write("\n".join(ini) + "\n")
    for l in tutorial + purgatory + cases:
        print(l)


if __name__ == "__main__":
    main()
