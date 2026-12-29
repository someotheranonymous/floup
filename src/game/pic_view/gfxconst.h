/*

floupix ping pong - A multiplayer game for saturn
Copyright (C) 2004 SSMTF

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PATICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; if not, write to the Free Software
Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA

*/

#define		NBG1_CEL_ADR		( VDP2_VRAM_A1 + 0x02000 )
#define		NBG2_CEL_ADR		( VDP2_VRAM_A0 + 0x02000 )
#define		NBG3_CEL_ADR		( VDP2_VRAM_B0 + 0x00000 )

#define		NBG1_MAP_ADR		( VDP2_VRAM_B1 + 0x12000 )
#define		NBG2_MAP_ADR		( VDP2_VRAM_B1 + 0x14000 )
#define		NBG3_MAP_ADR		( VDP2_VRAM_B1 + 0x16000 )

#define		NBG1_COL_ADR		( VDP2_COLRAM + 0x00200 )
#define		NBG2_COL_ADR		( VDP2_COLRAM + 0x00400 )
#define		NBG3_COL_ADR		( VDP2_COLRAM + 0x00600 )
/*
#define		RBG0_CEL_ADR	(VDP2_VRAM_A0	)
#define		RBG0_MAP_ADR	(VDP2_VRAM_B0	)
#define		RBG0_COL_ADR	(VDP2_COLRAM	)
#define		RBG0_KTB_ADR	(VDP2_VRAM_A1	)

*/
#define		BACK_COL_ADR		( VDP2_VRAM_A1 + 0x1fffe )

#define     SystemWork      0x060ffc00              /* System Variable Address */
#define     SystemSize      (0x06100000-0x060ffc00) /* System Variable Size */
