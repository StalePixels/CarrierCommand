# Carrier Command

The 1989 game of islands, carriers and remote vehicles by Realtime Games, enhanced for the ZX Spectrum Next with [SPO/OGE](https://github.com/StalePixels/SPOOGE). It has the same rules, pages and icons as the 128K Spectrum version, with a solid 3D world in 256 colours that moves smoothly between the steps of the rules, where the original showed about five pictures a second.

The program has nothing of the original in it. It reads the islands, the models, the texts, the icons and the tune from your own copy of the disk.

<img src="docs/screenshots/1-title.png" width="256" height="192" alt="The title: the carrier turns on a sea at sunset"> <img src="docs/screenshots/2-launch.png" width="256" height="192" alt="A Manta starts from the deck of the carrier"> <img src="docs/screenshots/3-battle.png" width="256" height="192" alt="A Manta at the enemy's carrier, with missiles and fighters in the air">

## Get the game

The game is on SPUN, the Next's package manager: [Carrier Command Enhancer](https://spun.nextbestnetwork.com/catalogue/6aeq0m). On a Next with SPUN:

```
.spun get 6aeq0m
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/6aeq0m/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/carrier_command](https://www.stalepixels.com/dev/spooge/carrier_command/).

## What you need

- A ZX Spectrum Next. 1 MB is enough.
- `Carrier Command.dsk`, the +3 disk, 194816 bytes. Put it in the folder of the NEX on the SD card. Without it, a Next with WiFi downloads it at the first start.

Start `CarrierCommand.nex` from the browser.

## Play

On the title, A starts the action game, S the strategic game, and O opens the options.

The action game starts near an island with the network already built, and the enemy is close. The strategic game starts at your home island with everything still to take. In both you win when all islands are yours. The loss of your home base, or of your carrier, ends the game.

You work the bridge with a pointer. The left column chooses what you command: the disk, the carrier, the laser turret, the Walruses, the Mantas. The right column chooses its page: view, map, and so on. The lower part has the icons of the page.

### Controls

Choose the device in the options with 1 to 5: Sinclair joystick, cursor keys, Kempston mouse, Kempston joystick, or your own keys. The game starts with the Sinclair joystick, which is also 6, 7, 8, 9 and 0 on the keyboard. The program keeps your choice on the card.

| Own keys, at the start | |
|---|---|
| O, P, Q, A | move the pointer, or steer when the pointer is hidden |
| SPACE | click, or fire when the pointer is hidden |

These keys work with every device, and you can change them with 0 on the options page:

| Key | |
|---|---|
| C | hide or show the pointer in a view, to steer with the stick. The second button of the mouse does the same. On a map, it moves the map to the pointer, one zoom nearer |
| Z, X | faster, slower |
| S | stop |
| 1, 2, 3 | vehicle 1, 2 or 3, on the pages that have them |

The icon PAUSE at the left stops the game. Release the button, then click again to go on.

The autopilot, the icon A, has to be off before you can steer.

### Saved games

The disk icon has pages to save, to load, to surrender and to delete a saved game, and a switch for the sound. Type a name of 8 characters at most and press ENTER. The page to load has a list: choose with CAPS SHIFT and 5 to 8, or with the pointer. A saved game is a file with the ending `.CCS` in the folder of the NEX.

## Build

You need Docker, git, make and Python 3.9 or later. After a clone, `git submodule update --init`.

```
make release    build/release/CarrierCommand.nex
make            build/debug/CarrierCommand.nex
```

The build does not need the original. The tools and the tests do: put it in `original/`, which git ignores.

[docs/map.md](docs/map.md) describes the original, [docs/engine.md](docs/engine.md) how the parts of this program fit, and [AGENTS.md](AGENTS.md) the rules for a change.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).

`test/z80` is a Z80 core for the tests, Copyright (c) 2019 Nicolas Allemand, under the MIT licence in its folder. It is not in the program.
