"""The Nintendo logo at the start, drawn anew at any size from the DS's own picture of it.

The DS's is 158 by 40 pixels, with 14 shades between the red and the white: each says how much of the pixel the logo covers. Its
parts are simple (a racetrack, straight stems, arches and bowls that are nearly ellipses), so every part is a formula with a few
numbers, which are moved until the shades come out as the DS's.

Places are in pixels from 2 left of and above the racetrack.
"""
import numpy as np


def oval(x, y, cx, cy, a, b, p=2.0):
    return np.abs((x - cx) / a) ** p + np.abs((y - cy) / b) ** p <= 1


def box(x, y, x0, y0, x1, y1):
    return (x >= x0) & (x < x1) & (y >= y0) & (y < y1)


def track(x, y, n):
    """Two half ovals and what is between them; the last number is how wide each is, if that isn't its height."""
    cx0, cx1, cy, r = n[:4]
    return np.hypot((x - np.clip(x, cx0, cx1)) * (r / n[4] if len(n) > 4 else 1), y - cy) <= r


def ring(x, y, n):
    return track(x, y, n[:5]) & ~track(x, y, (*n[:3], n[5], n[6]))


def letter_n(x, y, n):
    left, right, top, bottom = n
    d = .605
    upper = left + 5.63 + d * (y - top)
    inside = box(x, y, left, top, right, bottom)
    space = (x < right - 5.68) & (x > upper) | (x > left + 5.91) & (x < upper - 5.63 + (left + 5.91 - left) - 3.78)
    return inside & ~space


def small_n(x, y, n):
    x = np.where(x > 80, x - SECOND_N, x)
    left, leg0, leg1, top, inner, bottom, cx, cy, a, p, q = n
    stem = box(x, y, left, 18.98, left + 4.95, bottom)
    outer = np.where(y < cy, oval(x, y, cx, cy, np.where(x > cx, leg1 - cx, a), cy - top, p), box(x, y, cx, cy, leg1, bottom))
    mid = (left + 4.95 + leg0) / 2
    hole = np.where(y < inner + 2.6, oval(x, y, mid, inner + 2.6, leg0 - mid, 2.6, q), box(x, y, left + 4.95, inner + 2.6, leg0, bottom))
    return stem | outer & ~hole & (x > left + 4)


def letter_e(x, y, n):
    cx, cy, a, b, p, hx, hy, ha, hb, lx0, lx1, lb, lp = n
    outer = oval(x, y, cx, cy, a, b, p)
    upper = oval(x, y, hx, hy, ha, hb, 2.3) & (y < 24)
    mid = (lx0 + lx1) / 2
    lower = np.where(y < 28, box(x, y, lx0, 26, lx1, 28), oval(x, y, mid, 28, lx1 - mid, lb, lp)) & (y >= 26)
    return outer & ~upper & ~lower & ~box(x, y, mid, 26, 99, 27)


def letter_d(x, y, n):
    left, right, cx, cy, a, b, p, hx, hy, ha, hb, hp = n
    bowl = oval(x, y, cx, cy, a, b, p) & (x < left + 1) & ~(oval(x, y, hx, hy, ha, hb, hp) & (x < left))
    return bowl | box(x, y, left, 13, right, 32)


def letter_o(x, y, n):
    cx, cy, a, b, p, ha, hb, hp = n
    return oval(x, y, cx, cy, a, b, p) & ~oval(x, y, cx, cy, ha, hb, hp)


def registered(x, y):
    """The sign beside it: too small on the DS to measure, so a circle and an R as wide and high as its."""
    r = np.hypot(x - 145, y - 16)
    ring = (r <= 4.0) & (r >= 3.2)
    stem = box(x, y, 143.55, 13.95, 144.35, 18.05)
    bowl = track(x, y, (144.6, 145.35, 15.05, 1.1)) & (x >= 144) & ~(track(x, y, (143, 145.35, 15.05, .42)) & (x >= 144.35))
    leg = box(x, y, 144, 15.8, 148, 18.05) & (np.abs(x - 145.05 - .62 * (y - 16)) <= .46)
    return ring | stem | bowl | leg


