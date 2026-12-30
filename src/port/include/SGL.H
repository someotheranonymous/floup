/* The part of Sega's SGL that the game uses, for native builds.
 * Names and values follow the SGL interface; the code behind is in src/port. */
#ifndef PORT_SGL_H
#define PORT_SGL_H

#include <stdint.h>
#include <stddef.h>

typedef uint8_t Uint8;   typedef int8_t Sint8;
typedef uint16_t Uint16; typedef int16_t Sint16;
typedef uint32_t Uint32; typedef int32_t Sint32;
typedef Sint32 FIXED;
typedef Sint16 ANGLE;

enum { X, Y, Z, S, XYZS };
#define XY  2
#define XYZ 3

#define toFIXED(a)  ((FIXED)(65536.0 * (a)))
#define DEGtoANG(d) ((ANGLE)((65536.0 * (d)) / 360.0))
enum { FALSE, TRUE };
#define OFF 0
#define ON  1

/* maths: src/port/sgl_math.c */
FIXED slMulFX(FIXED a, FIXED b);
FIXED slDivFX(FIXED divisor, FIXED dividend);
FIXED slSquartFX(FIXED v);
FIXED slSin(ANGLE a);
FIXED slCos(ANGLE a);
FIXED slRandom(void);

/* sprites */
typedef struct { Uint16 Hsize, Vsize, CGadr, HVsize; } TEXTURE;
typedef struct { Uint16 texno, cmode; void *pcsrc; } PICTURE;
typedef struct { Uint16 texno, atrb, colno, gstb, dir; } SPR_ATTR;

#define COL_32K    1
#define CL32KRGB   (5 << 3)
#define ECdis      (1 << 7)
#define No_Palet   0
#define No_Gouraud 0
#define sprNoflip  0
#define SPR_ATTRIBUTE(t, c, g, a, d) { t, a, c, g, d }
#define cgaddress  0x10000
#define TEXDEF(h, v, presize) \
  { h, v, (cgaddress + (((presize) * 4) >> COL_32K)) / 8, (((h) & 0x1f8) << 5 | (v)) }
#define PICDEF(texno, cmode, pcsrc) { (Uint16)(texno), (Uint16)(cmode), (void *)(pcsrc) }

extern Uint16 vdp1_vram[0x40000];
#define SpriteVRAM ((uintptr_t)vdp1_vram)
void slDispSprite(FIXED *pos, SPR_ATTR *attr, ANGLE ang);
void slDMACopy(void *src, void *dst, Uint32 size);

/* text layer */
void *slLocate(Uint16 x, Uint16 y);
void slPrint(char *str, void *adr);
void slPrintFX(FIXED v, void *adr);
void slPrintHex(Uint32 v, void *adr);

/* screen */
#define TV_320x240   1
#define CRM16_1024   0
#define COL_TYPE_256 0x10
#define CHAR_SIZE_1x1 0
#define NBG0ON (1 << 0)
#define NBG1ON (1 << 1)
#define bmNBG1 0
#define BM_512x256 2
extern Uint16 vdp2_cram[2048];
#define VDP2_COLRAM  ((uintptr_t)vdp2_cram)
#define VDP2_VRAM_A0 ((uintptr_t)0x25e00000)
#define VDP2_VRAM_A1 ((uintptr_t)0x25e20000)
#define VDP2_VRAM_B0 ((uintptr_t)0x25e40000)
#define VDP2_VRAM_B1 ((uintptr_t)0x25e60000)
void slInitSystem(Uint16 mode, TEXTURE *tex, Sint8 rate);
void slSynch(void);
void slTVOn(void);
void slTVOff(void);
void slScrPosNbg1(FIXED x, FIXED y);
/* slBMPut reads from <pic> + this many bytes. On the Saturn it needs an address
 * multiple of 4, and rounds others up. */
extern int video_picture_offset;
void slBMPut(Sint16 x1, Sint16 y1, Sint16 x2, Sint16 y2, Uint8 *pic);
#define slColRAMMode(mode)          ((void)0)
#define slBack1ColSet(adr, col)     ((void)0)
#define slColRAMOffsetNbg1(ofs)     ((void)0)
#define slCharNbg1(type, size)      ((void)0)
#define slMapNbg1(a, b, c, d)       ((void)0)
#define slBMPaletteNbg1(pal)        ((void)0)
#define slInitBitMap(scrn, sz, adr) ((void)0)
#define slBitMapBase(x, y)          ((void)0)
#define slScrAutoDisp(mask)         ((void)0)

/* pads: buttons are active low, "push" holds the newly pressed ones */
typedef struct { Uint8 id, ext; Uint16 data, push, pull; Uint32 dummy2[4]; } PerDigital;
extern PerDigital *Smpc_Peripheral;
#define PER_DGT_KR (1 << 15)
#define PER_DGT_KL (1 << 14)
#define PER_DGT_KD (1 << 13)
#define PER_DGT_KU (1 << 12)
#define PER_DGT_ST (1 << 11)
#define PER_DGT_TA (1 << 10)
#define PER_DGT_TC (1 << 9)
#define PER_DGT_TB (1 << 8)
#define PER_DGT_TR (1 << 7)
#define PER_DGT_TX (1 << 6)
#define PER_DGT_TY (1 << 5)
#define PER_DGT_TZ (1 << 4)
#define PER_DGT_TL (1 << 3)

#endif
