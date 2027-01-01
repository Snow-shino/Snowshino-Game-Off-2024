"""Art-only pieces for Roll Call. Metres in the precinct's straight layout frame."""


def dress(level):
    # The original guide planes mark where to put artwork. Replace the blank planes
    # with the assembled details below, leaving gameplay boxes and pickups alone.
    level.boxes = [b for b in level.boxes if b["kind"] != "art"]
    x, y, z = level.x, level.y, level.z
    level.x = level.y = level.z = 0.0

    def piece(name, x0, x1, y0, y1, z0, z1, ink=False):
        box = level.box(x0, x1, y0, y1, z0, z1, "art", name)
        box["ink"] = ink
        return box

    def column(name, x, y, bottom, top):
        piece(name, x-.45, x+.45, y-.45, y+.45, bottom, top-.35)
        piece(name+"_Cap", x-.58, x+.58, y-.58, y+.58, top-.35, top, True)
        piece(name+"_Foot", x-.56, x+.56, y-.56, y+.56, bottom, bottom+.24, True)

    def window(name, x, y, z, height):
        for i in range(5):
            offset = (i-2)*.34
            piece(name+str(i), x-.04, x, y+offset-.11, y+offset+.11,
                  z, z+height-abs(i-2)*.55, True)

    def doorway(name, x, half_width, floor):
        for sign in (-1, 1):
            center = sign*(half_width+.28)
            piece(name+str(sign), x-.5, x+.32, center-.28, center+.28, floor, floor+3.8)
        piece(name+"_Header", x-.5, x+.32, -half_width-.56, half_width+.56, floor+3.8, floor+4.4)
        for i in range(3):
            span = half_width+.35-i*.55
            piece(name+"_Tier"+str(i), x-.42, x+.2, -span, span, floor+4.4+i*.35, floor+4.75+i*.35)

    # Silhouette behind the colonnade. The facade faces the arrival platform.
    for i, (side, height) in enumerate(((7, 6), (10, 8), (13, 14), (16, 9), (19, 6))):
        piece("PrecinctWing"+str(i), 21, 27, side-1.5, side+1.5, -3, height)
        window("WingWindow"+str(i), 21, side, 1.4, height-2.2)
    for i in range(3):
        piece("TowerStep"+str(i), 21.5, 26.5, 11.8+i*.35, 14.2-i*.35, 14+i*.6, 14.6+i*.6)
    piece("PrecinctPlinth", 18.5, 27.5, 5.5, 20.5, -3, -.3, True)
    doorway("LobbyArch", 14, 1.5, 0)
    for side in (-1, 1):
        column("LobbyColumn"+str(side), 12.7, side*4.4, 0, 5.3)
        piece("LobbyTrim"+str(side), -2, 14, side*4.91, side*5, -.6, -.1, True)
    # Portico over the front desk and the first flooded stretch. Keep the wall-run face bare.
    for i, pos in enumerate((19, 24.5, 30, 35.5, 41, 44)):
        column("Portico"+str(i), pos, -3.7, -2.7, 5.6)
    piece("Canopy", 18.5, 44.5, -4.35, 3.9, 5.6, 6.05, True)
    piece("CanopyEdge", 18.5, 44.5, -4.36, -4.32, 5.83, 5.91)
    for i in range(7):
        pos = 30.6 + i*1.9
        for j in range(3):
            height = -.85+j*.57
            piece("DrawerHandle%d_%d" % (i,j), pos, pos+.46, 2.94, 2.99, height, height+.07, True)
    # Cabinet faces and brass-like white pulls on the two existing landing blocks.
    for i, pos in enumerate((34.5, 39.5)):
        piece("LandingDrawer"+str(i), pos-.79, pos+.79, -2.49, -.91, -.49, -.21, True)
        piece("Pull"+str(i), pos-.81, pos-.8, -2.04, -1.36, -.43, -.36)
    doorway("BullpenArch", 44.5, 2.35, 0)
    for i, pos in enumerate((46, 51, 56, 61)):
        column("BullpenColumn"+str(i), pos, 6.35, 0, 5.6)
    piece("BullpenRoof", 44.5, 62.5, -7, 7, 5.6, 6.05, True)
    piece("CaseBoard", 45.5, 51.5, -6.98, -6.94, .8, 3.2, True)
    for i in range(5):
        pos = 46.2 + i*1.04
        piece("CasePage"+str(i), pos, pos+.68, -6.94, -6.92, 1.35, 2.45)
    # Deep reveals and high-contrast stripes read as doors without extra collision.
    for i in range(3):
        pos = 82+i
        piece("Locker"+str(i), pos+.04, pos+.96, -3, -2.98, -1.94, .92, True)
        piece("LockerGrip"+str(i), pos+.2, pos+.8, -2.98, -2.95, -.65, -.58)
    piece("ElevatorDoor", 118, 118.04, -1.6, 1.6, -1, 2, True)
    piece("ElevatorSeam", 117.98, 118, -.026, .026, -1, 2)
    for side in (-1, 1):
        piece("ElevatorPier"+str(side), 117.8, 118.3, side*1.6, side*2.1, -1, 2.5)
        piece("VaultEdge"+str(side), 76.5, 92.5, side*5.94, side*6, -2.55, -2.05, True)
    # Distant blocks break up the horizon. Keep them outside the playable spaces.
    for side in (-1, 1):
        for i, height in enumerate((9, 4, 13, 7, 10, 5, 12, 7, 16, 6, 10, 4)):
            pos = i*10
            piece("Skyline%d_%d" % (side, i), pos, pos+9.8, side*23, side*26, -3, height, True)
    level.view("07_portico", 16, -5.6, 4.6, 18, -9)
    level.view("08_tower", 8, -3, 2.1, 31, 12)
    level.x, level.y, level.z = x, y, z
