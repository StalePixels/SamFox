/* Plays the same hands in the original and in our rules, with the same seed and
 * the same choices, and compares the state at every decision.
 *
 * parity TAPE FIRST_SEED SEEDS HANDS MODE
 * MODE: auto (the computer plays both) or 0 to 9 (how often you raise). */
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "z80.h"
#include "../../src/rules/inside.h"

static z80_t z, fresh;
static uint32_t choice_seed;
static int mode, automatic, differences, decisions, hands, seed_now, asked;
static int acts[2][3], wins[3], busts, showdowns, rounds[8];

#define P1 0xEE6E
#define P2 0xF301
#define M(a) z.mem[(uint16_t)(a)]
#define W(a) (M(a) << 8 | M((a) + 1))
#define L(a) (M(a) | M((a) + 1) << 8)

typedef struct {
    uint8_t kind, value, seed_step;
    uint8_t cur, round, in, bet, checks, raises, left, match, stake;
    uint16_t seed, pot, cash;
    uint8_t deck[52], pack, hidden, up[17];
    struct {
        uint16_t money, cash, expect, flush, shown;
        uint8_t bust, out, paid, raises, acted, called, pair;
        uint8_t rank[8], suit[8], seen[17], suited[16];
        uint16_t strength[169], weight[185], before[185];
    } p[2];
} snap_t;

#define LOG_MAX 4000
static snap_t log_[LOG_MAX];
static int logged, checked;

static void snap_original(uint8_t kind, uint8_t value)
{
    snap_t *s = &log_[logged];
    int i, k;

    if (logged == LOG_MAX) {
        printf("log full\n");
        exit(2);
    }
    ++logged;
    memset(s, 0, sizeof *s);
    s->kind = kind;
    s->value = value;
    s->round = M(0xED68);
    s->in = M(0xED6D);
    s->seed = L(0x6B3B);
    s->pot = L(0xEDB5);
    s->pack = M(0xED6B);
    s->hidden = M(0xED6C);
    for (i = 0; i != 52; ++i)
        s->deck[i] = M(0xED81 + i);
    for (i = 0; i != 17; ++i)
        s->up[i] = M(0xED70 + i);
    if (kind != 'h') {
        s->cur = M(0xED5E);
        s->bet = M(0xEDB9);
        s->checks = M(0xEDBE);
        s->raises = M(0xEDBF);
        s->left = M(0xEDC0);
        s->match = M(0xEDBD);
        s->stake = M(0xEDC6);
        s->cash = L(0xEDB7);
    } else {
        s->in = 0;
    }
    for (i = 0; i != 2; ++i) {
        uint16_t p = i ? P2 : P1;
        s->p[i].money = W(p + 1);
        s->p[i].bust = M(p + 7) != 0;
        s->p[i].cash = W(p + 8);
        s->p[i].out = M(p + 0x0C) != 0;
        for (k = 0; k != 8; ++k) {
            s->p[i].rank[k] = M(p + 0x0F + k);
            s->p[i].suit[k] = M(p + 0x17 + k);
        }
        if (kind == 'h')
            continue;
        s->p[i].paid = M(p + 0x0E);
        s->p[i].expect = W(p + 0x30);
        s->p[i].flush = W(p + 0x32);
        s->p[i].shown = W(p + 0x34);
        s->p[i].pair = M(p + 0x36);
        s->p[i].raises = M(p + 0x37);
        s->p[i].acted = M(p + 0x39);
        s->p[i].called = M(p + 0x3A) != 0;
        for (k = 0; k != 17; ++k)
            s->p[i].seen[k] = M(p + 0x1F + k);
        for (k = 0; k != 16; ++k)
            s->p[i].suited[k] = M(p + 0x18E + 2 * k);
        for (k = 0; k != 169; ++k)
            s->p[i].strength[k] = W(p + 0x3C + 2 * k);
        for (k = 0; k != 185; ++k) {
            s->p[i].weight[k] = W(p + 0x1AE + 2 * k);
            s->p[i].before[k] = W(p + 0x320 + 2 * k);
        }
    }
}

