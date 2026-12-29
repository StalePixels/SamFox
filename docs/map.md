# The original's map

Where each thing is in the player's file, and the rules of the game. `tools/map/map.json` is the full list, and `tools/map/check.py ORIGINAL` checks it and writes the fonts, cards, texts and tables to `build/map/`.

Addresses are those of the running game. Words in the players' records have the high byte first. All other words have the low byte first.

## The file

`SAMFOX.TAP` has 48286 bytes, in four blocks.

| Data at | Length | What |
|---|---|---|
| 3 | 17 | the header of the BASIC program |
| 24 | 192 | the BASIC program, with a loader in machine code |
| 220 | 1436 | the tune and its player, for 0xFA64 |
| 1660 | 46625 | the game, for 0x4000 |

Offset in the file = 1660 + address - 0x4000, and for the tune 220 + address - 0xFA64.

The tape is a copy of a running game. The loader puts the registers back and the game goes on while it shows a picture and plays the tune. After a key comes the first hand, with 999 for each player, the seed 0x9E75, and a cash factor of 0xF200 for YOU and 0x8000 for SAM. So the first hand from the tape always has the same cards. The code at 0x5B28 starts every later game, with 0x8000 for both. The bytes from 0x5B00 to 0x5B27 are a start that the tape never runs. It takes the high byte of the seed from the register R.

## The photos

The loading screen at 0x4000 and the six pictures behind the pointers at 0x5F33 are photos. The map has their addresses and sizes only. Nothing in this project unpacks, shows or copies them.

A packed picture starts with the address of a list of places on the screen. Its bytes follow, up to that list. At each place of the list there is a count and one byte to repeat. Everywhere else there is one byte for one byte. After the list come two bytes that are not used. Pictures 1 to 5 are in this order from 0x9B43, and picture 6 is before them, at 0x89B8.

## The screen

- **Font**: 0x8690, character 32 and up, 8 bytes each.
- **Front of a card**: 5 cells wide and 7 high with its edge. The cells are 8 bytes each at 0x6126 + 8 * code. Code 0x11 + rank - 2 is the rank, for ranks 3 to 15. The six cells of a suit start at 0x1F + 6 * (suit - 3), two in a row. Codes 0x37 to 0x3A are the corners and 0x3B is the edge. `0x6191 + suit - 2` is the ink of the suit.
- **Back of a card**: 4 by 7 cells, codes 0x0E to 0x29, at 0x648B + 8 * code.
- **Places**: a card starts at row 13, column 23, and slides to its column, then to its row. The table at 0x6306 has the row for YOU, 14, and 0x6309 that for SAM, 0xFA. The columns are at 0x630B, 7 for SAM and then 7 for YOU, and the showdown has its own at 0x6319.
- **Words of the actions**: a chain from 0xEADD. Each has its number, the address of the next one, and a text that ends with 0. In a text, 10 comes before a colour and 13 starts a new line.
- **Numbers**: YOU have your money at row 10, column 1, and SAM at row 12, column 27. The pot is at row 12, column 14, with its word above it.

## The tune

Two voices, at 0xFB6E and 0xFDA0. One byte is one step for each voice, and 0x40 ends the voice, which then starts again. The half period is in the table at 0xFB38, at note + 12, and note 41 is silence. The byte at 0xFA87 is the speed. The tune plays after a picture, until a key.

## The sounds

A word for each action at 0x804F leads to its sound. The loop at 0x803D waits `HL` times and turns the speaker over. A tone calls it `E` times.

## The keys

SPACE shows the next choice, ENTER takes it, and Q asks if you are sure. After Y the original resets the machine.

The choices are CHECK or BET with no bet on the table, PASS, CALL or RAISE with a bet, and PASS or CALL when no raise is left.

## A hand

Seven-card stud. A rank is 3, the two, to 15, the ace. A suit is 3 to 6.

1. Each player pays an ante of 1.
2. Two cards face down, then one face up. The lower card of the two that show starts, and must bet 1. A raise adds 3 the first time and 5 after that.
3. A fourth card, a fifth, a sixth and a seventh, all face down, each with a round of bets. The better cards 3 to 6 start. With equal cards, the suit of the first one decides.
4. Bets and raises add 5 after the fourth card, or 10 when cards 3 and 4 of a player are a pair. After the other cards they add 10.
5. The showdown.

Only the third card of SAM is ever to be seen. But the computer uses cards 3 to 6 of both players as if they showed, in its own choices and in who starts. So SAM knows more of your cards than you know of his.

- **Checks**: a round is over when both have checked. After a bet, it is over when all others have called or passed.
- **Raises**: 14 in one round at most.
- **Money**: who has less than the cost pays all of it, is bust, and plays the hand to the end. The pot still gets the whole cost. After a hand with a bust, a new game starts with 999 each.
- **The pot** goes to the winner. When both hands are equal, each gets half, and an odd 1 is lost.
- **The first two cards** are always with the high one first.
- **Pictures**: with less than 1000, one shows after a hand. Otherwise 1 + (money - 1000) / 190 show, 6 at most.

### Cards from the pack

