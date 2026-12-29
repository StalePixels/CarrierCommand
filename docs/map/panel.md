# The panel

The screen around the window: icons at the sides, the status line, and the lower part. The code is in bank 2.

## Views and pages

A **view** (`view`) is an icon at the left: 0 system, 1 carrier, 2 turret, 3 Walrus, 4 Manta. A **sub-page** (`sub_page`, 0 to 4) is an icon at the right. `page` = 5 * view + sub_page. A view opens at the sub-page that it had last, and view 0 always at 2.

| Page | What it is | Drawn by |
|---|---|---|
| 0, 1 | save, load: file name, then disk | 0:E4F0 |
| 2 | surrender | 3:D8A5 |
| 3 | make a disk usable for saved games | 3:D8C6 |
| 5, 10, 15, 20 | the 3D view of the carrier, the laser, a Walrus, a Manta | 2:87AA |
| 6, 16, 21 | map | 6:C000 |
| 7 | damage and repair | 3:C000 |
| 8 | stores | 6:E52C |
| 9 | messages | 3:C30B |
| 11 | drones | 6:E7C7 |
| 17, 22 | fitting | 6:DD98 |
| 18, 23 | launch and recall, with a 3D view | 2:87AA |
| 19, 24 | state of the three vehicles | 3:C84B |

Sub-page 4 of view 0 is no page: it switches the sound. View 2 has only the sub-pages 0 and 1, and its other three icons are blank and do nothing, so the pages 12 to 14 are never shown.

**Entry to a page** (0x917C): `last_sub_page` and `page` are written and the lower part is built. Pages 0 and 1: `name_step` = 0. Page 2: `surrendered` = 0. Page 3: `disk_step` = 0. Then the entry step:

| Page | Entry step |
|---|---|
| 5, 10 | carrier as the live vehicle; print its position; page 5 lights 18, 19 by record +25 bits 4, 5; page 10 lights 61 or 62 |
| 6 | light 54 or 55 |
| 7 | show the message and light the chosen system, or light 41 |
| 8 | light the chosen list |
| 11 | light the chosen drone |
| 15 to 18, 20 to 23 | the same work as a click on the unit icon that was chosen last. 18 and 23 first make the carrier the live vehicle and set the camera (`launch_follow` = 0, `launch_angle` = 128 for the Walrus, 0 for the Manta) |
| 9, 19, 24 | none |

**The live object:** `live` is the record that the picture and the stick belong to, and `vehicle_live` = 1. When it changes, the record that was live is shown again as an object (flag bit 1 off), unless it is the carrier, or a Walrus in the dock.

## Clicks

2:8A78 takes a click. It is dropped when the pointer is hidden or `clicks_off` is set. Interrupts are off until it is done.

