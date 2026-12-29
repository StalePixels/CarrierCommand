# Sound

All sound comes from the AY chip. The effects and the engine are made in each tick, by 2:8D68. The tune plays only on the title.

2:8D68 does nothing when `sound_on` is 0 or `sound_stopped` is not 0. The second comes from the pause and the end of a game. `sound_on` is part of the state that a new game copies, so each game starts with sound.

It keeps 14 shadow registers at `sound_registers` (R0 to R13) and writes them all to the AY each tick, through 0xFFFD and 0xBFFD. At the start of a tick the three volumes = 0 and the mixer = 0x3F, all off. The tone and noise periods keep their last values. Then channel A gets the engine, and the effects take B and C, in the order below. **A later one overwrites an earlier one on the same channel. There is one noise generator, so the last one that sets the noise period sets it for all.** "Own" (`sound_noise_level`) is the volume of the loudest user of noise so far in this tick.

R13 is 0 until the first carrier or Walrus engine, then 14, a triangle that repeats. It is written each tick, which restarts the envelope. The one exception: a carrier or Walrus whose envelope period is the same as in the last tick writes R0 to R10 only, so the envelope runs on.

## Channel A: the engine

Only on sub-page 0 of the views 1 to 4.

| Case | R0,R1 tone | R6 noise | R8 volume | Mixer |
|---|---|---|---|---|
| `noise_picture` is not 0 | not used | 31 | 4, own = 4 | noise only |
| nothing is live | | | silent | |
| Manta, type 10 | below | (speed / 4) XOR 31 | 5, or below | tone and noise |
| Walrus, type 11 and above, fuel +24 not 0 | 0 | not used | 16, envelope period P = (240 - 4 * abs(speed)), 8 bits, R12 = 0 | tone only |
| carrier, type below 10, moving or turning, and with fuel | 0 | not used | 16, P = 200 - the larger of abs(speed) and 3 * abs(turn), 8 bits | tone only |

Speed is +21, turn is +12, signed. Divisions are whole. Tone period 0 on an AY acts as 1, too high to hear, so what is heard is the envelope itself: a buzz at 1773400 / (512 * P) Hz, 17 Hz at P = 200.

Manta, with q = +26, b = +27, g = +29:

- q = 0, or q = 3 with g bit 7 set and low four bits 6: volume = own = 8 - b / 32, tone = b.
- q = 1, or q = 3 with g bit 7 and low bits 7, when b is 15 or more: volume = own = 8 - ((b / 4) AND 7), tone = 6 * b, 8 bits.
- all else: volume 5, own 0, tone = (90 - speed / 2), 8 bits. Speed is unsigned here.

## Effects

Each has one byte, its time in ticks. A trigger writes the start value, also when the effect is running, so it starts again. Except where noted, the byte goes down first, and v is the new value. The effect sounds in the ticks with v from start - 1 to 0.

| Byte | Start | Trigger | Channel | Registers in each tick |
|---|---|---|---|---|
| `sound_click` | 18, or 1 | 0x902A, 0x9025 | B tone | period 80, volume = the smaller of v and 15, halved: 7 for four ticks, then 6 to 0 for two each. Start 1 is silent |
| `sound_hit` | 32 | 0x9032 | C noise | noise period v, volume v / 2, only when that is more than own; else nothing at all |
| `sound_explosion` | 128 | 0x903A | C noise | the same with v / 4 in place of v: noise period v / 4, volume v / 8 |
| `sound_lock` | 7 | 0x9042 | B tone | period 200, volume 8 |
| `sound_missile` | 30 | 0x904A | B noise | noise period v, volume ((255 - v) / 2) AND 15: 1 rising to 15 |
| `sound_falling`, one tick | 1 | 0x901D | B tone | period = random number AND 0xF0, volume 8. Takes one random number (0xA864) in the interrupt. The byte becomes 0 |
| `sound_thud` | 30 | 0x9015 | B tone | period 4095, volume v / 2 |
| `sound_scrape` | 17 (0x9008), 35 (0x900D) | | B noise | when own is below 10: noise period 31, volume 10, own = 10. Counts down also when own is higher |
| `sound_laser` | 31 | 0x9000 | B tone | period = (4 * (v XOR 31) + 127), 8 bits: 131 rising by 4 each tick to 251; volume v / 4 + 5: 12 falling to 5 |
| `sound_alarm` | 64 | | B tone | volume 8, period 128 when v has bit 4 set, else 384: 16 ticks each, and it begins with 128. The entry 0x9052 means to start 96, but jumps to the place that loads 64 |

