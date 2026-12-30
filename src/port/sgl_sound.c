/* SGL sound effect functions: sequences are decoded to plain samples. */
#include "SEGA_SND.H"
#include "platform.h"
#include "sndbank.h"

#define SEQUENCES 6

Uint8 sound_ram[0x80000];
static Uint8 *sound_map_ptr;
static Uint32 sound_map_size;

void slInitSound(void *drv, Uint32 drvsz, Uint8 *map, Uint32 mapsz)
{
  (void)drv; (void)drvsz;
  sound_map_ptr = map;
  sound_map_size = mapsz;
}

/* the game always asks for full volume, centred */
void slSequenceOn(Uint16 seq, Uint8 prio, Uint8 vol, Sint8 pan)
{
  static int16_t *pcm[SEQUENCES];
  static size_t frames[SEQUENCES];
  int n = seq & 0xff;

  (void)prio; (void)vol; (void)pan;
  if (n >= SEQUENCES) return;
  if (!pcm[n]) pcm[n] = sndbank_decode(sound_map_ptr, sound_map_size, sound_ram, sizeof sound_ram, n, &frames[n]);
  if (pcm[n]) plat_sound(n, pcm[n], frames[n]);
}
