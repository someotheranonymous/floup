/* Shared between the parts of the SGL layer. */
#ifndef SGL_PORT_H
#define SGL_PORT_H
#include <stdint.h>
#include "vdp1.h"

void video_compose(uint16_t out[SCREEN_H][SCREEN_W]);
void video_end_frame(int late);
int32_t sgl_sin_table(int i);

/* one screen refresh, without going through the game loop */
void sys_field(void);
/* Moments where the Saturn is busy and the game stands still or polls. */
enum { WAIT_CD_INIT, WAIT_READ_PICTURE, WAIT_READ_PALETTE, WAIT_DRAW_PICTURE, WAIT_SAVE, WAIT_CD_STOP, WAIT_KINDS };
int sys_wait_length(int kind);
void sys_stall(int kind);
void sys_stall_fields(int n);
extern int sys_fast_load; /* skip all of these waits */
#endif
