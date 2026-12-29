# Input and steering

## Keys

`key_pairs` to `key_stop` are nine pairs of port high byte and bit mask. A key is down when `in(high, 0xFE) & mask` is 0. The order is left, right, down, up, fire, control, faster, slower, stop, and at the start they are O, P, A, Q, SPACE, C, Z, X, S. The options page writes the pairs in this order.

2:AB7C finds one key for typing. It reads the rows from port 0x7FFE, then 0xBFFE and on to 0xFEFE, bits 0 to 4 in each, and takes the first key that is down. The table is `input/key_codes`: capital letters and digits in ASCII, SYMBOL SHIFT 0, CAPS SHIFT 1, SPACE 2, ENTER 3. CAPS SHIFT with 0 gives 4, which is delete. The code goes to `last_key`, **which keeps it after the key is released**.

`key_state` bit 0 is a key event: a new key, again after 25 ticks with the same key, then every 15 ticks. It stays set until a page takes it. While the name of a saved game is typed, the tick takes the event itself: ENTER sets `name_step` = 1, 4 deletes the last character, the two shifts do nothing, space and all others are added, up to 8 characters.

## Pointer and joysticks

`device` chooses. All of them give the bits 4 left, 3 right, 2 down, 1 up, 0 fire.

| Value | Device | Directions | Fire | Second button |
|---|---|---|---|---|
| 0 | Sinclair stick | keys 6 7 8 9 | key 0 | control key |
| 1 | Cursor keys | 5 8 6 7 | `key_fire` | control key |
| 2 | Kempston mouse | see below | bit 1 of port 0xFADF | bit 0 of port 0xFADF |
| 3 | Kempston stick | port 0x1F | bit 4 of port 0x1F | control key |
| 4 | Defined keys | `key_pairs` | fire key | control key |

The second button does nothing when bit 0 of `clicks_off` is set.

**Speed**, once each tick, in `stick_x` and `stick_y`:

- Left with right, or up with down, counts as nothing: speed 0.
- A direction that was not down in the interrupt before gives speed 1 or -1 and a count of 4.
- While it stays down the count goes down by 1. At 0 it is 4 again and the speed grows by 1, to 8 at most.

Mouse: x speed is `2 * (port 0xFBDF and 127)` minus its value before, y speed is the complement of port 0xFFDF minus its value before. Both are signed bytes that wrap.

2:ABE4 adds the speeds to the pointer unless `clicks_off` is set, with x held in 8 to 247 and y in 8 to 175. It runs only while the pointer is shown. A game starts with the pointer at (124, 8). When the pointer is hidden, the same speeds steer.

The pointer is 8x8 pixels with the hot spot at its top left. Each row has an AND byte and an OR byte. The tick lifts it, moves it and draws it again. The copy of the window goes over it, so it is missing for the rest of that frame, once in each pass.

## Fire

`fire_state` bit 0 is a click that waits. A click comes at the first tick of a press, at the 30th, and then every 5 ticks. Each one puts the place of the pointer in `click_x` and `click_y`. One click can wait. A click that is not on an icon is used up. On the pages 5 to 24 with the pointer hidden it is fire, see [objects](objects.md#firing).

## CONTROL

Nothing happens in a tick with a waiting click.

- When `control_hides` is not 0, or on page 10, CONTROL shows or hides the pointer. It acts on the press only, with a live object, and only when the autopilot is off. Page 10 does not test the autopilot. `control_hides` is set by the camera on a sub-page 0 with a vehicle that is out, or with the carrier, when +25 bit 5 is clear. Each click clears it.
- Otherwise, on sub-page 1 with the pointer in the window: `drag_x` and `drag_y` are the place of the pointer, and the next pass zooms the map there, see [pages](pages.md).

## Steering, 3:D9CF

It runs in each pass on the pages from 5 on, not when `game_over` is set. It changes `camera_turn` and `camera_pitch`, or `turret_turn` in view 2. 2:A31F writes the angles of the camera back to the record once in each pass, without the angle that the camera added.

1. While the pointer is on the screen, there is no steering. If bit 4 of the vehicle's byte +25 is set and the view is not 2, both values move 1 towards 0. Otherwise nothing changes.
2. Page 15 with `missile_lock` = 0xFF and an active object of type 0x10 at `guided_missile`: the player steers the missile. Its 16-bit heading (+10, +11) += `stick_x` * 128, its pitch (+9) -= `stick_y`. End.
3. Not in view 2, and fuel is 0 (the carrier: stock and part, others byte +24): the turn moves 1 towards 0 and the pitch stays.
4. With no movement: as 1.
5. `camera_turn` -= `stick_x`. `camera_turn` is held in -28..27, for the carrier in -14..13, and in -6..5 while a carrier drone is out. In view 2 the turret has -28..27. The lower limit is one more than the upper one, but a movement that would pass it ends at -27, -13 or -5.
6. For Walrus and Manta (view 3, 4) `camera_pitch` -= `stick_y`, held in the same limits. View 2 has a pitch too, held in -28..27.

## Speed keys and unit keys, 2:905F

Once in a pass, not when a click waits. With a live object and the autopilot off, the first of these keys that is down counts: faster, slower, stop. The ordered speed +23:

| Vehicle | Step | Highest reached | Lowest reached |
|---|---|---|---|
| carrier | 2 | 46 | -14 |
| Walrus | 1 | 23 | -7 |
| Manta | 4 | 124 | 0 |

A step that would pass the end is not made. Stop gives 0.

The keys 1, 2 and 3 make a click at x 32, 56 or 80 and y 144, which is on a unit icon. They work on page 11, where only 1 and 2 count, and from page 15 on. On the pages 19 and 24 there is nothing at that place. A speed key at its end leaves the routine early, so then the number keys are not read. With a Walrus they are not read while "faster" or "slower" is down at all.
