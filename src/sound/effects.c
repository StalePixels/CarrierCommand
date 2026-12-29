/* The engine and the effects.
 *
 * The original has one chip: the engine on channel A, eight effects on B, two on C, one noise
 * period for all. A later effect cuts off an earlier one. SHADOW holds the registers as the original
 * leaves them, because they are part of the state. What sounds is the same effects, each with a
 * channel of its own.
 */
#include <string.h>
#include "game/names.h"
#include "game/rnd.h"
#include "sound/inside.h"
#include "sound/play.h"

#define SHADOW ((uint8_t *)AT(SOUND_REGISTERS))

#define MANTA 10                        /* thing_t.type. Below: carriers, above: Walrus */
#define CARRIER_FUEL_LOW U8(0xBB39)
#define TRIANGLE 14              /* a triangle that repeats */

/* The mixer's bits, for the channels A, B and C. */
#define TONE_A 0x01
#define TONE_B 0x02
#define NOISE_A 0x08
#define NOISE_B 0x10
#define NOISE_C 0x20

/* A channel of the three chips, with the places of its registers in want. */
typedef struct {
    uint8_t used;
    uint8_t *period, *volume, *mixer;
    uint8_t tone_on, noise_on;          /* what the mixer keeps */
    uint8_t *noise;                     /* noise period of the chip, */
    uint8_t *noise_used;                /* and whether it has one */
} channel_t;

static uint8_t noise_0, noise_1, noise_2;
#define CHANNEL(chip, side, tone_bit, noise_bit, noise_used) \
    { 0, &want[chip].r[2 * (side)], &want[chip].r[VOLUME + (side)], &want[chip].r[MIXER], \
      ALL_OFF & ~(tone_bit), ALL_OFF & ~(noise_bit), &want[chip].r[NOISE], noise_used }
#define CHANNELS 9
static channel_t channels[CHANNELS] = {
    CHANNEL(0, LEFT, 0x01, 0x08, &noise_0), CHANNEL(0, MIDDLE, 0x02, 0x10, &noise_0), CHANNEL(0, RIGHT, 0x04, 0x20, &noise_0),
    CHANNEL(1, LEFT, 0x01, 0x08, &noise_1), CHANNEL(1, MIDDLE, 0x02, 0x10, &noise_1), CHANNEL(1, RIGHT, 0x04, 0x20, &noise_1),
    CHANNEL(2, LEFT, 0x01, 0x08, &noise_2), CHANNEL(2, MIDDLE, 0x02, 0x10, &noise_2), CHANNEL(2, RIGHT, 0x04, 0x20, &noise_2)
};
#define ON(chip, side) (&channels[3 * (chip) + (side)])

/* Tones, the strongest of the original first. A tone stays on its channel until it ends. */
#define ALARM 0
#define LASER 1
#define THUD 2
#define FALLING 3
#define LOCK 4
#define CLICK 5
#define TONES 6
typedef struct {
    uint8_t on, volume;
    uint16_t period;
    channel_t *channel;                 /* 0: none */
} tone_t;
static tone_t tones[TONES];
static channel_t *const tone_places[TONES] = { ON(1, MIDDLE), ON(2, MIDDLE), ON(0, LEFT), ON(1, RIGHT), ON(2, LEFT), ON(0, RIGHT) };
#define LAST_PLACE ON(0, RIGHT)         /* a third noise needs it: a tone leaves it when it can */

/* Noises, in the order of the places that they take: one for each chip while that is possible. */
#define EXPLOSION 0
#define HIT 1
#define MISSILE 2
#define SCRAPE 3
#define NOISES 4
typedef struct {
    uint8_t on, volume, period;
} noise_t;
static noise_t noises[NOISES];
#define EXPLOSION_PLACE ON(1, LEFT)
#define ALONE 4                         /* the first ones, where no other noise may be on the chip */
#define NOISE_PLACES 10
static channel_t *const noise_places[NOISE_PLACES] = {
    ON(2, RIGHT), ON(1, LEFT), ON(0, RIGHT), ON(0, LEFT),
    ON(0, RIGHT), ON(0, LEFT), ON(1, RIGHT), ON(2, LEFT), ON(1, MIDDLE), ON(2, MIDDLE)
};

