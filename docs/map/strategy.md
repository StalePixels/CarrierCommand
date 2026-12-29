# The enemy carrier and its Mantas

The enemy has one carrier, in record 4 from the start of the game, wherever it is. Its islands build without its help, see [islands](islands.md). Addresses from 0xC000 with no bank are in bank 7, and the step of the carrier is 6:CC42.

## The carrier's bytes

Fields of its record that are used in another way than for the player's carrier:

| Field | Meaning |
|---|---|
| +12, +27 | timer. +12 counts down each step, and each time that it reaches 0, +27 does. So a stage takes 256 * +27 steps |
| +25 | bit 0 set |
| +26 | state |
| +29 | bits 0-3 range level, bit 4 the player is within 30000, bit 5 it leaves an island, bit 6 cleared on arrival, bit 7 group |
| +30 | strength, 250 at the start |

The bytes from `enemy_island` to `enemy_islands` and from `enemy_make_wait` to `enemy_heal_wait` are in [state](state.md).

## Each step

1. `enemy_heal_wait` counts from 10. At 0 the strength grows by 1, up to 255.
2. The state, below.
3. With range level 2 or more, the weapons.

**It gets no new weapons.** The code has a production routine (0xCA93): a Manta for r < 50, up to 6, otherwise a missile, up to 20, every 256 * (8 - its factories, 7 at most) steps, and half as often when its strength is below 128. The caller takes 1 from `enemy_make_wait` and never stores the result, so the routine never runs. It has 10 missiles and 6 Mantas for the whole game.

**Range level, 0xCB2F.** It runs with the collisions, while the player's carrier is within 30000 or the level is not 0. d is the larger of abs(dx) and abs(dy) to the player's carrier. The level L is 0 to 4, stored as L ones in the low bits. For L < 4, d < 28000 >> L gives L + 1. Otherwise, when L > 0 and d >= 28000 >> (L - 1), it is L - 1. At level 4, d >= 3500 gives level 2 and not 3. So it changes by one a step, except from 4.

At level 4 with d < 1000 both carriers are destroyed and the game ends. The destruction of the player's is left out when the camera is on it.

**Retreat.** Level 2 or more with a strength below 50, level 3 or more below 130, or level 4 below 250: state 6.

## States

In the states 2, 3 and 6 it moves with turn 0, and twice in a step during time lapse. In the states 2 and 3 its speed goes to the ordered speed by 1 a step.

| State | What |
|---|---|
| 0 wait | until the timer ends, or at once when the player is within 30000. Then 1 |
| 1 choose | takes the next island |
| 2 leave | sails round its island until it faces the next one |
| 3 sail | +27 counts up to 255. Farther than 64 * 256 from the next island: straight on. Nearer: ordered speed 50, heading += sgn(error). Nearer than 36 * 256: ordered speed 0, `enemy_deck_shut` = 0, and at speed 0 state 4. These tests use the high bytes |
| 4 arrive | below |
| 5 take | when the timer ends, below |
| 6 retreat | below |

**State 1, 0xCC65.** c is `enemy_island`. "Forward" is c + 1 and the links of byte 7, "back" is c - 1 and the links of byte 6.

1. `enemy_visits` is 3 or more: it becomes 0. Candidates forward, order of wish: enemy's, nobody's, player's. None, which happens only at island 31: it draws for the candidates back in the same order, but does not use the answer. The next island is c.
2. Else c = 31: step 5.
3. Else look at islands c to 30. The first that is not the enemy's is d. When it is less than 2 away, go to d. Else candidates forward, order: player's, enemy's, nobody's.
4. All of them are the enemy's: if c = 0 and island 0 is the enemy's too, the player has lost all islands and the game ends.
5. Candidates back, order: player's, nobody's, enemy's. None: c.

The three candidates are mixed before each owner of the order: r < 85 gives 3, 1, 2. r < 171 gives 2, 1, 3. Else 1, 2, 3. The first with the owner is taken. **Island 0 counts as "none" when it is second or third in the mix.**

