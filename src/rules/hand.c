/* One hand: the antes, the cards, the rounds of bets, the showdown. */
#include <string.h>
#include "inside.h"

#define BEST_OPENS 1
#define LOW_OPENS 0
#define SHOWDOWN 0xFF

#define BETS_ON 0               /* both are still in */
#define BETS_OVER 1             /* one passed */
#define BETS_QUIT 2

#ifdef RULES_TEST
uint8_t rules_auto;
#endif

static void new_game(void)
{
    uint8_t i;

    for (i = PLAYERS; i;) {
        --i;
        rules.player[i].money = 999;
        rules.player[i].bust = 0;
        minds[i].cash = (uint16_t)TAB(AT_START + 2 * i) << 8;
        minds[i].cash_call = TAB(AT_START + 1 + 2 * i);
        table_money(i);
    }
    rules.over = 0;
}

/* What is behind the original's variables. The search in eval stops at the 8. */
#define row_end (&TAB(AT_ROW_END))

void rules_init(uint8_t seed)
{
    memcpy(notes.end, row_end, 7);
    rules.seed = ((uint16_t)seed << 8) | TAB(AT_SEED);
    new_game();
}

uint8_t rules_pictures(void)
{
    uint16_t more = rules.player[YOU].money;
    uint8_t n = 1;

    if (more < 1000)
        return 1;
    for (more -= 1000; more >= 190 && n != 6; more -= 190)
        ++n;
    return n;
}

static void triangle(uint16_t *w, uint8_t n, uint8_t at)
{
    uint16_t same = ((uint16_t)TAB(at + 2) << 8) | TAB(at + 3);
    uint16_t other = ((uint16_t)TAB(at + 4) << 8) | TAB(at + 5);
    uint8_t row, i;

    for (row = 0; row != n; ++row, w += n) {
        for (i = 0; i != row; ++i)
            w[i] = other;
        w[row] = same;
    }
}

static void new_hand(void)
{
    uint8_t i;

    for (i = 0; i != PLAYERS; ++i) {
        rules_player_t *p = &rules.player[i];
        mind_t *m = &minds[i];

        p->out = p->paid = p->cards = 0;
        memset(p->rank, 0, 16);
        memset(m->seen_rank, 0, sizeof(mind_t) - ((uint8_t *)m->seen_rank - (uint8_t *)m));
        triangle(m->weight + PAIRS, 4, AT_DEAL);
        triangle(m->weight, 13, AT_DEAL + 6);
    }
    memset(&bets, 0, sizeof bets);
    bets.left = 52;
    bets.early = 1;
    bets.cash = minds[YOU].cash & 0xFF00;
    rules.pot = 0;
    rules.round = 0;
    rules.in = PLAYERS;
    table_new_hand();
}

/* The current player pays. One without enough loses all and is bust, and the
 * pot still gets the whole amount. */
static void pay(uint8_t amount)
{
    rules_player_t *p = my_player();

    p->paid += amount;
    if (p->money >= amount) {
        p->money -= amount;
        table_money(ME);
    } else if (!p->bust) {
        p->money = 0;
        p->bust = 1;
        rules.over = 1;
        table_money(ME);
        table_action(ME, ACT_BUST, 0);
    }
    rules.pot += amount;
    table_pot();
}

static void sort_down(uint8_t *a, uint8_t *b)
{
    uint8_t t = *a;

    *a = *b;
    *b = t;
}

static void deal(uint8_t down)
{
    uint8_t n = rnd(bets.left), card = 0xFF, rank, suit;
    rules_player_t *p = my_player();

    do {
        while (bets.deck[++card])
            ;
    } while (--n);
    --bets.left;
    bets.deck[card] = bets.cur;
    if (down) {
        bets.deck[card] |= 0x80;
        ++bets.hidden;
    }
    rank = RANK_MIN + card % 13;
    suit = SUIT_MIN + card / 13;
    n = rules.round - 1;
    p->rank[n] = rank;
    p->suit[n] = suit;
    p->cards = rules.round;
    table_deal(ME, n, rank, suit, down);
    if (p->rank[0] < p->rank[1]) {      /* the high one of the first two is first */
        sort_down(p->rank, p->rank + 1);
        sort_down(p->suit, p->suit + 1);
    }
    mind_card(rank, suit, down);
}

