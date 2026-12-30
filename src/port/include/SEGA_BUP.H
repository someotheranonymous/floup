/* backup memory, kept in a file (src/port/sgl_backup.c) */
#ifndef PORT_SEGA_BUP_H
#define PORT_SEGA_BUP_H
#include "SGL.H"
#define BUP_UNFORMAT 2
#define BUP_NOT_FOUND 5
#define BUP_FRANCAIS 2
typedef struct { Uint16 unit_id, partition; } BupConfig;
typedef struct { Uint32 totalsize, totalblock, blocksize, freesize, freeblock, datanum; } BupStat;
typedef struct { Uint8 filename[12], comment[11], language; Uint32 date, datasize; Uint16 blocksize; } BupDir;
typedef struct { Uint8 year, month, day, time, min, week; } BupDate;
typedef struct { Uint16 year; Uint8 month, date, hour, minute, second; } SmpcDateTime;
typedef struct { SmpcDateTime rtc; } SmpcStatus;
extern SmpcStatus *Smpc_Status;
#define slResetDisable() ((void)0)
#define slResetEnable()  ((void)0)
#define slDec2Hex(v) (v)
void BUP_Init(Uint32 *lib, Uint32 *work, BupConfig *conf);
Sint32 BUP_Stat(Uint32 dev, Uint32 size, BupStat *st);
Sint32 BUP_Format(Uint32 dev);
Sint32 BUP_Read(Uint32 dev, Uint8 *name, Uint8 *data);
Sint32 BUP_Write(Uint32 dev, BupDir *dir, Uint8 *data, Uint8 sw);
Sint32 BUP_Delete(Uint32 dev, Uint8 *name);
Uint32 BUP_SetDate(BupDate *d);
#endif
