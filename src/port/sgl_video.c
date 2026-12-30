/* SGL display functions: sprites, text and background, drawn in software. */
#include <stdlib.h>
#include <string.h>

#include "SGL.H"
#include "platform.h"
#include "sgl_font.h"
#include "sgl_port.h"
#include "vdp1.h"

#define TEXT_COLS 64
#define TEXT_ROWS 128 /* 64 real ones; the game also writes a little below */
#define MAX_SPRITES 1760

Uint16 vdp1_vram[0x40000];
Uint16 vdp2_cram[2048];

static Uint16 text[TEXT_ROWS][TEXT_COLS];

/* The game puts pictures 0x2000 bytes after the start of the bitmap, so they
 * show up 16 lines low: the top of the screen is blank, the last lines hidden. */
#define BITMAP_W 512
#define BITMAP_H 256
#define PICTURE_LINE 16
int video_picture_offset;
static Uint8 bitmap[BITMAP_H][BITMAP_W];
static int tv_on = 1, tv_blank; /* the picture comes back one field after slTVOn */
static int scroll_x, scroll_y;

/* ---- sprites ---- */

typedef struct { int32_t z; int n; int flip; Uint16 cg, w, h; VDP1_POINT p[4]; } SPRITE;
typedef struct { SPRITE s[MAX_SPRITES]; int n; } SPRITE_LIST;

/* Sprites sent during one frame show up later than text and background,
 * because the Saturn sorts them, then draws them, then shows them. */
#define SPRITE_DELAY 3
static SPRITE_LIST lists[SPRITE_DELAY + 1]; /* [0] is being filled */
static int next_list; /* the game has finished filling it */

static int32_t hi(int64_t v) { return (int32_t)(v >> 16); }
static int whole(int32_t v) { return v >> 16; }

/* sprites whose corners are out of this range are dropped */
static int in_range(int32_t x, int32_t y)
{
  return (uint32_t)x + (480u << 16) <= (960u << 16) && (uint32_t)y + (632u << 16) <= (1264u << 16);
}

static int on_screen(VDP1_POINT p)
{
  return p.x >= -160 && p.x < 160 && p.y >= -120 && p.y < 120;
}

static int metric(VDP1_POINT p)
{
  return ((p.x < 0 ? ~p.x : p.x) + (p.y < 0 ? ~p.y : p.y)) & 0xffff;
}

/* The VDP1 is faster when it starts from a visible corner, so SGL turns the
 * sprite around accordingly. This also changes which pixels get drawn. */
static void put_rotated(SPRITE *s, const VDP1_POINT c[4])
{
  static const Uint8 order[4][4] = { {0, 1, 2, 3}, {1, 0, 3, 2}, {2, 3, 0, 1}, {3, 2, 1, 0} };
  static const Uint8 flip[4] = { 0, 1, 3, 2 };
  int first = 0, i;

  while (first < 4 && !on_screen(c[first])) first++;
  if (first == 4) {
    int best = metric(c[3]);
    first = 3;
    if (metric(c[2]) <= best) { best = metric(c[2]); first = 2; }
    if (metric(c[1]) <= best) { best = metric(c[1]); first = 2; } /* sic */
    if (best >= metric(c[0])) first = 0;
  }
  for (i = 0; i < 4; i++) s->p[i] = c[order[first][i]];
  s->flip = flip[first];
}

/* sine and cosine as slDispSprite looks them up */
static void sprite_sincos(ANGLE ang, int32_t *sn, int32_t *cs)
{
  Uint16 a = (Uint16)ang;
  int q = a >> 14;
  static const Uint8 tbl[4][4] = {
    { 0x00, 0xff, 0x00, 0x00 }, { 0xff, 0x00, 0x00, 0xff },
    { 0x00, 0xff, 0xff, 0xff }, { 0xff, 0x00, 0xff, 0x00 } };
  Uint16 is = (a ^ (tbl[q][0] ? 0xffff : 0)) & 0x3ffe, ic = (a ^ (tbl[q][1] ? 0xffff : 0)) & 0x3ffe;
  *sn = (sgl_sin_table(is / 2) + 2) ^ (tbl[q][2] ? -1 : 0);
  *cs = (sgl_sin_table(ic / 2) + 2) ^ (tbl[q][3] ? -1 : 0);
}

