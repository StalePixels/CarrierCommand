/* What the files of the panel share. */
#ifndef PANEL_INSIDE_H
#define PANEL_INSIDE_H

#include "panel/panel.h"

/* In BANK_PANEL. */
uint8_t unit_is_there(void);            /* the unit UNIT_INDEX of the view: in the dock, on the deck or outside */
uint8_t *destination(void);             /* 7 bytes; its order is DESTINATIONS below */
void weapons_unload(uint8_t triple, thing_t *vehicle) CALLEE;
void window_click(void);

/* In main memory, in shared.c. Lists of boxes in the original: a count, then for each box x, y from line 128, columns, rows and the address of its
 * picture. Bit 7 of the rows: no picture. */
uint16_t icon_boxes(void);              /* of the page. The bank with it is mapped */
uint16_t instruments(void);             /* 0: none. Bank 2 of the original is mapped */
void list_map(uint16_t at) FASTCALL;    /* maps the bank of a list */
uint8_t cell_icon(uint8_t cell) FASTCALL;       /* the icon of a cell from row 16 on, or 0. The bank of CLICK_LIST is mapped */

#endif