# What: (its formula, the numbers to begin with, the columns and rows that it is alone in).
PARTS = (
    (ring, (22, 139.2, 22, 20, 20, 15, 15), (0, 162, 0, 44)),      # (the letters are off by the same whatever the numbers)
    (letter_n, (18.32, 37.68, 13, 32), (16, 40, 11, 34)),
    (lambda x, y, n: box(x, y, *n), (40.77, 13, 46.23, 16.95), (39, 48, 11, 18)),
    (lambda x, y, n: box(x, y, *n), (40.77, 18.98, 46.23, 32), (39, 48, 18, 34)),
    (small_n, (49.05, 59.32, 65.02, 18.75, 21.3, 32, 58.8, 24.6, 6.4, 2.1, 2.1), (48, 66, 17, 34)),
    (lambda x, y, n: box(x, y, n[0], 15, n[1], 32) | box(x, y, n[2], 18, n[3], n[4]), (67.77, 73.23, 64.77, 76.23, 20), (66, 74, 14, 34)),
    (letter_e, (83.25, 25.5, 8.2, 6.95, 2.2, 83.5, 22.5, 2.05, 2.3, 81.34, 85.88, 2.6, 2.1), (77, 92, 20, 34)),
    (letter_d, (121, 126.23, 117.4, 25.5, 6.65, 6.65, 2.2, 119.2, 25.5, 2.5, 4.4, 2.6), (109, 127, 12, 34)),
    (letter_o, (136, 25.5, 7.95, 6.95, 2.2, 2.0, 5.3, 3), (127, 145, 20.0, 34)),
)
SECOND_N = 44                           # to the right of the first: the same letter


def shade(part, n, window, k):
    """How much of each pixel in the window it covers, or, k times as large, of each of those pixels."""
    x0, x1, y0, y1 = (int(v) for v in window)
    fine = 6 if k == 1 else 4
    s = k * fine
    y, x = (np.mgrid[y0 * s:y1 * s, x0 * s:x1 * s] + .5) / s
    on = part(x, y, n).astype(np.float32)
    return on.reshape((y1 - y0) * k, fine, (x1 - x0) * k, fine).mean((1, 3))


def settle(part, n, window, want):
    """The numbers with which it comes out most like the DS's."""
    x0, x1, y0, y1 = (int(v) for v in window)
    want = want[y0:y1, x0:x1]
    error = lambda n: float(((shade(part, n, window, 1) - want) ** 2).sum())
    n, steps = np.array(n, float), np.full(len(n), .3)
    best = error(n)
    while steps.max() > .02:
        moved = False
        for i in range(len(n)):
            for sign in (1, -1):
                m = n.copy()
                m[i] += sign * steps[i]
                e = error(m)
                if e < best:
                    n, best, moved = m, e, True
                    break
        if not moved:
            steps /= 2
    return n, best


def draw(cover, k):
    """cover: how much the DS's covers of each of its pixels, 162 by 44. The same k times as large, and how far it is off."""
    whole, off = np.zeros((cover.shape[0] * k, cover.shape[1] * k), np.float32), 0.0

    def add(part, n, x0, x1, y0, y1):
        at = whole[y0 * k:y1 * k, x0 * k:x1 * k]
        np.maximum(at, shade(part, n, (x0, x1, y0, y1), k), out=at)
    for part, n, window in PARTS:
        n, e = settle(part, n, window, cover)
        off += e if part is not ring else 0
        if part is ring:
            add(part, n, 0, cover.shape[1], 0, cover.shape[0])
            continue
        add(part, n, max(int(window[0]) - 6, 0), int(window[1]) + 6, 11, 34)
        if part is small_n:
            add(part, n, 91, 112, 11, 34)
    add(lambda x, y, n: registered(x, y), None, 140, 150, 11, 21)
    return whole, off
