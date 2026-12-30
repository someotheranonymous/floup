/* sound effects (src/port/sgl_sound.c); the MIDI test in sound.c is unused */
#ifndef PORT_SEGA_SND_H
#define PORT_SEGA_SND_H
#include "SGL.H"
/* where the game copies its sounds */
extern Uint8 sound_ram[0x80000];
#define SoundSeqBuf ((uintptr_t)sound_ram)
void slInitSound(void *drv, Uint32 drvsz, Uint8 *map, Uint32 mapsz);
void slSequenceOn(Uint16 seq, Uint8 prio, Uint8 vol, Sint8 pan);
#define SND_ChgMap(a) ((void)0)
#define SND_ChgMix(a, b) ((void)0)
#define SND_SetTlVl(a) ((void)0)
#define SND_CtrlDirMidi(a, b, c, d, e, f) ((void)0)
#endif
