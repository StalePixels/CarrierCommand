/* The front on the computer: the state, stand-ins for the card, the view and the ports, and a few calls for front.py. */
#include <string.h>
#include "front/inside.h"
#include "panel/ports.h"
#include "game/rnd.h"

uint8_t mem[65536];
uint8_t card_result, card_calls;
char card_name[9];
char games_body[GAMES_MOST][NAME_ROOM];
char (*games)[NAME_ROOM] = games_body;
uint8_t games_count;

uint8_t port_in(uint16_t port) { (void)port; return 0xFF; }
uint8_t rnd_more(void) { return 0; }

static uint8_t called(const char *name)
{
    strcpy(card_name, name);
    ++card_calls;
    return card_result;
}
uint8_t card_save(const char *name) { return called(name); }
uint8_t card_load(const char *name) { return called(name); }
uint8_t card_delete(const char *name) { return called(name); }
void card_list(void) { }
uint8_t card_small_read(const char *file, uint8_t *to, uint8_t length) { (void)file; (void)to; (void)length; return 0; }
uint8_t card_small_write(const char *file, const uint8_t *from, uint8_t length) { (void)file; (void)from; (void)length; return 1; }

/* A plain hull in place of the carrier. */
void view_title(uint16_t angle)
{
    int wide = 10 + (angle >> 8 & 63);
    box((uint8_t)(128 - wide), 76, (uint8_t)(2 * wide), 9, 100);
    box(122, 66, 12, 10, 106);
}

void host_picture_set(uint8_t page) { picture = page; }
int letters_get(int n) { return key_letters[n]; }
