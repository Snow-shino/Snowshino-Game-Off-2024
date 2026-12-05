# Greybox level description: plain Python, no Unreal import, so layouts can be checked and previewed anywhere.
# Docs/Features/greybox-levels.md
#
# Units are METRES in layouts (the Unreal builder multiplies by 100). A level is written as a walk:
# a cursor (position, heading, floor height) moves forward segment by segment, and every box, enemy, pickup
# and camera spot is placed in the cursor's local frame:
#   f = forward along the heading, s = sideways (+s is LEFT of the heading), z = up, relative to the cursor floor.
# World frame: X forward at heading 0, Y = left at heading 0 (Unreal is left-handed: +Y is to the RIGHT on
# screen when you look down +X, so the builder flips Y; layouts never need to care).
import math

# ---------------------------------------------------------------- movement limits (new player defaults)
# NoirMovementComponent: JumpZVelocity 700, GravityScale 1.6 (g = 15.7 m/s2), MaxWalkSpeed 9 m/s, slide up to
# 24 m/s, wall run 9.5 m/s for 1.75 s with gravity x0.12. Single jump apex = 7^2 / (2 * 15.7) = 1.56 m,
# air time to the same height 0.89 s = 8 m at walk speed. Layouts stay well inside these so the base route
# is always possible with base moves; card abilities only make shortcuts (nothing needs a card).
LIMITS = {
    "jump_gap": 5.5,       # flat gap a running single jump clears with room to spare
    "jump_up": 1.2,        # step up with a single jump
    "wallrun_gap": 15.0,   # gap crossed by one wall run (9.5 m/s * 1.75 s = 16.6 m)
    "slide_clear": 1.1,    # head room a slide fits under (crouched capsule 0.96 m)
    "drop": 8.0,           # safe drop (no fall damage in the new player)
    # Card abilities (PR 14 tuning): switchblade dash 34 m/s for 0.24 s = 8 m straight, then half speed;
    # revolver double jump 10.5 m/s up = +3.5 m. Only tutorial levels may REQUIRE them (the card sits right
    # before the spot, and R restarts in a second if it was wasted).
    "dash_gap": 12.0,      # running jump + dash
    "double_jump_up": 3.8,
}

KINDS = {
    # kind: (collision, description)
    "floor": (True, "walkable floor slab"),
    "wall": (True, "plain wall / building side"),
    "wallrun": (True, "wall meant for wall running (marked colour)"),
    "cover": (True, "low cover / prop block"),
    "ledge": (True, "platform you jump or climb onto"),
    "beam": (True, "overhead beam you slide under"),
    "art": (False, "flat art card for Taylor's drawings (no collision)"),
    "water": (False, "flood / fire surface, falls through it to the kill height"),
    "fire": (False, "fire card in a pit (no collision)"),
}


# Enemy kinds -> /Game/BPS/Enemies/DA_Enemy_<Name> (Tools/Setup/noir_enemy_types_setup.py).
ENEMY_KINDS = {"gunman": "Gunman", "strafer": "Strafer", "typewriter": "Typewriter", "sniper": "Sniper"}


