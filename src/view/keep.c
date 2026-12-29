#include <string.h>
#include "picture.h"

/* After a pass of the rules: where everything is from the eye, beside where it was after the pass before.
 * A picture between the two passes moves each thing and the eye by the part of the pass that has gone. */

#define JUMP 2048               /* units. A thing that is farther from its last place is another one */
#define LOOK_JUMP 0x1800        /* of the turn: the camera of a dock looks to another side at once */
#define VIEWED U16(0xB8F9)
#define GROUP U8(0xB753)

#ifdef HOST
actor_t actors[THINGS];
ready_t readies[THINGS];
eye_t eye;
#endif

static thing_t was;             /* the thing that has the eye */
static uint16_t was_viewed;
static uint8_t was_group;
static place_t was_x[THINGS], was_y[THINGS];
static int16_t was_height[THINGS];
static uint8_t was_type[THINGS];
static int16_t move[3];         /* of the eye */

/* a - b, when it fits in 16 bits. Otherwise fits = 0. */
static uint8_t fits;

static int16_t apart(const place_t *a, const place_t *b)
{
    int16_t high = a->high - b->high;
    uint8_t low = a->low - b->low;

    if (a->low < b->low)
        --high;
    if (high < -128 || high > 127)
        fits = 0;
    return (int16_t)((uint16_t)high << 8 | low);
}

static uint8_t is_far(int16_t v)
{
    return v > JUMP || v < -JUMP;
}

/* The same for both ends: nothing moves in the pass to come. */
static void eye_keep(void)
{
    static uint8_t fresh;
    static uint16_t side;
    static int16_t d;
    const thing_t *t = (const thing_t *)AT(VIEWED);

    fresh = view_fresh || VIEWED != was_viewed || GROUP != was_group || t->type != was.type;
    fits = 1;
    move[0] = apart(&t->x, &was.x);
    move[2] = apart(&t->y, &was.y);
    move[1] = was.height - t->height;
    if (!fits || is_far(move[0]) || is_far(move[2]))
        fresh = 1;
    if (fresh)
        move[0] = move[1] = move[2] = 0;
    eye.ship = t->type == 1;
    side = 0;
    if (eye.ship && GROUP != 1)
        side = GROUP == 2 ? U16(0xBB4F) : U16(0xB904);
    d = side - eye.look_b;
    eye.look_a = fresh || d > LOOK_JUMP || d < -LOOK_JUMP ? side : eye.look_b;
    eye.look_b = side;
    eye.head_a = fresh ? t->heading : was.heading;
    eye.head_b = t->heading;
    eye.pitch_a = fresh ? t->pitch : was.pitch;
    eye.pitch_b = t->pitch;
    eye.roll_a = fresh ? t->turn : was.turn;
    eye.roll_b = t->turn;
    eye.flies = t->flags & 8;
    eye.height_b = t->height + (eye.ship ? 120 : 0);
    eye.height_a = eye.height_b + move[1];
    if (!eye.moved)             /* there was no picture since the last pass */
        eye.move_x = eye.move_z = 0;
    eye.move_x += move[0];
    eye.move_z += move[2];
    eye.moved = 1;
    memcpy(&was, t, sizeof was);
    was_viewed = VIEWED;
    was_group = GROUP;
    view_fresh = 0;
}

/* The high bytes of the distances, squared and added, as the original has it. 255: far. */
static uint8_t range_of(int16_t x, int16_t z)
{
    int8_t a = x >> 8, b = z >> 8;
    uint16_t r = (uint16_t)((int16_t)a * a) + (uint16_t)((int16_t)b * b);

    return r >= 0x3FC0 ? 255 : r >> 6;
}

/* The gate opens below `in` and closes above `out`. */
static uint8_t gate(uint8_t on, uint8_t range, uint8_t in, uint8_t out)
{
    return on ? range <= out : range < in;
}

/* Whose is it? */
static uint8_t tint_of(const thing_t *t)
{
    switch (t->type) {
    case 1:
    case 20:
        return t->side & 1 ? ENEMY : 0;
    case 11:
        return ENEMY;
    case 15:
        return island[0] & 1 ? 0 : ENEMY;
    }
    return 0;
}

void *keep_make(void)
{
    static uint8_t i, k, moved, range;
    static int16_t d;
    const thing_t *t = THING(0);
    actor_t *a = actors;
    ready_t *r = readies;

    ++pass_count;
    memcpy(island, AT(U16(0xB95A) + 2), 4);
    eye_keep();
    for (i = 0; i != THINGS; ++i, ++t, ++a) {
        if ((t->flags & 3) != 1 || (t->type >= 2 && t->type < 7) || VIEWED == THINGS_AT + 32 * i) {
            if (t->type != 1 || (t->flags & 3) != 1) {
                a->on = (t->flags & 3) == 1 && t->type >= 2 && t->type < 7;
                a->type = t->type;
                was_type[i] = 255;
                continue;
            }
        }
        fits = 1;
        a->b[0] = apart(&t->x, &was.x);
        a->b[2] = apart(&t->y, &was.y);
        a->b[1] = eye.height_b - t->height;
        range = fits ? range_of(a->b[0], a->b[2]) : 255;
        if (!t->type)
            a->on = gate(a->on, range, 0xBE, 0xC1);
        else if (t->type == 1)
            a->on = gate(a->on, range, 0x93, 0x96);
        else
            a->on = gate(a->on, range, 0x2D, 0x2F);
        moved = 0;
        if (a->on) {
            /* From where it was, seen from where the eye was. A new thing has always been where it is. */
            if (was_type[i] == t->type) {
                fits = 1;
                a->a[0] = apart(&t->x, &was_x[i]);
                a->a[2] = apart(&t->y, &was_y[i]);
                a->a[1] = was_height[i] - t->height;
                moved = fits && !is_far(a->a[0]) && !is_far(a->a[2]);
            }
            for (k = 0; k != 3; ++k) {
                d = a->b[k] + move[k];
                a->a[k] = moved ? d - a->a[k] : d;
            }
            if (moved) {
                a->head_a = a->head_b;
                a->pitch_a = a->pitch_b;
                a->roll_a = a->roll_b;
            }
            a->flies = t->flags & 8 && t->type > 7;
            a->tint = tint_of(t);
        }
        a->type = t->type;
        a->head_b = t->heading;
        a->pitch_b = t->pitch;
        a->roll_b = t->turn;
        if (!moved) {
            a->head_a = a->head_b;
            a->pitch_a = a->pitch_b;
            a->roll_a = a->roll_b;
        }
        if (a->on) {
            r->actor = a;
            r->round = models[t->type].radius;
            ready_make(r++);
        }
        was_type[i] = t->type;
        was_x[i] = t->x;
        was_y[i] = t->y;
        was_height[i] = t->height;
    }
    eye.ready_count = r - readies;
    return 0;
}
