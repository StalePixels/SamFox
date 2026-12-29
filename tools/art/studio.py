"""Sam the fox and his studio: what the title and the scenes have in common.

A picture is painted 4 times larger in three maps: which material each point
is, how light it is, and how much of the light behind it catches at its edge.
Each solid thing has a height, and the studio lamp lights it from that height.
Then each pixel takes the material that covers most of it, and its light picks
one colour from the ramp of that material. Every ramp is a list of colours that
the Next has: red, green and blue, each 0 to 7."""
import os

import numpy as np
from PIL import Image, ImageDraw

S, W, H = 4, 256, 192
YY, XX = (np.mgrid[0:H * S, 0:W * S] + .5) / S
X, Y = XX, YY               # with the origin that at() sets
OX = OY = 0
KEY = (-.56, -.50, .66)      # the way to the studio lamp: across, down, towards us
FILL = (.45, -.1, .89)       # and to a weak one on the other side


def ramp(text):
    return [tuple(map(int, c)) for c in text.split()]


# From dark to light, and then the colours of the light from behind on an edge.
RAMPS = dict(
    sky=('001 001 101 102 102 103 203 203 204 304 304 405 415 415 516 526 526 637 647 657 667 777', '777'),
    wood=('000 000 100 100 101 110 210 210 211 310 320 321 421 431 532 643 754', '312 423 645'),
    fur=('101 201 201 211 310 310 410 410 420 520 520 620 630 630 730 730 740 741 751 752 763 764', '712 734 745 756 767'),
    white=('112 113 213 224 224 334 334 335 445 445 445 556 556 656 656 766 766 776 776 777', '646 657 767 777'),
    sock=('000 000 100 100 101 101 111 111 211 212 322 322 433 544 655', '413 524 635 757'),
    coat=('000 100 101 101 111 211 211 211 311 321 321 321 432 432 432 542 543 653 754 765', '413 524 635 746 757'),
    hat=('000 001 001 101 101 102 112 112 112 212 223 223 223 334 334 334 445 545 655 766 777', '314 425 536 647 767'),
    red=('100 101 201 201 301 301 401 401 501 511 611 611 711 711 721 732 743 754', '713 724 735 757'),
    yellow=('100 201 301 310 410 410 420 520 530 630 640 640 750 750 761 762 762 773 775', '764 765 776 777'),
    violet=('001 101 102 102 103 103 203 204 214 214 315 325 426 536 646 757', '415 526 637 757'),
    felt=('000 001 011 011 010 021 021 021 031 031 031 041 142 142 252 352 462 562 673 774', '022 033 144'),
    ivory=('111 211 212 322 322 433 433 544 544 655 655 765 765 776 777 777', '767 777'),
    blue=('001 001 002 002 003 013 014 014 115 125 126 237 347 457 567 677', '125 236 347'),
    green=('010 010 020 021 021 031 031 041 141 151 151 252 262 363 474 575', '032 143 254'),
    pink=('101 201 201 211 311 311 412 422 422 522 533 633 643 744 755', '634 745'),
    eye=('210 310 420 530 640 750 750 760 761 762 773 775', '335 446 557'),
    ink=('000 000 000 001 101 111 112 223 334 445 556 667 777', '435 657'),
    gold=('100 200 210 310 310 410 420 520 530 630 640 740 750 750 761 762 763 774 775 777', '765 777'),
    azure=('001 001 002 002 012 013 013 023 024 024 034 035 135 145 146 246 256 357 467 577 677 777', '777'),
    rose=('001 101 101 201 201 202 302 302 303 402 403 503 513 613 614 624 634 645 655 666 776 777', '777'),
    sack=('100 110 210 210 211 321 321 431 432 442 543 542 653 654 764 775', '534 645 756 777'),
    chrome=('013 014 025 136 247 357 467 577 677 777 777 101 201 302 412 523 634 744 755 766 776 777', '777'),
    sun=('602 703 713 714 724 734 743 743 752 752 761 761 762 773 775 777', '777'),
    side=('101 102 202 203 303 304 404 504 603 604 614 715 725 736', '777'),
    line=('000 001', '001'),
)
NAMES = list(RAMPS)
IX = {n: i for i, n in enumerate(NAMES)}
FACE = {n: ramp(a) for n, (a, b) in RAMPS.items()}
EDGE = {n: ramp(b) for n, (a, b) in RAMPS.items()}

M = np.zeros((H * S, W * S), np.uint8)
T = np.zeros((H * S, W * S))
R = np.zeros((H * S, W * S))


def start():
    """An empty picture."""
    M[:], T[:], R[:] = 0, 0, 0
    at(0, 0)


def at(x, y):
    """Moves the origin. Whole pixels."""
    global OX, OY, X, Y, U, V
    OX, OY, X, Y = x, y, XX - x, YY - y
    U, V = head_axes()


# ---- shapes -------------------------------------------------------------

def spline(pts, n=12, closed=True):
    """A smooth curve through the points."""
    p = np.array(pts, float)
    k = len(p)
    out = []
    t = np.linspace(0, 1, n, endpoint=False)[:, None]
    for i in range(k if closed else k - 1):
        q = [p[(i + d) % k] if closed else p[min(max(i + d, 0), k - 1)] for d in (-1, 0, 1, 2)]
        out.append(.5 * (2 * q[1] + (q[2] - q[0]) * t + (2 * q[0] - 5 * q[1] + 4 * q[2] - q[3]) * t * t
                         + (3 * q[1] - q[0] - 3 * q[2] + q[3]) * t ** 3))
    out = np.concatenate(out)
    return out if closed else np.vstack([out, p[-1]])


def poly(*polys):
    im = Image.new('L', (W * S, H * S))
    d = ImageDraw.Draw(im)
    for pts in polys:
        d.polygon([((x + OX) * S, (y + OY) * S) for x, y in pts], fill=1)
    return np.array(im) > 0


def curve(pts):
    return poly(spline(pts))


def oval(x, y, rx, ry):
    return ((X - x) / rx) ** 2 + ((Y - y) / ry) ** 2 < 1