static int bad(const char *what, int who, int k, unsigned was, unsigned is)
{
    if (++differences <= 12)
        printf("seed %d hand %d step %d ('%c'), round %d: %s[%d][%d] original %u ours %u\n",
               seed_now, hands, checked, log_[checked].kind, log_[checked].round, what, who, k, was, is);
    return 1;
}

static int check(const snap_t *s, uint8_t kind, uint8_t value)
{
    int i, k, e = 0;

#define SAME(name, a, b) do { if ((unsigned)(a) != (unsigned)(b)) e |= bad(name, 0, 0, (a), (b)); } while (0)
#define SAME2(name, a, b) do { if ((unsigned)(a) != (unsigned)(b)) e |= bad(name, i, k, (a), (b)); } while (0)
    SAME("kind", s->kind, kind);
    if (kind == 'a' || kind == 'e')
        SAME("action", s->value, value);
    SAME("seed", s->seed, rules.seed);
    SAME("pot", s->pot, rules.pot);
    SAME("pack", s->pack, bets.left);
    SAME("hidden", s->hidden, bets.hidden);
    for (i = k = 0; k != 52; ++k)
        SAME2("deck", s->deck[k], bets.deck[k]);
    for (k = 0; k != 17; ++k)
        SAME2("up", s->up[k], k < 13 ? bets.up_rank[k] : bets.up_suit[k - 13]);
    if (kind != 'h') {
        SAME("round", s->round, rules.round);
        SAME("in", s->in, rules.in);
        SAME("turn", s->cur, bets.cur);
        SAME("bet", s->bet, bets.bet);
        SAME("checks", s->checks, bets.checks);
        SAME("raise_count", s->raises, bets.raise_count);
        SAME("raises_left", s->left, bets.raises_left);
        SAME("to_match", s->match, bets.to_match);
        SAME("stake", s->stake, bets.stake);
        SAME("table cash", s->cash, bets.cash);
    }
    for (i = 0; i != 2; ++i) {
        const mind_t *m = &minds[i];
        const rules_player_t *p = &rules.player[i];
        k = 0;
        SAME2("money", s->p[i].money, p->money);
        SAME2("bust", s->p[i].bust, p->bust);
        SAME2("cash", s->p[i].cash, m->cash);
        SAME2("out", s->p[i].out, p->out);
        for (k = 0; k != 8; ++k) {
            SAME2("rank", s->p[i].rank[k], p->rank[k]);
            SAME2("suit", s->p[i].suit[k], p->suit[k]);
        }
        if (kind == 'h')
            continue;
        SAME2("paid", s->p[i].paid, p->paid);
        SAME2("expect", s->p[i].expect, m->expect);
        SAME2("flush", s->p[i].flush, m->flush);
        SAME2("shown", s->p[i].shown, m->shown);
        SAME2("shown_pair", s->p[i].pair, m->shown_pair);
        SAME2("raises", s->p[i].raises, m->raises);
        SAME2("acted", s->p[i].acted, m->acted);
        SAME2("called", s->p[i].called, m->called);
        for (k = 0; k != 17; ++k)
            SAME2("seen", s->p[i].seen[k], k < 13 ? m->seen_rank[k] : m->seen_suit[k - 13]);
        for (k = 0; k != 16; ++k)
            SAME2("suited", s->p[i].suited[k], m->suited[k]);
        for (k = 0; k != 169; ++k)
            SAME2("strength", s->p[i].strength[k], m->strength[k]);
        for (k = 0; k != 185; ++k) {
            SAME2("weight", s->p[i].weight[k], m->weight[k]);
            SAME2("before", s->p[i].before[k], m->before[k]);
        }
    }
    return e;
}

