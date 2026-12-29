/* The value of up to seven cards, in one number: the class and the ranks in the
 * high byte, the other cards in the low byte. The faults are the original's. */
#include "inside.h"

cards_t hand1, hand2;
uint8_t flush_suit, flush_cards, top_rank;
uint8_t gap_rank, gap_rank2;
uint8_t tie_count;
uint16_t tie_sum;
notes_t notes;

#define best_gaps (best_ranks + 8)
#define flush_gaps (flush_ranks + 8)
#define suits notes.suits
static uint8_t sorted_rank[8], sorted_suit[8];
static uint16_t value;          /* stays when a hand has no value of its own */

#define FAR 0x20

/* The distance of each card to the next lower one: 0, 1, 8 for two, or FAR. An
 * ace at the top is also below the two. */
static void gaps(uint8_t *rank)
{
    uint8_t i = 8, r, d, low = rank[0] == RANK_MAX ? 2 : 0;
    uint8_t *gap = rank + 8;

    do {
        --i;
        r = rank[i];
        d = FAR;
        if (r) {
            d = r - low;
            if (d == 2)
                d = 8;
            else if (d > 2)
                d = FAR;
            low = r;
        }
        gap[i] = d;
    } while (i);
}

/* Fills best_ranks, suits and the tables of the flush. */
void eval_sort(cards_t *c)
{
    uint8_t i, j, r, s, n;

    for (i = 0; i != 8; ++i) {
        r = c->rank[i];
        s = c->suit[i];
        for (j = i; j; --j) {
            n = sorted_rank[j - 1];
            if (n > r || (n == r && sorted_suit[j - 1] >= s))
                break;
            sorted_rank[j] = n;
            sorted_suit[j] = sorted_suit[j - 1];
        }
        sorted_rank[j] = r;
        sorted_suit[j] = s;
    }
    for (i = 0; i != 8; ++i) {
        best_ranks[i] = sorted_rank[i];
        suits[i] = sorted_suit[i];
    }
    gaps(best_ranks);
    if (suits[7])
        return;                 /* the flush of the last cards stays */

    /* A card with no suit ends the count. */
    for (s = SUIT_MAX; s; --s) {
        n = 0;
        for (i = 0; i != 8 && suits[i]; ++i)
            if (suits[i] == s)
                ++n;
        if (n >= 3)
            break;
    }
    flush_cards = s ? n : 0;
    flush_suit = s;
    j = 0;
    for (i = 0; i != 8; ++i)
        if (suits[i] == s)
            flush_ranks[j++] = best_ranks[i];
    while (j != 8)
        flush_ranks[j++] = 0;
    gaps(flush_ranks);
}

/* Looks for cards with distances that add up to `need`. */
static uint8_t run_at;
static uint8_t run(const uint8_t *rank, uint8_t need)
{
    const uint8_t *gap = rank + 8;
    uint8_t at = 0, i, left;

    for (;;) {
        left = need;
        for (i = at; gap[i] <= left; ++i) {
            left -= gap[i];
            if (!left) {
                run_at = at;
                return 1;
            }
        }
        ++at;
        /* the card after the next start */
        if (!rank[at + 1])
            return 0;
    }
}

/* Gives a number to the cards other than those of rank `but`: how many sets of
 * lower cards there are. Not all of them count in a hand of fewer than 5. */
static void tie(uint8_t high, uint8_t but, const uint8_t *rank)
{
    static const uint8_t factorial[5] = { 1, 1, 2, 6, 24 };
    uint8_t i = 4, k = 0, c, j;
    int8_t n;
    uint16_t product;

    tie_count = 0;
    tie_sum = (uint16_t)(high << 1) << 8;
    while (!rank[i])
        --i;
    n = (int8_t)i - 1;
    if (rank[i] >= but) {
        n -= 2;
        --i;
        if (n < 0)
            return;
    }
    for (++n; n; --n, --i) {
        if (rank[i] == but)
            continue;
        ++k;
        c = rank[i] - k - 2;
        product = 1;
        for (j = k; j; --j)
            product *= c++;
        tie_sum += product / factorial[k];
        tie_count = k;
        value = tie_sum;
    }
}

static void swap_to(cards_t *c, uint8_t from, uint8_t to)
{
    uint8_t r = c->rank[from], s = c->suit[from];

    while (from != to) {
        c->rank[from] = c->rank[from - 1];
        c->suit[from] = c->suit[from - 1];
        --from;
    }
    c->rank[to] = r;
    c->suit[to] = s;
}

/* Puts the straight or the flush first. */
static void order_run(cards_t *c, uint8_t suit)
{
    uint8_t i, j, want, r, s;

again:
    want = top_rank;
    for (i = 0; i != 5; ++i) {
        if (want) {
            if (want != c->rank[i])
                goto away;
            if (--want == 2)
                want = RANK_MAX;
        }
        if (suit && suit != c->suit[i])
            goto away;
    }
    return;
away:
    r = c->rank[i];
    s = c->suit[i];
    for (j = i; c->rank[j + 1]; ++j) {
        c->rank[j] = c->rank[j + 1];
        c->suit[j] = c->suit[j + 1];
    }
    c->rank[j] = r;
    c->suit[j] = s;
    goto again;
}

