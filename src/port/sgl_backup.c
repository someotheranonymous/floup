/* Saturn backup memory functions.
 *
 * BUP_Stat returns 0 when the memory is usable, but persist.c only reads and
 * writes its save when the result is not 0. So the Saturn version never saves
 * its options, and neither does this one: these functions only answer the way
 * a formatted Saturn does. */
#include "SEGA_BUP.H"
#include "sgl_port.h"

static SmpcStatus status;
SmpcStatus *Smpc_Status = &status;

void BUP_Init(Uint32 *lib, Uint32 *work, BupConfig *conf) { (void)lib; (void)work; (void)conf; }
Sint32 BUP_Stat(Uint32 dev, Uint32 size, BupStat *st)
{
  (void)dev; (void)size; (void)st;
  sys_stall(WAIT_SAVE);
  return 0;
}
Sint32 BUP_Format(Uint32 dev) { (void)dev; return 0; }
Sint32 BUP_Delete(Uint32 dev, Uint8 *name) { (void)dev; (void)name; return 0; }
Uint32 BUP_SetDate(BupDate *d) { (void)d; return 0; }
Sint32 BUP_Read(Uint32 dev, Uint8 *name, Uint8 *data) { (void)dev; (void)name; (void)data; return BUP_NOT_FOUND; }
Sint32 BUP_Write(Uint32 dev, BupDir *dir, Uint8 *data, Uint8 sw) { (void)dev; (void)dir; (void)data; (void)sw; return 0; }
