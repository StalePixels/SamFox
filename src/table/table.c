/* The card table: 32 x 24 cells of 8 x 8 pixels, on Layer 2, where the original
 * has them. A drawing changes the wanted cells, and show() draws the ones that
 * are not on the screen yet. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <z80.h>

#include "rules/rules.h"
#include "rules/table.h"
#include "view.h"

#define COLS 32
#define ROWS 24
#define CELLS (COLS * ROWS)

/* A cell: 0 is the cloth, 32 to 127 a character, FRONT + n and BACK + n a card. */
#define FRONT 128
#define BACK 192

/* A colour: ink in bits 0 to 2, paper in 3 to 5, bright in 6, as the original. */
#define RED_WORD 0x17
#define BLUE_WORD 0x0F
#define YELLOW 0x46
#define GREEN 0x44
#define MAGENTA 0x43
#define WHITE 0x47

/* Palette indexes from 16 up. */
#define CLOTH 16
#define CLOTH_DARK 17
#define BACK_RED 18
#define BACK_DARK 19
#define BACK_LINE 20
#define BACK_FUR 21

static uint8_t cell[CELLS], ink[CELLS], shown[CELLS], shown_ink[CELLS];
static uint8_t under[CELLS], under_ink[CELLS];
static uint8_t raises;
static uint8_t layer = 0x02;     /* port 0x123B: 2 shows Layer 2, 0 while the table opens */

static const uint8_t card_row[2] = { 14, 2 };
static const uint8_t word_row[2] = { 22, 0 }, word_col[2] = { 24, 0 };
static const uint8_t money_row[2] = { 12, 10 };

/* RRRGGGBB of the 8 colours, normal and bright, then of the table. */
static const uint8_t colours[22] = {
    0x00, 0x02, 0xA0, 0xA2, 0x14, 0x16, 0xB4, 0xB6, 0x00, 0x03, 0xE0, 0xE7, 0x1C, 0x1F, 0xFC, 0xFF,
    0x0C, 0x08, 0xA0, 0x60, 0xFA, 0xEC
};

/* The back of a card, 32 x 56: a quarter turn of a net, and the face of a fox.
 * One character for a pixel. */
static const char *const fox[16] = {
    "o..............o", "oo............oo", "ooo..........ooo", "oooo........oooo",
    "oooooooooooooooo", "oooooooooooooooo", "oookkooooookkooo", "oookkooooookkooo",
    "oooooooooooooooo", "wwooooooooooooww", "wwwwoooooooowwww", ".wwwwwookoowwww.",
    "..wwwwwkkwwwww..", "...wwwwkkwwww...", ".....wwwwww.....", ".......ww......."
};

void frame_wait(uint8_t n)
{
    for (; n; --n) {
        while (ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_L) != 200)
            ;
        while (ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_L) == 200)
            ;
    }
}

static uint8_t back_pixel(uint8_t x, uint8_t y)
{
    char c;

    if (x == 0 || x == 31 || y == 0 || y == 55)
        return BACK_LINE;
    if (x == 1 || x == 30 || y == 1 || y == 54)
        return BACK_RED;
    if (x >= 8 && x < 24 && y >= 20 && y < 36) {
        c = fox[y - 20][x - 8];
        if (c == 'o')
            return BACK_FUR;
        if (c == 'k')
            return 0;
        if (c == 'w')
            return 15;
    }
    return ((x + y) & 7) == 0 || ((x - y) & 7) == 0 ? BACK_DARK : BACK_RED;
}

