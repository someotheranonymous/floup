/* CD audio playback request, as filled in by fl_cdda.c */
#ifndef PORT_SEGA_CDC_H
#define PORT_SEGA_CDC_H
#include "SGL.H"
typedef struct { Sint32 ptype; struct { struct { Uint8 tno, idx; } trkidx; } pbody; } CdcPos;
typedef struct { CdcPos start, end; Uint8 pmode; } CdcPly;
#define CDC_PTYPE_TNO 1
#define CDC_PLY_STYPE(p) ((p)->start.ptype)
#define CDC_PLY_STNO(p)  ((p)->start.pbody.trkidx.tno)
#define CDC_PLY_SIDX(p)  ((p)->start.pbody.trkidx.idx)
#define CDC_PLY_ETYPE(p) ((p)->end.ptype)
#define CDC_PLY_ETNO(p)  ((p)->end.pbody.trkidx.tno)
#define CDC_PLY_EIDX(p)  ((p)->end.pbody.trkidx.idx)
#define CDC_PLY_PMODE(p) ((p)->pmode)
#define CDC_CdInit(a, b, c, d) ((void)0)
#define slCDDAOn(l, r, pl, pr) ((void)0)
#define slSndVolume(v) ((void)0)
Sint32 CDC_CdPlay(CdcPly *ply);
#endif
