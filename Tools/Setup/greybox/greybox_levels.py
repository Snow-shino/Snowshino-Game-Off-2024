# The purgatory greybox levels (Claude, 2026-12-05, from the coordinator's map ideas Taylor said yes to).
# Docs/Features/greybox-levels.md. Pure Python: `python Tools/Setup/greybox/greybox_preview.py` checks and draws
# them without Unreal; Tools/Setup/greybox/noir_greybox_build.py builds the maps.
#
# Design rules used for every level (Neon White / Bloodthief flow, Taylor 2026-12-05):
#   - one readable main line, fast: jump gaps <= 5.5 m, wall runs <= 15 m, slides under 1.1 m beams;
#   - the base route never needs a card; cards (revolver double jump, switchblade dash, brass knuckles slam,
#     tommy gun) open shortcuts or a safer line, so the route through the pickups is the strategy;
#   - everything is boxes and flat cards: "floor/wall/ledge" blocks for collision, "art" cards (no collision)
#     where Taylor draws buildings, signs and props on planes later;
#   - falling = death (water, fire pits, the void), then the level reloads.
from greybox_layout import Level

TRAITS = {
    # id: (label shown over a suspect, hint a clue gives)
    "horns": ("horns", "Gouges in the doorframe, head-high. Whoever did this has horns."),
    "hooves": ("hooves", "Scorched hoofprints through the puddle. The killer walks on hooves."),
    "wings": ("wings", "Black feathers in the drain. The killer has wings."),
    "tail": ("tail", "Something dragged through the ash. The killer has a tail."),
    "halo": ("cracked halo", "A chip of gold, warm to the touch. The killer wears a cracked halo."),
    "smoke": ("smoke", "The room still smells of brimstone. The killer leaks smoke."),
}


def _case(title, brief, closed, cold, suspects):
    used = sorted({t for s in suspects for t in s["traits"]})
    return {"title": title, "brief": brief, "closed": closed, "cold": cold,
            "traits": {t: TRAITS[t] for t in used}, "suspects": suspects}


def _suspect(sid, name, tint, traits):
    return {"id": sid, "name": name, "tint": tint, "traits": traits}


