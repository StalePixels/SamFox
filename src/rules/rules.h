#ifndef RULES_H
#define RULES_H

/* The rules of the game: seven-card stud for two, and the computer player.
 * They change the state here, tell the screen through table.h, and never draw
 * or read a key. docs/map.md has every rule. */

#include <stdint.h>

#define PLAYERS 2
#define YOU 0
#define SAM 1

#define CARDS 7                 /* a player's places, 0 to 6 */
#define RANK_MIN 3              /* a rank is 3, the two, to 15, the ace */
#define RANK_MAX 15
#define SUIT_MIN 3              /* a suit is 3 to 6, in the order of the font */
#define SUIT_MAX 6

/* What the rules read from the player's file. Before rules_init, the bytes of
 * each piece go to rules_tables + at. The place in the file is
 * RULES_FILE_OFFSET(address). */
typedef struct {
    uint16_t address;           /* where the original has it */
    uint16_t length;
    uint16_t at;
} rules_piece_t;

#define RULES_FILE_OFFSET(address) (1660U + ((address) - 0x4000U))
#define RULES_PIECES 11
#define RULES_TABLES_SIZE 575
extern const rules_piece_t rules_pieces[RULES_PIECES];
extern uint8_t rules_tables[RULES_TABLES_SIZE];

typedef struct {
    uint16_t money;
    uint8_t bust;               /* had to pay more than the money */
    uint8_t out;                /* folded, or lost at the showdown */
    uint8_t paid;               /* in this round of bets */
    uint8_t cards;              /* how many are dealt */
    uint8_t rank[8];            /* 0: no card. The last one is always 0 */
    uint8_t suit[8];
} rules_player_t;

typedef struct {
    rules_player_t player[PLAYERS];
    uint16_t pot;
    uint8_t round;              /* cards that each player has, 0 to 7 */
    uint8_t in;                 /* players that are not out */
    uint8_t turn;               /* YOU or SAM */
    uint8_t over;               /* a player is bust: the next hand is a new game */
    uint16_t seed;
} rules_state_t;

extern rules_state_t rules;     /* the screen reads it, only the rules write it */

/* Starts a game. The seed is any byte that the player cannot foresee. */
void rules_init(uint8_t seed);

#define RULES_DONE 0
#define RULES_QUIT 1            /* table_choose gave TABLE_QUIT */

/* Plays one hand, from the antes to the payment. When a player is bust from the
 * hand before, it starts a new game first. */
uint8_t rules_hand(void);

/* How many of Sam's pictures show after a hand, 1 to 6, from your money. */
uint8_t rules_pictures(void);

#endif
