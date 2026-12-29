/* The sound, in BANK_SOUND. Main memory calls each function with sp_far16.
 *
 * The rules ask for an effect: they write its time in ticks to its byte of the state (names.h).
 * The interrupt calls sound_tick, and while the tune plays, tune_tick. Nothing else writes the AY chips.
 *
 *            tune silent                        tune playing
 *   chip 0   engine; more effects at the sides  engine and effects, mixed as in the original
 *   chip 1   effects                            the voices of the tune again, quiet, on the other side
 *   chip 2   effects                            the tune
 *
 * The functions change the NextReg that is selected at port 0x243B: an interrupt puts it back
 * (sp_irq_isr does). tune_start and tune_tick use MMU slot 2 and put it back. */
#ifndef SOUND_PLAY_H
#define SOUND_PLAY_H

#include <stdint.h>

/* One tick of the engine and the effects, 50 times a second. At 60 Hz, 5 frames of 6.
 * While SOUND_ON is 0 or SOUND_STOPPED is not 0, there is silence and no time goes by. */
void *sound_tick(void);

/* The tune has a clock of its own: 131.8 ticks a second. A caller with only the frame interrupt
 * calls tune_tick two or three times a frame, by a fraction. */
#define TUNE_TICKS_10S 1318             /* ticks in 10 seconds */
#define TUNE_TICKS 19456                /* all of it: 147.6 seconds */
#define TUNE_TICKS_ORIGINAL 4607        /* where the original cuts it off: 34.8 seconds */

void *tune_start(void);                 /* from its beginning. PAGE_ORIG_4 must have the player's file */
void *tune_tick(void);                  /* returns 0 when the tune is over or was not playing */
void *tune_stop(void);

/* Silence, and the chips as they were: chip 0 selected, the user's stereo mode, turbosound as it was.
 * It does not change the state. The next tick takes the chips again. */
void *sound_stop(void);

#endif
