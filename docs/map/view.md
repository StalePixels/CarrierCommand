# The 3D view

Code and models are in bank 0, and addresses from 0xC000 on this page are there. The tables are in bank 5. The names of routines and models are ids of `map.json`.

A page with a 3D view is 5, 10, 15, 18, 20 or 23. 2:87AA draws it when `view_ready` is not 0:

| Order | Address | Work |
|---|---|---|
| 1 | 0xF6C0 | sines and cosines of the camera |
| 2 | 0xE253 | sea and horizon |
| 3 | 0xC004 | all objects |
| 4 | 0xFA3C | position and bearing, one field in some passes, see [panel](panel.md) |
| 5 | 4:D3F0, 4:D215 | sights, and the magnification on page 10 |
| 6 | 0xE75D | radar to the display, page 5 only |
| 7 | 0xEBD8 | noise, pages 15 and 20 |
| 8 | 3:D7B6 | doors of the dock, page 15 |

## Window and axes

| Thing | Unit |
|---|---|
| World x, y | signed 24 bits, on the sea |
| Height | signed 16 bits, 0 is the sea |
| Heading | forward is (x, y) = (sin H, cos H) |
| Pitch, roll | a byte, positive is nose down and a roll to the left |
| Camera axes | x right, y **down**, z = depth forward, signed 16 bits |
| Window | 192 x 96 pixels at (32, 16) of the display, middle (96, 48). 24 bytes a row at 0x6000, top row first. Black on bright cyan (68) |

The y axis of a model points down as well.

## The camera

The camera is the 14 bytes at 0xB723, with the layout of an [object record](objects.md). 2:A209 fills it at the start of a pass from the record at `live`. It runs on sub-page 0 and on the pages 18 and 23.

- **From a vehicle:** its own place, heading, pitch and roll. Bit 3 of the flags says that pitch and roll count. A Walrus has only a heading.
- **From a carrier:** first an angle is added to the heading: nothing in view 1, `laser_heading` in view 2, the word 0xB904 on the pages 18 and 23, so `launch_angle` is its high byte. Then the camera goes back along the new heading by `2s - (s >> 2)` for each axis, with s the sine or cosine byte. That is 222 units behind the middle of the ship. It is 120 higher, so at 168.

What the view shows depends on the state of the vehicle:

| State | View |
|---|---|
| 0 | the picture, no control |
| 1 | the text "under repair", no picture |
| 2 | the picture, and control when the autopilot is off |
| 3 | 96 rows of noise with the noise sound |
| 4 | the text "in fitting", no picture |

## What goes in

The view goes through all 24 records. It reads flags, place, pitch, heading, roll and type, and it writes:

| Offset | Meaning |
|---|---|
| 0 | bit 2 passed its range gate. Bit 5 nearer than range 0x2F, bit 6 nearer than range 0xC2, bit 7 x and y offsets fit 16 bits |
| 14 | range byte |
| 15 to 20 | x, y, z from the camera. The types 0 and 2 do not get all of it |
| 24 | carriers: bit 0 low camera, bit 1 tower not in view, bit 2 first of two visits done, bit 3 the camera is on this carrier |

Bit 1 of the flags hides an object. Bit 4 marks a part of the island, with no range test of its own.

For the island it reads bytes 2 to 5 of the record at `near_island_at`: kind and progress of the buildings and of the runway, see [islands](islands.md).

- Bits 5 and 6 of byte 2 are the kind: 0 none, 1 defence (type 4), 2 resource (type 5), 3 factory (type 6). A complete resource building is always a frame, the others are solid.
- Bytes 3 and 4 are the command centre and the building: bit 7 complete, bit 6 not drawn, bits 0 to 3 the progress n of the frame. Bit 5 of byte 3: the island has a runway.
- Byte 5 is the runway: bit 6 not drawn, bit 7 full length, bits 1 to 3 the length k in eighths.

## Order of work

The records come in order. The plate of the island is drawn at once, as it is record 0. All others go into a sort tree. Then the tree is drawn from far to near.

