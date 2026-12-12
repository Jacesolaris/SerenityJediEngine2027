/*
===========================================================================
Copyright (C) 2000 - 2013, Raven Software, Inc.
Copyright (C) 2001 - 2013, Activision, Inc.
Copyright (C) 2013 - 2015, SerenityJediEngine2027 contributors

This file is part of the SerenityJediEngine2027 source code.

SerenityJediEngine2027 is free software; you can redistribute it and/or modify it
under the terms of the GNU General Public License version 2 as
published by the Free Software Foundation.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; if not, see <http://www.gnu.org/licenses/>.
===========================================================================
*/

#pragma once

void R_InitWorldEffects();
void R_ShutdownWorldEffects();
void RB_RenderWorldEffects(void);

void RE_WorldEffectCommand(const char* command);
void R_WorldEffect_f(void);
void R_SetWeatherEffect_f(void);
void R_WeatherEffect_f(void);

bool R_GetWindVector(vec3_t windVector, vec3_t atpoint);	// atpoint: + the local wind zones it is in (nullptr: global)
bool R_GetWindSpeed(float& windSpeed, vec3_t atpoint);
bool R_GetWindVectorAt(vec3_t windVector, vec3_t atpoint);
bool R_GetWindGusting(vec3_t atpoint);
bool R_IsOutside(vec3_t pos);
bool R_IsInsideMarked(vec3_t pos);
bool R_WeatherSkyAbove(const vec3_t pos);	// tr_ghoul2.cpp: open sky straight above (R_IsOutside on a map without weather brushes)

float R_IsOutsideCausingPain(vec3_t pos);

bool R_IsRaining();
//bool R_IsSnowing();
bool R_IsPuffing();
void RE_AddWeatherZone(vec3_t mins, vec3_t maxs);
