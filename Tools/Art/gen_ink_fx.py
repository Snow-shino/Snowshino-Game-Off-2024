# Generates the ground-slam ink textures (Taylor, 2026-12-05: "ink splotch explosions, stylized, almost vector art").
# Each PNG is a grayscale signed distance field: 0.5 = the shape's edge, brighter = inside. The material
# M_FX_Ink thresholds it, so edges stay crisp at any size (vector look) and the shape can grow/shrink/dry
# by moving the threshold. Run: python3 Tools/Art/gen_ink_fx.py  (numpy, scipy, Pillow)
import math
import os
import random

import numpy as np
from PIL import Image
from scipy.ndimage import distance_transform_edt, zoom

OUT = os.path.join(os.path.dirname(__file__), "..", "..", "AssetArtwork", "FX", "InkSlam")
N = 1024          # work size
SIZE = 512        # output size
SPREAD = 40.0     # px (at work size) from edge to full white/black


def grid():
    y, x = np.mgrid[0:N, 0:N].astype(np.float32)
    return (x - N / 2) / (N / 2), (y - N / 2) / (N / 2)  # -1..1


def sdf_png(mask, name):
    inside = distance_transform_edt(mask)
    outside = distance_transform_edt(~mask)
    d = inside - outside
    a = np.clip(0.5 + d / (2 * SPREAD), 0, 1)
    a = zoom(a, SIZE / N, order=1)
    Image.fromarray((a * 255).astype(np.uint8), "L").save(os.path.join(OUT, name + ".png"))
    print("wrote", name)


def blob(x, y, cx, cy, r, rng, wobble=0.18, lobes=(3, 5, 9)):
    """Round-ish ink blob with a wobbly edge."""
    dx, dy = x - cx, y - cy
    ang = np.arctan2(dy, dx)
    rr = np.sqrt(dx * dx + dy * dy)
    edge = r * (1 + sum(wobble / (i + 1) * np.sin(k * ang + rng.uniform(0, 6.28)) for i, k in enumerate(lobes)))
    return rr < edge


def capsule(x, y, ax, ay, bx, by, ra, rb):
    """Tapered stroke from (ax,ay) radius ra to (bx,by) radius rb."""
    px, py = x - ax, y - ay
    vx, vy = bx - ax, by - ay
    t = np.clip((px * vx + py * vy) / (vx * vx + vy * vy), 0, 1)
    qx, qy = px - vx * t, py - vy * t
    return np.sqrt(qx * qx + qy * qy) < (ra + (rb - ra) * t)


def splat(seed, arms, core=0.36, satellites=10):
    rng = np.random.default_rng(seed)
    x, y = grid()
    m = blob(x, y, 0, 0, core, rng, wobble=0.22)
    for i in range(arms):
        a = (i + rng.uniform(-0.3, 0.3)) * 2 * math.pi / arms
        length = rng.uniform(0.55, 0.88)
        ex, ey = math.cos(a) * length, math.sin(a) * length
        m |= capsule(x, y, 0, 0, ex, ey, rng.uniform(0.07, 0.12), rng.uniform(0.015, 0.03))
        m |= blob(x, y, ex, ey, rng.uniform(0.035, 0.07), rng, wobble=0.1)
    for _ in range(satellites):
        a = rng.uniform(0, 2 * math.pi)
        d = rng.uniform(core + 0.12, 0.9)
        m |= blob(x, y, math.cos(a) * d, math.sin(a) * d, rng.uniform(0.012, 0.045), rng, wobble=0.08)
    return m


def ring():
    rng = np.random.default_rng(7)
    x, y = grid()
    r = np.sqrt(x * x + y * y)
    ang = np.arctan2(y, x)
    # Brushy ring: radius and width wobble a little, plus ink drips flicking outward.
    R = 0.8 + 0.012 * np.sin(5 * ang + 1.3) + 0.008 * np.sin(11 * ang)
    W = 0.075 + 0.02 * np.sin(3 * ang + 0.4) + 0.01 * np.sin(13 * ang + 2.0)
    m = np.abs(r - R) < W
    for i in range(14):
        a = i * 2 * math.pi / 14 + rng.uniform(-0.15, 0.15)
        r0, r1 = 0.82, 0.82 + rng.uniform(0.05, 0.13)
        m |= capsule(x, y, math.cos(a) * r0, math.sin(a) * r0, math.cos(a) * r1, math.sin(a) * r1, 0.03, 0.012)
        m |= blob(x, y, math.cos(a) * r1, math.sin(a) * r1, rng.uniform(0.012, 0.022), rng, wobble=0.05)
    m &= r < 0.98
    return m


def droplet():
    """Flying ink drop: a fat wobbly blob with a couple of tiny satellites (reads at any rotation)."""
    rng = np.random.default_rng(3)
    x, y = grid()
    m = blob(x, y, 0, 0, 0.62, rng, wobble=0.12, lobes=(2, 3, 5))
    m |= blob(x, y, 0.72, -0.5, 0.14, rng, wobble=0.05)
    m |= blob(x, y, -0.6, 0.66, 0.1, rng, wobble=0.05)
    return m


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    sdf_png(splat(11, 7), "T_FX_InkSplat_01")
    sdf_png(splat(23, 5, core=0.42), "T_FX_InkSplat_02")
    sdf_png(splat(37, 9, core=0.3, satellites=16), "T_FX_InkSplat_03")
    sdf_png(splat(51, 4, core=0.46, satellites=6), "T_FX_InkSplat_04")
    sdf_png(ring(), "T_FX_InkRing")
    sdf_png(droplet(), "T_FX_InkDrop")
