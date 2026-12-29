# The pages in the window

Positions are pixels in the window of 192x96. Add (32, 16) for the display. The cells of the colours are 24 columns and 12 rows, at 0x6900. A page is drawn again in each pass into the buffer at 0x6000. Texts are in the small font, see [texts](texts.md). The 3D view is on [its own page](view.md), and the pages 0 to 3 are on [start](start.md).

**Line drawings** (2:A79D): a count, then for each point dx and dy as signed bytes from the last point, x right and y down. When the byte after dx is 0x80, the pen is up and dy follows. Lines have one pixel, are ORed and are clipped to the window. A line from (x1, y1) to (x2, y2), with x1 <= x2, dx = x2 - x1, dy = |y2 - y1| and s the sign of y2 - y1:

- dx > dy: e = dx / 2. Do dx times: dot, x + 1, e - dy, and when e < 0: e + dx, y + s. Then the last dot.
- dx = dy: a dot at each step of both.
- dx < dy: e = dy / 2. Do dy times: dot, y + s, e - dx, and when e < 0: e + dy, x + 1. Then the last dot.

## Map: pages 6, 16, 21. 6:C000

Each of the views 1, 3 and 4 has its own zoom z (0 to 7) and middle. Map units are island units * 128, 16 bits signed.

One island unit is 2^z pixels. Screen x = 96 + c * 2^z - (middle x >> (7 - z)), screen y = 48 - (c * 2^z - (middle y >> (7 - z))) for an island byte c. The low 3 bits of the shifted middle are dropped, so the map moves in steps of 8 pixels. All cells start with 47.

Order: islands 0 to 31, lines, details, name, vehicles. An island is drawn when its middle is within 48 + h rows and 96 + h columns, h = max(1, (64 >> (7 - z)) >> 1).

| z | An island is |
|---|---|
| 0, 1 | 1 pixel |
| 2 | 2 x 2: x to x+1, y-1 to y (y upwards) |
| 3 | 4 x 4: x-2 to x+1, y-1 to y+2 |
| 4 | 8 x 8: x-4 to x+3, y-3 to y+4 |
| 5, 6, 7 | a square of 2, 4 or 8 attribute cells |

