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

#include "SGL.H"

#define CD_TRACK_MIN     2
#define CD_TRACK_MAX     8
#define CD_TRACK_SYSIPHE 9
#define CD_TRACK_SYSIPHE_WIN 10

#define BACKGROUND_NB      23
#define BACKGROUND_FIRST    1
#define BACKGROUND_SYSIPHE 40
#define BACKGROUND_SYSIPHE_WINNER  41
#define HELP_SLIDE_IN_GAME 50
#define HELP_SLIDE_FIRST   51
#define HELP_SLIDE_NB      7

#define SPRITE_NB          35


#define MAX_TEAM_NB        3
#define MAX_NET_NB         2
//#define MAX_TEAM_PLAYER_NB 5
#define MAX_PLAYER_NB      12
#define MAX_BALL_NB        10
#define MAX_CIPIU_NB       MAX_PLAYER_NB
#define MASS_PLAYER        toFIXED(4.0)
#define MASS_BALL          toFIXED(3.5)//was 3

#define CIPIU_BONUS_TIMEOUT 3000 
















