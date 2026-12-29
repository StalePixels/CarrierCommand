# Map of the original Carrier Command

What is in the player's file, how to decode it, and how the original game uses it. The new game is written from these pages.

| Page | Subject |
|---|---|
| this page | the file, what loads where, what is unused, words and units |
| [state](map/state.md) | every byte of the state, 0xB700 to 0xBFFF, with its name, and the state that is kept elsewhere |
| [objects](map/objects.md) | the records, movement, each type of object, shots, collisions, damage, points |
| [islands](map/islands.md) | islands, building, production, supply drones |
| [strategy](map/strategy.md) | the enemy carrier and its Mantas |
| [view](map/view.md) | the 3D picture: models, camera, projection, fill, sea, radar |
| [panel](map/panel.md) | the main loop's pages, icons, gauges, clicks, the lower part of the screen |
| [input](map/input.md) | keys, joysticks, mouse, pointer, steering |
| [pages](map/pages.md) | map, damage, stores, messages, drones, fitting, information |
| [texts](map/texts.md) | fonts, codes, printing, status line, where each text shows |
| [sound](map/sound.md) | effects, engine, the tune |
| [start](map/start.md) | title, options, start values, end of a game, saved games |
| [time](map/time.md) | what runs in a tick and in a pass, how long a pass is, random numbers |
| [faults](map/faults.md) | faults that a player can see |

`tools/map/map.json` has every item of the file with its place, its address and what its decoder needs. `tools/map/check.py` decodes them all. The ids in the text, such as `models/walrus`, are ids of that list.

## Words and units

- An address such as 0xB755 is in the memory of the original. Banks 5 (0x4000) and 2 (0x8000) are always there. For an address from 0xC000 on, `3:C000` names the bank, or the page says which bank it means.
- Numbers are decimal unless they have 0x. Colours of the display are attribute bytes in hexadecimal. Words are low byte first. Offsets in a record are decimal, such as +25.
- A **tick** is one interrupt, 50.02 a second. A **pass** is one turn of the main loop, 9 ticks at least. A **step** is one run of the rules for all objects. A pass has one step, and 26 after the clock icon.
- **Position:** x to the east and y to the north, signed, 24 bits. Height: signed, 16 bits, 0 is the sea. In the 3D view the camera axes are x to the right, y down and z forward.
- **Island unit:** the place of an island is a signed byte for each axis. Position = byte * 65536 / 6, cut toward 0 (2:A805), so a unit is 10922.67. The way back is `(6 * position) >> 8` (2:A7F0), 256 to an island unit.
- **Angle:** a byte has 256 to a circle, a word 65536. 0 is north, 64 east. Positive pitch is nose down. A positive turn (+12, also the roll) goes to the left, to lower headings.
- sgn(v) is -1, 0 or 1. All right shifts of signed numbers round down. r is a new random byte, and "r < 50" has a chance of 50 in 256.
- "Within d" tests a square and not a circle: both differences are below d.

The vehicles are the Walrus, which swims and drives, and the Manta, which flies. A **unit** is the number of a vehicle, 1 to 3. The things that they drop are the bomb, the virus bomb and the **pod**, which builds a command centre. **Drones** 1 and 2 protect the player's carrier, and **supply drones** carry goods between islands and are never seen. A **fighter** is an aircraft of a defence island.

## The file

`Carrier Command.dsk` is an extended DSK image with 194816 bytes, CRC32 0xDC5836B6. It has a header of 256 bytes, then 40 tracks of 4864 bytes: a track header of 256 bytes and nine sectors of 512. The header of the image has room for 45 tracks, and the last five are empty entries with no bytes.

The sectors of a track are in the order 1, 6, 2, 7, 3, 8, 4, 9, 5, and each track starts at another place in this order. `map.json` has the place of each sector as a constant, so nothing has to walk the track headers.

Here a sector has the number 9 * track + id - 1, counted from 0.

