/* The computer player. For each player there is a table with the likelihood of
 * every pair of hidden cards. A card on the table and each action change it, and
 * Sam weighs his own hand against it. docs/map.md, "The computer player". */
#include <string.h>
#include "inside.h"

mind_t minds[PLAYERS];
bets_t bets;

static union {
    int8_t class[PAIRS];
    uint16_t sum[PAIRS];
} work;

/* The high word of a product. */
uint16_t high16(uint16_t a, uint16_t b)
{
    return (uint16_t)(((uint32_t)a * b) >> 16);
}

/* The two middle bytes of a product. */
static uint16_t mid16(uint16_t a, uint16_t b)
{
    return (uint16_t)(((uint32_t)a * b) >> 8);
}

mind_t *my_mind(void)
{
    return &minds[ME];
}

rules_player_t *my_player(void)
{
    return &rules.player[ME];
}

static uint16_t less_one(uint16_t a)
{
    return a ? a - 1 : 0;       /* a * 65535 / 65536 */
}

uint8_t rnd(uint8_t n)
{
    uint32_t p = (uint32_t)rules.seed * 75;
    uint16_t low = (uint16_t)p, high = (uint16_t)(p >> 16), s = low - high;

    if (low >= high)
        --s;
    rules.seed = s;
    return (uint8_t)(((uint32_t)s * n) >> 16) + 1;
}

void next_player(void)
{
    do {
        if (++bets.cur > PLAYERS)
            bets.cur = 1;
    } while (my_player()->out);
}

void take_cards(void)
{
    memcpy(&hand1, my_player()->rank, 16);
}

void hide_cards(void)
{
    hand1.rank[0] = hand1.rank[1] = 0;
    hand1.rank[6] = hand1.rank[7] = 0;
    hand1.suit[0] = hand1.suit[1] = 0xFF;
    hand1.suit[6] = hand1.suit[7] = 0xFF;
}

void level(uint16_t *w, uint8_t n)
{
    uint32_t sum;
    uint16_t by;
    uint8_t i;

    for (;;) {
        sum = 0;
        for (i = 0; i != n; ++i)
            sum += w[i];
        if (sum >= 0xFE80UL && sum <= 0xFFFFUL)
            return;
        if (!sum)
            return;             /* the original never comes back from here */
        by = (uint16_t)((sum + 0x80) >> 8);
        by = by ? 0xFFFFU / by : 0xFFFFU;
        for (i = 0; i != n; ++i)
            if (w[i])
                w[i] = mid16(w[i], by);
    }
}

/* A card shows, so fewer of its kind are left. The walk goes up the column of the
 * kind to the pair, then back along its row. */
static void less_likely(uint16_t *w, uint8_t n, uint8_t kind, uint8_t left)
{
    uint8_t row = n, at = n * n + kind, c;

    while (row) {
        --row;
        c = 1;
        if (row >= kind) {
            at -= n;
            if (row == kind)
                c = 2;
        } else {
            --at;
        }
        if (w[at])
            w[at] = (uint16_t)(w[at] * (uint8_t)(left - c)) / left;
    }
    level(w, n * n);
}

/* A card came to the current player. */
void mind_card(uint8_t rank, uint8_t suit, uint8_t down)
{
    uint8_t i, r = rank - RANK_MIN, s = suit - SUIT_MIN;

    if (down) {
        ++my_mind()->seen_rank[r];
        ++my_mind()->seen_suit[s];
        return;
    }
    ++bets.up_rank[r];
    ++bets.up_suit[s];
    for (i = 0; i != PLAYERS; ++i) {
        if (rules.player[i].out)
            continue;
        ++minds[i].seen_rank[r];
        ++minds[i].seen_suit[s];
    }
    for (i = PLAYERS; i;) {
        --i;
        if (rules.player[i].out)
            continue;
        less_likely(minds[i].weight, 13, r, 5 - bets.up_rank[r]);
        less_likely(minds[i].weight + PAIRS, 4, s, 14 - bets.up_suit[s]);
    }
}

