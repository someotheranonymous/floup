/* SGL CD functions, reading from the data directory instead. */
#include <stdio.h>
#include <string.h>

#include "SGL_CD.H"
#include "SEGA_CDC.H"
#include "platform.h"
#include "sgl_port.h"

static int playing;
static struct cd_file { FILE *f; long size; int polls; } file;

Sint32 slCdInit(Sint32 nfile, void *work)
{
  (void)nfile; (void)work;
  if (playing) { /* the music goes on for a moment, then the drive stops */
    int n = sys_wait_length(WAIT_CD_STOP), before = n < 20 ? n : 20;
    sys_stall_fields(before);
    plat_music(0);
    playing = 0;
    sys_stall_fields(n - before);
  } else {
    sys_stall(WAIT_CD_INIT);
  }
  return 1;
}

Sint32 slCdChgDir(char *name) { (void)name; return 0; }
char *GFS_IdToName(Sint32 id) { (void)id; return ""; }

CDHN slCdOpen(char *name, CDKEY *key)
{
  (void)key;
  file.f = fopen(plat_data_path(name), "rb");
  if (!file.f) {
    fprintf(stderr, "floupix: cannot open %s\n", plat_data_path(name));
    return NULL;
  }
  fseek(file.f, 0, SEEK_END);
  file.size = ftell(file.f);
  rewind(file.f);
  return &file;
}

Sint32 slCdLoadFile(CDHN f, CDBUF *buf)
{
  /* sizes are in sectors, but the game's buffers are only as large as the files */
  size_t max = (size_t)buf[0].trans.copy.size * CDBUF_FORM1;
  size_t want = (size_t)f->size < max ? (size_t)f->size : max;
  if (fread(buf[0].trans.copy.addr, 1, want, f->f) != want)
    fprintf(stderr, "floupix: short read\n");
  fclose(f->f);
  f->polls = sys_wait_length(f->size > 512 ? WAIT_READ_PICTURE : WAIT_READ_PALETTE);
  return 0;
}

Sint32 slCdGetStatus(CDHN f, Sint32 *len)
{
  (void)len;
  return --f->polls > 0 ? CDSTAT_DOING : CDSTAT_COMPLETED;
}

Sint32 CDC_CdPlay(CdcPly *ply)
{
  plat_music(CDC_PLY_STNO(ply));
  playing = 1;
  return 0;
}
