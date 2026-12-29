#include <stdio.h>
#include <stdlib.h>
#include "z80.h"

#define SF 0x80
#define ZF 0x40
#define HF 0x10
#define PF 0x04
#define NF 0x02
#define CF 0x01
#define HL ((uint16_t)(z->h << 8 | z->l))
#define DE ((uint16_t)(z->d << 8 | z->e))
#define BC ((uint16_t)(z->b << 8 | z->c))
#define M(x) z->mem[(uint16_t)(x)]

static uint8_t parity(uint8_t v) { v ^= v >> 4; v ^= v >> 2; v ^= v >> 1; return v & 1 ? 0 : PF; }
static uint8_t sz(uint8_t v) { return (v & SF) | (v ? 0 : ZF); }
static uint8_t f8(z80_t *z) { return M(z->pc++); }
static uint16_t rd(z80_t *z, uint16_t x) { return M(x) | M(x + 1) << 8; }
static void wr(z80_t *z, uint16_t x, uint16_t v) { M(x) = v; M(x + 1) = v >> 8; }
static uint16_t f16(z80_t *z) { uint16_t v = rd(z, z->pc); z->pc += 2; return v; }
static void push(z80_t *z, uint16_t v) { z->sp -= 2; wr(z, z->sp, v); }
static uint16_t pop(z80_t *z) { uint16_t v = rd(z, z->sp); z->sp += 2; return v; }

static uint8_t *reg(z80_t *z, int n, uint16_t *xy, uint8_t **hl)
{
    (void)xy;
    switch (n) {
    case 0: return &z->b;
    case 1: return &z->c;
    case 2: return &z->d;
    case 3: return &z->e;
    case 4: return hl[0];
    case 5: return hl[1];
    default: return &z->a;
    }
}

static int cond(z80_t *z, int n)
{
    static const uint8_t bit[4] = { ZF, CF, PF, SF };
    return !!(z->f & bit[n >> 1]) == (n & 1);
}

static void alu(z80_t *z, int op, uint8_t v)
{
    int r, c = z->f & CF;
    uint8_t a = z->a;

    switch (op) {
    case 0: case 1:
        r = a + v + (op ? c : 0);
        z->f = sz(r) | ((a ^ v ^ r) & HF) | ((~(a ^ v) & (a ^ r) & 0x80) ? PF : 0) | (r > 255 ? CF : 0);
        z->a = r;
        break;
    case 2: case 3: case 7:
        r = a - v - (op == 3 ? c : 0);
        z->f = sz(r) | ((a ^ v ^ r) & HF) | (((a ^ v) & (a ^ r) & 0x80) ? PF : 0) | NF | (r < 0 ? CF : 0);
        if (op != 7)
            z->a = r;
        break;
    case 4: z->a &= v; z->f = sz(z->a) | HF | parity(z->a); break;
    case 5: z->a ^= v; z->f = sz(z->a) | parity(z->a); break;
    default: z->a |= v; z->f = sz(z->a) | parity(z->a); break;
    }
}

static uint8_t rot(z80_t *z, int op, uint8_t v)
{
    int c = z->f & CF, o;

    switch (op) {
    case 0: o = v >> 7; v = v << 1 | o; break;
    case 1: o = v & 1; v = v >> 1 | o << 7; break;
    case 2: o = v >> 7; v = v << 1 | c; break;
    case 3: o = v & 1; v = v >> 1 | c << 7; break;
    case 4: o = v >> 7; v <<= 1; break;
    case 5: o = v & 1; v = v >> 1 | (v & 0x80); break;
    case 6: o = v >> 7; v = v << 1 | 1; break;
    default: o = v & 1; v >>= 1; break;
    }
    z->f = sz(v) | parity(v) | o;
    return v;
}

static uint16_t add16(z80_t *z, uint16_t a, uint16_t b)
{
    uint32_t r = a + b;

    z->f = (z->f & (SF | ZF | PF)) | (((a ^ b ^ r) >> 8) & HF) | (r >> 16 ? CF : 0);
    return r;
}

static void setpair(z80_t *z, int n, uint16_t v, uint16_t *xy)
{
    switch (n) {
    case 0: z->b = v >> 8; z->c = v; break;
    case 1: z->d = v >> 8; z->e = v; break;
    case 2: if (xy) *xy = v; else { z->h = v >> 8; z->l = v; } break;
    default: z->sp = v;
    }
}

static uint16_t getpair(z80_t *z, int n, uint16_t *xy)
{
    return n == 0 ? BC : n == 1 ? DE : n == 2 ? (xy ? *xy : HL) : z->sp;
}

