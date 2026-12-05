# Generates the menu hover blood splatter as SVG (vector source) - flat cartoon style.
import math, random, sys
random.seed(int(sys.argv[1]) if len(sys.argv) > 1 else 7)
W, H = 1024, 160
RED, HI, DARK = "#C8101E", "#E83A3F", "#8E0A14"

def catmull(pts):
    # closed Catmull-Rom -> cubic bezier path
    n = len(pts); d = "M %.1f %.1f " % pts[0]
    for i in range(n):
        p0, p1, p2, p3 = pts[i-1], pts[i], pts[(i+1)%n], pts[(i+2)%n]
        c1 = (p1[0]+(p2[0]-p0[0])/6, p1[1]+(p2[1]-p0[1])/6)
        c2 = (p2[0]-(p3[0]-p1[0])/6, p2[1]-(p3[1]-p1[1])/6)
        d += "C %.1f %.1f %.1f %.1f %.1f %.1f " % (c1+c2+p2)
    return d + "Z"

# main body: left side bleeds off; right edge ragged with tendrils
edge = []  # (x,y) top->bottom along right edge
y = -30
while y < H + 30:
    base = 500 + 28*math.sin(y*0.05) + random.uniform(-18, 18)
    edge.append((base, y))
    y += random.uniform(14, 24)
pts = [(-40, -40)]
tendrils = []
for i, (x, y) in enumerate(edge):
    pts.append((x, y))
    if 0 < y < H and random.random() < 0.45 and i % 2 == 1:
        L = random.uniform(40, 110); ang = random.uniform(-0.35, 0.35)
        w = random.uniform(5, 9)
        tx, ty = x + L*math.cos(ang), y + L*math.sin(ang)
        # narrow neck out to the tip, then back
        pts.append((x + L*0.45*math.cos(ang), y + L*0.45*math.sin(ang) - w))
        pts.append((tx, ty - w*0.6)); pts.append((tx + 4, ty)); pts.append((tx, ty + w*0.6))
        pts.append((x + L*0.45*math.cos(ang), y + L*0.45*math.sin(ang) + w))
        tendrils.append((tx + 2, ty, w*1.7))
pts.append((-40, H + 40))
body = catmull(pts)

shapes = ['<path d="%s" fill="%s"/>' % (body, RED)]
for tx, ty, r in tendrils:  # ball at each tendril tip
    shapes.append('<circle cx="%.1f" cy="%.1f" r="%.1f" fill="%s"/>' % (tx, ty, r, RED))
# flying droplets, shrinking to the right
x = 590
for k in range(9):
    x += random.uniform(16, 34); yy = random.uniform(18, H - 18); r = max(2.5, 13 - k*1.3 + random.uniform(-2, 2))
    if r > 7 and random.random() < 0.6:  # elongated drop
        shapes.append('<ellipse cx="%.1f" cy="%.1f" rx="%.1f" ry="%.1f" fill="%s" transform="rotate(%.0f %.1f %.1f)"/>' % (x, yy, r*1.5, r*0.8, RED, random.uniform(-20, 20), x, yy))
    else:
        shapes.append('<circle cx="%.1f" cy="%.1f" r="%.1f" fill="%s"/>' % (x, yy, r, RED))
# cartoon shine: small light crescents on the tendril balls and the biggest drops
for tx, ty, r in tendrils:
    if r > 10:
        shapes.append('<ellipse cx="%.1f" cy="%.1f" rx="%.1f" ry="%.1f" fill="%s"/>' % (tx - r*0.3, ty - r*0.35, r*0.35, r*0.2, HI))
# a few long glossy streaks inside the body, swept left to right like the hit came from the left
for _ in range(3):
    cy = random.uniform(25, H - 25); x0 = random.uniform(150, 300); L = random.uniform(90, 170); t = random.uniform(4, 7)
    shapes.append('<path d="M %.1f %.1f q %.1f %.1f %.1f 0 q %.1f %.1f %.1f 0 z" fill="%s"/>' % (x0, cy, L/2, -t, L, -L/2, t*0.4, -L, HI))
svg = ('<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 %d %d">\n'
       '<!-- Noir Runner menu hover splatter. Redraw freely: keep 1024x160, transparent background, splatter from the left edge. -->\n'
       % (W, H, W, H) + "\n".join(shapes) + "\n</svg>\n")
open(sys.argv[2] if len(sys.argv) > 2 else "splatter.svg", "w").write(svg)
