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

// cgi_names.h -- SP's names of the engine calls of the client game, for the files in shared/cgame: MP's are in trap.
#pragma once

#ifndef SP_GAME
#define cgi_AddCommand trap->AddCommand
#define cgi_Argc trap->Cmd_Argc
#define cgi_Argv trap->Cmd_Argv
#define cgi_CM_LoadMap trap->CM_LoadMap
#define cgi_CM_NumInlineModels trap->CM_NumInlineModels
#define cgi_Cvar_Register trap->Cvar_Register
#define cgi_Cvar_Set trap->Cvar_Set
#define cgi_Cvar_Update trap->Cvar_Update
#define cgi_FS_FCloseFile trap->FS_Close
#define cgi_FS_FOpenFile trap->FS_Open
#define cgi_GetCurrentCmdNumber trap->GetCurrentCmdNumber
#define cgi_GetCurrentSnapshotNumber trap->GetCurrentSnapshotNumber
#define cgi_GetDefaultState trap->GetDefaultState
#define cgi_GetGameState trap->GetGameState
#define cgi_GetServerCommand trap->GetServerCommand
#define cgi_GetUserCmd trap->GetUserCmd
#define cgi_Milliseconds trap->Milliseconds
#define cgi_R_AddLightToScene trap->R_AddLightToScene
#define cgi_R_AddRefEntityToScene trap->R_AddRefEntityToScene
#define cgi_R_ClearScene trap->R_ClearScene
#define cgi_R_DrawStretchPic trap->R_DrawStretchPic
#define cgi_R_LoadWorldMap trap->R_LoadWorld
#define cgi_R_ModelBounds trap->R_ModelBounds
#define cgi_R_RegisterModel trap->R_RegisterModel
#define cgi_R_RegisterShader trap->R_RegisterShader
#define cgi_R_RegisterShaderNoMip trap->R_RegisterShaderNoMip
#define cgi_R_RenderScene trap->R_RenderScene
#define cgi_R_SetColor trap->R_SetColor
#define cgi_S_AddLoopingSound trap->S_AddLoopingSound
#define cgi_S_RegisterSound trap->S_RegisterSound
#define cgi_S_StartLocalSound trap->S_StartLocalSound
#define cgi_S_StartSound trap->S_StartSound
#define cgi_S_UpdateEntityPosition trap->S_UpdateEntityPosition
#define cgi_SendClientCommand trap->SendClientCommand
#define cgi_SendConsoleCommand trap->SendConsoleCommand
#endif
