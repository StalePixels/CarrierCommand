/* What the files of the front share. */
#ifndef FRONT_INSIDE_H
#define FRONT_INSIDE_H

#include <stdint.h>
#include "game/state.h"
#include "game/names.h"
#include "game/pages.h"
#include "draw/draw.h"
#include "front/front.h"

#define RESULT(n) ((void *)(uintptr_t)(n))

#ifdef HOST
#define layer2_on() ((void)0)
#define layer2_off() ((void)0)
#else
#include <arch/zxn.h>
#define layer2_on() (IO_LAYER_2_CONFIG = 0x02)
#define layer2_off() (IO_LAYER_2_CONFIG = 0)
#endif

/* The picture behind the title: data/title1.bin to title3.bin, which the NEX has in these six pages. */
#define PAGE_TITLE 90

/* Colours of the set `title` (tools/art/title.py). */
#define T_PLATE 112                     /* 8, from the top of a plate to its bottom */
#define T_LOGO 120                      /* 11, from the top of a letter to its bottom */
#define T_LOGO_ROWS 11
#define T_SIDE 131                      /* the depth of a letter */
#define T_EDGE 132                      /* its outline */
#define T_RIM 133                       /* the outline of a plate */
#define T_SMALL 134                     /* the small texts, before they get a colour for each row */
#define T_GOLD 135                      /* 5, the rows of a heading */
#define T_ICE 140                       /* 5, the rows of the other texts */

/* title.c: a text in T_SMALL from x to its end at `end`, 5 rows from y. Row n gets the colour first + n. */
void rows_tint(uint8_t x, uint8_t y, uint8_t end, uint8_t first);

/* options.c */
void options_open(void);
uint8_t options_step(void);             /* 0, TITLE_ACTION or TITLE_STRATEGIC */
void options_draw(void);
#define KEYS 9
extern uint8_t *key_letters;            /* KEYS and a 0. 0x95 to 0x98: a word */

/* card.c. The name of a game is 1 to 8 characters and a 0. */
#define CARD_DONE 0
#define CARD_MISSING 1
#define CARD_FULL 2
#define CARD_ERROR 3
#define STATE_SAVED 0xB800
#define STATE_SAVED_LENGTH 2048
uint8_t card_save(const char *name);
uint8_t card_load(const char *name);
uint8_t card_delete(const char *name);
#define GAMES_MOST 72
#define NAME_ROOM 9
extern char (*games)[NAME_ROOM];        /* in the order of the alphabet */
extern uint8_t games_count;
void card_list(void);
/* A small file of `length` bytes, 64 at most. 1: done. */
uint8_t card_small_read(const char *file, uint8_t *to, uint8_t length);
uint8_t card_small_write(const char *file, const uint8_t *from, uint8_t length);

/* record.c */
void sum_start(void);
void sum_add(const uint8_t *from, uint16_t length);
uint16_t sum_value(void);
uint8_t game_name(char *to, const char *entry);         /* 1: NAME.CCS with a name that a player can type */

#endif
