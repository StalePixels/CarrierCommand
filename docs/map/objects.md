# Objects

All that moves or can be hit is in 24 records of 32 bytes at 0xBD00. Addresses from 0xC000 on this page are in bank 6.

A step (0xC79C) does this:

1. For each record from 0 to 23 with bit 0 of its flags: the routine of its type (`objects/handlers`). When the object is still there, its collisions (0xF4D5).
2. The doors of the dock move by one (0xE44E).
3. The islands (3:C3F6), then the repair of the vehicles in the ship (7:CB05).
4. `laser_flash` goes from 2 to 3 to 0.

When `time_lapse` is not 0, the step runs that many times while the value counts down, and then once more with 0.

## The records

| Record | Address | Use |
|---|---|---|
| 0 | 0xBD00 | the nearest island |
| 1 | 0xBD20 | the player's carrier |
| 2 | 0xBD40 | command centre of the island |
| 3 | 0xBD60 | building of the island |
| 4 | 0xBD80 | the enemy carrier |
| 5 to 21 | 0xBDA0 to 0xBFBF | free for all others |
| 22, 23 | 0xBFC0, 0xBFE0 | the two drones. The first to launch takes 23 |

| Offset | Size | Meaning |
|---|---|---|
| +0 | 1 | flags. Bit 0 alive. Bit 1 not there: no picture and no collision as a building (a building that is gone, a Walrus in the dock, the object with the camera). Bits 2, 5, 6 and 7 belong to the [view](view.md). Bit 3 flies: pitch counts. Bit 4 belongs to the island, and goes when the nearest island changes |
| +1 | 3 | x, signed 24 bits, low byte first |
| +4 | 2 | height, signed 16 bits |
| +6 | 3 | y, signed 24 bits |
| +9 | 1 | pitch, signed, 256 to a circle. Positive is nose down |
| +10 | 2 | heading, 65536 to a circle. 0 is north, 0x4000 east. The high byte (+11) is the heading in most rules |
| +12 | 1 | turn, signed, which is also the roll. Positive goes to lower headings. The enemy carrier uses it as a timer |
| +13 | 1 | type |
| +14 to +20 | 7 | range and place from the camera, written by the view |
| +21 | 1 | speed, signed, units for each step. Defence building: fighters left. Debris: x speed |
| +22 | 2 | pointer to the target. +23 is also the ordered speed of a vehicle. Debris: +22 vertical speed, +23 y speed |
| +24 | 1 | fuel. Debris: pitch per step |
| +25 | 1 | see each type. Debris: turn per step |
| +26 | 1 | state. Laser: power. Bomb: fall speed |
| +27 | 1 | timer or age |
| +28 | 1 | fuel timer. Pod: fall speed |
| +29 | 1 | bits 0-1 owner of a shot: 1 carrier, 2 Walrus, 3 Manta. Bits 6-7 group: two objects with the same group bit do not collide. Bit 6 laser shots, bit 7 turrets and a Manta that lands by itself. More at the Manta and at the enemy carrier |
| +30 | 1 | strength |
| +31 | 1 | type of the target when it was chosen, so a reused record is no longer a target. Manta: landing timer |

**A free record** (0xEA04) is the first free one of 5 to 21. When all are in use, it is the debris with the largest age. When there is no debris, it is the laser bolt with the largest age. When there is none, it is record 21, whatever is in it. The age of debris stays 1, so the first debris in the list goes.

**Set-up** (0xDAA0). It writes the type, flags = 1, +25 = 0, +29 = 0 and then the values of the type. The caller first copies the place from a parent, with 12, 13 or 24 bytes from +0. Only the fields that the types name below change, and the others keep what the last user of the record left.

**A shot of the player with no free record** becomes another thing. The search for a record loses the type of the shot, and it is set up with the type of record 21, for a unit number that does not exist. When record 21 is a Manta or a Walrus, writes to "its" order and later to its loads and timers go to other places of the state. The enemy's missiles do not have this.

A target is lost when its record is free or has another type than +31 (0xF34D). A new object of the same type in the same record passes the test, so a missile can change its target.

## Types

| Type | Routine | What |
|---|---|---|
| 0 | 0xC835 | the nearest island |
| 1 | 0xCA92 | carrier: +25 bit 0 clear the player's, set the enemy's |
| 2 | 7:CBAF | mountain, which can smoke |
| 3 | none | command centre |
| 4 | 0xD095 | defence building, sends fighters |
| 5, 6 | none | resource building, factory |
| 7 | none | never made |
| 8 | 0xE3D4 | debris and smoke |
| 9, 14 | 0xD107 | drone 1, drone 2 |
| 10 | 0xD35C | Manta |
| 11 | 7:C786 | Manta of the enemy, see [strategy](strategy.md) |
| 12 | 0xD802 | Walrus |
| 13 | 0xD98F | laser bolt |
| 15 | 0xFC02 | turret of an island |
| 16 | 0xD99F | missile |
| 17 | 0xEDE4 | bomb |
| 18 | 0xEE40 | virus bomb |
| 19 | 0xEE58 | pod |
| 20 | 0xEF98 | fighter |

## Movement

