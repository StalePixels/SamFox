#!/usr/bin/env python3
"""Draws the six scenes, art/fox/1.png to 6.png: Sam loses his clothes.

They share one palette, so a run always draws all six, each in its own process."""
from multiprocessing import Pool

import numpy as np

import studio as st
from studio import (H, IX, P, W, at, badge, body, bump, card, curve, dim, ears, fingers, folds, glint, halo, hat,
                    head, light, limb, oval, paw_fan, pixels, place_head, poly, puff, put, rail, save, sleeve, stack,
                    start, table, tail, tufts)

SAM = 16        # how far Sam is to the right of his place in the title


# ---- the studio ---------------------------------------------------------

def cloth(name, x, y, motif=None, big=1.):
    """A painted backdrop in one colour, with a soft lamp behind Sam."""
    d = np.hypot((st.X - x) / 1.12, (st.Y - y) / .92) / big
    t = .1 + .8 * np.exp(-(d / 76) ** 2) + .1 * np.exp(-d / 120)
    if motif:
        t += motif(d)
    put(np.ones((H * st.S, W * st.S), bool), name, t + st.WEAVE * .035)


def rays(x, y):
    a = np.arctan2(st.Y - y, st.X - x)
    return lambda d: .05 * np.clip(np.cos(a * 22 + .6) * 3, -1, 1) * np.clip((d - 40) / 40, 0, 1)


def satin(d):
    """Folds that hang down."""
    w = st.X + 5 * np.sin(st.Y / 31) + st.Y * .16
    return .065 * np.sin(w / 6.1) + .035 * np.sin(w / 2.9 + 1)


def bars(d):
    """The shadow of a window blind, across a corner."""
    k = (st.Y + st.X * .32) % 17
    return np.where(k < 9, .055, -.035) * np.clip((d - 22) / 40, 0, 1)


def stripes(d):
    """Three wide sprayed stripes."""
    k = st.X * .72 - st.Y + 6
    return sum(.12 * np.clip(3 - abs(k - c) / 3, 0, 1) for c in (-70, -44, -18)) * np.clip((d - 30) / 30, 0, 1)


def rings(d):
    return .05 * np.clip(np.sin(d / 5.2) * 3, -1, 1) * np.clip((d - 34) / 30, 0, 1)


# ---- the hatstand and what hangs on it -----------------------------------

def stand(foot=172, top=20):
    def bar(path, wide):
        m, h, s, q = limb(path, wide)
        t, e = light(h * 1.6, .95, .1, .3, base=.14)
        put(m, 'gold', t * .86, e, .2, 2)
    bar([(30, top), (30, foot)], 1.7)
    for y, r in ((36, 17), (62, 20)):
        for d in (-1, 1):
            bar([(30, y + 6), (30 + d * r * .6, y + 5), (30 + d * r, y - 3)], [1.4, 1.3, 1.1])
            put(oval(30 + d * r, y - 4, 2, 2), 'gold', .74 - .1 * (st.X - 30 - d * r))
    put(oval(30, top - 2, 3.4, 3.4), 'gold', .66 - .07 * (st.X - 30) - .06 * (st.Y - top + 2))


def hanging(m, name, deep, lines, warm=1., shade=.3, base=.1):
    h = folds(puff(m, deep, (1.5, 4)), lines)
    t, e = light(h, warm, .08, base=base, soft=.6)
    if name == 'white':
        t = .4 + .6 * (t - .1)
    put(m, name, t, e, shade, 2.4, (2, 2))
    return t


def hung_coat():
    m = curve([(13, 32), (21, 35), (27, 44), (29, 70), (31, 110), (33, 146), (22, 149), (12, 147), (2, 149), (-3, 146), (-1, 110), (-1, 70), (1, 46), (7, 35)])
    hanging(m, 'coat', 13, (([(7, 56), (6, 90), (4, 140)], 2.4, 3), ([(19, 66), (21, 100), (24, 142)], 2.4, 3.4), ([(12, 70), (12, 110), (13, 144)], 1.6, -3)))
    # an empty sleeve
    s = curve([(24, 40), (30, 50), (33, 74), (34, 100), (26, 102), (24, 76), (22, 54)])
    hanging(s, 'coat', 7, (([(24, 72), (30, 76), (33, 74)], 1.2, -2),))
    # the open collar and lapels
    for pts in ([(12, 33), (5, 38), (3, 54), (8, 55), (6, 59), (12, 74)], [(14, 33), (20, 38), (22, 54), (17, 55), (19, 59), (13, 74)]):
        hanging(poly(pts), 'coat', 4, (), 1.2, .3)
    for y in (84, 98):
        put(oval(15, y, 1.5, 1.5), 'gold', .5)