Nothing of the drawing goes from one pass to the next, except the dots of the sea and the range gate.

## From the world to the camera

dx = object x - camera x, dz = object y - camera y, dy = camera height - object height.

**Range.** When dx or dz does not fit 16 signed bits, the object is not drawn. Let a and b be the high bytes of dx and dz. Then `range = ((a*a + b*b) * 4) >> 8`, and it is out from 0xC2 on. As a distance, `d = 2048 * sqrt(range)`, so 0xC2 is 28526 units.

**Range gate** (0xC4FA). An object that is shown stays a little longer:

| Type | Appears when range < | Disappears when range > |
|---|---|---|
| 0 island | 0xBE (28230) | 0xC1 (28452) |
| 1 carrier | 0x93 (24831) | 0x96 (25083) |
| 8 to 20 | 0x2D (13738) | 0x2F (14040) |

The types 2 to 6 are drawn when the plate is in view (`island_in_view`). A shape has no other level of detail.

**Rotation**, in this order:

    x1 = dx cos H - dz sin H          z1 = dz cos H + dx sin H
    y1 = dy cos P - z1 sin P          z2 = z1 cos P + dy sin P
    x2 = x1 cos R - y1 sin R          y2 = y1 cos R + x1 sin R

The last two lines are left out when bit 3 of the camera flags is 0. The place is (x2, y2, z2).

- Types 0 and 1 (0xD286) use sine words and the product `trunc(abs(a) * (abs(b) & 0x3FFF) / 16384)` with the sign put on afterwards.
- Types 8 and up (0xF709) use sine bytes and the product `floor(a * b / 128)`. As 127 stands for 1, lengths are up to 0.8 percent short.
- When bit 5 of the object's flags is clear (it is far), all three are halved before and doubled afterwards.

**Cull** (0xC511), with a radius r. The object is in view when `abs(x) <= 3z/8 + r`, computed as `((z>>2) + (z>>3) + r) >> 1 >= abs(x) >> 1`. Only the sides are tested, never top and bottom. In depth it needs z >= -r, or z > 96 for the types with a star. An abs(x) of 16384 or more is out.

| Type | r |
|---|---|
| 0 island | 5000 |
| 1 carrier hull | 1000 |
| 1 carrier tower | 140 * |
| 2 mountain | 2000 |
| 3 command centre | 600 |
| 4, 5, 6 base | 300 |
| 8 to 20 | 150 * |

## Projection

    sx = 96 + 256 x / z        sy = 48 + 256 y / z

The focal length is 256 pixels. The window is 41.1 degrees wide and 21.2 degrees high.

On page 10, z is first shifted right by `magnification`. The cull and the test of the faces do not change.

The original divides with logarithms, so points jump by a pixel or more. `q(n, d)` is about 256 n / d (0xF781):

- `lg(v)` for v = 0..255 is round(256 * log2 v), and lg(0) = -4096. Tables 0x5D00 (low) and 0x5E00 (high).
- For larger v, shift right k times until v is 255 or less, dropping bits. L(v) = lg(v >> k) + 256k.
- D = L(abs n) + 2048 - L(d). When D < 0 the result is 0.
- i = D >> 8, f = D & 255. Result = floor((256 + ex(f)) * 2^i / 256), with ex(f) = round(256 * 2^(f/256) - 256), table 0x5F00.
- For i = 15 or more the result is 16100, and carry is set.
- Then the sign of n. d is not negative.

3:C7FD is the same for the slope of an edge, with two bytes and no sign: 0 for n = 0, and 0xFFFF for i above 15.

A point with z of `near_plane` (96) or less gets sx = -32768 when bit 7 of `mark_near` is set, and the code that draws single lines leaves such a line out.

## Order of drawing

The tree at 0x7900 has 24 nodes: key, link to nodes with the same or a smaller key, link to nodes with a larger key, address of the record. A larger key is drawn first. With equal keys, the one that came first is drawn first. Object 25 and later are dropped.

