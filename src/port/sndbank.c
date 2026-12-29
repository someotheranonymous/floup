#include "sndbank.h"
#include <stdlib.h>

#define SOUND_RAM_BASE 0xb000u
#define VOICE_HEADER   4u
#define LAYER_SIZE     32u

typedef struct { const uint8_t *p; size_t n; } SPAN;

static uint32_t be16(const uint8_t *p) { return (uint32_t)p[0] << 8 | p[1]; }
static uint32_t be32(const uint8_t *p) { return be16(p) << 16 | be16(p + 2); }

/* Map entries: type (4 bits), id (4 bits), address (24 bits), size (32 bits). */
static int find_bank(const uint8_t *map, size_t map_size, const uint8_t *dat,
                     size_t dat_size, unsigned type, SPAN *out) {
  size_t i;
  for (i = 0; i + 8 <= map_size && map[i] != 0xff; i += 8) {
    uint32_t addr = be32(map + i) & 0xffffff, size = be32(map + i + 4);
    if ((unsigned)(map[i] >> 4) != type) continue;
    if (addr < SOUND_RAM_BASE) return 0;
    addr -= SOUND_RAM_BASE;
    if (addr > dat_size || size > dat_size - addr) return 0;
    out->p = dat + addr;
    out->n = size;
    return 1;
  }
  return 0;
}

/* First note of the sequence: its voice, and its gate time in PCM frames. */
static int read_sequence(SPAN s, int seq, unsigned *voice, size_t *gate_frames) {
  static const unsigned gate_ext[4] = {0x200, 0x800, 0x1000, 0x2000};
  uint32_t pos, res, tempo, gate = 0;
  if (s.n < 2 || seq < 0 || (uint32_t)seq >= be16(s.p)) return 0;
  if (2 + 4 * ((size_t)seq + 1) > s.n) return 0;
  pos = be32(s.p + 2 + 4 * seq);
  if (pos > s.n || s.n - pos < 16) return 0;
  res = be16(s.p + pos);
  tempo = be32(s.p + pos + 12);
  pos += be16(s.p + pos + 4);
  *voice = 0;
  while (pos + 5 <= s.n) {
    uint8_t c = s.p[pos];
    if (c < 0x80) {
      gate += s.p[pos + 3] + ((c & 0x20) ? 256 : 0);
      if (!res) return 0;
      *gate_frames = (size_t)((uint64_t)gate * tempo * SNDBANK_RATE
                              / ((uint64_t)res * 1000000));
      return 1;
    }
    if (c >= 0x88 && c <= 0x8b) { gate += gate_ext[c - 0x88]; pos += 1; }
    else if (c >= 0x8c && c <= 0x8f) pos += 1;
    else if (c >= 0xb0 && c <= 0xbf) pos += 4;
    else if (c >= 0xc0 && c <= 0xcf) { *voice = s.p[pos + 1]; pos += 3; }
    else return 0;
  }
  return 0;
}

int16_t *sndbank_decode(const uint8_t *map, size_t map_size,
                        const uint8_t *dat, size_t dat_size,
                        int seq, size_t *frames) {
  SPAN tone, seqs;
  unsigned voice;
  size_t gate, n, i, off;
  uint32_t start;
  const uint8_t *layer;
  int16_t *pcm;

  if (!find_bank(map, map_size, dat, dat_size, 0, &tone)) return NULL;
  if (!find_bank(map, map_size, dat, dat_size, 1, &seqs)) return NULL;
  if (!read_sequence(seqs, seq, &voice, &gate)) return NULL;

  /* four 16-bit table offsets, then one 16-bit offset per voice */
  off = 8 + 2 * (size_t)voice;
  if (off + 2 > tone.n) return NULL;
  off = be16(tone.p + off);
  if (off + VOICE_HEADER + LAYER_SIZE > tone.n) return NULL;
  layer = tone.p + off + VOICE_HEADER;

  /* SCSP slot registers: only 16-bit samples without loop are used here */
  if (layer[3] & 0x70) return NULL;
  start = (uint32_t)(layer[3] & 0x0f) << 16 | be16(layer + 4);
  n = be16(layer + 8);
  if (start > tone.n || n > (tone.n - start) / 2) return NULL;
  if (n > gate) n = gate;

  pcm = malloc(n * sizeof *pcm);
  if (!pcm) return NULL;
  for (i = 0; i < n; i++) pcm[i] = (int16_t)be16(tone.p + start + 2 * i);
  *frames = n;
  return pcm;
}