def wool(path, wide, stripes, first=0, shade=.3):
    m, h, s, q = limb(path, wide)
    n = np.clip(s, 0, 1) * stripes + first
    mat = np.where(np.floor(n) % 2 < 1, IX['red'], IX['yellow']).astype(np.uint8)
    v = (np.clip(s, 0, 1) * stripes * 3 + abs((q * 2.5) % 1 - .5) * 1.2) % 1
    t, e = light(h + np.cos(q * 5 * np.pi) * .4 * m, 1.1, .1, base=.1, soft=.6)
    put(m, mat, t + (v - .5) * .12, e, shade, 2)


def fringe(x, y, w, n=5):
    for k in range(n):
        a = x - w + 2 * w * (k + .5) / n
        put(limb([(a, y - 2), (a + (k % 2) * .7, y + 6)], [1., .7])[0], 'red' if k % 2 else 'yellow', .5 - .03 * k, 0, .2, .8)


def hung_scarf():
    fringe(53, 92, 4.4)
    wool([(48, 32), (52, 44), (53, 66), (53, 92)], [4, 5, 5.2, 5.2], 8, 1)
    fringe(43, 76, 4.4)
    wool([(49, 31), (44, 36), (43, 52), (43, 76)], [4, 5, 5.2, 5.2], 6)


def spots():
    x, y = np.floor(st.X), np.floor(st.Y)
    return (x % 6 == 1) & (y % 6 == 2) | (x % 6 == 4) & (y % 6 == 5)


def hung_waistcoat():
    m = poly([(44, 60), (48, 58), (52, 76), (56, 58), (60, 60), (64, 72), (65, 98), (58, 103), (52, 99), (46, 103), (39, 98), (40, 72)])
    back = poly([(46, 58), (58, 58), (57, 74), (47, 74)])
    put(back, 'violet', .1, 0, .2)
    hanging(m, 'violet', 7, (([(45, 72), (45, 96)], 1.4, 2), ([(59, 74), (60, 96)], 1.4, 2)), 1.05)
    dim(m & spots(), .2)
    put(limb([(52, 76), (52, 99)], .5)[0], 'violet', .06)
    for y in (80, 86, 92):
        put(oval(54, y, 1.3, 1.3), 'gold', .7, 0, .3, .6)


def hung_shirt():
    m = curve([(7, 66), (12, 64), (18, 67), (24, 74), (25, 92), (24, 126), (13, 129), (1, 126), (0, 92), (1, 74)])
    hanging(m, 'white', 8, (([(6, 78), (6, 100), (4, 124)], 1.8, 2.4), ([(18, 80), (19, 104), (20, 124)], 1.8, 2.6)))
    dim(m & (np.floor(st.X) % 5 == 1), -.06)
    for pts in ([(1, 72), (-2, 84), (-2, 116), (4, 117), (4, 90)], [(23, 72), (28, 84), (29, 116), (23, 117), (21, 90)]):
        s = curve(pts)
        hanging(s, 'white', 5, ())
        dim(s & (st.Y > 112), -.14)
    dim(limb([(12.5, 70), (12.5, 126)], .5)[0], -.2)
    for y in (78, 88, 98, 108):
        put(oval(14, y, .8, .8), 'ink', .5)
    for pts in ([(12, 71), (6, 63), (12, 63)], [(13, 71), (19, 63), (13, 63)]):
        put(poly(pts), 'white', .86, 0, .3, .8)


def bow(x, y, k=1.):
    """A bow tie."""
    for d in (-1, 1):
        m = curve([(x + d * a * k, y + b * k) for a, b in ((1, -1.6), (7, -5), (12, -5), (12.6, 0), (12, 5), (7, 4.6), (1, 1.6))])
        t, e = light(folds(puff(m, 5 * k, (.8, 2)), (([(x + d * 2 * k, y), (x + d * 8 * k, y)], 1.2 * k, -2),)), 1.05, .1, base=.12)
        put(m, 'red', t, e, .34, 1.4)
        dim(m & (np.floor(st.X) % 4 == 1) & (np.floor(st.Y) % 4 == 1), .3)
    m = oval(x, y, 2.6 * k, 3.2 * k)
    t, e = light(puff(m, 4 * k, (.8,)), 1.1, .1, base=.16)
    put(m, 'red', t, e, .36, 1)


def hung_braces():
    for a, b in ((44, 41), (48, 51)):
        m, h, s, q = limb([(46, 32), (a, 60), (b, 104)], 1.3)
        put(m, 'red', .62 - .12 * q, 0, .3, 1.4, (1.5, 1))
        put(oval(b, 105, 1.9, 2.4), 'gold', .76)


