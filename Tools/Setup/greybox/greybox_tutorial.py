# Chapter "Intake": the tutorial run (Claude, 2026-12-05, for Taylor: "give a tutorial on the first one, so like
# no weapon pickups on the first level, and then just getting used to movement, kind of like how Neon White does
# it ... little tutorials on each one, gradually increasing difficulty").
# One new thing per level, shown by a tip right before you need it, then used straight away; short (20-40 s).
#   T-1 movement only (no cards, no enemies) -> T-2 revolver -> T-3 switchblade -> T-4 brass knuckles
#   -> T-5 tommy gun -> T-6 the first case. The purgatory chapters (greybox_levels.py) come after.
import math

from greybox_layout import Level


def _tut(level_id, name, idx):
    L = Level(level_id, name, "Intake", 1, "intake", kill_z=-14.0)
    L.folder = "ChT"
    L.box(-20, 130, -40, 40, -9.1, -9.0, "water", "VoidHaze")  # below the T-4 pit (-4 m)
    return L


# ----------------------------------------------------------------------------------------- T-1: movement
def t1_first_night():
    L = _tut("L_T-1", "First Night", 1)
    L.floor(-2, 16, -4, 4, name="Arrival")
    L.cross_wall(-2.4, -4, 4, 0, 4, name="Arrival_Back")
    L.player_start(0, 0)
    L.tip(3, 0, "Dead on arrival", "You're dead, detective. Doesn't mean you can stand still.\n"
          "WASD to run, mouse to look. The clock starts when you move. Get to the exit.")
    L.view("01_start", 0, 0, 1.7, 0, -6)
    L.go(16)
    # Jump: two easy gaps.
    L.tip(-2, 0, "Jump", "SPACE to jump. Keep running: a jump carries your speed.")
    L.move("jump", 3.0, 0, "gap 1")
    L.floor(3, 9, -3, 3, name="Jump_Step1")
    L.move("jump", 4.0, 0, "gap 2")
    # A slide jump from the left edge can skip the middle pier.
    # The two jumps down the centre are unchanged.
    L.floor(10.5, 13, .75, 3, name="Ferry_Catch")
    L.floor(13, 21, -3, 3, name="Jump_Step2")
    L.go(21)
    # Slide: the left wall funnels into the wall run before the player jumps.
    L.floor(0, 14, -3, 3, name="SlideHall")
    # Join the inside faces at x=50. The outer thickness sits outside the lane.
    angle = math.atan2(-1.9, 13)
    half = math.hypot(13, 1.9) / 2
    cx, cy = 6.5 - .2 * math.sin(angle), 2.05 + .2 * math.cos(angle)
    guide = L.box(cx-half, cx+half, cy-.2, cy+.2, 0, 3, "wall", "SlideHall_WallL")
    guide["yaw"] = math.degrees(angle)
    L.wall(0, 14, -3, 0, 3, name="SlideHall_WallR")
    L.tip(1, 0, "Slide", "C or CTRL while running to slide. You fit under things and come out faster.")
    L.box(5, 8, -3, 3, 1.15, 3, "beam", "SlideBeam1")
    L.move("slide", 3, 1.15, "beam 1")
    L.box(10, 12, -3, 3, 1.15, 3, "beam", "SlideBeam2")
    L.move("slide", 2, 1.15, "beam 2")
    L.view("02_slide", 0.5, 0, 1.7, 0, -4)
    L.go(14)
    # Wall run: one long straight wall over the void.
    L.floor(0, 8, -3, 3, name="WallRun_Ledge")
    L.wall(-1, 8, 1.1, 0, 3, kind="wallrun", name="WallRun_Approach")
    L.tip(1, 0, "Wall run", "Jump at a red wall while running and hold forward: you run along it.\n"
          "SPACE again to jump off.")
    L.go(8)
    L.move("wallrun", 10, 0, "first wall run")
    L.wall(0, 10, 1.1, -3, 5, kind="wallrun", name="WallRun_1")
    L.go(10)
    L.floor(0, 12, -3, 3, name="WallRun_Landing")
    L.view("03_wallrun", -12, 0, 1.7, 0, -4)
    L.go(12)
    # Zig-zag: two walls, jump from one to the other.
    L.tip(-2, 0, "Wall to wall", "Jump off one wall onto the next. Look where you want to go when you jump.")
    L.move("wallrun", 14, 0, "zig-zag (two walls)")
    L.wall(0, 7, 1.1, -3, 5, kind="wallrun", name="ZigZag_L")
    L.wall(5, 14, -1.5, -3, 5, kind="wallrun", name="ZigZag_R")
    L.go(14)
    # Up: a 1 m step, then the exit.
    L.z += 1.0
    L.move("jump", 0, 1.0, "step up to the exit")
    L.floor(0, 10, -4, 4, name="Exit")
    L.art(9.5, 9.5, -2, 2, 0, 3, "Art_ExitDoor")
    L.cross_wall(10, -4, 4, 0, 4, name="Exit_Back")
    L.finish_at(8.5, 0)
    L.view("04_exit", -1, 0, 2, 0, -6)
    import first_night_art
    first_night_art.dress(L)
    return L


