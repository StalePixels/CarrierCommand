# Title, start of a game, saved games

## Title, 2:888E

The rows 0 to 15 are black, the window has the colour 47, and the lower third has three yellow boxes of 72x24 at (8, 136), (88, 136) and (168, 136) with the choices A, S and O. In the window a tiny line is at cell row 0, the name in the tall font at row 2 from column 1, and tiny lines at the rows 4 and 5.

Below them the model of the carrier turns in the lines 48 to 95. Camera and carrier have x 0x780000. The camera is at y 0 and height 350, and the carrier at y 2560 and height 48. In each turn of the loop its heading goes up by 3/256 of a circle, and the 15 cells of the name change between white (47) and yellow (46).

The loop does not wait for ticks. A turn takes 244000 to 269000 T-states, about 3.8 ticks. Each fourth time that the heading passes 256, after some 341 turns or 26 seconds, 4:D0C0 swaps the display with the loading screen, plays [the tune](sound.md#the-tune), and swaps back. A key that ends the tune is no choice, unless it is still down after it.

`last_key` A starts the action game (3:CA32), S the strategic game (3:CA26), and O opens the options.

## Options, 4:D110

The colour is 68. A heading at (57, 4) and the choices at x 49, y 25, 33, 41, 49, 57 and 73. The row of `device` has 4F on 14 cells from column 5, row 3 + device. The keys 1 to 5 set `device`, 0 goes to the keys, and A or S starts the game.

**Keys.** Nine names at x 49, y 17 + 8n, and the letter of each at (112, 17 + 8n). By `define_step`:

1. The question at (33, 4). Y goes back to the options, N goes to 2.
2. 14 cells from column 5, row 2 + n, mark the key that is wanted. A key that is in the list already is refused, and so is CAPS SHIFT with 0. Each key stores its letter, and its pair in the nine from 0xB710 on. After nine, 1 again.

## Start of a game

The start of the program copies 0xB800-0xBFFF to 3:CFB6. Each new game copies the 2048 bytes back. **That is the complete start of the strategic game, with no random number.** The action game then changes it. Both also clear the screen, set the last sub-page of the carrier to 0 and `view` and `page` to 255, open view 1 as a click does, and put the pointer at (124, 8).

There is no choice of difficulty.

### Strategic game

- **Score** 0.
- **Player's carrier** (record 1): x = -791432 (0xF3EC78), y = -327680 (0xFB0000), height 48, heading 0 (north), speed 0, order 0. That is 0.54 island units east of the home base, island 0, and level with it. All systems 100 percent. Repair rates: superstructure 2, radar 0, turret 0, laser 1, missiles 1, lift 2, engine 1, repair 2. Autopilot speed 40. Fuel stock 50 and part 0x80, so 50.5 units.
- **Enemy carrier** (record 4): x = 780896, y = 312144, height 48, heading 0xC0 (west), speed 0, strength 250. It is at island 31. `enemy_island` 31, its goal x = 786432, y = 316757, visits 0. State 0, +27 = 2. It has 6 Mantas and 10 missiles, none out. `enemy_make_wait` 1000, `enemy_heal_wait` 1.
- **Vehicles:** Walrus 1-3 and Manta 1-3 on board and ready (state 4), strength 100 percent, no loads, no fuel. Manta autopilot heights 1000, 1250, 1500 and speeds 100. Walrus autopilot speeds 20.
- **Stores on board**, in the order of the items: 5, 9, 4, 4, 4, 10, 8, 4, 4, 4, 8, 2, 2, 2, 3, 3, 50, 50, 50.
- **Stockpile** all 0, `production` all 0, `priority` all 0 (low). Stockpile island 0.
- **Islands:** 0 is the player's and complete, 31 is the enemy's and complete, 1 to 30 belong to nobody and are empty. The table is in [islands](islands.md).
- **Works record** of island 0 is 80 00 00 00: on, no material, timer 0. All others 0. All supply drones are free and at island 0.
- **Objects:** record 0 is the island, 2 the command centre and 3 the building. All others are free. The rules of the nearest island place them.
- Message timers all 0. Random seeds 0x5A4A, 0x0248, 0xB753. The title page changes them all the time.

### Action game, 3:CA32

After the copy:

1. N = 13 + (r and 3). `stockpile_island` = N.
2. Islands 0 to N become the player's, N+1 to 31 the enemy's. Islands 0 and 31 are already in use and do not change. For each other one, in rising order, take r: if r and 3 is not 0, that is the kind. If it is 0, the kind is 3 for r < 0xAA and otherwise 2. So defence has 64 of 256, resource 85, factory 107. Flags +2 = (V and M bits kept) + kind * 32 + 0x81 for the player or 0x82 for the enemy. All three parts are complete: +3 = 0x9F (bit 5 kept), +4 = 0x9F, +5 = 0xBF.
3. Island N+1 is always the enemy's defence island (kind 1). It is `near_island`.
4. The player's carrier: destination x = X(N+1) - 7000, y = Y(N+1) + s * 3000. The carrier is at x = destination x - 18000, y = destination y + s * 9000. s = 1 when bit 7 of a new r is 0, else -1. Heading 0x55 for s = 1, 0x2B for s = -1. The order is 2 and the destination is on the map. Bits 5 and 6 of byte +25 are set, so the autopilot sails. Speed 40.
5. `enemy_island` E = N + 2 + (r and 1). The enemy carrier is at x = X(E) - 6000, y = Y(E). Heading 0 or 0x80 by bit 7 of a new r. `enemy_visits` = 1 + (r and 1).
6. Each of the 16 supply drones gets a random island 0 to 15 (r and 15) and is free.
7. The works record of islands 1 to N: resource gets bit 7 of +0 and bit 7 of +2, factory bit 7 of +0, defence neither.

Everything else is as in the strategic game. The random numbers come in this order: N, kinds, s, E, heading, visits, 16 supply drones.

## End of a game

These end it: the superstructure below 0 when the carrier runs aground, superstructure or turret at 0 after a hit, the home base lost, all islands lost, the two carriers ramming each other, all islands won, and surrender. The destruction of the enemy carrier does not end it.

A text through 2:AAB6 sets `game_over`. From then on 2:881C runs once in a pass. `end_count` goes down from 30. While it is not negative, `clicks_off` is 1, and a box covers the window at (40, 32) to (151, 63), 14 cells wide and 4 high in 72, with the tall text at row 5, column 6, and the score on line 50. With b letters, the score starts at byte column 5 + ((112 - 6b) / 16) and pixel ((6b - 112) / 2) & 7.

The world and the pages go on behind it. In the pass after the last one, `end_count` is 30 again, all sound stops, and the title comes.

## Surrender: page 2. 3:D8A5

It shows a line until `last_key` is S. Then `surrendered` = 1, and from the next pass on "surrender accepted" ends the game. Entry to the page clears `surrendered` but not `last_key`, see [faults](faults.md).

## Saved games: pages 0 and 1. 0:E4F0

All colours of the window are 4F. By `name_step`:

| Step | What |
|---|---|
| 0 | the name `name_text` at (72, 40), with a cursor that is a block when bit 4 of `ticks` is set. The tick edits it, up to 8 characters. The last name is still there, at first GAME1. ENTER gives 1 |
| 1 | the first character must be A to Z, and there must be no space. If not: a message and 0. The name goes to `save_name`, filled with 0, and 2 |
| 2 | asks for the disk. A key gives 3 |
| 3 | the work, with interrupts off. Then 4 and a message |
| 4 | "continue". Another icon leaves the page |

**The disk** has 9 sectors of 512 bytes on a track, one side, drive A. Sector n, from 0, is track n / 9, id n % 9 + 1.

- Sector 4 is the directory. Its first 8 bytes are the mark, `disk_mark`: 7 bytes that must match, and a last byte, 0x24 for a disk for saved games and 0x25 for the game disk, which is refused. Then come 30 names of 8 bytes, filled with 0. A first byte of 0 is a free one, and ends the list.
- The game with the name k, counted from 1, is in the sectors 9k to 9k + 3, 2048 bytes.

**Save:** find the name, or take the first free entry. With 30 other names the disk is full. The game is written first and then the directory. The same name replaces the old game with no question. **Load:** a name that is not there gives a message. It reads to 0x6100 and then copies, so a bad disk leaves the running game as it is.

**A saved game** is exactly 0xB800 to 0xBFFF, with no checksum and no version. It has all of the [state](state.md) from there on, with the pointers between the records, and also bytes that belong to the moment and not to the game: `bank`, `name_step`, `last_key`, the sound state. View and page, the device and keys, the camera and the times in [other places](state.md#state-in-other-places) are not in it.

**Clear a disk: page 3.** 3:D8C6. `disk_step` 0 warns and waits for Z. 1 waits for a key and reads sector 4. When the first 6 bytes are the mark and the last is 0x25, it is the game disk and is refused. Otherwise the mark and zeros are written. 2 is a "continue" line.

The disk routines (2:B085 to 2:B1DD) drive the controller of a +3 and have no time limit. The new game needs only the format.