| Object | Key |
|---|---|
| types 3 to 6, 2 | depth of the place where it stands, or 1 when that is negative |
| types 8 to 20 | its depth, with the change below near the own carrier |
| carrier hull | depth + 800 when the camera height is 96 or more, depth - 800 when it is lower; 2 if the result is 0 or less |
| carrier tower | depth of the tower's own centre |

**On the deck.** For the types 8 to 20 with a height from 0 to 95, let ax and az be the distances from the player's carrier in x and y. Both must be under 1024. Then `max + min/2 < 800` decides. **The original puts another number in the place of ax there:** the size of the low 16 bits of the object's own y, as a signed word. So the test is right only at some places of the world. When it is true:

- `camera_low` is 1: key = depth + 820, so it goes behind the hull.
- otherwise, when the carrier's depth is less than the object's, the key does not change. If not, key = depth - 820, or 1 if that is negative.

`camera_low` is from the last carrier that was placed, in this pass or an earlier one.

**A carrier has two nodes** with the same record, for hull and tower. The first visit draws what must be behind: the hull with a high camera, the tower with a low one. When the tower fails its cull there is only the hull. When the camera is on this carrier, only its deck is drawn.

## Wire models: types 8 to 20

`models/index` has the address of the model for type - 8. A model is:

| Offset | Size | Field |
|---|---|---|
| 0 | word | setup routine: 0xF212 or 0xF86A |
| 2 | byte | R |
| 3 | byte | A |
| 4 | byte | L |
| 5 | 1 + n | point program: a count, then n steps |
| then | byte | number of points, NV |
| | byte | number of edges, NE |
| | byte | number of edges that depend on faces, NH. They are the first of the list |
| | 2 * NE | edges: point, point. Bit 7 of the first byte = draw it |
| | byte | number of faces |
| | each face | 3 bytes v0, v1, v2, each 4 * point, then a count, then that many bytes, each 2 * edge |

**Point program** (0xF55B). It works on one point P and a list of 42:

| Byte | Step |
|---|---|
| 0x00 + n | P = point n |
| 0x40 + n | point n = P |
| 0x80 + n | P = floor((P + point n) / 2), each coordinate |
| 0xC0 + n | P = P + point n |

The mean rounds down. The island, the buildings and the carriers use the same programs.

**The box** gives the points 0 to 7. With c = r cos a and s = r sin a:

- 0xF86A, heading only. r and a are in the plan, h is the half height. Points 0 to 3 are the lower corners, y = +h, with (x, z) = (c, s), (c, -s), (-c, -s), (-c, s). Points 4 to 7 are the same with y = -h.
- 0xF212, along the direction of flight, with heading, pitch and roll. r and a are in the cross-section, h is the half length. Points 0 to 3 are the front, z = +h, with (x, y) = (c, s), (-c, s), (-c, -s), (c, -s). Points 4 to 7 are the same with z = -h.

The object turns by its roll first (a - roll in the cross-section), then pitch, then heading. The products are `floor((2ab + 128) / 256)` of bytes. Pitch and roll are 0 when bit 3 of its flags is 0.

**Which lines show.** Take the three corners of a face on the screen, in the order of the data. The face is in view when

    (x2-x1)(y3-y2) - (x3-x2)(y2-y1) >= 0

so when they go clockwise. The differences are first shifted right together until they fit a signed byte. A face in view switches its edges on. Then every edge that is on is drawn once, clipped to the window, as a line of one pixel that is ORed into the picture. Nothing is filled, so what is behind shows through.

