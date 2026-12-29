#include <string.h>
#ifndef HOST
#include <arch/zxn.h>
#endif
#include "picture.h"

/* The second half of a picture: the polygons on the screen of all that is in view. */

#define PLATE_NEAR 11000        /* depths of its middle: farther than this, an island has no woods, */
#define COVER_NEAR 7000
#define RUNWAY_NEAR 19856       /* no runway, */
#define MARKS_NEAR 5000         /* and no marks on it */
#define DECK_NEAR 2600
#define BUSY 7                  /* things in view */

#define ship_look look.ship_look
#define eye_head look.eye_head
#define eye_height look.eye_height
#define tilted look.tilted

int16_t thing_m[9], own_m[9], way_m[9];
int16_t near_z;
uint8_t *list_end;

/* What is drawn now: copies at fixed places. */
node_t node;
const model_t *node_model;
uint16_t node_radius;

#ifdef HOST
#define MODEL(n) (models + (n))
#else
/* Their addresses: a product by the length of one costs more. */
#define M1(n) 0x4000 + TABLE_MODELS + (n) * sizeof(model_t)
#define M4(n) M1(n), M1(n + 1), M1(n + 2), M1(n + 3)
static const uint16_t model_at[MODELS + 2] = { M4(0), M4(4), M4(8), M4(12), M4(16), M4(20), M4(24) };
#define MODEL(n) ((const model_t *)model_at[n])
#endif

static void model_set(uint8_t model)
{
    node_model = MODEL(model);
    node_radius = node_model->radius;
}

uint8_t busy;                   /* there is much in view: things have less detail */
/* near_least: how near a part of the thing can be when it is in view, units. */
static void near_set(int16_t near_least)
{
    near_z = (near_least << node.scale) >> zoom;
}

static void faces_draw(const uint8_t *at)
{
    face_shown = 0;
    face_at = at;
    faces_make();
}

/* The model that model_set has set. */
static void model_draw(void)
{
    static uint8_t i, front;
    const model_t *m = node_model;
    const part_t *p;

    face_most = 255;
    if (m == models + M_WALRUS && node.depth > (int16_t)(node_radius << 4)) {
        model_points(m->plain_count);   /* its tracks are too small to see */
        faces_draw(m->part->faces);
        return;
    }
    if (m->parts == 1) {
        i = m->count;
        if (node.depth > (int16_t)(busy ? 2 * node_radius : 12 * node_radius)) {
            i = m->plain_count;
            face_most = m->plain_faces;
        }
        model_points(i);
        faces_draw(m->part->faces);
        return;
    }
    model_points(m->count);
    /* The parts behind the body in the opposite order, the body, then the others. */
    front = 0;
    for (i = m->parts - 1; i; --i) {
        p = m->part + i;
        if (part_near(p->corner))
            front |= 1 << i;
        else
            faces_draw(p->faces);
    }
    faces_draw(m->part->faces);
    for (i = 1, p = m->part + 1; i != m->parts; ++i, ++p)
        if (front & (1 << i))
            faces_draw(p->faces);
}

/* What lies on the ground or on a deck `below` the eye. No part of it can be in view and much nearer than that. */
static void ground_draw(uint8_t model, int16_t below, uint8_t most)
{
    const model_t *m = MODEL(model);

    below = tilted ? below - (below >> 3) : 5 * below;
    near_set(below < NEAR_Z ? NEAR_Z : below);
    model_set(model);
    model_points(most == 255 ? m->count : m->plain_count);
    face_most = most;
    face_shown = 1;
    face_at = m->part->faces;
    faces_make();
}

/* The lines of the original that show how much of a building is there. b is how much, from 1. */
static uint8_t frame_length(uint8_t model, uint8_t b)
{
    switch (model) {
    case M_CENTRE:
    case M_RESOURCE: return b + (b >> 1);
    case M_DEFENCE: return 2 * b - (b >> 2);
    }
    return b + (b >> 2);
}

static void frame_draw(uint8_t most)
{
    const model_t *m = node_model;

    model_points(m->frame_count);
    face_most = most;
    face_at = m->frame;
    faces_make();
}

static uint8_t turned;          /* thing_m and the sun are those of a thing with only the heading turned_head */
static uint16_t turned_head;