/* WORKAROUND(z88dk #3217): the plain form is the array, or its element, in place of each of these.
 * Arithmetic on the address of an array in a 16K bank gives a warning; on a pointer variable it does not. */
static channel_t *first_channel = channels, *last_place = LAST_PLACE;
static noise_t *first_noise = noises;
static channel_t *const *first_tone_place = tone_places;

static uint8_t envelope_goes_on;

static uint8_t absolute(uint8_t v) FASTCALL
{
    return v & 0x80 ? (uint8_t)-v : v;
}

static void engine_envelope(uint8_t period) FASTCALL
{
    uint8_t *r = SHADOW;

    if (r[ENVELOPE] == period)
        envelope_goes_on = 1;
    r[ENVELOPE] = period;
    r[0] = r[1] = 0;
    r[VOLUME] = 16;
    r[SHAPE] = TRIANGLE;
    r[MIXER] = (r[MIXER] & ~TONE_A) | NOISE_A;
}

static void engine_manta(const thing_t *v) FASTCALL
{
    uint8_t *r = SHADOW;
    uint8_t half = (uint8_t)v->speed >> 1, timer = v->timer, state = v->state, tone;

    if (state == 3 && v->group & 0x80) {
        if ((v->group & 0x0F) == 6)
            state = 0;
        else if ((v->group & 0x0F) == 7)
            state = 1;
    }
    r[NOISE] = (half >> 1) ^ 31;
    r[VOLUME] = 5;
    /* the original's test of the state is for the sign: 0x81 and up count as 0 */
    if (state == 0 || state > 0x80) {
        r[VOLUME] = SOUND_NOISE_LEVEL = 8 - (timer >> 5);
        tone = timer;
    } else if (state == 1 && timer >= 15) {
        r[VOLUME] = SOUND_NOISE_LEVEL = 8 - (timer >> 2 & 7);
        tone = timer * 6;
    } else {
        tone = 90 - half;
    }
    r[0] = tone;
    r[1] = 0;
    r[MIXER] &= ~(TONE_A | NOISE_A);
}

static void engine(void)
{
    uint8_t *r = SHADOW;
    const thing_t *v;
    uint8_t speed, turn;

    if (SUB_PAGE || !VIEW)
        return;
    if (NOISE_PICTURE) {
        r[NOISE] = 31;
        r[MIXER] = (r[MIXER] | TONE_A) & ~NOISE_A;
        r[VOLUME] = SOUND_NOISE_LEVEL = 4;
        return;
    }
    if (!VEHICLE_LIVE)
        return;
    v = (const thing_t *)AT(LIVE);
    speed = v->speed;
    if (v->type == MANTA) {
        engine_manta(v);
    } else if (v->type > MANTA) {
        if (v->fuel)
            engine_envelope((uint8_t)(240 - 4 * absolute(speed)));
    } else {
        turn = v->turn;
        if (!(speed | turn) || !(CARRIER_FUEL | CARRIER_FUEL_LOW))
            return;
        speed = absolute(speed);
        turn = absolute(turn);
        turn = (uint8_t)(turn * 3);
        engine_envelope((uint8_t)(200 - (turn >= speed ? turn : speed)));
    }
}

/* One tick of a time that is 1 to 128: 1 when the effect sounds. A time above 128 stays, as in the original. */
static uint8_t counts(uint8_t *time) FASTCALL
{
    if ((uint8_t)(*time - 1) & 0x80)
        return 0;
    --*time;
    return 1;
}

static void tone(tone_t *t, uint16_t period, uint8_t volume)
{
    uint8_t *r = SHADOW;

    t->on = 1;
    t->period = period;
    t->volume = volume;
    r[2] = (uint8_t)period;
    r[3] = period >> 8;
    r[VOLUME + 1] = volume;
    r[MIXER] = (r[MIXER] & ~TONE_B) | NOISE_B;
}

static void noise(noise_t *t, uint8_t period, uint8_t volume)
{
    t->on = 1;
    t->period = period;
    t->volume = volume;
}

static void noise_c(noise_t *t, uint8_t v)
{
    uint8_t *r = SHADOW;

    if (!(v >> 1))
        return;
    noise(t, v, v >> 1);
    if (SOUND_NOISE_LEVEL >= v >> 1)
        return;
    r[VOLUME + 2] = v >> 1;
    r[NOISE] = v;
    r[MIXER] &= ~NOISE_C;
}

