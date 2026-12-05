# Checks the greybox layouts and draws a top-down plan + side view of each (no Unreal needed).
#   python Tools/Setup/greybox/greybox_preview.py [out_dir] [level ids...]
# Needs matplotlib. Prints route problems (gaps too long, clearance too low), overlapping solid boxes
# (z-fighting / stuck spots) and writes <out_dir>/<level>_plan.png.
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import greybox_levels  # noqa: E402

COLORS = {"floor": "#5a5a5a", "wall": "#9a9a9a", "wallrun": "#c0392b", "cover": "#7d7d7d", "ledge": "#6f6f8f",
          "beam": "#d4a017", "art": "#2e86c1", "water": "#1b4f72", "fire": "#e67e22"}
SOLID = {"floor", "wall", "wallrun", "cover", "ledge", "beam"}


def aabb(b):
    (cx, cy, cz), (sx, sy, sz), yaw = b["center"], b["size"], b["yaw"]
    r = math.radians(yaw)
    ex = abs(math.cos(r)) * sx / 2 + abs(math.sin(r)) * sy / 2
    ey = abs(math.sin(r)) * sx / 2 + abs(math.cos(r)) * sy / 2
    return (cx - ex, cx + ex, cy - ey, cy + ey, cz - sz / 2, cz + sz / 2)


def overlaps(level, tol=0.02):
    out = []
    solids = [(b, aabb(b)) for b in level.boxes if b["kind"] in SOLID]
    for i in range(len(solids)):
        a, A = solids[i]
        for j in range(i + 1, len(solids)):
            b, B = solids[j]
            d = [min(A[1], B[1]) - max(A[0], B[0]), min(A[3], B[3]) - max(A[2], B[2]), min(A[5], B[5]) - max(A[4], B[4])]
            if all(v > tol for v in d):
                out.append("%s x %s (%.2f, %.2f, %.2f)" % (a["name"], b["name"], d[0], d[1], d[2]))
    return out


def actor_problems(level):
    """Enemies / pickups / start inside a solid box."""
    out = []
    solids = [(b, aabb(b)) for b in level.boxes if b["kind"] in SOLID]
    pts = [("enemy " + e["name"], e["pos"], 0.1, 1.8) for e in level.enemies]
    pts += [("card " + c["name"], c["pos"], 0.3, 1.0) for c in level.cards]
    pts += [("clue " + c["key"], c["pos"], 0.3, 1.0) for c in level.clues]
    pts += [("start", level.start["pos"], 0.1, 1.8)]
    for name, (x, y, z), z0, z1 in pts:
        on_floor = False
        for b, A in solids:
            if A[0] + 0.3 < x < A[1] - 0.3 and A[2] + 0.3 < y < A[3] - 0.3 and A[4] < z + z1 and A[5] > z + z0:
                out.append("%s inside %s" % (name, b["name"]))
            if A[0] - 0.05 < x < A[1] + 0.05 and A[2] - 0.05 < y < A[3] + 0.05 and abs(A[5] - z) < 0.05:
                on_floor = True
        if not on_floor:
            out.append("%s not standing on a solid top (z %.2f)" % (name, z))
        for b in level.boxes:
            if b["kind"] in ("water", "fire"):
                A = aabb(b)
                if A[0] < x < A[1] and A[2] < y < A[3] and A[4] > z:
                    out.append("%s is under the %s surface %s (hidden, and below it = falling)" % (name, b["kind"], b["name"]))
    return out