static void deal_round(uint8_t down)
{
    uint8_t n;

    ++rules.round;
    bets.cur = 0;
    for (n = rules.in; n; --n) {
        next_player();
        deal(down);
    }
    mind_cards_done();
}

/* Finds the player who starts: the best cards that show, or the lowest ones.
 * At the showdown it compares whole hands, and whoever is lower is out. */
static void leader(uint8_t how)
{
    uint8_t first = 1, suits, better, same;
    uint16_t mine, best;

    bets.cur = 0;
    for (;;) {
        next_player();
        my_player()->paid = 0;
        take_cards();
        if (how != SHOWDOWN) {
            my_mind()->raises = my_mind()->raised_at = 0;
            my_mind()->acted = 0;
            hide_cards();
        }
        if (first) {
            first = 0;
            memcpy(&hand2, &hand1, 16);
            continue;
        }
        mine = eval(&hand1, 1);
        my_mind()->shown = mine;
        best = eval(&hand2, 1);
        suits = hand2.suit[0] - hand1.suit[0];
        same = best == mine;
        better = best < mine;
        if (same) {
            if (!suits)
                return;         /* all the way round */
            better = suits >> 7;
            if (how == LOW_OPENS)
                better ^= 1;
        } else if (how == LOW_OPENS) {
            better ^= 1;
        } else if (how == SHOWDOWN && !better) {
            my_player()->out = 1;
            --rules.in;
        }
        if (better)
            memcpy(&hand2, &hand1, 16);
    }
}

/* What an action costs the current player. */
static uint8_t cost(uint8_t act)
{
    if (!act)
        return 0;
    return bets.to_match + (act == ACT_RAISE ? bets.stake : 0) - my_player()->paid;
}

static const uint8_t ask_first[2] = { ACT_CHECK, ACT_BET };
static const uint8_t ask_bet[3] = { ACT_PASS, ACT_CALL, ACT_RAISE };

static uint8_t ask(void)
{
    uint8_t amounts[3], a;

    amounts[0] = 0;
    if (!bets.bet) {
        amounts[1] = cost(ACT_RAISE);
        a = table_choose(ask_first, amounts, 2);
        return a == TABLE_QUIT ? a : a - 3;
    }
    amounts[1] = cost(ACT_CALL);
    amounts[2] = cost(ACT_RAISE);
    return table_choose(ask_bet, amounts, bets.raises_left ? 3 : 2);
}

/* The current player acts and pays. */
static uint8_t act(void)
{
    uint8_t a, amount;

    TRACE('d', 0);
    table_turn(ME);
    if (!(bets.opened | bets.bet)) {
        a = ACT_RAISE;          /* the first bet of a hand is no choice */
    } else {
#ifdef RULES_TEST
        a = ME == YOU && !rules_auto ? ask() : mind_choose();
#else
        a = ME == YOU ? ask() : mind_choose();
#endif
        if (a == TABLE_QUIT)
            return a;
    }
    TRACE('a', a);
    amount = cost(a);
    table_action(ME, bets.bet ? a : a + 3, amount);
    if (a) {
        bets.to_match = amount + my_player()->paid;
        pay(amount);
    }
    if (bets.bet | bets.opened)
        mind_action(a);
    TRACE('e', a);
    return a;
}