void rules_trace(uint8_t kind, uint8_t value)
{
    if (checked >= logged) {
        printf("seed %d hand %d: ours goes on after step %d\n", seed_now, hands, logged);
        exit(1);
    }
    if (check(&log_[checked], kind, value)) {
        printf("stopped at the first step with a difference\n");
        exit(1);
    }
    ++checked;
    if (kind == 'a') {
        ++decisions;
        ++acts[bets.cur - 1][value];
        ++rounds[rules.round];
    }
}

/* The choices, the same for both. */
static uint8_t choice(int bet, int may_raise)
{
    uint32_t r;

    choice_seed = choice_seed * 1103515245u + 12345u;
    r = choice_seed >> 16 & 0x7FFF;
    ++asked;
    if (!bet)
        return r % 10 < (unsigned)mode ? 2 : 0;
    if (r % 10 < (unsigned)mode && may_raise)
        return 2;
    return r / 10 % 12 ? 1 : 0;
}

/* The original, from the start of a hand to the end of it. */
static void original_hand(void)
{
    long steps = 0;

    while (z.pc != 0x5B52) {
        if (++steps > 400000000L) {
            printf("seed %d hand %d: the original does not come back, pc %04X\n", seed_now, hands, z.pc);
            exit(3);
        }
        switch (z.pc) {
        case 0x5D6F: case 0x7FE3: case 0x5D5F: case 0x5F43: case 0x5CD1: case 0x5DE2: case 0x5FF1:
        case 0x5DCF: case 0x5CB3:   /* the screen, the sound and the waits */
            z.pc = M(z.sp) | M(z.sp + 1) << 8;
            z.sp += 2;
            continue;
        case 0x5C86:                /* the player's choice */
            z.d = choice(M(0xEDB9), M(0xEDC0));
            z.pc = M(z.sp) | M(z.sp + 1) << 8;
            z.sp += 2;
            continue;
        case 0x6B3D:
            snap_original('d', 0);
            break;
        case 0x6BE4:                /* H is the action when it is Sam's */
            snap_original('a', z.d);
            break;
        case 0x6C0B:
            if (!M(0xED67) && M(0xED5E) == 1 && (M(0xEDB9) | M(0xED69)))
                snap_original('a', z.d);
            break;
        case 0x6C37:
            snap_original('e', z.d);
            break;
        case 0x6367:
            ++showdowns;
            break;
        }
        z80_step(&z);
    }
    snap_original('h', 0);
    z80_step(&z);
}

/* What the rules ask of the screen. */
void table_new_hand(void) {}
void table_deal(uint8_t p, uint8_t place, uint8_t r, uint8_t s, uint8_t d) { (void)p; (void)place; (void)r; (void)s; (void)d; }
void table_money(uint8_t p) { (void)p; }
void table_pot(void) {}
void table_turn(uint8_t p) { (void)p; }
void table_action(uint8_t p, uint8_t a, uint8_t n) { (void)p; (void)n; if (a == ACT_BUST) ++busts; }
void table_actions_clear(void) {}
void table_out(uint8_t p) { (void)p; }
void table_show(uint8_t p, uint8_t place, uint8_t r, uint8_t s)
{
    /* The original has sorted this player's cards in the same way. */
    (void)place; (void)r; (void)s; (void)p;
}
void table_win(uint8_t p, uint16_t n, uint8_t s) { (void)n; (void)s; ++wins[rules.in == 2 ? 2 : p]; }
void table_think(void) {}
uint8_t table_choose(const uint8_t *a, const uint8_t *n, uint8_t count)
{
    uint8_t i, c = choice(bets.bet, bets.raises_left);

    (void)n;
    if (!bets.bet)
        c += 3;
    for (i = 0; i != count; ++i)
        if (a[i] == c)
            return c;
    printf("choice %d is not offered\n", c);
    exit(1);
}

