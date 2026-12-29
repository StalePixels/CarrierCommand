/* Inside the view. Bank `keep` has the start, and finds what is in view and in what order. Bank `view` keeps the places of
 * each pass, and makes the list of polygons. Page `fill` draws the sky, the sea and the list. */
#ifndef PICTURE_H
#define PICTURE_H

#include <stdint.h>
#include "game/state.h"
#include "view.h"

/* --- memory --------------------------------------------------------------------------------- */

/* While the banks work: page TABLES at 0x4000 with the models and the reciprocals, page WORK at
 * 0x6000 with what it hands to page `fill`, which has WORK at 0xE000. */
#ifdef HOST
extern uint8_t table_page[8192], work_page[8192];
#define TABLES table_page
#define WORK work_page
#else
#define TABLES ((uint8_t *)0x4000)
#define WORK ((uint8_t *)0x6000)
#endif

/* In page TABLES: 65536 * 512 / (512 + n) for n from 0 to 511, low bytes and then high ones. */
#define OVERS 0x1C00
#define TABLES_END 0x0F38       /* of the models' own bytes. After them: */
#define TABLE_READY 0x0F38
#define TABLE_NEARER 0x1100     /* a page: 512 * d / (512 + d) for d from 0 to 127, then from -128 */
#define TABLE_MODELS 0x1200     /* start.c has a test of all these lengths */
#define TABLE_ACTORS 0x1600
#define TABLE_EYE 0x1840
#define TABLE_SINES 0x19C0      /* points.asm knows it too */

/* In page WORK, each on a page of 256 bytes. */
#define corners WORK                    /* 8 bytes a corner: code, x, y on the screen */
#define deep ((int16_t *)(WORK + 0x100))        /* 8 bytes a corner: x, y, z from the eye */
#define ways ((int16_t *)(WORK + 0x200))        /* 6 bytes for each number of a model: it along x, y, z */
#define back ((back_t *)(WORK + 0x300))
#define tones (WORK + 0x500)            /* the colour at each row from TONE_MIDDLE above the horizon to below it */
#define TONE_MIDDLE 256
#define look (*(look_t *)(WORK + 0x700))        /* points.asm knows the first of it too */
#define list_first (WORK + 0x900)
#define LIST_END 0x1800
#define STRIP_LENGTH 2048        /* after the list, page fill makes one row of the leaning bands there */

#define CODE_LEFT 1
#define CODE_RIGHT 2
#define CODE_ABOVE 4
#define CODE_BELOW 8
#define CODE_NEAR 0x40          /* nearer than the near plane */
#define CODE_CUT 0x80           /* the same, or too far off the screen for the fill */

/* --- the screen ------------------------------------------------------------------------------ */

#define LEFT 32
#define RIGHT 223
#define TOP 16
#define BOTTOM 111
#define ROWS 96
#define MIDDLE_X 128
#define MIDDLE_Y 64
#define NEAR_Z 32               /* units of the world */

/* What is behind the polygons. */
#define MOST_BANDS 40
#define MOST_CRESTS 88
typedef struct {
    uint8_t x, y, length, colour;
} crest_t;
/* The horizon is along a row, or leans. Each row of leaning bands is the row above it moved to the side. When it
 * moves little, all rows are pieces of one strip. When it moves far, a row has few bands. */
enum { BACK_BANDS, BACK_LEVEL, BACK_STRIP };
typedef struct {
    uint8_t kind;               /* BACK_LEVEL and so on */
    uint16_t tone;              /* BACK_LEVEL: the place in tones of the colour of the first row */
    int16_t from;               /* or else: the middle of the bands in the first row, a column of the screen */
    uint8_t from_part;
    int16_t step;               /* what it changes with each row, both with a part of 256 */
    uint8_t step_part;
    int16_t offsets[MOST_BANDS];        /* where each band ends, from there, from left to right */
    const uint8_t *colours;
    uint8_t band_count;         /* offsets */
    uint8_t crest_count;
    crest_t crests[MOST_CRESTS];
    int16_t strip_most;         /* BACK_STRIP: the largest place of the middle in any row, */
    uint16_t strip_length;      /* and how long the strip is */
} back_t;

