/* Start-up, then the game. Interrupts stay off: nothing here needs them. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "layer2/layer2.h"
#include "mem/mem.h"
#include "spooge.h"
#include "scene.h"
#include "rules/rules.h"
#include "table/view.h"

#define RULES_BANK 16
#define WHITE_TITLE 255          /* the index of white in the palette of the title */
#define WHITE_FOX 255            /* and in that of the other pictures */

static orig_read_t piece;       /* a request for page disk is in main memory */
uint8_t game_seed;              /* of this game: a test reads it */
uint8_t game_state;             /* 1 title, 2 hand, 3 end of a hand, 4 to 9 picture 1 to 6, 0xFF card fault */

static uint8_t refresh(void) __naked   /* the register R: nobody can foresee it */
{
    __asm
    ld a, r
    ld l, a
    ret
    __endasm;
}

static uint8_t read(uint32_t pos, uint16_t len, uint8_t page, uint16_t off)
{
    piece.pos = pos;
    piece.len = len;
    piece.page = page;
    piece.off = off;
    return (uint8_t)(uint16_t)sp_far8_ptr(orig_read, &piece, SPO_PAGE_DISK);
}

/* What the game needs of the player's file: the font, the cells of a card, the
 * words, the tune and the tables of the poker player. Never the pictures. */
static uint8_t load(void)
{
    uint8_t i, bad;
    uint16_t at;

    bad = read(RULES_FILE_OFFSET(0x8690), 0x300, PAGE_DATA, DATA_FONT);
    bad |= read(RULES_FILE_OFFSET(0x6126), 0x1E0, PAGE_DATA, DATA_CARD);
    bad |= read(RULES_FILE_OFFSET(TEXT_FIRST), TEXT_END - TEXT_FIRST, PAGE_DATA, DATA_TEXT);
    bad |= read(RULES_FILE_OFFSET(0x64F5), 6, PAGE_DATA, DATA_POT);
    bad |= read(RULES_FILE_OFFSET(0x630C), 28, PAGE_DATA, DATA_COLUMNS);
    bad |= read(220, TUNE_SIZE, PAGE_DATA, DATA_TUNE);
    for (i = 0; i < RULES_PIECES; ++i) {
        at = (uint16_t)rules_tables + rules_pieces[i].at - 0x8000;
        bad |= read(RULES_FILE_OFFSET(rules_pieces[i].address), rules_pieces[i].length,
                    4 + (uint8_t)(at >> 13), at & 0x1FFF);
    }
    return bad;
}

static void picture(uint8_t n)
{
    if (scene_show(n) != SPO_OK)
        game_state = 0xFF;
    view_args.action = n == SCENE_TITLE ? WHITE_TITLE : WHITE_FOX;
    view(VIEW_PICTURE);
    view(VIEW_TUNE);
}

static void table_open(void)
{
    sp_l2_hide();
    view(VIEW_OPEN);
    sp_l2_show();
}

static void game(void)
{
    uint8_t i, n;

    game_state = 1;
    picture(SCENE_TITLE);
    game_seed = ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_L) ^ (uint8_t)(refresh() << 1);
    table_open();
    sp_far16_u8((sp_far16_u8_fn_t)rules_init, game_seed, SP_BANK16(RULES_BANK));
    for (;;) {
        game_state = 2;
        if ((uint8_t)(uint16_t)sp_far16((sp_far16_fn_t)rules_hand, SP_BANK16(RULES_BANK)) == RULES_QUIT)
            return;
        game_state = 3;
        view(VIEW_ANY_KEY);
        view(VIEW_TUNE);
        n = (uint8_t)(uint16_t)sp_far16((sp_far16_fn_t)rules_pictures, SP_BANK16(RULES_BANK));
        for (i = 1; i <= n; ++i) {
            game_state = 3 + i;
            picture(i);
        }
        table_open();
    }
}

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    if (load() != SPO_OK)
        game_state = 0xFF;
    sp_mmu_slot_map(3, PAGE_DATA);
    for (;;)
        game();
}