int main(int argc, char **argv)
{
    static uint8_t tape[65536];
    FILE *f;
    int i, k, first, seeds, want;

    if (argc != 6 || !(f = fopen(argv[1], "rb"))) {
        printf("parity TAPE FIRST_SEED SEEDS HANDS auto|0..9\n");
        return 2;
    }
    if (fread(tape, 1, sizeof tape, f) != 48286) {
        printf("not the right tape\n");
        return 2;
    }
    fclose(f);
    first = atoi(argv[2]);
    seeds = atoi(argv[3]);
    want = atoi(argv[4]);
    automatic = !strcmp(argv[5], "auto");
    mode = atoi(argv[5]);
    memcpy(fresh.mem + 0x4000, tape + 1660, 46625);
    for (i = 0; i != RULES_PIECES; ++i)
        memcpy(rules_tables + rules_pieces[i].at, tape + RULES_FILE_OFFSET(rules_pieces[i].address), rules_pieces[i].length);
    rules_auto = automatic;

    for (seed_now = first; seed_now != first + seeds; ++seed_now) {
        uint32_t mine = seed_now * 7919u + mode;

        memcpy(&z, &fresh, sizeof z);
        z.sp = 0xFFF0;
        z.pc = 0x5B28;
        z.mem[0x6B3C] = seed_now;
        z.mem[0xED67] = automatic ? 0x80 : 0;
        z.f = 0;
        while (z.pc != 0x5B4F) {        /* the start of a game */
            if (z.pc == 0x5D6F || z.pc == 0x7FE3 || z.pc == 0x5CD1 || z.pc == 0x868F) {
                z.pc = M(z.sp) | M(z.sp + 1) << 8;
                z.sp += 2;
                continue;
            }
            z80_step(&z);
        }
        memset(minds, 0, sizeof minds);
        memset(&rules, 0, sizeof rules);
        rules_init(seed_now);
        for (hands = 0; hands != want; ++hands) {
            logged = checked = 0;
            choice_seed = mine;
            original_hand();
            choice_seed = mine;
            asked = 0;
            rules_hand();
            mine = choice_seed;
            if (checked != logged) {
                printf("seed %d hand %d: ours stops at step %d of %d\n", seed_now, hands, checked, logged);
                return 1;
            }
            k = rules.player[YOU].money;
            /* A bust player: the original starts a new game. */
            if (M(0xED66)) {
                z.pc = 0x5B28;
                if (!rules.over)
                    printf("ours did not see the bust\n");
            } else {
                z.pc = 0x5B35;
            }
            /* the number of pictures, by the original's code, without a picture */
            {
                static z80_t c;
                memcpy(&c, &z, sizeof c);
                c.pc = 0x5B5C;
                while (c.pc != 0x5B82)
                    z80_step(&c);
                if (c.a != rules_pictures()) {
                    printf("pictures: money %d original %d ours %d\n", k, c.a, rules_pictures());
                    return 1;
                }
            }
            while (z.pc != 0x5B4F) {
                if (z.pc == 0x5D6F || z.pc == 0x7FE3 || z.pc == 0x5CD1 || z.pc == 0x868F) {
                    z.pc = M(z.sp) | M(z.sp + 1) << 8;
                    z.sp += 2;
                    continue;
                }
                z80_step(&z);
            }
        }
    }
    printf("%s seeds %d-%d: %d hands, %d decisions, %d differences; you %d/%d/%d sam %d/%d/%d (pass or check/call/raise); "
           "wins %d %d split %d; %d busts, %d showdowns; decisions by cards %d %d %d %d %d\n",
           argv[5], first, first + seeds - 1, seeds * want, decisions, differences,
           acts[0][0], acts[0][1], acts[0][2], acts[1][0], acts[1][1], acts[1][2],
           wins[0], wins[1], wins[2] / 2, busts, showdowns / 2, rounds[3], rounds[4], rounds[5], rounds[6], rounds[7]);
    return differences != 0;
}
_Static_assert(offsetof(notes_t, end) == EVAL_ROW - 7, "the row has the original's size");