/* Puts the cards of rank a first, then those of rank b. */
static void order_sets(cards_t *c, uint8_t a, uint8_t b)
{
    uint8_t i, front = 0;

    while (a) {
        for (i = front; i != 8 && c->rank[i]; ++i)
            if (c->rank[i] == a)
                swap_to(c, i, front++);
        a = b;
        b = 0;
    }
}

/* The highest rank that is there n times or more, or 0. */
static uint8_t set_of(uint8_t n)
{
    uint8_t i;

    for (i = 0; best_ranks[i + n - 1]; ++i)
        if (best_ranks[i] == best_ranks[i + n - 1]) {
            top_rank = best_ranks[i];
            return top_rank;
        }
    return 0;
}

/* The highest pair other than top_rank, or 0. A pair above top_rank also ends
 * the search with 0: three of a kind under a pair is not a full house. */
static uint8_t second_pair(void)
{
    uint8_t i;

    for (i = 0; best_ranks[i + 1]; ++i)
        if (best_ranks[i] == best_ranks[i + 1] && best_ranks[i] != top_rank)
            return best_ranks[i] < top_rank ? best_ranks[i] : 0;
    return 0;
}

/* The strength. With `order`, the cards change places: the five that count
 * first. */
uint16_t eval(cards_t *c, uint8_t order)
{
    uint8_t i, a, b;

    eval_sort(c);
    if (order)
        for (i = 0; i != 8; ++i) {
            c->rank[i] = best_ranks[i];
            c->suit[i] = suits[i];
        }
    gap_rank = gap_rank2 = 0;
    if (best_ranks[4]) {
        if (flush_ranks[4]) {
            if (run(flush_ranks, 4)) {
                top_rank = flush_ranks[run_at];
                value = (uint16_t)((top_rank + 0x59) << 1) << 8;
            } else {
                tie(flush_ranks[0] + 0x35, flush_ranks[0], flush_ranks);
                top_rank = 0;
            }
            if (order)
                order_run(c, flush_suit);
            return value;
        }
        if (run(best_ranks, 4)) {
            top_rank = best_ranks[run_at];
            value = (uint16_t)((top_rank + 0x2D) << 1) << 8;
            if (order)
                order_run(c, 0);
            return value;
        }
    }

    /* What is missing for a straight: both ends, then each hole. i is a place in
     * the row, from the one before the first gap. */
    i = 8;
    if (run(best_ranks, 3)) {
        a = best_ranks[run_at];
        gap_rank = a - 4;
        gap_rank2 = a + 1;
        if (gap_rank2 > RANK_MAX)
            gap_rank2 = 0;
        i = run_at + 9;
    }
    for (;;) {
        b = 10;
        for (a = i; eval_row[a] <= b; ++a) {
            b -= eval_row[a];
            if (!b)
                break;
        }
        if (b) {
            ++i;
            if (!eval_row[i - 7])
                break;
            continue;
        }
        while (eval_row[i] != 8)
            ++i;
        ++i;
        gap_rank2 = gap_rank;
        gap_rank = eval_row[i - 9] - 1;
        if (i == EVAL_ROW)
            break;
    }

    b = 0;
    if ((a = set_of(4)) != 0) {
        value = (uint16_t)((a + 0x4F) << 1) << 8;
    } else if ((a = set_of(3)) != 0) {
        b = second_pair();
        value = b ? ((uint16_t)((a + 0x42) << 1) << 8) | b : (uint16_t)((a + 0x23) << 1) << 8;
    } else if ((a = set_of(2)) != 0) {
        b = second_pair();
        if (b) {
            for (i = 0; best_ranks[i] == a || best_ranks[i] == b; ++i)
                ;
            value = ((uint16_t)((a + 0x16) << 1) << 8) | (uint8_t)((b << 4) + best_ranks[i]);
        } else {
            tie(a + 0x0A, a, best_ranks);
        }
    } else {
        a = best_ranks[0];
        value = ((uint16_t)(a - 3) << 8) | a;
        tie(a - 3, a, best_ranks);
        return value;
    }
    if (order)
        order_sets(c, a, b);
    return value;
}

/* 1: high card, 2: pair, and so on. From a full house up it is always 10. */
uint8_t class_of(uint8_t high)
{
    uint8_t c, n;

    high = (high & 0x80) | (high >> 1);
    for (c = 0; c != 9; ++c) {
        n = TAB(AT_CLASS + c);
        if (high < n) {
            top_rank = high - n + 0x10;
            return c + 1;
        }
        high -= n;
    }
    top_rank = high - 0xDD + 0x10;
    return 10;
}
