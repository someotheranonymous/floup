/* Software version of the Saturn's VDP1 textured quad drawing.
 *
 * The VDP1 draws a sprite as a series of lines between its left and right
 * edges, and fills the gaps between diagonal steps with an extra pixel.
 * The line, edge and texel stepping rules below come from Mednafen's VDP1
 * emulation, Copyright (C) 2015-2021 Mednafen Team, distributed under the GNU
 * General Public License, version 2 or (at your option) any later version. */
#include "vdp1.h"

#include <stdbool.h>
#include <stdlib.h>

#define FRAC 19 /* error terms are 13 bits wide, kept in the high bits */

/* The VDP1 has a limited time to draw everything, a bit less than a 50 Hz
 * field (569660 cycles). What is not drawn by then never shows. Only the last
 * frames of the exploding title are heavy enough for that. The value was found
 * by comparison with the Saturn version. */
#ifndef FIELD_CYCLES
#define FIELD_CYCLES 534750
#endif
static int32_t cycles;
static uint32_t cycles_frac;

void vdp1_begin(void) { cycles = FIELD_CYCLES - 3 * 16; }

static void spend_drawing(int32_t n)
{
  cycles_frac += n * 48;
  cycles -= n + (cycles_frac >> 8);
  cycles_frac &= 0xff;
}

static int32_t sx13(int32_t v) { return (int32_t)((uint32_t)v << FRAC) >> FRAC; }
static int32_t max32(int32_t a, int32_t b) { return a > b ? a : b; }
static uint32_t up(int32_t v) { return (uint32_t)v << FRAC; }

/* error accumulator: true each time it overflows */
typedef struct { uint32_t err, inc, adj; int32_t cmp; } ACC;

static bool acc_step(ACC *a)
{
  a->err += a->inc;
  if ((int32_t)a->err < a->cmp) return false;
  a->err += a->adj;
  return true;
}

/* texel or texture line stepping */
typedef struct { int32_t t, tinc, err, inc, adj; } TEXSTEP;

static void texstep_init(TEXSTEP *s, int32_t len, int32_t from, int32_t to, int32_t scale)
{
  int32_t d = to - from, ad = abs(d), neg = d < 0;
  s->t = from * scale;
  s->tinc = neg ? -scale : scale;
  if (len <= ad) {
    s->inc = (ad + 1) * 2;
    s->adj = len * 2;
    s->err = ad + 1 - (len * 2 + neg);
  } else {
    s->inc = ad * 2;
    s->adj = (len - 1) * 2;
    s->err = len - (len * 2 - neg);
  }
}

static int32_t texstep_next(TEXSTEP *s)
{
  while (s->err >= 0) {
    s->t += s->tinc;
    s->err -= s->adj;
  }
  s->err += s->inc;
  return s->t;
}

/* left or right edge of the sprite */
typedef struct { ACC d, ax, ay; uint32_t x, y; int32_t xinc, yinc; } EDGE;

static void edge_init(EDGE *e, VDP1_POINT a, VDP1_POINT b, int32_t dmax)
{
  int32_t dx = sx13(b.x - a.x), dy = sx13(b.y - a.y);
  int32_t adx = abs(dx), ady = abs(dy), m = max32(adx, ady);
  e->x = a.x;
  e->y = a.y;
  e->xinc = dx >= 0 ? 1 : -1;
  e->yinc = dy >= 0 ? 1 : -1;
  e->ax = (ACC){ up(-m - 1), up(2 * adx), up(-2 * m), (int32_t)up(dy < 0 ? -1 : 0) };
  e->ay = (ACC){ up(-m - 1), up(2 * ady), up(-2 * m), (int32_t)up(dx < 0 ? -1 : 0) };
  e->d = (ACC){ up(-dmax - 1), up(2 * m), up(-2 * dmax),
                (int32_t)up((ady > adx ? dy : dx) < 0 ? -1 : 0) };
}

static void edge_step(EDGE *e)
{
  if (!acc_step(&e->d)) return;
  if (acc_step(&e->ax)) e->x += e->xinc;
  if (acc_step(&e->ay)) e->y += e->yinc;
}

/* plots one pixel; false once the line has left the screen for good */
static bool plot(uint16_t fb[SCREEN_H][SCREEN_W], uint32_t x, uint32_t y, uint16_t pix, bool *outside)
{
  bool clipped = x >= SCREEN_W || y >= SCREEN_H;
  if (clipped && !*outside) return false;
  *outside &= clipped;
  if (!clipped && (pix & 0x8000)) fb[y][x] = pix;
  return true;
}

