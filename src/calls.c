/* The rules ask, and the screen answers in its own bank. Main memory. */
#include <stdint.h>
#include <string.h>

#include "mem/mem.h"
#include "rules/table.h"
#include "table/view.h"

#define TABLE_BANK 17

view_args_t view_args;

void view(uint8_t what)
{
    sp_far16_u8(view_call, what, SP_BANK16(TABLE_BANK));
}

void table_new_hand(void) { view(VIEW_NEW); }

void table_deal(uint8_t player, uint8_t place, uint8_t rank, uint8_t suit, uint8_t down)
{
    view_args.player = player;
    view_args.place = place;
    view_args.rank = rank;
    view_args.suit = suit;
    view_args.down = down;
    view(VIEW_DEAL);
}

void table_money(uint8_t player) { view_args.player = player; view(VIEW_MONEY); }
void table_pot(void) { view(VIEW_POT); }
void table_turn(uint8_t player) { view_args.player = player; view(VIEW_TURN); }

void table_action(uint8_t player, uint8_t action, uint8_t amount)
{
    view_args.player = player;
    view_args.action = action;
    view_args.amount = amount;
    view(VIEW_ACTION);
}

void table_actions_clear(void) { view(VIEW_CLEAR); }

uint8_t table_choose(const uint8_t *actions, const uint8_t *amounts, uint8_t n)
{
    memcpy(view_args.actions, actions, n);
    memcpy(view_args.amounts, amounts, n);
    view_args.n = n;
    view(VIEW_CHOOSE);
    return view_args.result;
}

void table_out(uint8_t player) { view_args.player = player; view(VIEW_OUT); }

void table_show(uint8_t player, uint8_t place, uint8_t rank, uint8_t suit)
{
    view_args.player = player;
    view_args.place = place;
    view_args.rank = rank;
    view_args.suit = suit;
    view(VIEW_SHOW);
}

void table_win(uint8_t player, uint16_t amount, uint8_t showdown)
{
    (void)amount;
    (void)showdown;
    view_args.player = player;
    view(VIEW_WIN);
}

void table_think(void) { }
