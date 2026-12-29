#ifndef HOST                    /* bank keep has its own copy of these: place.asm */
#define scale keep_scale
#define along keep_along
#define sine16 keep_sine16
#define turn_make keep_turn_make
#endif
#include <string.h>
#include "picture.h"

/* The first half of a picture: where the eye is, what is in view, and in what order it is drawn. */

#define ship_look look.ship_look
#define eye_head look.eye_head
#define eye_height look.eye_height
#define tilted look.tilted
#define from_ship_x look.from_ship_x
#define from_ship_z look.from_ship_z
#define nodes look.nodes
#define node_count look.node_count

/* Between a and b, at this time of the pass. */
static uint16_t angle(uint16_t a, uint16_t b)
{
    return a + along(b - a);
}

#define BEHIND_SHIP 222         /* the camera of the carrier is so far behind its middle */

/* Places on an island, from its middle, and half the size of what stands there. */
#define LAND_AT 1403
#define MOUNTAIN_HALF 720
#define HOUSE_HALF 200

int16_t behind_x, behind_z;      /* the middle of the player's carrier from its camera, in the axes of the world */

#define MOST_BOXES 7
box_t boxes[MOST_BOXES];
int16_t box_keys[MOST_BOXES];           /* of the picture: for each ship its nearer box and the other, then the land */
uint8_t box_count;
uint8_t ship_boxes;                     /* a bit for each of the first ones */
static uint8_t is_high;                 /* the eye is higher than the decks */
static const actor_t *land;             /* the island */
static uint8_t land_count;
static uint8_t land_models[3];

static void node_put(int16_t key, uint8_t model, const actor_t *a)
{
    node_t *n = nodes + node_count;

    n->key = key;
    n->model = model;
    n->actor = a;
    order_put(key);
}

static const size_box_t hull_size = { -318, 318, -769, 769, 0, 95, 1 };
static const size_box_t bridge_size = { -159, 159, -577, -192, 95, 192, 0 };
static const size_box_t mountain_size = { -MOUNTAIN_HALF, MOUNTAIN_HALF, -MOUNTAIN_HALF, MOUNTAIN_HALF, -9999, 720, 0 };
#define HOUSE(height) { -HOUSE_HALF, HOUSE_HALF, -HOUSE_HALF, HOUSE_HALF, -9999, height, 0 }
static const size_box_t house_sizes[4] = { HOUSE(180), HOUSE(90), HOUSE(240), HOUSE(60) };     /* from M_CENTRE on */

static void box_put(const actor_t *a, int16_t x, int16_t z, const size_box_t *size)
{
    box_t *b = boxes + box_count++;

    b->x = a->b[0] + x;
    b->z = a->b[2] + z;
    b->s = 0;
    b->c = 16384;
    b->ready = b->mate = 0;
    memcpy(&b->size, size, sizeof *size);
}

static uint8_t is_own(const actor_t *a)
{
    return eye.ship && !a->tint;
}

static void ship_boxes_put(const actor_t *a)
{
    static uint8_t k, hull;
    box_t *b;

    for (k = 0; k != 2; ++k) {          /* the hull, what is behind the tower, the tower, what is before it */
        hull = k ^ is_high;
        if (k && is_high && is_own(a))
            return;
        b = boxes + box_count;
        box_put(a, 0, 0, hull ? &hull_size : &bridge_size);
        b->s = sine16(a->head_b);
        b->c = sine16(a->head_b + 16384);
        b->mate = !k && !(is_high && is_own(a));
    }
}

static int16_t *key_to;

static void ship_put(const ready_t *r)
{
    const actor_t *a = r->actor;
    node_t *n = nodes + node_count;
    int16_t key;
    uint8_t seen = place_make();

    key = n->key;
    *key_to++ = key + 3;
    if (!is_high || !is_own(a))
        *key_to++ = key;
    if (!seen)
        return;
    memcpy(n + 1, n, sizeof *n);
    node_put(is_high ? key + 3 : key, M_HULL, a);
    if (!is_own(a))
        node_put(is_high ? key : key + 3, M_TOWER, a);
}


/* What stands on the island: its box. */
static void land_box(uint8_t model)
{
    static int16_t x, z;

    if (model == M_CENTRE) {
        if (island[1] & 0x40)
            return;
        x = -LAND_AT;
        z = LAND_AT;
    } else if (model == M_MOUNTAIN)
        x = z = -LAND_AT;
    else {
        if (island[2] & 0x40)
            return;
        x = LAND_AT;
        z = 0;
    }
    box_put(land, x, z, model == M_MOUNTAIN ? &mountain_size : house_sizes + (model - M_CENTRE));
    land_models[land_count++] = model;
}

