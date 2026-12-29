# Sam Fox Strip Poker

An enhancer for the ZX Spectrum Next, made with [SPO/OGE](https://github.com/StalePixels/SPOOGE): seven-card stud against Sam, who is a fox. He wears too many clothes. The more you win, the fewer he has.

It plays the poker of a game from 1986, with the player's own copy of the tape, `SAMFOX.TAP`. At start-up it finds that file on the SD card, or downloads it, and checks it. The font, the cards, the words, the tables of the computer player and the tune come from there. Without the file, the game does not start.

The pictures do not come from there. **This project is the SPO/OGE example of whole graphic replacement**: every picture of the original has a new one in its place, with no mask and nothing of the old one. [tools/art/README.md](tools/art/README.md) shows how to do that for another game.

## Play

Seven-card stud. Each player starts with 999. You get two cards face down, then five more, with a round of bets after each from the third card on. The best five of your seven cards count. After each hand Sam shows a picture: one when you have less than 1000, and one more for each 190 above that, six at most. A player who can't pay is bust, and the next hand is a new game.

| Key | What it does |
|---|---|
| SPACE | the next choice: CHECK or BET, or PASS, CALL or RAISE |
| ENTER | takes the choice |
| Q, then Y | ends the game |
| any key | goes on, at the title, after a hand and at a picture. Hold it for a moment |

## Build

You need Docker, git and Python 3.9 or later. After a clone, get the framework:

```
git submodule update --init
```

```
make            build/debug/SamFox.nex
make release    build/release/SamFox.nex
```

Put the NEX and `SAMFOX.TAP` in one folder on the SD card.

## Settings

`game.cfg` has the title, the colours of the start-up screen, the server, the original files. Its comments say what each value is. `make` stops at a wrong one and names it.

The original files are in `original/`, which git ignores. The tools read them there. The build does not need them.

`place` for the loading screen is empty on purpose: the game shows its own title.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
