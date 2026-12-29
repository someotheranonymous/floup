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

typedef struct _FL_PICTURE {
  unsigned char bitfield[76800];//320*240];
  unsigned short palette[513];
} FL_PICTURE;

int fl_picture_load(FL_PICTURE* p,unsigned short prefix);
void fl_picture_display(FL_PICTURE* p);
void fl_picture_load_and_forget(unsigned short prefix);