void slDispSprite(FIXED *pos, SPR_ATTR *attr, ANGLE ang)
{
  extern TEXTURE tex_spr[];
  SPRITE_LIST *l = &lists[0];
  TEXTURE *tex = &tex_spr[attr->texno];
  int32_t x = pos[X], y = pos[Y], z = pos[Z] - toFIXED(80.0), scale = pos[S];

  if (z <= 0 || scale == 0 || l->n >= MAX_SPRITES) return;
  if (scale < 0) scale = slDivFX(z, slMulFX(toFIXED(160.0), -scale));

  SPRITE s = { .z = whole(z), .n = l->n, .cg = tex->CGadr, .w = tex->Hsize, .h = tex->Vsize };
  int32_t w = (int32_t)((uint32_t)tex->Hsize * (uint32_t)scale);
  int32_t h = (int32_t)((uint32_t)tex->Vsize * (uint32_t)scale);

  if (ang == 0) {
    int px = whole(x), py = whole(y), pw = whole(w), ph = whole(h);
    if (px < -480 || px > 480 || py < -632 || py > 632) return;
    int x0 = px - (pw >> 1), x1 = px + ((pw + 1) >> 1);
    int y0 = py - (ph >> 1), y1 = py + ((ph + 1) >> 1);
    s.p[0] = (VDP1_POINT){ x0, y0 };
    s.p[1] = (VDP1_POINT){ x1, y0 };
    s.p[2] = (VDP1_POINT){ x1, y1 };
    s.p[3] = (VDP1_POINT){ x0, y1 };
  } else {
    int32_t sn, cs, cx[4], cy[4];
    sprite_sincos(ang, &sn, &cs);
    int32_t wc = hi((int64_t)w * cs), ws = hi((int64_t)w * sn);
    int32_t hc = hi((int64_t)h * cs), hs = hi((int64_t)h * sn);
    VDP1_POINT c[4];
    cx[0] = x - (wc >> 1) + (hs >> 1); cy[0] = y - (hc >> 1) - (ws >> 1);
    cx[1] = cx[0] + wc;                cy[1] = cy[0] + ws;
    cx[2] = cx[1] - hs;                cy[2] = cy[1] + hc;
    cx[3] = cx[2] - wc;                cy[3] = cy[2] - ws;
    for (int i = 0; i < 4; i++) {
      if (!in_range(cx[i], cy[i])) return;
      c[i] = (VDP1_POINT){ whole(cx[i]), whole(cy[i]) };
    }
    put_rotated(&s, c);
  }
  for (int i = 0; i < 4; i++) { s.p[i].x += SCREEN_W / 2; s.p[i].y += SCREEN_H / 2; }
  l->s[l->n++] = s;
}

void slDMACopy(void *src, void *dst, Uint32 size)
{
  memcpy(dst, src, size);
}

static int by_depth(const void *a, const void *b)
{
  const SPRITE *p = a, *q = b;
  return p->z != q->z ? (p->z < q->z) - (p->z > q->z) : p->n - q->n;
}

/* <late>: the field meant for this list has already gone by */
void video_end_frame(int late)
{
  if (!late) {
    next_list = 1;
    return;
  }
  lists[1] = lists[0];
  lists[0].n = 0;
}

/* ---- text ---- */

#define CELL(c) ((Uint16)((c) * 2)) /* SGL text cells are 2 units each */

void *slLocate(Uint16 x, Uint16 y)
{
  return &text[0][0] + (y * TEXT_COLS + x) % (TEXT_ROWS * TEXT_COLS - 64);
}

void slPrint(char *str, void *adr)
{
  Uint16 *p = adr;
  while (*str) *p++ = CELL((Uint8)*str++);
}

/* Sign, 5 digits, dot, up to 5 decimals; zeros at both ends are left blank.
 * SGL prints the fifth decimal one too low, which shows on the title screen. */