/* The strength of each pair of hidden cards with what shows. */
static void strengths(void)
{
    mind_t *m = my_mind();
    const uint8_t *deck;
    uint8_t d, e, r;
    uint16_t v;

    take_cards();
    hand1.suit[0] = hand1.suit[1] = 0;
    for (d = 13; d;) {
        --d;
        for (e = d + 1; e;) {
            --e;
            hand1.rank[0] = d + RANK_MIN;
            hand1.rank[1] = e + RANK_MIN;
            m->strength[13 * d + e] = eval(&hand1, 0);
            if (d < 4) {
                hand1.suit[0] = d + SUIT_MIN;
                hand1.suit[1] = e + SUIT_MIN;
                eval(&hand1, 0);
                hand1.suit[0] = hand1.suit[1] = 0;
                m->suited[4 * d + e] = flush_cards < 4 ? 0 : flush_cards == 4 ? 1 : 2;
            }
        }
        table_think();
    }
    hide_cards();
    eval(&hand1, 0);
    if (!flush_suit)
        return;
    hand1.suit[0] = hand1.suit[1] = flush_suit;
    hand1.rank[1] = 0;
    deck = &bets.deck[13 * (flush_suit - SUIT_MIN) + 12];
    for (r = RANK_MAX; r >= RANK_MIN; --r) {
        if (*deck-- & 0x80)
            continue;
        hand1.rank[0] = hand1.rank[1];
        hand1.rank[1] = r;
        v = eval(&hand1, 0);
        if (m->flush < v)
            m->flush = v;
    }
}

/* How likely a flush or four of a suit is. */
static uint16_t suited_sum(const mind_t *m)
{
    uint8_t i;
    uint16_t sum = 0;

    for (i = 0; i != SUITS; ++i)
        if (m->suited[i])
            sum += m->weight[PAIRS + i];
    notes.flush_low = (uint8_t)sum;
    notes.flush_high = sum >> 8;
    return sum;
}

static uint16_t adding;
static void add_to(uint8_t i, uint16_t part)
{
    uint16_t s = work.sum[i] + high16(adding, part);

    if (s >= work.sum[i])
        work.sum[i] = s;
}

static void scale(uint8_t from, uint8_t n, uint16_t by)
{
    while (n--) {
        work.sum[from] = high16(work.sum[from], by);
        ++from;
    }
}

/* After the last card the table is by class of hand, 2 for each step, and no
 * longer by pair. The original's strengths end one byte off, so they are tiny. */
static void last_card(void)
{
    mind_t *m = my_mind();
    uint8_t i, a, d;
    uint16_t suited, w;

    memset(work.sum, 0, sizeof work.sum);
    for (i = 0; i != PAIRS; ++i) {
        a = m->strength[i] >> 8;
        if (!a)
            continue;
        a >>= 1;
        adding = m->weight[i];
        d = adding >> 8;
        add_to(a, 0xFFFF);
        if (d < 0x0D || d >= 0x33)
            continue;
        if (d < 0x1A) {
            add_to(d + 0x19, 0x0CCD);
            add_to(a + 0x0C, 0xA4 * (uint8_t)(d - 0x26));
        } else if (d < 0x26) {
            add_to(d + 0x2C, 0x199A);
        } else {
            add_to(d + 0x1F, 0x4000);
            /* The original reads what its evaluator left here. */
            a = d == 0x27 ? tie_count : d == 0x28 ? (uint8_t)tie_sum : d == 0x29 ? (uint8_t)(tie_sum >> 8) : 0;
            if (a != 4)
                add_to(d + 0x0D, 0x07AE);
        }
    }
    suited = suited_sum(m) >> 2;
    scale(0, 51, ~suited);
    for (i = 51; i != 61; ++i) {
        w = work.sum[i] + 0x0148;
        if (w >= 0x0148)
            work.sum[i] = w;
        work.sum[i + 44] = high16(suited, work.sum[i]);
    }
    scale(51, 10, ~suited);
    for (i = 1; i != 9; ++i)
        work.sum[60 + i] = high16(0x071C * i, suited);
    scale(69, 26, ~suited);

    memcpy(m->weight, work.sum, sizeof work.sum);
    level(m->weight, PAIRS);
    m->weight[0] &= 0xFF;
    memset(m->suited, 0, SUITS);
    m->strength[0] &= 0xFF00;
    for (i = 1; i != PAIRS; ++i)
        m->strength[i] = i < 105 ? i << 1 : 0;
    m->flush = 0xFE00;
}