# =====================================================================================================
# Chapter 2: The Precinct Below. A flooded copy of your old police station. Filing-cabinet wall runs,
# case boards, evidence lockers, an interrogation room at the end.
# =====================================================================================================
def precinct_below():
    L = Level("L_2-0", "Roll Call", "The Precinct Below", 2, "precinct", kill_z=-8.0)
    W = 5.0  # half width of the big rooms
    # Flood water under everything (no collision: you sink through it and die at kill z).
    L.box(-20, 150, -30, 30, -1.6, -1.5, "water", "FloodWater")

    # --- Lobby -------------------------------------------------------------------------------------
    L.floor(-2, 14, -W, W, name="Lobby_Floor")
    L.player_start(1, 0)
    L.cross_wall(-2.4, -W, W, 0, 4, name="Lobby_BackWall")
    L.art(-1.9, -1.9, -3, 3, 1.5, 3.5, "Art_PrecinctSign")          # "PRECINCT 13" sign
    L.cover(6, -3, w=3.0, d=1.0, h=1.1, name="Lobby_FrontDesk")
    L.card(9, 2, "Revolver")
    L.art(14, 14, -W, -1.5, 0, 3, "Art_LobbyDoorFrameR")
    L.art(14, 14, 1.5, W, 0, 3, "Art_LobbyDoorFrameL")
    L.view("01_start", 1, 0, 1.7, 0, -8)
    L.go(14)

    # --- Jump to the front desk platform -----------------------------------------------------------
    L.move("jump", 4.5, 0, "lobby -> front desk")
    L.go(4.5)
    L.floor(0, 12, -4, 4, name="FrontDesk_Floor")
    L.cover(4, 1.5, w=2.0, d=0.8, h=1.0)
    L.cover(8, -2, w=1.2, d=1.2, h=1.4)
    L.enemy(9, -0.5)
    L.art(0, 12, -4, -4, 0, 3, "Art_FrontDeskRail")
    L.go(12)

    # --- Filing cabinet wall run over the flooded hall ---------------------------------------------
    L.move("wallrun", 14, 0, "filing cabinets, left wall")
    L.wall(0.2, 13.8, 3.0, -1.5, 5.0, thick=0.8, kind="wallrun", name="FilingCabinets_WallRun")
    L.art(0.2, 13.8, 2.98, 2.98, -1.5, 5.0, "Art_FilingCabinets")       # drawer fronts on the run side
    for i, f in enumerate((4.0, 9.0)):                               # floating drawers: a slower, safe-ish line
        L.box(f - 0.8, f + 0.8, -2.5, -0.9, -0.5, -0.2, "ledge", "FloatingDrawer_%d" % i)
    L.view("02_wallrun", -2, 0, 1.7, 8, -6)
    L.go(14)

    # --- Bullpen: the case ---------------------------------------------------------------------------
    L.floor(0, 18, -7, 7, name="Bullpen_Floor")
    for f, s in ((3, -3), (3, 3), (7, -3), (7, 3)):
        L.cover(f, s, w=2.2, d=1.2, h=0.9)                           # desks
    L.wall(0, 18, -7, 0, 4.5, name="Bullpen_WallR")
    L.art(1, 7, -6.95, -6.95, 0.8, 3.2, "Art_CaseBoard")             # the case board
    L.clue(3.5, -5.8, "A", "Case board", "Pinned over the coffee rings: a photo, a name, a trait.")
    L.enemy(11, -4, label="Suspect_A", suspect="sully")
    L.enemy(11, 0, label="Suspect_B", suspect="vera")
    L.enemy(11, 4, label="Suspect_C", suspect="hatch")
    # Mezzanine (gunman + switchblade + clue B), stepped up with crates.
    L.box(12, 13.5, 4.5, 6.5, 0, 1.1, "ledge", "Mezz_StepCrate")
    L.box(14, 18, 3, 7, 0, 2.2, "ledge", "Mezzanine")
    L.move("jump", 0, 1.1, "crate -> mezzanine")
    L.enemy(17, 4.5, dz=2.2)
    L.card(15, 6, "Switchblade", dz=2.2)
    L.clue(17.2, 6.2, "B", "Duty roster", "Somebody signed in after midnight. One line is still wet.", dz=2.2)
    L.view("03_bullpen", 0.5, 0, 2.0, 0, -12)
    L.go(18)

    # --- Collapsed ceiling: slide corridor -----------------------------------------------------------
    L.floor(0, 12, -3, 3, name="Corridor_Floor")
    L.wall(0, 12, 3, 0, 3.4, name="Corridor_WallL")
    L.wall(0, 12, -3, 0, 3.4, name="Corridor_WallR")
    L.box(3, 9, -3, 3, 1.15, 3.4, "beam", "CollapsedCeiling")
    L.move("slide", 6, 1.15, "collapsed ceiling")
    L.view("04_slide", 0, 0, 1.7, 0, -5)
    L.go(12)

    # --- Drop into the evidence vault ------------------------------------------------------------------
    L.move("drop", 2, -2.0, "corridor -> vault")
    L.go(2, -2.0)
    L.floor(0, 16, -6, 6, name="Vault_Floor")
    L.box(6, 9, -6, -3, 0, 3.0, "ledge", "EvidenceLockers")
    L.art(6, 9, -3, -3, 0, 3.0, "Art_LockerDoors")
    L.enemy(7.5, -4.5, dz=3.0)                                         # on top of the lockers
    L.enemy(13, 3, kind="strafer")
    L.card(3, 3, "BrassKnuckles")
    L.cover(11, -1, w=1.6, d=1.6, h=1.2)
    L.view("05_vault", 0.5, 0, 1.7, 0, -6)
    L.go(16)

    # --- Flooded hall: stepping desks (base) or a straight dash ---------------------------------------
    L.move("jump", 3.5, 0, "vault -> desk 1")
    L.box(3.5, 5.5, -1, 1, -0.4, 0, "ledge", "FloatingDesk_1")
    L.move("jump", 2.0, 0, "desk 1 -> desk 2")
    L.box(7.5, 9.5, -1, 1, -0.4, 0, "ledge", "FloatingDesk_2")
    L.move("jump", 2.5, 1.0, "desk 2 -> interrogation (step up 1 m)")
    L.go(12)

    # --- Interrogation room + finish (the elevator down) --------------------------------------------
    L.z += 1.0
    L.floor(0, 14, -5, 5, name="Interrogation_Floor")
    L.wall(0, 14, 5, 0, 4, name="Interrogation_WallL")
    L.wall(0, 14, -5, 0, 4, name="Interrogation_WallR")
    L.art(5, 5, -5, 0.8, 0.8, 2.8, "Art_OneWayGlass")
    L.cover(5, 3, w=1.2, d=2.4, h=0.8, name="Interrogation_Table")
    L.enemy(9, -3)
    L.enemy(10, 3.5, kind="strafer")
    L.cross_wall(14, -5, 5, 0, 4, name="Elevator_BackWall")
    L.art(13.5, 13.5, -1.6, 1.6, 0, 3, "Art_ElevatorDoors")
    L.finish_at(12.5, 0)
    L.view("06_finish", 2, 0, 1.7, 0, -5)

    L.view("90_overview", -12, -26, 22, 30, -38)
    L.case = _case(
        "Roll Call",
        "Desk Sergeant Mulroney took a pen through the eye at his own desk.\n"
        "Three of the damned were waiting to be booked. One of them signed the roster in his blood.",
        "The imp turns the roster over. On the back, in your handwriting: \"Ember Room, 11 sharp.\"\n"
        "\"You were meeting somebody the night you died, detective.\"",
        "The imp sighs smoke. \"Booked and released. Again.\"",
        [_suspect("sully", "Sully Banks", "E0362B", ["horns", "tail"]),
         _suspect("vera", "Vera Kline", "1FB5A8", ["wings", "tail"]),
         _suspect("hatch", "Hatchet Hal", "E8C21A", ["horns", "hooves"])])
    return L


