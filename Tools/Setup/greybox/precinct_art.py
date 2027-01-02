"""Art-only pieces for Roll Call. Metres in the precinct world frame."""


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
            piece("DrawerHandle%d_%d" % (i,j), pos, pos+.46, 1.64, 1.69, height, height+.07, True)
    # Cabinet faces and brass-like white pulls on the two existing landing blocks.
    for i, pos in enumerate((34.5, 39.5)):
        piece("LandingDrawer"+str(i), pos-.99, pos+.99, -2.79, -.41, -.49, -.21, True)
        piece("Pull"+str(i), pos-1.01, pos-1, -1.94, -1.26, -.43, -.36)
    doorway("BullpenArch", 44.5, 3.2, 0)
    for i, pos in enumerate((46, 51, 56, 61, 66)):
        column("BullpenColumn"+str(i), pos, 6.35, 0, 5.6)
    piece("BullpenRoof", 44.5, 68.5, -7, 7, 5.6, 6.05, True)
    piece("CaseBoard", 45.5, 51.5, -6.98, -6.94, .8, 3.2, True)
    for i in range(5):
        pos = 46.2 + i*1.04
        piece("CasePage"+str(i), pos, pos+.68, -6.94, -6.92, 1.35, 2.45)
    # The gallery's light fascia and the left walk identify the two lines.
    piece("GalleryLip", 52.49, 52.5, -1.7, 1.7, 1.9, 2.4, True)
    piece("WalkTrim", 50.5, 57.5, -3.04, -3, -.5, -.05, True)
    for pos in (51, 54, 57):
        column("WalkColumn"+str(pos), pos, -6.35, 0, 5.6)
    # The dark outside wall and tapered trim lead the eye around the left turn.
    level.x = 86.5
    level.turn(45)
    piece("TurnPanel", -4.2, 4.2, -5.65, -5.63, 0, 4.5, True)
    for i in range(3):
        z0 = .4 + i * 1.25
        piece("TurnStripe"+str(i), -4.2, 4.2, -5.62, -5.6, z0, z0+.08)
    level.turn(-45)
    level.x = 0
    for side in (-1, 1):
        column("VaultPier"+str(side), 86.5+side*5.3, 4, -2, 5)
        piece("VaultTrim"+str(side), 86.5+side*4.6, 86.5+side*4.85, 3, 8, .01, .03, True)
        piece("VaultReveal"+str(side), 86.5+side*5.65, 86.5+side*6, 4, 19, -2, 4, True)
        piece("VaultEdge"+str(side), 86.5+side*5.94, 86.5+side*6, 3, 19, -2.55, -2.05, True)
    piece("VaultHeader", 80.5, 92.5, 3, 3.5, 5, 5.5, True)
    piece("VaultLintel", 81.5, 91.5, 3, 3.5, 4.8, 5)
    piece("VaultStep", 80.5, 92.5, 7.78, 8, .01, .03, True)
    for i in range(5):
        pos = 81.5 + i * 2.4
        piece("VaultBand"+str(i), pos, pos+.6, 3, 3.5, 5.1, 5.4)
    for i in range(3):
        pos = 9+i
        piece("Locker"+str(i), 83.5, 83.52, pos+.04, pos+.96, -1.94, .92, True)
        piece("LockerGrip"+str(i), 83.52, 83.55, pos+.2, pos+.8, -.65, -.58)
    for side in (-1, 1):
        x_side = 86.5+side*1.8
        piece("ElevatorPier"+str(side), x_side-.2, x_side+.2, 42.6, 43, -2, 2)
    piece("ElevatorDoor", 84.9, 88.1, 42.95, 43, -2, 1.5, True)
    piece("ElevatorSeam", 86.47, 86.53, 42.92, 42.95, -2, 1.5)
    piece("ElevatorHeader", 84.5, 88.5, 42.6, 43, 1.5, 2)
    for side in (-1, 1):
        for i, height in enumerate((9, 4, 13, 7, 10, 5, 12, 7, 16, 6, 10, 4)):
            if side > 0 and 7 <= i <= 9:
                continue
            pos = i*10
            piece("Skyline%d_%d" % (side, i), pos, pos+9.8, side*23, side*26, -3, height, True)
    level.view("07_portico", 16, -5.6, 4.6, 18, -9)
    level.view("08_tower", 8, -3, 2.1, 31, 12)
    level.x, level.y, level.z = x, y, z