1. y below 128, x 8 to 23 or 232 to 247: the icons of the columns. The rows y 8-23, 32-47, 56-71, 80-95 and 104-119 give the numbers 8 to 12 at the left and 13 to 17 at the right.
2. y below 128, x 32 to 223 and y 16 to 111: a click in the window, see [pages](pages.md#clicks-in-the-window).
3. y from 128 on: the cell under the pointer. The cell must be bright, and the click list of the page gives the number of its icon.

An icon of the lower part that is not off is lit, and a lit icon does nothing, except 18 and 19. A column icon always acts. Off is the colour 70, black on bright yellow. Lit is 4F, white on bright blue. Each icon that acts makes the click sound.

## Lists

`panel/page_lists` has a picture list for each page from 5 on:

- **Picture list:** a count. For each picture x in pixels, y in pixels from line 128, width and height in cells, address of the picture. With bit 7 of the height there is only a frame. Then one word, the address of the click list.
- **Picture:** 8 bytes for each cell, top line first, cells from left to right, then the next row. A set bit is black.
- **Click list:** a count. For each icon its number, the number of cells, and the low byte of the colour address of each cell, 0x5A00 + byte. So the row is 16 + byte / 32 and the column byte & 31.
- **Gauge boxes:** a picture list with no click list, by `panel/gauge_lists` with the index 4 * sub_page + view - 1.

The pictures of the right column are in `panel/column_pictures`, five for each view.

## Columns

| Icon | Place | Effect |
|---|---|---|
| 8 to 12 | left, top to bottom | Go to view 0 to 4, at its remembered sub-page. The view that is shown already: nothing |
| 13 to 17, view 0 | right | Sub-page 0 save, 1 load, 2 surrender, 3 disk (it asks its question again). 17: sound on or off (`sound_on` changes). Off: all AY registers 0 and the mixer 0x3F. On: the shadow registers are cleared first. The same page again: nothing |
| 13 to 17, views 1, 3, 4 | right | Go to sub-page 0 to 4. The shown page again: nothing |
| 13, 14, view 2 | right | The same. 15 to 17 do nothing |

## Icons of the lower part

Cells are column and row of the display. Values are what the click writes. "Autopilot on" sets +25 bits 5 and 6 and clears bit 4.

### 7: pause, all pages from 5 on. Column 1, rows 17 to 21

It lights, waits for the release of the button, silences the sound chip and waits for a press and its release. Then the sound registers go back and the icon goes off. Interrupts are off all the time, so everything stands.

### 1, 2, 3: unit. Rows 17-18, columns 3-4, 6-7, 9-10. Pages 15 to 18, 20 to 23

It lights, and the other two go off. Each sub-page has its own choice:

| Sub-page | Walrus | Manta | More |
|---|---|---|---|
| 0 view | `view_walrus` | `view_manta` | below |
| 1 map | `map_walrus` | `map_manta` | |
| 2 fitting | `fit_walrus` | `fit_manta` | `load_at` = its loads |
| 3 launch | `launch_walrus` | `launch_manta` | `follow_passes` and `launch_follow` = 0: the camera stops following the last launch |

On sub-page 0 the icons 4 to 6, 18 and 19 go off, and `walrus_noise` and `manta_noise` become 0. Then by the state of the vehicle. 0 or 2: it is live and hidden from the picture, its position is printed, and the icons are lit from its +25. 3: the position becomes blank. 1 or 4: the position of the carrier is printed, and nothing is live.

### 4, 5, 6: weapon. Pages 15, 20. Rows 20-21, columns 3-4, 6-7, 9-10

4 missiles (1), 5 laser (2), 6 bombs and pods (3). All three go off first. With state 0 or 2, the places of the vehicle are searched for a load of that class. When there is one, +25 bits 2-3 = the class and the icon lights. Otherwise the bits are 0.

### 18: level. Pages 5, 15, 20. Rows 17-18, columns 29-30

It needs a live object, and does nothing while +25 bit 6 is set. +25 bit 4 changes. When it was 0, bit 5 also becomes 0. With bit 4 set, turn and pitch go back to 0 by themselves when the stick is in the middle or the pointer is shown.

### 19: autopilot. Pages 5, 15, 20. Rows 20-21, columns 29-30

It needs a live object.

- +25 bit 6 is 0: bit 5 changes. When it was 0, bit 4 = 0 and the order = 1, hold.
- +25 bit 6 is 1: only for a Manta on the runway that is ready to start (+29 bit 7, phase 6). Phase 7, +31 = 39, +27 = 30.

### 27: speed. Pages 5, 15, 20. Column 27, rows 17 to 21

It needs a live object with the autopilot off. v = 31 - (y - 140), for y 140 to 171. The ordered speed is (v - 8) * 2 for the carrier, from -16 to 46, v - 8 for a Walrus, from -8 to 23, and 4v for a Manta, from 0 to 124.

### 21, 22: larger, smaller

| Page | Cells | 21 | 22 |
|---|---|---|---|
| 5 | columns 9-10, rows 17-18 and 20-21 | `radar_range` = 1 | `radar_range` = 0 |
| 6, 16, 21 | columns 19-20, same rows | map zoom + 1, to 7 | - 1, to 0 |
| 10 | columns 9-10, same rows | `magnification` + 1, to 3 (times 8) | - 1, to 0 |

At the end of the range nothing happens.

### 23 to 26: left, right, up, down

Pages 6, 16, 21: columns 13-14, 16-17 and the middle column, rows 17 to 21. The middle of the map moves by 2^(10 - zoom): 23 x down, 24 x up, 25 y up, 26 y down. The step comes from `map_step`, so it is that of the zoom on the display. When the result is larger than 0x3000 for x or 0x1800 for y, without its sign, nothing is done.

Page 10: the cross at the columns 3 to 7. 23 and 24 turn the laser: `laser_heading` changes by -0x200 or +0x200, shifted right by `magnification`, and `turret_turn` = 0. 25 and 26 change the pitch of the carrier's record (+9) by -2 or +2. When the new size is 30 or more, nothing is done.

### 28: the middle of the cross

Maps: zoom and middle = 0, so the whole map. Page 10: **fire**.

### 29 to 31: fitting. Pages 17, 22

For the unit on the page. On page 22, 30 and 31 need a lift of 50 percent or more: "lift too badly damaged". 29 has no such test.

**29, to the deck or the dock.** Columns 12 to 16, rows 17-18. Tests in this order: the state must be 4, no vehicle of this kind may have state 0, and `vehicles_in_use` must be below 4. Each has its message. Then `vehicles_in_use` + 1, state 0, and a free record with the first 12 bytes of the carrier's is set up with type 12 or 10, see [objects](objects.md#vehicles-types-10-and-12). A Walrus gets 40 laser shots.

**30, back into the ship.** Columns 12 to 16, rows 20-21. It needs state 0 and +26 = 0. The strength goes back to its byte. The state is 4, or 1 when the strength is below 75. The record is free. Fuel load = +24 / 8. `vehicles_in_use` - 1. Each load goes back to its stock with no upper limit, its place becomes 255, and the mass 0. A triple Assassin of which one is used (+25 bit 7) comes back as 2 single ones, up to 99.

**31, replace a lost one.** Columns 6 to 10, rows 20-21. It needs state 3 and a spare. Then spares - 1, state 4, strength 100, and the event timers of the unit are 0. No message.

### 32 to 39, 41: damage page. Rows 17-18

32 to 39 at the columns 3, 6, 9, 12, 15, 18, 21 and 24, two wide: the systems 0 to 7. `damage_system` = the system, `repair_list` = 0, bit 0 of `damage_flash` = 1 for the last one and 0 for the others, and a message with the name and the percent. 41 at the columns 29-30: `repair_list` = 1.

### 42 to 44, 54, 55, 63 to 65: maps. Pages 6, 16, 21

| Icon | Cells | Effect |
|---|---|---|
| 42 find | columns 22-23, rows 17-18 | The middle of the map goes to the live unit of the page, zoom 6. A unit with no record: the carrier. Each axis is (3 * position) >> 8, but -1 becomes 0. Page 6 in resource mode: the stockpile island, each island byte * 128. When the stockpile is island 0 and that is the enemy's, "stockpile island lost" and no move |
| 43 clear | columns 3-6, rows 20-21. Also pages 18, 23 | On maps: when `resource_map` is 1, nothing, and that is so on pages 16 and 21 too. When a destination is set: it becomes 0, the order = 1, and when the vehicle is there +25 bit 6 = 0 and a message. On pages 18 and 23: unit of that page, only when it is returning (+26 = 4): +26 = 3, +25 bit 6 = 0, order = 1, "return aborted" |
| 44 program | columns 8-10, rows 20-21 | Below |
| 54 strategy, 55 resource | page 6, columns 3-6 and 8-11, rows 17-18 | `resource_map` = 0 or 1 |
| 63 height | column 26, rows 17 to 21 | Page 21 only. v as for 27, `manta_height_order` = 64v. Page 16 has the cells but nothing happens |
| 64 speed on autopilot | column 28, rows 17 to 21 | Page 6: `carrier_speed_order` = (v - 8) * 2. Page 16: `walrus_speed_order` = v - 8. Both: v below 8 gives "reverse not allowed". Page 21: `manta_speed_order` = 4v |
| 65 clock | page 6, columns 22-23, rows 20-21 | `time_lapse` = 25, with a message. When that message is still there, the click sound has length 1, which makes no sound |

**44 with a destination.** None set: a message. Otherwise the 6 bytes of place go to the order, and the order = 2. For a unit with no record it stops here, with no message. For the carrier with drones out the event "drones not on board" starts. Then the autopilot goes on, the pointer is shown when that object is live, and there is a message.

**44 on page 6 with the resource map** chooses the stockpile island. Tests in this order, each with a message: an island is under the middle (`island_under_cross`, never below zoom 5), it is not the stockpile already, and it is the player's with a base (bits 0 and 7 of byte 2). Then `stockpile_at` and `stockpile_island` are set, and **all 19 stocks of the stockpile become 0**.

### 46 to 51: drones. Page 11

`drone` is 1 or 2, with its state in `drone_state`.

| Icon | Cells | Effect |
|---|---|---|
| 46, 47 | columns 3-4, 6-7, rows 17-18 | choose drone 1, 2 |
| 48 launch | columns 10-11, rows 17-18 | State 1: a message. State 2: state 1 again. State 0: it needs a drone in stock and a fit carrier. Then state 1, `drone_launch` = 1, stock - 1, `drones_out` + 1, its event timer 0, place across 0 and along -32 |
| 49 recall | columns 10-11, rows 20-21 | State 1 and a fit carrier: state 2. Otherwise a message |
| 50 program | columns 3-5, rows 20-21 | `drone_places` go to `drone_order` for both. A place on the ship moves first: drone 1 with across below 20 and along below 36, without signs, to 0, -44. Drone 2 with 14 and 31 to 0, -38 |
| 51 pattern | columns 7-8, rows 20-21 | the next of four pairs in `drones/patterns`: ahead and behind, both sides, both ahead, both behind. The first press gives the second pair |

A place is two signed bytes, across and then along, forward positive. "Fit carrier" is the test 6:EB8B, see [objects](objects.md#vehicles-types-10-and-12).

### 52, 53: launch and return. Pages 18, 23. Columns 13-14, rows 17-18 and 20-21

Both first turn the camera back: `launch_follow` = 0, `launch_angle` = 128 for a Walrus and 0 for a Manta.

**52** needs state 0, +26 not 5, and a fit carrier. +26 = 1, autopilot on, `launch_follow` = 1, `follow_passes` = 65, `followed_unit` = the unit, + 128 for a Manta. Walrus: +27 = 20, `dock_door` = 0x8F, ordered speed 15, speed = -(carrier speed, 7 at most). Manta: +27 = 30, speed = carrier speed, ordered speed = that + 40. A second click while the vehicle rolls starts this again.

**53** needs state 2 and +26 = 3. For the others it says why not, and for +26 = 6, no fuel, it says nothing. A Manta returns from anywhere. A Walrus must be in the cone behind the carrier. Take the middle and high bytes of the difference in x and y, halve them, keep a signed byte of each, and turn them by the carrier's heading: f forward and s sideways. It is in the cone when f + 2 < 0 and |s| < 2 - f. **The bytes wrap, so a Walrus far away can be "in the cone" too.** Then +26 = 4 and the autopilot goes on.

### 56 to 60: stores. Page 8. Rows 17-18, columns 3, 6, 9, 12, 15, two wide

`stores_list` = 0 on board, 1 stockpile, 2 priority, 3 production, 4 transfer.

### 61, 62: weapon of the turret. Page 10. Columns 23-24, rows 17-18 and 20-21

+25 bits 2-3 of the carrier: 61 gives 1, the laser. 62 gives 2, the missiles, or 0 with none left.

## Gauges

`gauges` tells the tick what to draw each time that it shows a picture (4:D26A). A bar is 4 pixels wide, bits 2 to 5 of its cell, on the lines 139 to 171.

- Plain bar, value v: held in 0 to 32, v lines up from line 171.
- Signed bar, value v from -8 to 24: v of 0 or more fills the lines 163 - v to 163, and below 0 the lines 163 to 163 - v.
- When nothing is live, every bar is empty, except on sub-page 1.

| Bit | Cell | Value |
|---|---|---|
| 0 | 27 | speed +21: carrier (s + 1) >> 1, signed; Walrus s, signed; Manta s >> 2, plain |
| 1 | 25 | fuel: page 5 min(`carrier_fuel` >> 1, 31); else fuel +24 >> 3 |
| 2 | 27 | `laser_heat` |
| 3 | 23 | `island_distance` |
| 4 | 23 | height: high byte of 4 * height |
| 5 | 26 | height ordered: high byte of 4 * `manta_height_order` |
| 6 | 28 | speed ordered: carrier (`carrier_speed_order` + 1) >> 1 and Walrus `walrus_speed_order`, signed; Manta `manta_speed_order` >> 2, plain |

Marks beside a bar, from y 139 to 171, 4 apart: 2 pixels and 1 pixel in turn, and the last one 3 pixels, at the right of the cell. The labels are letters from top to bottom, ORed (`panel/label_...`).

| Page | Marks in cells | Labels | Bars |
|---|---|---|---|
| 5 | 22, 24, 26 | DEPTH cell 22 y 141; FUEL cell 24 y 144; SPEED cell 26 y 141 | depth 23, fuel 25, speed 27 |
| 10 | 26 | TEMP cell 26 y 144 | heat 27 |
| 15 | 24, 26 | FUEL, SPEED | fuel 25, speed 27 |
| 20 | 22, 24, 26 | ALT cell 22 y 147; FUEL; SPEED | height 23, fuel 25, speed 27 |
| 6, 16 | 27 | SPEED cell 27 y 141 | speed ordered 28 |
| 21 | 25, 27 | ALT cell 25 y 147; SPEED cell 27 | height ordered 26, speed ordered 28 |

**Tank**, pages 17 and 22 (0x9352): label at (145, 162), marks of 2 lines at y 168, x 152 + 4n, a bar of 3 lines from y 171, x 152 to 215. With A the high byte of the stock and d = A >> 1, the length is d + (d >> 2) + (d >> 4) - (d >> 5) pixels. The rest shows every second pixel.

## What the lower part has on each page

Places are left and top on the display. Names without a group are ids of the group `icon`.

| Page | Boxes |
|---|---|
| all | `pause` (8, 136), 8x40 |
| 5 carrier | radar (24, 136) 40x40, colour 47; `larger` (72, 136); `smaller` (72, 160); position (88, 136) 72x40; gauges (176, 136) 48x40; `level_stick` (232, 136); `autopilot` (232, 160) |
| 6 map | `strategy` (24, 136) 32x16; `resource` (64, 136) 32x16; `clear` (24, 160) 32x16; `prog` (64, 160) 24x16; `arrow_cross` (104, 136) 40x40; `larger` (152, 136); `smaller` (152, 160); `find` (176, 136); `clock` (176, 160); gauge (216, 136) 16x40 |
| 7 damage | `superstructure`, `radar`, `turret`, `laser`, `missiles`, `lift`, `engine` and `repair_systems` at (24 + 24n, 136); `priority` (232, 136) |
| 8 stores | `stores`, `stockpile`, `priority`, `quantity` and `transfer` at (24 + 24n, 136) |
| 9, 19, 24 | nothing more |
| 10 turret | `arrow_cross` (24, 136); `larger` (72, 136); `smaller` (72, 160); position; `laser` (184, 136); `missiles` (184, 160); gauge (208, 136) 16x40 |
| 11 drones | `drone` (24, 136) and (48, 136) with 1 and 2; `drone_launch` (80, 136); `drone_recall` (80, 160); `prog` (24, 160); `drone_pattern` (56, 160); no gauges |
| 15 Walrus | `walrus` at (24 + 24n, 136) with 1 to 3; `missiles`, `laser` and `bomb_or_pod` at (24 + 24n, 160); position; gauges (192, 136) 32x40; `level_stick`, `autopilot` |
| 20 Manta | as 15 with `manta`; gauges (176, 136) 48x40 |
| 16, 21 | three vehicles; `clear`, `prog`, `arrow_cross`, `larger`, `smaller` and `find` as on page 6; gauge (216, 136) 16x40, on page 21 (200, 136) 32x40 |
| 17, 22 | three vehicles; `walrus_recall` or `manta_up` (96, 136) 40x16; `walrus_down` or `manta_down` (96, 160) 40x16; `replace` (48, 160) 40x16; tank (144, 160) 80x16 |
| 18, 23 | three vehicles; `walrus_launch` and `walrus_return`, or `manta_launch` and `manta_return`, at (104, 136) and (104, 160); `clear` (24, 160) |

The figure of a unit is one of the three `panel/digits`, ORed on the right cell of its icon, on the lines 1 to 5.

**Position**, on sub-page 0. Labels, a comma and the name of the island come from `text/position_box`. 0:FA3C renews one value in some passes, by `readout_step`, which counts down from 15 to 0. So each value is new once in 16 passes, about 2.9 seconds.

| Step | Field | Value | Text | At on the display |
|---|---|---|---|---|
| 0 | bearing | heading +10, on page 10 plus `laser_heading` | 3 digits | (98, 157) |
| 5 | x | word at +2, signed | sign and 4 digits | (98, 144) |
| 10 | y | word at +7, signed | sign and 4 digits | (134, 144) |

Degrees = (h + (h >> 2) + (h >> 3) + (h >> 5)) >> 8 for the heading word h. A position is the 24 bits / 256, printed as five digits, and the sign goes over the first one. So from 10000 on the first digit is lost. When another object becomes live all three are printed, and for a destroyed vehicle they are blank.

## Frames

**Once at the start** (5:6500): the whole display has lines of AA and 55 in turn, black on yellow (30) for the rows 0 to 15. The window is cleared and gets 68, the status line 70. `panel/upper_rows` and `panel/upper_columns` have the lines around them: x, y and length, where y = 255 means "clear" and the real y follows, and length 0 is 256. Then the five icons at x 8, y 8 + 24n.

**For each page** (0x91D0): 6:EA54 fills the lines 128 to 191 with the same pattern and draws `panel/lower_rows` and `panel/lower_columns`. Then come the pictures of the page and its gauge boxes. It works in the buffer at 0x6000 and copies it at the end.

**The frame of a picture** at (x, y) with w x h pixels (0x9F22): columns at x - 1 and x + w from y - 1, h + 2 high. Rows of w + 2 pixels at (x - 1, y - 1) and (x - 1, y + h), of w at (x, y + h + 1), of w - 2 at (x + 1, y + h + 2). Then w - 2 pixels are cleared at (x + 1, y + h + 1). So each box has a black outline and a shadow below it.
