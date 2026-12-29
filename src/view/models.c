#include "picture.h"

/* The faces of all things, as numbers of points. The points are the original's: start.c makes them
 * from the player's file, with the original's own numbers. `more` adds points between two of them. */

#define F(n) (n)
#define PLAIN(n) (FACE_PLAIN | (n))
#define ON(n) (FACE_PLAIN | FACE_ON | (n))
#define FLAT(n) (FACE_PLAIN | FACE_BOTH | (n))
#define LINE (FACE_PLAIN | FACE_LINE | FACE_BOTH | 2)
#define LINE_ON (FACE_PLAIN | FACE_LINE | FACE_ON | 2)

static const more_t none[] = { { 0, 0, 0, 0 } };

/* The island. 38 to 41 are its corners, 1 to 4 the edge of the grass, 17 on the corners of two woods. */
static const more_t plate_more[] = { { 1, 38, 40, 3 }, { 2, 39, 41, 3 }, { 3, 40, 38, 3 }, { 4, 41, 39, 3 },
    { 17, 1, 2, 36 }, { 18, 4, 3, 36 }, { 19, 1, 2, 58 }, { 20, 4, 3, 58 },
    { 21, 17, 18, 10 }, { 22, 17, 18, 29 }, { 23, 19, 20, 33 }, { 24, 19, 20, 5 },
    { 26, 1, 4, 22 }, { 27, 2, 3, 22 }, { 28, 26, 27, 14 }, { 29, 26, 27, 25 },
    { 31, 1, 4, 40 }, { 32, 2, 3, 40 }, { 33, 31, 32, 17 }, { 34, 31, 32, 27 }, { 0, 0, 0, 0 } };
static const uint8_t plate[] = { ON(4), C_BEACH, 38, 39, 40, 41, ON(4), C_GRASS, 1, 2, 3, 4,
    T_NEAR, ON(4), C_WOOD, 21, 22, 23, 24, ON(4), C_WOOD, 28, 29, 34, 33, T_END };

/* The strip, which grows, and the square at its start. */
static const uint8_t runway[] = { ON(4), C_ASPHALT, 10, 11, 12, 13, ON(4), C_ASPHALT, 13, 14, 15, 16, T_END };
static const more_t marks_more[] = {
    { 1, 10, 13, 29 }, { 2, 11, 12, 29 }, { 3, 10, 13, 35 }, { 4, 11, 12, 35 },
    { 17, 1, 2, 5 }, { 18, 1, 2, 11 }, { 19, 3, 4, 11 }, { 20, 3, 4, 5 },
    { 21, 1, 2, 21 }, { 22, 1, 2, 27 }, { 23, 3, 4, 27 }, { 24, 3, 4, 21 },
    { 25, 1, 2, 37 }, { 26, 1, 2, 43 }, { 27, 3, 4, 43 }, { 28, 3, 4, 37 },
    { 29, 1, 2, 53 }, { 30, 1, 2, 59 }, { 31, 3, 4, 59 }, { 32, 3, 4, 53 }, { 0, 0, 0, 0 } };
static const uint8_t marks[] = { ON(4), C_MARK, 17, 18, 19, 20, ON(4), C_MARK, 21, 22, 23, 24,
    ON(4), C_MARK, 25, 26, 27, 28, ON(4), C_MARK, 29, 30, 31, 32, T_END };

/* 1 to 4: where the slope changes from earth to rock. */
static const more_t mountain_more[] = { { 1, 10, 14, 27 }, { 2, 11, 15, 27 }, { 3, 12, 16, 27 }, { 4, 13, 17, 27 }, { 0, 0, 0, 0 } };
static const uint8_t mountain[] = {
    F(4), C_ROCK, 10, 11, 2, 1, F(4), C_ROCK, 11, 12, 3, 2, F(4), C_ROCK, 12, 13, 4, 3, F(4), C_ROCK, 13, 10, 1, 4,
    F(4), C_PEAK, 1, 2, 15, 14, F(4), C_PEAK, 2, 3, 16, 15, F(4), C_PEAK, 3, 4, 17, 16, F(4), C_PEAK, 4, 1, 14, 17,
    F(4), C_PEAK, 14, 15, 16, 17, T_END };

/* 1 to 8: a row of windows on two of the walls. */
static const more_t centre_more[] = {
    { 1, 14, 18, 36 }, { 2, 17, 21, 36 }, { 3, 14, 18, 50 }, { 4, 17, 21, 50 },
    { 5, 15, 19, 36 }, { 6, 16, 20, 36 }, { 7, 15, 19, 50 }, { 8, 16, 20, 50 }, { 0, 0, 0, 0 } };