/* A round of cards is dealt. */
void mind_cards_done(void)
{
    uint8_t n;

    bets.cur = 0;
    for (n = rules.in; n; --n) {
        next_player();
        if (rules.round < 3)
            return;
        if (bets.early)
            strengths();
        else
            last_card();
    }
}

/* Counts the players with a pair or better on the table. */
uint8_t mind_pairs_shown(void)
{
    uint8_t cur = bets.cur, i;

    notes.pairs_shown = 0;
    for (i = PLAYERS; i;) {
        bets.cur = i--;
        if (rules.player[i].out)
            continue;
        take_cards();
        hide_cards();
        if ((eval(&hand1, 0) >> 8) >= 0x1A) {
            minds[i].shown_pair = top_rank;
            ++notes.pairs_shown;
        }
    }
    bets.cur = cur;
    return notes.pairs_shown;
}

/* What the pot asks for: twice the part `of` of the bet in the pot with it. */
static uint8_t pot_odds(uint8_t of, uint8_t more)
{
    uint8_t cost = bets.to_match - my_player()->paid + more;
    uint16_t pot = rules.pot + (uint8_t)(cost + more), q = (uint16_t)cost << 8;

    if (pot)
        q /= pot;
    q *= of;
    return q & 0x8000 ? 0xFF : (uint8_t)(q >> 7);
}

static void both_odds(uint8_t of)
{
    notes.odds_all = pot_odds(of, 0);
    notes.odds_now = pot_odds(of, bets.opened | bets.raise_count ? TAB(AT_MARGIN + rules.round - 3) : 0);
}

/* The chance that a strength beats what the others can have, and with `mean` the
 * mean strength that they have. */
static void against(uint16_t strength, uint8_t mean)
{
    uint8_t i, n;
    uint16_t sum, s, w, mid;
    uint32_t all;
    const uint16_t *ws, *ss;
    mind_t *m;

    notes.my_low = (uint8_t)strength;
    notes.my_high = strength >> 8;
    notes.top_expect = 0;
    notes.win_chance = 0xFFFF;
    /* The original counts one too far here and in draw and read_table: YOU sees
     * only himself, and Sam sees both. */
    for (i = PLAYERS; i;) {
        --i;
        if (rules.player[i].out || bets.cur == i)
            continue;
        m = &minds[i];
        ws = m->weight;
        ss = m->strength;
        sum = 0;
        all = 0;
        for (n = PAIRS; n; --n) {
            w = *ws++;
            s = *ss++;
            if (!w)
                continue;
            if (strength >= s)
                sum += w;
            if (mean)
                all += (uint32_t)w * s;
        }
        mid = (uint16_t)(all >> 16);
        if (m->flush) {
            suited_sum(m);
            mid = less_one(mid);
            if ((class_of(notes.my_high) != 6 || bets.raise_count >= 2) && strength < m->flush)
                sum = less_one(sum);
        }
        notes.sum = sum;
        notes.mean = mid;
        notes.win_chance = high16(sum, notes.win_chance);
        if (mean) {
            if (notes.top_expect < mid)
                notes.top_expect = mid;
            m->expect = mid;
        }
    }
    table_think();
}