static uint8_t bet_round(uint8_t opens)
{
    uint8_t a;

    leader(opens);
    bets.to_match = bets.bet = bets.checks = bets.raise_count = bets.calls = 0;
    bets.stake = bets.raises_left = bets.size[0];
    while (bets.checks != rules.in) {
        a = act();
        if (a == TABLE_QUIT)
            return BETS_QUIT;
        if (!a) {
            ++bets.checks;
            ++my_mind()->acted;
            next_player();
            continue;
        }
        bets.shown_low = (uint8_t)my_mind()->shown;
        ++bets.bet;
        for (;;) {
            /* everybody answers the last bet */
            bets.calls = 0;
            if (bets.opened)
                my_mind()->called = 1;
            for (;;) {
                if (bets.calls + 1 == rules.in)
                    goto done;
                next_player();
                bets.raises_left = (rules.in >= 3 ? 4 : 14) - bets.raise_count;
                bets.stake = bets.size[1];
                a = act();
                if (a == TABLE_QUIT)
                    return BETS_QUIT;
                if (a == ACT_RAISE)
                    break;
                if (a) {
                    my_mind()->raised_at = bets.raise_count;
                    ++my_mind()->acted;
                    my_mind()->called = 0;
                    ++bets.calls;
                } else {
                    my_player()->out = 1;
                    --rules.in;
                    table_out(ME);
                }
            }
            ++bets.raise_count;
            ++my_mind()->raises;
            my_mind()->raised_at = bets.raise_count;
            bets.size[1] = bets.size[2];
        }
    }
done:
    table_actions_clear();
    return rules.in == 1 ? BETS_OVER : BETS_ON;
}

static void bet_size(uint8_t n)
{
    bets.size[0] = bets.size[1] = bets.size[2] = n;
}

static uint8_t deals_and_bets(void)
{
    uint8_t r;

    deal_round(1);
    deal_round(1);
    deal_round(0);
    bets.size[0] = 1;
    bets.size[1] = 3;
    bets.size[2] = 5;
    r = bet_round(LOW_OPENS);
    if (r)
        return r;
    bets.opened = 1;
    deal_round(1);
    bet_size(mind_pairs_shown() ? 10 : 5);
    r = bet_round(BEST_OPENS);
    if (r)
        return r;
    bet_size(10);
    deal_round(1);
    r = bet_round(BEST_OPENS);
    if (r)
        return r;
    deal_round(1);
    r = bet_round(BEST_OPENS);
    if (r)
        return r;
    bets.early = 0;
    deal_round(1);
    return bet_round(BEST_OPENS);
}

static void showdown(void)
{
    uint8_t n, i;
    rules_player_t *p;

    for (n = 2; n; --n) {
        next_player();
        p = my_player();
        take_cards();
        eval(&hand1, 1);
        memcpy(p->rank, &hand1, 16);
        table_show(ME, 0, p->rank[5], p->suit[5]);
        table_show(ME, 1, p->rank[6], p->suit[6]);
        for (i = 0; i != 5; ++i)
            table_show(ME, i + 2, p->rank[i], p->suit[i]);
    }
    leader(SHOWDOWN);
    if (!rules.player[YOU].out && minds[YOU].cash < bets.cash)
        bets.cash = minds[YOU].cash;
}

uint8_t rules_hand(void)
{
    uint8_t r, shown = 0;
    uint16_t share;

    if (rules.over)
        new_game();
    new_hand();
    for (r = PLAYERS; r; --r) {
        next_player();
        table_action(ME, ACT_ANTE, 1);
        pay(1);
    }
    table_actions_clear();
    r = deals_and_bets();
    if (r == BETS_QUIT)
        return RULES_QUIT;
    if (r == BETS_ON) {
        showdown();
        shown = 1;
    }

    /* A half that does not divide is lost. */
    share = rules.pot / rules.in;
    rules.pot = 0;
    table_pot();
    for (r = rules.in; r; --r) {
        next_player();
        my_player()->money += share;
        table_win(ME, share, shown);
        table_money(ME);
    }
    minds[YOU].cash = bets.cash;
    share = bets.cash;
    if (share >= 0x8000U)
        share = 0x8000U | (uint8_t)share;
    minds[SAM].cash = share;
    TRACE('h', 0);
    return RULES_DONE;
}