The result is `enemy_goal`. Then state 2 with +29 bit 5 on.

**State 2, 6:CD9A.** side = ((direction from the island to the ship) + 32) >> 6, wanted side = ((direction to the next island) + 32) >> 6, both modulo 4. c = (wanted side - side) & 3.

- c = 0: when next = current, state 3 with +27 = 255. If not, d = bearing to the next island - heading. abs(d) < 20: ordered speed 85, +29 bit 5 off, +27 = 0. abs(d) < 3: heading exact and state 3. Otherwise heading += 2 sgn(d).
- c = 1 or 3: `enemy_deck_shut` = 1. It sails along the side: course = ((side + 1) & 3) x 64 for c = 1, ((side - 1) & 3) x 64 for c = 3. abs(d) < 5: ordered speed 50. abs(d) < 3: heading exact, otherwise heading += 2 sgn(d).
- c = 2: course = ((side + 1) & 3) x 64, or the opposite of it when abs(d) >= 65. abs(d) < 7: ordered speed 30. Heading += 2 sgn(d).

**State 4, 0xCC0A.** `enemy_visits` + 1. `enemy_start_place` = this place, `enemy_island` = `enemy_goal`. For island 0, when it is not the enemy's: the event "base island attacked". Then by the owner:

| Owner | Then |
|---|---|
| the enemy | `enemy_visits` 0, state 0, timer 2 |
| nobody | state 5, timer 6 |
| the player | state 5, timer 9, or 12 for a resource island |

**State 5, 6:CF04**, when the timer has ended. State 0, timer 1. The event is "base lost" for island 0, and otherwise "island taken" with its name. When it is the stockpile island and not island 0, the stockpile goes back to island 0 with a message.

- **The island is the player's:** `enemy_visits` + 1 when r < 80. On the islands 1 to 30 with a new r >= 200 the buildings are destroyed: bit 6 on and bit 7 off in the bytes 3, 4 and 5, and it goes on as for an island of nobody. Otherwise it takes the island with all buildings as they are: byte 2 = (byte 2 & 0xF8) | 2, byte 3 bit 4 on.
- **Nobody's:** it builds. n1, n2 and n3 are its numbers of the kinds 1, 2 and 3. 2 * n2 < n3: a resource island. 2 * n2 > n3: a factory. Equal: a defence island when n2 >> 1 < n1, else a factory for r >= 128 and a resource island for r < 128. So with no defence island it never builds the first. Byte 2 = (byte 2 & 0x18) | kind << 5 | 0x82, byte 3 = (byte 3 & 0x20) | 0x50, bytes 4 and 5 = 0x40. Its works: byte 0 bit 7 off, material 40, byte 2 bit 7 off, byte 3 = 0. **When this is the nearest island to the player, the wrong works start:** those of island 1, 2 or 3, by the kind, and its own do not change. The records 2 and 3 show the new buildings.

**State 6, 0xCD09.** At a speed of 30 or more `enemy_deck_shut` = 1. **The speed itself never moves to the ordered speed here, so it keeps the speed that it had when the retreat began.** By `enemy_retreat_step`:

| Step | What |
|---|---|
| 0 | `enemy_near_island` = the nearest island, step 1 |
| 1 | goes on while the level is 2 or more, or is 1 with a strength below 200. Otherwise step 2. When the nearest island has changed it is noted, and that is all for this step. When it is more than 10 island units away, step 3. Otherwise it turns, below |
| 2 | `enemy_goal` = nearest island + 1, or 30 when that is 32. State 3, step 0 |
| 3 | works out a heading of 0x30, or 0xB0 when x is above 768255, and should go to step 4 with it. It writes the 4 into the code at 0xCDFA and not into the step. So step 3 repeats for ever, and the ship keeps its heading |

The turn in step 1: b = bearing of the island and d = |heading - b|. When d >= 64, a = the ordered speed, which is then raised to 40 at least. Otherwise a = d. Wanted heading = ((a + b) >> 1, as signed bytes) + 128. With an error below 10 the heading is exact and the ordered speed 85. Otherwise heading += 8 * sgn(error). It also works out the bearing of the player's carrier, and does not use it.

