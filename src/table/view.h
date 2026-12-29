#ifndef VIEW_H
#define VIEW_H

/* The card table and its sounds, in bank table. Main memory calls view_call
 * with sp_far16_u8, for each function of rules/table.h (src/calls.c). */

#include <stdint.h>

#define PAGE_DATA 43            /* what the screen needs of the player's file */
#define DATA 0x6000             /* where it is while the game runs: MMU3 */
#define DATA_FONT 0x0000        /* characters 32 to 127, 8 bytes each */
#define DATA_CARD 0x0300        /* the cells of a card, codes 0 to 0x3B */
#define DATA_TEXT 0x0500        /* the words, TEXT_FIRST to TEXT_END */
#define DATA_TUNE 0x0700        /* the tune, TUNE_FIRST and up */
#define DATA_POT 0x0D00         /* the word over the pot */
#define DATA_COLUMNS 0x0D10     /* of the 7 cards of SAM, of YOU, and both at the showdown */
#define TEXT_FIRST 0xEA41
#define TEXT_END 0xEBA0
#define TUNE_FIRST 0xFA64
#define TUNE_SIZE 1436
#define AT_TEXT(a) ((const uint8_t *)(DATA + DATA_TEXT + ((a) - TEXT_FIRST)))
#define AT_TUNE(a) ((const uint8_t *)(DATA + DATA_TUNE + ((a) - TUNE_FIRST)))

enum { VIEW_NEW, VIEW_DEAL, VIEW_MONEY, VIEW_POT, VIEW_TURN, VIEW_ACTION, VIEW_CLEAR,
       VIEW_CHOOSE, VIEW_OUT, VIEW_SHOW, VIEW_WIN, VIEW_ANY_KEY, VIEW_OPEN, VIEW_TUNE,
       VIEW_PICTURE };

#define VIEW_ASKS 0xFE          /* the result while the player chooses: a test waits for it */

typedef struct {
    uint8_t player, place, rank, suit, down, action, amount, n, result;
    uint8_t actions[4], amounts[4];
} view_args_t;
extern view_args_t view_args;   /* in main memory */
void view(uint8_t what);        /* in main memory: view_call in its bank */

void *view_call(uint8_t what);

/* sound.c */
void sound_action(uint8_t action, uint8_t raises);
void sound_win(void);          /* before a winner gets the pot */
void sound_key(void);
void sound_tune(void);          /* until a key */

uint8_t key_down(void);         /* 0: no key */
void frame_wait(uint8_t n);

#endif
