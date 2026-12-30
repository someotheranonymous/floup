/* Software version of the Saturn's VDP1 textured quad drawing. */
#ifndef VDP1_H
#define VDP1_H
#include <stdint.h>
#define SCREEN_W 320
#define SCREEN_H 240

typedef struct { int32_t x, y; } VDP1_POINT;

/* to call before drawing the sprites of a field */
void vdp1_begin(void);

/* Corners are given in the order of the texture's top left, top right, bottom
 * right and bottom left, before flips (bit 0: horizontal, bit 1: vertical).
 * Texels are 15-bit colours; those without bit 15 are transparent. */
void vdp1_draw(uint16_t fb[SCREEN_H][SCREEN_W], const uint16_t *tex, int w, int h,
               int flip, const VDP1_POINT p[4]);
#endif