`rnd(left)` gives a number from 1 to the cards that are left. The card is that free one in the pack, counted from the lowest suit and rank. The players get their cards in turn, YOU first.

`rnd(n)`: seed * 75 has a low word and a high byte. The new seed is low - high, and 1 less when low >= high. The result is seed * n / 65536 + 1.

### The value of a hand

One word. The high byte has the class and the rank, and the low byte the other cards.

| Class | High byte |
|---|---|
| high card | rank - 3 |
| pair | 2 * (rank + 10) |
| two pairs | 2 * (high rank + 22) |
| three of a kind | 2 * (rank + 35) |
| straight | 2 * (rank + 45) |
| flush | 2 * (rank + 53) |
| full house | 2 * (rank + 66) |
| four of a kind | 2 * (rank + 79) |
| straight flush | 2 * (rank + 89) |

- **The other cards** of a high card, a pair and a flush: the number of sets of lower cards. For the k-th of them, from the lowest up, it is the number of ways to take k from rank - 3 and k - 1 more. It starts from the fifth card, and when the fifth card is not below the pair, it takes only two of the others. With few cards it can take none, and then the value is that of the evaluation before.
- **Two pairs**: 16 * low rank + the fifth card, in one byte.
- **Full house**: the rank of the pair.
- **Fault**: three of a kind with a higher pair is only three of a kind.
- **Fault**: a card with no suit ends the count for a flush. When the eighth place has a suit, the flush cards of the evaluation before stay.

The table at 0x6653 has how many ranks each class has. A high byte of 0x80 or more is class 10.

## The computer player

For each player the game has 169 words of weight, one for each pair of hidden ranks, high rank first, and 16 for pairs of hidden suits. The sum of each table is 0xFE80 to 0xFFFF. There are also 169 strengths, one for each pair with cards 3 to 6.

The players' records are at 0xEE6E and 0xF301, 0x493 bytes each.

| At | What |
|---|---|
| +0x00 | style, 0 for YOU and 1 for SAM. Only style 1 is in the game |
| +0x01 | money |
| +0x07 | bust |
| +0x08, +0x0A | the cash factor, and the one for a call |
| +0x0C | passed |
| +0x0E | paid in this round |
| +0x0F, +0x17 | 8 ranks, 8 suits |
| +0x1F, +0x2C | cards seen, by rank and by suit |
| +0x30 | mean strength |
| +0x32 | best flush |
| +0x34 | strength of what shows |
| +0x36 | the pair that shows |
| +0x37, +0x38, +0x39, +0x3A | raises, the count of raises at the last answer, answers, last answer was no call |
| +0x3C | strengths, 169 words |
| +0x18E | 16 suit pairs: 1 for four of a suit, 2 for more |
| +0x1AE, +0x300 | weights of ranks, weights of suits |
| +0x320, +0x472 | both, before the last action |

### What changes the weights

- **A new hand** sets them from the table at 0x6AFD: one weight for equal ranks or suits and one for different ones.
- **A card face up**: each weight with its kind times (left - 1) / left, or (left - 2) / left for the pair of it.
- **An action**: see below.
- **The last card**: the weights are put together by class of hand, and parts of them go to the hands that one more card can make. **Fault**: the new strengths are written one byte too far, so that they are 2, 4, 6 and so on in place of 512, 1024, 1536. From then on SAM believes that almost any hand wins.

### What an action tells

For each pair of the player who acts, the game works out what he would do with it:

1. `high` is the strength that wins with the chance of his style, and `low` the one that wins with the chance that the pot asks for. Each is found by halves, to 32.
2. Above `high` he raises. Below it he raises with a good draw, and else calls with a strength above `low` or a draw that is worth the bet. Otherwise he passes.
3. The weights of the three groups change by the cash factors of the player, and one group gets the rest. **Fault**: the rest is made with the low word of a product.
4. A weight never goes below 16. The weights of suits go down to 100 / 256 for four of a suit.

The cash factor of YOU changes with every action, by the table at 0x8688, and stays for the next hands. **Fault**: it takes the low word of the product, so that it is close to random.

### What SAM does

First he may bluff from what shows (the tables from 0x6FBD), when a raise is left. Otherwise:

1. `win` is the chance that his hand is the best, from the weights of the others.
2. `draw` is the chance that a card to come makes it the best.
3. `win`, `draw` and what the pot asks for give a number from 0 to 3 for how good the hand is.
4. The round, the bets, the raises and the calls choose a table from 0x6F90 on, and the number chooses the byte in it. The byte is 11 * call + raise, in steps of 10 in 100. Bit 7 takes 5 from both.
5. A random number from 0 to 99 below `raise` is a raise. Below `raise` + `call` it is a call. Otherwise he passes.

With cards 3 and 4 of one suit, in round 4, a call becomes a raise 20 times in 100.

**Faults** that the rules keep:

- When a player looks at the others, the count is one too far. YOU, played by the computer, sees only himself, and SAM sees himself and YOU.
- The search for the card that a straight needs can run out of its table, through the variables behind it, up to an 8 at 0xEE3E. A rank that is not one then counts as a card to come. `src/rules/inside.h` has the same variables in the same order for this.
- When every weight is 0, the original never comes back. Our rules go on.