A tone effect on B switches B's noise off in the mixer (the click leaves it as it was, which is off), and a noise effect on B switches B's tone off. So the strongest on channel B is the alarm, then the laser, scrape, thud, falling, missile start, lock beep, click. On C the later of hit and explosion wins: the explosion, while it sounds.

The noise period is shared, so a scrape changes an explosion to period 31, and a missile start gives its own to the explosion.

## What starts each effect

| Effect | Where |
|---|---|
| click 18 | each icon that acts, each window click that acts |
| click 1 | time lapse again while its message is there |
| hit 32 | an object is hit and lives (6:F963), and each destroyed object that has an explosion (6:FB82) |
| explosion 128 | a destroyed object of a type other than 13 and 16 (6:FB8F), a building or gun destroyed (6:FB06) |
| lock beep | each second pass while a missile lock counts down and its page is on (4:D42F) |
| missile start | a missile, type 16, is fired (6:FE8D) |
| falling | each step of a virus bomb (6:EE4B) |
| thud | the live Walrus runs into something on page 15 (6:FA39); a bouncing bomb, type 17, touches the ground (6:EE20); bomb and pod starts, types 17 and 19 |
| scrape 17 | the live vehicle touches the ground (6:F47B) |
| scrape 35 | the carrier runs aground (6:C879) |
| laser | a laser shot, type 13, of the player (6:FEB5) |
| alarm | an event that starts (2:AC92, 2:AC5D) |
| alarm | a vehicle destroyed (7:CA36), a drone lost (7:CA78) |

## The tune

It is in bank 4, and its items are the group `tune`. 4:D0C0 plays it with interrupts off, while the loading screen shows. A key ends it. `tools/map/check.py` writes it to `build/map/out/tune.wav`.

**Time.** 4:C074 is called without a pause. Each 80th call is a tick of the tune, and the first comes after 155. It ends after 368680 calls, which are 4607 ticks. That takes 34.8 seconds without the contention of bank 4, so there are about 132 ticks a second. A real +3 is slower. The whole tune is 19457 ticks long, so the player hears less than a quarter of it. The end is a cut: the three volumes become 0.

**Order lists:** `order_a` for channel A, which has the drums, `order_b` and `order_c` for the two voices. The first byte is skipped. Then come numbers of patterns. 0xC9 n sets instrument n, and the next byte is a pattern. 0xFF starts again.

**Patterns.** A time t lasts t + 1 ticks.

- Channel A: a byte 0, then for each step the address of a register list and a time. An address with a high byte of 0xFF ends it. The end mark of pattern 26 is the first word of `tune/instruments`.
- Channels B and C: for each note the period as low and high byte, a time, and a byte that is not read. 0xFF ends it, and one more byte follows that is not read. 0xFE as the first byte is only a new time, a byte that is not read follows it, and the volume list starts again. 0 as the first byte is a command, and then comes the next command or note:

| After the 0 | Then | Meaning |
|---|---|---|
| FE | direction, step word, end word | slide: 1 lowers the period by the step while it is at or above the end; other values raise it while it is below |
| FB | depth word, speed, delay | vibrato |
| F9, F7 | - | octave run on, off |
| F8 | - | vibrato off |
| F6 | word | volume list |

**Register list:** 7, a mixer value, then pairs of register and value, then 0xFF. The mixer that is written is (last mixer & keep) | value, with keep 0x36 for channel A, 0x2D for B and 0x1B for C. The last mixer starts at 0x30.

**Instruments:** a register list, and after its 0xFF a volume list. The volume list gives one byte in each tick to register 9 or 10 from the start of a note. At 0xFF the volume stays.

**Order in a tick:** channel A, then B, then C. When time is left it goes down by 1, then the effects, then the volume byte. Otherwise the next note is read, its period is written, and the volume list starts.

**Effects,** in the ticks after the first:

1. A slide makes one step. When its end is reached it stops.
2. The octave run works only without a slide. Its state starts at 4: 1 and 2 halve the period, 3 and 4 double it, and the state goes 4, 1, 2, 3. In this tick there is no vibrato.
3. Vibrato, also during a slide. At each note the delay starts again and the state is 4. After the delay, each "speed" ticks: the states 1 and 2 subtract the depth, 3 and 4 add it, and the state goes on in the same way. The speed counter goes on from the last note.

The start of the tune sets only positions and times. Vibrato, octave run and mixer go on from the last time that it played. In the file vibrato is on for both voices, with its values from byte 19 of `tune/state_b` and `tune/state_c` on.