# ----------------------------------------------------------------------------------------- T-2: revolver
def t2_six_bullets():
    L = _tut("L_T-2", "Six Bullets", 2)
    L.floor(-2, 14, -5, 5, name="Range")
    L.player_start(0, 0)
    L.card(4, 0, "Revolver")
    L.tip(2.5, 0, "Weapon cards", "Cards are your weapons. Walk over one to pick it up.\n"
          "LEFT CLICK shoots. When the ammo's gone the card burns and you're back to your cigar.")
    for s in (-3, 0, 3):
        L.cover(11, s, w=1.4, d=0.6, h=0.9)
    L.enemy(13, -3)
    L.enemy(13, 3)
    L.tip(8, 0, "Clear the room", "The exit stays shut until every demon is down. One bullet each.\n"
          "When one flashes red, it's about to shoot: step aside.")
    L.view("01_start", 0, 0, 1.7, 0, -5)
    L.go(14)
    L.move("jump", 4, 0, "range -> ledge yard")
    L.go(4)
    # Ledge yard: a 4 m wall you can only get over with the revolver's double jump.
    L.floor(0, 10, -5, 5, name="LedgeYard")
    L.card(2, 2, "Revolver")
    L.card(2, -2, "Revolver")
    L.tip(1, 0, "Right click: the card's trick", "RIGHT CLICK uses the card's ability instead of shooting.\n"
          "Revolver: double jump. Jump, then RIGHT CLICK in the air. The card burns after.")
    L.box(8, 10, -5, 5, 0, 3.2, "ledge", "HighLedge")
    L.move("double_jump", 0, 3.2, "high ledge (revolver)")
    L.art(7.98, 7.98, -5, 5, 0, 3.2, "Art_HighLedgeFace")
    L.view("02_ledge", 0.5, 0, 1.7, 0, 0)
    L.go(10, 3.2)
    L.floor(0, 12, -5, 5, name="Roof")
    L.enemy(8, -2)
    L.enemy(10, 2)
    L.art(11.5, 11.5, -2, 2, 0, 3, "Art_ExitDoor")
    L.finish_at(10.5, 0)
    L.view("03_roof", 0, 0, 1.7, 0, -6)
    return L