/* The strength that wins with this chance, to 32. */
static uint16_t strength_for(uint16_t high, uint8_t chance)
{
    uint16_t low = 0, s;

    do {
        s = (uint16_t)(((uint32_t)high + low) >> 1);
        against(s, 0);
        if (((uint16_t)chance << 8) < notes.win_chance)
            high = s;
        else
            low = s;
    } while ((uint16_t)(high - low) >= 0x20);
    return low;
}

/* Adds to the draw: the chance of one of `good` cards that make a hand of `kind`,
 * by what it is worth against the hands of the others. */
static void draw(uint8_t kind, uint8_t good)
{
    uint8_t left = 7 - rules.round, unseen = 50 - bets.hidden, mine = notes.my_class;
    uint8_t i, c, n, v, part = 0xFF;
    uint16_t miss = 0xFFFF;

    good = unseen - good;
    do {
        miss = (uint16_t)(((uint32_t)miss * good) / unseen);
        --good;
        --unseen;
    } while (--left);
    for (i = PLAYERS; i;) {
        --i;
        if (rules.player[i].out || bets.cur == i)
            continue;
        c = class_of(minds[i].expect >> 8);
        if (c < mine || --c >= 4 || kind >= 8)
            continue;
        n = kind < 6 ? kind - 2 : kind - 3;
        v = TAB(AT_DRAW + 0x13 + (n << 2) + c);
        for (n = rules.round - 3; n; --n)
            v >>= 2;
        v &= 3;
        if (v)
            part = (uint8_t)(((uint16_t)part * TAB(AT_DRAW + (v << 2) + rules.round)) >> 8);
    }
    miss = ~high16(~miss, (uint16_t)part << 8);
    notes.draw_chance = high16(notes.draw_chance, miss);
}

/* How many cards of a rank this player sees. A missing rank outside 3 to 15 reads
 * what the original has at that place, so it does here too. */
static uint8_t seen(uint8_t rank)
{
    const mind_t *m = my_mind();
    const rules_player_t *p = my_player();
    uint16_t w;

    if (rank >= RANK_MIN && rank <= RANK_MAX)
        return m->seen_rank[rank - RANK_MIN];
    rank += 0x1C;               /* a place in the original's record */
    if (rank < 0x0F) {
        if (rank == 0x0E)
            return p->paid;
        if (rank == 8 || rank == 9)
            w = m->cash;
        else if (rank == 1 || rank == 2)
            return rank == 1 ? (uint8_t)(p->money >> 8) : (uint8_t)p->money;
        else
            return rank == 0 ? ME == SAM : rank == 0x0A ? m->cash_call : rank == 7 ? p->bust : 0;
        return rank & 1 ? (uint8_t)w : (uint8_t)(w >> 8);
    }
    if (rank < 0x1F)
        return p->rank[rank - 0x0F];    /* and the suits after them */
    rank -= 0x2C;
    if (rank < 4)
        return m->seen_suit[rank];
    if (rank < 10) {
        w = rank < 6 ? m->expect : rank < 8 ? m->flush : m->shown;
    } else if (rank < 16) {
        return (&m->shown_pair)[rank - 10];
    } else {
        w = m->strength[(uint8_t)(rank - 16) >> 1];
    }
    return rank & 1 ? (uint8_t)w : (uint8_t)(w >> 8);
}

