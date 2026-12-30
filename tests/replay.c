/* Runs the game without a window, from a script, and writes what it shows.
 *
 * replay <dir with data> <pads> <waits> <fields> <first> <last> <out>
 *   pads:  lines "field slot buttons" (PER_DGT_ bits held from that field on)
 *   waits: durations to use for the CD waits, in order, or - for the defaults
 *   out:   for each field from first to last: number, random state, picture;
 *          <out>.rnd gets the random state of all fields */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "platform.h"

extern uint32_t sgl_random_state(void);
static FILE *fp_pads, *out, *rnd;
static int field, last_field, from, to, nf, ns, nb, have;
static uint16_t held[PAD_SLOTS];
static const char *dir;

void plat_field(uint16_t screen[SCREEN_H][SCREEN_W], uint16_t pads[PAD_SLOTS])
{
  uint32_t r = sgl_random_state();
  fwrite(&r, 4, 1, rnd);
  if (field >= from && field <= to) {
    uint32_t h[2] = { field, r };
    fwrite(h, 4, 2, out);
    fwrite(screen, 2, SCREEN_H * SCREEN_W, out);
  }
  if (field++ >= last_field) exit(0);
  for (;;) {
    if (!have) have = fp_pads && fscanf(fp_pads, "%d %d %i", &nf, &ns, &nb) == 3;
    if (!have || nf > field) break;
    held[ns] = nb;
    have = 0;
  }
  memcpy(pads, held, sizeof held);
}

void plat_sound(int num, const int16_t *pcm, size_t frames)
{
  (void)pcm; (void)frames;
  fprintf(stderr, "%d sound %d\n", field, num);
}
void plat_music(int track) { fprintf(stderr, "%d music %d\n", field, track); }

const char *plat_data_path(const char *name)
{
  static char path[1024];
  snprintf(path, sizeof path, "%s/%s", dir, name);
  return path;
}

int main(int argc, char **argv)
{
  extern const char *sys_wait_script;
  if (argc != 8) { fprintf(stderr, "see the comment in tests/replay.c\n"); return 1; }
  dir = argv[1];
  fp_pads = fopen(argv[2], "r");
  if (strcmp(argv[3], "-")) sys_wait_script = argv[3];
  last_field = atoi(argv[4]);
  from = atoi(argv[5]);
  to = atoi(argv[6]);
  out = fopen(argv[7], "wb");
  char name[1024];
  snprintf(name, sizeof name, "%s.rnd", argv[7]);
  rnd = fopen(name, "wb");
  if (!out || !rnd) return 1;
  ss_main();
  return 0;
}
