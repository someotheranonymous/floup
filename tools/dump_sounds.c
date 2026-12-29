/* Write the six game sound effects as WAV files: dump_sounds <directory> */
#include <stdio.h>
#include <stdlib.h>
#include "../src/port/sndbank.h"

typedef uint32_t Uint32;
#include "sound_data.inc"

static void le(FILE *f, uint32_t v, int n) { while (n--) { fputc(v & 255, f); v >>= 8; } }

int main(int argc, char **argv) {
  static const char *names[] = {"lespin", "birth", "death", "good", "bad", "bing"};
  int s;
  if (argc != 2) { fprintf(stderr, "usage: %s directory\n", argv[0]); return 2; }
  for (s = 0; s < 6; s++) {
    char path[1024];
    size_t n, i;
    FILE *f;
    int16_t *pcm = sndbank_decode((const uint8_t *)sound_map, sizeof sound_map,
                                  (const uint8_t *)sound_dat, sizeof sound_dat, s, &n);
    if (!pcm) { fprintf(stderr, "cannot decode %s\n", names[s]); return 1; }
    snprintf(path, sizeof path, "%s/%s.wav", argv[1], names[s]);
    if (!(f = fopen(path, "wb"))) { perror(path); return 1; }
    fputs("RIFF", f); le(f, 36 + 2 * n, 4); fputs("WAVEfmt ", f);
    le(f, 16, 4); le(f, 1, 2); le(f, 1, 2); le(f, SNDBANK_RATE, 4);
    le(f, SNDBANK_RATE * 2, 4); le(f, 2, 2); le(f, 16, 2);
    fputs("data", f); le(f, 2 * n, 4);
    for (i = 0; i < n; i++) le(f, (uint16_t)pcm[i], 2);
    if (fclose(f)) { perror(path); return 1; }
    printf("%-7s %6zu frames %.3f s\n", names[s], n, n / (double)SNDBANK_RATE);
    free(pcm);
  }
  return 0;
}