static void cell_draw(uint8_t row, uint8_t col, uint8_t code, uint8_t colour)
{
    uint8_t *to = (uint8_t *)(((uint16_t)(row & 7) << 11) | (col << 3));
    const uint8_t *from;
    uint8_t x, y, bits, on, off;

    z80_outp(0x123B, (row & 0x18) << 3 | 0x01 | layer);     /* that third, for writes */
    if (code >= BACK) {
        code -= BACK;
        for (y = 0; y < 8; ++y, to += 248)
            for (x = 0; x < 8; ++x)
                *to++ = back_pixel(((code & 3) << 3) + x, ((code >> 2) << 3) + y);
    } else {
        on = (colour & 7) | (colour >> 3 & 8);
        off = (colour >> 3 & 7) | (colour >> 3 & 8);
        if (!code || (code < FRONT && !(colour & 0x38)))
            off = 0xFF;                             /* the cloth shows */
        from = code >= FRONT ? (const uint8_t *)(DATA + DATA_CARD) + ((code - FRONT) << 3)
                             : (const uint8_t *)(DATA + DATA_FONT) + ((uint16_t)(code - 32) << 3);
        for (y = 0; y < 8; ++y, to += 248) {
            bits = code ? from[y] : 0;
            for (x = 0; x < 8; ++x, bits <<= 1)
                *to++ = bits & 0x80 ? on : off != 0xFF ? off : (x ^ y) & 3 ? CLOTH : CLOTH_DARK;
        }
    }
    z80_outp(0x123B, layer);
}

static void show(void)
{
    uint16_t i;

    for (i = 0; i < CELLS; ++i)
        if (cell[i] != shown[i] || ink[i] != shown_ink[i]) {
            shown[i] = cell[i];
            shown_ink[i] = ink[i];
            cell_draw((uint8_t)(i >> 5), (uint8_t)i & 31, cell[i], ink[i]);
        }
}

static void put(int8_t row, uint8_t col, uint8_t code, uint8_t colour)
{
    uint16_t i;

    if (row < 0 || row >= ROWS || col >= COLS)
        return;
    i = ((uint16_t)row << 5) + col;
    if (code == ' ' && !(colour & 0x38))
        code = colour = 0;
    cell[i] = code;
    ink[i] = colour;
}

/* A text of the original. 10 comes before a colour, 0 ends it. The last two
 * characters before the first colour are the amount, when there is one. */
static void text(uint8_t row, uint8_t col, const uint8_t *s, uint8_t colour, uint8_t amount)
{
    uint8_t c, left = 0;

    if (amount)
        while (s[left] != 10)
            ++left;
    for (; (c = *s) != 0; ++s) {
        if (c == 10) {
            colour = *++s;
            continue;
        }
        if (left == 2)
            c = amount > 9 ? '0' + amount / 10 : ' ';
        else if (left == 1)
            c = '0' + amount % 10;
        if (left)
            --left;
        put(row, col++, c, colour);
    }
}

/* A word of the chain at 0xEADD. */
static void word_at(uint8_t row, uint8_t col, uint8_t n, uint8_t colour, uint8_t amount)
{
    const uint8_t *p = AT_TEXT(0xEADD);
    while (*p != n)
        p = AT_TEXT(p[1] | (uint16_t)p[2] << 8);
    text(row, col, p + 3, colour, amount);
}

/* The place for the name and the bets of a player. */
static void word(uint8_t player, uint8_t n, uint8_t colour, uint8_t amount)
{
    uint8_t i;

    for (i = 0; i < 8; ++i)         /* the word before can be longer */
        put(word_row[player], word_col[player] + i, 0, 0);
    word_at(word_row[player], word_col[player], n, colour, amount);
}

static void number(uint8_t row, uint8_t col, uint16_t n, uint8_t colour)
{
    uint8_t digit[5], i;

    for (i = 5; i; ) {
        digit[--i] = '0' + n % 10;
        n /= 10;
    }
    for (i = 0; i < 4 && digit[i] == '0'; ++i)
        digit[i] = ' ';
    for (i = 0; i < 5; ++i)
        put(row, col + i, digit[i], colour);
}

