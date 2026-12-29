# How to replace the graphics of a game completely

SPO/OGE has two ways to give an old game new pictures.

| | A mask | A replacement, as in this game |
|---|---|---|
| Your picture | is painted over the original's, and keeps its shapes | is new, and can show anything |
| In git and in the NEX | the difference between the two pictures | the whole picture |
| Needs the original's picture | yes, on your computer and on the Next | no, it is never read |
| Tool | `tools/masks.py` | `tools/art/pack.py` in this project |

Use a replacement when the new picture must not have the original's shapes, or when a mask would show too much. A mask is your picture XOR the original's, and a set pixel of the original counts as 0xFF. So when your colours are all below 128, the top bit of the mask is the original's picture, in plain sight. For line art that says little. For a digitised photo it is the photo.

Here the pictures of the original are replaced by Sam, who is a fox. No program in this project unpacks or shows them. The rest of the game still comes from the player's file: the font, the cards, the words, the tables of the poker player and the tune.

## The steps

### 1. Find the slots, not the pictures

For each picture of the original, write in the map: when it shows, for how long, its size, what the game prints on it, and what ends it. That is all a replacement needs. `docs/map.md` has it for this game, in "The photos" and "A hand".

### 2. Draw

- `title.py` draws picture 0, the title.
- `scenes.py` draws pictures 1 to 6, one for each slot.
- `studio.py` has what both use: the light, the materials and Sam.

```
python3 tools/art/title.py
python3 tools/art/scenes.py
```

They need Pillow and numpy, and write `art/fox/0.png` to `6.png`. You can use any other editor. A picture is an 8-bit palette PNG of 256x192. Each colour has 3 bits for red, green and blue, and index 227 is not used. Leave a quiet strip where the game prints.

`.gitignore` hides the PNGs in `art/`, because a picture made with a mask has the original's shapes. These have none, so its last line lets `art/fox/` in.

### 3. Make the palettes

A palette file is a set in `gfx/pictures.json`, also when no picture there uses it. This game has two sets of 256 colours, `title` and `fox`, and no pictures, regions or groups.

```
tools/masks.py palette title art/fox/0.png
tools/masks.py palette fox art/fox/1.png
```

### 4. Pack them into the NEX

`pack.py` cuts each picture into the six 8K pages of Layer 2, packs each page with zx7, and ends the file with a table of their places. The `Makefile` runs it, and adds the file after the program and before SPO/OGE's own data. `.nexload` does not load that part, so the pictures take no RAM.

### 5. Show one

`scene_show(n)` in `src/scene.c` reads the table entry of picture `n`, loads its palette, and unpacks its pages straight to Layer 2. Nothing in it knows about the original.

### 6. Prove that the original is not there

```
python3 tools/check_clean.py original/SAMFOX.TAP build/release/SamFox.nex
```

It looks for the original's bytes in every file that git takes and in the NEX, also inverted and as pixels. Run it before each commit and each release.
