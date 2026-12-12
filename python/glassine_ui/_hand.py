"""Lines as a hand draws them: the outlines, rules and squiggles of a voice whose `hand` is
"pencil" (spec 001). Pure geometry, the same as src/glassine-ui-hand.c: every line comes back
as closed polygons [(x, y), ...] to fill with the nonzero rule.

A drawn line drifts off the true one and back, gets thicker and thinner with the pressure, is a
little rough at its edges and tapers where the pencil is put down and lifted. All of it comes
from the seed: the same call gives the same line, so nothing moves when it is drawn again."""
import math

_M = 0xffffffff


def _h(s, i):
    """a fixed number in -1..1 for the seed s and the index i"""
    x = ((s & _M) * 0x9E3779B1 + (i & _M) * 0x85EBCA77) & _M
    x ^= x >> 15
    x = (x * 0x2C1B3C6D) & _M
    x ^= x >> 12
    x = (x * 0x297A2D39) & _M
    x ^= x >> 15
    return x / 4294967296.0 * 2 - 1


def _noise(s, t):
    i = math.floor(t)
    f = t - i
    f = f * f * (3 - 2 * f)
    a = _h(s, i)
    return a + (_h(s, i + 1) - a) * f


def stroke(pts, lw, seed, wob=1.0, rough=0.15):
    """the line through pts (a few px apart) as one polygon, lw thick on average"""
    n = len(pts)
    left, right, s = [], [], 0.0
    for i, (x, y) in enumerate(pts):
        a, b = pts[max(0, i - 1)], pts[min(n - 1, i + 1)]
        dx, dy = b[0] - a[0], b[1] - a[1]
        d = math.sqrt(dx * dx + dy * dy) or 1.0
        nx, ny = -dy / d, dx / d
        if i:
            ex, ey = x - pts[i - 1][0], y - pts[i - 1][1]
            s += math.sqrt(ex * ex + ey * ey)
        o = wob * (1.3 * _noise(seed, s / 74) + 0.42 * _noise(seed + 1, s / 23))
        w = lw * (1 + 0.36 * _noise(seed + 3, s / 58) + 0.10 * _noise(seed + 4, s / 13))
        w *= min(1.0, 0.25 + 0.125 * min(i, n - 1 - i))
        le, ri = w / 2 * (1 + rough * _h(seed + 5, i)), w / 2 * (1 + rough * _h(seed + 6, i))
        left.append((x + nx * (o + le), y + ny * (o + le)))
        right.append((x + nx * (o - ri), y + ny * (o - ri)))
    return left + right[::-1]


def _seg(out, x0, y0, x1, y1, step):
    d = math.sqrt((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0))
    k = max(1, int(math.floor(d / step + 0.5)))
    for i in range(k):
        out.append((x0 + (x1 - x0) * i / k, y0 + (y1 - y0) * i / k))


def _arc(out, cx, cy, rx, ry, q, step):
    """a quarter: q 0 top right, 1 bottom right, 2 bottom left, 3 top left, clockwise"""
    k = max(2, int(math.floor((rx + ry) * math.pi / 4 / step + 0.5)))
    for i in range(k):
        a = (q - 1 + i / k) * math.pi / 2
        out.append((cx + rx * math.cos(a), cy + ry * math.sin(a)))