def net(m, t, n=5):
    """String: holes on a slant, in whole pixels, one string in n."""
    x, y = np.floor(st.X), np.floor(st.Y)
    line = ((x + y) % n == 0) | ((x - y) % n == 0)
    under = m & (((x + y) % n == 1) | ((x - y) % n == 1)) & ~line
    dim(under, -.12)
    put(m & line, 'white', t)
    return m & line


def hung_vest():
    m = poly([(45, 104), (47, 104), (48, 114), (52, 118), (57, 114), (58, 104), (60, 104), (62, 116), (63, 140), (42, 140), (43, 116)])
    dim(m, -.1)
    net(m, .82 - .01 * (st.X - 42), 7)
    for p in ([(45, 104), (47, 114), (52.5, 118), (58, 114), (60, 104)], [(45, 104), (43, 118), (42, 140)], [(60, 104), (62, 118), (63, 140)], [(42, 140), (63, 140)]):
        put(limb(p, .9)[0], 'white', .88, 0, .2, 1)


def sock(place, k=1.):
    """An odd sock. place turns its own points into those of the picture."""
    pts = place([(-5, 0), (5, 0), (5, 20), (6, 27), (2, 34), (-8, 37), (-15, 36), (-16, 30), (-9, 27), (-5, 22)])
    m = curve(pts)
    h = puff(m, 7 * k, (1.2, 3))
    t, e = light(h, 1.1, .1, base=.12)
    (ax, ay), (bx, by) = place([(0, 0), (0, 10)])
    v = ((st.X - ax) * (bx - ax) + (st.Y - ay) * (by - ay)) / 10 / k / k
    mat = np.where(np.floor(v / 4.2) % 2 < 1, IX['green'], IX['yellow']).astype(np.uint8)
    put(m, mat, t + .06, e, .36, 2)
    toe = m & curve(place([(-9, 27), (-19, 28), (-19, 38), (-8, 39)]))
    put(toe, 'red', t + .06, e)
    put(m & curve(place([(-1, 20), (7, 22), (8, 30), (1, 30)])), 'red', t + .06, e)


def hung(stage):
    """What is off, on the stand."""
    if stage >= 1:
        hung_coat()
        hung_scarf()
    if stage >= 2:
        hung_waistcoat()
    if stage >= 3:
        hung_shirt()
        hung_braces()
        bow(30, 24, .62)
    if stage >= 4:
        hung_vest()
    if stage >= 5:
        sock(lambda q: [(27 - a * .62, 128 + b * .62) for a, b in q], .62)


# ---- what Sam has on ----------------------------------------------------

def torso(w, low=1.04):
    pts = [(0, 98), (.36 * w, 99), (.74 * w, 105), (w, 117), (w * low, 140), (w * low, 176)]
    return curve([(126 + a, b) for a, b in pts] + [(126 - a, b) for a, b in pts[:0:-1]])


def shirt(w=60):
    m = torso(w)
    h = puff(m, 24, (3, 9, 15))
    h = folds(h, (([(84, 108), (90, 124), (88, 150)], 3, 4), ([(74, 112), (80, 130), (78, 156)], 2.6, -4), ([(168, 108), (163, 124), (166, 150)], 3, 4),
                  ([(178, 112), (173, 130), (175, 156)], 2.6, -4), ([(104, 122), (110, 138), (106, 158)], 2.6, 3), ([(148, 122), (144, 138), (147, 158)], 2.6, 3)))
    t, e = light(h, 1., .06, base=.1, soft=.8)
    put(m, 'white', .36 + .62 * (t - .1), e, .24)
    dim(m & (np.floor(st.X) % 6 == 0), -.07)
    # the strip with the buttons
    dim(poly([(121, 116), (131, 116), (131, 176), (121, 176)]), .05)
    dim(limb([(131, 118), (131, 176)], .5)[0], -.2)
    for y in (130, 141, 152):
        put(oval(126, y, 1.4, 1.4), 'white', .3, 0, .2, .7)
        put(oval(125.7, y - .3, .9, .9), 'white', .95)


def collar():
    for d in (-1, 1):
        m = poly([(126 + d * a, b) for a, b in ((0, 116), (6, 106), (22, 102), (24, 114), (15, 126))])
        t, e = light(puff(m, 4, (1, 2)), 1.05, .1, base=.12)
        put(m, 'white', .44 + .62 * (t - .1), e, .34, 1.6)
    bow(126, 119)