/* The draws of hand1. */
static void draws(void)
{
    static uint8_t ranks[9];
    const uint8_t *p;
    const mind_t *m = my_mind();
    uint8_t mine = class_of(notes.my_high), high, c, r;

    notes.my_class = mine;
    notes.draw_chance = 0;
    hand1.suit[6] = 0xFF;
    if (bets.early) {
        notes.draw_chance = 0xFFFF;
        eval(&hand1, 0);
        if (flush_cards == 4 && (notes.top_expect >> 8) < 0x7A)
            draw(6, 13 - m->seen_suit[flush_suit - SUIT_MIN]);
        memcpy(&hand2, &hand1, 16);
        hand2.rank[6] = gap_rank;
        hand2.rank[7] = gap_rank2;
        eval_sort(&hand2);
        memcpy(ranks, best_ranks, 8);
        hand1.rank[6] = 0;
        for (p = ranks; (r = *p) != 0; ++p) {
            if (r == hand1.rank[6])
                continue;
            hand1.rank[6] = r;
            high = eval(&hand1, 0) >> 8;
            if (high < (notes.top_expect >> 8))
                continue;
            c = class_of(high);
            if (mine < c)
                draw(c, 4 - seen(r));
        }
        notes.draw_chance = ~notes.draw_chance;
    }
    hand1.rank[6] = 0;
}

/* The style of the player: two limits, then a chance for each kind of moment. */
static const uint8_t *style(uint8_t *at)
{
    *at = 2;
    if (!(bets.bet | bets.checks | bets.early)) {
        ++*at;
        if ((my_mind()->shown >> 8) < 0x1A)
            ++*at;
    }
    return &TAB(AT_DRAW + 0x2A);
}

/* The action, from the odds of a raise and of a call. A number of the table is
 * 11 * call + raise, each in steps of 10, and its bit 7 takes 5 from both. */
static uint8_t odds_step(uint8_t n, uint8_t minus)
{
    n *= 10;
    if (minus)
        n = n < 5 ? 0 : n - 5;
    return n;
}

static uint8_t by_odds(uint16_t at, uint8_t e)
{
    uint8_t v = TAB(at + 3 * e), minus = v & 0x80, call, raise, n, bluff;

    v &= 0x7F;
    raise = odds_step(v % 11, minus);
    call = odds_step(v / 11, minus);
    n = rnd(100) - 1;
    if (notes.sure)
        n = (uint8_t)(((uint16_t)n * 0x1AA) >> 8);
    bluff = notes.sure & bets.bet;
    notes.sure = 0;
    if (n < raise)
        return 2;
    n -= raise;
    if (n < call || bluff)
        return 1;
    return 0;
}

/* The last card is as high as the pair that shows. */
static uint8_t pair_again(void)
{
    return my_player()->rank[rules.round - 1] == my_mind()->shown_pair;
}

/* A bluff from the look of the table. */
static uint8_t bluff_first(void)
{
    uint16_t at;

    if (notes.pairs_shown && !pair_again())
        return 0;
    if (bets.bet) {
        at = ODDS(0x6FCF);
        if (bets.raise_count >= 3)
            return 0;
        if (bets.raise_count)
            at += 6;
    } else {
        at = ODDS(0x6FC3);
        if (bets.checks)
            at += 6;
    }
    if (!my_mind()->called)
        at += 3;
    return by_odds(at, 0);
}

/* Reads what shows of each player: 8 four of a suit, 7 four for a straight,
 * 6 three of a suit. */
static void read_table(void)
{
    uint8_t cur = bets.cur, i, kind, r, high, live;

    notes.sign_rank[0] = notes.sign_rank[1] = notes.sign_rank[2] = 0;
    notes.my_sign = notes.my_sign_rank = notes.their_pair = notes.their_draw = 0;
    for (i = PLAYERS; i;) {
        bets.cur = i--;
        if (rules.player[i].out)
            continue;
        take_cards();
        hide_cards();
        high = eval(&hand1, 0) >> 8;
        if (high >= 0x1A && i != cur && high > notes.their_pair)
            notes.their_pair = high;
        live = 0;
        r = flush_ranks[0];
        if (flush_cards == 4) {
            kind = 8;
        } else if (gap_rank | gap_rank2) {
            kind = 7;
            r = best_ranks[0];
        } else if (flush_cards == 3) {
            kind = 6;
            live = flush_suit == hand1.suit[5];
        } else {
            continue;
        }
        if (i == cur) {
            if (!live) {
                notes.my_sign = kind;
                notes.my_sign_rank = r;
            }
            continue;
        }
        if (!live && r > notes.sign_rank[kind - 6])
            notes.sign_rank[kind - 6] = r;
        if (kind == 6 && r > notes.their_draw)
            notes.their_draw = r;
    }
    bets.cur = cur;
}

