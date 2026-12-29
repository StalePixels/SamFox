# The pictures of Sam

Every picture of the original has a new one in its place, with no mask. [New pictures](https://www.stalepixels.com/dev/spooge/docs/new-pictures/), in the SPO/OGE docs, has the method, for any game. This page has what is only in this one.

The pictures of the original are replaced by Sam, who is a fox. No program in this project unpacks or shows them. The rest of the game still comes from the player's file: the font, the cards, the words, the tables of the poker player and the tune.

- **The places** are in `docs/map.md`, in "The photos" and "A hand".
- **The drawing**: `title.py` draws picture 0, the title. `scenes.py` draws pictures 1 to 6, one for each place. `studio.py` has what both use: the light, the materials and Sam. They need Pillow and numpy, and write `art/fox/0.png` to `6.png`.

  ```
  python3 tools/art/title.py
  python3 tools/art/scenes.py
  ```

- **The palettes** are the sets `title` and `fox`:

  ```
  tools/masks.py palette title art/fox/0.png
  tools/masks.py palette fox art/fox/1.png
  ```

- **The packing** is in `pack.py`, which the `Makefile` runs. `scene_show(n)` in `src/scene.c` shows picture `n`.
- **The check** that the original is not there. Run it before each commit and each release:

  ```
  python3 tools/check_clean.py original/SAMFOX.TAP build/release/SamFox.nex
  ```
