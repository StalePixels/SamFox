/* The sounds, with the original's times. The CPU runs at 3.5 MHz for them, and
 * the game stops for each one, as the original does. */
#include <stdint.h>
#include <arch/zxn.h>
#include <z80.h>

#include "rules/table.h"
#include "view.h"

static uint8_t speaker;

/* Turns the speaker over after 26 T-states for each of `n`. */
static void half(uint16_t n) __z88dk_fastcall __naked
{
    (void)n;
    __asm
half_loop:
    dec hl
    ld a, h
    or l
    jr nz, half_loop
    ld a, (_speaker)
    xor 0x10
    ld (_speaker), a
    out (0xFE), a
    ret
    __endasm;
}

static void slow(void) { ZXN_NEXTREG(REG_TURBO_MODE, 0x00); }
static void fast(void) { ZXN_NEXTREG(REG_TURBO_MODE, 0x03); }

static void tone(uint8_t times, uint16_t n)
{
    while (times--)
        half(n);
}

static void quiet(uint8_t n)    /* 13 ms for each */
{
    while (n--)
        z80_delay_ms(13);
}

void sound_key(void)
{
    slow();
    tone(60, 100);
    fast();
}

void sound_action(uint8_t action, uint8_t raises)
{
    uint16_t n;
    uint8_t i, step, more;

    slow();
    switch (action) {
    case ACT_ANTE:
        tone(30, 150);
        break;
    case ACT_CHECK:
        tone(40, 255);
        break;
    case ACT_CALL:
        tone(100, 133);
        tone(50, 200);
        break;
    case ACT_BET:
    case ACT_RAISE:
        n = 120 - (action == ACT_RAISE ? 3 * (raises + 1) : 0);
        for (i = 0; i < 3; ++i) {
            tone(40, n);
            quiet(2);
        }
        break;
    case ACT_PASS:
        n = 150;
        more = 4;
        for (step = 6; step < 70; step += more++)
            do {
                half(n);
                n += step;
            } while ((uint8_t)n >= step);
        break;
    }
    fast();
}

void sound_win(void)
{
    uint8_t i;
    uint16_t n;

    slow();
    for (i = 0; i < 2; ++i)
        for (n = 150; n != 50; n -= 5) {
            tone(25, n);
            quiet(1);
        }
    fast();
}

/* --- the tune -------------------------------------------------------------- */

static uint8_t period_a, period_b, length;

/* One step of both voices: 256 x `length` turns of 96 T-states. A voice turns
 * the speaker over when its count ends. A period of 0 is silence. */
static void step(void) __naked
{
    __asm
    ld a, (_period_a)
    ld d, a
    ld e, a
    ld a, (_period_b)
    ld h, a
    ld l, a
    ld a, (_length)
    ld c, a
    ld b, 0
step_loop:
    dec e
    jr nz, step_a
    ld e, d
    ld a, d
    or a
    jr z, step_b
    ld a, (_speaker)
    xor 0x10
    ld (_speaker), a
    out (0xFE), a
    jr step_b
step_a:
    ld a, (0)
    ld a, (0)
step_b:
    dec l
    jr nz, step_c
    ld l, h
    ld a, h
    or a
    jr z, step_d
    ld a, (_speaker)
    xor 0x10
    ld (_speaker), a
    out (0xFE), a
    jr step_d
step_c:
    ld a, (0)
    jr step_d
step_d:
    djnz step_loop
    dec c
    jr nz, step_loop
    ret
    __endasm;
}

static uint8_t period(uint8_t note)
{
    return note == 41 ? 0 : *AT_TUNE(0xFB38 + (uint8_t)(note + 12));
}

void sound_tune(void)
{
    const uint8_t *a = AT_TUNE(0xFB6E), *b = AT_TUNE(0xFDA0);

    length = -*AT_TUNE(0xFA87);
    slow();
    while (!key_down()) {
        period_a = period(*a);
        period_b = period(*b);
        step();
        if (*++a == 0x40)
            a = AT_TUNE(0xFB6E);
        if (*++b == 0x40)
            b = AT_TUNE(0xFDA0);
    }
    fast();
}
