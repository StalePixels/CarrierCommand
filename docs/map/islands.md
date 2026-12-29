# Islands, production, supply

Addresses from 0xC000 on this page are in bank 3. The rules run once in each step, after the objects.

## The bytes of an island

There are 32 records of 8 bytes at 0xBC00. Island 0 is the player's home base and island 31 the enemy's.

| Byte | Meaning |
|---|---|
| 0, 1 | x and y, signed, in island units |
| 2 | bit 0 the player's, bit 1 the enemy's, bit 2 nobody's. Bit 3 it has a mountain, bit 4 the mountain smokes. Bits 5-6 kind: 0 home base, 1 defence, 2 resource, 3 factory. Bit 7 a base is there |
| 3 | command centre. Bit 5 the island has a runway. Bit 4 its owner builds here |
| 4 | building, object type 3 + kind |
| 5 | runway. Bit 5 the whole base is complete |
| 6 | links to islands with lower numbers |
| 7 | links to islands with higher numbers |

In bytes 3, 4 and 5, bits 0 to 3 are the progress n from 0 to 15, bit 6 = nothing is there, bit 7 = complete.

A link byte has two signed distances of 4 bits, the low half first. 0 is no link. The low three bits of byte 2 are also the colour on the map: 1 blue, 2 red, 4 green.

Where things stand, from the centre: command centre (-1400, +1400), building (+1400, 0), mountain (-1400, -1400). The runway has a first strip from x -2467, 617 * n long, at y +2290, and a second one from x -2467, 617 long, at y +1940. Both are 176 to each side of their line. n is 8 when complete, else (byte 5 & 15) >> 1.

### The islands at the start

x, y in island units. M: a mountain. V: it smokes. The links are the numbers of the islands.

| n | x | y | V M | Runway | Links to |
|---|---|---|---|---|---|
| 0 | -73 | -30 | V M | no | back -, -, on 2, 1 |
| 1 | -65 | -33 | - | yes | back 0, -, on 3, 3 |
| 2 | -68 | -26 | M | no | back 0, 1, on 3, - |
| 3 | -55 | -28 | - | yes | back 1, 1, on 7, 4 |
| 4 | -53 | -15 | V M | no | back 2, 3, on 6, 5 |
| 5 | -51 | -6 | M | yes | back 4, 6, on 8, - |
| 6 | -45 | -13 | V M | yes | back 4, 7, on 10, 8 |
| 7 | -47 | -25 | - | no | back 3, -, on 6, - |
| 8 | -44 | 1 | M | yes | back 5, 5, on 9, 9 |
| 9 | -35 | 4 | M | no | back 8, -, on 11, - |
| 10 | -35 | -12 | V M | yes | back 6, 8, on 11, - |
| 11 | -26 | -10 | V M | yes | back 9, 10, on 12, 12 |
| 12 | -15 | -3 | V M | no | back 11, -, on 14, - |
| 13 | -6 | 13 | V M | yes | back 15, -, on 17, - |
| 14 | -3 | -6 | M | yes | back 12, 12, on 16, 15 |
| 15 | 0 | 0 | M | yes | back 12, 14, on 13, 17 |
| 16 | 8 | -7 | V M | no | back 14, 15, on 18, - |
| 17 | 4 | 10 | - | no | back 15, -, on 19, 18 |
| 18 | 10 | 4 | M | yes | back 16, -, on 20, - |
| 19 | 15 | 11 | - | no | back 17, 18, on 20, 20 |
| 20 | 24 | 12 | - | yes | back 19, 19, on 21, - |
| 21 | 35 | 7 | V M | yes | back 20, -, on 24, 22 |
| 22 | 43 | 5 | V M | no | back 21, -, on 23, - |
| 23 | 46 | -2 | - | yes | back 21, 22, on 25, 25 |
| 24 | 46 | 12 | V M | no | back 22, -, on 26, 25 |
| 25 | 55 | 5 | - | yes | back 23, 24, on 28, 26 |
| 26 | 54 | 14 | V M | yes | back 24, 25, on 29, 27 |
| 27 | 55 | 25 | - | no | back 26, -, on 30, - |
| 28 | 65 | 13 | V M | yes | back 26, -, on 30, - |
| 29 | 68 | 33 | - | yes | back 30, -, on 31, 31 |
| 30 | 64 | 25 | M | yes | back 27, 28, on 29, - |
| 31 | 72 | 29 | M | no | back 29, 30, on -, - |