/* The list of what to draw, in order. The first byte has the number of corners and:
 *   0x40   x and y have 8 bits, and the first corner is again at the end
 *   0x80   a line with two corners of 8 bits
 *   0xC0   a square: x, y, size
 * then the colour, then x and y of each corner. 0 ends it. */
#define ITEM_SMALL 0x40
#define ITEM_LINE 0x80
#define ITEM_SQUARE 0xC0

/* --- models ---------------------------------------------------------------------------------- */

/* A face: its head, the colour, the way that it looks (127 = 1), and 8 * the number of each corner. */
#define FACE_CORNERS 15
#define FACE_PLAIN 0x10         /* the colour as it is. Without it, 0 to 7 is added for the light */
#define FACE_ON 0x20            /* lies on the face before it, and is seen with it */
#define FACE_LINE 0x40          /* two corners */
#define FACE_BOTH 0x80          /* seen from both sides */

#define MOST_PARTS 4
typedef struct {
    uint8_t corner[3];          /* 8 * corners of a face of the body, which looks to this part */
    const uint8_t *faces;
} part_t;

typedef struct {
    const uint8_t *numbers;     /* for x, y, z: how many, then each */
    const uint8_t *far_numbers; /* the same in 8 bits, */
    const uint8_t *points;      /* for each corner: 6 * its number for x, y, z */
    const uint8_t *frame;       /* the lines, when it is not finished */
    uint16_t radius;            /* units of the world */
    uint8_t count;              /* corners */
    uint8_t plain_count;        /* those that a far one has, and its faces. With parts: those of the body */
    uint8_t plain_faces;
    uint8_t frame_count;        /* with those that only the frame has */
    uint8_t size;               /* a number is of 1 / 2^size units, in 8 bits. WIDE: units, in 16 bits */
    uint8_t far_size;           /* of 2^far_size units, for a WIDE one */
    uint8_t parts;
    uint8_t plain_x, plain_z;   /* the first `plain_count` corners need only so many of the numbers for x and for z */
    part_t part[MOST_PARTS];
} model_t;
#define WIDE 255
#define SMALLEST 0              /* the size of numbers of whole units in 8 bits */
#define OPPOSITE 0x80           /* in the place of a number: the one before it, below 0 */

/* The first of them are the types of the original. */
enum { M_PLATE, M_HULL, M_MOUNTAIN, M_CENTRE, M_DEFENCE, M_RESOURCE, M_FACTORY, M_TOWER, M_FRAGMENT, M_DRONE_1,
    M_MANTA, M_MANTA_2, M_WALRUS, M_SHOT, M_DRONE_2, M_TURRET, M_MISSILE, M_BOMB, M_VIRUS, M_POD, M_FIGHTER,
    M_RUNWAY, M_RUNWAY_MARKS, M_DECK_MARKS, M_DECK, M_MANTA_FAR, MODELS };
#ifdef HOST
extern model_t models[MODELS];
#else
#define models ((model_t *)(0x4000 + TABLE_MODELS))
#endif

/* models.c. Each model is a text of bytes. */
#define T_NEAR 0xFD             /* the faces after this are only seen from near */
#define T_PART 0xFE             /* then three points: the plane between the body and this part */
#define T_END 0
typedef struct {
    uint8_t to, a, b, share;    /* point `to` is a + (b - a) * share / 64 */
} more_t;
typedef struct {
    uint16_t record;            /* its place in the original, or 0 */
    const uint8_t *text;
    const more_t *more;         /* points of our own. `to` 0 ends them */
    uint8_t source;             /* SMALL and so on */
} recipe_t;
enum { SMALL, PLATE, HULL, TOWER, MOUNTAIN, CENTRE, BASE };
extern const recipe_t recipes[MODELS];

void models_read(void);         /* start.c */
void nearer_make(void);

/* --- colours (tools/art/palette.py) ----------------------------------------------------------- */

