/* The title tune, from the player's file: bank 4, 0xC000 to 0xD010. docs/map.md has its format.
 *
 * Three voices: 0 has the drums, 1 and 2 have the notes. `reg` has the registers of the original's
 * one chip. On the Next the drums are in the middle, and each voice of notes is at one side,
 * and quieter at the other side, on another chip. */
#include <string.h>
#include "sound/inside.h"
#include "sound/play.h"
#include "game/pages.h"

#ifdef HOST
extern uint8_t bank_4[16384];
#define DATA(a) ((const uint8_t *)(bank_4 + ((a) & 0x3FFF)))
#define data_map() 0
#define data_back(page) ((void)(page))
#else
#include <arch/zxn.h>
#define DATA(a) ((const uint8_t *)((a) & 0x7FFF))       /* the first page of the bank is in slot 2 */
static uint8_t data_map(void)
{
    uint8_t page = ZXN_READ_MMU2();

    ZXN_WRITE_MMU2(PAGE_ORIG_4);
    return page;
}
#define data_back(page) ZXN_WRITE_MMU2(page)
#endif
#define WORD(p) ((uint16_t)((p)[0] | (p)[1] << 8))

#define PATTERNS 0xC7D2                 /* addresses of the patterns */
#define INSTRUMENTS 0xCEFA
#define MIXER_AT_START 0x30
#define END 0xFF
#define SET_INSTRUMENT 0xC9
#define SAME_NOTE 0xFE                  /* in the place of a period */
/* After a 0 in the place of a period: */
#define SLIDE 0xFE
#define VIBRATO 0xFB
#define OCTAVES 0xF9
#define VIBRATO_OFF 0xF8
#define OCTAVES_OFF 0xF7                /* all others: a list of volumes */

#define QUIETER 3                       /* steps of volume: 9 dB */

typedef struct {
    const uint8_t *first, *order;       /* the list of patterns, and the place in it */
    const uint8_t *at;                  /* in the pattern */
    uint8_t in_pattern, left;           /* ticks of the note */
    const uint8_t *volumes, *volume;    /* one for each tick of a note, and the next one */
    uint16_t period;
    uint8_t slide;                      /* 0 none, 1 down, others up */
    uint16_t slide_step, slide_end;
    uint8_t vibrato;                    /* 0 none, or its state 1 to 4: two down, two up */
    uint16_t depth;
    uint8_t speed_left, speed, delay_left, delay;
    uint8_t octaves;                    /* 0 none, or its state 1 to 4: two up, two down */
} voice_t;

uint8_t tune_on;
static uint16_t ticks_left;
/* WORKAROUND(z88dk #3217): the plain form is  static uint8_t reg[REGISTERS];
 * An index into an array in a 16K bank gives a warning. */
static uint8_t body_reg[REGISTERS];
static uint8_t *reg = body_reg;
static uint8_t mixer;
static voice_t voices[3];
#define ORDERS 0xC008                   /* the addresses of the orders of the three voices */
static const uint16_t effects_at_start[3] = { 0, 0xC1D3, 0xC303 };      /* what the file has set */
static const uint8_t mixer_keeps[3] = { 0x36, 0x2D, 0x1B };

/* A mixer value, then pairs of register and value. Returns the END. */
static const uint8_t *registers(const uint8_t *p, uint8_t n)
{
    uint8_t r;

    mixer = (mixer & mixer_keeps[n]) | p[1];
    reg[p[0]] = mixer;
    for (p += 2; (r = *p) != END; p += 2) {
        reg[r] = p[1];
        if (r == SHAPE)
            chip_again(2);
    }
    return p;
}

static const uint8_t *pattern(uint8_t n) FASTCALL
{
    const uint8_t *p = DATA(PATTERNS + 2 * n);

    return DATA(WORD(p));
}

static void drums(void)
{
    voice_t *v = &voices[0];
    const uint8_t *p;

    if (v->left) {
        --v->left;
        return;
    }
    for (;;) {
        if (!v->in_pattern) {
            if (*++v->order == END)
                v->order = v->first + 1;
            v->at = pattern(*v->order) + 1;
            v->in_pattern = 1;
        }
        p = v->at;
        if (p[1] != END)
            break;
        v->in_pattern = 0;
    }
    registers(DATA(WORD(p)), 0);
    v->left = p[2];
    v->at = p + 3;
}

/* The commands before a note. Returns the place of the note. */
static const uint8_t *commands(voice_t *v, const uint8_t *p)
{
    while (!*p) {
        p += 2;
        switch (p[-1]) {
        case SLIDE:
            v->slide = p[0];
            v->slide_step = WORD(p + 1);
            v->slide_end = WORD(p + 3);
            p += 5;
            break;
        case VIBRATO:
            v->vibrato = 4;
            v->depth = WORD(p);
            v->speed_left = v->speed = p[2];
            v->delay_left = v->delay = p[3];
            p += 4;
            break;
        case OCTAVES:
            v->octaves = 4;
            break;
        case VIBRATO_OFF:
            v->vibrato = 0;
            break;
        case OCTAVES_OFF:
            v->octaves = 0;
            break;
        default:
            v->volumes = DATA(WORD(p));
            p += 2;
        }
    }
    return p;
}