def waistcoat():
    m = curve([(98, 100), (108, 103), (117, 122), (126, 138), (135, 122), (144, 103), (154, 100), (166, 108), (164, 124), (170, 150), (170, 178), (82, 178), (82, 150), (88, 124), (86, 108)])
    v = poly([(104, 96), (148, 96), (127, 139)])
    m &= ~v
    h = folds(puff(m, 18, (2, 6, 11)), (([(94, 122), (100, 140), (98, 160)], 2.6, 4), ([(158, 122), (152, 140), (156, 160)], 2.6, 4),
                                        ([(108, 148), (124, 153), (142, 147)], 2, 3), ([(110, 158), (126, 162), (140, 157)], 2, -3)))
    t, e = light(h, 1.05, .08, base=.1, soft=.6)
    put(m, 'violet', t, e, .3, 2)
    dim(m & spots(), .2)
    dim(limb([(127, 139), (127, 178)], .5)[0], -.3)
    for y in (143, 151):
        put(oval(130.5, y, 1.9, 1.9), 'gold', .5 + .16 * (131 - st.X) - .12 * (st.Y - y), 0, .4, .7)
    # the chain of a watch
    c, h, s, q = limb([(131, 146), (142, 151), (153, 145)], .9)
    put(c, 'gold', np.where(np.floor(st.X) % 2 == 0, .9, .45), 0, .4, .8)


def braces():
    for d in (-1, 1):
        m, h, s, q = limb([(126 + d * 26, 101), (126 + d * 31, 120), (126 + d * 30, 176)], 3.1)
        t = .6 - .14 * q * (1 if d < 0 else 1) - .1 * (d > 0) + .1 * (np.floor(st.Y) % 2)
        put(m, 'red', t, 0, .34, 1.4, (1.4, 1))
        x = 126 + d * 30.6
        b = (abs(st.X - x) < 4.4) & (abs(st.Y - 141) < 3)
        put(b, 'gold', .74 - .07 * (st.X - x) - .1 * (st.Y - 141), 0, .3, 1)
        put((abs(st.X - x) < 2.6) & (abs(st.Y - 141) < 1.2), 'red', .4)


def coat_open():
    """The overcoat, open: waistcoat, shirt and bow tie show, and the scarf hangs loose."""
    body()
    shirt_v = poly([(104, 98), (150, 98), (127, 141)])
    t, e = light(puff(shirt_v, 9, (2, 5)), .9, .1, base=.1)
    put(shirt_v, 'white', .4 + .6 * (t - .1))
    dim(shirt_v & (np.floor(st.X) % 6 == 0), -.07)
    put(oval(126, 131, 1.3, 1.3), 'white', .3, 0, .2, .7)
    collar()
    for d in (-1, 1):
        x = lambda a: 127 + d * a
        fringe(x(28), 151, 6)
        wool([(x(19), 96), (x(24), 112), (x(27), 130), (x(28), 151)], [6, 7.5, 7.5, 7.5], 7, d > 0, .36)


def fur_body(w=47):
    """Only a fox: thin, with a big untidy bib."""
    m = torso(w, 1.0)
    bib = curve([(100, 98), (152, 98), (153, 114), (144, 136), (138, 176), (114, 176), (108, 136), (99, 114)]) & m
    full, mat, v = tufts(m, 'fur', lambda a, b: np.pi / 2 - (a - 126) * .011, 9, 1.7, 3.4, 31, ('white', bib), out=1)
    h = puff(m, 20, (3, 8, 13)) + bump(st.X, st.Y, 126, 118, 22, 18, 5)
    t, e = light(h, 1.05, .1, base=.1, soft=.8)
    pale = mat == IX['white']
    t = np.where(pale, .46 + .6 * (t - .1), t)
    put(full, mat, t + v * np.where(pale, .06, .055), halo(full, v), .26)


def vest():
    m = poly([(94, 100), (100, 100), (105, 118), (116, 127), (126, 129), (136, 127), (147, 118), (152, 100), (158, 100), (164, 126), (172, 146), (173, 178), (79, 178), (80, 146), (88, 126)])
    dim(m & (st.M == IX['white']), -.4)
    net(m & torso(49, 1.0), .84 - .16 * np.clip((st.X - 110) / 60, 0, 1), 7)
    for p in ([(97, 100), (103, 117), (115, 126), (126, 128.5), (137, 126), (149, 117), (155, 100)], [(95, 100), (88, 126), (80, 144)], [(157, 100), (164, 126), (172, 144)]):
        c, h, s, q = limb(p, 1.9)
        put(c, 'white', .84 - .16 * q - .14 * np.clip((st.X - 110) / 60, 0, 1), 0, .34, 1.4)


# ---- arms and paws ------------------------------------------------------

def along(path, open_=0.):
    """Fur that points along a path, and open_ away from it on both sides."""
    p = st.spline(path, 12, closed=False)
    g = np.gradient(p, axis=0)
    def flow(a, b):
        k = np.hypot(p[:, 0] - a, p[:, 1] - b).argmin()
        side = g[k, 0] * (b - p[k, 1]) - g[k, 1] * (a - p[k, 0])
        return np.arctan2(g[k, 1], g[k, 0]) + open_ * np.sign(side)
    return flow