| Type | What | Box | r | a | h | Points | Edges | Faces |
|---|---|---|---|---|---|---|---|---|
| 8 | debris or smoke: a flat diamond | full | 25 | 45 | 20 | 4 | 4 | 0 |
| 9 | drone 1, with its figure | heading | 60 | 32 | 30 | 7 | 9 | 4 |
| 10, 11 | Manta, the player's and the enemy's | full | 60 | 16 | 42 | 16 | 32 | 15 |
| 12 | Walrus | heading | 65 | 32 | 30 | 22 | 31 | 11 |
| 13 | laser bolt: two lines, 140 long, 140 apart | full | 70 | 0 | 70 | 4 | 2 | 0 |
| 14 | drone 2, with its figure | heading | 60 | 32 | 30 | 11 | 13 | 4 |
| 15 | turret of an island | heading | 70 | 32 | 20 | 12 | 14 | 4 |
| 16 | missile | full | 15 | 32 | 37 | 11 | 19 | 8 |
| 17 | bomb of a Manta: six points | heading | 50 | 48 | 15 | 6 | 12 | 8 |
| 18 | virus bomb: a ball with flat faces | heading | 25 | 20 | 20 | 12 | 18 | 8 |
| 19 | pod | heading | 20 | 32 | 14 | 16 | 28 | 14 |
| 20 | fighter | full | 60 | 5 | 20 | 5 | 8 | 5 |

r and h are world units, a is in 1/256 of a circle. The face lists do not have every side: the Walrus, for example, has open places. The points of a wire model are not cut in depth. Only the centre is tested against 96.

## Solid models: the island, its buildings, the carriers

**Directions.** 0xEC17 makes the plate of the island from A = (2806, 0, 2806) and B = (2806, 0, -2806) in (x, height, y), turned to the camera. The half diagonal of the plate is 3968. U is straight up and 960 long. The point programs use point 37 = U, 38 = A, 39 = B, 40 = -A, 41 = -B. For a building they are first divided by powers of 2. All islands have the same shape and direction, and only the state bytes differ.

| Model | Its place from the centre of the island (x, y) | U divided by | A, B divided by | First point |
|---|---|---|---|---|
| plate and runway | 0, 0 | not used | 1 | 10 |
| mountain | 0, 0. Its points have the offset -1403, -1403 in them, and the sort uses that place | 1 | 1 | 10 |
| command centre | -1403, 1403 | 8 | 16 | 14 |
| defence, factory | 1403, 0 | 16 | 16 | 14 |
| resource | 1403, 0 | 4 | 32 | 14 |

Sizes: the mountain is 1403 square at the foot, 351 at the top and 720 high. The command centre is 351 square and 120 high, with a point at 180. The defence building is 351 square and 90 high. The resource building is a mast, 175 square at the foot and 240 high. The factory is 351 by 175 and 60 high.

**Plate** (0xC12E). It is a square with pattern 5. Then come its outlines, but not where a side lies on the border of the window. The runway is two more faces in pattern 4. They are drawn when the range of the island is below 0x5E (19856 units) and the state bits allow it. The first is a strip from (-2455, 2455) to (2455, 2104), of which the far end is at x = -2455 + 4910 k/8, or 2455 when complete. The second is a square from (-2455, 2104) to (-1754, 1754), always whole.

**Carrier.** The hull is a box with a half diagonal of 832 at 22.5 degrees from the keel. That is 318 to each side, 769 to the front and back, 48 up and 48 down from the place of the record. The place has height 48, so the keel is on the water. The tower stands on the deck from 192 to 577 behind the middle. It is 318 wide at the foot, 159 at the top, and 96 high. Its place for the sort is 384 behind the middle and 48 above the deck.

Faces: 0 and 1 are the undersides of the two front corners of the deck, 2 to 6 the sides, 7 the deck, 8 to 12 the tower. A low camera (under 96) draws 0 to 6, a high one 2 to 7. The tower always draws 8 to 12. The patterns:

| Face | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Own | 8 | 8 | 9 | 4 | 5 | 1 | 5 | 7 | 7 | 8 | 5 | 8 | 5 |
| Enemy | 6 | 6 | 4 | 9 | 6 | 7 | 6 | 1 | 1 | 6 | 9 | 6 | 4 |

**Near and far.** The depth of the sort place decides how the faces are drawn:

| Type | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|
| Near when depth <= | 1500 | 2050 | 350 | 450 | 450 | 300 |