# ----------------------------------------------------------------------------------------- T-3: switchblade
def t3_cut_corners():
    L = _tut("L_T-3", "Cut Corners", 3)
    L.floor(-2, 12, -4, 4, name="Alley")
    L.player_start(0, 0)
    L.card(3, 0, "Switchblade")
    L.tip(1.5, 0, "Switchblade", "LEFT CLICK stabs, up close. RIGHT CLICK dashes straight where you look,\n"
          "a long way, and stabs anyone in the way.")
    L.enemy(9, 1.5)
    L.enemy(11, -1.5)
    L.go(12)
    # The gap: 11 m. Too far to jump; jump, then dash.
    L.card(-2, 2, "Switchblade")
    L.tip(-1, 0, "Too far to jump", "Run, jump, then RIGHT CLICK in the air to dash across.")
    L.move("dash", 11, 0, "switchblade gap")
    L.view("02_gap", -1, 0, 1.7, 0, -6)
    L.go(11)
    L.floor(0, 10, -4, 4, name="FarSide")
    L.enemy(6, -2)
    L.enemy(8, 2)
    L.card(2, 0, "Switchblade")
    L.go(10)
    # A dash line: three enemies in a row down a corridor - one dash takes them all.
    L.floor(0, 14, -2.5, 2.5, name="DashLine")
    L.wall(0, 14, 2.5, 0, 3.5, name="DashLine_WallL")
    L.wall(0, 14, -2.5, 0, 3.5, name="DashLine_WallR")
    L.tip(1, 0, "Line them up", "A dash stabs everything it passes through.")
    L.enemy(6, 0)
    L.enemy(8.5, 0)
    L.enemy(11, 0)
    L.go(14)
    L.floor(0, 6, -4, 4, name="Exit")
    L.finish_at(4, 0)
    L.view("01_start", 0, 0, 1.7, 0, -5)
    L.view("03_dashline", -13, 0, 1.7, 0, -4)
    return L


# ----------------------------------------------------------------------------------------- T-4: brass knuckles
def t4_knuckle_down():
    L = _tut("L_T-4", "Knuckle Down", 4)
    L.floor(-2, 14, -4, 4, name="Gym")
    L.player_start(0, 0)
    L.card(3, 0, "BrassKnuckles")
    L.tip(1.5, 0, "Brass knuckles", "LEFT CLICK punches and lunges you forward a little. Eight punches.\n"
          "Close the distance and keep swinging.")
    L.enemy(8, -1.5)
    L.enemy(10, 1.5)
    L.enemy(12.5, 0, kind="strafer")
    L.tip(6, 0, "They move now", "Some of them sidestep while you close in. Lunge with the punch to catch them.")
    L.view("01_start", 0, 0, 1.7, 0, -5)
    L.go(14)
    # Balcony over a pit with a crowd: jump off and slam.
    L.floor(0, 4, -4, 4, name="Balcony")
    L.card(1.5, 2, "BrassKnuckles")
    L.tip(1, 0, "Ground slam", "In the air, RIGHT CLICK slams you down. Everyone near the impact goes flying.\n"
          "Jump off the balcony, slam into the crowd.")
    L.go(4)
    L.move("drop", 2, -4.0, "balcony -> pit (slam)")
    L.floor(0, 10, -5, 5, top=-4.0, name="Pit")
    for f, s in ((3, -1.5), (3.5, 1.2), (5, 0), (5.5, -2), (4.5, 2.4)):
        L.enemy(f, s, dz=-4.0)
    L.view("02_pit", -3, 0, 1.7, 0, -35)
    # Steps out of the pit (1.1 m each, then 0.7 m onto the exit).
    L.box(7, 10, -5, -2, -4.0, -2.9, "ledge", "PitStep1")
    L.box(7, 10, -2, 1, -4.0, -1.8, "ledge", "PitStep2")
    L.box(7, 10, 1, 5, -4.0, -0.7, "ledge", "PitStep3")
    L.move("jump", 0, 1.1, "pit steps")
    L.go(10)
    L.floor(0, 8, -4, 4, name="Exit")
    L.finish_at(6, 0)
    return L