/* How the axes of a thing with only a heading lie in the view. */
static void turn_level(uint16_t head)
{
    if (turned && turned_head == head)
        return;
    turned = 1;
    turned_head = head;
    turn_make(own_m, head, 0, 0);
    if (!head)
        memcpy(thing_m, eye_m, sizeof thing_m);
    else if (!tilted)
        turn_make(thing_m, eye_head - head, 0, 0);
    else
        eye_times_head();
    if (node.model == M_SHOT)   /* its colour is plain */
        turned = 0;
    else
        light_make();
}

/* The same with node_pitch and node_roll. `rough`: it is not large on the screen. */
static void turn_flier(uint8_t rough)
{
    if (!(node_pitch | node_roll)) {
        turn_level(node_head);
        return;
    }
    turned = 0;
    if (rough) {
        turn_rough();
        eye_times_rough();
    } else {
        turn_make(own_m, node_head, node_pitch, node_roll);
        eye_times();
    }
    if (node.model != M_SHOT)
        light_make();
}

static uint16_t square_least;   /* from this depth on, a thing is only some pixels wide */

static void square_put(void)
{
    static uint8_t size;
    static int16_t x, y, z;
    const actor_t *a = node.actor;
    uint8_t *to = list_end;

    z = node.at[2] >> zoom;
    size = (uint16_t)node.depth < square_least + (square_least >> 1) && a->type != M_SHOT && a->type != M_FRAGMENT ? 3 : 2;
    x = MIDDLE_X - 1 + (int16_t)(((int32_t)node.at[0] << 8) / z);
    y = MIDDLE_Y - 1 + (int16_t)(((int32_t)node.at[1] << 8) / z);
    if (x < LEFT || x > RIGHT + 1 - size || y < TOP || y > BOTTOM + 1 - size)
        return;
    to[0] = ITEM_SQUARE;
    if (a->type == M_SHOT)
        to[1] = C_SHOT;
    else if (a->type == M_FRAGMENT)
        to[1] = C_FIRE + ((pass_count + (uint8_t)(a->head_b >> 8)) & 3);
    else
        to[1] = C_BODY + 5 + a->tint;
    to[2] = (uint8_t)x;
    to[3] = (uint8_t)y;
    to[4] = size;
    list_end += 5;
}

/* The deck under the camera of the ship is the same picture as long as the camera looks to the same side. */
#define DECK_MOST 120
static uint8_t deck_list[DECK_MOST];
static uint8_t deck_length;             /* 0: there is none */
static uint8_t deck_zoom;
static uint16_t deck_look;

static void deck_draw(void)
{
    uint8_t *start = list_end;
    uint16_t length;

    if (deck_length && deck_look == ship_look && deck_zoom == zoom) {
        if (deck_list[1] == C_DECK_UP)
            look.deck_at = start - WORK;
        memcpy(list_end, deck_list, deck_length);
        list_end += deck_length;
        return;
    }
    tint = 0;
    turn_level(eye_head - ship_look);
    ground_draw(M_DECK, 72, 255);
    ground_draw(M_DECK_MARKS, 72, 255);
    length = list_end - start;
    if (length && start[1] == C_DECK_UP) {
        look.deck_at = start - WORK;
        look.deck_new = 1;
    }
    deck_length = 0;
    if (length && length <= DECK_MOST) {
        deck_length = length;
        deck_look = ship_look;
        deck_zoom = zoom;
        memcpy(deck_list, start, length);
    }
}