def brush(path, wide, seed, white):
    """His tail."""
    m, h, s, q = limb(path, wide)
    full, mat, v = tufts(m, 'fur', along(path, .22), 9, 1.7, 3.2, seed, ('white', m & white), out=1)
    t, e = light(np.where(m, h, 0), 1.05, .12, base=.12, soft=1)
    t = np.where(mat == IX['white'], .42 + .6 * (t - .1), t)
    put(full, mat, t + v * .06, halo(full, v), .2)


def fur_arm(path, wide, seed, dark=.55):
    """A thin leg of a fox, with its black stocking."""
    m, h, s, q = limb(path, wide)
    full, mat, v = tufts(m, 'fur', along(path), 7, 1.4, 2.7, seed, ('sock', m & (s > dark)), out=1)
    t, e = light(np.where(m, h, 0), 1.05, .1, base=.1, soft=.8)
    put(full, mat, t + v * .06, halo(full, v), .32, 2.6)


def paw(x, y, deg, spread=8, long=11, flip=1, curl=0, k=1.):
    """A paw that points along deg, with four toes and a thumb."""
    c, s = np.cos(np.radians(deg)) * k, np.sin(np.radians(deg)) * k
    go = lambda pts: [(x + a * c - b * flip * s, y + a * s + b * flip * c) for a, b in pts]
    m = curve(go([(-7, -5), (0, -7), (6, -6), (8, 0), (6, 6), (0, 7), (-7, 5)]))
    t, e = light(puff(m, 9 * k, (1.2, 3)), 1., .1, .1, base=.12)
    put(m, 'sock', t, e, .34, 2)
    toes = []
    for n in range(4):
        b = (n - 1.5) * 3.7
        a = np.radians((n - 1.5) * spread)
        far = long * (1 - .07 * abs(n - 1.4))
        mid = (3 + far * .55 * np.cos(a), b + far * .55 * np.sin(a))
        tip = (3 + far * np.cos(a) - curl * .5, b + far * np.sin(a) + curl)
        toes.append((go([(2, b), mid, tip]), [2.3 * k, 2.4 * k, 1.9 * k]))
    toes.append((go([(-2, -5), (3, -10), (7, -12)]), [2.4 * k, 2.4 * k, 1.8 * k]))
    fingers(toes, 1.08)


def cuff(path):
    m, h, s, q = limb(path, 3)
    t, e = light(h, 1.05, .1, base=.2)
    put(m, 'white', .44 + .6 * (t - .1), e, .3, 1.5)


def shirt_sleeve(path, wide, lines=()):
    sleeve(path, wide, lines, 1., 'white')


def fan(x, y, turn=0, spread=23, n=5):
    for k in range(n):
        card(x, y, turn + (k - (n - 1) / 2) * spread, k)


def grip(x, y):
    """The paw that holds the fan."""
    m = curve([(x - 10, y - 16), (x + 4, y - 19), (x + 12, y - 12), (x + 10, y + 2), (x - 2, y + 5), (x - 12, y - 2)])
    t, e = light(puff(m, 11, (1.5, 3)), 1., .1, .1, base=.12)
    put(m, 'sock', t, e, .34, 2)
    fingers([([(x + 4, y - 16 + k * 5), (x - 6, y - 16.5 + k * 5), (x - 13, y - 14.5 + k * 4.6)], [3, 2.9, 2.5]) for k in (2, 1, 0)], 1.08)


def flat(x, y, deg, wide=11):
    """A card that lies on the table, back up."""
    c, s = np.cos(np.radians(deg)), np.sin(np.radians(deg))
    box = lambda a, b: poly([(x + p * c - q * s, y + (p * s + q * c) * .42) for p, q in ((-a, -b), (a, -b), (a, b), (-a, b))])
    put(box(wide, 16), 'ivory', .84 - .0012 * st.X, 0, .4, 1.2, (1, 1))
    u = ((st.X - x) * c + (st.Y - y) / .42 * s, -(st.X - x) * s + (st.Y - y) / .42 * c)
    lat = np.minimum(abs((u[0] + u[1]) % 6 - 3), abs((u[0] - u[1]) % 6 - 3))
    put(box(wide - 2, 14), 'red', .64 - .0012 * st.X - .14 * (lat < .7))


def ready(mood, tilt, x=126, y=66.5):
    at(SAM, 0)
    place_head(x, y, .84, tilt)
    st.HEAD = mood


def finish(name, stars=()):
    at(0, 0)
    rail()
    a = pixels()
    badge(a, *name)
    glint(a, name[0] + 1, name[1] + 1, 4)
    for x, y, r in stars:
        glint(a, int(x), int(y), r)
    return a


# ---- the scenes ---------------------------------------------------------