# =====================================================================================================
# Chapter 3: Neon Graveyard. A rainy cemetery that is also a city: mausoleums stacked like tenements,
# rooftop routes over crypts, alley wall runs between towers. The street below is fog (the void).
# =====================================================================================================
def neon_graveyard():
    L = Level("L_3-0", "Plot Twist", "Neon Graveyard", 3, "graveyard", kill_z=-14.0)
    # Fog deck far below (art only).
    L.box(-30, 110, -40, 90, -9.1, -9.0, "water", "FogDeck")

    # --- Crypt roof start ---
    L.floor(-2, 12, -5, 5, name="CryptRoof_Start")
    L.box(-2, 12, -5, 5, -9, -0.6, "wall", "Crypt_Body_Start")
    L.player_start(1, 0)
    L.card(8, -2, "Revolver")
    L.art(-2, -2, -5, 5, 0, 4, "Art_SkylineBack")
    L.view("01_start", 1, 0, 1.7, 0, -8)
    L.go(12)

    # --- Drop gap to the tombstone roof ---
    L.move("jump", 5.0, -1.5, "start roof -> tombstone roof")
    L.go(5, -1.5)
    L.floor(0, 14, -4, 4, name="TombRoof")
    L.box(0, 14, -4, 4, -7.5, -0.6, "wall", "Tomb_Body")
    for f, s in ((3, -2), (5, 2), (9, -1.5), (11, 2.5)):
        L.box(f - 0.15, f + 0.15, s - 0.6, s + 0.6, 0, 1.1, "cover")  # gravestones
        L.art(f - 0.16, f - 0.16, s - 0.6, s + 0.6, 0, 1.3)             # their faces
    L.enemy(10, 0.5)
    L.enemy(13, -2.5, kind="strafer")
    L.view("02_tombroof", 0, 0, 1.7, 0, -6)
    L.go(14)

    # --- Turn right into the mausoleum alley: wall run between two towers ---
    L.floor(0, 4, -4, 4, name="AlleyMouth")
    L.box(0, 4, -4, 4, -7.5, -0.6, "wall", "AlleyMouth_Body")
    L.go(2)
    L.turn(-90)
    L.go(4)
    L.move("wallrun", 14, 0, "mausoleum alley (either wall)")
    L.wall(0, 13.8, 2.6, -8, 7, thick=4, kind="wallrun", name="Tower_L")
    L.wall(0, 13.8, -2.6, -8, 7, thick=4, kind="wallrun", name="Tower_R")
    L.art(0, 13.8, 2.58, 2.58, 2, 6, "Art_TowerL_Windows")
    L.art(0, 13.8, -2.58, -2.58, 2, 6, "Art_TowerR_Windows")
    L.view("03_alley", -1, 0, 1.7, 0, -4)
    L.go(14)

    # --- Chapel roof: the case ---
    L.z += 0.5
    L.move("jump", 0, 0.5, "alley -> chapel roof")
    L.floor(0, 16, -7, 7, name="ChapelRoof")
    L.box(0, 16, -7, 7, -8, -0.6, "wall", "Chapel_Body")
    L.box(6, 8, -1.5, 1.5, 0, 1.0, "cover", "Altar")
    L.clue(7, 0, "A", "Altar candle", "The wax is still soft. Whoever snuffed it was here a minute ago.", dz=1.0)
    L.enemy(12, -4, label="Suspect_A", suspect="cross")
    L.enemy(12, 0, label="Suspect_B", suspect="lottie")
    L.enemy(12, 4, label="Suspect_C", suspect="gravedig")
    # Bell tower: crate steps up to clue B; the revolver double jump takes it in one go.
    L.box(2, 3.5, 4.5, 6.5, 0, 1.1, "ledge", "Bell_Step1")
    L.box(2, 4, 2.5, 4.5, 0, 2.2, "ledge", "Bell_Step2")
    L.move("jump", 0, 1.1, "bell step 1 -> 2")
    L.box(4, 7, 3.5, 7, 0, 3.3, "ledge", "BellTower")
    L.move("jump", 0, 1.1, "bell step 2 -> tower")
    L.art(5.5, 5.5, 3.5, 7, 3.3, 9, "Art_Steeple")
    L.clue(6, 5.5, "B", "Bell rope", "Cut clean. Somebody didn't want the bell rung tonight.", dz=3.3)
    L.card(4.5, 5.5, "Switchblade", dz=3.3)
    L.view("04_chapel", 0.5, 0, 2.0, 0, -10)
    L.go(16)

    # --- Fallen arch: slide ---
    L.floor(0, 8, -3, 3, name="ArchWalk")
    L.box(0, 8, -3, 3, -8, -0.6, "wall", "ArchWalk_Body")
    L.box(3, 5, -3, 3, 1.15, 2.6, "beam", "FallenArch")
    L.art(3, 3, -3, 3, 1.15, 4.0, "Art_FallenArch")
    L.move("slide", 2, 1.15, "fallen arch")
    L.go(8)

    # --- Descending slabs ---
    L.move("jump", 3.0, -1.0, "arch -> slab 1")
    L.box(3, 6, -1.5, 1.5, -1.4, -1.0, "ledge", "Slab_1")
    L.move("jump", 3.0, -1.0, "slab 1 -> slab 2")
    L.box(9, 12, -1.5, 1.5, -2.4, -2.0, "ledge", "Slab_2")
    L.move("jump", 3.0, 0, "slab 2 -> crypt row")
    L.go(15, -2.0)

    # --- Crypt row: raised crypt with a gunman, brass knuckles ---
    L.floor(0, 14, -6, 6, name="CryptRow")
    L.box(0, 14, -6, 6, -6, -0.6, "wall", "CryptRow_Body")
    L.box(6, 10, -6, -2, 0, 2.2, "ledge", "RaisedCrypt")
    L.box(4, 6, -4.5, -2.5, 0, 1.1, "ledge", "RaisedCrypt_Step")
    L.enemy(8, -4, dz=2.2, kind="sniper")
    L.enemy(12, 3, kind="typewriter")
    L.card(3, 3, "BrassKnuckles")
    L.view("05_cryptrow", 0, 0, 1.7, 0, -6)
    L.go(14)

    # --- Final gap: wall run on the left (base) or a straight dash ---
    L.move("wallrun", 11, 0, "gate wall run (or switchblade dash straight)")
    L.wall(0.2, 10.8, 3.5, -6, 5, kind="wallrun", name="GateWall_WallRun")
    L.art(0.2, 10.8, 3.48, 3.48, 0, 5, "Art_GateWall")
    L.go(11)

    # --- Gate roof + finish ---
    L.floor(0, 10, -5, 5, name="GateRoof")
    L.box(0, 10, -5, 5, -6, -0.6, "wall", "GateRoof_Body")
    L.enemy(6, -2, kind="strafer")
    L.art(8.5, 8.5, -4, 4, 0, 5, "Art_CemeteryGate")
    L.finish_at(8, 0)
    L.view("06_finish", 0, 0, 1.7, 0, -5)

    L.view("90_overview", -14, 30, 24, -60, -40)
    L.case = _case(
        "Plot Twist",
        "Somebody dug up Father Quill and buried him again, face down, in the wrong grave.\n"
        "Three mourners were in the chapel all night. One of them held the shovel.",
        "In the empty grave: a headstone with no name yet, and a date. The night you died.\n"
        "\"They had your plot ready before you were cold,\" the imp says.",
        "The imp kicks at the dirt. \"Six feet under. The lead, I mean.\"",
        [_suspect("cross", "Mother Cross", "E0362B", ["halo", "wings"]),
         _suspect("lottie", "Lottie Ash", "1FB5A8", ["smoke", "wings"]),
         _suspect("gravedig", "Old Spade", "E8C21A", ["halo", "hooves"])])
    return L