#define C_SKY 16
#define C_SEA 32
#define SEA_TONES 14
#define C_CREST 46
#define C_BEACH 48
#define C_GRASS 50
#define C_WOOD 52
#define C_ASPHALT 56
#define C_MARK 58
#define C_BAR 59
#define C_ROCK 64               /* from here on, 8 shades each */
#define C_PEAK 72
#define C_WALL 80
#define C_ROOF 88
#define C_HULL 96
#define C_DECK 104
#define C_DECK_UP 110           /* as the light has it for all that lies flat */
#define C_BODY 128
#define C_TRIM 136
#define ENEMY 16                /* what an enemy's colour is after the player's */
#define C_FIRE 160
#define C_FLAME 161
#define C_FIN 133
#define C_FIN_2 131
#define C_SHOT 168
#define C_GLASS 170
#define C_DOOR 171
#define C_DARK 172
#define C_WHITE 173
#define C_LAMP 174
#define C_STEEL 175

/* --- between the passes ------------------------------------------------------------------------ */

typedef struct {
    uint8_t on, type, tint, flies;
    int16_t a[3], b[3];         /* from the eye in the axes of the world, y down: before the pass, and after it */
    uint16_t head_a, head_b;
    uint8_t pitch_a, pitch_b, roll_a, roll_b;
} actor_t;
typedef struct {
    uint16_t head_a, head_b;
    uint8_t pitch_a, pitch_b, roll_a, roll_b;
    uint8_t flies;
    uint8_t ship;               /* the camera is on the player's carrier */
    uint16_t look_a, look_b;    /* and looks to a side */
    int16_t height_a, height_b;
    int16_t move_x, move_z;     /* how far it has gone in the pass, when `moved` */
    uint8_t moved;
    uint16_t way_a, way_b;      /* how far it has gone ahead: scene_make adds them up */
    uint8_t island[4];          /* bytes 2 to 5 of the record of the island */
    uint8_t pass_count;
    uint8_t *runway_end;        /* the number of the runway's far end */
    uint16_t sky_roll, sky_pitch, sky_head;     /* what scene_make found out for back_make */
    int16_t sky_horizon, sky_height;
    uint8_t sky_zoom;
    uint8_t ready_count;
} eye_t;
/* What stays the same in all pictures of a pass, for each thing that is not on an island. */
typedef struct {
    const actor_t *actor;
    uint8_t front, behind;      /* a bit for each box of place.c: the thing is before it, or behind it */
    uint8_t scale;              /* all that follows is in 1 / 2^scale units, as large as it can be */
    int16_t round;              /* its radius. Before ready_make: in units */
    int16_t way[6];             /* where it was, and how far it goes in the pass, for x, y and z */
} ready_t;
#ifdef HOST
extern actor_t actors[THINGS];
extern eye_t eye;
#else
#define actors ((actor_t *)(0x4000 + TABLE_ACTORS))
#define eye (*(eye_t *)(0x4000 + TABLE_EYE))
#endif
#ifdef HOST
extern ready_t readies[THINGS];
#else
#define readies ((ready_t *)(0x4000 + TABLE_READY))
#endif
#define island eye.island
#define pass_count eye.pass_count
#define runway_end eye.runway_end

/* --- points.asm, or test/view/twin.c on the computer -------------------------------------------- */

extern int16_t thing_m[9], own_m[9];    /* 16384 is 1 */
extern int16_t way_m[9];        /* what ways_make multiplies with: thing_m, or that in pixels */
extern int16_t thing_at[3];     /* the middle of the thing from the eye, in 1 / 2^scale units */
extern uint8_t scale_by;
extern int16_t near_z;
extern const uint8_t *number_at, *point_at, *face_at;
extern uint8_t point_count, number_size;
extern uint8_t ways_x, ways_z;  /* ways_make: at most so many numbers for x and for z. 255: all */
/* What the light is in the axes of a thing, from own_m: sun = own_m . (LIGHT_X, LIGHT_Y, LIGHT_Z). points.asm knows them too.
 * It comes from lower left behind an eye that looks north. x to the east, y down, z to the north. */