At the start bytes 2 to 5 of island 0 are 99 9F 40 9F and of island 31 8A 9F 40 60. The others belong to nobody and have no base: byte 2 is 4 plus the bits for the mountain, byte 3 is 50, or 70 with a runway, and the bytes 4 and 5 are 50.

The names of the islands are at 5:7A20, the island n with the code 0xE0 + n in a [text](texts.md).

## Works and supply drones

**Works,** 0xBA00 + 4n: +0 bits 0-4 timer, bit 5 needs material, bit 6 goods are ready to fetch, bit 7 works. +1 bits 0-5 material, bit 6 a delivery is on its way, bit 7 a drone comes to fetch. +2, +3 the goods: three item codes of 5 bits, code = item + 1, 0 none. First: +2 bits 0-4. Second: +2 bit 5 (high bit) and +3 bits 4-7. Third: +2 bit 6 (high bit) and +3 bits 0-3. +2 bit 7 = resource island.

**Supply drone,** 0xBA80 + 4k, 16 of them: +0 bits 0-4 island, bit 5 empty, bit 6 waits, bit 7 busy. +1 bits 0-4 goal, bit 5 the goal is the stockpile island, bits 6-7 wait. +2, +3 the load: goods as in the works, or material when bit 7 of +2 is set (bits 0-5 the amount).

The items, and where the ship has its stock:

| i | Item | Stock on board | At the start | Cost |
|---|---|---|---|---|
| 0 | Assassin | 0xBB91 | 5 | 5 |
| 1 | Assassin 3 | 0xBB93 | 9 | 8 |
| 2 | Harbinger | 0xBB87 | 4 | 5 |
| 3 | Harbinger 2 | 0xBB89 | 4 | 8 |
| 4 | Harbinger 3 | 0xBB8B | 4 | 10 |
| 5 | Hammerhead | 0xBB30 | 10 | 8 |
| 6 | Quaker | 0xBB8F | 8 | 7 |
| 7 | Quasar | 0xBB8D | 4 | 7 |
| 8 | Avatar | 0xBB7D | 4 | 5 |
| 9 | drone | 0xBB31 | 4 | 4 |
| 10 | virus bomb | 0xBB7F | 8 | 8 |
| 11 | ACCB-r | 0xBB85 | 2 | 10 |
| 12 | ACCB-D | 0xBB83 | 2 | 10 |
| 13 | ACCB-F | 0xBB81 | 2 | 10 |
| 14 | Manta | 0xBB32 | 3 | 15 |
| 15 | Walrus | 0xBB33 | 3 | 15 |
| 16 | Walrus fuel (AAV fuel) | 0xBB34 | 50 | 15 |
| 17 | Manta fuel | 0xBB35 | 50 | 15 |
| 18 | carrier fuel (ACC fuel) | 0xBB36 | 50 | 4 |

The spare vehicles in this table are extra to the six that are in the ship. The masses and the use of the loads are on the [fitting page](pages.md).

## Order in a step, 0xC3F6

1. Building.
2. Production, unless `building` is set.
3. Material for the enemy.
4. When island 0 is the enemy's, it stops here, and no supply drone moves any more. Otherwise one step of the supply drones, then one dispatch.

## Building, 0xC410

Each 15th step, for all 32 islands in order. `building` = 0 first. Skip islands with no base (+2 bit 7) or a complete one (+5 bit 5).

- **Who builds:** the enemy's islands always. The player's when +3 bit 4 is set, and then a brake applies: if any item has priority high and stock + `in_production` < `production` (0xC554), none of the player's islands builds in this update. Without the brake only the first eight that come up can build; one that lacks material uses up a place.
- **Who falls down:** the islands of nobody, and the player's without bit 4. The timer and flags of the works go to 0. All parts lose one step: complete turns to 15, 15 to 14, ... 0 to nothing. When all are nothing, +2 bit 7 clears.
- **A building step** needs that the works do not need material (+0 bit 5). Only one part rises in an update: the command centre until it is complete, then the building, then the runway if the island has one. From nothing to complete takes 17 steps: nothing, 0, 1, ... 15, complete. The step that completes a part of `near_island` also mends that object: strength 200 for the command centre or the building, 30 for the runway. The steps before it do not.
- A step costs 4 material. When less than 20 is left, the island needs material (+0 bit 5). A step on an island of the player sets `building` = 1. **Then no island of the player produces anything until the next update, 15 steps later.**
- When all parts are complete: +5 bit 5. For the player's islands the works start: resource sets +2 bit 7 and +0 bit 7, factory and home base +0 bit 7, defence none.

