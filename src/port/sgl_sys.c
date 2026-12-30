/* SGL system functions: frame loop and pads. */
#include <stdio.h>

#include "SGL.H"
#include "platform.h"
#include "sgl_math.h"
#include "sgl_port.h"

#define LATE 1000
#define PERIPHERALS 30 /* 15 per port: a multitap and its spare slots */

static PerDigital peripheral[PERIPHERALS];
PerDigital *Smpc_Peripheral = peripheral;

/* same numbering as p_pad[] in the game: two multitaps of six pads */
static const Uint8 slot_to_peripheral[PAD_SLOTS] = { 0, 1, 2, 3, 4, 5, 15, 16, 17, 18, 19, 20 };

/* measured on the Saturn version, in fields (see WAIT_ constants) */
static const int wait_fields[WAIT_KINDS] = { 14, 22, 10, 1, 3, 30 };
int sys_fast_load;
static int late; /* the next slSynch returns at once */
const char *sys_wait_script; /* for tests: durations to use instead, in order */

int sys_wait_length(int kind)
{
  int n, len;
  if (sys_wait_script && sscanf(sys_wait_script, "%d%n", &n, &len) == 1) {
    sys_wait_script += len;
    return n;
  }
  return sys_fast_load ? 0 : wait_fields[kind];
}

void sys_field(void)
{
  static uint16_t screen[SCREEN_H][SCREEN_W];
  uint16_t pads[PAD_SLOTS] = { 0 };

  video_compose(screen);
  plat_field(screen, pads);
  for (int i = 0; i < PAD_SLOTS; i++) {
    PerDigital *p = &peripheral[slot_to_peripheral[i]];
    Uint16 before = ~p->data;
    p->id = 0x02;
    p->data = ~pads[i];
    p->push = ~(pads[i] & ~before);
    p->pull = ~(before & ~pads[i]);
  }
}

void sys_stall_fields(int n)
{
  late = n >= LATE; /* only in test scripts: it depends on the CD drive */
  for (n %= LATE; n > 0; n--) sys_field();
}

void sys_stall(int kind)
{
  int n = sys_wait_length(kind);
  sys_stall_fields(n);
  /* the field was over when the backup library returned: no wait after it */
  if (kind == WAIT_SAVE && n > 0) late = 1;
}

void slInitSystem(Uint16 mode, TEXTURE *tex, Sint8 rate)
{
  (void)mode; (void)tex; (void)rate;
  for (int i = 0; i < PERIPHERALS; i++) {
    peripheral[i].id = 0xff;
    peripheral[i].data = peripheral[i].push = peripheral[i].pull = 0xffff;
  }
  /* SGL waits for a few frames here, and draws a random number at each */
  for (int i = 0; i < 4; i++) slSynch();
}

void slSynch(void)
{
  slRandom();
  video_end_frame(late);
  if (!late) sys_field();
  late = 0;
}