/* The effects in the original's order. */
static void effects(void)
{
    uint8_t *r = SHADOW;
    uint8_t v;

    if (counts(&SOUND_CLICK)) {
        v = SOUND_CLICK;
        tone(&tones[CLICK], 80, (v < 16 ? v : 15) >> 1);
    }
    if (counts(&SOUND_HIT))
        noise_c(&noises[HIT], SOUND_HIT);
    if (counts(&SOUND_EXPLOSION))
        noise_c(&noises[EXPLOSION], SOUND_EXPLOSION >> 2);
    if (counts(&SOUND_LOCK))
        tone(&tones[LOCK], 200, 8);
    if (counts(&SOUND_MISSILE)) {
        v = SOUND_MISSILE;
        r[NOISE] = v;
        r[VOLUME + 1] = (uint8_t)~v >> 1 & 15;
        r[MIXER] = (r[MIXER] | TONE_B) & ~NOISE_B;
        noise(&noises[MISSILE], v, r[VOLUME + 1]);
    }
    if (SOUND_FALLING) {
        SOUND_FALLING = 0;
        tone(&tones[FALLING], rnd() & 0xF0, 8);
    }
    if (counts(&SOUND_THUD))
        tone(&tones[THUD], 4095, SOUND_THUD >> 1);
    if (SOUND_SCRAPE) {
        --SOUND_SCRAPE;
        noise(&noises[SCRAPE], 31, 10);
        if (SOUND_NOISE_LEVEL < 10) {
            r[VOLUME + 1] = SOUND_NOISE_LEVEL = 10;
            r[NOISE] = 31;
            r[MIXER] = (r[MIXER] | TONE_B) & ~NOISE_B;
        }
    }
    if (SOUND_LASER) {
        v = --SOUND_LASER;
        tone(&tones[LASER], (uint8_t)(((v ^ 31) << 2) + 127), (v >> 2) + 5);
    }
    if (SOUND_ALARM) {
        v = --SOUND_ALARM;
        tone(&tones[ALARM], v & 16 ? 128 : 384, 8);
    }
}

static void tone_put(const tone_t *t) FASTCALL
{
    const channel_t *c = t->channel;
    uint8_t *p = c->period;

    *p++ = (uint8_t)t->period;
    *p = t->period >> 8;
    *c->volume = t->volume;
    *c->mixer &= c->tone_on;
}

/* Tones first: they keep their channels. */
static void tones_place(void)
{
    tone_t *t;
    channel_t *const *place;
    channel_t *c;
    uint8_t n, waiting = 0;

    for (n = TONES, t = tones; n; --n, ++t) {
        c = t->channel;
        if (!t->on) {
            t->channel = 0;
        } else if (!c || c == last_place) {
            t->channel = 0;
            waiting = 1;
        } else {
            c->used = 1;
            tone_put(t);
        }
    }
    if (!waiting)
        return;
    place = first_tone_place;
    for (n = TONES, t = tones; n; --n, ++t) {
        if (!t->on || t->channel)
            continue;
        while (c = *place++, c->used)
            ;                           /* as many places as tones: one is free */
        c->used = 1;
        t->channel = c;
        tone_put(t);
    }
}

static channel_t *noise_place(void)
{
    channel_t *const *place = noise_places;
    channel_t *c;
    uint8_t i;

    for (i = NOISE_PLACES; i; --i) {
        c = *place++;
        if (!c->used && (i <= NOISE_PLACES - ALONE || !*c->noise_used))
            return c;
    }
    return 0;
}

/* Two noises on one chip have the period of the later one, as all noises have in the original.
 * That needs four noises at a time, the Manta's engine too. With more than eight effects, the last
 * noises are lost. */
static void noises_place(void)
{
    const noise_t *t = first_noise;
    channel_t *c = EXPLOSION_PLACE;
    uint8_t n;

    for (n = NOISES; n; --n, ++t) {
        if (!t->on)
            continue;
        if (n != NOISES - EXPLOSION)
            c = noise_place();
        if (!c)
            return;
        c->used = *c->noise_used = 1;
        *c->noise = t->period;
        *c->volume = t->volume;
        *c->mixer &= c->noise_on;
    }
}