class Level:
    def __init__(self, level_id, display_name, chapter, chapter_index, theme, kill_z=-12.0):
        self.id = level_id
        self.display_name = display_name
        self.chapter = chapter
        self.chapter_index = chapter_index
        self.theme = theme
        self.folder = "Ch%d" % chapter_index  # map folder under /Game/Levels
        self.kill_z = kill_z
        self.x = 0.0
        self.y = 0.0
        self.z = 0.0
        self.heading = 0.0  # degrees, 0 = +X, 90 = +Y (left)
        self.boxes = []      # dict(name, kind, center(x,y,z), size(x,y,z), yaw)
        self.enemies = []    # dict(name, pos, yaw, suspect)
        self.cards = []      # dict(name, card, pos)
        self.clues = []      # dict(key, name, text, pos)
        self.views = []      # dict(name, pos, yaw, pitch)
        self.tips = []       # dict(name, title, body, pos, radius) -> ANoirTutorialTrigger
        self.moves = []      # dict(kind, length, dz, note, where) checked against LIMITS
        self.start = None    # dict(pos, yaw)
        self.finish = None   # dict(pos, yaw, extent)
        self.case = None     # dict(title, brief, closed, cold, traits{id: (label, hint)}, suspects[...])
        self._names = {}
        self.path_length = 0.0  # metres the cursor walked: the main route length

    # ------------------------------------------------------------ frame helpers
    def w(self, f, s, z=0.0):
        """Local (f, s, z relative to the cursor floor) -> world (x, y, z)."""
        h = math.radians(self.heading)
        return (self.x + f * math.cos(h) - s * math.sin(h), self.y + f * math.sin(h) + s * math.cos(h), self.z + z)

    def yaw(self, rel=0.0):
        return (self.heading + rel) % 360.0

    def _name(self, base):
        n = self._names.get(base, 0) + 1
        self._names[base] = n
        return "%s_%02d" % (base, n)

    def go(self, df, dz=0.0):
        self.path_length += abs(df)
        self.x, self.y, self.z = self.w(df, 0.0, dz)

    def turn(self, deg):
        self.heading = (self.heading + deg) % 360.0

    # ------------------------------------------------------------ primitives
    def box(self, f0, f1, s0, s1, z0, z1, kind, name=None):
        assert kind in KINDS, kind
        f0, f1 = min(f0, f1), max(f0, f1)
        s0, s1 = min(s0, s1), max(s0, s1)
        z0, z1 = min(z0, z1), max(z0, z1)
        c = self.w((f0 + f1) / 2, (s0 + s1) / 2, (z0 + z1) / 2)
        b = {"name": name or self._name(kind.capitalize()), "kind": kind, "center": c,
             "size": (f1 - f0, s1 - s0, z1 - z0), "yaw": self.yaw()}
        self.boxes.append(b)
        return b

    def floor(self, f0, f1, s0, s1, top=0.0, thick=0.6, name=None, kind="floor"):
        return self.box(f0, f1, s0, s1, top - thick, top, kind, name)

    def wall(self, f0, f1, s, z0=0.0, z1=4.0, thick=0.4, kind="wall", name=None):
        """Wall along the heading, its inner face at s (thickness goes away from the lane centre)."""
        d = thick if s >= 0 else -thick
        return self.box(f0, f1, s, s + d, z0, z1, kind, name)

    def cross_wall(self, f, s0, s1, z0=0.0, z1=4.0, thick=0.4, kind="wall", name=None):
        """Wall across the heading, its face at f (thickness goes forward)."""
        return self.box(f, f + thick, s0, s1, z0, z1, kind, name)

    def art(self, f0, f1, s0, s1, z0, z1, name=None):
        """Flat card (1 cm) for Taylor's drawings. Give either f0 == f1 (faces along the heading) or s0 == s1."""
        if abs(f1 - f0) < 1e-6:
            f1 = f0 + 0.01
        if abs(s1 - s0) < 1e-6:
            s1 = s0 + 0.01
        return self.box(f0, f1, s0, s1, z0, z1, "art", name or self._name("Art"))

    def cover(self, f, s, w=1.6, d=0.8, h=1.1, yaw_box=False, name=None):
        if yaw_box:
            w, d = d, w
        return self.box(f - d / 2, f + d / 2, s - w / 2, s + w / 2, 0.0, h, "cover", name)

    # ------------------------------------------------------------ gameplay actors
    def enemy(self, f, s, dz=0.0, label=None, suspect=None, face=180.0, kind="gunman"):
        """kind: gunman (still), strafer (sidesteps), typewriter (bursts), sniper (long range) - see ENEMY_KINDS."""
        assert kind in ENEMY_KINDS, kind
        e = {"name": label or self._name(kind.capitalize()), "pos": self.w(f, s, dz), "yaw": self.yaw(face),
             "suspect": suspect, "kind": kind}
        self.enemies.append(e)
        return e

    def card(self, f, s, card, dz=0.0):
        self.cards.append({"name": self._name("Card_" + card), "card": card, "pos": self.w(f, s, dz)})

    def clue(self, f, s, key, name, text, dz=0.0):
        self.clues.append({"key": key, "name": name, "text": text, "pos": self.w(f, s, dz)})

    def tip(self, f, s, title, body, dz=0.0, radius=2.0):
        """Tutorial tip (ANoirTutorialTrigger): walking into it pauses and shows the text once."""
        self.tips.append({"name": self._name("Tip"), "title": title, "body": body, "pos": self.w(f, s, dz),
                          "radius": radius})

    def player_start(self, f, s, dz=0.0, face=0.0):
        self.start = {"pos": self.w(f, s, dz), "yaw": self.yaw(face)}

    def finish_at(self, f, s, dz=0.0, extent=(1.5, 2.0, 1.5)):
        self.finish = {"pos": self.w(f, s, dz + extent[2]), "yaw": self.yaw(), "extent": extent}

    def view(self, name, f, s, dz, face=0.0, pitch=-10.0):
        """A camera spot for the screenshot pass (eye position)."""
        self.views.append({"name": name, "pos": self.w(f, s, dz), "yaw": self.yaw(face), "pitch": pitch})

    def overview(self):
        """Top-down camera over the whole level (added to the screenshot pass automatically)."""
        pts = []
        for b in self.boxes:
            if b["kind"] in ("water", "fire", "art"):
                continue
            (cx, cy, cz), (sx, sy, sz) = b["center"], b["size"]
            r = max(sx, sy) / 2
            pts += [(cx - r, cy - r, cz + sz / 2), (cx + r, cy + r, cz + sz / 2)]
        x0, x1 = min(p[0] for p in pts), max(p[0] for p in pts)
        y0, y1 = min(p[1] for p in pts), max(p[1] for p in pts)
        top = max(p[2] for p in pts)
        # 90 deg horizontal FOV at 16:9: the long side along the screen's width, the short one along its height.
        along_x = (x1 - x0) >= (y1 - y0)
        need = max(max(x1 - x0, y1 - y0) / 2.0, min(x1 - x0, y1 - y0) / 2.0 * 16 / 9)
        return {"name": "90_overview", "pos": ((x0 + x1) / 2, (y0 + y1) / 2, top + need * 1.1 + 5),
                "yaw": 0.0 if along_x else 90.0, "pitch": -89.0}

    def move(self, kind, length=0.0, dz=0.0, note=""):
        """Record a traversal the route needs, checked by check()."""
        self.moves.append({"kind": kind, "length": length, "dz": dz, "note": note,
                           "where": tuple(round(v, 1) for v in self.w(0, 0))})

    # ------------------------------------------------------------ checks
    def check(self):
        problems = []
        for m in self.moves:
            k, L, dz = m["kind"], m["length"], m["dz"]
            if k == "jump" and (L > LIMITS["jump_gap"] or dz > LIMITS["jump_up"]):
                problems.append("jump %.1f m up %.1f at %s (%s)" % (L, dz, m["where"], m["note"]))
            if k == "wallrun" and L > LIMITS["wallrun_gap"]:
                problems.append("wall run %.1f m at %s" % (L, m["where"]))
            if k == "slide" and dz < LIMITS["slide_clear"] - 1e-6:
                problems.append("slide clearance %.2f m at %s" % (dz, m["where"]))
            if k == "dash" and L > LIMITS["dash_gap"]:
                problems.append("dash gap %.1f m at %s" % (L, m["where"]))
            if k == "double_jump" and dz > LIMITS["double_jump_up"]:
                problems.append("double jump up %.1f m at %s" % (dz, m["where"]))
            if k == "drop" and -dz > LIMITS["drop"]:
                problems.append("drop %.1f m at %s" % (-dz, m["where"]))
        if not self.start:
            problems.append("no player start")
        if not self.finish:
            problems.append("no finish")
        names = [b["name"] for b in self.boxes]
        if len(names) != len(set(names)):
            problems.append("duplicate box names")
        if self.case:
            ids = [s["id"] for s in self.case["suspects"]]
            enemy_suspects = [e["suspect"] for e in self.enemies if e["suspect"]]
            if sorted(ids) != sorted(enemy_suspects):
                problems.append("case suspects %s vs placed %s" % (ids, enemy_suspects))
            traits = [frozenset(s["traits"]) for s in self.case["suspects"]]
            if len(set(traits)) != len(traits):
                problems.append("two suspects share the same traits (case can't be solved)")
            for s in self.case["suspects"]:
                for t in s["traits"]:
                    if t not in self.case["traits"]:
                        problems.append("trait %s not defined" % t)
        return problems

    def rank_targets(self):
        """Placeholder S/A/B/C seconds (Claude, 2026-12-05; Taylor tunes after playing): the main route at
        10 m/s (a good run is 9-14 m/s), plus 0.6 s per enemy, 1.5 s per clue detour, 1.5 s per tip-free start."""
        s = self.path_length / 10.0 + 0.6 * len(self.enemies) + 1.5 * len(self.clues) + 1.5
        s = max(8.0, round(s))
        return {"S": s, "A": round(s * 1.35), "B": round(s * 1.8), "C": round(s * 2.6)}

    def summary(self):
        return "%s %-22s boxes %3d  enemies %2d (suspects %d)  cards %d  clues %d  tips %d  views %d  route %3.0f m  S %2.0f s" % (
            self.id, self.display_name, len(self.boxes), len(self.enemies),
            sum(1 for e in self.enemies if e["suspect"]), len(self.cards), len(self.clues), len(self.tips), len(self.views),
            self.path_length, self.rank_targets()["S"])