# ----------------------------------------------------------------------------------------- T-5: tommy gun
def t5_typewriter():
    L = _tut("L_T-5", "Typewriter", 5)
    L.floor(-2, 18, -6, 6, name="Warehouse")
    L.player_start(0, 0)
    L.card(3, 0, "TommyGun")
    L.tip(1.5, 0, "Tommy gun", "HOLD LEFT CLICK. Forty rounds, fast.\n"
          "Their tommy-gun goons fire bursts. Wait out the red flash behind the crates, then pop up.")
    for i, (f, s) in enumerate(((9, -4), (11, 3), (13, -1), (15, 4), (16, -4))):
        L.enemy(f, s, kind="typewriter" if i in (2, 4) else "gunman")
    L.cover(7, 0, w=3, d=0.8, h=1.0)
    L.view("01_start", 0, 0, 1.7, 0, -4)
    L.go(18)
    # Recoil gap: 8 m. A running jump makes it; shooting back in the air carries you further and higher.
    L.floor(0, 3, -4, 4, name="Ledge")
    L.card(1.5, 0, "TommyGun")
    L.tip(1, 0, "Recoil", "In the air the recoil pushes you away from where you aim.\n"
          "Jump, turn around and hold fire: you float backward. Shoot the ones behind you.")
    L.go(3)
    L.move("jump", 5.0, 0, "recoil gap (jump makes it; recoil is a bonus)")
    L.go(5)
    L.floor(0, 12, -5, 5, name="Loading")
    L.enemy(6, -3)
    L.enemy(8, 3)
    L.enemy(11, 0)
    L.go(12)
    L.floor(0, 6, -4, 4, name="Exit")
    L.finish_at(4, 0)
    L.view("02_recoil", -21, 0, 1.7, 0, -5)
    return L


# ----------------------------------------------------------------------------------------- T-6: the first case
def t6_open_and_shut():
    L = _tut("L_T-6", "Open and Shut", 6)
    L.floor(-2, 12, -5, 5, name="Lobby")
    L.player_start(0, 0)
    L.card(3, 0, "Revolver")
    L.tip(1.5, 0, "A case", "Somebody here is a murderer. Three suspects, one killer.\n"
          "Grab the clue, then shoot ONLY the killer. Shoot the wrong one and the case goes cold (+10 s).")
    L.go(12)
    L.move("jump", 3, 0, "lobby -> parlour")
    L.go(3)
    L.floor(0, 16, -6, 6, name="Parlour")
    L.clue(3, 3, "A", "Calling card", "Left on the body. Read it, then look at who's standing in the room.")
    L.tip(2, 0, "Clues", "Clues tell you something about the killer. Suspects who don't match go grey.")
    L.enemy(11, -3.5, label="Suspect_A", suspect="red")
    L.enemy(11, 0, label="Suspect_B", suspect="teal")
    L.enemy(11, 3.5, label="Suspect_C", suspect="gold")
    L.enemy(14, -5, kind="strafer")
    L.view("02_parlour", 0.5, 0, 1.7, 0, -5)
    L.go(16)
    L.floor(0, 6, -4, 4, name="Exit")
    L.finish_at(4, 0)
    from greybox_levels import _case, _suspect
    L.case = _case(
        "Open and Shut",
        "A doorman of the Waiting Room, found with his own key down his throat.\n"
        "Three of the damned were in the parlour. One clue should do it.",
        "The doorman's ledger lists you as arriving \"early\". The imp snaps it shut. \"Interesting.\"",
        "The imp shrugs. \"Cold. They'll be other doors.\"",
        [_suspect("red", "Red Fennick", "E0362B", ["horns"]),
         _suspect("teal", "Sister Ada", "1FB5A8", ["wings"]),
         _suspect("gold", "Gus Tallow", "E8C21A", ["tail"])])
    return L


TUTORIAL = {
    "L_T-1": t1_first_night,
    "L_T-2": t2_six_bullets,
    "L_T-3": t3_cut_corners,
    "L_T-4": t4_knuckle_down,
    "L_T-5": t5_typewriter,
    "L_T-6": t6_open_and_shut,
}
