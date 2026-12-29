/* What the window shows other than the 3D world, and what lies over the world. Call these from main memory.
 *
 * page_facts() once a pass, at the start of it, before the rules and before page_make: it writes what the
 * original's page code leaves in the state for the rules and the clicks. page_make() and page_over() only read
 * the state. They draw on the hidden picture (draw.h) and change MMU slots 0 to 3.
 *
 * page_make() draws the page of 0xB755, also the disk pages 0 to 3. A page of the world, or none: nothing.
 * page_over() draws the sights, the magnification and the dock doors over the picture of a page of the world.
 * Both draw the game-over box while 0xB990 is not 0. */
#ifndef PAGES_PART_H
#define PAGES_PART_H

void page_facts(void);
void page_make(void);
void page_over(void);

#endif