**It can sail off the map for good.** Step 2 leads to state 3 with no turn to the goal, and state 3 steers only within 64 * 256 of the goal. And nothing leads out of step 3. After step 2 a new retreat can begin when the player comes near enough.

## Weapons

While `enemy_launch_wait` is above 0 it counts down, and nothing else happens. When it is 0 it tries a missile, and when none was fired, a Manta.

**Missile**, with `enemy_missiles` above 0. The tests in order, and each r is new:

1. `vehicle_live` is set and `live` is within 3500, r >= 170: at it. It can be the player's carrier too.
2. Level 4 and r < 25, or level 3 and r (rotated right by 2) < 5: at the player's carrier. This r is one number for both tests.
3. r >= 8: nothing.
4. That r is even, no object is live, and the last one is within 5000: at it.
5. r >= 8: nothing. Otherwise a random target within 5120, if there is one.

A missile starts 1.75 * (sine, cosine) behind the middle, some 223 units, at height 200, with the bearing to the target. `enemy_launch_wait` = 5.

**Manta**, with `enemy_mantas` above 0 and `enemy_mantas_out` below 3. Its target is the player's carrier. `enemy_launch_wait` = 15.

**Random target, 0xC5E1.** It lists the objects of the types 20 (only with +25 bit 0 clear), 10 and 12 within a range, from the records 5 to 21, and takes one with equal chance: r & 0xFE, less 256 / n until it is below 0. The list has room for 9 objects.

Two faults are in that search:

- The borrow of each subtraction goes into the next one. For the types below 20 the difference in x is one less, and the difference in y always is when x was in range. With a borrow the range is one more. The differences are of the high words, in units of 256.
- Turning the sign of a negative difference, own place - its place, overwrites the type that the search looks for. After an object of that type to the east or the north, it looks in the rest of the records for the type (size of the difference - 1) & 255. So it finds others only by chance.

## Its Mantas (type 11), 0xC786

**Set-up:** speed = b + 8, height 150, pitch and turn 0, fuel 100, strength 50, +28 = 20, 2 or 3 missiles in +25 bits 0-1 by one r. b is byte +20 of the enemy carrier, or 0 when it is negative. The code means the speed, which is +21. The view writes +20, so b is part of the distance to the camera.

Every step +28 -= 1. Below 0: +28 = 40 and fuel -= (speed >> 5) + 1. Fuel below 0: fuel 0 and state 6. Fuel below 20: state 3.

| State | What |
|---|---|
| 0 take-off | speed += 5, 126 at most. After 12 steps state 1 with +27 = 4 |
| 1 | pitch -= 1 for 4 steps. Then 2 |
| 2 attack | no valid target: state 4. It turns to the target. Farther than 3500: height 450, and at a height of 256 or more the speed goes to 60 by 1. Nearer: r < 25 fires a missile and takes one from the count. After the last: with bit 7 of +25 set state 3, otherwise bit 7 on, 2 or 3 new missiles, and state 4 |
| 3 return | height 250, turn to its carrier. Farther than 2000: speed to 125 by 1. From 2000 to 30 the speed stays. Within 30: state 5, speed to b + 8 by 1 |
| 4 turn away | `enemy_deck_shut` not 0: state 3. With a valid target it turns away from it until it is 7000 off. Then a new target: the player's carrier when r < 85, else a random target with no limit, else the player's carrier. Then 2 |
| 5 land | `enemy_launch_wait` = 100. x and y of the ship. Heading to that of the ship and turn to 0, by 1. When both are right, height -= 10. At 155 or lower it is gone and `enemy_launch_wait` = 0. It does not go back into the stock |
| 6 fall | pitch += 6 sgn(64 - pitch), speed += 1 up to 127, until the ground rule ends it |

In every state but 5 it then makes a move with turn and ground, see [objects](objects.md#movement).
