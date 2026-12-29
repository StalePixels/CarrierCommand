/* How things move, steer and aim. */
#include "rules/objects_in.h"

int16_t speed_x, speed_y, fall;

#define SEA_LEVEL 60                    /* the lowest height in step() */
#define CEILING 2000

void velocity(const thing_t *t)
{
    static int8_t sine, cosine, level, dive;

    sines(t->heading, &sine, &cosine);
    HEAD_SINES = (uint8_t)sine | (uint16_t)(uint8_t)cosine << 8;
    level = t->speed;
    fall = 0;
    if (t->flags & FLIES) {
        static int8_t rate;

        rate = level;
        sines_byte(t->pitch, &dive, &level);
        PITCH_SINES = (uint8_t)dive | (uint16_t)(uint8_t)level << 8;
        fall = product(dive, rate);
        level = product(level, rate);
    }
    speed_x = product(sine, level);
    speed_y = product(cosine, level);
}

static void move_place(place_t *p, int16_t by)
{
    static uint16_t low;

    low = p->low + (uint8_t)by;
    p->low = (uint8_t)low;
    p->high += (by >> 8) + (low >> 8);
}

void move_level(thing_t *t)
{
    move_place(&t->x, speed_x);
    move_place(&t->y, speed_y);
}

uint8_t step_free(thing_t *t)
{
    velocity(t);
    move_level(t);
    t->height -= fall;
    return t->height < 0;
}

/* A Manta touches the ground. 0: it is destroyed, or its height is not limited. */
static uint8_t touch_down(thing_t *t)
{
    static uint8_t limit, before;

    if (t->state == 6) {
        destroy(t);
        return 0;
    }
    limit = (uint8_t)(144 - t->speed) >> 2;
    if (limit < (uint8_t)t->pitch) {
        destroy(t);
        return 0;
    }
    before = t->health;
    limit = ((uint8_t)t->pitch >> 2) + 1;
    t->pitch = -1;
    limit *= ((uint8_t)t->speed >> 4 & 7) + 1;
    t->health = before - limit;
    if (before < limit) {
        destroy(t);
        return 0;
    }
    if (ADDRESS(t) == LIVE)
        SOUND_SCRAPE = 17;
    return 1;
}

/* The heights are compared without a sign. So a dive from less than `fall` goes on under the ground,
 * and no climb from there is allowed: a fault of the original. */
void step_straight(thing_t *t)
{
    static uint16_t height;

    velocity(t);
    move_level(t);
    height = t->height - fall;
    if (fall < 0) {
        if (height > CEILING)
            return;
    } else {
        if (!fall)
            return;
        if (height <= SEA_LEVEL) {
            if (t->type == MANTA || t->type == ENEMY_MANTA) {
                if (t->state == 6 || (t->side & AUTOPILOT) == 0 || (t->group & 0x80) == 0) {
                    if (!touch_down(t))
                        return;
                    height = SEA_LEVEL;
                }
            } else
                height = SEA_LEVEL;
        }
    }
    t->height = height;
}

void step(thing_t *t)
{
    t->heading += (int16_t)(int8_t)-t->turn << 5;           /* a turn of -128 is one of 128: a fault */
    step_straight(t);
}

/* A thing that flies straight does not correct an error of up to 19 to the left: a fault of the original. */
void steer(thing_t *t, uint8_t angle)
{
    static int8_t error, way, change, turn;
    static uint8_t size;

    error = (int8_t)(angle - HEAD(t));
    way = sign(error);
    size = size8(error);
    turn = t->turn;
    change = -2 * way;
    if (size < 20 && (way < 0) != (turn < 0)) {
        if (size8(turn) == size)
            return;
        change = sign(turn);
        if (size8(turn) > size)
            change = -change;
    }
    turn += change;
    if (size8(turn) < 17 || (change < 0) != (turn < 0))
        t->turn = turn;
}

void climb(thing_t *t, int16_t height)
{
    static int16_t error;
    static int8_t change, pitch;

    change = (uint16_t)t->height < (uint16_t)height ? -1 : 1;
    error = t->height - height;
    if (error < 0)
        error = -error;
    pitch = t->pitch;
    if ((uint16_t)error < 10) {
        t->pitch = pitch - sign(pitch);
        return;
    }
    pitch += change;
    if (!pitch || (pitch < 0) != (change < 0) || size8(pitch) < 5)
        t->pitch = pitch;
}

void steer_of(turn_t *turn)
{
    steer(turn->t, (uint8_t)turn->to);
}

void climb_of(turn_t *turn)
{
    climb(turn->t, turn->to);
}

uint8_t target_lost(const thing_t *t)
{
    thing_t *target = TARGET(t);

    if (!(target->flags & ALIVE))
        return 1;
    other = target;
    return target->type != t->target_type;
}

/* The original subtracts with a borrow that is left from the sum before, so a distance can be one too small.
 * `borrow` is that of the caller's last sum. */
static uint16_t apart(uint16_t a, uint16_t b, uint8_t *borrow)
{
    static uint16_t d;

    d = a - b - *borrow;
    *borrow = *borrow ? a <= b : a < b;
    return (int16_t)d < 0 ? -d : d;
}

uint8_t aim_pitch(const thing_t *t, const thing_t *target, uint8_t borrow)
{
    static const uint8_t aim_height[4] = { 80, 80, 150, 50 };   /* of the command centre and the buildings */
    static uint8_t carry;
    static uint16_t across, along, height;

    carry = borrow;
    across = apart((uint16_t)t->x.high << 8 | t->x.low, (uint16_t)target->x.high << 8 | target->x.low, &carry);
    along = apart((uint16_t)t->y.high << 8 | t->y.low, (uint16_t)target->y.high << 8 | target->y.low, &carry);
    if (across < along)
        across = along + (across >> 1);
    else
        across += along >> 1;
    height = target->height;
    carry = target->type < CENTRE;
    if (target->type >= CENTRE && target->type < DEBRIS) {
        height += aim_height[(target->type - CENTRE) & 3];
        carry = height < (uint16_t)target->height;
    }
    return angle_of((int16_t)(t->height - height - carry), (int16_t)across);
}

int8_t accelerate_fall(int8_t speed)
{
    static int8_t next;

    next = speed - 10;
    return size8(next) < 118 ? next : speed;
}

uint8_t aim_pitch_of(aim_t *aim)
{
    return aim_pitch(aim->t, aim->target, aim->borrow);
}
