# Time

## A pass

The interrupt handler 2:8585 runs 50 times a second. A pass of the main loop (2:8715) on the pages 5 to 24 does this, in this order:

1. The camera (2:A209), on pages with a 3D view.
2. The stick to the vehicle (3:D9CF).
3. The page, into the window buffer at 0x6000.
4. The radar picture is cleared when it was used and the page is not 5.
5. Wait until `ticks_in_pass` is 7 or more (2:ACA1).
6. When `game_over` is set, a step of the end of the game (2:881C), which can leave the loop.
7. Show: `picture_wanted` = 1, wait for the tick that copies the buffer to the display and draws the gauges, clear the buffer (2:A652). Then `ticks_in_pass` = 0.
8. The angles of the camera go back to the vehicle (2:A31F).
9. The step of all objects (6:C79C), with the islands and repairs. After the clock icon 26 of them.
10. A click with CONTROL on a map (6:E861), then fire (6:FD3E), when the pointer is hidden.
11. Speed keys and the keys 1 to 3 (2:905F).
12. A click on an icon or in the window (2:8A78), when the pointer is shown.
13. The status line (2:AAEF).

A click acts after the objects have moved, and the picture that shows its result comes one pass later. The light of an icon changes at once.

On the pages 0 to 4 a pass only draws, waits, shows and counts the status line. **The world stands still there.**

## How long a pass is

**A pass is 9 ticks at least, so there are 5.56 passes a second at most.** The wait ends in the seventh tick. The eighth shows the picture, and its interrupt takes most of a frame. The clear of the buffer goes over the ninth, and only then the counter goes to 0. When the work before the wait takes more than seven ticks, each further tick makes the pass one tick longer. Nothing makes up for a slow pass, so the game itself is slower in a full scene.

| Scene | Ticks for a pass | Work, T-states |
|---|---|---|
| any map page | 9 | 123000 to 165000, Manta map near an island up to 238000 |
| carrier at sea (strategic start, page 5) | 9 | 190000 to 208000 |
| carrier near an island (action start, page 5) | 9 or 10 | 450000 to 479000 |
| laser view, busiest direction, near an island | 9 to 11 | 467000 to 497000 |
| Manta in flight over the sea | 9 or 10 | 130000 to 168000 |
| Manta in flight, island in sight | 9 or 10 | 199000 to 404000 |
| Manta low over an island, looking across it | 11 to 14 | 611000 to 796000 |
| Manta on the deck, near an island | 10 to 13 | 690000 to 805000 |
| damage page | 9 | 285000 to 308000 |
| stores page | 12 | 770000 to 786000 |
| fitting page | 9 | 504000 to 532000 |
| Walrus or Manta state page | 9 | 389000 to 410000 |

"Work" is all but the two waits. These times are without the memory contention of a real +3, so scenes of 10 ticks and more can be a tick slower there. The minimum of 9 does not change.

Parts of a pass for a carrier at sea, in T-states: camera and stick 1700, picture 152000 to 167000, objects 11400 to 13500 and up to 30000 in the action game, the rest below 1400. A tick takes 9900 to 11600, and one that shows a picture 60800 to 66000.

## A tick

1. The sound routine 0x8D68.
2. Tick counters 0xB93B (cleared by each pass) and 0xB93C (free, 8 bits; bit 4 blinks the cursor of the file name).
3. The fire button and its repeat (see [input](input.md)).
4. The keyboard, its repeat, and typing of a file name (see [input](input.md)).
5. The CONTROL button (see [input](input.md)).
6. Pointer speed from the stick, keys or mouse (0xA0D3).
7. If the pointer is shown: move it by that speed (not when 0xB936 is set), draw it again.
8. If 0xB756 is set: gauges (4:D26A), copy of the buffer to the display (0xA514), 0xB756 = 0.
9. 2:A96A: every 49th tick, each of the 32 bytes 0xBB10 to 0xBB2F whose low 7 bits are not 0 goes down by 1. These are the event timers of page 9. 120 is about 118 seconds.

Everything else counts passes or steps: movement, fuel, damage, repair, production, launches, the launch camera, the time of a text on the status line, the missile lock, and the speed keys. A sound starts in a pass and lasts a number of ticks.

A tick that comes while interrupts are off is lost. The pause, the disk pages and the tune stop all of the above.

The title page does not wait for ticks, see [start](start.md).

## The clock icon

It sets `time_lapse` to 25. The next pass makes one step for each of 25 to 1, and then one more with 0. While it is not 0, the player's carrier uses double fuel, and it moves twice in a step when it is more than 6000 from the island. The enemy carrier moves twice in the states 2, 3 and 6.

## Random numbers

The state is three words a, b and c at 0xB8F2. 2:A864 does `a, b, c = b, c, a + b + c`. The result is `(low byte of c xor high byte of c) + R`, where R is the refresh register of the Z80. With R in it, no two games are the same. The title page takes a number in each turn.

Who takes one, apart from the rules that name r on their page:

| Where | When |
|---|---|
| 2:A288 | the view of a destroyed vehicle: one for each of 96 rows of noise, 24 bytes from 0:C000 + r |
| 0:E75D | each pass with a radar below 50 percent |
| 0:EBD8 | each pass with noise in the view of a vehicle |
| 2:8D68 | the falling sound, in the tick |
| 6:FBA5, 6:FBBE | two for each piece of debris |