- Near, or a negative depth (0xCF24): each face is cut at depth 96, projected, clipped and filled. No face is tested for its direction. A face that is turned away has its left and right sides exchanged, and the fill stops before it draws.
- Far (0xCF61): all points are projected, three corners get the test of the wire models, and the face is clipped and filled.

Both lists have the same faces. They are filled in list order and cover what is below them. The solids are convex, so the order in one model matters only for a face that lies on another: the doors of the command centre and the factory come after their wall. For the plate the near distance is 4100.

**Frames.** An unfinished building is drawn as lines, in list order, so the number of lines shows the progress n. With b = n + 1:

| Model | Lines when unfinished | Complete |
|---|---|---|
| command centre | b + b/2 | solid |
| defence | 2b - b/4 | solid |
| resource | b + b/2 | 26 lines, always a frame |
| factory | b + b/4 | solid |

The divisions round down. A line is left out when its second point is at depth 96 or less.

## Clipping

**Depth** (0xD020, 0xF5DA). It takes four points and writes the clipped polygon. For each edge from p to c, "in front" is z >= 96:

| p | c | Written |
|---|---|---|
| front | front | c |
| front | behind | the crossing |
| behind | front | the crossing, then c |
| behind | behind | nothing |

The crossing comes from halving. Let zf be z - 96 of the front point and zb that of the other. Repeat: S = zf + zb, x and y = the mean of the two ends, rounded down. S >= 0: stop when S >> 1 is 0, else the middle replaces the front point. S < 0: stop when S >> 1 is -1, else it replaces the point behind.

**Lines** (0xFAE4). The limits are x 0 to X and y 0 to Y, 191 and 95 for the window and 39 and 39 for the radar. mid(a, b) = (a + b) >> 1.

1. Outside code: 2 for x < 0, 1 for x > X, 8 for y < 0, 4 for y > Y. When both ends share a bit, the line is out.
2. Both inside: no change.
3. One outside: move that end, step 5, towards the other.
4. Both outside: search a point inside. M = mid of both ends; a coordinate of M that is -1 becomes 0. When P and M share no bit: stop if M is inside, else Q = M. When they share one: if Q and M share one, the line is out; if M is inside, stop; else P = Q and Q = M. Then the original Q moves towards M, and gives Q'. Then the original P moves towards Q'.
5. Move P (outside, code c) towards Q (inside). Repeat: take the mid of both. A sum of -1, in a coordinate where P was below 0, gives 0. The middle is outside when a coordinate with a bit in c is still past its limit; then P = middle. It is on the edge when a coordinate with a bit in c is equal to its limit; then stop. Else Q = middle. One exception: for c = 10 (left and top), when the sum of the x values is exactly 1 and y is above 0, the work goes on with Q = middle.

So an end is within one pixel of the true crossing, and depends on the order of the ends.

## Fill

0xD2EB clips a polygon to the rows 0 to 95, then to the columns 0 to 191, also by halving. 0xD2F8 fills a convex polygon row by row, from the left edge to the right edge, both included. It replaces what is there. A polygon of one row is a line from its smallest to its largest x.

`view/patterns` has two bytes for a pattern, C and B. An even row of the window shows B, an odd row B xor C. The pattern is fixed to the window.

| n | Even row | Odd row | Ink |
|---|---|---|---|
| 0 | 00 | 00 | none |
| 1 | FF | FF | all |
| 2 | AA | AA | 1/2, vertical lines |
| 3 | FF | 00 | 1/2, horizontal lines |
| 4 | AA | 55 | 1/2 |
| 5 | AA | 00 | 1/4 |
| 6 | 55 | FF | 3/4 |
| 7 | 33 | CC | 1/2, wide dots |
| 8 | 11 | 44 | 1/4, diagonal |
| 9 | 55 | AA | 1/2, pattern 4 moved by one pixel |
| 10 | 01 | 10 | 1/8 |

Patterns 4 and 9 are the same grey. Two faces with these numbers side by side show only an edge between them.

## Sea and horizon, 0xE253

