"""Last Ferry. Non-colliding scenery for the First Night waterfront, in metres."""
from math import atan, cos, degrees, sin


def dress(level):
    # Geometry below uses absolute coordinates. Restore the layout cursor afterwards.
    cursor = level.x, level.y, level.z, level.heading
    level.x = level.y = level.z = level.heading = 0.0

    def piece(label, x, y, z, width, depth, height, ink=True, yaw=0, disc=False, backdrop=False):
        name = level._name("Ferry_" + label)
        b = level.box(x-width/2, x+width/2, y-depth/2, y+depth/2,
                      z-height/2, z+height/2, "art", name)
        b.update(ink=ink, yaw=yaw, disc=disc, backdrop=backdrop)

    # Keep the water below the openings. The rest of the map retains VoidHaze.
    level.box(-14, 50, -44, 52, -1.65, -1.55, "water", "Ferry_Harbour")
    piece("Sky", 154, 0, 38, .3, 370, 88, backdrop=True)
    piece("Moon", 148, 52, 28, .5, 48, 48, False, disc=True, backdrop=True)
    for i, h in enumerate((9, 12, 17, 13, 24, 19, 27, 20, 25, 16, 12)):
        y = 15 + i * 5
        piece("Skyline", 90, y, h/2-2, 5, 5.1, h, backdrop=True)
        if i % 2 == 0:
            piece("Setback", 90, y, h-1, 3, 3, 2, backdrop=True)
        if i in (2, 4, 6, 8):
            piece("Aerial", 90, y, h+1.5, .16, .16, 3, backdrop=True)
            piece("LitWindow", 87.4, y-1, h-5, .15, .45, 1, False, backdrop=True)

    # Stepped Customs House frames the slide entry. The opening remains six metres wide.
    for side in (-1, 1):
        for i in range(5):
            y = side * (3.96 + i * 1.2)
            h = 13 - i * 1.75
            x = 43 + i * .68
            piece("Wing", x, y, h/2-1, 5, 1.21, h+2)
            piece("Coping", x, y, h+.06, 5.1, 1.25, .12, False)
            piece("Fin", x-2.55, y, h/2, .12, .12, h, False)
        piece("Jamb", 39, side*3.16, 3, .6, .3, 6)
        piece("Inlay", 38.66, side*3.16, 3, .1, .06, 6, False)
    piece("Lintel", 39, 0, 6, .6, 6.62, .45)
    for i in range(5):
        piece("Belfry", 44, 0, 9+i, 6-i*.85, 6.7-i*1.12, 5+i*.5)
    for i in range(-4, 5):
        piece("Flute", 40.96, i*.68, 8.5, .09, .11, 4-.17*abs(i), False)
    piece("Spire", 44, 0, 18, .35, .35, 5, False)
    for i, size in enumerate((4.8, 4.54, 4.1)):
        piece("Clock", 40.74-i*.16, 0, 12, .14, size, size, i == 1, disc=True)
    for sign in (-1, 1):
        piece("Tick", 40.28, sign*1.8, 12, .09, .37, .14)
        piece("Tick", 40.28, 0, 12+sign*1.8, .09, .14, .37)
    piece("Minute", 40.28, 0, 12.71, .09, .16, 1.5)
    piece("Hour", 40.28, -.54, 12, .09, 1.16, .16)
    piece("Hub", 40.19, 0, 12, .09, .38, .38, disc=True)

    # A continuous black hull, two lit cabin decks and a striped funnel.
    piece("Hull", 30, 12, -.84, 4, 10, 1.52)
    for i in range(2):
        z = .5 + i*1.24
        piece("Cabin", 30, 12, z, 3.5-i*.6, 8-i*2.5, 1.2, False)
        piece("Roof", 30, 12, z+.62, 3.8-i*.6, 8.6-i*2.5, .16)
        for j in range(-5+2*i, 6-2*i):
            piece("Window", 28.2+i*.3, 12+j*.65, z+.04, .13, .5, .54)
    piece("Funnel", 30, 12, 3.3, 1.32, 1.35, 1.96)
    piece("Band", 30, 12, 3.77, 1.34, 1.38, .18, False)
    piece("Mast", 30, 14, 4, .1, .1, 4)

    # The elevated line bends alongside the straight jumps, never over the lane.
    for i in range(9):
        x = 5 + i*5
        y = -7 - .008*(x-25)**2
        angle = atan(-.016*(x-25))

        def rail(label, u, v, z, width, depth, height, ink=True):
            piece(label, x+u*cos(angle)-v*sin(angle), y+v*cos(angle)+u*sin(angle),
                  z, width, depth, height, ink, degrees(angle))

        rail("Pier", 0, 0, 1.9, 1.38, 1.38, 7, False)
        rail("Foot", 0, 0, -.94, 1.56, 1.56, 1.14)
        rail("Capital", 0, 0, 5, 2.15, 2.15, .68)
        rail("Railway", 0, 0, 5.96, 5.4, 3.8, 1.25)
        rail("RailTrim", 0, 0, 6.64, 5.4, 3.9, .12, False)
        if 2 <= i <= 6:
            rail("Car", 0, 0, 8.14, 4.89, 2.65, 2.56)
            rail("Stripe", 0, 1.34, 7.45, 4.86, .06, .08, False)
            for j in range(-2, 3):
                rail("CarWindow", j*.86, 1.34, 8.46, .68, .06, .84, False)

    # Anchor edge graphics to the real floor and beam bounds.
    for b in list(level.boxes):
        x, y, z = b["center"]
        w, d, h = b["size"]
        if b["name"] in ("Jump_Step1", "Jump_Step2", "Ferry_Catch"):
            piece("Reveal", x-w/2-.03, y, z-h*.15, .06, d, h*.7)
        if b["name"] in ("Arrival", "Jump_Step1"):
            piece("Takeoff", x+w/2-.12, y, z+h/2+.01, .2, d, .02)
        if b["name"] in ("SlideBeam1", "SlideBeam2"):
            for i in range(-2, 3):
                piece("Shutter", x-w/2-.04, y+i*d/6, z-h/2+.14, .08, .54, .18, False)

    # Continue the quay beyond the customs house. Leave the red traversal walls
    # and the finish clear against the window lights.
    for side in (-1, 1):
        for i in range(7):
            x = 55 + i * 8
            height = (7, 14, 9, 17, 11, 8, 15)[i]
            y = side * (14 + i % 3 * 3)
            piece("Wharf", x, y, height/2-6, 6, 5, height+6, backdrop=True)
            piece("Roofline", x, y, height-3, 6.1, 5.1, .1, False, backdrop=True)
            for k in range(3):
                piece("Window", x-3.06, y+k-1, height-4, .12, .36, 1.2, False, backdrop=True)
        piece("ExitPier", 104, side*3.2, 3, 1, 1.5, 8)
        piece("ExitTrim", 103.46, side*2.6, 3.4, .1, .1, 5, False)
    piece("ExitArch", 104, 0, 6, 1, 6.6, 1.4)
    piece("ExitDial", 103.4, 0, 6, .24, 1.1, 1.1, False, disc=True)
    level.x, level.y, level.z, level.heading = cursor