static void bits(z80_t *z, uint8_t op, uint8_t *p)
{
    int y = op >> 3 & 7;

    switch (op >> 6) {
    case 0: *p = rot(z, y, *p); break;
    case 1: z->f = (z->f & CF) | HF | (*p >> y & 1 ? 0 : ZF | PF) | (y == 7 ? *p & SF : 0); break;
    case 2: *p &= ~(1 << y); break;
    default: *p |= 1 << y;
    }
}

static void bad(z80_t *z, const char *what)
{
    fprintf(stderr, "z80: %s near %04X\n", what, z->pc);
    exit(2);
}

static void ed(z80_t *z)
{
    uint8_t op = f8(z);
    int y = op >> 3 & 7, p = op >> 4 & 3;
    uint32_t r;
    uint16_t v, hl;

    if ((op & 0xC7) == 0x40) {
        uint8_t in = 0xFF, *hx[2] = { &z->h, &z->l };
        if (y != 6)
            *reg(z, y, 0, hx) = in;
        z->f = (z->f & CF) | sz(in) | parity(in);
    } else if ((op & 0xC7) == 0x41) {
        ;
    } else if ((op & 0xC7) == 0x42) {
        hl = HL;
        v = getpair(z, p, 0);
        if (op & 8) {
            r = hl + v + (z->f & CF);
            z->f = ((~(hl ^ v) & (hl ^ r) & 0x8000) ? PF : 0);
        } else {
            r = hl - v - (z->f & CF);
            z->f = (((hl ^ v) & (hl ^ r) & 0x8000) ? PF : 0) | NF;
        }
        z->f |= (r >> 8 & SF) | ((uint16_t)r ? 0 : ZF) | (((hl ^ v ^ r) >> 8) & HF) | (r >> 16 ? CF : 0);
        z->h = r >> 8;
        z->l = r;
    } else if ((op & 0xCF) == 0x43) {
        wr(z, f16(z), getpair(z, p, 0));
    } else if ((op & 0xCF) == 0x4B) {
        setpair(z, p, rd(z, f16(z)), 0);
    } else if (op == 0x44) {
        v = z->a;
        z->a = 0;
        alu(z, 2, v);
    } else if (op == 0x47) {
        z->i = z->a;
    } else if (op == 0x4F) {
        z->r = z->a;
    } else if (op == 0x57 || op == 0x5F) {
        z->a = op == 0x57 ? z->i : z->r;
        z->f = (z->f & CF) | sz(z->a);
    } else if (op == 0xB0 || op == 0xB8 || op == 0xA0 || op == 0xA8) {
        do {
            uint16_t s = HL, t = DE, n = BC - 1;
            int k = op & 8 ? -1 : 1;
            M(t) = M(s);
            setpair(z, 2, s + k, 0);
            setpair(z, 1, t + k, 0);
            setpair(z, 0, n, 0);
        } while ((op & 0x10) && BC);
        z->f = (z->f & (SF | ZF | CF)) | (BC ? PF : 0);
    } else {
        bad(z, "ED instruction");
    }
}