## Production, 0xC57B

Twelve islands a step, in turn, so each island comes up 3 times in 8 steps. Only the player's with works on. If the timer is not 0, it falls by 1 and that is all. At 0:

- **Resource:** timer 3. Material +5 if the sum is below 63. At 50 or more: goods to fetch.
- **Home base, island 0:** timer 6. Material +5 if the sum is below 63. If it was too high for that, or is 40 or more: take r. For r >= 10: goods to fetch. For r < 10, when the third place is free (+2 bit 6 clear, +3 bits 0-3 zero): choose an item. None: goods to fetch. Else pay its cost and store it as a factory does.
- **Factory:** timer 30. Stop if it needs material or has goods to fetch. Choose an item. None: if it is the stockpile island or has no goods, stop, else goods to fetch. If the cost is more than the material: needs material, stop. Pay. With less than 15 left: needs material. If this is the stockpile island: stock + 1, at most 99. Else `in_production` + 1, and the code goes to the first free place of three. The third makes it goods to fetch.

**Choice of an item, 0xC6AE:** first priority 2, then 1, then 0. In each, look at up to 19 items from the place of the last search downwards (18 follows 0). Take the first with stock + `in_production` < `production`. The place moves only when one is found. So a full stock of one item takes turns with others of the same priority.

## Material for the enemy, 0xCE84

The enemy has no supply drones. Every 5 * (100 + 4 * (31 - its resource islands)) steps, the next island of the enemy from `enemy_material_island` on that needs material gets 63. One island each time.

## Supply drones

**Dispatch, 0xCED4.** One island a step, 0 to 31 in turn, not the enemy's. It compares what the works want (goods to fetch, needs material) with what is on its way. If both are missing, r bit 0 set takes fetching, else material.
- Material: the nearest drone that waits with material on board goes there. None: nothing.
- Fetching: the nearest free drone. None: the nearest that waits empty. None: the nearest that waits with material, and its material is lost.
Nearest is the difference of the island numbers. With equal ones the lower drone number wins.

**Movement, 0xCBEB.** Every third step one drone, 0 to 15 in turn, so a drone comes up every 48 steps. A drone that is not busy or that waits does nothing. Its two wait bits go down by 1, from 0 to 3, and it acts only when they become 0. So a wait of 1 means the next turn (48 steps), 2 the second, 3 the third, and 0 the fourth. A dispatch sets 1. If the goal is the stockpile, it takes the number of the stockpile island of this moment.
- At a distance of 1 it goes to the goal. The wait bits stay 0, so it loads or unloads four turns later. After loading goods they are 0 again.
- Farther: it takes the link in the right direction (+7 up, +6 down), the low half for r bit 0 = 1, the high half for 0. The link can be 0, then it stays and tries again later. It can overshoot. If the link leads to the goal, the wait bits stay 0. Else the wait is 1, plus 1 if the island it left is the enemy's, plus 1 if the one it reached is.

**Arrival, 0xCC9D**, on the player's island:
- Empty: at a resource island it loads all material when goods are ready. At a factory it loads the goods. At the home base: below 40 material it takes the goods, and if there are none the order is cancelled and it waits; from 40 on with no goods it takes material; with both, r < 40 takes goods, else material. At a defence island the order is cancelled and it waits. If nothing is ready it waits (bit 6).
- After material, it waits with a load until a dispatch sends it. After goods, it goes to the stockpile.
- With material: at any island that needs it. The sum is at most 63, and from 20 on the need is over. Then the drone is free. If there is no need, it waits.
- With goods at the stockpile: each of the three items gives stock + 1, at most 99, and `in_production` - 1. Then the drone is free. With goods elsewhere it does nothing.

Arrival at another island: an empty drone or one with material clears its order at the works and waits. One with goods goes on. If the island is the enemy's and the drone has a load, the load is lost: `in_production` - 1 for each item, no stock, and the drone is free (0xCE68).

A change of the stockpile island (the PROG icon on the resource map) clears all 19 stocks. When the enemy takes the stockpile island, it becomes island 0 (6:CF2B).

All islands of the player: 32 end the game as won, after a pod or a virus bomb.
