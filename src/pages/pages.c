/* The calls into the two banks of the pages. In main memory. */
#include "pages/inside.h"
#include "pages/pages.h"

#ifdef HOST
#define IN_BANK(f, bank) f()
#else
#include "mem/mem.h"
#define IN_BANK(f, bank) sp_far16((sp_far16_fn_t)f, SP_BANK16(bank))
#endif

void page_facts(void)
{
    IN_BANK(facts_make, BANK_PAGES);
}

void page_make(void)
{
    switch (PAGE) {
    case 6: case 16: case 21: case 7: case 17: case 22:
        IN_BANK(page_1, BANK_PAGES);
        break;
    default:
        IN_BANK(page_2, BANK_PAGES_2);
    }
    if (GAME_ENDS)
        IN_BANK(game_over_box, BANK_PAGES_2);
}

void page_over(void)
{
    IN_BANK(over_1, BANK_PAGES);
    if (GAME_ENDS)
        IN_BANK(game_over_box, BANK_PAGES_2);
}