static const uint8_t centre[] = {
    F(4), C_WALL, 14, 18, 21, 17, F(4), C_WALL, 20, 19, 15, 16, F(4), C_WALL, 21, 20, 16, 17, F(4), C_WALL, 19, 18, 14, 15,
    F(3), C_ROOF, 19, 22, 18, F(3), C_ROOF, 20, 22, 19, F(3), C_ROOF, 21, 22, 20, F(3), C_ROOF, 18, 22, 21,
    T_NEAR, PLAIN(4), C_DOOR, 24, 25, 26, 23, PLAIN(4), C_GLASS, 1, 3, 4, 2, PLAIN(4), C_GLASS, 6, 8, 7, 5, T_END };

static const uint8_t defence[] = {
    F(4), C_WALL, 14, 15, 19, 18, F(4), C_WALL, 15, 16, 20, 19, F(4), C_WALL, 16, 17, 21, 20, F(4), C_WALL, 17, 14, 18, 21,
    F(4), C_ROOF, 18, 19, 23, 22, F(4), C_ROOF, 19, 20, 24, 23, F(4), C_ROOF, 20, 21, 25, 24, F(4), C_ROOF, 21, 18, 22, 25,
    F(4), C_WALL, 25, 22, 23, 24, T_END };

/* The mast has a core of our own: 1 to 4 at the foot, 5 to 8 under the platform. */
static const more_t resource_more[] = {
    { 1, 22, 14, 26 }, { 2, 22, 15, 26 }, { 3, 22, 16, 26 }, { 4, 22, 17, 26 },
    { 5, 23, 18, 34 }, { 6, 23, 19, 34 }, { 7, 23, 20, 34 }, { 8, 23, 21, 34 }, { 0, 0, 0, 0 } };
static const uint8_t resource[] = {
    F(4), C_WALL, 1, 2, 6, 5, F(4), C_WALL, 2, 3, 7, 6, F(4), C_WALL, 3, 4, 8, 7, F(4), C_WALL, 4, 1, 5, 8,
    F(4), C_ROOF, 18, 19, 20, 21, T_END };

static const uint8_t factory[] = {
    F(4), C_WALL, 14, 15, 19, 18, F(4), C_WALL, 15, 16, 20, 19, F(4), C_WALL, 16, 17, 21, 20,
    F(4), C_WALL, 17, 14, 18, 21, F(4), C_ROOF, 18, 19, 20, 21, T_NEAR, PLAIN(4), C_DOOR, 22, 23, 24, 25, T_END };

static const uint8_t hull[] = {
    F(3), C_HULL, 15, 14, 13, F(3), C_HULL, 13, 12, 11, F(4), C_HULL, 15, 13, 20, 21, F(4), C_HULL, 13, 11, 19, 20,
    F(4), C_HULL, 11, 10, 18, 19, F(4), C_HULL, 10, 16, 17, 18, F(4), C_HULL, 16, 15, 21, 17, F(4), C_DECK, 10, 12, 14, 16, T_END };

static const uint8_t deck_plain[] = { ON(4), C_DECK_UP, 10, 12, 14, 16, T_END };

/* On the deck: a line of dashes along the middle and a bar before the bow. 1, 2: the ends of the middle. */
static const more_t deck_more[] = {
    { 1, 10, 16, 30 }, { 2, 10, 16, 34 }, { 3, 12, 14, 30 }, { 4, 12, 14, 34 },
    { 22, 1, 3, 26 }, { 23, 2, 4, 26 }, { 24, 1, 3, 33 }, { 25, 2, 4, 33 },
    { 26, 1, 3, 40 }, { 27, 2, 4, 40 }, { 28, 1, 3, 47 }, { 29, 2, 4, 47 },
    { 5, 10, 12, 53 }, { 6, 16, 14, 53 }, { 7, 10, 12, 55 }, { 8, 16, 14, 55 },
    { 30, 5, 6, 8 }, { 31, 5, 6, 56 }, { 32, 7, 8, 8 }, { 33, 7, 8, 56 }, { 0, 0, 0, 0 } };
static const uint8_t deck[] = { ON(4), C_MARK, 22, 24, 25, 23, ON(4), C_MARK, 26, 28, 29, 27, ON(4), C_BAR, 30, 32, 33, 31, T_END };

