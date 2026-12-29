# Tests

- `rules/run.sh` plays the rules against the original's own code. See `rules/README.md`.
- `scenarios/play.scn` runs the program in MAME with the pinesy harness. It needs `play.lua` as its probe.

| Variable | What |
|---|---|
| `SAMFOX_NEX` | the program |
| `SAMFOX_TAP` | the original |
| `SAMFOX_MAP` | the link map of the same build, for `play.lua` |
| `SAMFOX_LOG` | where `play.lua` writes its checks |
| `PINESY_HARNESS_PROBE` | the full path of `play.lua` |

`onnext.sh` compares the rules as they run on the Next with the same rules on this computer, at every question of three games. It also needs `HARNESS`, the folder of the pinesy harness. `scenarios/missing.scn` starts the program with no original and no WiFi: it must say so.

`play.lua` writes one line for each check, `ok` or `FAIL`, and `DONE` at the end.