def one():
    """Everything on. He owns the table, and the light."""
    start()
    cloth('sky', 142, 74, rays(142, 74))
    stand()
    ready('grand', 5, y=67.5)
    tail()
    coat_open()
    ears()
    head('grand')
    hat(4)
    at(0, 0)
    table()
    at(SAM, 0)
    paw_fan()
    at(0, 0)
    stack(91, 167, 5, 'blue', (0, -.6, .4))
    at(SAM, 0)
    sleeve([(54, 122), (34, 140), (38, 152), (54, 148)], [13, 13, 11, 8.5], (([(26, 134), (38, 140), (50, 138)], 2, -4), ([(28, 144), (42, 148), (52, 142)], 2, 4)), 1.05)
    cuff([(53, 141), (56, 153)])
    paw(63, 146, 12, 7, 11, 1, 2)
    at(0, 0)
    stack(113, 170, 6, 'green', (0, .5, -.4))
    stack(42, 173, 8, 'blue', (0, .5, -.4))
    stack(63, 175, 6, 'red', (0, .6, -.5, .3))
    stack(184, 176, 1, 'red')
    return finish((165, 131))


def two():
    """No overcoat. He sets his bow tie right, and will not look at you."""
    start()
    cloth('azure', 142, 74, satin)
    stand()
    hung(1)
    ready('hurt', -7)
    tail()
    shirt(60)
    waistcoat()
    ears()
    head('hurt')
    collar()
    hat()
    at(0, 0)
    table()
    at(SAM, 0)
    shirt_sleeve([(182, 122), (202, 146), (196, 160), (180, 160)], [11, 12, 10, 8], (([(206, 136), (198, 142), (190, 140)], 2, 3), ([(210, 150), (200, 151), (192, 148)], 1.6, -3)))
    fan(170, 163, 8, 20)
    cuff([(184, 151), (179, 167)])
    grip(170, 163)
    shirt_sleeve([(74, 122), (58, 148), (74, 154), (94, 136)], [11, 12, 10, 7.5], (([(50, 140), (62, 146), (74, 144)], 2, -4), ([(52, 150), (64, 154), (74, 148)], 2, 3)))
    cuff([(89, 131), (98, 141)])
    paw(101, 129, -38, 9, 11, 1, 1)
    at(0, 0)
    stack(52, 172, 4, 'blue', (0, -.6, .4))
    stack(73, 174, 6, 'red', (0, .6, -.5, .3))
    stack(94, 173, 3, 'green', (0, .5))
    stack(234, 174, 3, 'green', (0, .5))
    stack(213, 176, 2, 'red', (0, .5))
    return finish((151, 128))


def three():
    """No waistcoat. He hides his cards, and pulls at his braces."""
    start()
    cloth('rose', 142, 74, bars)
    stand()
    hung(2)
    ready('sulk', 6, y=68)
    tail()
    shirt(56)
    braces()
    ears()
    head('sulk')
    collar()
    hat()
    at(0, 0)
    table()
    at(SAM, 0)
    shirt_sleeve([(178, 122), (194, 148), (184, 160), (162, 152)], [11, 12, 10, 8], (([(200, 138), (190, 144), (182, 142)], 2, 3), ([(202, 150), (192, 153), (184, 150)], 1.6, -3)))
    fan(148, 158, -4, 17)
    cuff([(162, 144), (160, 159)])
    grip(149, 158)
    # a brace, pulled out
    m, h, s, q = limb([(100, 102), (88, 126), (90, 150), (97, 170)], 3.1)
    put(m & (st.Y < 153), 'red', .66 - .14 * q + .1 * (np.floor(st.Y) % 2), 0, .4, 2, (2, 1))
    shirt_sleeve([(78, 122), (58, 142), (62, 154), (78, 146)], [11, 12, 10, 7.5], (([(50, 136), (62, 142), (74, 140)], 2, -4), ([(54, 148), (66, 152), (74, 146)], 2, 3)))
    cuff([(75, 139), (81, 151)])
    paw(86, 139, -14, 5, 9, 1, 3)
    at(0, 0)
    stack(54, 172, 4, 'red', (0, .6, -.5, .3))
    stack(75, 174, 3, 'blue', (0, .5))
    stack(236, 173, 4, 'green', (0, .5))
    stack(215, 175, 4, 'red', (0, .5, -.4))
    stack(194, 177, 2, 'blue', (0, .5))
    return finish((186, 114))