The sky is empty paper. A row y of the sea has dots when `y & 3` is the phase, one dot in each 4 pixels. The byte is the sea byte when `y & 4` is 0, else the sea byte turned right by 2.

**Motion**, in each pass:

1. The object that moves the sea is the one with the camera, and it goes forwards. On page 18 with the carrier it goes backwards. A vehicle with state 0 uses the carrier's record: backwards for a Walrus and forwards for a Manta.
2. Sideways. With t = +12 of the object: t > 0 turns the byte right by 1 bit, t < 0 left by 1. When t is 0, its heading is compared with `last_heading`: higher turns the byte right, lower left, and `last_heading` takes the new heading. With t not 0, `last_heading` does not change.
3. Towards the player. The countdown goes down by 1. At 0, v is the speed +21, negative when backwards. For v = 0 the countdown becomes 5. Otherwise u = min(abs v, 31) and the countdown becomes 4 - (u >> 3). For v > 0 the phase goes up by 1, and when it goes from 3 to 0 the byte turns by 2 bits. For v < 0 the phase goes down, and the byte turns when it goes from 0 to 3.

**Horizon.** Without pitch and roll it is row 47 from side to side. Otherwise:

1. h = height >> 1. y = h cos P - 15000 sin P and z = 15000 cos P + h sin P, with the sine bytes and the product of the types from 8 on. Turn the points (-7000, y) and (7000, y) by the roll. Project both with the common z, and clip the line (the ends in that order).
2. No line in the window: pitch below 0 draws nothing. Else the whole window is sea.
3. Level line, both ends on row y0: rows from y0 to 95 get dots by the phase, when y0 is below 95. When the line goes from x = 0 to 191, row y0 is then a full black line. A level line that is shorter is not drawn.
4. Else take the upper end (x0, y0) and the lower end (x1, y1). s = slope(abs(x1 - x0), y1 - y0) in 1/256 pixel (3:C7FD). X = x0 * 256. For each row y0 to y1, X changes by s, but by s >> 1 in the first row. It goes left when x1 <= x0, else right.
   - Left: the black run goes from the new X >> 8 to the old X >> 8 minus 1 (not minus 1 in the first row, nor at 0). When X would go below 0 its high byte becomes 0. On a dot row the sea is from the end of the run + 1 to 191.
   - Right: the black run goes from the old X >> 8 plus 1 (not plus 1 in the first row, nor at 191) to the new. X >> 8 stops at 191. On a dot row the sea is from 0 to the start of the run minus 1.
   - Rows below y1 get dots over the full width by the phase, when y1 + 1 is below 95.

So the sea is always at the bottom of the window. 0xE1B6 fills one row from x = E to x = D with the byte in B, with the masks at 0x6E00 (left end) and 0x6E10 (right end).

## Sights, 4:D3F0

They are ORed on the window:

- Four corners of the box (56, 8) to (135, 87), with arms of 8 pixels.
- A small box of 16x16 with arms of 4 pixels. In the views 1 and 4, and on each sub-page but 0, it is at (88, 40) to (103, 55), so `sight_x` = 96 and `sight_y` = 48.
- In the views 2 and 3 on sub-page 0 it moves. c = 2 * pitch of the vehicle, held in -24 to 24. v = `turret_turn` in view 2 and +12 of the vehicle in view 3. `sight_x` = 96 - v and `sight_y` = 48 + c, and the box moves with them.

`missile_lock` counts down here while it is above 0, except for 255 on page 15. Each even value on the page of the lock makes the lock sound.

**Magnification** (4:D215), page 10. A cleared strip on the rows 7 to 13, a text at (8, 8) with the digit 2^`magnification`, and a box (6, 6) to (104, 14).

## The object in the sight, 0xC62C

It walks the sort tree from near to far and stops at the first hit. It leaves out the types 0, 2, 8 and 13, the player's carrier, and the object with the camera. With (px, py) the projected centre and w = q(s, z) + 8, it is a hit when abs(px - `sight_x`) < w and abs(py - `sight_y`) < w. s by type, 0 to 20: 0, 600, 0, 120, 150, 130, 120, 0, 0, 50, 60, 60, 60, 0, 50, 45, 30, 20, 20, 20, 70.