- z 0 to 4: each pixel also colours its cell, with the low 3 bits of byte 2 as ink, bright, but not bright for 4 (nobody's).
- z 5 to 7: column = round(x / 8) + 12 - half, row = 6 - round(y / 8) - half, with half = 1, 2, 4. The cells get colour * 8 + 0x40, and + 7 when the colour is below 4. The last island drawn this way is `island_under_cross`, with its cell in `map_cell`.

**Lines:** a box with the corners (-100, -60) and (100, 60), lines down at -60, -20, 20 and 60, lines across at -20 and 20, in island units.

**Details at z 5 to 7** for `island_under_cross`, from its cell * 8, with a drawing for each zoom:

| Drawing | When |
|---|---|
| `chart/mountain_z` | bit 3 of byte 2 |
| `chart/runway_z` | bit 5 of byte 3 and bit 7 of byte 5 |
| `chart/centre_z` | bit 7 of byte 3 |
| `chart/building_z` | bit 7 of byte 4 |

On page 6 with `resource_map` set, one sign takes the place of all of them when bit 7 of byte 2 is set: `chart/kind_k_z`, with k = 0 a computer, 1 a missile, 2 a derrick, 3 a factory.

**Name** of that island, from its cell (x, y), with n letters. Nothing prints when the row is outside 0 to 11.

| Zoom | Font | Column | Row |
|---|---|---|---|
| 5 | tiny | x - (n/2 + 1)/2, and the odd half cell comes from the carry of the last shift | y - 2 |
| 6 | tall | x - n/2 | y - 3 |
| 7 | double | x - (n with bit 0 cleared) | y - 6. Row -1 shows the last rows of the letters |

**Vehicles** (7:C69B), not in the views 1 and 2 with `resource_map` set. The carrier and its destination, and in the views from 2 on each Walrus or Manta with state 0 or 2 and its destination. A place shows when abs(dx) <= 100 and abs(dy) <= 52 from the middle, in pixels.

- Below zoom 6 an object is a plus of 5x5 pixels. A destination is always an X of 5x5.
- From zoom 6 on a vehicle is an arrow: with D(a) = 127 * the direction a rounded to 8, a line from its place D(h)/16, and from the tip D(h + 96)/32 and D(h - 96)/32.
- The carrier is a box: a move D(h + 32)/32, then lines -D(h)/16, -D(h + 64)/32, D(h)/16 and D(h + 64)/32. At zoom 7 every step is twice as long.

**CONTROL on the map** (6:E861), not in view 2. dx = px - 128 and dy = 64 - py, both * 2^(7 - z), are added to the middle. Nothing happens when |new x| > 12288 or |new y| > 6144. Below zoom 7 the nearest island to that place becomes the middle, and z + 1. At zoom 7 the place itself becomes the middle. The pointer goes to (128, 64). The nearest island is the one with the least dx * dx + dy * dy, with differences of 8 bits and a limit of 30000, and the last one wins a tie.

## Damage: page 7. 3:C000

`repair_list` 0 is the drawing and 1 the rates.

**Drawing.** `damage_flash` (0xB938) += 2 in each pass. Rows 0 and 1 are 0x47 (bright white ink). Colour by percent c: below 33 it is 0x42 (bright red), 33 to 66 0x46 (bright yellow), 67 and up 0x04 (green, not bright). Everything from the last cell of row 1 to the end of row 11 gets the colour of the superstructure, then row 6 becomes 0x47. Then the seven other systems colour their cells (`pages/damage_cells`) with their own percent.

Highlight in 0x47: with superstructure selected, the whole ship before the other systems get their colours. With one of systems 1 to 6 selected, the cells of that system. With repair systems selected (bit 0 of `damage_flash` is 1), k = (`damage_flash` >> 1) and 7: k = 0 lights the ship, k = 1 to 7 lights system k. So the light walks through all systems, one step a pass. With nothing selected (0xFF) there is no highlight. Then come the texts `text/damage` and the drawing `pages/damage_drawing` from (0, 0).

**Rates.** The border (rows 0 and 11, columns 0 and 23) is 0x42. The rest is 0x47, and so are columns 6 to 16 of row 0. The eight names are at (10, 25 + 8n). Row 3+n has three boxes of two cells at columns 14, 17 and 20, colour 0x72. The box of the chosen rate is 0x4A: rate 2 (HI) the first, 1 (MED) the second, any other value (LOW) the third. The drawing is `pages/rates_drawing` from (0, 0).

## Stores: page 8. 6:E52C

Black on white (78). Title at (2, 2) and the name of the list at (48, 2). Two boxes `stores/box` at x 0 and x 96, with yellow cells (70) in the columns 1-3 and 13-15, rows 1 to 10. The names of the items 0 to 9 are at (34, 10 + 8n) and of 10 to 18 at (130, 10 + 8n). Numbers have two digits, and a leading 0 is a space.

| `stores_list` | Shows |
|---|---|
| 0 on board | numbers at (18, 10 + 8n) and (114, ..), from the places in `stores/on_board` |
| 1 stockpile | the same from `stockpile` |
| 2 priority | H, M and L at x 9, 17, 25 and 105, 113, 121. The cell in the column (2 - value) of the three is 4F |
| 3 production | numbers from `production`, the arrows `stores/arrows`, and the line of `production_item` in 4F |
| 4 transfer | numbers from `stockpile`. The cells are 4F in the rows 1, 3, 5, 7, 9 of the right column and 2, 4, 6, 8, 10 of the left one |

## Messages: page 9. 3:C30B

There are 32 events with a timer in `event_timers`. 2:AC92 starts one: when its low 7 bits are 0 it becomes 120 and the alarm sounds. A running event is not started again. 2:AC5D is for the events 27, 28 and 31 and always starts. It writes the name of the island into the text, and first clears any of the three that names the same island. So each kind names only its last island.

Every 49th tick all timers above 0 lose 1. The page has the colour 47, a title at (65, 3), and at most ten lines from y 15 on, 8 apart: the highest timer first, and with equal ones the higher number first. A line has minutes, a colon and seconds at x 9, and the text at x 41. The time is the time that is left, so a new event shows 2:00. With no event one line is at (9, 15).

| n in hexadecimal | Message |
|---|---|
| 0-2 | manta 1-3 near communications limit |
| 3-5 | manta 1-3 destroyed |
| 6-8 | manta 1-3 fuel leak |
| 9-B | walrus 1-3 near communications limit |
| C-E | walrus 1-3 destroyed |
| F-11 | walrus 1-3 fuel leak |
| 12-14 | walrus 1-3 out of fuel |
| 15 | carrier under attack |
| 16 | carrier fuel low |
| 17 | carrier state critical |
| 18 | drones not on board |
| 19, 1A | drone 1, 2 destroyed |
| 1B | enemy has taken an island |
| 1C | an island is free |
| 1D | the home base is attacked |
| 1E | base island lost |
| 1F | an island is friendly |

## Drones: page 11. 6:E7C7

Colour 45 and a title. A box of dots: x 60 to 132 step 2 on y 28 and 68, and y 30 to 66 step 2 on x 60 and 132. `drones/carrier_outline` is the carrier from above, with the bow to the right. An X of 5x5 for each of `drone_places` and a plus for each drone that is out, from `drone_position`. The middle of a mark is (96 + along, 48 - across).

## Fitting: pages 17, 22. 6:DD98

When the vehicle is not in state 4 there is only a title that says where it is. With state 4, colour 45:

- Title at (8, 3) with the largest payload. Drawings `fit/frames` and `fit/walrus_outline` or `fit/manta_outline`.
- Buttons of 16x16 at (8, 16), (32, 16) and (56, 16) in 70: `next_item`, `last_item`, `unload_all`. At (80, 16) the picture of the chosen load in 4F.
- Labels at (9, 43), (9, 49) and (9, 55). Name at (41, 43), mass in kg at (41, 49), stock at (41, 55), without up to two leading zeros.
- The lines of the load's text at (10, 64 + 6n) and its drawing, of which the first move is its place.
- Places for loads, 16x16: 0 at (144, 40), 1 at (128, 64), 2 at (160, 64). A Walrus has only 1 and 2. An empty one is 70, a full one 4F with its picture.
- Fuel: letters at (112, 22), marks of 3 pixels at x 117, y 17 + 4n, and a bar of 4 pixels at x 122 from line 49 up, one line for each unit of the fuel load.

| i | Load | Stock at the start | Mass in kg |
|---|---|---|---|
| 0 | Avatar (laser) | 4 | 1500 |
| 1 | virus bomb | 8 | 200 |
| 2, 3, 4 | ACCB-F, ACCB-D, ACCB-R | 2 each | 400 |
| 5, 6, 7 | Harbinger, 2, 3 | 4 each | 250, 400, 550 |
| 8 | Quasar (laser of the Manta) | 4 | 560 |
| 9 | Quaker (bomb) | 8 | 600 |
| 10 | Assassin | 5 | 60 |
| 11 | Assassin 3 | 9 | 170 |

i is the number of the load for a Walrus, and 8 + the number for a Manta. `load_stock` has the pairs. The picture is `laser` for number 0, `bomb_or_pod` for 1 to 4 of a Walrus and 1 of a Manta, and `missiles` for the others.

## Information: pages 19, 24. 3:C84B

Colour 46, and 47 for the title. Three blocks at (2, 11), (98, 11) and (2, 55), with lines 6 apart:

1. Name and number.
2. State. 1 repair, 2 active, 3 destroyed, 4 fitting. For 0 it comes from +26. Walrus: 0 in dock, 1-2 launching, from 3 on docking. Manta: 0 on deck, 1-2 launching, from 3 on landing.
3. Percent, not for a destroyed vehicle: +30 for the states 0 and 2, and `walrus_strength` or `manta_strength` for 1 and 4.
4. For the states 0, 2 and 4: the total payload, then a line for each load that is no missile, then one line for all missiles together, with their name and count. In the states 0 and 2 that is one less when +25 bit 7 is set.

The payload is the sum of the masses in 10 kg as a byte, printed as three digits without leading zeros, and then a 0.

## Clicks in the window

0:EE37. The click is at x 32 to 223 and y 16 to 111 of the display. All limits are included. Each click that does something makes the click sound first.

| View | Sub-page | Part |
|---|---|---|
| 0 | all | nothing |
| 1 | 1 | map |
| 1 | 3 | stores |
| 1 | 0, 2, 4 | repair rates, only when `repair_list` is 1 |
| 2 | 1 | drones |
| 3, 4 | 1 | map |
| 3, 4 | 0, 2, 3 | fitting |
| 3, 4 | 4 | nothing |

**The page is not tested more than that.** So repair rates change on the pages 5, 7 and 9, and fitting works on the pages 15, 18, 20 and 23, with no picture of it. See [faults](faults.md).

**Map.** For a unit it needs state 0 or 2. With z = `map_zoom`:

- u = `map_x` + (x - 128), v = `map_y` + (64 - y), 16 bits.
- U = u << (8 - z), V = v << (8 - z), low 16 bits.
- Position = trunc(U * 128 / 3), the same for V, signed 24 bits.

It goes to the destination of the carrier or the unit, with 1 as its first byte.

**Repair rates.** y 40 to 103: row = (y - 40) >> 3 is the system. x 144-159 gives 2, 168-183 gives 1 and 192-207 gives 0.

**Drones.** along = x - 128 and across = 64 - y. When both are nearer than 4 to the other drone, a message. Otherwise it is the place of the chosen drone in `drone_places`.

**Stores.** Two columns: x 40-63 with c = 0 and x 136-159 with c = 10. y 25 to 104: item = c + ((y - 25) >> 3). Item 19 is the pair of arrows. The lists 0 and 1 ignore clicks.

- Item 19: only list 3. x 136-147 adds 1, x 148-159 takes 1, for the item `production_item` of `production`, which stays in 0 to 99.
- List 2: priority of the item. In the left column x 40-47 is high (2), 48-55 medium (1), 56-63 low (0). In the right column 136-143, 144-151, 152-159.
- List 3: `production_item` = item.
- List 4: one unit goes from the stockpile to the ship. Tests in this order, each with a message at the end:
  1. `near_island` must be the stockpile island.
  2. `island_distance` must be below 16.
  3. The sum of all 19 stocks on the ship, as a byte, must be below 251.
  4. Items 14 and 15: spare vehicles plus bays that are not in state 3 must be below 6.
  5. The stockpile must have one.
  6. The stock on the ship must be below 99.

  Then the ship's stock goes up and the stockpile down, by 1.

**Fitting.**

| Area | View 3, Walrus | View 4, Manta |
|---|---|---|
| x 40-55, y 32-47 | `fit_walrus_item` + 1, modulo 8 | `fit_manta_item` + 1, modulo 4 |
| x 64-79, y 32-47 | the same - 1 | the same - 1 |
| x 88-103, y 32-47 | unload all | the same |
| x 152-159, y 33-65 | fuel | fuel |
| x 160-175, y 80-95 | place 1, rear | place 1 |
| x 176-191, y 56-71 | nothing | place 0, centre |
| x 192-207, y 80-95 | place 2, front | place 2 |

*Fuel.* Wanted load = 65 - y, 0 to 32, and y = 32 does nothing. The difference goes to 6:E36E, which moves fuel between the stock of the ship and the load. One unit costs 32/256 of a unit of the stock. When the stock has less, the vehicle gets what there is, in whole units, and the stock becomes 0. The stock cannot go above 0x63FF, and fuel given back above that is lost.

*A load on a place.* Tests in this order, each with a message:

1. The place must be empty.
2. Walrus: the loads 1 to 4 only on place 1, and 0, 5, 6 and 7 only on place 2. Manta: the loads 0 and 1 only on place 0, and 2 and 3 anywhere.
3. The stock must not be 0.
4. The mass with this load must be at most 200 for a Walrus and 75 for a Manta, in 10 kg.

Then the mass goes up, the stock down by 1, and the place takes the number of the load. The message shows the new mass in kg.