void z80_step(z80_t *z)
{
    uint8_t op = f8(z), *hx[2] = { &z->h, &z->l }, *plain[2] = { &z->h, &z->l }, t, *m = 0;
    uint16_t *xy = 0, v, at;
    int x, y, q, p, n;

    z->r = (z->r & 0x80) | ((z->r + 1) & 0x7F);
    if (op == 0xED) {
        ed(z);
        return;
    }
    if (op == 0xDD || op == 0xFD) {
        xy = op == 0xDD ? &z->ix : &z->iy;
        hx[1] = (uint8_t *)xy;      /* the Mac is little-endian */
        hx[0] = hx[1] + 1;
        op = f8(z);
    }
    x = op >> 6;
    y = op >> 3 & 7;
    n = op & 7;
    p = y >> 1;
    q = y & 1;
#define MEM() (m ? m : (m = &M(xy ? (uint16_t)(*xy + (int8_t)f8(z)) : HL)))
    if (op == 0xCB) {
        uint8_t *hl[2] = { &z->h, &z->l };
        if (xy) {
            MEM();
            op = f8(z);
            bits(z, op, m);
        } else {
            op = f8(z);
            bits(z, op, (op & 7) == 6 ? &M(HL) : reg(z, op & 7, 0, hl));
        }
        return;
    }
    if (x == 1) {
        if (op == 0x76)
            bad(z, "HALT");
        if (y == 6 || n == 6) {
            MEM();
            if (y == 6)
                *m = *reg(z, n, xy, plain);
            else
                *reg(z, y, xy, plain) = *m;
        } else {
            *reg(z, y, xy, hx) = *reg(z, n, xy, hx);
        }
        return;
    }
    if (x == 2) {
        alu(z, y, n == 6 ? *MEM() : *reg(z, n, xy, hx));
        return;
    }
    if (x == 0) {
        switch (n) {
        case 0:
            if (y == 0)
                return;
            if (y == 1) {
                t = z->a; z->a = z->a2; z->a2 = t;
                t = z->f; z->f = z->f2; z->f2 = t;
                return;
            }
            v = (int8_t)f8(z);
            if (y == 2 ? --z->b != 0 : y == 3 ? 1 : cond(z, y - 4))
                z->pc += v;
            return;
        case 1:
            if (q == 0) {
                setpair(z, p, f16(z), xy);
            } else {
                v = add16(z, xy ? *xy : HL, getpair(z, p, xy));
                setpair(z, 2, v, xy);
            }
            return;
        case 2:
            switch (y) {
            case 0: M(BC) = z->a; return;
            case 1: z->a = M(BC); return;
            case 2: M(DE) = z->a; return;
            case 3: z->a = M(DE); return;
            case 4: wr(z, f16(z), getpair(z, 2, xy)); return;
            case 5: setpair(z, 2, rd(z, f16(z)), xy); return;
            case 6: at = f16(z); M(at) = z->a; return;
            default: at = f16(z); z->a = M(at); return;
            }
        case 3:
            setpair(z, p, getpair(z, p, xy) + (q ? -1 : 1), xy);
            return;
        case 4: case 5: {
            uint8_t *r = y == 6 ? MEM() : reg(z, y, xy, hx);
            if (n == 4) {
                ++*r;
                z->f = (z->f & CF) | sz(*r) | (*r & 15 ? 0 : HF) | (*r == 0x80 ? PF : 0);
            } else {
                --*r;
                z->f = (z->f & CF) | sz(*r) | ((*r & 15) == 15 ? HF : 0) | (*r == 0x7F ? PF : 0) | NF;
            }
            return;
        }
        case 6:
            if (y == 6) {
                MEM();
                *m = f8(z);
            } else {
                *reg(z, y, xy, hx) = f8(z);
            }
            return;
        default:
            switch (y) {
            case 0: case 1: case 2: case 3:
                t = z->f & (SF | ZF | PF);
                z->a = rot(z, y, z->a);
                z->f = t | (z->f & CF);
                return;
            case 5: z->a = ~z->a; z->f |= HF | NF; return;
            case 6: z->f = (z->f & (SF | ZF | PF)) | CF; return;
            case 7: z->f = (z->f & (SF | ZF | PF)) | (z->f & CF ? HF : CF); return;
            default: bad(z, "DAA");
            }
        }
    }
    switch (n) {
    case 0:
        if (cond(z, y))
            z->pc = pop(z);
        return;
    case 1:
        if (q == 0) {
            v = pop(z);
            if (p == 3) {
                z->a = v >> 8;
                z->f = v;
            } else {
                setpair(z, p, v, xy);
            }
        } else if (p == 0) {
            z->pc = pop(z);
        } else if (p == 1) {
#define SWAP(i, j) t = z->i; z->i = z->j; z->j = t
            SWAP(b, b2); SWAP(c, c2); SWAP(d, d2); SWAP(e, e2); SWAP(h, h2); SWAP(l, l2);
        } else if (p == 2) {
            z->pc = getpair(z, 2, xy);
        } else {
            z->sp = getpair(z, 2, xy);
        }
        return;
    case 2:
        v = f16(z);
        if (cond(z, y))
            z->pc = v;
        return;
    case 3:
        switch (y) {
        case 0: z->pc = f16(z); return;
        case 2: f8(z); return;
        case 3: f8(z); z->a = 0xFF; return;
        case 4: v = rd(z, z->sp); wr(z, z->sp, getpair(z, 2, xy)); setpair(z, 2, v, xy); return;
        case 5: SWAP(d, h); SWAP(e, l); return;
        default: return;
        }
    case 4:
        v = f16(z);
        if (cond(z, y)) {
            push(z, z->pc);
            z->pc = v;
        }
        return;
    case 5:
        if (q) {
            v = f16(z);
            push(z, z->pc);
            z->pc = v;
        } else {
            push(z, p == 3 ? (uint16_t)(z->a << 8 | z->f) : getpair(z, p, xy));
        }
        return;
    case 6:
        alu(z, y, f8(z));
        return;
    default:
        push(z, z->pc);
        z->pc = y * 8;
    }
}