#define LIGHT_X (-57)
#define LIGHT_Y (-95)
#define LIGHT_Z (-61)
void light_make(void);
extern int8_t sun[3];           /* the way to the light in the axes of the thing, 127 = 1 */
extern uint8_t tint, tint_plain;        /* added to the colours of the faces with light, and of the plain ones */
extern uint8_t face_colour, face_most;
extern uint8_t face_shown;      /* the face before is seen. Set it before faces_make: 1 for flat things, whose faces are all FACE_ON */
extern uint8_t *list_end;

int16_t scale(int16_t a, int16_t b) CALLEE;     /* a * b / 16384, to the nearest */
int16_t sine16(uint16_t a) FASTCALL;
/* From sines and cosines of the heading, the pitch and the roll: what turns the world to a view. */
void turn_make(int16_t *m, uint16_t head, uint16_t pitch, uint16_t roll) CALLEE;
int16_t along(int16_t d) FASTCALL;              /* d * view_part / 256, rounded down */
void eye_times(void);           /* thing_m = eye_m * own_m, own_m with rows and columns exchanged */
void eye_times_rough(void);     /* the same with 7 bits, for things of some 40 pixels */
void eye_times_head(void);      /* the same when own_m only has a heading */
extern uint8_t rough_set;       /* 0: eye_m has changed since eye_times_rough */
void turn_rough(void);          /* own_m with 7 bits from these, 256 to a turn */
extern uint8_t rough_head, rough_pitch, rough_roll;
void ready_make(ready_t *r) FASTCALL;           /* scale, round and way, from its actor */
/* Where the middle of place_ready is in the picture: key, scale, at and depth of place_node. 0: no part of it is in view. */
uint8_t place_make(void);
/* The same for what stands on the island, with land_round, its radius in units, and land_x and land_z, the steps from the
 * middle of the island in the view, in 1/4 units. where 0: a step along x. 1: back along x and one along z. 2: both back. */
uint8_t land_make(uint8_t where) FASTCALL;
extern int16_t land_round, land_x[3], land_z[3];
void order_put(int16_t key) FASTCALL;           /* node look.node_count goes to its place in look.order, and there is one more */
void way_scale(int16_t over, uint8_t n) CALLEE; /* way_m = thing_m * over / 16384, the first n */
void points_flat(void);         /* corners of a thing with ways in 1/256 pixels */
void points_middle(void);       /* the same with ways in 1/128 pixels, and along z in 1/64 of 1/512 of the depth */
extern uint8_t codes_any, codes_all;    /* of all corners of the thing: what any has, and what all share */
void ways_make(void);
void points_make(void);
void faces_make(void);
/* back->offsets[i] = edges[i] * over / 128, rounded down, for n edges. */
void band_offsets(const int8_t *edges, int16_t over, uint8_t n) CALLEE;
/* Rows of crests, from the place crest_y, crest_z from the eye on, until they are near the horizon: CREST_ROWS at most. */
#define CREST_ROWS 18           /* and fewer when there is much else to draw */
#define CREST_ROWS_LEAST 8
extern uint8_t crest_rows;
void crests_put(void);
extern int16_t crest_y, crest_z, crest_dy, crest_dz;    /* and the way to the next row */
extern uint16_t crest_row;      /* the number of the row before */
extern uint8_t crest_step, crest_turn, crest_zoom;
extern int16_t crest_horizon, crest_roll_s, crest_roll_c;
int16_t ratio(int16_t v, int16_t z) CALLEE;     /* 256 * v / z, at most 8191. z is 4 or more */

/* Is a part of a thing nearer than its body? The three corners at `at` are clockwise then. No corner of such a thing is
 * behind the eye. */
uint8_t part_near(const uint8_t *at) FASTCALL;
uint8_t cut_near(void);         /* the same when only the near plane cuts it. 0: that is not enough */
void face_cut(void);            /* cut.c: the face with its corners at cut_at and the head cut_head */
extern const uint8_t *cut_at;
extern uint8_t cut_head;

extern const int16_t sine_table[257];           /* bank keep. The start copies it to TABLE_SINES */