static void card(int8_t row, uint8_t col, uint8_t rank, uint8_t suit, uint8_t colour)
{
    uint8_t r, c, code;

    for (r = 0; r < 7; ++r)
        for (c = 0; c < 4; ++c) {
            if (!rank)
                code = BACK + (r << 2) + c;
            else if (r == 0 || r == 6)
                code = FRONT + (c == 0 || c == 3 ? rank + 0x0F : r ? 0x3A : 0x37);
            else if (r == 1 || r == 5)
                code = FRONT + (c == 0 || c == 3 ? suit + 0x0B : 0x3B);
            else
                code = FRONT + (c == 0 ? 0x38 : c == 3 ? 0x39 : 0x1E + 6 * (suit - 3) + ((r - 2) << 1) + c);
            put(row + r, col + c, code, colour);
        }
}

/* A card comes from the middle of the edge: first up or down, then along. */
static void slide(uint8_t player, uint8_t col, uint8_t rank, uint8_t suit, uint8_t colour)
{
    int8_t row = player == YOU ? 23 : -6, to = card_row[player];
    uint8_t x = 13;

    memcpy(under, cell, CELLS);
    memcpy(under_ink, ink, CELLS);
    for (;;) {
        card(row, x, rank, suit, colour);
        show();
        if (row == to && x == col)
            return;
        frame_wait(1);
        memcpy(cell, under, CELLS);
        memcpy(ink, under_ink, CELLS);
        if (row < to)
            ++row;
        else if (row > to)
            --row;
        else if (x < col)
            ++x;
        else
            --x;
    }
}

/* The column of a card, from the original's own table. */
static uint8_t column(uint8_t player, uint8_t place, uint8_t showdown)
{
    return ((const uint8_t *)(DATA + DATA_COLUMNS))[place + (player == YOU ? 7 : 0) + (showdown ? 14 : 0)];
}

static uint8_t card_colour(uint8_t suit, uint8_t dim)
{
    return (suit == 4 || suit == 5 ? 2 : 0) | (dim ? 0x38 : 0x78);
}

static uint8_t row_bits(uint8_t high)
{
    return ~z80_inp((uint16_t)high << 8 | 0xFE) & 0x1F;
}

uint8_t key_down(void)
{
    return row_bits(0x00);
}

static void key_press(void)     /* a key goes down; the caller reads which */
{
    while (!key_down())
        ;
    frame_wait(1);
}

static void key_release(void)
{
    while (key_down())
        ;
    frame_wait(1);
}

/* Q was pressed. Returns 1 when the player is sure. */
static uint8_t sure(void)
{
    uint8_t yes;

    text(23, 0, AT_TEXT(0xEA44), WHITE, 0);
    show();
    key_release();
    key_press();
    yes = row_bits(0xDF) & 0x10;
    sound_key();
    text(23, 0, AT_TEXT(0xEA5D), 0, 0);
    show();
    key_release();
    return yes;
}

static void choose(void)
{
    uint8_t i = 0;

    key_release();
    view_args.result = VIEW_ASKS;
    for (;;) {
        word(YOU, view_args.actions[i], RED_WORD, view_args.amounts[i]);
        show();
        key_press();
        if (row_bits(0xBF) & 0x01) {
            view_args.result = view_args.actions[i];
            break;
        }
        if (row_bits(0xFB) & 0x01) {
            if (sure()) {
                view_args.result = TABLE_QUIT;
                break;
            }
        } else if (row_bits(0x7F) & 0x01) {
            sound_key();
            if (++i == view_args.n)
                i = 0;
        }
        key_release();
    }
    sound_key();
    key_release();
}

static void name(uint8_t player)
{
    word(player, 8 + player, BLUE_WORD, 0);
}

/* WORKAROUND(z88dk array-same-index-one-read): the plain form has both places in
 * the call, from two arrays. zsdcc can read one of them for both. */
static void money(uint8_t player, uint8_t colour)
{
    uint8_t col = player == YOU ? 27 : 1;

    number(money_row[player], col, rules.player[player].money, colour);
}