static int32_t draw_line(uint16_t fb[SCREEN_H][SCREEN_W], const uint16_t *tex, VDP1_POINT a, VDP1_POINT b,
                      int32_t ta, int32_t tb, bool last)
{
  const int32_t cx = SCREEN_W - 1, cy = SCREEN_H - 1;
  a.x &= 0x1fff; a.y &= 0x1fff;
  b.x &= 0x1fff; b.y &= 0x1fff;

  bool off = ((((cx - a.x) & (cx - b.x)) | (a.x & b.x)) |
              (((cy - a.y) & (cy - b.y)) | (a.y & b.y))) & 0x1000;
  if (off) {
    if (!last) return 0;
    b = a; /* the hardware shrinks a clipped line to a point */
    tb = ta;
  } else if (a.y == b.y && a.x > cx) {
    VDP1_POINT p = a; a = b; b = p;
    int32_t t = ta; ta = tb; tb = t;
  }

  int32_t dx = sx13(b.x - a.x), dy = sx13(b.y - a.y);
  int32_t adx = abs(dx), ady = abs(dy), m = max32(adx, ady), n = adx + ady - m;
  int32_t xinc = dx >= 0 ? 1 : -1, yinc = dy >= 0 ? 1 : -1;
  bool steep = ady > adx;
  int32_t ax, ay; /* where the gap filling pixel goes */
  if (steep) {
    ax = yinc < 0 ? (xinc < 0 ? -1 : 0) : (xinc < 0 ? 0 : 1);
    ay = yinc < 0 ? (xinc < 0 ? 1 : 0) : (xinc < 0 ? 0 : -1);
  } else {
    ax = xinc < 0 ? (yinc < 0 ? 0 : 1) : (yinc < 0 ? -1 : 0);
    ay = ax;
  }

  TEXSTEP t;
  texstep_init(&t, m + 1, ta, tb, 1);
  ACC acc = { up(-m - 2 * n), up(2 * n), up(-2 * m), (int32_t)up(1) };
  uint32_t x = (a.x - (steep ? 0 : xinc)) & 0x7ff, y = (a.y - (steep ? yinc : 0)) & 0x7ff;
  uint32_t ex = b.x & 0x7ff, ey = b.y & 0x7ff;
  bool outside = true;
  int32_t spent = 0;

  do {
    uint16_t pix = tex[texstep_next(&t)];
    if (steep) y = (y + yinc) & 0x7ff; else x = (x + xinc) & 0x7ff;
    if (acc_step(&acc)) {
      if (!plot(fb, (x + ax) & 0x7ff, (y + ay) & 0x7ff, pix, &outside)) return spent;
      spent++;
      if (steep) x = (x + xinc) & 0x7ff; else y = (y + yinc) & 0x7ff;
    }
    if (!plot(fb, x, y, pix, &outside)) return spent;
    spent++;
  } while (x != ex || y != ey);
  return spent;
}

void vdp1_draw(uint16_t fb[SCREEN_H][SCREEN_W], const uint16_t *tex, int w, int h,
               int flip, const VDP1_POINT p[4])
{
  if (cycles <= 0) return;
  int32_t dmax = max32(max32(abs(sx13(p[3].x - p[0].x)), abs(sx13(p[3].y - p[0].y))),
                       max32(abs(sx13(p[2].x - p[1].x)), abs(sx13(p[2].y - p[1].y)))) & 0xfff;
  int32_t ta = flip & 1 ? w - 1 : 0, tb = flip & 1 ? 0 : w - 1;
  EDGE left, right;
  TEXSTEP v;
  edge_init(&left, p[0], p[3], dmax);
  edge_init(&right, p[1], p[2], dmax);
  texstep_init(&v, dmax + 1, flip & 2 ? h - 1 : 0, flip & 2 ? 0 : h - 1, w);

  cycles -= 16;
  for (int32_t i = dmax, check = cycles - 1000; i >= 0; i--) {
    if (cycles <= check) { /* time is only checked now and then */
      if (cycles <= 0) return;
      check = cycles - 1000;
    }
    const uint16_t *line = tex + texstep_next(&v);
    cycles -= 12;
    spend_drawing(draw_line(fb, line, (VDP1_POINT){ left.x, left.y },
                            (VDP1_POINT){ right.x, right.y }, ta, tb, i == 0));
    edge_step(&left);
    edge_step(&right);
  }
}
