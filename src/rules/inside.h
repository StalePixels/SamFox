#ifndef RULES_INSIDE_H
#define RULES_INSIDE_H

/* Shared by the files of the rules only. Names in docs/map.md. */

#include <stdint.h>
#include "rules.h"
#include "table.h"

#define PAIRS 169               /* 13 x 13 pairs of hidden cards, high rank first */
#define SUITS 16                /* 4 x 4 pairs of hidden suits */

/* Where each piece of the player's file is in rules_tables. */
#define AT_CLASS 0
#define AT_DEAL 9
#define AT_SEED 21
#define AT_ODDS 22
#define AT_LIMIT 500
#define AT_DRAW 505
#define AT_MARGIN 552
#define AT_CASH 557
#define AT_START 563
#define AT_SUIT 567
#define AT_ROW_END 568
/* An address of the original in the odds. */
#define ODDS(address) ((address) - 0x6F90 + AT_ODDS)
#define TAB(at) rules_tables[at]

/* What the table can know of a player, and what the computer thinks. */
typedef struct {
    uint16_t cash;              /* how freely this player bets */
    uint8_t cash_call;
    uint8_t seen_rank[13];      /* cards that this player sees */
    uint8_t seen_suit[4];
    uint16_t expect;            /* mean strength */
    uint16_t flush;             /* best flush that can be there */
    uint16_t shown;             /* strength of what shows */
    uint8_t shown_pair;         /* seen() reads from here to spare, in this order */
    uint8_t raises;
    uint8_t raised_at;          /* the count of raises at the last answer */
    uint8_t acted;
    uint8_t called;             /* this player's last answer was no call */
    uint8_t spare;              /* always 0: seen() can read it */
    uint16_t strength[PAIRS];
    uint8_t suited[SUITS];      /* 1: four of a suit, 2: five or more */
    uint16_t weight[PAIRS + SUITS];     /* how likely each pair is, then each pair of suits */
    uint16_t before[PAIRS + SUITS];     /* the same, before the last action */
} mind_t;

typedef struct {
    uint8_t deck[52];           /* 0: in the pack, else the owner, + 0x80 face down */
    uint8_t left;               /* cards in the pack */
    uint8_t hidden;             /* cards dealt face down */
    uint8_t up_rank[13];
    uint8_t up_suit[4];
    uint8_t cur;                /* 1: YOU, 2: SAM, 0: before the first */
    uint8_t early;              /* not 0 until the last card */
    uint8_t opened;             /* the first round of bets is over */
    uint8_t bet;                /* 1: there is a bet in this round */
    uint8_t checks;
    uint8_t raise_count;
    uint8_t raises_left;
    uint8_t calls;
    uint8_t to_match;
    uint8_t stake;              /* what a bet or raise adds now */
    uint8_t size[3];            /* of the first bet, the first raise, the others */
    uint8_t shown_low;          /* low byte of the bettor's shown strength */
    uint16_t cash;
} bets_t;

extern mind_t minds[PLAYERS];
extern bets_t bets;

#define ME (bets.cur - 1)

/* eval.c */
typedef struct {
    uint8_t rank[8];
    uint8_t suit[8];
} cards_t;

extern cards_t hand1, hand2;    /* what evaluates now, and the best before */
extern uint8_t flush_suit, flush_cards, top_rank;
extern uint8_t gap_rank, gap_rank2;     /* ranks that make a straight */
extern uint8_t tie_count;
extern uint16_t tie_sum;
/* The tables of the evaluator, then the notes of the computer player. They are in
 * one row in the original's order, because its search for a missing card can run
 * from one part into the next, to the 8 at the end. */
typedef struct {
    uint8_t ranks[17];          /* a free place, 8 ranks, their 8 gaps */
    uint8_t flush[17];          /* the same for the flush, then a free place */
    uint8_t suits[8];
    uint8_t free1[2];
    uint16_t win_chance;        /* that a strength wins, of 65535 */
    uint16_t draw_chance;       /* that the next cards make it win */
    uint8_t odds_now, odds_all; /* what the pot asks for, of 255 */
    uint16_t top_expect;        /* the best mean strength of the others */
    uint16_t mean, sum;         /* of the last one of them */
    uint8_t same_suit;          /* cards 3 and 4 */
    uint8_t my_low, my_high;    /* the strength in question */
    uint8_t my_class;
    uint8_t free2[2];
    uint8_t flush_low, flush_high;      /* how likely a flush is */
    uint8_t pairs_shown;        /* players with a pair or better on the table */
    uint8_t cheap;              /* the pot is worth a call for the draw */
    uint8_t sure;               /* the draw is good: fewer calls */
    uint8_t my_sign, my_sign_rank;      /* what shows of this player */
    uint8_t sign_rank[3];       /* what shows of the others, kinds 6 to 8 */
    uint8_t their_pair, their_draw;
    uint8_t end[7];             /* the last one is 8 */
} notes_t;
extern notes_t notes;
#define eval_row ((uint8_t *)&notes)
#define EVAL_ROW 81
#define best_ranks (notes.ranks + 1)
#define flush_ranks (notes.flush)

uint16_t eval(cards_t *c, uint8_t order);
void eval_sort(cards_t *c);
uint8_t class_of(uint8_t high);         /* also sets top_rank */

/* mind.c */
uint16_t high16(uint16_t a, uint16_t b);
uint8_t rnd(uint8_t n);                 /* 1 to n */
void level(uint16_t *w, uint8_t n);     /* makes the sum nearly 65535 */
void mind_card(uint8_t rank, uint8_t suit, uint8_t down);
void mind_cards_done(void);
uint8_t mind_pairs_shown(void);
void mind_action(uint8_t action);
uint8_t mind_choose(void);
mind_t *my_mind(void);                  /* of the current player */
rules_player_t *my_player(void);
void next_player(void);
void take_cards(void);                  /* the current player's cards to hand1 */
void hide_cards(void);                  /* hand1 keeps only what shows */

#ifdef RULES_TEST
extern uint8_t rules_auto;              /* the computer plays YOU too */
void rules_trace(uint8_t kind, uint8_t value);
#define TRACE(k, v) rules_trace(k, v)
#else
#define TRACE(k, v)
#endif

#endif
