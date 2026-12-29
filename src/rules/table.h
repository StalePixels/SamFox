#ifndef TABLE_H
#define TABLE_H

/* What the rules ask of the screen. The screen has all of these functions. Each
 * one returns when the rules can go on, so it also has the waits, the moves of
 * the cards and the sounds. The state in rules.h is up to date at each call. */

#include <stdint.h>

/* The actions. The numbers are those of the original's words, so PASS is what
 * others call fold. */
#define ACT_PASS 0
#define ACT_CALL 1
#define ACT_RAISE 2
#define ACT_CHECK 3
#define ACT_ANTE 4
#define ACT_BET 5
#define ACT_PLAY 12             /* free for the screen, the rules never use it */
#define ACT_BUST 14

#define TABLE_QUIT 0xFF

/* A new hand: no cards, no actions, pot 0. */
void table_new_hand(void);

/* A card for a player, place 0 to 6. `down` is 1 when the other player does not
 * see it. Yours are always for you to see. */
void table_deal(uint8_t player, uint8_t place, uint8_t rank, uint8_t suit, uint8_t down);

/* The money of a player, or the pot, is different now. */
void table_money(uint8_t player);
void table_pot(void);

/* It is the turn of this player. */
void table_turn(uint8_t player);

/* A player does something. `amount` is what it costs, 0 for PASS and CHECK. */
void table_action(uint8_t player, uint8_t action, uint8_t amount);

/* The round of bets is finished: no action shows any more. */
void table_actions_clear(void);

/* Your choice from `n` actions, in the order that SPACE shows them. amounts[i]
 * is the cost of actions[i]. Returns the action, or TABLE_QUIT. */
uint8_t table_choose(const uint8_t *actions, const uint8_t *amounts, uint8_t n);

/* A player passed. The cards go. */
void table_out(uint8_t player);

/* The showdown: a card of a player goes to this place, face up. Places 0 and 1
 * have the two cards that do not count, 2 to 6 the best five. */
void table_show(uint8_t player, uint8_t place, uint8_t rank, uint8_t suit);

/* This player takes the pot, or a half of it, and the money is different now. After table_show, places 2 to 6
 * are the winning cards. With no showdown, the other player passed. */
void table_win(uint8_t player, uint16_t amount, uint8_t showdown);

/* Sam thinks. The rules call it often while they work, so that the screen can
 * keep something moving. It must be short. */
void table_think(void);

#endif