def draw(level, path):
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    from matplotlib.patches import Polygon

    fig, (ax, ax2) = plt.subplots(1, 2, figsize=(18, 9), gridspec_kw={"width_ratios": [3, 2]})
    order = ["water", "fire", "floor", "ledge", "cover", "wall", "wallrun", "beam", "art"]
    boxes = sorted(level.boxes, key=lambda b: (order.index(b["kind"]), b["center"][2] + b["size"][2] / 2))
    zs = [b["center"][2] + b["size"][2] / 2 for b in level.boxes if b["kind"] in ("floor", "ledge")]
    zmin, zmax = min(zs), max(zs)
    for b in boxes:
        (cx, cy, cz), (sx, sy, sz), yaw = b["center"], b["size"], b["yaw"]
        r = math.radians(yaw)
        pts = []
        for fx, fy in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
            lx, ly = fx * sx / 2, fy * sy / 2
            pts.append((cx + lx * math.cos(r) - ly * math.sin(r), cy + lx * math.sin(r) + ly * math.cos(r)))
        alpha = 0.35 if b["kind"] in ("water", "fire") else 0.9
        col = COLORS[b["kind"]]
        if b["kind"] in ("floor", "ledge"):
            top = cz + sz / 2
            t = (top - zmin) / max(0.01, zmax - zmin)
            g = 0.25 + 0.55 * t
            col = (g, g, g + (0.12 if b["kind"] == "ledge" else 0))
        ax.add_patch(Polygon(pts, closed=True, fc=col, ec="k", lw=0.3, alpha=alpha))
        A = aabb(b)
        ax2.add_patch(Polygon([(A[0], A[4]), (A[1], A[4]), (A[1], A[5]), (A[0], A[5])], closed=True,
                              fc=COLORS[b["kind"]], ec="k", lw=0.2, alpha=0.25 if b["kind"] in ("water", "fire", "art") else 0.6))
    for e in level.enemies:
        x, y, z = e["pos"]
        c = "orange" if e["suspect"] else "red"
        ax.plot(x, y, "x" if not e["suspect"] else "D", color=c, ms=8, mew=2)
        ax2.plot(x, z + 0.95, "x", color=c, ms=6)
    for c in level.cards:
        ax.plot(c["pos"][0], c["pos"][1], "s", color="#2471a3", ms=7)
        ax.annotate(c["card"], (c["pos"][0], c["pos"][1]), fontsize=7, color="#2471a3", xytext=(3, 3), textcoords="offset points")
    for c in level.clues:
        ax.plot(c["pos"][0], c["pos"][1], "*", color="#1e8449", ms=12)
        ax.annotate("clue " + c["key"], (c["pos"][0], c["pos"][1]), fontsize=7, color="#1e8449", xytext=(3, -9), textcoords="offset points")
    sx, sy, _ = level.start["pos"]
    ax.plot(sx, sy, "^", color="lime", ms=12, mec="k")
    fx, fy, fz = level.finish["pos"]
    ax.plot(fx, fy, "P", color="magenta", ms=13, mec="k")
    for v in level.views:
        x, y, _ = v["pos"]
        r = math.radians(v["yaw"])
        ax.arrow(x, y, 2 * math.cos(r), 2 * math.sin(r), head_width=0.6, color="purple", alpha=0.5)
        ax.annotate(v["name"], (x, y), fontsize=6, color="purple")
    ax.set_aspect("equal")
    ax.autoscale()
    ax.set_title("%s  %s  (%s) - plan, grey = floor height (light = high)" % (level.id, level.display_name, level.chapter))
    ax2.axhline(level.kill_z, color="red", ls="--", lw=0.8)
    ax2.set_title("side view (x vs z), red dashed = kill height")
    ax2.autoscale()
    ax2.set_aspect("equal")
    fig.tight_layout()
    fig.savefig(path, dpi=110)
    plt.close(fig)


def main():
    args = sys.argv[1:]
    out = args[0] if args and not args[0].startswith("L_") else "greybox_preview"
    ids = [a for a in args if a.startswith("L_")] or list(greybox_levels.LEVELS)
    os.makedirs(out, exist_ok=True)
    bad = 0
    for lid in ids:
        lv = greybox_levels.build(lid)
        probs = lv.check() + overlaps(lv) + actor_problems(lv)
        print(lv.summary())
        for pr in probs:
            print("   PROBLEM", pr)
        bad += len(probs)
        try:
            draw(lv, os.path.join(out, lid + "_plan.png"))
        except ImportError:
            print("   (matplotlib missing: no picture)")
    print("problems:", bad)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
