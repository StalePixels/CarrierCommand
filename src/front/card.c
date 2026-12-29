/* Files on the SD card, in the folder of the NEX.
 *
 * A saved game is NAME.CCS: 4 bytes that say what it is, the state from 0xB800 to 0xBFFF, and a check value.
 * A new file is whole before it takes the place of an older one, and the older one goes last.
 * The interrupts are off while NextZXOS works, and so the state does not change while it goes to the card. */
#include <string.h>
#include "front/inside.h"
#ifndef HOST
#include <errno.h>
#include <arch/zxn/esxdos.h>
#include "irq/irq.h"
#endif

#define TEMPORARY "CARRIER.TMP"
#define OLDER "CARRIER.OLD"

static const uint8_t sign[4] = { 'C', 'C', 'S', '1' };

/* WORKAROUND(z88dk bank-array-integer-range): the plain form is the arrays themselves. z80asm warns about the high
 * byte of the address of an array in a bank. */
static char games_body[GAMES_MOST][NAME_ROOM];
char (*games)[NAME_ROOM] = games_body;
static uint8_t copy_body[STATE_SAVED_LENGTH];
static uint8_t *copy = copy_body;
static uint8_t small_body[68];          /* a small file, or what readdir gives */
static uint8_t *small = small_body;
static char name_body[NAME_ROOM + 4];
static char *file_name = name_body;

uint8_t games_count;
static uint8_t handle, irq_state;

static void card_open(void)
{
    irq_state = sp_irq_save();
    slots_home();
    errno = 0;
}

static void card_close(void)
{
    sp_irq_restore(irq_state);
}

static uint8_t file_open(const char *name, uint8_t mode)
{
    errno = 0;
    handle = esx_f_open(name, mode);
    return !errno;
}

static uint8_t file_read(void *to, uint16_t length)
{
    return esx_f_read(handle, to, length) == length;
}

static uint8_t file_write(const void *from, uint16_t length)
{
    return esx_f_write(handle, (void *)from, length) == length && !errno;
}

static void file_name_make(const char *name)
{
    strcpy(file_name, name);
    strcat(file_name, ".CCS");
}

/* The temporary file gets the name. */
static uint8_t replace(const char *name)
{
    uint8_t older;

    esx_f_unlink(OLDER);
    errno = 0;
    esx_f_rename(name, OLDER);
    older = !errno;
    errno = 0;
    esx_f_rename(TEMPORARY, name);
    if (errno) {
        if (older)
            esx_f_rename(OLDER, name);
        return CARD_ERROR;
    }
    if (older)
        esx_f_unlink(OLDER);
    return CARD_DONE;
}

/* Up to three blocks to the temporary file, then to its name. */
static uint8_t file_make(const char *name, const uint8_t *first, uint8_t first_length, const uint8_t *second)
{
    uint16_t sum;
    uint8_t good, fault;

    sum_start();
    sum_add(first, first_length);
    if (second)
        sum_add(second, STATE_SAVED_LENGTH);
    sum = sum_value();
    if (!file_open(TEMPORARY, ESX_MODE_W | ESX_MODE_OPEN_CREAT_TRUNC))
        return errno == ESX_ENOSPC ? CARD_FULL : CARD_ERROR;
    good = file_write(first, first_length) && (!second || file_write(second, STATE_SAVED_LENGTH)) && file_write(&sum, 2);
    fault = errno;
    errno = 0;
    esx_f_close(handle);
    if (good && errno) {
        good = 0;
        fault = errno;
    }
    if (good)
        return replace(name);
    esx_f_unlink(TEMPORARY);
    /* A write that is short without an error is a full card too. */
    return !fault || fault == ESX_ENOSPC ? CARD_FULL : CARD_ERROR;
}

uint8_t card_save(const char *name)
{
    uint8_t r;

    file_name_make(name);
    card_open();
    r = file_make(file_name, sign, 4, (const uint8_t *)STATE_SAVED);
    card_close();
    return r;
}

/* Is the open file `length` bytes, then the state if `state` is 1, then their check value, and no more? */
static uint8_t file_right(uint8_t *to, uint8_t length, uint8_t state)
{
    uint16_t sum;
    uint8_t more;

    if (!file_read(to, length))
        return 0;
    sum_start();
    sum_add(to, length);
    if (state) {
        if (!file_read(copy, STATE_SAVED_LENGTH))
            return 0;
        sum_add(copy, STATE_SAVED_LENGTH);
    }
    return file_read(&sum, 2) && sum == sum_value() && !esx_f_read(handle, &more, 1);
}

/* The game that is played stays as it is until the file is found right. */
uint8_t card_load(const char *name)
{
    uint8_t r = CARD_MISSING;

    file_name_make(name);
    card_open();
    if (file_open(file_name, ESX_MODE_R | ESX_MODE_OPEN_EXIST)) {
        r = CARD_ERROR;
        if (file_right(small, 4, 1) && !memcmp(small, sign, 4)) {
            memcpy((void *)STATE_SAVED, copy, STATE_SAVED_LENGTH);
            r = CARD_DONE;
        }
        esx_f_close(handle);
    } else if (errno != ESX_ENOENT)
        r = CARD_ERROR;
    card_close();
    return r;
}

uint8_t card_delete(const char *name)
{
    uint8_t r = CARD_DONE;

    file_name_make(name);
    card_open();
    esx_f_unlink(file_name);
    if (errno)
        r = errno == ESX_ENOENT ? CARD_MISSING : CARD_ERROR;
    card_close();
    return r;
}

void card_list(void)
{
    uint8_t folder, n;

    games_count = 0;
    card_open();
    folder = esx_f_opendir(".");
    if (!errno) {
        while (games_count != GAMES_MOST && esx_f_readdir(folder, small) == 1) {
            char *to = games[games_count];

            /* The attribute, then the name. */
            if (small[0] & ESX_DIR_A_DIR || !game_name(to, (const char *)small + 1))
                continue;
            memcpy(file_name, to, NAME_ROOM);
            for (n = games_count++; n && strcmp(games[n - 1], file_name) > 0; --n)
                memcpy(games[n], games[n - 1], NAME_ROOM);
            memcpy(games[n], file_name, NAME_ROOM);
        }
        esx_f_close(folder);
    }
    card_close();
}

uint8_t card_small_read(const char *file, uint8_t *to, uint8_t length)
{
    uint8_t r = 0;

    card_open();
    if (file_open(file, ESX_MODE_R | ESX_MODE_OPEN_EXIST)) {
        r = file_right(small, length, 0);
        if (r)
            memcpy(to, small, length);
        esx_f_close(handle);
    }
    card_close();
    return r;
}

uint8_t card_small_write(const char *file, const uint8_t *from, uint8_t length)
{
    uint8_t r;

    card_open();
    r = file_make(file, from, length, 0) == CARD_DONE;
    card_close();
    return r;
}