static void note(uint8_t n) FASTCALL
{
    voice_t *v = &voices[n];
    const uint8_t *p;

    for (;;) {
        if (!v->in_pattern) {
            if (*++v->order == END)
                v->order = v->first + 1;
            if (*v->order == SET_INSTRUMENT) {
                p = DATA(INSTRUMENTS + 2 * v->order[1]);
                v->volumes = v->volume = registers(DATA(WORD(p)), n) + 1;
                v->order += 2;
            }
            v->at = pattern(*v->order);
            v->in_pattern = 1;
        }
        v->slide = 0;
        if (v->vibrato) {
            v->vibrato = 4;
            v->delay_left = v->delay;
        }
        p = v->at;
        if (*p != END)
            break;
        v->in_pattern = 0;
    }
    if (*p != SAME_NOTE) {
        p = commands(v, p);
        v->period = WORD(p);
        reg[2 * n] = p[0];
        reg[2 * n + 1] = p[1];
        ++p;
    }
    v->left = p[1];
    v->at = p + 3;
    v->volume = v->volumes;
}

/* What moves the period in the ticks of a note after the first. */
static void moves(uint8_t n) FASTCALL
{
    voice_t *v = &voices[n];
    uint8_t changed = 0;

    if (v->slide) {
        changed = 1;
        if (v->slide == 1 ? v->period >= v->slide_end : v->period < v->slide_end)
            v->period += v->slide == 1 ? (uint16_t)-v->slide_step : v->slide_step;
        else
            v->slide = 0;
    }
    if (v->octaves && !v->slide) {
        if (v->octaves < 3)
            v->period >>= 1;
        else
            v->period <<= 1;
        v->octaves = (v->octaves & 3) + 1;
        changed = 1;
    } else if (!v->vibrato) {
        ;
    } else if (v->delay_left) {
        --v->delay_left;
    } else if (!--v->speed_left) {
        v->speed_left = v->speed;
        v->period += v->vibrato < 3 ? (uint16_t)-v->depth : v->depth;
        v->vibrato = (v->vibrato & 3) + 1;
        changed = 1;
    }
    if (changed) {
        reg[2 * n] = (uint8_t)v->period;
        reg[2 * n + 1] = v->period >> 8;
    }
}

static void voice(uint8_t n) FASTCALL
{
    voice_t *v = &voices[n];

    if (v->left) {
        --v->left;
        moves(n);
    } else {
        note(n);
    }
    if (*v->volume != END)
        reg[VOLUME + n] = *v->volume++;
}

static uint8_t quieter(uint8_t volume) FASTCALL
{
    return volume > QUIETER ? volume - QUIETER : 0;
}

static void send(void)
{
    uint8_t *w = want[2].r;
    uint8_t m = body_reg[MIXER];

    /* voice 1 at the left, the drums in the middle, voice 2 at the right */
    w[0] = body_reg[2];
    w[1] = body_reg[3];
    w[2] = body_reg[0];
    w[3] = body_reg[1];
    w[4] = body_reg[4];
    w[5] = body_reg[5];
    w[NOISE] = body_reg[NOISE];
    w[MIXER] = (m & 0x24) | (m & 0x09) << 1 | (m & 0x12) >> 1;
    w[VOLUME] = body_reg[VOLUME + 1];
    w[VOLUME + 1] = body_reg[VOLUME];
    w[VOLUME + 2] = body_reg[VOLUME + 2];
    w[ENVELOPE] = body_reg[ENVELOPE];
    w[ENVELOPE + 1] = body_reg[ENVELOPE + 1];
    w[SHAPE] = body_reg[SHAPE];

    w = want[1].r;                      /* voice 2 at the left, voice 1 at the right */
    w[0] = body_reg[4];
    w[1] = body_reg[5];
    w[4] = body_reg[2];
    w[5] = body_reg[3];
    w[NOISE] = body_reg[NOISE];
    w[MIXER] = 0x12 | (m & 0x24) >> 2 | (m & 0x12) << 1;
    w[VOLUME] = quieter(body_reg[VOLUME + 2]);
    w[VOLUME + 2] = quieter(body_reg[VOLUME + 1]);
    chip_send(2);
    chip_send(1);
    chip_select();
}

static void silence(void)
{
    tune_on = 0;
    chip_quiet(1);
    chip_quiet(2);
    chip_send(2);
    chip_send(1);
    chip_select();
}

void *tune_start(void)
{
    uint8_t state = irq_off(), page, n;
    voice_t *v;
    const uint8_t *p;

    chips_take();
    silence();
    page = data_map();
    memset(reg, 0, sizeof body_reg);
    memset(voices, 0, sizeof voices);
    mixer = MIXER_AT_START;
    for (n = 0, v = voices; n != 3; ++n, ++v) {
        v->first = v->order = DATA(*(const uint16_t *)DATA(ORDERS + 2 * n));
        if (!n)
            continue;
        p = DATA(effects_at_start[n]);
        v->vibrato = p[0];
        v->depth = WORD(p + 1);
        v->speed_left = p[3];
        v->speed = p[4];
        v->delay_left = p[5];
        v->delay = p[6];
        v->octaves = p[7];
    }
    data_back(page);
    ticks_left = TUNE_TICKS;
    tune_on = 1;
    irq_back(state);
    return 0;
}

void *tune_tick(void)
{
    uint8_t page;

    if (!tune_on)
        return 0;
    if (!ticks_left) {
        silence();
        return 0;
    }
    --ticks_left;
    page = data_map();
    drums();
    voice(1);
    voice(2);
    data_back(page);
    send();
    return (void *)1;
}

void *tune_stop(void)
{
    uint8_t state = irq_off();

    if (tune_on)
        silence();
    irq_back(state);
    return 0;
}