def blur(a, r):
    """Three box blurs, close to a Gaussian of r pixels."""
    k = max(1, int(r * S))
    a = np.asarray(a, float)
    for _ in range(3):
        for ax in (0, 1):
            pad = [(0, 0), (0, 0)]
            pad[ax] = (k + 1, k)
            c = np.cumsum(np.pad(a, pad, mode='edge'), ax)
            n = a.shape[ax]
            hi = np.take(c, np.arange(2 * k + 1, 2 * k + 1 + n), ax)
            lo = np.take(c, np.arange(0, n), ax)
            a = (hi - lo) / (2 * k + 1)
    return a


def puff(m, deep, sizes=(1.5, 4, 8)):
    """A height for a flat shape: round at its edges, full in its middle."""
    return deep * sum(np.clip(blur(m, s) * 2 - 1, 0, 1) ** .6 for s in sizes) / len(sizes)


def bump(u, v, x, y, rx, ry, high):
    return high * np.exp(-(((u - x) / rx) ** 2 + ((v - y) / ry) ** 2))


def tube(path, wide, n=60, across=26):
    """A thick line. wide is its half width: one number, or one for each point.

    Gives where it is, how far along (0 to 1) and how far across (-1 to 1)."""
    p = spline(path, max(4, n // max(1, len(path) - 1)), closed=False)
    k = len(p)
    r = np.interp(np.linspace(0, 1, k), np.linspace(0, 1, len(wide)), wide) if np.ndim(wide) else np.full(k, wide)
    g = np.gradient(p, axis=0)
    nx, ny = -g[:, 1], g[:, 0]
    ln = np.hypot(nx, ny) + 1e-9
    nx, ny = nx / ln * r, ny / ln * r
    along = Image.new('F', (W * S, H * S), -1)
    side = Image.new('F', (W * S, H * S), 0)
    da, ds = ImageDraw.Draw(along), ImageDraw.Draw(side)
    e = np.linspace(-1, 1, across + 1)
    for i in range(k - 1):
        for a, b in zip(e, e[1:]):
            q = [((p[j, 0] + nx[j] * c + OX) * S, (p[j, 1] + ny[j] * c + OY) * S) for j, c in ((i, a), (i, b), (i + 1, b), (i + 1, a))]
            da.polygon(q, fill=i / (k - 1))
            ds.polygon(q, fill=(a + b) / 2)
    s, t = np.array(along), np.array(side)
    return s >= 0, s, t, p, r


def limb(path, wide, **kw):
    """A thick line with round ends, and its height."""
    m, s, t, p, r = tube(path, wide, **kw)
    h = np.sqrt(np.clip(1 - t * t, 0, 1)) * np.interp(s, np.linspace(0, 1, len(r)), r) * m
    for (x, y), q in ((p[0], r[0]), (p[-1], r[-1])):
        h = np.maximum(h, np.sqrt(np.clip(q * q - (X - x) ** 2 - (Y - y) ** 2, 0, None)))
    return h > 0, h, s, t


# ---- light --------------------------------------------------------------

def light(h, warm=1., dull=0., shine=0., base=.16, soft=.4):
    """Light and bright edge for a height: the lamp, a weak one, and one behind."""
    h = blur(h, soft)
    gy, gx = np.gradient(h, 1 / S)
    n = np.sqrt(gx * gx + gy * gy + 1)
    nx, ny, nz = -gx / n, -gy / n, 1 / n
    dot = lambda q: nx * q[0] + ny * q[1] + nz * q[2]
    near = 1.02 - .0011 * X - .0009 * Y
    t = base + warm * near * (.74 * np.clip(dot(KEY) * (1 - dull) + dull, 0, 1) ** 1.2 + .2 * np.clip(dot(FILL), 0, 1) ** 2)
    if shine:
        hx, hy, hz = KEY[0], KEY[1], KEY[2] + 1
        hn = np.sqrt(hx * hx + hy * hy + hz * hz)
        t = t + shine * np.clip(dot((hx / hn, hy / hn, hz / hn)), 0, 1) ** 26
    edge = np.clip((.56 - nz) / .56, 0, 1) * np.clip(nx * .92 - ny * .4, 0, 1) * 1.5
    return t, edge


def put(m, name, t, edge=0., shade=.0, soft=2.5, drop=(1, 1.5)):
    """Puts a thing in the picture. shade: how dark its shadow is on what is behind."""
    if shade:
        s = blur(m, soft)
        dx, dy = int(drop[0] * S), int(drop[1] * S)
        s = np.roll(np.roll(s, dx, 1), dy, 0)
        T[:] -= np.where(m, 0, s * shade)
        R[:] *= np.where(m, 1, 1 - np.clip(s * shade * 2, 0, 1))
    M[m] = IX[name] if isinstance(name, str) else name[m]
    T[m] = (t[m] if np.ndim(t) else t)
    R[m] = (edge[m] if np.ndim(edge) else edge)


def dim(m, k):
    """Adds k to the light where m is."""
    T[:] += m * k


# ---- fur ----------------------------------------------------------------

def tufts(m, name, flow, long, wide, step, seed, other=None, out=0):
    """Fur: locks of hair that lie over each other like tiles.

    flow(x, y) is the way they point. Each lock takes the material at its root
    (other: a second one, and where), so two colours meet in points, not in a
    line. Gives where the fur is, the material, and the change of light."""
    rnd = np.random.RandomState(seed)
    ys, xs = np.nonzero(m)
    x0, x1, y0, y1 = xs.min() / S, xs.max() / S, ys.min() / S, ys.max() / S
    roots = []
    row = 0
    for y in np.arange(y0, y1, step):
        for x in np.arange(x0 + (row % 2) * step / 2, x1, step):
            a, b = x + rnd.uniform(-.3, .3) * step, y + rnd.uniform(-.3, .3) * step
            i, j = int(b * S), int(a * S)
            if 0 <= i < H * S and 0 <= j < W * S and m[i, j]:
                roots.append((a, b, rnd.uniform(.75, 1.25), rnd.uniform(-.22, .22), rnd.uniform(-1, 1)))
        row += 1
    val = Image.new('F', (W * S, H * S), 0)
    mat = Image.new('L', (W * S, H * S), 255)
    dv, dm = ImageDraw.Draw(val), ImageDraw.Draw(mat)
    todo = []
    for a, b, k, turn, tone in roots:
        ang = flow(a - OX, b - OY)
        todo.append((-(a * np.cos(ang) + b * np.sin(ang)), a, b, k, ang + turn, tone))
    todo.sort(key=lambda q: -np.hypot(q[1] - OX - flow.x, q[2] - OY - flow.y) if hasattr(flow, 'x') else q[0])
    for _, a, b, k, ang, tone in todo:
        i, j = int(b * S), int(a * S)
        second = other is not None and other[1][i, j]
        n = 5
        u = np.linspace(0, 1, n + 1)
        bend = .35 * np.sign(tone) * u * u
        px = a + long * k * u * np.cos(ang + bend)
        py = b + long * k * u * np.sin(ang + bend)
        r = wide * np.array([.75, 1, .95, .75, .42, 0])
        qx, qy = -np.sin(ang + bend) * r, np.cos(ang + bend) * r
        ring = [(px[q] + qx[q], py[q] + qy[q]) for q in range(n + 1)] + [(px[q] - qx[q], py[q] - qy[q]) for q in range(n, -1, -1)]
        dm.polygon([(x * S, y * S) for x, y in ring], fill=IX[other[0]] if second else IX[name])
        for q in range(n):
            quad = [(px[q] + qx[q], py[q] + qy[q]), (px[q + 1] + qx[q + 1], py[q + 1] + qy[q + 1]),
                    (px[q + 1] - qx[q + 1], py[q + 1] - qy[q + 1]), (px[q] - qx[q], py[q] - qy[q])]
            dv.polygon([(x * S, y * S) for x, y in quad], fill=(-1.1, -.45, .15, .65, 1.)[q] + tone * .45)
    fm = np.array(mat)
    full = fm < 255 if out else (fm < 255) & m
    full |= m
    base = np.full(fm.shape, IX[name], np.uint8)
    if other is not None:
        base[other[1]] = IX[other[0]]
    return full, np.where(fm < 255, fm, base), np.array(val)


def halo(full, v):
    """The light from behind, in the hairs at the right edge of the fur."""
    gy, gx = np.gradient(blur(full, .9), 1 / S)
    return np.clip(-gx * .9 + gy * .35, 0, 1) * (2.6 + .8 * v) * full


def away(x, y):
    """Fur that points away from (x, y)."""
    def f(a, b):
        return np.arctan2(b - y, a - x)
    f.x, f.y = x, y
    return f


# ---- the studio ---------------------------------------------------------

BAYER = np.kron(np.ones((H // 4, W // 4)), np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]])) / 16 - .47
WEAVE = np.kron(BAYER, np.ones((S, S)))     # a regular pattern, for the airbrushed backdrop only


def backdrop(x=128, y=74):
    """A painted studio cloth with a lamp behind Sam, and its rays."""
    d = np.hypot((X - x) / 1.12, (Y - y) / .92)
    a = np.arctan2(Y - y, X - x)
    t = .1 + .84 * np.exp(-(d / 76) ** 2.0) + .1 * np.exp(-d / 120)
    rays = np.cos(a * 22 + .6)
    t += .05 * np.clip(rays * 3, -1, 1) * np.clip((d - 40) / 40, 0, 1) * np.clip((190 - d) / 90, 0, 1)
    put(np.ones_like(M, bool), 'sky', t + WEAVE * .035)


# ---- Sam ----------------------------------------------------------------

def tail():
    m, h, s, q = limb([(200, 170), (222, 158), (234, 140), (234, 120), (226, 104), (228, 88), (236, 76)], [9, 12, 14, 14, 13, 9, 1])
    white = m & (Y < 106 + 3 * np.sin(X * 1.1))
    def flow(a, b):
        return np.interp(b, [76, 92, 110, 126, 145, 165], [-1.0, -1.5, -1.95, -1.7, -1.1, -.4])
    full, mat, v = tufts(m, 'fur', flow, 9, 1.7, 3.2, 5, ('white', white), out=1)
    h = np.where(m, h, 0)
    t, e = light(h, .9, .15, base=.1, soft=1)
    put(full, mat, t + v * .055, halo(full, v), .16)


def folds(h, lines):
    """Creases in cloth: each is a path, a half width and a height."""
    for path, wide, high in lines:
        m, g, s, q = limb(path, wide)
        k = np.sin(np.clip(s, 0, 1) * np.pi) ** .6
        h = h + blur(np.where(m, np.clip(1 - q * q, 0, 1) * k, 0), .5) * high
    return h


def body():
    m = curve([(126, 98), (98, 98), (72, 103), (52, 112), (42, 128), (38, 150), (36, 172), (216, 172), (214, 150), (210, 128), (199, 112), (178, 103), (154, 98)])
    h = puff(m, 26, (3, 9, 16)) + bump(X, Y, 64, 116, 18, 18, 7) + bump(X, Y, 188, 116, 18, 18, 7)
    h = folds(h, (([(68, 106), (60, 118), (58, 140)], 3.5, -5), ([(80, 108), (74, 122), (76, 142)], 3, 4), ([(50, 118), (58, 124), (72, 124)], 2.4, -4),
                  ([(180, 106), (190, 118), (193, 140)], 3.5, -5), ([(172, 126), (178, 142), (176, 158)], 3, 4), ([(204, 118), (196, 126), (182, 126)], 2.4, 4)))
    t, e = light(h, 1., .05, base=.08, soft=.8)
    put(m, 'coat', t, e, .2)
    # waistcoat
    v = poly([(106, 100), (148, 100), (152, 172), (100, 172)])
    h = folds(puff(v, 14, (3, 8)), (([(110, 140), (122, 144), (134, 142)], 2, 2.5), ([(112, 150), (124, 153), (136, 150)], 2, -2.5)))
    t, e = light(h, .95, .1, base=.1)
    dots = (np.floor(X) % 6 == 1) & (np.floor(Y) % 6 == 2) | (np.floor(X) % 6 == 4) & (np.floor(Y) % 6 == 5)
    put(v, 'violet', t + dots * .2, 0)
    put(limb([(133, 118), (133, 160)], .5)[0], 'violet', .08)
    for y in (131, 141, 151):
        put(oval(136.5, y, 1.9, 1.9), 'gold', .5 + .16 * (137 - X) - .12 * (Y - y), 0, .4, .7)
    # lapels
    for d, pts in ((-1, [(104, 100), (88, 104), (80, 118), (89, 122), (84, 127), (108, 172), (114, 172), (110, 140), (108, 118)]),
                   (1, [(148, 100), (164, 104), (173, 118), (163, 122), (168, 127), (148, 172), (141, 172), (143, 140), (145, 118)])):
        m = poly(pts)
        t, e = light(puff(m, 5, (1, 2.5)), 1.1, .15, base=.12)
        put(m, 'coat', t + .05, e, .28, 1.4)


def scarf():
    def knit(path, wide, stripes, shade, first=0):
        m, h, s, q = limb(path, wide)
        n = np.clip(s, 0, 1) * stripes + first
        mat = np.where(np.floor(n) % 2 < 1, IX['red'], IX['yellow']).astype(np.uint8)
        # stitches: rows of small Vs along the wool
        ln = stripes * 3
        v = (np.clip(s, 0, 1) * ln + abs((q * 2.5) % 1 - .5) * 1.2) % 1
        rib = np.cos(q * 2.5 * 2 * np.pi)
        t, e = light(h + rib * .4 * m, 1.1, .1, base=.1, soft=.6)
        put(m, mat, t + (v - .5) * .12, e, shade, 2)
    knit([(84, 100), (96, 112), (126, 121), (156, 112), (168, 99)], [7, 9, 10, 9, 7], 11, .3)
    # the loose end, with its fringe
    for k in range(6):
        x = 112 + k * 2.7
        put(limb([(x, 148), (x + (k % 2) * .8, 157)], [1.1, .8])[0], 'red' if k % 2 else 'yellow', .5 - .03 * k, 0, .2, .8)
    knit([(114, 116), (117, 130), (119, 151)], [6.5, 7.5, 8], 5, .34, 0)
    knit([(80, 93), (96, 104), (126, 113), (156, 103), (172, 90)], [6, 8, 8.5, 8, 6], 12, .36, 1)


TILT = np.radians(-5)
CX, CY, K = 126, 66.5, .84


def place_head(x, y, k, deg):
    """Where the head is: its middle, its size and its tilt."""
    global CX, CY, K, TILT, U, V
    CX, CY, K, TILT = x, y, k, np.radians(deg)
    U, V = head_axes()


def P(*pts):
    c, s = np.cos(TILT) * K, np.sin(TILT) * K
    return [(CX + a * c - b * s, CY + a * s + b * c) for a, b in pts]


def head_axes():
    return (((X - CX) * np.cos(TILT) + (Y - CY) * np.sin(TILT)) / K,
            (-(X - CX) * np.sin(TILT) + (Y - CY) * np.cos(TILT)) / K)


U, V = head_axes()


def ears():
    for d in (-1, 1):
        if d < 0:
            out = [(-24, -20), (-34, -38), (-48, -55), (-56, -62), (-58, -46), (-56, -26), (-46, -10), (-34, -6)]
            tip = [(-44, -48), (-56, -68), (-65, -50), (-60, -38), (-52, -41)]
            inn = [(-32, -18), (-40, -34), (-50, -51), (-52, -38), (-48, -22), (-40, -12)]
        else:       # this one has an old bite in it
            out = [(24, -20), (34, -38), (50, -52), (61, -57), (62, -44), (56, -25), (46, -10), (34, -6)]
            tip = [(46, -46), (61, -63), (69, -47), (61, -36), (52, -39)]
            inn = [(32, -18), (40, -34), (54, -47), (55, -36), (49, -21), (40, -12)]
        m = curve(P(*out))
        if d > 0:
            m &= ~poly(P((66, -40), (54, -34), (57, -31), (55, -28), (66, -27)))
        dark = curve(P(*tip)) & m
        flow = lambda a, b, d=d: -np.pi / 2 + d * .75
        full, mat, v = tufts(m, 'fur', flow, 5.5, 1.3, 2.6, 11 + d, ('sock', dark), out=1)
        t, e = light(puff(m, 10, (1.5, 4)), 1., .1, base=.1)
        put(full, mat, t + v * .06, halo(full, v), .2)
        i = curve(P(*inn))
        t, e = light(-puff(i, 7, (1.5, 3)), .75, .2, base=.05)
        put(i, 'pink', t, 0)
        # long pale hair inside the ear
        hair = curve(P(*[(d * 30, -16), (d * 36, -28), (d * 41, -26), (d * 43, -12), (d * 36, -6)])) & i
        full, mat, v = tufts(hair, 'white', flow, 8, 1., 2.2, 14 + d, out=1)
        put(full & m, 'white', .5 - .1 * (d > 0) + v * .1, 0, .14, 1)


LOW = [(5, .5), (12, -5.6), (21, -10), (33, -10)], [2.6, 3.4, 3, .6]
HIGH = [(6, -8), (13, -15.5), (22, -18.5), (33, -11)], [2.4, 3.3, 2.9, .6]
SHOCK = [(5, -17), (13, -22), (23, -22), (33, -14)], [2, 3, 2.7, .6]
DOWN = ([(0, 45), (-6, 46.6), (-13, 46.6), (-19, 48), (-22, 49.6)], [.6, .9, 1, .9, .3]), ([(0, 45), (6, 46.2), (13, 46.4), (18, 47.8), (21, 49.4)], [.6, .9, .9, .8, .3])
MOODS = dict(
    star=dict(mouth=DOWN, teeth=[(-11.8, 46.6)], open=(0, 1.6), brow=(LOW, HIGH)),
    grand=dict(mouth=DOWN, teeth=[], open=(1.2, 0), low=1.2, look=-1, down=.4, brow=(HIGH, LOW)),
    hurt=dict(mouth=(([(0, 45), (-5, 45.4), (-10, 47), (-13, 49.6)], [.6, 1, .9, .3]), ([(0, 45), (5, 45), (10, 46.6), (13, 49.2)], [.6, 1, .9, .3])),
              teeth=[], open=(.6, .6), low=.6, look=4, brow=(LOW, LOW)),
    sulk=dict(mouth=(([(0, 45), (-7, 44.6), (-14, 45), (-20, 43.6)], [.6, .9, 1, .3]), ([(0, 45), (7, 47.4), (14, 49.6), (19, 52)], [.6, 1, 1, .3])),
              teeth=[(10, 48)], open=(0, 0), low=1.6, look=-2.4, down=.6, brow=(LOW, LOW)),
    shock=dict(mouth=(), gasp=True, teeth=[], open=(6, 6), down=1.6, brow=(SHOCK, SHOCK)),
    scorn=dict(mouth=(([(0, 45), (-6, 47), (-13, 49), (-19, 52)], [.6, .9, 1, .3]), ([(0, 45), (6, 44.6), (13, 42.6), (20, 39)], [.6, 1, 1.1, .3])),
               teeth=[(8, 44.4), (13, 42.8)], open=(1.4, 0), low=.8, look=4.6, down=1.4, brow=(HIGH, LOW)),
    leave=dict(mouth=DOWN, teeth=[], open=(0, 1.6), brow=(LOW, HIGH)),
)


SKULL = [(0, -36), (22, -33), (38, -20), (45, -4), (52, 10), (60, 22), (50, 27), (39, 33), (27, 38), (18, 47), (10, 55), (0, 57)]


def head(mood='star', bare=False):
    """bare: with no hat."""
    pts = SKULL + [(-a, b) for a, b in SKULL[-2:0:-1]]
    m = curve(P(*pts))
    h = puff(m, 26, (3, 7, 14))
    au = abs(U)
    g = bump(U, V, 0, 34, 14, 16, 17) + bump(U, V, 0, 12, 9, 24, 9)
    g += bump(au, V, 17, -13, 13, 6, 6) - bump(au, V, 19, 1, 9, 6, 6) + bump(au, V, 34, 17, 15, 11, 6)
    g += bump(au, V, 9, 39, 8, 8, 5)
    # white: the muzzle and the cheeks
    line = np.interp(au, [0, 5, 9, 14, 22, 32, 44, 60], [25, 22, 13, 10, 11, 13, 11, 7])
    white = m & (V > line)
    x0, y0 = P((0, 20))[0]
    full, mat, v = tufts(m, 'fur', away(x0, y0), 7, 1.25, 2.6, 3, ('white', white), out=1)
    t, e = light(h + g * K, 1.12, .08, base=.1, soft=.7)
    calm = np.clip(np.hypot(U / 25, (V - 34) / 22) ** 3, .12, 1.1)       # short hair on the muzzle
    t += v * .06 * calm
    # white fur throws light back into its own shadow
    pale = mat == IX['white']
    t = np.where(pale, .5 + .62 * (t - .1) + .08 * bump(U, V, 0, 44, 16, 9, 1), t)
    fold = [limb(P((d * 8, 23), (d * 17, 26), (d * 24, 33), (d * 26, 41)), [.8, 1.5, 1.5, .6])[0] for d in (-1, 1)]
    t -= .2 * pale * blur(fold[0] | fold[1], .9)        # where the muzzle starts
    t += pale * (.15 * bump(U, V, -10, 35, 7, 6, 1) + .13 * bump(U, V, 8, 36, 6, 6, 1) + .1 * bump(U, V, -3, 52, 9, 3, 1))
    # under the hat and beside the muzzle it is darker
    if not bare:
        t -= .3 * np.exp(-np.clip(V + 29 - .002 * U * U, 0, None) / 5)
    t -= .12 * bump(au, V, 15, 28, 5, 14, 1) * (au > 9)
    t += .05 * bump(U, V, 0, 6, 5, 20, 1)
    put(full, mat, t, halo(full, v), .36, 3.5)
    face(MOODS[mood])


def face(mood):
    # mouth: long, and down at both ends, with one tooth
    for path, wide in (([(0, 41), (0, 45)], .7), *mood['mouth']):
        m, h, s, q = limb(P(*path), wide)
        T[:] -= blur(m, 1.4) * .2
        put(m, 'ink', .28)
    if mood.get('gasp'):
        m = curve(P((-9, 48), (-4, 45), (4, 45), (9, 48), (7, 54.6), (0, 56.6), (-7, 54.6)))
        put(m, 'ink', .24, 0, .3, 1)
        put(curve(P((-6, 53), (0, 50.4), (6, 53), (4, 56), (-4, 56))) & m, 'pink', .66)
    else:
        m, h, s, q = limb(P((-8, 51.5), (0, 52.5), (8, 51.5)), [.5, 1.2, .5])
        dim(blur(m, .8), -.1)
    for x, y in mood['teeth']:
        put(poly(P((x - 2.6, y), (x + 2.2, y), (x, y + 6))), 'ivory', .95, 0, .3, .7)
    # nose
    m = curve(P((-9.5, 27), (-5, 24), (0, 23.6), (5, 24), (9.5, 27), (7.4, 32.5), (3, 36.6), (0, 38.4), (-3, 36.6), (-7.4, 32.5)))
    t, e = light(puff(m, 9, (1, 2.4)), .55, 0, .3, base=.06)
    put(m, 'ink', t * .7, e * .8, .34, 1.4)
    x, y = P((-3.4, 26.8))[0]
    put(oval(x, y, 2.3, 1.1), 'ink', .84)
    put(oval(x - .7, y - .2, 1.2, .7), 'ink', .99)
    for d in (-1, 1):
        put(oval(*P((d * 4, 32.4))[0], 1.5, 1.1), 'ink', 0)
        eye(d, mood)


def eye(d, mood):
    f = lambda *p: P(*[(d * a, b) for a, b in p])
    au = U * d
    up = mood['open'][d > 0]        # the eye under a high brow is a little more open
    low = mood.get('low', 0)        # how far the lids are down
    rim = curve(f((9, 5), (12, -1), (19, -4 - up), (27, -3), (30.5, -1), (28, 4), (20, 7), (13, 7)))
    put(rim, 'ink', .24, 0, .34, 2)
    ball = curve(f((11, 4.4), (13.5, -1), (19, -4 - up), (25.6, -3), (28.4, 0), (25.8, 3.8), (19.6, 6), (13.8, 5.8)))
    if up > 4:
        rim, ball = (curve(f(*[(19.5 + r * np.cos(a), -.5 + (r + 1) * np.sin(a)) for a in np.arange(12) * np.pi / 6])) for r in (11, 9.4))
        put(rim, 'ink', .24)
    put(ball, 'eye', .8 - .012 * au)
    x, y = f((18.4 + d * mood.get('look', 0), 1.4 + mood.get('down', 0)))[0]
    iris = ball & oval(x, y, 5, 5.2)
    put(iris, 'eye', .3 + .085 * (Y - y + 2) + .03 * abs(X - x))
    put(ball & oval(x, y, 1.6, 4.6), 'ink', 0)
    T[:] -= ball * np.clip(.42 - .13 * (V + 1.6 + up), 0, .4)
    put(ball & oval(x - 2.2, y - .3, 1.15, 1.1), 'ink', 1.)
    put(ball & oval(x + 2.3, y + 2.4, .7, .6), 'eye', 1.)
    if up < 4:
        heavy_lid(d, f, up, low)
    # bags under it
    for y, w, k in ((9.4, .8, -.24), (11, .9, .1), (13, .7, -.14)):
        m, h, s, q = limb(f((11.5, y - 1), (19, y + 1), (27, y - 2)), [.3, w, .3])
        dim(blur(m, .4), k)
    # the brow: one low, one high
    path, wide = mood['brow'][d > 0]
    high = path[1][1] < -12
    m, h, s, q = limb(f(*path), wide)
    def ang(a, b):
        near = abs(a - CX) < 15
        return -np.pi / 2 + d * ((1.0 if near else 1.75) if high else (.8 if near else 1.35))
    full, mat, v = tufts(m, 'sock', ang, 5, .95, 1.8, 21 + d, out=1)
    t, e = light(np.where(m, h, 0) * 1.3, .75, .15, base=.05)
    put(full, 'sock', t + v * .07 - .04, 0, .26, 1.2)


def heavy_lid(d, f, up, low):
    """It hides the top half of the eye."""
    lid = curve(f((7, 4.6), (9.5, -4), (18, -8.6 - up), (28, -7), (32.5, -1), (28.4, .1 - up + low), (19, -.6 - up + low), (12, 2.6 + low * .5)))
    t, e = light(puff(lid, 8, (1, 2)), 1., .1, base=.12)
    put(lid, 'fur', t - .1, e * .5, .2, 1)
    m, h, s, q = limb(f((8, 5), (12, 2.4 + low * .5), (19, -.5 - up + low), (28.4, 0 - up + low), (32, 1)), [.4, .8, .9, .9, .4])
    put(m, 'ink', .22)


def hat(lift=0):
    """lift: how far it is off his brow."""
    tilt = np.radians(-9)
    x0, y0 = P((-1, -30 - lift))[0]
    c, s = np.cos(tilt) * K, np.sin(tilt) * K
    Q = lambda *p: [(x0 + a * c - b * s, y0 + a * s + b * c) for a, b in p]
    u = ((X - x0) * c + (Y - y0) * s) / K / K
    v = (-(X - x0) * s + (Y - y0) * c) / K / K
    crown = curve(Q((-30, 2), (-31, -14), (-27, -29), (-15, -39), (0, -41), (15, -39), (27, -29), (31, -14), (30, 2), (0, 6)))
    h = puff(crown, 24, (3, 7, 12)) - bump(u, v, 4, -39, 9, 4, 3)
    t, e = light(h, .74, .03, .34, base=.08, soft=.8)
    put(crown, 'hat', t, e, .14)
    band = crown & (v > -10.5 + .0035 * u * u) & (v < 3)
    t, e = light(h, 1.0, .05, .16, base=.1, soft=.8)
    put(band, 'red', t - .14 * (v < -9.2 + .0035 * u * u) + .03 * (np.floor(v) % 2), e)
    # bow at the side of the band
    for p in ([(14, -9), (22, -12), (23, 0), (14, -3)], [(14, -8), (7, -11), (7, 0), (14, -3)]):
        b = curve(Q(*p))
        t, e = light(puff(b, 4, (.8, 1.6)), 1., .1, base=.1)
        put(b, 'red', t, e, .24, 1)
    put(curve(Q((12, -9), (16, -9), (16, -2), (12, -2))), 'red', .55, 0, .24, .8)
    # brim: a curled edge
    m, h, s, q = limb(Q((-46, -8), (-36, 0), (-18, 5), (0, 6.6), (18, 5), (36, 0), (46, -8)), [1.8, 3.8, 4.7, 4.9, 4.7, 3.8, 1.8])
    t, e = light(h * .9, .8, .05, .4, base=.07, soft=.6)
    put(m, 'hat', t, e, .36, 3, (0, 2))


# ---- the table ----------------------------------------------------------

def table():
    y0 = 153
    edge = y0 + .0004 * (X - 126) ** 2
    t = .26 + .34 * np.exp(-np.hypot((X - 70) / 90, (Y - y0) / 40) * 1.2) + .3 * np.exp(-abs(Y - edge - 1.4) * 1.1)
    put(Y > edge, 'wood', t, 0, .34, 3, (0, -1))
    d = np.hypot((X - 104) / 126, (Y - 166) / 24)
    t = .2 + .5 * np.exp(-d * d * 1.05) - .16 * np.exp(-(Y - edge - 4.5) / 1.5)
    put(Y > edge + 4.5, 'felt', t)


def rail():
    """The near edge of the table: the quiet place for a line of text."""
    put(Y >= 179, 'wood', np.where(Y < 180, .56 - .2 * abs(X - 100) / 150, np.where(Y < 181, .3, .13)))
    dim((Y >= 177.5) & (Y < 179), -.14)


def stack(x, y, n, name, lean=(0,)):
    rx, ry = 9.5, 3.3
    for k in range(n):
        cx = x + lean[k % len(lean)]
        cy = y - k * 3
        side = oval(cx, cy, rx, ry) | ((abs(X - cx) < rx) & (Y > cy - 3) & (Y < cy)) | oval(cx, cy - 3, rx, ry)
        q = np.clip((X - cx) / rx, -1, 1)
        a = np.arcsin(q)
        t = .12 + .62 * np.clip(np.cos(a + .75), 0, 1) + .03 * (k % 2)
        e = np.clip(q - .76, 0, 1) * 3
        put(side, name, t, e, .3 if k == 0 else 0, 2, (2.5, 1))
        put(side & (np.cos(a * 5 + k * 2.4) > .55), 'ivory', t + .12, e)
        dim(side & (Y > cy + ry * np.sqrt(np.clip(1 - q * q, 0, 1)) - 1), -.18)
    top = oval(cx, cy - 3, rx, ry)
    a = np.arctan2((Y - cy + 3) / ry, (X - cx) / rx)
    r = np.hypot((Y - cy + 3) / ry, (X - cx) / rx)
    t = .76 - .012 * (X - cx)
    put(top, name, t)
    put(top & (np.cos(a * 6) > .5) & (r > .62), 'ivory', t + .14)
    put(top & (r < .56), 'ivory', t + .1)
    put(top & (r < .4), name, t + .06)


def card(px, py, deg, k):
    c, s = np.cos(np.radians(deg)), np.sin(np.radians(deg))
    u = (X - px) * c + (Y - py) * s
    v = -(X - px) * s + (Y - py) * c
    hw, top, bot = 11, -47, -13
    inside = lambda e, r: (np.maximum(abs(u) - (hw - e - r), 0) ** 2 + np.maximum(np.maximum(v - bot + e, top + e - v) + r, 0) ** 2 < r * r)
    m = inside(0, 2)
    t = .86 - .03 * k - .006 * (u + hw) + .004 * (bot - v)
    put(m, 'ivory', t, 0, .42, 1.6, (1.6, .6))
    b = inside(2, 1)
    t = .7 - .03 * k - .006 * (u + hw)
    lat = np.minimum(abs((u + v) % 6 - 3), abs((u - v) % 6 - 3))
    put(b, 'red', t - .2 * (lat < .55))
    dim(b & ~inside(3.4, 1), .1)
    mid = lambda a, b: (abs(u) / a + abs(v - (top + bot) / 2) / b) < 1
    put(mid(5, 7.5), 'red', t + .12)
    put(mid(3.4, 5.4), 'yellow', .74 - .03 * k)
    put(mid(1.7, 2.8), 'red', t)
    dim(m & (u < -hw + 1), .12)


def sleeve(path, wide, lines, warm, mat='coat'):
    m, h, s, q = limb(path, wide)
    h = folds(h, lines)
    t, e = light(h, warm, .06, base=.09, soft=1.1)
    if mat == 'white':
        t = .4 + .62 * (t - .1)
    put(m, mat, t, e, .36, 3, (1, 2))


def fingers(list_, warm):
    for path, wide in list_:
        m, h, s, q = limb(path, wide)
        t, e = light(h * 1.1, warm, .1, .16, base=.1)
        put(m, 'sock', t, e, .34, 1)


def paw_fan():
    """The paw on the right, with his cards."""
    sleeve([(224, 128), (243, 148), (232, 163), (214, 158)], [8, 12, 10.5, 8.5],
           (([(234, 136), (226, 142), (218, 140)], 2, 3), ([(250, 152), (238, 154), (230, 150)], 1.6, -3)), 1.)
    for k, a in enumerate((-46, -23, 0, 23, 46)):
        card(202, 160, a, k)
    m, h, s, q = limb([(213, 149), (208, 166)], 3)
    t, e = light(h, 1., .1, base=.14)
    put(m, 'ivory', t, e, .3, 1.5)
    m = curve([(192, 144), (206, 141), (214, 148), (212, 162), (200, 165), (190, 158)])
    t, e = light(puff(m, 11, (1.5, 3)), 1., .1, .1, base=.1)
    put(m, 'sock', t, e, .3, 2)
    fingers([([(206, 144 + k * 5), (196, 143.5 + k * 5), (189, 145.5 + k * 4.6)], [3, 2.9, 2.5]) for k in (2, 1, 0)], 1.05)


def paw_lapel():
    """The paw on the left: it holds his lapel, as a great man does."""
    sleeve([(54, 122), (36, 146), (54, 157), (80, 147)], [13, 14, 12, 8.5],
           (([(28, 138), (40, 144), (52, 142)], 2, -4), ([(30, 148), (44, 150), (54, 145)], 2, 4), ([(56, 164), (62, 154), (62, 146)], 1.8, -3)), 1.05)
    m, h, s, q = limb([(78, 139), (84, 153)], 3)
    t, e = light(h, 1.05, .1, base=.14)
    put(m, 'ivory', t, 0, .3, 1.5)
    m = curve([(82, 138), (92, 133), (101, 137), (103, 146), (96, 152), (86, 152)])
    t, e = light(puff(m, 11, (1.5, 3)), 1., .1, .1, base=.1)
    put(m, 'sock', t, e, .34, 2)
    fingers([([(92, 149.5 - k * 4.6), (100, 149 - k * 4.8), (105.5, 146.5 - k * 4.6)], [3, 3, 2.4]) for k in (0, 1, 2)]
            + [([(90, 138), (95, 131), (99, 126)], [3, 2.8, 2.2])], 1.05)


# ---- to pixels ----------------------------------------------------------

SMALL = {'S': ('.####', '##...', '##...', '.###.', '...##', '...##', '####.'), 'A': ('.###.', '##.##', '##.##', '#####', '##.##', '##.##', '##.##'),
         'M': ('##...##', '###.###', '#######', '##.#.##', '##...##', '##...##', '##...##')}


def badge(a, x, y):
    """The name badge, in whole pixels."""
    w, h = 25, 14
    a[y + 1:y + h + 1, x + 1:x + w + 1] = (1, 0, 1)
    a[y:y + h, x:x + w] = (7, 7, 7)
    a[y:y + h, x + w - 1] = (4, 4, 5)
    a[y + h - 1, x:x + w] = (5, 4, 4)
    a[y + 1:y + 3, x + 1:x + w - 1] = (7, 1, 1)
    a[y + 1, x + 1:x + 9] = (7, 3, 2)
    a[y + h - 3:y + h - 1, x + 15:x + w - 1] = (6, 6, 6)
    at = x + 2
    for ch in 'SAM':
        for r, row in enumerate(SMALL[ch]):
            for k, bit in enumerate(row):
                if bit == '#':
                    a[y + 4 + r, at + k] = (1, 0, 1)
        at += len(row) + 2


def tidy(a, who):
    """A pixel with no neighbour of its own colour takes the nearest one beside it."""
    soft = np.isin(who, [IX[n] for n in ('fur', 'white', 'coat', 'hat', 'felt', 'wood', 'sock', 'red', 'yellow')])
    for _ in range(2):
        near = np.stack([np.roll(a, (dy, dx), (0, 1)) for dy in (-1, 0, 1) for dx in (-1, 0, 1) if dy or dx])
        same = np.stack([np.roll(who, (dy, dx), (0, 1)) for dy in (-1, 0, 1) for dx in (-1, 0, 1) if dy or dx]) == who
        gap = (abs(near - a) * (3, 4, 2)).sum(3)
        alone = soft & (gap > 0).all(0)
        gap = np.where(same, gap, 999)
        best = np.take_along_axis(near, gap.argmin(0)[None, :, :, None], 0)[0]
        a = np.where((alone & (gap.min(0) < 999))[:, :, None], best, a)
    return a


def pixels():
    n = len(NAMES)
    cell = lambda a: a.reshape(H, S, W, S).transpose(0, 2, 1, 3).reshape(H, W, S * S)
    m, t, r = cell(M), cell(np.clip(T, 0, .999)), cell(R)
    part = np.stack([(m == i).sum(2) for i in range(n)], 2)
    order = np.argsort(-part, 2, kind='stable')
    colour = np.zeros((2, H, W, 3), int)
    for k in range(2):
        who = order[:, :, k]
        here = m == who[:, :, None]
        c = np.maximum(here.sum(2), 1)
        tone, edge = (t * here).sum(2) / c, (r * here).sum(2) / c
        for i, name in enumerate(NAMES):
            f, e = np.array(FACE[name]), np.array(EDGE[name])
            w = who == i
            colour[k][w] = f[np.minimum((tone[w] * len(f)).astype(int), len(f) - 1)]
            cold = w & (edge > .34)
            colour[k][cold] = e[np.minimum(((edge[cold] - .34) / .2).astype(int), len(e) - 1)]
    colour[0] = tidy(colour[0], order[:, :, 0])
    share = np.take_along_axis(part, order[:, :, :2], 2)
    main, extra = colour
    # soften an edge only where the two things nearly share the pixel
    mix = share[:, :, 1] >= 5
    both = np.rint((main * share[:, :, :1] + extra * share[:, :, 1:2]) / np.maximum(share.sum(2), 1)[:, :, None]).astype(int)
    return np.where(mix[:, :, None], both, main)


def save(pictures, names):
    """Writes PNGs that share one palette, of up to 255 colours."""
    a = np.concatenate(pictures)
    a[(a[:, :, 0] == 7) & (a[:, :, 1] == 0) & (a[:, :, 2] >= 6)] = (7, 1, 6)     # this colour is transparent
    key = a[:, :, 0] * 64 + a[:, :, 1] * 8 + a[:, :, 2]
    used, count = np.unique(key, return_counts=True)
    keep = set(used[np.argsort(-count, kind='stable')][:255])
    near = {}
    rgb = lambda k: np.array((k // 64, k // 8 % 8, k % 8))
    for k in used:
        near[k] = k if k in keep else min(sorted(keep), key=lambda q: ((rgb(k) - rgb(q)) ** 2 * (3, 4, 2)).sum())
    slot = {k: i + (i >= 227) for i, k in enumerate(sorted(keep))}
    out = np.vectorize(lambda k: slot[near[k]])(key).astype(np.uint8)
    flat = [0] * 768
    for k, i in slot.items():
        flat[i * 3:i * 3 + 3] = [round(int(v) * 255 / 7) for v in rgb(k)]
    flat[227 * 3:227 * 3 + 3] = [255, 0, 255]
    os.makedirs('art/fox', exist_ok=True)
    for n, name in enumerate(names):
        im = Image.fromarray(out[n * H:(n + 1) * H], 'P')
        im.putpalette(flat)
        im.save(f'art/fox/{name}.png')
    print(f"{', '.join(names)}: {len(used)} colours, {len(slot)} in the palette")


def glint(a, x, y, r):
    """A star of light on something bright, in whole pixels."""
    for dx in range(-r, r + 1):
        for dy in range(-r, r + 1):
            d = abs(dx) + abs(dy)
            k = 1 - d / (r + 1) if dx == 0 or dy == 0 else (.45 if abs(dx) == abs(dy) == 1 else 0)
            if k > 0 and 0 <= y + dy < H and 0 <= x + dx < W:
                p = a[y + dy, x + dx]
                a[y + dy, x + dx] = np.rint(p + (7 - p) * min(1, k * 1.25))