def four():
    """No shirt. The string vest is as much of a shock to him as to anyone."""
    start()
    cloth('azure', 142, 74, rings)
    stand()
    hung(3)
    ready('shock', -4, y=71)
    tail()
    fur_body(48)
    vest()
    ears()
    head('shock')
    hat(9)
    at(0, 0)
    table()
    flat(150, 169, 70)
    flat(176, 166, 40)
    flat(118, 170, 105)
    stack(58, 173, 3, 'red', (0, .6, -.5))
    at(SAM, 0)
    fur_arm([(168, 124), (188, 146), (178, 156), (158, 142)], [9, 9, 7.5, 6], 41, .5)
    paw(151, 138, 206, 12, 11, -1, 1)
    fur_arm([(84, 122), (62, 110), (54, 88), (72, 58)], [9, 9, 7.5, 6], 43, .5)
    paw(77, 47, -56, 8, 11, -1, 1)
    at(0, 0)
    stack(228, 172, 6, 'green', (0, .5, -.4))
    stack(207, 175, 5, 'red', (0, .5, -.4))
    stack(188, 177, 4, 'blue', (0, .5))
    return finish((116, 138))


def five():
    """No vest. The last odd sock, held as far away as it goes."""
    start()
    cloth('sky', 142, 74, stripes)
    stand()
    hung(4)
    brush([(186, 158), (208, 152), (226, 150), (242, 144), (252, 132)], [8, 11, 12, 9, 1], 61, st.X > 233 + 2 * np.sin(st.Y * 1.1))
    ready('scorn', -9, x=122)
    fur_body(47)
    ears()
    head('scorn')
    hat()
    at(0, 0)
    table()
    flat(150, 169, 60)
    flat(158, 168, 80)
    flat(167, 168, 100)
    stack(78, 168, 1, 'red')
    at(SAM, 0)
    fur_arm([(84, 124), (68, 146), (78, 158), (100, 158)], [9, 9, 7.5, 6], 45, .5)
    paw(108, 159, 6, 8, 11, 1, 1)
    sock(lambda q: [(214 - a, 90 + b) for a, b in q])
    fur_arm([(166, 124), (184, 138), (190, 118), (194, 97)], [9, 8.5, 7, 5.6], 47, .45)
    paw(200, 91, 4, 4, 9, 1, 1, .95)
    at(0, 0)
    stack(236, 172, 7, 'green', (0, .5, -.4))
    stack(215, 175, 6, 'red', (0, .5, -.4))
    stack(195, 177, 4, 'blue', (0, .5))
    return finish((106, 128))


def floor():
    y = 150
    t = .16 + .62 * np.exp(-(((st.X - 160) / 88) ** 2 + ((st.Y - 166) / 20) ** 2))
    t += .1 * np.clip(1 - abs(st.Y - y) / 5, 0, 1)
    put(st.Y > y, 'sky', t + st.WEAVE * .035)


def leg(path, wide, seed, far=0.):
    m, h, s, q = limb(path, wide)
    dark = m & ((s > .46) | (st.Y > path[-1][1] - 2))
    full, mat, v = tufts(m, 'fur', along(path), 5, 1.1, 2.2, seed, ('sock', dark), out=1)
    t, e = light(np.where(m, h, 0), 1.05, .1, base=.12, soft=.6)
    put(full, mat, t + v * .05 - far, halo(full, v) * (far == 0), .2, 2)
    # the foot
    x, y = path[-1]
    toes = [([(x - 1, y), (x + 4, y + .6), (x + 7.4, y + 1.4)], [wide[-1] + .5, 3, 2.2])]
    for q in toes:
        m, h, s, _ = limb(*q)
        t, e = light(h, 1.05, .1, .1, base=.12)
        put(m, 'sock', t - far, e * (far == 0), 0)
        for dx in (3.4, 5.8):
            dim(m & limb([(x + dx, y + 1), (x + dx + .4, y + 4)], .4)[0], -.16)


def fox():
    """Only a fox, from the side, on his way out."""
    # tail: up, and offended
    brush([(112, 108), (96, 110), (84, 100), (80, 82), (86, 64), (82, 46)], [6, 10, 13, 13.5, 11, 1], 51,
          st.Y < 71 + 3 * np.sin(st.X * 1.1))
    # the legs on the far side
    leg([(124, 124), (116, 138), (122, 150), (117, 165)], [8, 5, 3.2, 3], 53, .16)
    leg([(182, 126), (190, 142), (194, 154), (199, 164)], [7, 4.4, 3.2, 3], 54, .16)
    # the body
    m = curve([(104, 110), (110, 101), (124, 98), (146, 101), (166, 98), (184, 96), (198, 104), (200, 122), (190, 134), (174, 134), (156, 129), (138, 126), (124, 131), (110, 128), (104, 120)])
    belly = m & (st.Y > 124 - 3 * np.sin((st.X - 104) / 26) + (st.X < 126) * 8 - np.clip((st.X - 170) / 3, 0, 14))
    flow = lambda a, b: np.interp(a, [104, 150, 200], [np.pi - .5, np.pi - .35, np.pi - .9]) if b < 126 else np.pi - .8
    full, mat, v = tufts(m, 'fur', flow, 8, 1.5, 2.9, 55, ('white', belly), out=1)
    h = puff(m, 20, (2.5, 6, 11)) + bump(st.X, st.Y, 118, 115, 13, 13, 5) + bump(st.X, st.Y, 182, 114, 15, 15, 5)
    t, e = light(h, 1.1, .08, base=.1, soft=.8)
    t = np.where(mat == IX['white'], .42 + .6 * (t - .1), t)
    put(full, mat, t + v * .06, halo(full, v), .2)
    # and the legs on this side
    leg([(116, 118), (110, 136), (102, 148), (98, 166)], [10, 6, 3.6, 3.2], 56)
    leg([(180, 122), (176, 142), (174, 154), (170, 167)], [8, 5, 3.6, 3.2], 57)


