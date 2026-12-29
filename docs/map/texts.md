# Texts and fonts

`tools/map/check.py` writes every text of the file, with its address, to `build/map/out/texts.txt`. In `map.json` each item of the kind `text` has the name and address of every string in it. This page has what the routines do and which text shows when.

## Fonts

| Font | Glyphs | Drawing |
|---|---|---|
| `font/small`, 5x5 in a cell of 6 | 0-9, A-Z, space, + - : , % and a full block | each row clears its 6 pixels first. Only 5 rows, so the lines above and below stay |
| `font/tiny`, 4x5 | A-Z, space | ORed, advance 4, 2 lines below the top of its cell row |
| `font/tall`, 8x7 | A-Z, space | replaces, advance 8 |
| double, 16x14 | the tall font, each pixel 2x2 | replaces, advance 16 |

The word check at the start uses the font of the ROM.

Codes for the small font: 0x30-0x39 are the glyphs 0 to 9, 0x41-0x5A are 10 to 35, and 0x2B, 0x2D, 0x3A, 0x2C, 0x25 and 0x7F are 37 to 42. Every other code below 0x80 is the space, 36. There is no full stop, no apostrophe and no lower case.

## Codes in a text

A text ends with 0. It has no codes for colour or position.

| Byte | Meaning |
|---|---|
| 0x01-0x7F | a character |
| 0x80-0xD3 | word (code - 0x80) of `text/words`. A word can have codes itself |
| 0xD4-0xDF | not used |
| 0xE0-0xFF | name of the island (code - 0xE0). `text/island_index` has the low byte of its address in `text/island_names`, from 5:7A20 on, and the last letter has bit 7 set |

`text/words` has a 0 in front, and then the words. Many have a space inside at the start or the end, which counts.

## Printing

| Entry | In | Does |
|---|---|---|
| 2:ACB0 | HL text, DE byte address in the window, A pixel 0 to 7 | small font in the window. HL comes back after the 0 |
| 2:ACB7 | HL text | the same at (2, 2): the title of a page |
| 2:ACBE | HL block with a word address for each line | small font in the window. A line starts at x = 8 * column + 1 |
| 2:ACA9 | HL text, D = y, E = x of the display | small font on the display. While 2:A6AC is 16, y from 128 on goes to the buffer of the lower part |
| 2:ACC5 | HL block with x and y for each line | the same for a block |
| 4:D559 | HL text, D cell row, E cell column, A 0 or 0xFF | tiny font. 0xFF starts in the right half of the cell. Columns outside 0 to 23 are left out |
| 4:D634 | HL text, D, E | tall font, clipped in the same way |
| 4:D673 | HL text, D, E | double font. Column -1 shows only right halves and column 23 only left halves. Row -1 shows the last lines of the letters, row 11 the first ones |
| 2:AA4A | A, DE | three digits |
| 2:AA71 | HL, DE | five digits |
| 2:AC29 | HL heading | degrees 0 to 359: `(v + (v >> 2) + (v >> 3) + (v >> 5)) >> 8` |

A block has a count, and then for each line its place and its text. In `map.json` the entries of a block have both addresses.

## The status line

It is one line at y 122 of the display from x 34, on a box of 24 cells from (32, 120) with the colour 70.

**2:AAC4 shows a text:**

1. When `game_over` is set, nothing happens.
2. When the text has another address than `message`, the line is cleared and the text is printed.
3. `message_time` = 20 passes, also for the same text. That is 3.6 seconds.

There is no queue: a new text replaces the old one at once. The same text again only stays longer and does not blink. The damage message is built in two buffers in turn, so that a new number is a new address.

**2:AAB6** is for the texts that end the game: the same with 50 passes, and `game_over` = 1.

**2:AAEF** runs at the end of each pass. While `message_time` is above 0 it counts down, and at 0 the score shows. Without a text, the score shows again when it has changed.

**Score** = 10000 * `score_high` + `score_low`. It is printed with 8 digits and no zeros in front, but at least one digit. 2:AB5B adds up to 10000 points. 2:AB51 does so only when the nearest island is not the player's. From 100 million on the first digit is lost.

## Which text shows when

"Last" marks the texts that end the game.