static void open(void)
{
    uint8_t i;

    ZXN_NEXTREG(REG_PALETTE_CONTROL, RPC_SELECT_LAYER_2_PALETTE_0);
    ZXN_NEXTREG(REG_PALETTE_INDEX, 0);
    for (i = 0; i < 22; ++i)
        ZXN_NEXTREGA(REG_PALETTE_VALUE_8, colours[i]);
    memset(cell, 0, CELLS);
    memset(ink, 0, CELLS);
    memset(shown, 0xFF, CELLS);
    layer = 0;                      /* the picture before is gone until all is drawn */
    show();
    layer = 0x02;
}

/* The line under a picture of Sam, in the white of the picture's own palette. */
static void picture_line(void)
{
    const uint8_t *s = AT_TEXT(0xEA78);
    uint8_t col = 5, y, x, bits;
    uint8_t *to;

    z80_outp(0x123B, 0x83);
    for (; *s; ++s, ++col)
        for (y = 0; y < 8; ++y) {
            to = (uint8_t *)((uint16_t)(56 + y) << 8 | col << 3);
            bits = ((const uint8_t *)(DATA + DATA_FONT))[((uint16_t)(*s - 32) << 3) + y];
            for (x = 0; x < 8; ++x, bits <<= 1, ++to)
                if (bits & 0x80)
                    *to = view_args.action;
        }
    z80_outp(0x123B, 0x02);
}

void *view_call(uint8_t what)
{
    uint8_t p = view_args.player, i;

    switch (what) {
    case VIEW_OPEN:
        open();
        return 0;
    case VIEW_NEW:
        memset(cell, 0, CELLS);
        memset(ink, 0, CELLS);
        raises = 0;
        text(10, 15, (const uint8_t *)(DATA + DATA_POT), 0, 0);
        number(12, 14, rules.pot, YELLOW);
        for (i = 0; i < PLAYERS; ++i) {
            name(i);
            money(i, YELLOW);
        }
        break;
    case VIEW_DEAL:
        i = view_args.down && p == SAM;
        slide(p, column(p, view_args.place, 0), i ? 0 : view_args.rank, view_args.suit,
              i ? 0 : card_colour(view_args.suit, view_args.down));
        break;
    case VIEW_SHOW:
        slide(p, column(p, view_args.place, 1), view_args.rank, view_args.suit, card_colour(view_args.suit, 0));
        break;
    case VIEW_MONEY:
        money(p, YELLOW);
        break;
    case VIEW_POT:
        number(12, 14, rules.pot, YELLOW);
        break;
    case VIEW_TURN:
        name(p);
        break;
    case VIEW_ACTION:
        if (view_args.action == ACT_BUST) {     /* in the place of the money, with no sound */
            number(money_row[p], p == YOU ? 27 : 1, 0, 0);
            word_at(money_row[p], p == YOU ? 27 : 1, ACT_BUST, RED_WORD, 0);
            break;
        }
        word(p, view_args.action, RED_WORD, view_args.amount);
        show();
        sound_action(view_args.action, raises);
        if (view_args.action == ACT_RAISE)
            ++raises;
        break;
    case VIEW_CLEAR:
        raises = 0;
        name(YOU);
        name(SAM);
        break;
    case VIEW_CHOOSE:
        choose();
        break;
    case VIEW_OUT:
        for (i = 0; i < rules.player[p].cards; ++i)
            card(card_row[p], column(p, i, 0), 0, 0, 0);
        break;
    case VIEW_WIN:
        sound_win();
        money(p, GREEN);                        /* the money of the winner stays green */
        break;
    case VIEW_ANY_KEY:
        text(23, 5, AT_TEXT(0xEA76), WHITE, 0);
        show();
        break;
    case VIEW_PICTURE:
        picture_line();
        return 0;
    case VIEW_TUNE:
        sound_tune();
        key_release();
        return 0;
    }
    show();
    return 0;
}