static void node_draw(void)
{
    static uint8_t complete, rough;
    const actor_t *a = node.actor;
    uint8_t model = node.model;

    if (list_end > WORK + LIST_END - 700)
        return;
    tint = 0;
    near_set(NEAR_Z);
    model_set(model);
    if (model == M_MOUNTAIN || (model >= M_CENTRE && model <= M_FACTORY)) {
        turn_level(0);
        if (model == M_MOUNTAIN) {
            model_draw();
            return;
        }
        complete = model == M_CENTRE ? island[1] : island[2];
        if (complete & 0x80)
            model_draw();
        if (!(complete & 0x80))
            frame_draw(frame_length(model, (complete & 15) + 1));
        else if (model == M_RESOURCE)
            frame_draw(26);
        return;
    }
    if (model == M_HULL && eye.ship && !a->tint) {
        deck_draw();
        return;
    }
    tint = a->tint;
    if (model == M_HULL || model == M_TOWER) {
        node_angles(a);
        turn_level(node_head);
        model_draw();
        tint = 0;
        if (model == M_HULL && !busy && eye_height > 96 && node.depth < DECK_NEAR)
            ground_draw(M_DECK_MARKS, eye_height - 96, 255);
        return;
    }
    square_least = node_radius << 7;    /* there it is 4 pixels wide */
    if (busy)
        square_least -= square_least >> 2;
    if ((uint16_t)node.depth >= square_least) {
        square_put();
        return;
    }
    if (model == M_FRAGMENT) {          /* fire that flickers */
        tint_plain = (pass_count + (uint8_t)(a->head_b >> 8)) & 3;
        if (piece_put()) {
            tint_plain = 0;
            return;
        }
    }
    node_angles(a);
    rough = node.depth > (int16_t)(node_radius << 3);      /* 64 pixels wide */
    turn_flier(rough);
    if ((model == M_MANTA || model == M_MANTA_2) && node.depth > (int16_t)(node_radius << (busy ? 2 : 4)))
        model_set(M_MANTA_FAR);            /* 32 pixels wide, or 128 when there is much in view */
    model_draw();
    tint_plain = 0;
}

/* The flat things: the island, its grass and its runway. They are below all others. */
static const uint8_t *item_next(const uint8_t *item)
{
    uint8_t n = *item & 15;

    item += *item & ITEM_SMALL ? 4 + 2 * n : 2 + 4 * n;
    return *item ? item : list_first;
}

static void plate_draw(void)
{
    static int16_t end, depth;
    uint8_t runway = island[3];

    tint = 0;
    memcpy(&node, &look.plate, sizeof node);
    node.model = M_PLATE;
    turn_level(0);
    depth = node.depth;
    ground_draw(M_PLATE, eye_height, depth > PLATE_NEAR ? models[M_PLATE].plain_faces : 255);
    /* Its beach and its grass hide much of the sea, and the grass most of the beach. */
    look.covers = depth < COVER_NEAR && list_end != list_first && list_first[1] == C_BEACH && item_next(list_first)[1] == C_GRASS;
    if (!(island[1] & 0x20) || runway & 0x40 || depth > RUNWAY_NEAR)
        return;
    /* It grows from the west, in eighths. */
    end = runway & 0x80 ? 2455 : -2455 + 614 * ((runway >> 1) & 7);
    runway_end[0] = (uint8_t)end;
    runway_end[1] = (uint16_t)end >> 8;
    ground_draw(M_RUNWAY, eye_height, 255);
    if (runway & 0x80 && depth < MARKS_NEAR)
        ground_draw(M_RUNWAY_MARKS, eye_height, 255);
}

void *scene_make(void)
{
    static uint8_t i;

    list_end = list_first;
    turned = rough_set = 0;
    look.covers = 0;
    look.deck_at = 0;
    busy = look.node_count > BUSY;
    if (look.plate_seen)
        plate_draw();
    for (i = 0; i != look.node_count; ++i) {
        memcpy(&node, look.nodes + look.order[i], sizeof node);
        node_draw();
    }
    *list_end = 0;
    return 0;
}

#define TITLE_DEPTH 2560
#define TITLE_LOW 302           /* the carrier's middle is so far below the eye */

void *title_make(void)
{
    zoom = 0;
    look.covers = 0;
    tint = 0;
    tilted = 0;
    eye_head = 0;
    eye_height = TITLE_LOW + 48;
    list_end = list_first;
    turn_make(eye_m, 0, 0, 0);
    node.model = M_HULL;
    node.scale = 2;
    node.depth = TITLE_DEPTH;
    node.at[0] = 0;
    node.at[1] = TITLE_LOW << 2;
    node.at[2] = TITLE_DEPTH << 2;
    turned = 0;
    turn_level(view_angle);
    near_set(NEAR_Z);
    tint_plain = (uint8_t)(1 - C_GLASS);        /* the windows in the Spectrum's blue */
    model_set(M_HULL);
    model_draw();
    model_set(M_TOWER);
    model_draw();
    tint_plain = 0;
    *list_end = 0;
    return 0;
}
