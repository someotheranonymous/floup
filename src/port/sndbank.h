/* Decoder for the Saturn tone bank and sequence bank in game/sounds. */
#ifndef SNDBANK_H
#define SNDBANK_H
#include <stddef.h>
#include <stdint.h>

#define SNDBANK_RATE 44100

/* Decode sequence <seq> to mono 16-bit PCM at SNDBANK_RATE.
 * Returns a malloc'ed buffer and its length in frames, or NULL. */
int16_t *sndbank_decode(const uint8_t *map, size_t map_size,
                        const uint8_t *dat, size_t dat_size,
                        int seq, size_t *frames);
#endif
