/* What the screen reads. This file links in main memory. */
#include "rules.h"

rules_state_t rules;
uint8_t rules_tables[RULES_TABLES_SIZE];

const rules_piece_t rules_pieces[RULES_PIECES] = {
    { 0x6653, 9, 0 },           /* hands in each class */
    { 0x6AFD, 12, 9 },          /* the weights of a new deal */
    { 0x6B3B, 1, 21 },          /* low byte of the first seed */
    { 0x6F90, 478, 22 },        /* odds of a raise and a call */
    { 0x727D, 5, 500 },         /* what is too weak after two raises */
    { 0x77C8, 47, 505 },        /* worth of a draw, then the style */
    { 0x811C, 5, 552 },         /* bets still to come */
    { 0x8688, 6, 557 },         /* how an action changes the cash factor */
    { 0xEAD2, 4, 563 },         /* the factors of a new game */
    { 0x6C7C, 1, 567 },         /* a raise with two of a suit, in 100 */
    { 0xEE38, 7, 568 },         /* what is behind the notes: see notes_t */
};
