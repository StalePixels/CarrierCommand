/* The view on the computer. look.py calls it: the original's bank 0, then states, then pictures. */
#include <assert.h>
#include <string.h>
#include "picture.h"

uint8_t mem[65536], orig_0[16384], view_page, view_part, view_fresh = 1, fill_first;
uint16_t view_angle;
extern uint8_t screen[];
void *back_start(void);

void host_start(void)
{
    models_read();
    for (int i = TABLES_END; i < TABLE_NEARER; i++) assert(!table_page[i]);     /* the models end before the next table */
    for (int n = 0; n < 512; n++) {
        unsigned v = n ? 33554432u / (512 + n) : 65535;
        table_page[OVERS + n] = v; table_page[OVERS + 512 + n] = v >> 8;
    }
    nearer_make();
    back_start();
}
void host_keep(int fresh) { if (fresh) view_fresh = 1; keep_make(); pass_make(); }
void host_title(int angle) { view_angle = (uint16_t)angle; title_make(); fill_over(); }
void host_make(int part) { view_part = part; place_all(); scene_make(); back_make(); fill_make(); }
int host_list(void) { return (int)(list_end - list_first); }
int host_runway(void) { return (int)(runway_end - table_page); }