/* 2 when what shows is as good as anything that the others can have. */
static uint8_t bluff_strong(void)
{
    uint8_t i, n;
    uint16_t s = my_mind()->shown;
    const uint16_t *p;

    if (bets.checks)
        return 0;
    for (i = PLAYERS; i;) {
        --i;
        if (rules.player[i].out || i == ME)
            continue;
        if (s < minds[i].flush)
            goto weaker;
        p = minds[i].strength;
        for (n = PAIRS; n; --n)
            if (s < *p++)
                goto weaker;
    }
    return 2;
weaker:
    return pair_again() ? 2 : 0;
}

/* Sets `action` and returns 1 when the look of the table decides. */
static uint8_t action;
static uint8_t bluff(void)
{
    uint16_t at;
    uint8_t e = 0;

    action = 0;
    if (rules.round == 7 || rules.round < 4)
        return 0;
    if (rules.round == 4) {
        if (bets.bet)
            return 0;
        at = ODDS(0x6FBD);
        if (!notes.same_suit)
            goto strong;
        if (bets.checks) {
            if (notes.pairs_shown)
                goto strong;
            at += 3;
        }
        goto odds;
    }
    at = rules.round == 5 ? ODDS(0x6FDB) : ODDS(0x6FF2);
    read_table();
    if (bets.bet) {
        if (bets.raise_count || bets.shown_low > 0x19)
            return 0;
        e = (rules.round << 1) - 4;
        if (notes.my_sign != e)
            goto strong;
        if (notes.sign_rank[e - 6])
            return 0;
        e = 0;
        goto odds;
    }
    at += 5;
    if (bets.checks) {
        at -= 2;
        at = ODDS(TAB(at) | ((uint16_t)TAB(at + 1) << 8));
        if (notes.pairs_shown)
            goto strong;
    }
    if (!notes.my_sign)
        goto strong;
    if (notes.my_sign == 6) {
        if (notes.sign_rank[0])
            e = notes.my_sign_rank == RANK_MAX ? 1 : 2;
    } else if (notes.my_sign == 7) {
        e = 3;
        if (notes.their_draw) {
            e = 4;
            if (notes.sign_rank[2])
                goto strong;
        }
    } else {
        e = 5;
        if (!notes.sign_rank[2] && notes.my_sign_rank >= notes.sign_rank[0])
            e = notes.sign_rank[0] ? 6 : 7;
    }
odds:
    action = by_odds(at, e);
    if (action == 1)
        action = 0;
    return 1;
strong:
    action = bluff_strong();
    return action;
}

/* The first round: how many cards help. Returns 1 with the place in the table. */
static uint16_t odds_at;
static uint8_t odds_e;
static uint8_t few_cards(void)
{
    const mind_t *m = my_mind();
    uint8_t help = 0, r;

    if (bets.opened)
        return 0;
    take_cards();
    if (eval(&hand1, 1) >= 0x1A00)
        return 0;
    if (flush_suit)
        help = 13 - m->seen_suit[flush_suit - SUIT_MIN];
    for (r = 13; r;) {
        --r;
        hand1.rank[3] = r + RANK_MIN;
        eval(&hand1, 0);
        if (gap_rank && gap_rank2)
            help += 4 - m->seen_rank[r];
    }
    if (!help)
        return 0;
    if (!bets.raise_count)
        odds_at = bets.calls ? ODDS(0x6F99) : ODDS(0x6F90);
    else if (bets.raise_count == 1)
        odds_at = ODDS(0x6FA2);
    else
        odds_at = m->raises ? ODDS(0x6FB4) : ODDS(0x6FAB);
    odds_e = help <= 4 ? 0 : help <= 10 ? 1 : 2;
    return 1;
}