# =====================================================================================================
# Chapter 6 (the finale): The Infinite Hotel. The same square hallway, three times, each lap one floor down through
# a hole in the floor. Each lap the hallway is a little different; the difference is where the clue is.
# =====================================================================================================
def infinite_hotel():
    L = Level("L_6-0", "Room 1313", "The Infinite Hotel", 6, "hotel", kill_z=-22.0)
    SIDE = 20.0      # corner-to-corner length of a hallway
    HW = 2.0         # half width
    WALL_H = 4.0
    LAP_DROP = 5.0

    def hallway(lap, i, with_back_corner, end_hole):
        f0 = -HW if with_back_corner else HW
        f1 = SIDE - HW if end_hole else SIDE + HW
        L.floor(f0, f1, -HW, HW, name="Lap%d_Hall%d_Floor" % (lap, i))
        L.wall(-HW, SIDE + HW, -HW, 0, WALL_H, name="Lap%d_Hall%d_Outer" % (lap, i))
        L.wall(HW + 0.4, SIDE - HW, HW, 0, WALL_H, name="Lap%d_Hall%d_Inner" % (lap, i))
        for k, f in enumerate((5, 10, 15)):                             # doors (art)
            L.art(f - 0.6, f + 0.6, -HW + 0.02, -HW + 0.02, 0, 2.4, "Art_L%dH%d_Door%d" % (lap, i, k))
        if end_hole:   # hole into the next lap: a frame of art around it
            L.art(SIDE - HW, SIDE + HW, HW, HW, 0, WALL_H, "Art_L%d_HoleSign" % lap)

    # ---- Lap 1 ----
    L.player_start(3.5, 0)
    L.cross_wall(HW - 0.4, -HW, HW, 0, WALL_H, name="Lap1_StartDoor")
    L.art(HW + 0.02, HW + 0.02, -1, 1, 0, 2.4, "Art_Lap1_Door1313")
    L.view("01_start", 3.5, 0, 1.7, 0, -5)
    hallway(1, 1, False, False)
    L.card(8, 1, "Revolver")
    L.cover(13, -1, w=1.2, d=1.6, h=1.0, name="Lap1_LuggageCart1")
    L.enemy(17, 0.5)
    L.go(SIDE); L.turn(90)
    hallway(1, 2, False, False)
    L.box(8, 11, -HW, HW, 1.15, WALL_H, "beam", "Lap1_FallenChandelier")
    L.move("slide", 3, 1.15, "fallen chandelier")
    L.art(12, 13, HW - 0.02, HW - 0.02, 1.0, 2.2, "Art_Lap1_Painting")   # the painting that changes
    L.clue(12.5, HW - 0.4, "A", "Painting: the bellhop", "A bellhop, grinning. In the next one he won't be there.")
    L.enemy(17, -0.5)
    L.go(SIDE); L.turn(90)
    hallway(1, 3, False, False)
    L.cover(6, 1, w=1.2, d=1.6, h=1.0)
    L.enemy(12, -1, kind="typewriter")
    L.enemy(18, 1)
    L.go(SIDE); L.turn(90)
    hallway(1, 4, False, True)
    L.card(10, 0, "Switchblade")
    L.view("02_lap1", 0, 0, 1.7, 0, -4)
    L.go(SIDE); L.turn(90)
    L.move("drop", 0, -LAP_DROP, "lap 1 -> lap 2 through the floor")
    L.z -= LAP_DROP

    # ---- Lap 2: the ballroom corner holds the suspects ----
    hallway(2, 1, True, False)
    L.cover(13, -1, w=1.2, d=1.6, h=1.0, name="Lap2_LuggageCart1")
    L.enemy(9, -1)
    L.go(SIDE); L.turn(90)
    hallway(2, 2, False, False)
    L.box(8, 11, -HW, HW, 1.15, WALL_H, "beam", "Lap2_FallenChandelier")
    L.move("slide", 3, 1.15, "fallen chandelier again")
    # The changed painting: the bellhop is gone. Clue B is the empty frame.
    L.art(12, 13, HW - 0.02, HW - 0.02, 1.0, 2.2, "Art_Lap2_PaintingEmpty")
    L.clue(12.5, HW - 0.4, "B", "Painting: empty frame", "The bellhop is gone from the painting. He's in the ballroom now.")
    L.go(SIDE); L.turn(90)
    # Hall 3 opens into a ballroom on the outer side.
    L.floor(4, 16, -10, -HW, name="Lap2_Ballroom_Floor")
    L.wall(4, 16, -10, 0, WALL_H, name="Lap2_Ballroom_Back")
    L.cross_wall(3.6, -10, -HW - 0.4, 0, WALL_H, name="Lap2_Ballroom_SideA")
    L.cross_wall(16, -10, -HW - 0.4, 0, WALL_H, name="Lap2_Ballroom_SideB")
    L.floor(HW, SIDE + HW, -HW, HW, name="Lap2_Hall3_Floor")
    L.wall(-HW, 4, -HW, 0, WALL_H, name="Lap2_Hall3_OuterA")
    L.wall(16, SIDE + HW, -HW, 0, WALL_H, name="Lap2_Hall3_OuterB")
    L.wall(HW + 0.4, SIDE - HW, HW, 0, WALL_H, name="Lap2_Hall3_Inner")
    L.art(4, 16, -9.98, -9.98, 0.5, 3.5, "Art_Lap2_BallroomMural")
    L.enemy(8, -7, label="Suspect_A", suspect="bellhop")
    L.enemy(10, -7, label="Suspect_B", suspect="widow")
    L.enemy(12, -7, label="Suspect_C", suspect="maitre")
    L.card(14, -5, "BrassKnuckles")
    L.view("03_ballroom", 2, 0, 1.8, -35, -6)
    L.go(SIDE); L.turn(90)
    hallway(2, 4, False, True)
    L.enemy(18, 0, kind="sniper")
    L.go(SIDE); L.turn(90)
    L.move("drop", 0, -LAP_DROP, "lap 2 -> lap 3")
    L.z -= LAP_DROP

    # ---- Lap 3: the floor is falling apart (holes go to the void) ----
    L.floor(-HW, 6, -HW, HW, name="Lap3_Hall1_FloorA")
    L.floor(18, SIDE + HW, -HW, HW, name="Lap3_Hall1_FloorB")
    L.wall(-HW, SIDE + HW, -HW, -2, WALL_H, kind="wallrun", name="Lap3_Hall1_Outer")
    L.wall(HW + 0.4, SIDE - HW, HW, -2, WALL_H, kind="wallrun", name="Lap3_Hall1_Inner")
    L.move("wallrun", 12, 0, "lap 3 broken floor")
    L.view("04_lap3_wallrun", 0, 0, 1.7, 0, -4)
    L.enemy(19, 0)
    L.go(SIDE); L.turn(90)
    hallway(3, 2, False, False)
    L.enemy(10, -1)
    L.enemy(16, 1, kind="strafer")
    L.go(SIDE); L.turn(90)
    L.floor(HW, 8, -HW, HW, name="Lap3_Hall3_FloorA")
    L.box(10.5, 12, -1, 1, -0.4, 0, "ledge", "Lap3_Hall3_Plank")
    L.floor(14.5, SIDE + HW, -HW, HW, name="Lap3_Hall3_FloorB")
    L.move("jump", 2.5, 0, "lap 3 hall 3 hole, plank")
    L.wall(-HW, SIDE + HW, -HW, -2, WALL_H, name="Lap3_Hall3_Outer")
    L.wall(HW + 0.4, SIDE - HW, HW, -2, WALL_H, name="Lap3_Hall3_Inner")
    L.enemy(18, 0, kind="typewriter")
    L.go(SIDE); L.turn(90)
    # Last hallway stops short of the corner you landed in: Room 1313 is at its end.
    L.floor(HW, 16, -HW, HW, name="Lap3_Hall4_Floor")
    L.wall(-HW, 16.4, -HW, 0, WALL_H, name="Lap3_Hall4_Outer")
    L.wall(HW + 0.4, 16.4, HW, 0, WALL_H, name="Lap3_Hall4_Inner")
    L.cover(8, 1, w=1.2, d=1.6, h=1.0)
    L.enemy(12, -1)
    L.cross_wall(16, -HW, HW, 0, WALL_H, name="Lap3_Room1313Door")
    L.art(15.98, 15.98, -1, 1, 0, 2.4, "Art_Room1313")
    L.finish_at(14.5, 0, extent=(1.0, 1.8, 1.5))
    L.view("05_finish", 8, 0, 1.7, 0, -4)

    L.view("90_overview", 10, -28, 26, 70, -45)
    L.case = _case(
        "Room 1313",
        "The night manager checked out of Room 1313 through the window. All thirteen floors.\n"
        "Three guests were on the hallway when he fell. One of them pushed.",
        "The register for Room 1313 has a booking under your name. Checked in: the night you died.\n"
        "Checked out: never. \"You've been here before,\" the imp says.",
        "The imp rings the desk bell. Nobody comes. \"Checked out.\"",
        [_suspect("bellhop", "The Bellhop", "E0362B", ["horns", "smoke"]),
         _suspect("widow", "Mrs. Lacroix", "1FB5A8", ["wings", "smoke"]),
         _suspect("maitre", "Maitre D'", "E8C21A", ["horns", "tail"])])
    return L


