# Test of the rules

`run.sh` plays the same hands with the original's code and with `src/rules/`, and compares them at every decision: cards, pack, seed, pot, money, bets, and all that the computer player knows. The original runs in a small Z80 interpreter, with its screen, sound and waits left out. It never shows or unpacks a picture.

```
ORIGINAL=path/to/SAMFOX.TAP test/rules/run.sh
```

It needs a C compiler on the computer. It runs one process for each way to play: `auto`, where the computer plays both, and 0 to 9, for how often YOU raise.

| Variable | What | When it is empty |
|---|---|---|
| `ORIGINAL` | the player's file | it stops |
| `FIRST` | the first seed, to 255 | 1 |
| `SEEDS` | how many seeds | 10 |
| `HANDS` | hands for each seed | 60 |

A difference stops the run and names the seed, the hand, the step and the value.
