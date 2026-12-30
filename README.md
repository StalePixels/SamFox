# Sam Fox Strip Poker

An enhancer for the ZX Spectrum Next, made with [SPO/OGE](https://github.com/StalePixels/SPOOGE): seven-card stud against Sam, who is a fox. He wears too many clothes. The more you win, the fewer he has.

It plays the poker of a game from 1986, with the player's own copy of the tape, `SAMFOX.TAP`. At start-up it finds that file on the SD card, or downloads it, and checks it. The font, the cards, the words, the tables of the computer player and the tune come from there. Without the file, the game does not start.

The pictures do not come from there. **This project is the SPO/OGE example of whole graphic replacement**: every picture of the original has a new one in its place, with no mask and nothing of the old one. [New pictures](https://www.stalepixels.com/dev/spooge/docs/new-pictures/) shows how to do that for another game, and [tools/art/README.md](tools/art/README.md) has what is only in this one.

<img src="docs/screenshots/1-title.png" width="256" height="192" alt="The title: Sam, a grumpy fox in a bowler hat, scarf and overcoat, with a fan of cards"> <img src="docs/screenshots/2-showdown.png" width="256" height="192" alt="A showdown on the green card table"> <img src="docs/screenshots/3-vest.png" width="256" height="192" alt="Sam in a string vest, shocked, one paw on his hat">

## Get the game

The game is on SPUN, the Next's package manager: [Sam Fox Strip Poker Enhancer](https://spun.nextbestnetwork.com/catalogue/icyxyz). On a Next with SPUN:

```
.spun get icyxyz
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/icyxyz/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/sam_fox_strip_poker](https://www.stalepixels.com/dev/spooge/sam_fox_strip_poker/).

## Play

Seven-card stud. Each player starts with 999. You get two cards face down, then five more, with a round of bets after each from the third card on. The best five of your seven cards count. After each hand Sam shows a picture: one when you have less than 1000, and one more for each 190 above that, six at most. A player who can't pay is bust, and the next hand is a new game.

| Key | What it does |
|---|---|
| SPACE | the next choice: CHECK or BET, or PASS, CALL or RAISE |
| ENTER | takes the choice |
| Q, then Y | ends the game |
| any key | goes on, at the title, after a hand and at a picture |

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