/* Which odds, from the moment and from how good the hand is, 0 to 3. */
static void odds_for(uint8_t good)
{
    uint8_t street = rules.round - 4 + (rules.round < 6), n = bets.raise_count, called = my_mind()->called;
    uint8_t more = rules.in - bets.calls - 2;
    uint16_t at;

    if (n) {
        at = ODDS(0x7087);
        if (good) {
            at = ODDS(0x7009);
            if (n == 3 && more && notes.cheap) {
                good = 4;
                at += 0x12;
            } else if (n == 3 && more) {
                at += 0x12;
            } else if (more) {
                at += 9;
            }
            at += 0x1E * (street + 1);
            --good;
        }
    } else if (bets.bet) {
        if (!street) {
            at = ODDS(0x709F);
            if (bets.calls)
                good += 8;
            if (more)
                good += 4;
        } else {
            --street;
            at = ODDS(0x70CF);
            if (good || !called || (!bets.early && more)) {
                if (!bets.early) {
                    at = more ? ODDS(0x70DB) : ODDS(0x70D2);
                } else if (good <= 1) {
                    at = ODDS(0x70E4);
                } else {
                    at = ODDS(0x70EA);
                    if (!street)
                        good -= 2;
                    if (more)
                        good += 4;
                }
            }
        }
    } else {
        at = bets.early ? ODDS(0x7102) : ODDS(0x710B);
        if (!bets.checks) {
            if (!called)
                at += 0x15;
        } else {
            at += 0x2A;
            if (!bets.early && !called)
                at += 0x0C;
            if (bets.checks + 1 != rules.in)
                at += 0x21;
        }
    }
    odds_at = at;
    odds_e = good;
}

/* Weighs the hand against what the others can have. */
static uint8_t weigh(void)
{
    const mind_t *m = my_mind();
    const uint8_t *limits;
    uint8_t at, win, good, last;

    notes.cheap = 0;
    take_cards();
    against(eval(&hand1, 0), 1);
    draws();
    limits = style(&at);
    both_odds(limits[1]);
    win = notes.win_chance >> 8;
    last = win;
    if (limits[at] >= win) {
        last = notes.draw_chance >> 8;
        if (limits[0] >= last) {
            if (bets.bet) {
                if (notes.odds_all < win)
                    goto one;
                if (notes.odds_now < last) {
                    ++notes.cheap;
                    goto one;
                }
            }
            if (few_cards())
                goto choose;
            good = 0;
            if (win & 0x80 && bets.bet)
                goto one;
            goto limit;
        }
        ++notes.sure;
    }
    if (m->raises >= 2 && TAB(AT_LIMIT + rules.round - 3) >= notes.my_high)
        goto one;
    good = bets.bet + 1;
    if (last >= 0xE6)
        ++good;
    goto limit;
one:
    good = 1;
limit:
    if (!bets.early) {
        if (bets.bet) {
            if (good == 3)
                good = 2;
        } else if (good) {
            good = 2;
        } else if (win >= (bets.checks ? 0x33 : 0x19)) {
            ++good;
            if (win >= 0x4C)
                good = 3;
        }
    }
    odds_for(good);
choose:
    return by_odds(odds_at, odds_e);
}

/* The computer's action: ACT_PASS, ACT_CALL or ACT_RAISE. */
uint8_t mind_choose(void)
{
    const rules_player_t *p = my_player();
    uint8_t a = 0;

    notes.sure = 0;
    notes.same_suit = rules.round == 4 && p->suit[2] == p->suit[3];
    mind_pairs_shown();
    if (bets.raises_left) {
        a = bluff_first();
        if (!a && bluff())
            a = action;
        else if (!a)
            a = weigh();
    } else {
        a = weigh();
    }
    if (notes.same_suit && a == 1 && rules.in == 2 && rnd(100) <= TAB(AT_SUIT))
        a = 2;
    if (a == 2 && !bets.raises_left)
        a = 1;
    return a;
}