| Shown by | Texts | When |
|---|---|---|
| 0:E4F0 | `input_name` (4:DD30), `invalid_name` (4:DD26), `ready_disk` (4:DD43), `continue_now` (4:DD17), `loaded` (4:DD66), `saved` (4:DD70), `disk_error` (4:DD79), `disk_full` (4:DD9A), `game_disk` (4:DDA1), `disk_not_recognized` (4:DDB3), `file_not_found` (4:DDC4) | saved games |
| 3:D8C6 | `ready_disk` (4:DD43), `continue_now` (4:DD17), `disk_error` (4:DD79), `disk_cleared` (4:DD81), `game_disk` (4:DDA1) | clearing a disk |
| 3:D8A5 | `press_s` (4:DDD5), `surrender_accepted` (4:DD01) | surrender. The second is last |
| 6:CC24 | `carrier_off_island` (4:DCF9) | the carrier is off the ground again |
| 6:C835 | `grounded` (4:E1C6), `heavily_damaged` (4:E1D1) | the carrier runs aground. The second is last |
| 6:CA92 | `fuel_low` (4:E1B6), `arrived` (4:E1BC), `out_of_fuel` (4:E1DE) | fuel and arrival of the carrier |
| 6:F6C6 | `heavily_damaged` (4:E1D1) | last: superstructure or turret at 0 |
| 6:FB40 | `base_lost` (4:E1E1) | last: the home base is lost |
| 7:CC65 | `all_islands_lost` (4:E2D5) | last: all islands are the enemy's |
| 6:EE58 | `accb_deployed` (4:E11C), `all_friendly` (4:E127), `accb_lost` (4:E13A), `accb_already` (4:E148) | a pod. The second is last |
| 7:CB2F | `last` (2:B04E) | last: the carriers ram each other |
| 6:FB06 | `destroyed` (2:B066) | the enemy carrier is destroyed |
| 2:A209 | `under_repair` (4:DE5C), `in_fitting` (4:DE60) | in the window: a vehicle with no picture |
| 6:EB8B | `carrier_backwards` (4:DE8D), `carrier_too_fast` (4:DE99), `carrier_turning` (4:DE9D) | the carrier is not fit for a launch or a landing |
| 6:D802, 6:D49B, 6:D93B, 2:9B10 | `launching_walrus` (4:DE77), `return_aborted` (4:DE7E) | the Walrus is out; a return is given up |
| 0:EF69 | `pad_occupied` (4:DEA9), `item_not_available` (4:DEB3), `payload_exceeded` (4:DEBA), `front_only` (4:DECC), `rear_only` (4:DED4), `centre_only` (4:DEDB) | a load on a place |
| 0:F049 | `payload_now` (2:AD75) | the mass after a new load. It clears `message` first, so the line is always printed again |
| 2:971E | `lift_damaged` (4:E09D), `not_in_fitting` (4:E0B4), `no_channel` (4:DEE4), `walrus_in_dock` (4:DEF8), `manta_on_deck` (4:DF01), `cannot_recall` (4:E04A), `recalled` (4:DF0A), `not_destroyed` (4:DF15), `no_replacements` (4:DF19) | icons 29 to 31 |
| 2:9A0C | `stockpile_not_selected` (4:DF2B), `already_stockpile` (4:DF30), `stockpile_lost` (4:DF34), `island_not_valid` (4:DF3C), `stockpile_selected` (4:DF44), `destination_not_selected` (4:DF49), `destination_programmed` (4:DF4D), `destination_cleared` (4:DF5A) | icons 42 to 44 |
| 2:9B13 | `no_drones` (4:E2BC), `drone_at_carrier` (4:DF64), `drone_on_recall` (4:DF6D), `drones_programmed` (4:DF74), `recall_cancelled` (4:DF82), `drone_on_patrol` (4:DF8E), `launching_drone` (4:DF9C) | icons 46 to 51 |
| 0:F07F | `drone_too_close` (4:E2F3) | the place of a drone |
| 2:9C33 | `opening_doors` (4:DFAB), `launching_manta` (4:DFBB), `returning` (4:DFC2), `still_launching` (4:DFC5), `not_available` (4:DFD2), `at_carrier_already` (4:DFD6), `already_returning` (4:DFDF), `not_in_cone` (4:E1EB) | icons 52 and 53 |
| 2:9DD0 | `reverse_not_allowed` (4:E15D) | the speed for the autopilot |
| 2:9E44 | `time_lapse` (4:E2E1) | the clock icon |
| 0:F0C7 | `not_in_stores` (4:E05A), `more_than_99` (4:E064), `not_at_stockpile` (4:E07E), `not_near_island` (4:E088), `full` (4:E1FC), `only_6_bays` (4:E2C7) | moving stores to the ship |
| 6:FF7F | `laser_too_hot` (4:E2A2), `laser_damaged` (4:E315), `launcher_damaged` (4:E2AC) | the weapons of the turret |
| 6:E97C | `near_limit` (4:E308) | a vehicle near the limit of its range |
| 6:DA19 | `fuel_leak` (4:E31E), `walrus_out_of_fuel` (4:E332) | fuel of a vehicle |
| 7:C99D | `vehicle_destroyed` (4:E32E) | a vehicle is destroyed |
| 6:D545 | `automatic_landing` (4:E335) | landing on a runway |
| 6:CF04 | `stockpile_is` (4:E351) | the enemy takes the stockpile island. The number of the island goes into the text first |
| 2:98DE | built in 2:995C | name and percent of a system of the carrier |

The titles and lines of the pages are `text/stores_title`, the blocks and lists of the group `text` with the name of the page, and `text/events`.