/* After view_keep: the boxes, and on which side of them each small thing is. */
void *pass_make(void)
{
    static uint8_t i;
    static uint16_t head;
    const actor_t *a;
    ready_t *r;

    is_high = eye.height_b >= 96;
    behind_x = behind_z = 0;
    if (eye.ship) {
        head = eye.head_b;
        behind_x = scale(BEHIND_SHIP, sine16(head));
        behind_z = scale(BEHIND_SHIP, sine16(head + 16384));
    }
    box_count = land_count = 0;
    land = 0;
    for (r = readies, i = eye.ready_count; i; --i, ++r)
        if (!r->actor->type)
            land = r->actor;
        else if (r->actor->type == 1)
            ship_boxes_put(r->actor);
    ship_boxes = (1 << box_count) - 1;
    if (land)
        for (a = actors, i = 0; i != THINGS; ++i, ++a)
            if (a->on && a->type >= 2 && a->type < 7 && box_count != MOST_BOXES)
                land_box(a->type);
    for (r = readies, i = eye.ready_count; i; --i, ++r) {
        if (r->actor->type > 7)
            sides_find(r);
    }
    return 0;
}

void *place_all(void)
{
    static uint8_t i;
    static uint16_t pitch, roll;
    static int16_t y, z, horizon;
    static uint8_t model;

    zoom = U8(0xB755) == 10 ? U8(0xB8FF) & 3 : 0;
    ship_look = angle(eye.look_a, eye.look_b);
    eye_head = angle(eye.head_a, eye.head_b) + ship_look;
    pitch = roll = 0;
    if (eye.flies) {
        pitch = angle((uint16_t)eye.pitch_a << 8, (uint16_t)eye.pitch_b << 8);
        roll = angle((uint16_t)eye.roll_a << 8, (uint16_t)eye.roll_b << 8);
    }
    tilted = (pitch | roll) != 0;
    eye_height = eye.height_a + along(eye.height_b - eye.height_a);
    from_ship_x = from_ship_z = 0;
    if (eye.ship) {
        from_ship_x = -scale(BEHIND_SHIP << 6, sine16(ship_look));
        from_ship_z = scale(BEHIND_SHIP << 6, sine16(ship_look + 16384));
    }
    turn_make(eye_m, eye_head, pitch, roll);

    /* The horizon is where the sea is 15000 away, by the original's measure half as low as it is. */
    horizon = 0;
    if (eye.flies) {
        y = scale(eye_height >> 1, sine16(pitch + 16384)) - scale(15000, sine16(pitch));
        z = scale(15000, sine16(pitch + 16384)) + scale(eye_height >> 1, sine16(pitch));
        if (z < 4000)
            horizon = y < 0 ? -200 : 200;
        else {
            horizon = (int16_t)(((int32_t)y << 8) / z);
            if (horizon > 200)
                horizon = 200;
            if (horizon < -200)
                horizon = -200;
        }
    }
    if (eye.moved) {
        eye.moved = 0;
        eye.way_a = eye.way_b;
        eye.way_b += scale(eye.move_x, sine16(eye_head)) + scale(eye.move_z, sine16(eye_head + 16384));
    }
    eye.sky_roll = roll;
    eye.sky_pitch = pitch;
    eye.sky_head = eye_head;
    eye.sky_horizon = horizon;
    eye.sky_height = eye_height;
    eye.sky_zoom = zoom;

    node_count = look.plate_seen = 0;
    key_to = box_keys;
    for (place_ready = readies, i = eye.ready_count; i; --i, ++place_ready) {
        model = place_ready->actor->type;
        if (model > 1)
            continue;
        if (!model) {
            place_node = &look.plate;
            look.plate_seen = place_make();
            look.plate.depth = look.plate.key;
        } else {
            place_node = nodes + node_count;
            ship_put(place_ready);
        }
    }
    if (look.plate_seen) {      /* when the island is not in view, nothing on it is */
        for (i = 0; i != 3; ++i) {
            land_x[i] = scale(LAND_AT << 2, eye_m[3 * i]);
            land_z[i] = scale(LAND_AT << 2, eye_m[3 * i + 2]);
        }
        for (i = 0; i != land_count; ++i) {
            place_node = nodes + node_count;
            model = land_models[i];
            land_round = models[model].radius;
            if (land_make(model == M_MOUNTAIN ? 2 : model == M_CENTRE))
                node_put(place_node->key, model, land);
            *key_to++ = place_node->key;
        }
    }
    place_node = nodes + node_count;
    smalls_put();
    return 0;
}
