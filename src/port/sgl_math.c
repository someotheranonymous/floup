#include "sgl_math.h"
#include <math.h>

static int32_t to_s32(uint32_t v) {
  return v < 0x80000000u ? (int32_t)v : (int32_t)(v - 0x80000000u) + INT32_MIN;
}

int32_t slMulFX(int32_t a, int32_t b) {
  return to_s32((uint32_t)((uint64_t)((int64_t)a * b) >> 16));
}

/* dividend / divisor, on the 64/32 divider of the SH-2: truncates toward
 * zero, and saturates on overflow or division by zero. */
int32_t slDivFX(int32_t divisor, int32_t dividend) {
  int64_t n = (int64_t)dividend * 65536, q;
  int32_t saturated = ((n < 0) != (divisor < 0)) ? INT32_MIN : INT32_MAX;
  if (divisor == 0) return saturated;
  q = n / divisor;
  if (q == 2147483648LL && divisor < 0 && n % divisor == 0) return INT32_MIN;
  if (q < -2147483647LL || q > 2147483647LL) return saturated;
  return (int32_t)q;
}

/* Integer square root of the raw value, then shifted by 8. */
int32_t slSquartFX(int32_t v) {
  uint32_t x = (uint32_t)v, rem = 0, root = 0;
  int i;
  for (i = 0; i < 16; i++) {
    uint32_t t;
    rem = rem << 2 | x >> 30;
    x <<= 2;
    t = root << 2 | 1;
    root <<= 1;
    if (rem >= t) { rem -= t; root |= 1; }
  }
  return (int32_t)(root << 8);
}

/* SGL looks the angle up by octant in a quarter wave table, and is off by one
 * in places (cosine in the last octant reads the next entry). This follows the
 * original lookup exactly instead of computing a better value. */
typedef struct { uint8_t next, invert, add, mirror; } OCTANT;

static const OCTANT sin_octant[8] = {
  {0, 0, 0, 0}, {0, 0, 1, 0}, {1, 0, 1, 1}, {1, 0, 0, 1},
  {0, 1, 1, 0}, {0, 1, 0, 0}, {1, 1, 0, 1}, {1, 1, 1, 1}
};
static const OCTANT cos_octant[8] = {
  {1, 0, 1, 1}, {1, 0, 0, 1}, {0, 1, 1, 0}, {0, 1, 0, 0},
  {1, 1, 0, 1}, {1, 1, 1, 1}, {0, 0, 0, 0}, {1, 0, 1, 0}
};

static int32_t quarter_wave[8193];

static void init_quarter_wave(void) {
  int i;
  for (i = 0; i < 8192; i++) {
    quarter_wave[i] = (int32_t)floor(65536.0 * sin(i * (3.14159265358979323846 / 16384.0)));
    if (i >= 4096) quarter_wave[i] -= 1;
  }
  quarter_wave[8192] = 65535;
}

/* raw table entry, 0 to 8191 for the first quarter turn */
int32_t sgl_sin_table(int i) {
  if (!quarter_wave[8192]) init_quarter_wave();
  return quarter_wave[i];
}

static int32_t lookup(const OCTANT *octants, int16_t angle) {
  uint32_t a = (uint16_t)angle;
  const OCTANT *o = &octants[a >> 13];
  int32_t v;
  if (!quarter_wave[8192]) init_quarter_wave();
  if (o->mirror) a = ~a;
  v = quarter_wave[((a & 0x3ffe) >> 1) + o->next];
  if (o->invert) v = ~v;
  return v + o->add;
}

int32_t slSin(int16_t angle) { return lookup(sin_octant, angle); }
int32_t slCos(int16_t angle) { return lookup(cos_octant, angle); }

static uint32_t random_state;

void sgl_random_seed(uint32_t seed) { random_state = seed; }
uint32_t sgl_random_state(void) { return random_state; }

/* 0.0 to 1.0 inclusive: the upper half of the state, rounded. */
int32_t slRandom(void) {
  random_state = random_state * 0x41c64e6du + 0x3039u;
  return (int32_t)((random_state >> 16) + ((random_state >> 15) & 1));
}