All bytes wrap at 8 bits. The sines are those of [the view](view.md#arithmetic): T has 127 for 1. `mul(a, b) = (2ab + 128) >> 8`.

**Velocity, 0xF495**, with v = speed:

- Bit 3 of the flags set: vz = mul(sin pitch, v), h = mul(cos pitch, v), vx = mul(sin heading, h), vy = mul(cos heading, h).
- Bit 3 clear: vz = 0, vx = mul(sin heading, v), vy = mul(cos heading, v).

Pitch uses its byte alone, and heading its word.

**A move with turn and ground, 0xF3FB**, in this order:

1. heading (16 bits) -= 32 * turn. A turn of -128 counts as +128, because its sign is turned in 8 bits.
2. x += vx, y += vy.
3. The new height is z' = z - vz.
   - vz above 0 and z' (unsigned) 60 or less: the object touches the ground and z = 60. For the types 10 and 11 the ground rule comes first.
   - vz below 0 and z' (unsigned) above 2000: z does not change.
   - vz = 0: z does not change. Otherwise z = z'.

0xF3FE is the same without the turn. 0xF3E4 has no turn and no limit on the height.

**Ground rule for Mantas:**

1. State 6: it is destroyed.
2. Automatic landing (+25 bit 5 and +29 bit 7): z' counts, with no limit.
3. When pitch (unsigned) is above (144 - speed) >> 2, it is destroyed.
4. Otherwise strength -= ((pitch >> 2) + 1) * (((speed >> 4) & 7) + 1). Below 0 it is destroyed. Pitch = -1 and z = 60. The live vehicle makes the scrape sound.

**Speed, 0xF3D2:** speed += sgn(ordered speed - speed), as a signed byte.

**Speed limit, 0xF3BD:** when speed >= limit and ordered speed >= limit, and neither is negative, speed -= 2. With the +1 that follows, a vehicle over its limit loses 1 a step and then swings around the limit.

**Turn of the autopilot, 0xEB39.** d = wanted heading - heading (signed byte), k = turn.
- abs(d) < 20 and exactly one of d, k is negative: when abs(k) = abs(d) nothing changes. When abs(k) < abs(d), k += sgn(k). When abs(k) > abs(d), k -= sgn(k). Done, with the limit below.
- otherwise k -= 2 sgn(d).
- Limit: the new k counts when abs(k) < 17 or when the change has the other sign than the new k. If not, k stays.

With a turn of 0 and d from -1 to -19 the first case applies, sgn(k) is 0, and nothing happens. So an object that goes straight never corrects an error of up to 19 to the left, and it corrects the same error to the right.

**Height of the autopilot, 0xEBB8.** e = height - wanted.
- abs(e) < 10: pitch -= sgn(pitch).
- otherwise q = 1 when e >= 0, else -1. n = pitch + q. n counts when n = 0, or n and q have other signs, or abs(n) < 5. So the pitch stays between -4 and 4.

**Bearing, 0xED6D and 0xED77:** the angle from the object to a record, or to a byte followed by x and y. Both differences are halved until they fit 16 bits, then [the view](view.md#arithmetic) gives the angle. It is within 2 of the true one.

**Aim pitch, 0xF364:** dist = max(abs(dx), abs(dy)) + min(abs(dx), abs(dy)) / 2, from the low 16 bits of each. The result is the angle of (height - height of the target, dist). For targets of the types 3, 4, 5 and 6 the height of the target gets 80, 80, 150 and 50 more. Each subtraction takes the borrow of the one before, and the first takes the carry that the caller left. A target of type 1 or 2 counts one unit higher. So the angle is 1 off in some places. The carry of the caller: for a missile 1 after an exact turn, otherwise that of the byte sum heading + step. For a fighter that of turn + step in state 3, and of heading + step in state 8.

**Range**, all as squares:

| Routine | From | Limit |
|---|---|---|
| 0xEBFA | a record | given |
| 0xEC08 | a point with a byte before it | given |
| 0xEC1D | the player's carrier | given |
| 0xEC30 | `return_point` | `range_limit` |
| 0xEC40 | the centre of the island | 2820. This is "over land" |
| 0xEC43 | the centre of the island | given |
| 0xEF05 | a record, with the low 16 bits only | given |

## The nearest island (type 0)

**State 0.** When dx or dy to the player's carrier does not fit in 16 signed bits, state = 1. Otherwise m = max(abs(dx), abs(dy)) >> 8 and depth = m - 20.

- depth above 0: `island_distance` = min(depth, 31).
- depth = 0: `island_distance` = 0. When the carrier is not aground, it runs aground: message, sound, carrier state 1, its +27 = 40, turn 0, +25 bits 5 and 6 on and 4 off, ordered speed = -8 * sgn(speed), speed = 0, superstructure -= 35. Below 0 the superstructure becomes 0 and the game ends.
- depth below 0: when the +27 of the carrier is below 40, speed and ordered speed = -speed and +27 = 70.

So the carrier backs off by itself for about 7 seconds. The square where it runs aground is 5376 units from the centre.

**State 1** looks for the nearest island. The place of the carrier in island units, then the smallest dx * dx + dy * dy over all 32, with differences of 8 bits that wrap and a limit of 30000. With equal ones the later island wins. `near_island_at` and `nearest_at` change at once. When the carrier is near enough for state 0:

1. `near_island` is set, views 1 and 2 show the name, record 0 gets the place, state = 0.
2. Every record from 5 to 23 with flag bit 4 or type 15 goes.
3. The command centre is at (x - 1400, y + 1400) and the building at (x + 1400, y), both hidden.
4. Bit 3 of byte 2 of the island: a mountain at (x - 1400, y - 1400) with flags 0x11.
5. Bit 7 of byte 2 (a base is there): the command centre shows, with strength 200 when it is complete. When the kind is not 0, the building shows, with type = kind + 3, and when it is complete strength 200, and 6 fighters in a defence building.
6. Bit 5 of byte 5 (the base is complete): two turrets.

[Islands](islands.md) has the bytes of an island.

## The player's carrier (type 1)

1. Every 5 steps, when speed or turn is not 0: use = ((max(2 * abs(turn), abs(speed)) >> 3) & 7) + 1, doubled while `time_lapse` is not 0. The stock of fuel is a word, `carrier_fuel` and its low byte. It stops at 0 with a message.
2. `carrier_fuel` below 10: the message "fuel low", once until it is 20 or more. Below 5 also the event.
3. `drone_launch` set: the record of the chosen drone is made.
4. Aground (state 1): the rest of the list, then +27 -= 1. At 0: state 0, ordered speed 0, +25 bit 6 off, order 1, message.
5. Autopilot (+25 bit 5) with order 2. With another order the ordered speed is 0. Within 300 of the point: order 1, +25 bit 6 off, message. Otherwise d = bearing - heading. When abs(d) < 10, ordered speed = `carrier_speed_order`. When +25 bit 7 is off and abs(d) >= 5, bit 7 goes on. While it is on, heading += sgn(d), and it goes off when d = 0.
6. The repair of its systems (3:D95A), below.
7. Speed limit = min(engine >> 1, 47), and at most 25 with a drone out.
8. No fuel: ordered speed 0. Then speed, then the move. During time lapse and more than 6000 from the island: a second move.
9. `laser_heading` -= 32 * `turret_turn`.
10. `launch_follow` is 0 on page 18 or 23: `launch_angle` moves by 1 to 128 on page 18, to 0 on page 23.

**Every 50 steps, 3:D95A:**

1. The event "carrier critical" when superstructure or turret is below 30.
2. `laser_heat` -= 1, not below 0.
3. One system is repaired. The search takes rate 2, then 1, then 0. Each looks at all eight from the pointer on and takes the first with that rate and a state below 100. The pointer goes to the one after it.
4. It gets 1 when the repair systems are below 32 percent, 2 from 32 to 63, and 3 from 64 on, up to 100.

So a system with a lower rate gets nothing while one with a higher rate is damaged.

## Vehicles (types 10 and 12)

+25: bits 0-1 unit 1 to 3. Bits 2-3 weapon: 0 none, 1 missiles, 2 laser, 3 bombs and pods. On the carrier 1 is the laser and 2 the missiles. Bit 4 the stick goes back to level, bit 5 autopilot, bit 6 busy: a launch, a landing or a destination, and the buttons for control do nothing. Bit 7: a Walrus in state 4 near the dock, or a Manta that has shot one missile of a triple.

`walrus_states` and `manta_states` have the **place** of a vehicle, which is not the state in its record: 0 on the deck, in the dock, launching or docking, 1 in repair, 2 out, 3 destroyed, 4 in fitting. All start with 4. A vehicle has a record only in 0 and 2.

**Set-up.** Place from the carrier, +25 = unit | 0x60, state, speed and ordered speed 0, order 0. Then the panel writes the strength from `walrus_strength` or `manta_strength`, fuel = 8 * its fuel load, 255 at most, +28 = 10, and 170 to +27 of a Manta.

**Range** (0xE97C), from the carrier: a Manta is free up to 13000 and a Walrus up to 9000. Beyond that there is noise in its picture, a message and an event. Beyond 17000 and 12000 the state is 6.

**Fuel, 0xDA19**, from state 2 on. A Walrus at speed 0 with strength 30 or more uses none. +28 -= 1. Below 0: +28 = 30, or 10 with a strength below 30, which is a leak with its event. So every 31 or 11 steps fuel -= ((abs(speed) >> 3) & 31) + 1. Below 0: fuel 0, ordered speed 0, state 6, +27 = 10. A Walrus also gets +22 bit 0 and its event, and its place becomes 2. A Walrus that is in state 4 or later keeps its state and its place.

**Orders**, in state 3 with the autopilot, by the order byte of the unit. The turn comes from 0xEB39. A Manta also holds the height of `manta_height_order`.

| Order | What |
|---|---|
| 0 follow | steers to a point 4064 behind the carrier. The ordered speed stays |
| 1 hold | +25 bit 6 off. A Manta brings its turn to 24 or -24 by 1, in the direction that it has, from 0 to 24, so it circles, and its speed does not change. A Walrus: ordered speed 0, turn to 0 by 1 |
| 2 go to the point | farther than 3000 (Manta) or 1000 (Walrus): ordered speed = the speed for the autopilot. Nearer: 20 or 10. Within 100 with a speed below 21, or 50 with a speed below 11: order 1 |

**Carrier fit for a launch or a landing** (0xEB8B): its speed is 0 to 12 and abs(turn) below 3. Each failure has its message.

**Launch camera** (0xDD35). While `follow_passes` is not 0, on page 18 or 23: it counts down, `launch_angle` = bearing from the camera to `followed_unit` - heading of the carrier, `launch_follow` = 1. At 0 `launch_follow` = 0.

**Doors of the dock** (0xE44E). With bit 7 set, the low bits of `dock_door` go down to 0 and the doors open. With bit 7 clear they go up to 15 and the doors close, and at 15 they stay. A launch of a Walrus sets 0x8F, the end of the launch 0x0F, and docking 0.

### States of a Manta

| State | What |
|---|---|
| 0 on the deck | position and heading of the carrier, height = carrier height + 105. +27 grows by 5 to 170 (the lift) |
| 1 launch | the panel sets +27 = 30, speed = carrier speed, ordered speed 40 more. Speed and step for 30 steps. Then 2, +27 = 4, place 2 |
| 2 | 4 steps, pitch -= 3 in the first 3. Then 3, +25 bit 6 off |
| 3 fly | autopilot or stick. The ordered speed is at least 20 under the stick. Then speed and step |
| 4 return | below |
| 5 land on the deck | when the carrier is not fit, it goes back to 3. Position of the carrier. Pitch and turn to 0 by 1. Heading to the carrier's by 1. When the heading matches: height -= 10 a step. At 157 or less: state 0, +27 = 90 |
| 6 fall | ordered speed 127, pitch += 6 sgn(64 - pitch), turn -= 2 sgn(turn), until the ground |

**State 4.** It turns to the carrier and holds the height 250. Ordered speed: beyond 5000: 90. Beyond 250: 20. Nearer: abs(carrier speed) + 5. Within 20, when no other Manta is on the deck and the carrier is fit: state 5, place 0, speed 0. Otherwise "return aborted": state 3, place 2, ordered speed 20, order 0.

**Landing on a runway** (+29 bit 7 on, phase in bits 0-3). It starts in state 3 under the stick when the island has a complete runway (bit 5 of byte 3 and bit 7 of byte 5), speed is below 41, pitch 0 to 4, abs(turn) below 6, heading within 4 of 0xC0, height 70 to 499, and the Manta is within 250 of (x + 3300, y + 2290) from the centre. Then +25 bits 5 and 6 go on and 4 goes off, and:

| Phase | What |
|---|---|
| 0 | ordered speed 30. Turn to (x, y + 2290) by d/8 a step, turn to 0. Pitch += sgn(height / 64 + 2 - pitch). Height 50 or less: phase 1 |
| 1 | the same turn, pitch to 0. Within 60 of the point: phase 2 with 43 + 6 * unit steps, and +22 = half the low byte of the rest in x, which is the correction: bit 7 for faster, bits 0-6 the steps |
| 2 | ordered speed 30, or 28 or 32 while a correction for x is left (0xD66F). Heading to 0xC0 by 1. Then ordered speed 8 |
| 3 | at speed 8 the heading falls by 4 a step to 0x80. Then 35 steps |
| 4 | 35 steps, then ordered speed 0 |
| 5 | at speed 0 the heading falls by 4 to 0. +27 = 90 |
| 6 | +27 to 170 by 5. Fuel += 1 a step, up to 255. The player's take-off button gives phase 7, +31 = 39, +27 = 30 |
| 7 | +27 to 0. Ordered speed 8, 39 steps |
| 8 | heading += 4 to 0x40. Then ordered speed 40, 70 steps |
| 9 | roll. Then phase 10 with 5 steps. When the runway is damaged: every 4th step strength -= 1 + (3 - (byte 5 & 15) / 4) as in 0xD798 |
| 10 | 5 steps with pitch -= 1. Then free, +29 = 0 |

When the runway is not complete any more: in the phases 0 to 2 the landing stops with pitch -2. In the phases 3 and 8 the Manta is destroyed when bits 0 to 3 of byte 5 are 0, and in 4 to 7 when bit 6 is set. When the nearest island has no runway at all, for example after the carrier has sailed to another one, the test takes a byte of the program for the level. The phases 4 and 7 then always destroy the Manta, and the phases 3, 5, 6 and 8 never do.

### States of a Walrus

| State | What |
|---|---|
| 0 in the dock | flag bit 1 on (hidden). Position: 7.5 x (sine, cosine) = up to 952 behind the middle of the carrier (each part is 8a - (a >> 1) with a from the sine table), height 30, heading of the carrier + 0x80 |
| 1 launch | +27 = 20, ordered speed 15, speed = -min(carrier speed, 7), doors open. At 0, in the same step: state 2, +27 = 10, visible, place 2, doors close |
| 2 | 10 steps, then 3 |
| 3 drive | autopilot or stick. At speed 16 or more and not over land, the speed limit is 16. On land there is no limit |
| 4 return | below |
| 5 dock | when the carrier is not fit, back to 3. Position of the dock. Heading to the carrier's + 0x80 by 1. Then state 0, hidden, doors close |
| 6 | empty (+22 bit 0): rolls to a stop and stays. Otherwise it is destroyed |

**State 4.** It turns to the point 952 behind the carrier. Ordered speed: beyond 1000: 24. Beyond 150: 12. Nearer: +25 bit 7 on, min(abs(carrier speed) + 3, 23). Within 15 it goes on as the Manta, with an ordered speed of 10 when it is aborted. The button that starts this state tests a cone behind the carrier first, see [panel](panel.md).

**Repair in the ship, 7:CB05.** Every 20 steps each vehicle with 1 or 4 gets 1 percent, up to 100. At 76 its state is 4. A vehicle that goes in with less than 75 gets 1.

## Drones (types 9 and 14)

`drone_state` is 0 aboard, 1 out, 2 coming back. Set-up: strength 250, height 35. A place is two signed bytes in units of 32: across (L) and along (H). The panel's numbers use the same two bytes.

Position: x = carrier x + 32 * (H sin h - L cos h), y = carrier y + 32 * (H cos h + L sin h). A drone has its place in the frame of the carrier, so it turns with it. Over land it is destroyed.

- State 0: L = 0, H = -32. State 1.
- State 1: goes back: +27 += 1 to 12 for drone 1 or 6 for drone 2, H = -(32 + age). Then 2.
- State 2: moves 1 unit a step on a ring round the carrier to the wanted place. Zones: abs(L) < 20: front (1) for H >= 0, back (5). L >= 20: front left (0) for H >= 36, left (7) for abs(H) < 36, back left (6). L <= -20: 2, 3, 4 in the same way. Same zone as the wanted place: L and H each move by sgn of the difference. Another zone: t = (wanted - zone) & 7. t < 4, by zone: 0, 1: L -= 1. 2, 3: H -= 1. 4, 5: L += 1. 6, 7: H += 1. t >= 4, by zone: 7, 0: H -= 1. 1, 2: L += 1. 3, 4: H += 1. 5, 6: L -= 1. On an L move, abs(H) < 40 also grows by 1. On an H move, abs(L) < 24 also grows by 1.
- Recall: the wanted place is (0, -(32 + 12 or 6)). There: state 1 backwards, age -= 1 a step, and at 0 it is gone.

An enemy missile that comes within 4 * strength of a drone is destroyed. With a strength below 20 the distance is 90. The drone loses 25, and that gives 20 points.

## Mountain (type 2)

When bit 4 of byte 2 of the island is set and r < 6, it makes a piece of smoke: debris at height 768 with a vertical speed of 127. One r gives all: x speed = r >> 2, y speed = b >> 2, with b = r turned left by 3 bits and both shifts signed, pitch for each step = (r & 31) - 15, turn for each step = (b & 31) - 15.

## Defence building (type 4) and fighters (type 20)

**Launch, 0xD095.** It needs fighters (+21) and a complete building. On an island of the player the enemy carrier must be within 20000 of the building, on one of the enemy the player's. When not: `fighter_wait` = 20. Otherwise `fighter_wait` -= 1. At 0 it is 50 again, and with `fighters` below 3 one starts: +21 -= 1, `fighters` += 1, at the building with height 180, pitch -64 and turn -128.

**Set-up:** +25 = island * 8 | 6 | side. So 3 missiles in bits 1-2. Side is 1 on an island of the enemy. Speed 20, strength 30, +28 = 7, fuel 250. Fuel goes down by 1 every 5 steps. At 0 it falls: turn to 0 by 4, pitch to 64 by 2, two moves a step, and below height 0 it is destroyed.

"Half turn": turn += sgn(((-d) >> 1) - turn), with d = bearing - heading, not when d = 0.

| State | What |
|---|---|
| 0, 1 climb | 8 steps: turn += 16, pitch += 8, speed += 8. Then a target and 2 |
| 2 approach | half turn to the target. Pitch +4 when it is more than 1000 above the target, else -4, while its size stays below 40. Speed += 3 below 100. Within 3000: 3 |
| 3 attack | half turn, pitch += 4 sgn(aim - pitch), speed -= 5 from 50 up. Pitch and heading error both below 5 and r < 50: a missile, one less, state 4, or 6 when none is left. Within 1200: 4 |
| 4 half loop | pitch -= 5, and from a size of 123 on it is 128. With e = 128 - turn (signed): turn = 0 when abs(e) < 8, else turn += 8 sgn(e). When pitch is 128, turn = 128 for an abs(e) of 120 or more. When both are 128, both become 0, state 5, +27 = 5 |
| 5 flee | every 5th step half turn away from the target. Speed += 5 below 120. Beyond 5000: a new target and 2 |
| 6 home | height to 400 by pitch 2 a step, only while the pitch has the wrong sign. Half turn to its building. Within 1000: 7 |
| 7 | turn to 0 by 4, heading += sgn. Speed -= 5 to 30. Within 300: 8 |
| 8 land | within 35 and height below 200: gone, back in the building (+21 += 1, `fighters` -= 1). Otherwise heading += 2 sgn, pitch += 4 sgn(aim) |
| 9 lost | in 6, 7, 8 when its island is not the current one or its building is not full. Turn wanders to a random value (r >> 3, signed) by 1. Pitch +2 above height 600, -2 below. Speed to 100 by 1. It never lands |

A target that is lost in 2 to 5 leads to state 5. **Choice of a target:** a fighter of the player takes the enemy carrier. One of the enemy uses 0xEF2B: with a Manta out and r >= 80, the Manta. Otherwise, with a Walrus out and r < 128, the Walrus. Otherwise the player's carrier. When there are two or more of a kind it takes the second.

**Its missile** starts at the fighter and makes 3 moves at once. It gets the target but not its type: +31 stays what was left in the record. So it mostly loses the target in its first step and flies straight on.

**State 8 clears +12 of another record** and not its own: that of the last object before it that the step moved. After a mountain that makes no smoke, it is the record of the nearest island, and +12 of that is byte 4 of the next island. The building of that island is then 0, with no progress.

As its turn starts at -128, the fall with no fuel takes that value the wrong way. A missile at the carrier shows "carrier under attack".

## Turrets (type 15)

A complete base has two (3:C794): at (+2560, +2560) corner 0 and (-2560, -2560) corner 2 for an even island number, at (+2560, -2560) corner 1 and (-2560, +2560) corner 3 for an odd one.

**Set-up:** +25 = corner | 5 missiles << 2, height 20, strength 100, state 0, +27 = 10, +29 = 0x80. Its heading at rest is corner * 64 + 32. It also writes 5 to +24 of record 0 instead of its own, so its own +24 is what was left in the record.

The turrets work while the command centre is complete. When it is not, a turret does nothing and is destroyed when r < 5, so it lasts about 50 steps.

| State | What |
|---|---|
| 0 | 10 steps, then +24 -= 1. At 0: +24 = 10 and one missile more, up to 7. Then 1 |
| 1 | no missile: turn to rest. Neutral island: nothing. One of the player takes the enemy carrier, others choose as a fighter does. Within 10000: state 2 with 50 steps. Otherwise turn to rest and state 0 |
| 2 | target gone, 50 steps over, or bearing 95 or more from the rest heading: state 0. Turn: 8 a step, exact within 8. In the last 4 steps and on target: a missile, state 0 |

The missile of a turret has no target and flies straight on. It makes 3 moves at once.

From a +24 of 0 it takes 256 turns of state 0, some 2560 steps, to the first new missile. After that it is 10 turns each.

## Shots

| Type | Speed | Life in steps | Damage | Set-up |
|---|---|---|---|---|
| 13 laser bolt | 89, 2 moves a step | 40 | its power | strength 1, +29 = 0x40 |
| 16 missile | 75, 2 moves a step | 50 | 35 | strength 3, no target |
| 17 bomb | vehicle + 50, 127 at most | 50 | 250 | strength 1, fall speed -10 |
| 18 virus bomb | 50 | 70 | special | strength 1 |
| 19 pod | 30, heading + 64 | until it lands | 20 | strength 1, fall speed 50 |

**Missile, 0xD99F.** Turn -= 20, which only spins it. At age 50 it is destroyed. +23 is the high byte of the target: 0 none, 255 the player steers it. Otherwise it follows the target while that is there: heading exact when the error is below 3, else += 4 sgn. Pitch += sgn(aim - pitch). Then two moves with no ground, with a collision test between them. Below height 0 it is destroyed, and over land it can damage the runway.

**Laser bolt, 0xD98F.** The same two moves, with the same end below height 0. At age 40 it is gone without debris.

**Bomb, 0xEDE4.** Heading and speed stay. Fall speed w: w - 10 replaces w when abs(w - 10) < 118. Height += w. Below 0 it is destroyed over the sea. Over land it bounces: height = -height, w = |w| - (|w| >> 2).

**Virus bomb, 0xEE40.** It runs on the ground, with a sound in each step.

**Pod, 0xEE58.** Age += 1, a move with ground, then fall speed (+28) -= 10 and height += fall speed. Below 0 it has landed and is gone:

1. A base is on the island (bit 7 of byte 2): message only.
2. Not over land: message "lost in sea".
3. Otherwise the island is the player's. The pods 1, 2 and 3 give kind 3, 1 and 2: factory, defence, resource. Byte 2 = (byte 2 & 0x18) | kind << 5 | 0x81, bit 4 of byte 3 on, material of the works = 40, the records 2 and 3 show, event "island is friendly", 500 points. When all 32 islands are the player's, the game ends as won with 10000 points in place of the 500.

The set-up of a pod clears +27 of the vehicle and not of the pod, so the age of the pod starts with what was left in the record.

**Missile on the runway, 0xE465.** It needs a runway (bit 5 of byte 3) with bit 6 of byte 5 off. n = byte 5 & 15, or 16 when bit 7 is on. With the point (px, py) and the centre (x, y) it is a hit when abs(y + 2290 - py) < 176 and px is from x - 2467 to x - 2467 + 617 * (n >> 1), or when abs(y + 1940 - py) < 176 and px is from x - 2467 to x - 2467 + 617. Then the strength of record 0, 30 at first, loses the damage. Below 0 it is 30 again, the base is not complete any more, and the runway loses a step: bit 7 off, or n - 1, or bit 6 on from n = 0.

## Debris (type 8)

Pitch += +24, turn += +25. w = +22: w - 10 replaces w when abs(w - 10) < 118. Height += w. Below 0 it is gone. x += +21, y += +23.

**Destroyed, 0xFB76.** The number of pieces by type, 0 to 20: 0, 12, 0, 8, 8, 8, 8, 0, 0, 2, 4, 4, 4, 3, 2, 3, 4, 3, 3, 0, 3. With 0 there is no sound either. When the carriers ram each other the game means to give the player's 6, but writes that into bank 7, so both get 12. Each piece copies 24 bytes of the object and takes two random numbers:

- First r: vertical speed = (r & 63) + 40, less 50 when the object is above 100.
- Second r: x speed = (r >> 2) & 0xF8, y speed = (b >> 2) & 0xF8 with b = r turned left by 3 bits and both shifts signed. Pitch for each step = (r & 31) - 15, turn for each step = (b & 31) - 15.

**End of an object, 7:C99D.** Bit 0 of the flags goes off. When it was live, control ends and the pointer comes back.

- Walrus or Manta: place 3, fuel load 0, speed for the autopilot back to 20 or 100, `vehicles_in_use` - 1, its loads empty, its event timers 0, the event "destroyed" with the alarm.
- Drone: `drone_state` 0, its event, `drones_out` - 1. At 0 the event "drones not on board" goes.
- Fighter: `fighters` - 1. Manta of the enemy: `enemy_mantas_out` - 1. Missile that the player steers: `missile_lock` = 0.

## Collisions, 0xF4D5

After its own move, each object from record 2 on is compared with the records from 1 up to the one before it. So each pair is tested once in a step. There is no test for two objects with a common bit in +29 & 0xC0, and none with debris. Distances use the low 16 bits of x and y, so a difference near 65536 can give a false hit. The place of the moved object is taken once, before the row of tests, so a bounce does not change it for the tests that follow.

The row ends when the moved object is destroyed. But one that hits the enemy carrier goes on to the next test although it is gone, and so does a drone that an enemy missile has destroyed.

The routine also runs for the enemy carrier, for its [view of the player](strategy.md).

**The damage that an object does, 0xFABB.** "Mark" is a second result:

| Object | Damage |
|---|---|
| types 1 to 7 | mark |
| laser bolt | its power, +26 |
| missile | 35 |
| others that fly | (abs(speed) >> 1) + 20 |
| Walrus | abs(speed) + 10 |
| turret | 10 |
| bomb | 250 |
| virus bomb | 18 with mark |
| pod | 20 |
| drones | 9 with mark |

**Two objects of type 9 or more.** It is a hit when abs(dx) and abs(dy) are below 90, and -90 < dz <= 90 with dz = height of the later record - height of the other. When the later record is a drone with a strength of 20 or more, the size is 4 * strength in place of 90, but only for a missile that is not the player's. For all others the drone uses 90.

No hit: a shot and a vehicle of the kind that fired it, while its age is below 4 (laser bolt, missile), 6 (bomb, virus bomb) or 7 (pod). A Walrus in state 0.

Each takes the damage of the other, first the later record. For a mark it is 20 from a virus bomb, and otherwise max(abs(carrier speed) >> 2, abs(carrier turn) >> 2) + 10. A strength below 0 means destroyed, with points. A Walrus that meets a drone, a turret or a Walrus bounces first.

**Bounce, 0xFA03:** speed = -speed, one move, speed = 8 sgn(speed), ordered speed 0, turn 0, +25 bits 5 and 6 off.

### With a carrier

Not tested:

- a laser bolt below age 4, and a missile below age 4 at the carrier of its own side.
- a Manta of the enemy in state 5, or in state 0 with +27 below 20, which is all of state 0.
- a Manta or Walrus with place 0, except in its state 3, and except a Walrus in state 4 while +25 bit 7 is off.

The offset is turned into the axes of the carrier and divided by 16: F forward and S to the side.

- Hull, height up to 126: abs(S) < 22 and abs(F) < 57.
- Tower, height 127 to 221: abs(S) < 14 and abs(F + 25) < 16.

**The player's carrier.** Which system is hit:

| Where | System |
|---|---|
| hull, F from -9 to 9 | lift |
| hull, F of -40 or less | engine |
| hull, else | superstructure |
| tower, r < 50 | repair systems |
| tower, else | radar, turret, laser cannon or surface missiles, by the low two bits of r |

It loses damage >> 1. With mark it loses 8 for a virus bomb and 2 for others. It stops at 0. **When superstructure or turret is at 0, the game ends.**

**The enemy carrier.** Strength -= (damage >> 1) + 1. With mark, damage is 30 for a virus bomb and the attacker's strength >> 3 for others. So a laser bolt of power 9 takes 5, a missile 18, a bomb 126 and a virus bomb 16. Each hit gives 25 points. Below 0 it is destroyed with 10000 points and a message, and the game goes on.

What hits a carrier is destroyed, except a Walrus. A Walrus bounces. At the enemy carrier it loses 10. At the player's it loses its own damage when the headings differ by less than 40 and the speeds by less than 18. Otherwise it is the largest of that damage, (abs(carrier speed) >> 1) + 20 and (abs(carrier turn) >> 1) + 15.

### With a mountain

At a height h up to 759, when abs(dx) and abs(dy) are below a + (a >> 1) + 130, with a = (1009 - h) >> 1. What hits it is destroyed, and a Walrus bounces and loses its own damage.

### With a building

Not when flag bit 1 is on or bit 6 of its byte is set. Fighters fly through.

| Type | abs(dx) and abs(dy) below | height |
|---|---|---|
| 3 | 265 | 0 to 179 |
| 4 | 350 | 0 to 119 |
| 5 | 120 | 0 to 339 |
| 6 | 200 | 0 to 159 |

What hits it is destroyed. A Walrus bounces and loses its own damage. The building:

- **Complete:** strength (200) -= damage, or 20 for a mark. 10 points. Below 0 its byte becomes 0x50, it is destroyed, and the points of its type count. For a command centre: flag bit 1 on, byte 2 = (byte 2 & 0xF8) | 4, byte 3 = (byte 3 & 0x20) | 0x40, event "island is free". When the island is the player's home base (byte 2 & 0xE1 is 0x81), the message "base lost" ends the game.
- **Not complete,** with progress n and k = (damage >> 4) + 1: n above k: n -= k and 50 points. Otherwise bit 6 is set and there are 100 points. For a command centre 900 more, and the island is free as above.
- Each hit clears bit 5 of byte 5 and the "works" bit of the island (0xFA99), so the base is not complete any more.

**Virus bomb** at the complete command centre of an enemy island, with a heading within 7 of 0xC0 (west) and abs(dy) < 80: the island is the player's with its buildings. Byte 2 = (byte 2 & 0x78) | 0x81, bit 4 of byte 3 on, 750 points, event "island is friendly". When the kind is not 1, the works start: byte 0 = 0x81, bit 7 of byte 2 on for the kinds 0 and 2 and off for 3. All 32 islands: the end as with a pod. From another direction it does damage 20. The rule looks at the mark, so a drone that touches the centre from the east does the same.

## Points

`score/points`, by type: enemy carrier 10000, command centre 2000, buildings 1000, Manta of the enemy 500, turret 500, fighter 600, others none. Points count only while the nearest island is not the player's (2:AB51), except those for a carrier.

## Firing

0xFD3E runs once in a pass after the step, while the pointer is hidden and bit 0 of `fire_state` is set, and clears it. The fire icon of page 10 calls 0xFD50 as well. It takes `live` and its weapon, +25 bits 2-3. With 0 nothing happens.

**Turret of the carrier (view 2):**

- Laser. `laser_heat` += 2. Above 32: "too hot", the laser cannon loses 3 percent, no shot. Laser cannon below 27: "too damaged". Otherwise power = ((laser cannon >> 4) & 7) + 2.
- Missile. Surface missiles below 45: "too damaged". It needs two presses: the first locks the object in the sight, the second fires. `hammerheads` -= 1. At 0 the weapon goes off.

**Walrus and Manta.** Three places at 0xB800 + 4 * (unit - 1) or 0xB80C + 4 * (unit - 1), 255 is empty. The first place with a load of the weapon's class is used:

| Class | Walrus loads | Manta loads |
|---|---|---|
| 1 missiles | 5 and up | 2, 3 |
| 2 laser | 0 | 0 |
| 3 bombs and pods | 1 virus bomb, 2 to 4 pods | 1 bomb |

- Laser: a Manta has power 4 and no limit. A Walrus has power 9 and `walrus_shots`, 40 from the dock.
- Class 3: one load is one shot, and the weapon goes off. `pod_number` = load - 1.
- Missiles of a Manta: two presses as for the carrier. A load 3 holds three: the first sets +25 bit 7, the second clears it and makes the load 2, the third empties the place.
- Missiles of a Walrus: the player steers them. A new one ends the control of the last. The turn of the Walrus goes to 0. Load 5 is the last shot, and each number above it is one more.

When a place is empty, the next one of the class is taken. With none the weapon goes off.

**Lock, 2:8D41.** The first press looks for an object in the sight. When there is one, `missile_lock` = 12 and `lock_page` = the page, and no shot. A press within the next 12 passes on the same page fires. `missile_lock` is 255 while the player steers a missile.

**Start of a shot.** 24 bytes from the camera record, then the set-up. Owner 1 carrier, 2 Walrus, 3 Manta. Height: from a Manta 30 lower, from others 25 higher, a pod 70 higher, a bomb 50 lower, a virus bomb as it is. Pitch and turn are 0 for a shot of the turret or a Walrus, but not for a virus bomb. A shot of a Manta keeps those of the Manta.

- A laser bolt of the carrier or a Walrus aims. With an object in the sight, heading and pitch go to it. Without, heading = heading of the view + (((`sight_x` - 96) * 256) >> 2) and pitch = (`sight_y` - 44) >> 3, or 0 when that shifted by 2 is -1. In view 2 both are shifted right by `magnification`.
- From a vehicle at speed 50 or more the shot makes one move at once, and from 75 on two. The speed has no sign here, so from one that goes backwards it is two.
- A missile takes `target` and `target_type`.
- While `laser_flash` is not 0, a press of the laser fires nothing, but the heat or the shot of the Walrus is used.