With magnification, px and py change and w does not. So at 8 times the area is small beside the object.

The result is `target` and `target_type`.

## Radar

It is 40 x 40 pixels at (24, 136) of the display, on page 5 only. Up is forward, and it turns with the ship. The picture is at 0xFF38, 5 bytes a row. A pixel is 256 units, or 512 when `radar_range` is 0. With hi(v) = v >> 8, halved once more for 512, px = 20 + hi(x) and py = 20 - hi(z), from the camera place of the object.

1. 0xE686 draws the outline of the plate, clipped to the picture. The island is record 0, so the marks come after it.
2. 0xE7E8 sets one pixel for each object that passed its range test. The player's carrier is always (20, 20). The types 4, 5, 6 and 8 have no mark.
3. 0xE75D puts it on the display. When the radar is below 50 percent, the picture becomes noise: 200 bytes from 0xC000 + 256 * (r & 3) + r. Then the frame: `radar/mask` ORed on the rows 0 to 11, and upside down on 28 to 39, the first and last pixel of the rows 12 to 27, and in the rows 1, 2, 37 and 38 the first byte 9F and the last F9.

On other pages 0xE740 clears the picture once.

## Noise in the view of a vehicle, 0xEBD8

Page 15 uses `walrus_noise` and page 20 `manta_noise`, with bit n - 1 for unit n. When the bit of the vehicle is set, each byte of the window becomes itself OR (b AND b >> 1), where b comes from 0xC000 + ((r + place) & 255). One pattern of 256 bytes repeats nine times, about 23 percent of the pixels are set, and the picture shows through. Then both bytes become 0.

## Arithmetic

| Table | Formula |
|---|---|
| `maths/sine` | round(128 sin(2 pi i / 256)), limited to 127 and -127. The cosine is at i + 64 |
| `maths/sine_fine` | a quarter of a circle, round(16384 sin(pi i / 512)) for i = 0 to 255 |
| `maths/squares` | n * n for a signed byte n |
| `maths/log2` | round(256 log2(n)), -4096 for 0 |
| `maths/antilog` | round(256 * 2^(n/256)) - 256 |

- **A sine byte of a word** h: i = h >> 8. When bit 7 of h is clear, T(i). Else floor((T(i) + T(i+1)) / 2), with T the first table (2:A98E).
- **A sine word**, with F the second table and F(256) = 16384. With a = h & 0x7FFF, let n = a >> 5 for a below 0x4000, and n = (0x8000 - a) >> 5, rounded up, above it. Value = F(n/2) for even n, floor((F((n-1)/2) + F((n+1)/2)) / 2) for odd n. The sign is minus when bit 15 of h is set. (2:A9BA)

**Bearing** (0xE84E) of (dx, dy), as a byte, within 1 of the true angle. (0, 0) gives 32. A longer side of -32768 is a fault: the angle is then 32 from the axis, and that of the axis itself when the other side is 0 or -32768 too.

- e(n, d) for n >= d >= 0: r = q(n, d), i = r >> 8, f = r & 255. On overflow 0. i = 0: 32.
- i = 1, 2, 3, 4: start at 19, 13, 10, 8. Add 1 for each limit in the list that is above f, and stop at the first that is not. Lists: 13 limits at 0xE921, 6 at 0xE91B, 3 at 0xE918, 2 at 0xE916.
- i = 5: 8 for f below 94, else 7. i = 6: 7 for f below 55, else 6. i = 7, 8: 5. i = 9 to 11: 4. 12 to 15: 3. 16 to 26: 2. 27 to 80: 1. From 81: 0.
- u = e(abs(dx), abs(dy)) when abs(dx) >= abs(dy), else 64 - e(abs(dy), abs(dx)). Angle = 64 - u, for dx >= 0 and dy >= 0. 64 + u for dy < 0. For dx < 0 it is u - 64 with dy >= 0, and -u - 64 with dy < 0.
