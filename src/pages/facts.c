/* What the page code of the original leaves in the state, for the rules and the clicks. */
#include "pages/inside.h"

/* The work bytes of the map, also in the state. */
#define MAP_NUMBER U8(0xB907)           /* the island that was drawn last */
#define MAP_CELL_X U8(0xB909)           /* the cell of the island under the cross */
#define MAP_CELL_Y U8(0xB90A)
#define MAP_SIZE U8(0xB941)             /* pixels of an island */
#define MAP_POINT_X U16(0xB759)
#define MAP_POINT_Y U16(0xB75B)
#define WORLD_READY U8(0xB757)
#define SHOT_TIMER U8(0xB9B9)           /* counts down; 255: a guided missile flies */
#define SHOT_PAGE U8(0xB9BA)
#define SOUND_LOCK U8(0xB9F5)
#define NONE 0xFF

static void map_facts(void)
{
    const uint8_t *view = AT(0xBB54 + 5 * (VIEW - 1));
    const uint8_t *island = AT(ISLANDS_AT);
    uint8_t z = view[0], back = ~z & 7;
    uint8_t half, n;
    int16_t x, y;

    MAP_IN_USE = 0xBB54 + 5 * (VIEW - 1);
    MAP_ZOOM = z;
    MAP_SIZE = 0x40 >> back;
    MAP_STEP = 1 << back;
    MAP_X = ((int16_t)(view[1] | view[2] << 8) >> back) & 0xFFF8;
    MAP_Y = ((int16_t)(view[3] | view[4] << 8) >> back) & 0xFFF8;
    ISLAND_UNDER_CROSS = NONE;
    MAP_NUMBER = 31;
    if (z >= 5) {
        /* The last island that is in the window, also a part of it, is the one under the cross. */
        half = MAP_SIZE >> 1;
        for (n = 0; n != 32; n++, island += 8) {
            x = (int16_t)(((uint16_t)(int8_t)island[0] << z) - MAP_X);
            y = (int16_t)(((uint16_t)(int8_t)island[1] << z) - MAP_Y);
            if (x <= 96 + half && x > -96 - half && y <= 48 + half && y > -48 - half) {
                ISLAND_UNDER_CROSS = n;
                MAP_CELL_X = (uint8_t)(((x + 4) >> 3) + 12);
                MAP_CELL_Y = (uint8_t)(6 - ((y + 4) >> 3));
            }
        }
    }
    MAP_POINT_X = (60 << z) - MAP_X;    /* the last lines of the grid */
    MAP_POINT_Y = (20 << z) - MAP_Y;
    if (VIEW >= 3)
        UNIT_INDEX = 0;
}

/* The page shows ten messages, the largest age first. Bit 7 marks the ages that it is done with. */
static void message_facts(void)
{
    uint8_t *age = AT(WARNINGS);
    uint8_t n, i, best, most;

    for (i = 0; i != 32; i++)
        age[i] &= 0x7F;
    for (n = 0; n != 10; n++) {
        most = 0;
        best = 0;
        for (i = 0; i != 32; i++) {
            if (age[i] & 0x80)
                continue;
            if (!age[i])
                age[i] = 0x80;
            else if (age[i] >= most) {
                most = age[i];
                best = i;
            }
        }
        if (!most)
            return;
        age[best] |= 0x80;
    }
}

static void sight_facts(void)
{
    const uint8_t *live = AT(LIVE);
    int8_t up, side;

    if (SHOT_TIMER) {
        if (SHOT_TIMER == 0xFF && PAGE == 15)
            return;
        SHOT_TIMER--;
        if (!(SHOT_TIMER & 1) && SHOT_PAGE == PAGE) {
            SOUND_LOCK = 7;
            return;             /* the sight stays where it is for this pass */
        }
    }
    SIGHT_X = 96;
    SIGHT_Y = 48;
    if (SUB_PAGE || (VIEW != 2 && VIEW != 3))
        return;
    up = (int8_t)(live[9] << 1);
    if (up > 24)
        up = 24;
    else if (up < -24)
        up = -24;
    side = (int8_t)(VIEW == 2 ? TURRET_TURN : live[12]);
    SIGHT_Y = 48 + up;
    SIGHT_X = (int8_t)(uint8_t)(96 - side);
}

void facts_make(void)
{
    switch (PAGE) {
    case 0: case 1:
        if (!NAME_STEP) {
            uint8_t *cursor = AT(NAME_CURSOR);
            cursor[0] = TICKS & 0x10 ? 0x7F : ' ';
            cursor[1] = 0;
        }
        break;
    case 5: case 10: case 15: case 18: case 20: case 23:
        if (WORLD_READY)
            sight_facts();
        break;
    case 6: case 16: case 21:
        map_facts();
        break;
    case 7:
        if (!REPAIR_LIST)
            REPAIR_PAGE += 2;
        break;
    case 9:
        message_facts();
        break;
    case 17: case 22:
        UNIT_INDEX = (VIEW == 3 ? FIT_WALRUS : FIT_MANTA) - 1;
        break;
    }
}