def _loop(x, y, w, h, r, seed, step):
    """once round the box from a point on its top edge, and a little past the start"""
    m = min(w, h) / 2
    c = [min(m, r[i // 2] * (1 + 0.28 * _h(seed + 20, i))) for i in range(8)]    # two radii a corner
    jit = min(1.6, m / 12)
    j = [jit * _h(seed + 30, i) for i in range(9)]
    out = []
    x0 = x + c[0] + min(18.0, w * 0.12)
    if x0 > x + w - c[2]:
        x0 = x + w - c[2]
    _seg(out, x0, y + j[0], x + w - c[2], y + j[1], step)
    _arc(out, x + w - c[2], y + c[3], c[2], c[3], 0, step)
    _seg(out, x + w + j[2], y + c[3], x + w + j[3], y + h - c[5], step)
    _arc(out, x + w - c[4], y + h - c[5], c[4], c[5], 1, step)
    _seg(out, x + w - c[4], y + h + j[4], x + c[6], y + h + j[5], step)
    _arc(out, x + c[6], y + h - c[7], c[6], c[7], 2, step)
    _seg(out, x + j[6], y + h - c[7], x + j[7], y + c[1], step)
    _arc(out, x + c[0], y + c[1], c[0], c[1], 3, step)
    _seg(out, x + c[0], y, min(x0 + 14, x + w * 0.7), y + min(3.4, m / 5) + j[8], step)
    return out


def outline(x, y, w, h, r, lw, seed, step=2.0):
    """a box drawn round with the pencil, lw inside its edge: r = [tl, tr, br, bl]. One pass, and a
    lighter second one where there is room for it"""
    i = lw / 2 + 0.2
    x, y, w, h = x + i, y + i, w - 2 * i, h - 2 * i
    if w <= 2 or h <= 2:
        return []
    r = [max(0.0, v - i) for v in r]
    wob = 1.35 * min(1.0, min(w, h) / 40)
    out = [stroke(_loop(x, y, w, h, r, seed, step), lw, seed, wob)]
    if min(w, h) >= 22:
        out.append(stroke(_loop(x + 1.1, y + 0.9, w - 1.8, h - 1.3, r, seed + 77, step), lw * 0.6, seed + 77, 1.3 * wob))
    return out


def line(x, y, w, lw, seed, step=2.0):
    """a straight line drawn without a ruler, its middle at y"""
    pts = []
    _seg(pts, x, y + 0.5 * _h(seed + 30, 0), x + w, y + 0.5 * _h(seed + 30, 1), step)
    pts.append((x + w, y + 0.5 * _h(seed + 30, 1)))
    return [stroke(pts, lw, seed, 0.6)]


def squiggle(x, y, w, lw, seed, amp=0, length=0):
    """a squiggle around y: no two waves are the same length or height. amp and length: a wave's, on
    average (0: 1.8 and 10.5 x lw)"""
    amp, length = amp or 1.8 * lw, length or 10.5 * lw
    p, at, i, up = [(x, y)], x, 0, 1
    while at < x + w:
        half = length / 2 * (1 + 0.34 * _h(seed + 9, i) + 0.16 * _noise(seed + 12, i / 5.0))
        if at + 1.5 * half > x + w:                  # the last one ends at the end
            half = x + w - at
        a = amp * (1 + 0.38 * _h(seed + 10, i) + 0.25 * _noise(seed + 13, i / 4.0))
        base = 0.43 * amp * _noise(seed + 11, (at - x) / 120)
        p.append((at + half * (0.5 + 0.10 * _h(seed + 14, i)), y + base - up * a))
        at += half
        i += 1
        up = -up
    p.append((x + w, y))
    out, n = [], len(p)
    for k in range(n - 1):
        a, b, c, d = p[max(0, k - 1)], p[k], p[k + 1], p[min(n - 1, k + 2)]
        ex, ey = c[0] - b[0], c[1] - b[1]
        m = max(3, int(math.floor(math.sqrt(ex * ex + ey * ey) / 1.8 + 0.5)))
        c1, c2 = b[0] + (c[0] - a[0]) * 0.24, c[0] - (d[0] - b[0]) * 0.24
        for j in range(m):
            u = j / m
            v = 1 - u
            f = (v * v * v, 3 * v * v * u, 3 * v * u * u, u * u * u)
            out.append((f[0] * b[0] + f[1] * c1 + f[2] * c2 + f[3] * c[0], (f[0] + f[1]) * b[1] + (f[2] + f[3]) * c[1]))
    out.append(p[-1])
    return [stroke(out, lw, seed, 0.2)]


def seed(x, w, h):
    """the seed of a box or a rule: its size and its place across, so neighbours differ, and a list that
    scrolls up and down keeps its lines"""
    return (int(math.floor(x + 0.5)) * 31 + int(math.floor(w + 0.5)) * 7 + int(math.floor(h + 0.5)) * 13) & _M
