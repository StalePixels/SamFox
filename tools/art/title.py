#!/usr/bin/env python3
"""Draws the title picture, art/fox/0.png: Sam, as on the box of a game of 1986."""
import numpy as np

from studio import (H, IX, M, P, S, T, W, X, Y, backdrop, badge, blur, body, dim, ears, glint, hat, head, paw_fan,
                    paw_lapel, pixels, poly, put, rail, save, scarf, spline, stack, start, table, tail)


# ---- letters ------------------------------------------------------------

def flare(a, b, w, f=.35, n=14):
    """A straight stroke that is wider at both ends."""
    a, b = np.array(a, float), np.array(b, float)
    g = (b - a) / np.hypot(*(b - a))
    nrm = np.array([-g[1], g[0]])
    t = np.linspace(0, 1, n)
    r = w * (1 + f * abs(2 * t - 1) ** 3.2) / 2
    return [tuple(a + (b - a) * q + nrm * k) for q, k in zip(t, r)] + [tuple(a + (b - a) * q - nrm * k) for q, k in zip(t[::-1], r[::-1])]


def stroke(pts, ws, n=60):
    p = spline(pts, n // (len(pts) - 1), closed=False)
    r = np.interp(np.linspace(0, 1, len(p)), np.linspace(0, 1, len(ws)), ws) / 2
    g = np.gradient(p, axis=0)
    ln = np.hypot(g[:, 0], g[:, 1])
    nx, ny = -g[:, 1] / ln * r, g[:, 0] / ln * r
    return [(x + a, y + b) for (x, y), a, b in zip(p, nx, ny)] + [(x - a, y - b) for (x, y), a, b in zip(p[::-1], nx[::-1], ny[::-1])]


def ring(x, y, rx, ry, p=2.4, n=70):
    a = np.linspace(0, 2 * np.pi, n, endpoint=False)
    f = lambda q: np.sign(q) * abs(q) ** (2 / p)
    return [(x + rx * f(np.cos(t)), y + ry * f(np.sin(t))) for t in a]


def glyph(ch):
    """A letter 100 high, 60 or so wide: what to fill, what to cut, its width."""
    B, N = 23, 13       # thick and thin
    if ch == 'S':
        return [stroke([(52, 24), (46, 11), (29, 6), (13, 17), (15, 36), (31, 49), (46, 62), (47, 82), (31, 94), (13, 90), (6, 75)],
                       [9, 11, 13, 19, 24, 25, 24, 19, 13, 11, 9]), [(47, 4), (55, 0), (57, 31), (50, 31), (44, 20)], [(11, 96), (3, 100), (1, 68), (8, 68), (14, 80)]], [], 58
    if ch == 'A':
        return [flare((11, 100), (32, 2), N, .7), flare((58, 100), (36, 0), B, .3), [(16, 64), (52, 64), (52, 75), (14, 75)], [(24, 0), (44, 0), (44, 9), (24, 9)]], [], 70
    if ch == 'M':
        return [flare((10, 0), (10, 100), N, .7), flare((68, 0), (68, 100), B, .3), flare((14, 0), (37, 82), B - 2, .15), flare((64, 0), (38, 82), N, .3)], [], 82
    if ch == 'F':
        return [flare((14, 0), (14, 100), B, .35), [(8, 0), (55, 0), (57, 30), (50, 30), (43, 13), (8, 13)], [(20, 43), (38, 43), (42, 33), (47, 33), (47, 64), (42, 64), (38, 55), (20, 55)]], [], 58
    if ch == 'O':
        return [ring(33, 50, 33, 52)], [ring(33, 50, 12, 38, 2.2)], 66
    if ch == 'X':
        return [flare((12, 0), (54, 100), B, .3), flare((54, 0), (11, 100), N, .75)], [], 66
    if ch == 'T':
        return [flare((29, 4), (29, 100), B, .35), [(1, 0), (57, 0), (58, 31), (51, 31), (46, 13), (12, 13), (7, 31), (0, 31)]], [], 58
    if ch == 'R':
        return [flare((14, 0), (14, 100), B, .35), ring(30, 27, 29, 28), flare((34, 48), (56, 100), B - 2, .3)], [ring(33, 27, 8, 15, 2.2)], 66
    if ch == 'P':
        return [flare((14, 0), (14, 100), B, .35), ring(31, 29, 28, 30)], [ring(33, 29, 8, 17, 2.2)], 60
    if ch == 'I':
        return [flare((14, 0), (14, 100), B, .45)], [], 28
    if ch == 'K':
        return [flare((14, 0), (14, 100), B, .35), flare((54, 0), (20, 56), N, .7), flare((27, 40), (56, 100), B - 1, .3)], [], 66
    if ch == 'E':
        return [flare((14, 0), (14, 100), B, .35), [(8, 0), (53, 0), (55, 28), (48, 28), (42, 13), (8, 13)], [(8, 100), (54, 100), (57, 70), (50, 70), (43, 87), (8, 87)],
                [(20, 43), (36, 43), (40, 34), (45, 34), (45, 65), (40, 65), (36, 56), (20, 56)]], [], 58
    raise KeyError(ch)


def letters(text, place, gap):
    """The points where the letters are. place(x, y) takes 0 to 1 across, 0 to 1 down."""
    glyphs = [glyph(c) for c in text]
    wide = sum(g[2] for g in glyphs) + gap * (len(text) - 1)
    out = np.zeros((H * S, W * S), bool)
    x = 0
    for fill, cut, w in glyphs:
        go = lambda pts: [place((x + a) / wide, b / 100) for a, b in pts]
        m = poly(*[go(f) for f in fill])
        if cut:
            m &= ~poly(*[go(f) for f in cut])
        if fill and cut and len(fill) > 1:      # a stem stays whole beside a hole
            m |= poly(go(fill[0]))
        out |= m
        x += w + gap
    return out


def depth(m):
    """How far each point is from the edge, in pixels."""
    d = np.zeros(m.shape)
    a = m.copy()
    k = 0
    while a.any():
        k += 1
        d += a
        b = a.copy()
        b[1:] &= a[:-1]
        b[:-1] &= a[1:]
        b[:, 1:] &= a[:, :-1]
        b[:, :-1] &= a[:, 1:]
        if k % 5 in (1, 3):         # some steps with corners: close to round
            b[1:, 1:] &= a[:-1, :-1]
            b[:-1, :-1] &= a[1:, 1:]
            b[1:, :-1] &= a[:-1, 1:]
            b[:-1, 1:] &= a[1:, :-1]
        a = b
    return d / S


def grow(m, r):
    return blur(m, r * .55) > .04 if r > 1 else blur(m, r * .6) > .06


def cut(m, y0, y1, solid, name, chrome):
    """Metal letters: a cut edge, a face that mirrors a sky, and a thick side."""
    thick = m.copy()
    for k in range(1, int(solid * S) + 1):
        a = np.zeros_like(m)
        dx = int(k * .5)
        a[k:, dx:] = m[:-k, :m.shape[1] - dx]
        thick |= a
    M0 = grow(thick, 1.3)
    T[:] += blur(M0, 5) * .16 * (M == IX['sky'])        # its neon glow
    put(M0, 'line', 0., 0, .3, 3, (1, 2))
    put(thick, 'side', .86 - .8 * np.clip((Y - y0) / (y1 - y0 + solid), 0, 1))
    put(blur(m, .5) > .12, 'line', 0.)
    d = blur(depth(m), .3)
    gy, gx = np.gradient(d, 1 / S)
    face = np.clip(gx * .55 + gy * .83, -1, 1)      # above and to the left is light
    q = np.clip((Y - y0) / (y1 - y0), 0, .999)
    rim = m & (d < 1.25)
    if chrome:
        wave = q + .035 * np.sin(X * .16)
        put(m, name, np.where(wave < .52, wave / .52 * .5, .5 + np.clip((wave - .52) / .46, 0, .999) * .5))
        put(rim & (face > .2), name, .47)
        put(rim & (face <= .2), name, .02 + .3 * q)
    else:
        put(m, name, .92 - .85 * q)
        put(rim & (face > .2), name, .97)
        dim(rim & (face <= .2), -.12)


def logo():
    k = lambda x: abs((x - 126) / 124) ** 1.5       # the letters are taller at both sides
    top, low = lambda x: 6 - 2 * k(x), lambda x: 43 + 9 * k(x)
    def place(a, b):
        return lambda u, v: (a + (b - a) * u, top(a + (b - a) * u) + v * (low(a + (b - a) * u) - top(a + (b - a) * u)))
    for text, a, b in (('SAM', 4, 79), ('FOX', 176, 249)):
        cut(letters(text, place(a, b), 5), 5, 51, 4, 'chrome', True)


def under():
    y0, y1 = 159, 175
    for text, a, b in (('STRIP', 50, 118), ('POKER', 130, 209)):
        cut(letters(text, lambda u, v: (a + (b - a) * u, y0 + v * (y1 - y0)), 9), y0, y1, 2, 'sun', False)


def main():
    start()
    backdrop()
    logo()
    tail()
    body()
    ears()
    scarf()
    head()
    hat()
    table()
    paw_fan()
    paw_lapel()
    stack(18, 173, 4, 'red', (0, .7, -.5, .4))
    stack(37, 176, 2, 'blue', (0, .6))
    stack(236, 175, 5, 'green', (0, -.6, .4))
    under()
    rail()
    a = pixels()
    badge(a, 151, 125)
    for x, y in ((-10, 37), (-15, 39), (-14, 34.5), (10, 37), (15, 39), (14, 34.5)):
        x, y = P((x, y))[0]
        a[int(y), int(x)] = (3, 2, 4)       # where the whiskers grow
    x, y = P((-12, 50))[0]
    for x, y, r in ((int(x), int(y), 3), (152, 126, 4), (13, 10, 6), (242, 9, 6)):
        glint(a, x, y, r)
    save([a], ['0'])


if __name__ == '__main__':
    main()