/* What bank keep has found out about a picture: the eye, and what is in view. */
typedef struct {
    int16_t key;                /* depth, units of the world. The largest is drawn first */
    uint8_t model;
    uint8_t scale;
    const actor_t *actor;
    int16_t at[3];              /* its middle from the eye, 1 / 2^scale units */
    int16_t depth;              /* at[2] in units of the world, less by the zoom */
} node_t;
#define MOST_NODES 26
/* A box that things can be in front of or behind, in its own axes, where the eye is eye_x, eye_z. All of them are as they
 * are at the end of the pass. */
typedef struct {
    int16_t left, right, aft, fore;
    int16_t low, high;          /* heights */
    uint8_t hollow;             /* what is inside it is hidden */
} size_box_t;
typedef struct {
    int16_t x, z;               /* its middle from the eye, in the axes of the world */
    int16_t s, c;               /* the turn of its axes */
    int16_t eye_x, eye_z;
    size_box_t size;
    uint8_t ready;              /* eye_x and eye_z are there */
    uint8_t mate;               /* 1: the next box is at the same place */
} box_t;
extern box_t boxes[];
extern uint8_t box_count;
extern int16_t behind_x, behind_z;
/* front and behind of a small thing: which boxes hide it, and which it hides. A plane between the two says so. */
void sides_find(ready_t *r) FASTCALL;
/* All things that are not a ship, on an island or an island, from node place_node on: their nodes, in order. box_keys has the
 * keys of the boxes that they are before or behind. */
void smalls_put(void);
#define SMALL_MIDDLE 96         /* a small thing shows when its middle is deeper than this */
#define BOX_REACH 1840          /* no two things that are near each other are farther apart in depth */
extern int16_t box_keys[];
extern uint8_t ship_boxes;
extern const ready_t *place_ready;
extern node_t *place_node;
extern node_t node;             /* what scene.c draws now: a copy at a fixed place */
extern const model_t *node_model;       /* and its model */
extern uint16_t node_radius;
extern uint8_t busy;            /* there is much in view */
void node_angles(const actor_t *a) FASTCALL;    /* these, and the rough ones, at this time of the pass */
extern uint16_t node_head, node_pitch, node_roll;
/* The first `count` corners of the model, with thing_m. When it is far for its size, its middle gives the depth for all of it:
 * the matrix is in pixels then. With less than 37 pixels the corners need no more. With up to 100, points_middle corrects the
 * depth of each corner. */
void model_points(uint8_t count) FASTCALL;
void node_ratios(int16_t z) FASTCALL;           /* the middle of node from that of the picture, pixels, at the depth z */
extern int16_t node_x, node_y;
/* A piece of a machine that comes apart, 33 units wide: a flat diamond that spins, from the place of its middle, in the
 * colour tint_plain after C_FIRE. 0: it is too large. */
uint8_t piece_put(void);
typedef struct {
    int16_t eye_m[9];
    uint8_t zoom;
    uint8_t tilted;             /* the eye has a pitch or a roll */
    int16_t from_ship_x, from_ship_z;   /* what the camera of the ship adds, 1/64 units */
    uint16_t eye_head;
    int16_t eye_height;
    uint16_t ship_look;         /* to which side the camera of the ship looks */
    uint8_t plate_seen;         /* the island is in view */
    uint8_t covers;             /* the first two of the list are the ground of a near island: fill.asm knows this place */
    uint8_t node_count;
    uint8_t order[MOST_NODES];  /* the farthest first */
    node_t plate;
    node_t nodes[MOST_NODES + 1];
    uint8_t deck_new;           /* the deck under the camera of the ship is not the one of the picture before. fill.asm knows */
    uint16_t deck_at;           /* its first item is so far behind WORK, or 0 */
} look_t;
#define eye_m look.eye_m
#define zoom look.zoom

void *start_make(void);         /* bank keep */
void *keep_make(void);          /* bank view */
void *pass_make(void);          /* bank keep, after keep_make */
void *place_all(void);
void *back_start(void);         /* page fill, with the pages of tables too */
void *back_make(void);
void *scene_make(void);
void *title_make(void);
void *fill_start(void);         /* page fill */
void *fill_make(void);
void *fill_over(void);
extern uint8_t fill_first;      /* fill_over changes no row above this one */
extern uint16_t view_angle;

#endif
