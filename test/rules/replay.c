/* Plays the game of a record of test/onnext.lua with the native rules, and
 * compares the state at each question. usage: replay ORIGINAL RECORD */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../src/rules/inside.h"

#define STATE 52
static FILE *record;
static long asks;

static void stop(const char *why)
{
    printf("%s after %ld questions\n", why, asks);
    exit(strcmp(why, "no differences") != 0 || asks < 10);
}

uint8_t table_choose(const uint8_t *actions, const uint8_t *amounts, uint8_t n)
{
    static uint8_t want[1 + STATE + sizeof minds];
    size_t i;
    (void)amounts;
    if (fread(want, 1, sizeof want, record) != sizeof want)
        stop("no differences");
    if (sizeof rules != STATE)
        stop("rules_state_t has another size here");
    for (i = 0; i < STATE; ++i)
        if (((uint8_t *)&rules)[i] != want[1 + i]) {
            printf("state byte %zu: %u, on the Next %u\n", i, ((uint8_t *)&rules)[i], want[1 + i]);
            stop("DIFFERENT");
        }
    for (i = 0; i < sizeof minds; ++i)
        if (((uint8_t *)minds)[i] != want[1 + STATE + i]) {
            printf("minds byte %zu: %u, on the Next %u\n", i, ((uint8_t *)minds)[i], want[1 + STATE + i]);
            stop("DIFFERENT");
        }
    ++asks;
    if (!memchr(actions, want[0], n))
        stop("a choice that is not offered");
    return want[0];
}

void rules_trace(uint8_t k, uint8_t v) { (void)k; (void)v; }
void table_new_hand(void) { }
void table_deal(uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint8_t e) { (void)a; (void)b; (void)c; (void)d; (void)e; }
void table_money(uint8_t p) { (void)p; }
void table_pot(void) { }
void table_turn(uint8_t p) { (void)p; }
void table_action(uint8_t p, uint8_t a, uint8_t n) { (void)p; (void)a; (void)n; }
void table_actions_clear(void) { }
void table_out(uint8_t p) { (void)p; }
void table_show(uint8_t p, uint8_t l, uint8_t r, uint8_t s) { (void)p; (void)l; (void)r; (void)s; }
void table_win(uint8_t p, uint16_t a, uint8_t s) { (void)p; (void)a; (void)s; }
void table_think(void) { }

int main(int argc, char **argv)
{
    FILE *f;
    int i, seed;
    if (argc != 3 || !(f = fopen(argv[1], "rb")) || !(record = fopen(argv[2], "rb")))
        return 2;
    for (i = 0; i < RULES_PIECES; ++i) {
        fseek(f, RULES_FILE_OFFSET(rules_pieces[i].address), SEEK_SET);
        if (fread(rules_tables + rules_pieces[i].at, 1, rules_pieces[i].length, f) != rules_pieces[i].length)
            return 2;
    }
    if ((seed = fgetc(record)) == EOF)
        stop("an empty record");
    rules_init((uint8_t)seed);
    for (;;)
        rules_hand();
}
