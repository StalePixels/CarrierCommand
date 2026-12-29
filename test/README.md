# Tests

Most tests run the original's own code, from the player's disk file, beside the game and compare the two. They need the file in `original/`, Python 3.9 or later with Pillow, and a C compiler for this computer. `core/machine.py` has the original in a Z80 core.

The tests on the Next need an emulator with its harness: MAME's `tbblue` driver, NextZXOS on an SD card image, and `run.py` of pinesy-harness.

| Variable | What it is |
|---|---|
| `CC_HARNESS` | the folder of pinesy-harness |
| `PINESY_HARNESS_IMAGES` | a folder for the SD card images, outside the project |
| `CC_BUILD` | `release`, or `debug` |
| `CC_HZ` | 60 for a display of 60 Hz |
| `CC_DISK` | `no`: the original is not on the card |
| `CC_NET` | `yes`: with the network, at real speed. A test of the download needs it |

## On this computer

| Test | What it compares |
|---|---|
| `../tools/map/check.py` | the map with the disk: every item decodes, and every byte is in one |
| `game/passes.py SEED GAMES PASSES` | whole games: the same keys, clicks and random numbers in both programs, and the state after each pass. Seeds can run side by side |
| `objects/single.py`, `objects/passes.py` | the rules of the things, alone and in scenes of fights, launches and landings |
| `strategy/run.sh` | islands, production, supply, the enemy carrier |
| `panel/run.sh` | input, clicks and messages |
| `pages/run.sh` | texts and signs of each page |
| `front/run.sh` | options, keys, the pages of the disk |
| `sound/effects.py`, `sound/tune.py` | the registers of the AY chips |
| `view/seen.py` | what the view leaves in the state |

## On the Next

Each part has a `next.py` (`view/test_next.py`) that builds it alone, runs it, and compares it with the same code on this computer.

`next/run.sh NAME SECONDS PROBE` runs the whole game with a Lua probe, and `next/keys.sh` with keys and snapshots only. `next/watch.lua` prints variables by name and makes clicks. `next/monkey.lua` clicks at random and finds what stops the game. `next/loading.py` compares the loading screen.

`leaks.py [NEX]` looks for bytes and texts of the original in the NEX and in the files for git.

## After a change

Run the tests of the part, then `game/passes.py`, then one run of the whole game on the Next.