| Sectors | Track, id | What |
|---|---|---|
| 0 | 0, 1 | boot sector: 16 bytes for +3DOS, then the first loader |
| 4 | 0, 5 | the 8 byte mark of the game disk, then zeros |
| 6 | 0, 7 | the second loader |
| 9 to 40 | 1, 1 to 4, 5 | bank 5: loading screen, tables, pictures |
| 41 to 72 | 4, 6 to 8, 1 | bank 4: tune, page texts, print routines |
| 73 to 103 | 8, 2 to 11, 5 | bank 2 from 0x8200: main loop, panel, state |
| 104 to 135 | 11, 6 to 15, 1 | bank 0: 3D view |
| 136 to 167 | 15, 2 to 18, 6 | bank 6: objects, map, stores, fitting |
| 168 to 199 | 18, 7 to 22, 2 | bank 3: islands, supply, start of a game, damage page |
| 200 to 231 | 22, 3 to 25, 7 | bank 7: enemy carrier, word check |
| 351 to 359 | 39, 1 to 9 | +3DOS directory and three BASIC files |

All other sectors have 0xE5 in every byte: they were formatted and never written.

The +3DOS part is on track 39. Sector 351 is the directory, with three files named DISK, CARRIER and COMMAND. The files are the same: a +3DOS header of 128 bytes and a BASIC program of 47 bytes that starts the boot sector. They are in the sectors 353, 355 and 357.

## Loading

1. The ROM of a +3 loads sector 0 to 0xFE00 and starts it at 0xFE10. It makes the screen blue and loads sector 6 with +3DOS to 0x7FD0. So the second loader is at 0x8000 to 0x81CF. The 48 bytes before it are not used.
2. The second loader drives the disk controller itself. The table at 0x8048 (`loader/runs`) has for the banks 7 down to 0 the address, the first sector and the count of sectors. Bank 1 has no sectors.
3. The game starts at 0x84D0. It sets up the interrupt, asks for a word of the manual (7:C008), and draws the fixed part of the screen (5:6500).

The data is not packed and has no key. The memory at the start is the bytes of the file, and `tools/map/memory.py` gives it, with the place in the file of each byte.

**The new game has no word check.** It starts at the title. The check asks for page, paragraph and word, takes two attempts and then clears the memory. Its items are in the group `word_check`.

## What the game does to its memory

| Range | What |
|---|---|
| 5:4000-5AFF | the loading screen, then the display. A copy goes to 4:E500 at the start |
| 5:6000-6A1F | the window: 96 rows of 24 bytes, colours from 0x6900. While a page of the panel is built, the lower third of the display. The start code at 0x6500 is lost under it |
| 5:6A20-6ABB | points of the two carriers between placing and drawing |
| 5:7800-79FF | work area of the 3D view. The rows of empty panel frames copy zeros from 0x7900 |
| 5:7F00-7FFF, 2:8000-81FF | first stack, and the second loader. Free after the start |
| 2:8536-8584 | stack of the interrupt |
| 2:B700-BFFF | [state](map/state.md) |
| 3:CFB6-D7B5 | copy of 0xB800-0xBFFF from the start, for each new game. The file has old code here |
| 0:FF38-FFFF | picture of the radar |

Some code has its variables in its own instructions, and wire models have a "draw" bit in their edges that the drawing changes. A new game sets none of these again. [State](map/state.md) lists the ones that matter.

## Not used

The items of the kind `unused`, among them:

- 3:DAB9 to the end: filler, then the rest of a development tool. 7:CE39 to the end: old system memory. 4:D011 and 4:E359: rests of an editor and filler. 2:B1DE: zeros.
- the picture `icon/unused_7380`, a label at 6:C56D, the list of languages at 7:C2DE
- texts: `loading_error_unused`, `landing_aborted_unused`, `launching_drones_unused`, `can_launch_unused`, and five places at 2:AD12
- in the tune, the patterns 22 and 27 and an instrument with no number
- some short routines, such as the limits for the line at 2:A389
