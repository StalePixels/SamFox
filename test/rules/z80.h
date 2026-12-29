#ifndef Z80_H
#define Z80_H
#include <stdint.h>

/* A small Z80 for the tests: all documented instructions, no timing, no
 * interrupts, ports read as 0xFF. */
typedef struct {
    uint8_t mem[65536];
    uint8_t a, f, b, c, d, e, h, l, a2, f2, b2, c2, d2, e2, h2, l2, i, r;
    uint16_t ix, iy, sp, pc;
} z80_t;

void z80_step(z80_t *z);
#endif