# =====================================================================================================
# Chapter 5: Speakeasy Inferno. A burning jazz club: entrance balcony, chandeliers over the fire pit,
# the bar, the stage, then the catwalk over the hall to the boss's office.
# =====================================================================================================
def speakeasy_inferno():
    L = Level("L_5-0", "Last Call", "Speakeasy Inferno", 5, "speakeasy", kill_z=-10.0)
    # Hall shell: 44 x 30, floor at -5 is mostly a fire pit.
    L.box(-4, 52, -16, 16, -5.7, -5.6, "fire", "FirePit_Glow")
    L.wall(-4, 52, 15, -6, 9, name="Hall_WallL")
    L.wall(-4, 52, -15, -6, 9, name="Hall_WallR")
    L.art(4, 40, 14.98, 14.98, 2, 8, "Art_HallMuralL")

    # --- Entrance balcony ---
    L.floor(-4, 6, -6, 6, name="Balcony")
    L.cross_wall(-4.4, -6, 6, 0, 4, name="Balcony_Door")
    L.art(-3.9, -3.9, -1.5, 1.5, 0, 2.6, "Art_ClubDoor")
    L.player_start(-2, 0)
    L.card(3, -3, "Revolver")
    L.enemy(4, 3)
    L.view("01_start", -2, 0, 1.7, 0, -12)
    L.go(6)

    # --- Chandeliers across the fire ---
    for i, (f, s, dz) in enumerate(((4, 0, -0.3), (9, 2.5, -0.6), (14, 0, -0.9))):
        L.box(f - 1.3, f + 1.3, s - 1.3, s + 1.3, dz - 0.3, dz, "ledge", "Chandelier_%d" % (i + 1))
        L.art(f, f + 0.01, s - 0.05, s + 0.05, dz, 9, "Art_ChandelierChain_%d" % (i + 1))
    L.move("jump", 2.7, -0.3, "balcony -> chandelier 1")
    L.move("jump", 2.6, -0.3, "chandelier 1 -> 2")
    L.move("jump", 2.6, -0.3, "chandelier 2 -> 3")
    L.enemy(9, 2.5, dz=-0.6)
    L.view("02_chandeliers", -1, 0, 1.7, 0, -15)
    L.go(16.5, -2.2)
    L.move("jump", 1.2, -1.0, "chandelier 3 -> bar top")

    # --- The bar ---
    L.floor(0, 14, -12, 6, name="BarFloor")
    L.box(2, 12, 3, 4.2, 0, 1.1, "ledge", "BarCounter")
    L.art(2, 12, 4.2, 4.2, 1.1, 3.5, "Art_BackBar")
    L.cover(6, -3, w=1.4, d=1.4, h=0.8)
    L.cover(9, -7, w=1.4, d=1.4, h=0.8)
    L.enemy(8, 5, label="Bartender", kind="typewriter")
    # VIP booth: the suspects
    L.box(4, 12, -12, -11, 0, 1.2, "cover", "VIPBooth_Back")
    L.enemy(6, -10, label="Suspect_A", suspect="velvet")
    L.enemy(8, -10, label="Suspect_B", suspect="dutch")
    L.enemy(10, -10, label="Suspect_C", suspect="nails")
    L.clue(3, -9, "A", "Lipstick on a glass", "Red, and still warm. Somebody left the booth in a hurry.")
    L.card(12, -4, "TommyGun")
    L.view("03_bar", 0.5, -2, 1.8, -20, -6)
    L.go(14)

    # --- Stage (collapses later: Taylor's idea, needs a mover Blueprint) ---
    L.floor(0, 10, -10, 10, top=1.2, name="Stage")
    L.move("jump", 0, 1.2, "bar floor -> stage (1.2 m)")
    L.box(-1.0, 0, -6, -3, 0, 0.6, "ledge", "Stage_Step")
    L.art(9.9, 9.9, -10, 10, 1.2, 8, "Art_StageCurtain")
    L.enemy(5, -4, dz=1.2, label="Trumpet", kind="strafer")
    L.enemy(5, 4, dz=1.2, label="Drummer", kind="typewriter")
    L.clue(7, 0, "B", "Torn setlist", "Last song crossed out. The singer never got to it.", dz=1.2)
    L.view("04_stage", -1, 0, 2.5, 0, -6)
    L.go(10)

    # --- Backstage stairs up to the catwalk ---
    L.z += 1.2
    L.floor(0, 4, -10, 10, name="Backstage")
    for i in range(4):   # crate stairs to the left, up to the catwalk
        L.box(1, 4, 3 + i * 2.0, 5 + i * 2.0, 0, 1.1 * (i + 1), "ledge", "Backstage_Crate_%d" % i)
    L.move("jump", 0, 1.1, "crate stairs")
    # Catwalk back over the hall at +4.4 along the left hall wall; wall run across its gap.
    L.z += 4.4
    L.turn(180)
    L.go(-4)
    L.floor(0, 10, -14, -11, name="Catwalk_A")
    L.move("wallrun", 12, 0, "catwalk gap along the hall wall")
    L.wall(9, 23, -14.6, -6, 4, kind="wallrun", name="Hall_WallRunStrip")
    L.floor(22, 30, -14, -11, name="Catwalk_B")
    L.enemy(26, -12.5, kind="sniper")
    L.view("05_catwalk", 1, -12.5, 1.7, 0, -6)
    L.go(30)

    # --- The office ---
    L.floor(0, 10, -14, -4, name="Office")
    L.wall(0, 10, -12, 0, 4, name="Office_Wall")
    L.cross_wall(10, -12, -4, 0, 4, name="Office_Back")
    L.cover(5, -8, w=3, d=1.2, h=0.9, name="Office_Desk")
    L.enemy(7, -6, kind="strafer")
    L.art(9.9, 9.9, -10, -6, 0.5, 3.2, "Art_OfficeSafe")
    L.finish_at(8, -9)
    L.view("06_finish", 0.5, -8, 1.7, 0, -5)

    L.view("90_overview", 20, 34, 20, -120, -35)
    L.case = _case(
        "Last Call",
        "Ruby Gale, the torch singer, had her voice cut out mid-song. The band played on.\n"
        "Three regulars were in the VIP booth. One of them owned the razor.",
        "Ruby's setlist has one more song crossed out, in your hand: \"Ember Blues, for D.\"\n"
        "\"Who's D, detective?\" The imp doesn't wait for an answer.",
        "The imp blows out a match. \"Last call came and went.\"",
        [_suspect("velvet", "Velvet Moreau", "E0362B", ["wings", "halo"]),
         _suspect("dutch", "Dutch Calloway", "1FB5A8", ["horns", "halo"]),
         _suspect("nails", "Nails Brennan", "E8C21A", ["horns", "smoke"])])
    return L