/* 1 to 4: the windows of the bridge. */
static const more_t tower_more[] = { { 1, 37, 41, 38 }, { 2, 34, 38, 38 }, { 3, 37, 41, 52 }, { 4, 34, 38, 52 }, { 0, 0, 0, 0 } };
static const uint8_t tower[] = {
    F(4), C_HULL, 41, 37, 34, 38, F(4), C_HULL, 39, 38, 34, 35, F(4), C_HULL, 39, 35, 36, 40,
    F(4), C_HULL, 36, 37, 41, 40, F(4), C_DECK, 41, 38, 39, 40, T_NEAR, PLAIN(4), C_GLASS, 1, 2, 4, 3, T_END };

static const uint8_t fragment[] = { FLAT(4), C_FIRE, 0, 1, 2, 3, T_END };
static const uint8_t shot[] = { LINE, C_SHOT, 0, 2, LINE, C_SHOT, 1, 3, T_END };

static const uint8_t drone_1[] = {
    F(3), C_TRIM, 0, 1, 2, F(3), C_BODY, 0, 3, 2, F(3), C_BODY, 0, 4, 3, F(3), C_BODY, 0, 1, 4,
    F(4), C_TRIM, 1, 2, 3, 4, LINE_ON, C_WHITE, 5, 6, T_END };
static const uint8_t drone_2[] = {
    F(3), C_TRIM, 0, 1, 2, F(3), C_BODY, 0, 3, 2, F(3), C_BODY, 0, 4, 3, F(3), C_BODY, 0, 1, 4,
    F(4), C_TRIM, 1, 2, 3, 4, LINE_ON, C_WHITE, 5, 6, LINE_ON, C_WHITE, 6, 8, LINE_ON, C_WHITE, 8, 7,
    LINE_ON, C_WHITE, 7, 9, LINE_ON, C_WHITE, 9, 10, T_END };

/* The body, the wings outside its sides, and the fin on its back. */
static const uint8_t manta[] = {
    PLAIN(4), C_GLASS, 8, 0, 1, 9, F(4), C_BODY, 9, 11, 10, 8, F(3), C_BODY, 8, 10, 0, F(3), C_BODY, 9, 1, 11,
    F(4), C_BODY, 0, 7, 6, 1, F(4), C_BODY, 11, 3, 2, 10, F(4), C_BODY, 0, 10, 2, 7, F(4), C_BODY, 1, 6, 3, 11,
    PLAIN(4), C_FLAME, 7, 2, 3, 6,
    T_PART, 0, 10, 2, F(3), C_TRIM, 4, 7, 15, F(3), C_BODY, 4, 15, 2, F(3), C_BODY, 7, 4, 2,
    T_PART, 1, 6, 3, F(3), C_TRIM, 5, 14, 6, F(3), C_BODY, 5, 3, 14, F(3), C_BODY, 6, 3, 5,
    T_PART, 0, 7, 6, F(3), C_TRIM, 12, 13, 6, F(3), C_TRIM, 12, 7, 13, F(3), C_TRIM, 6, 13, 7, T_END };

/* The same from far away: 16 the nose, 17 and 18 the back, and the fin. */
static const more_t manta_far_more[] = { { 16, 8, 9, 32 }, { 17, 0, 1, 32 }, { 18, 6, 7, 32 }, { 0, 0, 0, 0 } };
static const uint8_t manta_far[] = {
    F(3), C_TRIM, 16, 17, 4, F(3), C_BODY, 17, 18, 4, F(3), C_TRIM, 16, 5, 17, F(3), C_BODY, 17, 5, 18,
    F(3), C_BODY, 16, 4, 5, PLAIN(3), C_FLAME, 4, 18, 5,
    T_PART, 17, 4, 5, FACE_BOTH | F(3), C_TRIM, 12, 13, 18, T_END };

/* The cabin, and the tracks below it. */
static const uint8_t walrus[] = {
    F(4), C_BODY, 8, 18, 21, 11, F(4), C_BODY, 8, 9, 19, 18, F(4), C_BODY, 11, 21, 20, 10, F(4), C_BODY, 9, 10, 20, 19,
    PLAIN(4), C_GLASS, 4, 8, 11, 5, F(3), C_BODY, 4, 9, 8, F(3), C_BODY, 5, 11, 10, F(4), C_BODY, 4, 5, 10, 9,
    T_PART, 18, 19, 20,
    F(6), C_TRIM, 16, 12, 13, 17, 1, 0, F(6), C_TRIM, 15, 14, 7, 2, 3, 6, F(4), C_TRIM, 0, 16, 6, 3,
    F(4), C_TRIM, 16, 12, 15, 6, F(4), C_TRIM, 17, 1, 2, 7, F(4), C_TRIM, 13, 17, 7, 14, F(4), C_TRIM, 0, 1, 2, 3, T_END };

