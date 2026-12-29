/* The sounds, on the AY: the effects on the second chip, the tune on the first.
 * The pitches and the times are the original's, which has them on the speaker.
 * The CPU runs at 3.5 MHz while it counts them, and the game stops for an
 * effect, as the original does. */
#include <stdint.h>
#include <arch/zxn.h>
#include <z80.h>

#include "rules/table.h"
#include "view.h"

#define CHIP_TUNE 0xFF          /* both sides, first AY */
#define CHIP_EFFECTS 0xFE       /* both sides, second AY */

static void ay(uint8_t reg, uint8_t value)
{
    z80_outp(0xFFFD, reg);
    z80_outp(0xBFFD, value);
}

static void slow(void) { ZXN_NEXTREG(REG_TURBO_MODE, 0x00); }
static void fast(void) { ZXN_NEXTREG(REG_TURBO_MODE, 0x03); }

/* `times` halves of a wave. In the original one half is 26 T-states for each of
 * n, and 108 more. A period of the AY is 16 of those for a half. */
static void tone(uint8_t times, uint16_t n)
{
    uint16_t half = 26 * n + 108, period = half >> 4;

    z80_outp(0xFFFD, CHIP_EFFECTS);
    ay(0, (uint8_t)period);
    ay(1, (uint8_t)(period >> 8));
    ay(7, 0x3E);                /* tone on channel A, no noise */
    ay(8, 12);
    while (times--)
        z80_delay_tstate(half - 70);
}

static void silence(void)
{
    z80_outp(0xFFFD, CHIP_EFFECTS);
    ay(8, 0);
}

static void quiet(uint8_t n)    /* 13 ms for each */
{
    silence();
    while (n--)
        z80_delay_ms(13);
}

void sound_key(void)
{
    slow();
    tone(60, 100);
    silence();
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
                tone(1, n);
                n += step;
            } while ((uint8_t)n >= step);
        break;
    }
    silence();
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

/* --- the tune --------------------------------------------------------------
 *
 * The original plays its two voices on the speaker. Here each voice has a
 * channel of the AY. A count of 1 in the original's table is 192 T-states of
 * 3.5 MHz for a whole wave, and that is 6 in a period of the AY. */

#define VOLUME 11
#define STEP_WAITS 157          /* 183 ms, 26 x 256 turns of 96 T-states: a wait with its key check is 1.17 ms */
#define SILENCE 41              /* the note that is a rest */

static void voice(uint8_t channel, uint8_t note)
{
    uint16_t period = 6 * (uint16_t)*AT_TUNE(0xFB38 + (uint8_t)(note + 12));

    ay(channel << 1, (uint8_t)period);
    ay((channel << 1) + 1, (uint8_t)(period >> 8));
    ay(8 + channel, note == SILENCE ? 0 : VOLUME);
}

void sound_tune(void)
{
    const uint8_t *a = AT_TUNE(0xFB6E), *b = AT_TUNE(0xFDA0);
    uint8_t n;

    z80_outp(0xFFFD, CHIP_TUNE);
    ay(7, 0x3C);                /* tone on channels A and B, no noise */
    slow();
    while (!key_down()) {
        voice(0, *a);
        voice(1, *b);
        for (n = STEP_WAITS; n && !key_down(); --n)
            z80_delay_ms(1);
        if (*++a == 0x40)
            a = AT_TUNE(0xFB6E);
        if (*++b == 0x40)
            b = AT_TUNE(0xFDA0);
    }
    ay(8, 0);
    ay(9, 0);
    fast();
}