# =====================================================================================================
# Chapter 4: The Morgue Express. A train of the dead going down. Five cars, run through them.
# Static for now (the world scrolling past needs a Blueprint; see the doc).
# =====================================================================================================
def morgue_express():
    L = Level("L_4-0", "Last Stop", "The Morgue Express", 4, "train", kill_z=-10.0)
    CAR = 18.0
    HW = 1.7
    ROOF = 3.6      # jump apex 1.56 m + capsule 1.84 m = 3.4 m: no bonking inside a car
    GAP = 1.4
    L.box(-20, 6 * (CAR + GAP) + 20, -0.6, 0.6, -2.6, -2.5, "art", "Art_Rails")   # track (art)

    def car(i, interior, windows=True):
        n = "Car%d" % i
        L.floor(0, CAR, -HW, HW, name=n + "_Floor")
        L.box(0, CAR, -HW, HW, -2.4, -0.6, "wall", n + "_Chassis")
        segs = ((0.2, 3), (5, 8), (10, 13), (15, CAR - 0.2)) if windows else ((0.2, CAR - 0.2),)
        for k, (a, b) in enumerate(segs):
            L.wall(a, b, HW, 0, ROOF, thick=0.2, name="%s_WallL%d" % (n, k))
            L.wall(a, b, -HW, 0, ROOF, thick=0.2, name="%s_WallR%d" % (n, k))
        if windows:  # window holes: sill to 0.9 m, head from 2.4 m
            for k, (a, b) in enumerate(((3, 5), (8, 10), (13, 15))):
                L.wall(a, b, HW, 0, 0.9, thick=0.2, name="%s_SillL%d" % (n, k))
                L.wall(a, b, -HW, 0, 0.9, thick=0.2, name="%s_SillR%d" % (n, k))
                L.wall(a, b, HW, 2.4, ROOF, thick=0.2, name="%s_HeadL%d" % (n, k))
                L.wall(a, b, -HW, 2.4, ROOF, thick=0.2, name="%s_HeadR%d" % (n, k))
        L.floor(0, CAR, -HW - 0.2, HW + 0.2, top=ROOF + 0.2, thick=0.2, name=n + "_Roof")
        # end walls with a full-height door gap (1.6 m) in the middle
        for f, tag in ((0, "Front"), (CAR - 0.2, "Back")):
            L.box(f, f + 0.2, -HW - 0.2, -0.8, 0, ROOF, "wall", "%s_%sWallR" % (n, tag))
            L.box(f, f + 0.2, 0.8, HW + 0.2, 0, ROOF, "wall", "%s_%sWallL" % (n, tag))
        interior(n)

    # Car 1: luggage car (start)
    def c1(n):
        L.player_start(2, 0)
        L.card(7, 0.8, "Revolver")
        L.cover(10, -0.8, w=1.2, d=1.2, h=1.0)
        L.enemy(15, 0.5)
    car(1, c1)
    L.view("01_start", 2, 0, 1.7, 0, -4)
    L.go(CAR + GAP)
    L.move("jump", GAP, 0, "between cars (doors line up)")

    # Car 2: drawer car (morgue drawers along the walls; gurneys to slide under)
    def c2(n):
        L.box(4, 6, -HW, HW, 1.15, 1.4, "beam", n + "_GurneyTop")
        L.move("slide", 2, 1.15, "under the gurney")
        L.art(1, 17, HW - 0.05, HW - 0.05, 0.3, 2.4, "Art_" + n + "_Drawers")
        L.enemy(10, -0.5)
        L.enemy(16, 0.5, kind="typewriter")
        L.card(12, 0.8, "Switchblade")
    car(2, c2)
    L.view("02_drawercar", 0.5, 0, 1.7, 0, -4)
    L.go(CAR + GAP)

    # Car 3: dining car, the suspects
    def c3(n):
        for f in (3, 7, 11):
            L.cover(f, -1.0, w=1.2, d=1.0, h=0.8)
        L.enemy(4, 0.8, label="Suspect_A", suspect="conductor")
        L.enemy(8, 0.8, label="Suspect_B", suspect="porter")
        L.enemy(12, 0.8, label="Suspect_C", suspect="stowaway")
        L.clue(15, -0.8, "A", "Punched ticket", "One way, all the way down. The hole is still smoking.")
    car(3, c3)
    L.view("03_diningcar", 0.5, 0, 1.7, 0, -4)
    L.go(CAR + GAP)

    # Car 4: flatcar (no walls, no roof): crates, wind, the clue on top of a crate stack
    L.floor(0, CAR, -HW, HW, name="Car4_Flatbed")
    L.box(0, CAR, -HW, HW, -2.4, -0.6, "wall", "Car4_Chassis")
    L.box(3, 5, -HW, 0, 0, 1.1, "ledge", "Car4_Crate1")
    L.box(5, 7, -HW, 0, 0, 2.2, "ledge", "Car4_Crate2")
    L.clue(6, -0.8, "B", "Coffin tag", "A tag off a coffin: the name's scratched out, the weight isn't.", dz=2.2)
    L.box(10, 12, 0, HW, 0, 1.4, "cover", "Car4_Crate3")
    L.enemy(14, -0.8, kind="strafer")
    L.card(16, 0.8, "BrassKnuckles")
    L.view("04_flatcar", 0, 0, 2.5, 0, -8)
    L.go(CAR + GAP)

    # Car 5: engine (finish at the firebox)
    def c5(n):
        L.enemy(6, 0.5)
        L.enemy(11, -0.5, kind="typewriter")
        L.art(17.7, 17.7, -HW, HW, 0, ROOF, "Art_Firebox")
        L.finish_at(16, 0)
    car(5, c5, windows=False)
    L.view("05_engine", 0.5, 0, 1.7, 0, -4)

    L.view("90_overview", -20, -14, 14, 15, -25)
    L.case = _case(
        "Last Stop",
        "The brakeman was found in a coffin in the freight car. The lid was nailed from outside.\n"
        "Three passengers had no ticket back. One of them did it.",
        "The punched ticket has a second stub stapled to it: yours. Same train, same night.\n"
        "\"You weren't going down alone,\" the imp says.",
        "The imp watches the dark go by. \"Missed our stop.\"",
        [_suspect("conductor", "The Conductor", "E0362B", ["halo", "tail"]),
         _suspect("porter", "Ike the Porter", "1FB5A8", ["smoke", "tail"]),
         _suspect("stowaway", "The Stowaway", "E8C21A", ["halo", "hooves"])])
    return L


from greybox_tutorial import TUTORIAL  # noqa: E402

# Play order (Case Files order): the Intake tutorial chapter, then the purgatory chapters.
LEVELS = dict(TUTORIAL)
LEVELS.update({
    "L_2-0": precinct_below,
    "L_3-0": neon_graveyard,
    "L_4-0": morgue_express,
    "L_5-0": speakeasy_inferno,
    "L_6-0": infinite_hotel,
})


def build(level_id):
    return LEVELS[level_id]()


def map_path(level):
    return "/Game/Levels/%s/%s" % (level.folder, level.id)
