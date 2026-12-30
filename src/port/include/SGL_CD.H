/* CD file reading, served from the data directory (src/port/sgl_cd.c) */
#ifndef PORT_SGL_CD_H
#define PORT_SGL_CD_H
#include "SGL.H"
typedef struct cd_file *CDHN;
typedef struct { Uint8 cn, sm, ci; } CDKEY;
typedef struct {
  Sint32 type;
  union { struct { void *addr; Sint32 unit; Uint32 size; } copy; } trans;
} CDBUF;
enum { CDKEY_NONE = 0xff, CDKEY_TERM = 0xfe };
enum { CDBUF_COPY, CDBUF_TERM };
enum { CDBUF_FORM1 = 2048 };
enum { CDSTAT_PAUSE, CDSTAT_WAIT, CDSTAT_COMPLETED, CDSTAT_DOING };
#define SLCD_WORK_SIZE(n) 1
Sint32 slCdInit(Sint32 nfile, void *work);
Sint32 slCdChgDir(char *name);
CDHN slCdOpen(char *name, CDKEY *key);
Sint32 slCdLoadFile(CDHN f, CDBUF *buf);
Sint32 slCdGetStatus(CDHN f, Sint32 *len);
char *GFS_IdToName(Sint32 id);
#endif
