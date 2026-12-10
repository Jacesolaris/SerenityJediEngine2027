/*
===========================================================================
Copyright (C) 2026, MovieDuels contributors

This file is part of the MovieDuels source code (based on OpenJK).

This program is free software; you can redistribute it and/or modify it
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

// cl_voip.h -- (DH 2026-12-07) MP voice chat, client side (cl_voip.cpp)

#pragma once

#include "qcommon/qcommon.h"

struct portable_samplepair_s;

void CL_VoipInit(void);
void CL_VoipShutdown(void);
void CL_VoipDisconnect(void);
void CL_VoipFrame(void); // record, clean, encode (before CL_SendCmd)
void CL_VoipSystemInfo(const char* systemInfo); // does the server pass voice on
void CL_VoipWritePacket(msg_t* msg); // clc_voip into the client packet
void CL_VoipParse(msg_t* msg); // svc_voip from the server

// the software mixer: lowers the game while someone talks and adds the voices (S_PaintChannels)
void S_VoipPaint(struct portable_samplepair_s* buffer, int startTime, int endTime);
