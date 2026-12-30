/* What the SGL layer needs from the machine it runs on. */
#ifndef PLATFORM_H
#define PLATFORM_H
#include <stddef.h>
#include <stdint.h>
#include "vdp1.h"

#define PAD_SLOTS 12

/* Shows one 50 Hz field (15-bit colours, red in the low bits), waits for its
 * end, then fills in the pads (PER_DGT_ bits, set when held down). */
void plat_field(uint16_t screen[SCREEN_H][SCREEN_W], uint16_t pads[PAD_SLOTS]);

/* Starts sound effect <num>: mono, 44100 Hz; the samples stay valid. */
void plat_sound(int num, const int16_t *pcm, size_t frames);
void plat_music(int track); /* loops CD track <track>, 0 stops */

/* Finds a file of the game's data; the result is valid until the next call. */
const char *plat_data_path(const char *name);

/* The game's own main function, in src/game/main.c; never returns. */
void ss_main(void);
#endif