/* What the others learn from an action of the current player. */
static int8_t side(int8_t e)
{
    if (!bets.bet)
        return e == 1 ? 0 : e;
    if (bets.raises_left && e < 0)
        return 1;
    return e;
}

static void learn(uint8_t act)
{
    static uint16_t sums[3];    /* of the middle, the call and the raise hands */
    static uint8_t part[3];
    mind_t *m = my_mind();
    const uint8_t *limits;
    uint8_t i, k, r, r2, n, at, rest;
    int8_t e;
    uint16_t high, low, s, f;

    if (m->acted && act == 2) {
        m->acted = 0;
        memcpy(m->weight, m->before, sizeof m->weight);
    }
    limits = style(&at);
    high = strength_for(0xD200, limits[at]);
    both_odds(limits[1]);
    low = strength_for(high, notes.odds_all);
    against(low, 1);
    take_cards();
    hide_cards();

    /* What this player does with each pair. */
    sums[0] = sums[1] = sums[2] = 0;
    i = 0;
    for (r = RANK_MIN; r <= RANK_MAX; ++r)
        for (r2 = RANK_MIN; r2 <= RANK_MAX; ++r2) {
            e = 0;
            s = m->strength[i];
            if (s) {
                e = -1;
                if (high >= s) {
                    hand1.rank[0] = r;
                    hand1.rank[1] = r2;
                    draws();
                    n = bets.raise_count ? 0xE6 - 15 * bets.raise_count : notes.draw_chance >> 8;
                    if (limits[0] >= n)
                        e = low < s || notes.odds_now < n ? 1 : 0;
                }
            }
            e = side(e);
            work.class[i] = e;
            sums[e < 0 ? 2 : e] += m->weight[i];
            ++i;
        }

    suited_sum(m);
    part[0] = part[1] = part[2] = 0;
    if (act == 2) {
        part[0] = part[2] = m->cash >> 8;
        rest = 1;
    } else if (act == 1) {
        part[0] = m->cash >> 8;
        part[1] = m->cash_call;
        rest = 2;
    } else {
        part[1] = m->cash_call;
        rest = 0;
    }
    f = 0xFFFF;
    for (i = 0; i != 3; ++i)
        if (part[i]) {
            /* The original takes the low word of the product here. */
            f -= (uint16_t)(sums[i] * part[i]) << 8;
            sums[i] = part[i];
        }
    if (sums[rest])
        f /= sums[rest];
    sums[rest] = f;

    memcpy(m->before, m->weight, sizeof m->weight);
    for (i = 0; i != PAIRS; ++i) {
        s = m->weight[i];
        if (!s)
            continue;
        e = work.class[i];
        s = mid16(s, sums[e < 0 ? 2 : e]);
        m->weight[i] = s <= 0x10 ? 0x10 : s;
    }
    for (k = 0; k != SUITS; ++k) {
        s = m->weight[PAIRS + k];
        if (!s)
            continue;
        s = mid16(s, m->suited[k] ? 0x64 : 0x101);
        if (s < 0x100)
            s |= 0x100;
        m->weight[PAIRS + k] = s;
    }
    level(m->weight + PAIRS, SUITS);
    level(m->weight, PAIRS);
}

void mind_action(uint8_t act)
{
    uint8_t h;

    if (act || !bets.bet)
        learn(act);
    if (bets.cur != YOU + 1)
        return;
    /* How freely you bet, for the hands to come. The original keeps the low word
     * of the product and not the high one, so this is close to a random number. */
    bets.cash *= TAB(AT_CASH + (act << 1) + bets.bet);
    h = bets.cash >> 8;
    if (h < 0x19)
        h = 0x19;
    else if (h > 0x79)
        h = 0x79;
    bets.cash = (((uint16_t)h << 8) | (uint8_t)bets.cash) << 1;
}
