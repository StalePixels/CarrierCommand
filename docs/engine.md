# The engine

How the parts fit. `docs/map.md` says what the original does. `src/game/state.h` is the state that all parts share, and `src/game/pages.h` has all pages.

## State

The state is one block at 0xB700 to 0xBFFF with the original's layout. So an address in the map is the address in the game, and a test compares the two programs byte for byte. The rules change it. Everything that draws reads it.

The player's file is a constant. The game reads it at fixed offsets into the pages `PAGE_ORIG_n` and never searches in it: each text, table and model has its address in the source.

## Parts

| Folder | What it does |
|---|---|
| `src/draw/` | main memory: boxes, lines, pictures and texts on Layer 2 (`draw.h` has the slots) |
| `src/game/` | main memory: the loop, the interrupt, what changes MMU slots |
| `src/rules/` | one pass of the rules. It never draws |
| `src/view/` | the picture of the world, in the window of 192x96 at (32, 16) of the hidden Layer 2 picture |
| `src/pages/` | what else can be in the window: map, stores, damage, messages, drones, fittings, information |
| `src/panel/` | icons, gauges, radar, status line, pointer, and what a click does |
| `src/front/` | title, options, keys, saved games, the end of a game |
| `src/sound/` | effects and the tune |

Code calls into a bank only from main memory, with `sp_far16`. A bank never calls another bank.

## Time

The rules run a pass each 9 frames of 1/50 s, the shortest pass of the original (`docs/map.md`). The view makes pictures between two passes: each thing and the eye is moved on by the part of the pass that has gone by.

## Colours of Layer 2, set `game`

| Index | Use |
|---|---|
| 0 | black |
| 1 to 15 | the Spectrum's colours: 1 to 7 normal, 9 to 15 bright. 8 is dark grey |
| 16 to 31 | sky, from the top to the horizon |
| 32 to 47 | sea, from the horizon to near |
| 48 to 63 | island: beach, grass, runway |
| 64 to 79 | mountain and rock |
| 80 to 95 | buildings |
| 96 to 111 | the player's carrier |
| 112 to 127 | the enemy's carrier |
| 128 to 143 | Manta, Walrus and drones of the player |
| 144 to 159 | the enemy's machines, missiles, pods |
| 160 to 175 | fire, shots, explosions, smoke |
| 176 to 223 | panel, icons, gauges |
| 224 to 226, 228 to 255 | pages in the window |
| 227 | transparent |

Each index has its owner in `tools/art/palette.py`. The title and the loading screen have sets of their own.

## A pass

`src/game/pass.c` has the order. `pass_first` runs the camera, the stick, and what the page leaves in the state. Then `src/main.c` makes pictures until the nine ticks have gone by. `pass_rest` runs the rules, the click and the message line. `view_keep` takes a copy of all places after the camera, so the pictures of the next nine ticks move from the last pass to this one. So what you see is up to one pass behind the rules, as in the original.

On a page without the world, one picture is drawn in a pass. The pointer is a hardware sprite and moves in each tick.

## Memory in slots

| Slots | What |
|---|---|
| 0, 1 | 64 rows of the hidden picture while something draws. The view has rows in 0 to 3 |
| 2, 3 | a bank of the original while something reads it, or the view's tables |
| 4, 5 | main memory, 0x8000 to 0xBFFF: code, the stack below 0xB6D8, the vectors at 0xB6E0, the state from 0xB700 |
| 6, 7 | the bank that runs |

`slots_home` puts the NextZXOS pages back in slots 0 to 3, before each use of the card.

## Sound

`src/sound/play.h` says which chip has what. The tune has a clock of 131.8 ticks a second, so the frame interrupt calls it two or three times.