/* A sound that is alone at one side of its chip sounds at the other side too, two steps (6 dB) lower. */
static void sides(void)
{
    const channel_t *left = first_channel, *from, *to;
    uint8_t n, v;

    for (n = 3; n; --n, left += 3) {
        from = left;
        to = left + RIGHT;
        if (from->used == to->used)
            continue;
        if (to->used) {
            from = to;
            to = left;
        }
        v = *from->volume;
        if (v < 3)
            continue;
        *to->volume = v - 2;
        if (*from->mixer & (uint8_t)~from->tone_on) {
            *to->mixer &= to->noise_on;
        } else {
            *to->mixer &= to->tone_on;
            to->period[0] = from->period[0];
            to->period[1] = from->period[1];
        }
    }
}

/* The engine goes from channel A of the original to the middle. */
static void engine_put(void)
{
    const uint8_t *r = SHADOW;
    uint8_t *w = want[0].r;

    if (!r[VOLUME])
        return;
    w[VOLUME + MIDDLE] = r[VOLUME];
    if (!(r[MIXER] & TONE_A)) {
        w[MIXER] &= ~TONE_B;
        w[2] = r[0];
        w[3] = r[1];
    }
    if (!(r[MIXER] & NOISE_A)) {
        w[MIXER] &= ~NOISE_B;
        w[NOISE] = r[NOISE];
        noise_0 = 1;
    }
}

/* The original writes the envelope's registers in each tick, but not while the engine's period stays
 * the same: then the envelope goes on. Its restarts are heard only with the engine. */
static void envelope_put(void)
{
    const uint8_t *r = SHADOW;
    uint8_t *w = want[0].r;

    if (envelope_goes_on)
        return;
    w[ENVELOPE] = r[ENVELOPE];
    w[ENVELOPE + 1] = r[ENVELOPE + 1];
    w[SHAPE] = r[SHAPE];
    if (r[VOLUME] == 16)
        chip_again(0);
}

/* While the tune plays, one chip has it all, as in the original. */
static void mix_as_original(void)
{
    tone_t *t = tones;
    uint8_t n;

    memcpy(want[0].r, SHADOW, ENVELOPE);
    for (n = TONES; n; --n, ++t)
        t->channel = 0;
}

/* Each place by its name: this runs in every tick, and a loop takes three times as long. */
#define QUIET(chip) \
    want[chip].r[MIXER] = ALL_OFF; \
    want[chip].r[VOLUME] = want[chip].r[VOLUME + 1] = want[chip].r[VOLUME + 2] = 0

static void quiet(void)
{
    QUIET(0);
    if (!tune_on) {
        QUIET(1);
        QUIET(2);
    }
}

static void nothing_placed(void)
{
    tones[ALARM].on = tones[LASER].on = tones[THUD].on = tones[FALLING].on = tones[LOCK].on = tones[CLICK].on = 0;
    noises[EXPLOSION].on = noises[HIT].on = noises[MISSILE].on = noises[SCRAPE].on = 0;
    channels[0].used = channels[1].used = channels[2].used = 0;
    channels[3].used = channels[4].used = channels[5].used = 0;
    channels[6].used = channels[7].used = channels[8].used = 0;
    noise_0 = noise_1 = noise_2 = 0;
}

void *sound_tick(void)
{
    uint8_t *r = SHADOW;

    if (chips_take())
        memcpy(&want[0].r[ENVELOPE], &r[ENVELOPE], 3);
    quiet();
    if (SOUND_ON && !SOUND_STOPPED) {
        r[MIXER] = ALL_OFF;
        r[VOLUME] = r[VOLUME + 1] = r[VOLUME + 2] = 0;
        SOUND_NOISE_LEVEL = 0;
        envelope_goes_on = 0;
        nothing_placed();

        engine();
        envelope_put();
        if (!tune_on)
            engine_put();
        effects();
        if (tune_on) {
            mix_as_original();
        } else {
            tones_place();
            noises_place();
            sides();
        }
    }
    if (!tune_on) {
        chip_send(2);
        chip_send(1);
    }
    chip_send(0);
    return 0;
}