static const uint8_t turret[] = {
    F(4), C_BODY, 0, 3, 5, 4, ON(4), C_DARK, 6, 7, 8, 9, F(4), C_BODY, 0, 1, 2, 3, F(3), C_BODY, 0, 4, 1, F(3), C_BODY, 3, 2, 5,
    F(4), C_TRIM, 4, 5, 2, 1, T_END };

static const uint8_t missile[] = {
    F(3), C_WALL, 8, 0, 1, F(3), C_WALL, 8, 1, 2, F(3), C_WALL, 8, 2, 3, F(3), C_WALL, 8, 3, 0,
    F(3), C_WALL, 10, 1, 0, F(3), C_WALL, 10, 2, 1, F(3), C_WALL, 10, 3, 2, F(3), C_WALL, 10, 0, 3,
    T_PART, 4, 5, 6, FLAT(3), C_FIN, 10, 4, 6, FLAT(3), C_FIN_2, 10, 5, 7, T_END };

static const uint8_t bomb[] = {
    F(3), C_TRIM, 2, 4, 1, F(3), C_TRIM, 1, 4, 0, F(3), C_TRIM, 0, 4, 3, F(3), C_TRIM, 4, 2, 3,
    F(3), C_BODY, 5, 1, 0, F(3), C_BODY, 5, 2, 1, F(3), C_BODY, 5, 3, 2, F(3), C_BODY, 5, 0, 3, T_END };
static const uint8_t virus[] = {
    F(4), C_BODY, 0, 3, 2, 1, F(4), C_TRIM, 3, 9, 10, 2, F(4), C_TRIM, 9, 7, 6, 10, F(4), C_BODY, 7, 4, 5, 6,
    F(4), C_TRIM, 4, 8, 11, 5, F(4), C_TRIM, 8, 0, 1, 11, F(6), C_BODY, 1, 2, 10, 6, 5, 11, F(6), C_BODY, 0, 3, 9, 7, 4, 8, T_END };
static const uint8_t pod[] = {
    F(4), C_BODY, 1, 2, 6, 5, F(4), C_TRIM, 6, 14, 15, 5, F(4), C_TRIM, 5, 15, 12, 1, F(4), C_TRIM, 1, 12, 13, 2,
    F(4), C_TRIM, 13, 14, 6, 2, F(4), C_BODY, 14, 10, 11, 15, F(4), C_BODY, 15, 11, 8, 12, F(4), C_BODY, 12, 8, 9, 13,
    F(4), C_BODY, 10, 14, 13, 9, F(4), C_TRIM, 10, 7, 4, 11, F(4), C_TRIM, 11, 4, 0, 8, F(4), C_TRIM, 8, 0, 3, 9,
    F(4), C_TRIM, 7, 10, 9, 3, F(4), C_BODY, 0, 4, 7, 3, T_END };
static const uint8_t fighter[] = {
    F(3), C_BODY, 0, 1, 4, F(3), C_BODY, 3, 0, 4, PLAIN(4), C_FLAME, 4, 1, 2, 3, F(3), C_TRIM, 2, 1, 0, F(3), C_TRIM, 3, 2, 0, T_END };

/* The places are those of the models in the original's bank 0. */
const recipe_t recipes[MODELS] = {
    { 0xC2D0, plate, plate_more, PLATE },
    { 0xC8BE, hull, none, HULL },
    { 0xC77D, mountain, mountain_more, MOUNTAIN },
    { 0xCAD6, centre, centre_more, CENTRE },
    { 0xCC66, defence, none, BASE },
    { 0xCB31, resource, resource_more, BASE },
    { 0xCBAA, factory, none, BASE },
    { 0xC889, tower, tower_more, TOWER },
    { 0xE088, fragment, none, SMALL },
    { 0xDA28, drone_1, none, SMALL },
    { 0xE0B5, manta, none, SMALL },
    { 0xE0B5, manta, none, SMALL },
    { 0xDF8A, walrus, none, SMALL },
    { 0xE0A3, shot, none, SMALL },
    { 0xDF23, drone_2, none, SMALL },
    { 0xD9C6, turret, none, SMALL },
    { 0xD944, missile, none, SMALL },
    { 0xD82D, bomb, none, SMALL },
    { 0xD89B, virus, none, SMALL },
    { 0xD6F2, pod, none, SMALL },
    { 0xD7E0, fighter, none, SMALL },
    { 0xC2D0, runway, none, PLATE },
    { 0xC2D0, marks, marks_more, PLATE },
    { 0xC8BE, deck, deck_more, HULL },
    { 0xC8BE, deck_plain, none, HULL },
    { 0xE0B5, manta_far, manta_far_more, SMALL },
};