void slPrintFX(FIXED v, void *adr)
{
  static const Uint16 bits[5][8] = {
    { 0, 2, 3, 5, 6, 8, 9, 11 }, { 0, 12, 24, 36, 49, 61, 73, 85 },
    { 0, 98, 195, 293, 391, 489, 586, 684 },
    { 0, 781, 1563, 2344, 3125, 3906, 4688, 5469 },
    { 0, 6250, 12500, 18750, 25000, 31250, 37500, 43750 } };
  Uint16 *p = adr, sign = v < 0 ? CELL('-') : 0;
  Uint32 u = v < 0 ? -(Uint32)v : (Uint32)v;
  int i = 5, div;
  Uint32 n = u >> 16;

  p[i--] = CELL('0' + n % 10);
  for (n /= 10; n; n /= 10) p[i--] = CELL('0' + n % 10);
  p[i--] = sign;
  while (i >= 0) p[i--] = 0;

  p[6] = CELL('.');
  n = u & 0x8000 ? 50000 : 0;
  for (i = 0; i < 5; i++) n += bits[i][(u >> (3 * i)) & 7];
  for (i = 7, div = 10000; i < 11; i++, div /= 10) {
    p[i] = i == 7 || n ? CELL('0' + n / div) : 0;
    n %= div;
  }
  p[11] = n ? CELL('0' + n - 1) : 0;
}

void slPrintHex(Uint32 v, void *adr)
{
  Uint16 *p = adr;
  int i = 7;
  do p[i--] = CELL("0123456789ABCDEF"[v & 15]); while ((v >>= 4) && i >= 0);
  while (i >= 0) p[i--] = 0;
}

/* ---- screen ---- */

void slTVOn(void) { tv_on = 1; tv_blank = 1; }
void slTVOff(void) { tv_on = 0; }

void slScrPosNbg1(FIXED x, FIXED y)
{
  scroll_x = whole(x);
  scroll_y = whole(y);
}

void slBMPut(Sint16 x1, Sint16 y1, Sint16 x2, Sint16 y2, Uint8 *pic)
{
  (void)x1; (void)y1; (void)x2; (void)y2; /* always the full screen */
  for (int y = 0; y < SCREEN_H; y++)
    memcpy(bitmap[y + PICTURE_LINE], pic + video_picture_offset + y * SCREEN_W, SCREEN_W);
  sys_stall(WAIT_DRAW_PICTURE);
}

/* from back to front: background, sprites, text */
void video_compose(uint16_t out[SCREEN_H][SCREEN_W])
{
  SPRITE_LIST *l = &lists[SPRITE_DELAY];

  /* move on by one field; without a new list, the last one stays on screen */
  for (int i = SPRITE_DELAY; i > 1; i--) lists[i] = lists[i - 1];
  if (next_list) {
    lists[1] = lists[0];
    lists[0].n = 0;
    next_list = 0;
  }

  memset(out, 0, sizeof(uint16_t) * SCREEN_H * SCREEN_W);
  if (!tv_on || tv_blank) { tv_blank = 0; return; }

  for (int y = 0; y < SCREEN_H; y++)
    for (int x = 0; x < SCREEN_W; x++) {
      Uint8 c = bitmap[(unsigned)(y + scroll_y) % BITMAP_H][(unsigned)(x + scroll_x) % BITMAP_W];
      out[y][x] = c ? vdp2_cram[256 + c] & 0x7fff : 0;
    }

  vdp1_begin();
  qsort(l->s, l->n, sizeof l->s[0], by_depth);
  for (int i = 0; i < l->n; i++) {
    SPRITE *s = &l->s[i];
    vdp1_draw(out, vdp1_vram + s->cg * 4, s->w, s->h, s->flip, s->p);
  }

  for (int y = 0; y < SCREEN_H; y++)
    for (int x = 0; x < SCREEN_W; x++, out[y][x - 1] &= 0x7fff)
      if (sgl_font[(text[y / 8][x / 8] / 2) & 127][y % 8] & (0x80 >> (x % 8))) out[y][x] = 0x7fff;
}
