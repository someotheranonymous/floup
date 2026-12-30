/* Bit-exact replacements for the SGL fixed point functions used by the game. */
#ifndef SGL_MATH_H
#define SGL_MATH_H
#include <stdint.h>

int32_t slMulFX(int32_t a, int32_t b);
int32_t slDivFX(int32_t divisor, int32_t dividend);
int32_t slSquartFX(int32_t v);
int32_t slSin(int16_t angle);
int32_t slCos(int16_t angle);
int32_t slRandom(void);
int32_t sgl_sin_table(int i);
void sgl_random_seed(uint32_t seed);
#endif