def sack(free):
    """The chips, in a sack. free: where his mouth does not hide its neck."""
    m = curve([(204, 118), (212, 117), (222, 128), (229, 144), (225, 157), (210, 161), (195, 157), (192, 143), (197, 128)])
    h = folds(puff(m, 18, (2, 5, 9)), (([(207, 120), (202, 132), (199, 146)], 1.8, 3), ([(210, 120), (217, 132), (221, 146)], 1.8, 3.4), ([(208, 120), (209, 130), (208, 138)], 1.4, -3)))
    t, e = light(h, 1.1, .08, base=.12, soft=.6)
    x, y = np.floor(st.X), np.floor(st.Y)
    put(m, 'sack', t + np.where((x + y) % 2 == 0, .022, -.022), e, .34, 3)
    for r, name, k in ((8.6, 'red', .52), (6.2, 'ivory', .8), (4.2, 'red', .56)):
        put(oval(209, 145, r, r), name, k - .012 * (st.X - 209) - .01 * (st.Y - 145))
    a = np.arctan2(st.Y - 145, st.X - 209)
    r = np.hypot(st.Y - 145, st.X - 209)
    put((r < 8.6) & (r > 6.4) & (np.cos(a * 6) > .5), 'ivory', .84)
    neck = curve([(200, 104), (205, 107), (210, 103), (216, 108), (212, 118), (203, 118)])
    neck &= free
    t, e = light(folds(puff(neck, 6, (1, 2)), (([(204, 106), (206, 117)], 1, -2), ([(211, 106), (209, 117)], 1, -2))), 1.1, .1, base=.12)
    put(neck, 'sack', t, e, .3, 1.5)
    c, h, s, q = limb([(202, 117), (207.5, 119), (213, 117)], 1.6)
    put(c, 'red', .6 - .2 * q, 0, .3, 1)


def six():
    """Only a fox. He leaves, with the chips and with a last look."""
    start()
    cloth('sky', 176, 78, rays(176, 78), 1.1)
    floor()
    # the hatstand has everything now
    stand(166, 34)
    for path in ([(30, 160), (18, 166), (12, 170)], [(30, 160), (42, 166), (48, 170)], [(30, 160), (31, 168), (32, 173)]):
        m, h, s, q = limb(path, [1.6, 1.5, 1.3])
        put(m, 'gold', .5 - .2 * q, 0, .2, 2)
    hung(5)
    place_head(31, 37, .43, -4)
    hat()
    dim(np.exp(-(((st.X - 152) / 62) ** 2 + ((st.Y - 170) / 4.4) ** 2)), -.42)
    place_head(190, 78, .7, 4)
    st.at(0, 0)
    fox()
    # the collar, for the badge
    wool_red = limb([(160, 98), (166, 112), (180, 123)], 2.7)
    t, e = light(wool_red[1], 1.05, .1, .2, base=.16)
    put(wool_red[0], 'red', t, e, .36, 1.6)
    ears()
    head('leave', bare=True)
    free = st.V > 45.6
    at(-7, 2)
    sack(free)
    at(0, 0)
    put(limb(P((2, 45.4), (8, 46.2), (16, 46.6), (23, 47.4), (27, 46)), [.7, .9, 1.1, 1, .4])[0], 'ink', .24)
    for x in (10, 20):
        put(poly(P((x - 2.4, 46.6), (x + 2.4, 46.8), (x, 52.4))), 'ivory', .95, 0, .3, .7)
    for x, y, n, name in ((232, 172, 1, 'blue'), (82, 173, 1, 'red'), (142, 176, 1, 'green')):
        stack(x, y, n, name)
    rail()
    a = pixels()
    badge(a, 152, 116)
    glint(a, 153, 117, 4)
    return a


SCENES = dict(zip('123456', (one, two, three, four, five, six)))


def draw(name):
    return SCENES[name]()


if __name__ == '__main__':
    with Pool(6) as pool:
        save(pool.map(draw, SCENES, chunksize=1), list(SCENES))
