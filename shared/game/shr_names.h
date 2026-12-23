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

// shr_names.h -- the names that differ between the SP game and the MP game, for the files in shared/ that both build.
//
// ent->SHR_currentOrigin is ent->currentOrigin in SP and ent->r.currentOrigin in MP, ps->SHR_forcePower is ps->forcePower
// and ps->fd.forcePower, SHR_CVAR(g_x).integer is g_x->integer and g_x.integer. Only spelling: nothing here does anything.
// The NPC code has more of these in g_npcshared.h.
#pragma once

#ifdef SP_GAME

// the type of client->playerTeam and enemyTeam
#define SHR_team_t team_t

// entity, player state
#define SHR_absmax absmax
#define SHR_absmin absmin
#define SHR_contents contents
#define SHR_currentAngles currentAngles
#define SHR_currentOrigin currentOrigin
#define SHR_lastOrigin lastOrigin
#define SHR_linked linked
#define SHR_maxs maxs
#define SHR_mins mins
#define SHR_svFlags svFlags
#define SHR_blockPoints blockPoints
#define SHR_forceJumpCharge forceJumpCharge
#define SHR_forceJumpZStart forceJumpZStart
#define SHR_forcePower forcePower
#define SHR_forcePowerDebounce forcePowerDebounce
#define SHR_forcePowerLevel forcePowerLevel
#define SHR_forcePowerMax forcePowerMax
#define SHR_forcePowersActive forcePowersActive
#define SHR_forcePowersKnown forcePowersKnown
#define SHR_forceRageRecoveryTime forceRageRecoveryTime
#define SHR_saberAnimLevel saberAnimLevel
#define SHR_legsAnimTimer legsAnimTimer
#define SHR_torsoAnimTimer torsoAnimTimer

#define SHR_modelindex modelindex
#define SHR_modelindex2 modelindex2

// callbacks (SP: function enums, MP: pointers)
#define SHR_SET_USE(ent, func) ((ent)->e_UseFunc = useF_##func)
#define SHR_SET_THINK(ent, func) ((ent)->e_ThinkFunc = thinkF_##func)
#define SHR_SET_TOUCH(ent, func) ((ent)->e_TouchFunc = touchF_##func)
#define SHR_SET_DIE(ent, func) ((ent)->e_DieFunc = dieF_##func)

// cvars, and a struct set to nothing at its declaration
#define SHR_CVAR(cv) (*(cv))
#define SHR_ZERO {}

// ps.friction: a value of a map or a script
#define SHR_FRICTION_TO_PS(value) (value)

// engine calls
#define SHR_Trace(tr, start, mins, maxs, end, pass, mask) \
	gi.trace((tr), (start), (mins), (maxs), (end), (pass), (mask), (EG2_Collision)0, 0)
#define SHR_AdjustAreaPortalState gi.AdjustAreaPortalState
#define SHR_Argc gi.argc
#define SHR_Cvar_VariableStringBuffer gi.Cvar_VariableStringBuffer
#define SHR_FS_Close gi.FS_FCloseFile
#define SHR_FS_Open gi.FS_FOpenFile
#define SHR_FS_Read gi.FS_Read
#define SHR_FS_Write gi.FS_Write
#define SHR_GetConfigstring gi.GetConfigstring
#define SHR_GetUserinfo gi.GetUserinfo
#define SHR_InPVS gi.inPVS
#define SHR_LinkEntity gi.linkentity
#define SHR_ModelIndex G_ModelIndex
#define SHR_PointContents gi.pointcontents
#define SHR_Print gi.Printf
#define SHR_SetBrushModel gi.SetBrushModel
#define SHR_SetConfigstring gi.SetConfigstring
#define SHR_Sound(ent, index) G_Sound((ent), (index))
#define SHR_UnlinkEntity gi.unlinkentity

#else // MP

#define SHR_team_t npcteam_t

#define SHR_absmax r.absmax
#define SHR_absmin r.absmin
#define SHR_contents r.contents
#define SHR_currentAngles r.currentAngles
#define SHR_currentOrigin r.currentOrigin
#define SHR_lastOrigin r.lastOrigin
#define SHR_linked r.linked
#define SHR_maxs r.maxs
#define SHR_mins r.mins
#define SHR_svFlags r.svFlags
#define SHR_blockPoints fd.blockPoints
#define SHR_forceJumpCharge fd.forceJumpCharge
#define SHR_forceJumpZStart fd.forceJumpZStart
#define SHR_forcePower fd.forcePower
#define SHR_forcePowerDebounce fd.forcePowerDebounce
#define SHR_forcePowerLevel fd.forcePowerLevel
#define SHR_forcePowerMax fd.forcePowerMax
#define SHR_forcePowersActive fd.forcePowersActive
#define SHR_forcePowersKnown fd.forcePowersKnown
#define SHR_forceRageRecoveryTime fd.forceRageRecoveryTime
#define SHR_saberAnimLevel fd.saberAnimLevel
#define SHR_legsAnimTimer legsTimer
#define SHR_torsoAnimTimer torsoTimer

#define SHR_modelindex modelIndex
#define SHR_modelindex2 model_index2

#define SHR_SET_USE(ent, func) ((ent)->use = (func))
#define SHR_SET_THINK(ent, func) ((ent)->think = (func))
#define SHR_SET_TOUCH(ent, func) ((ent)->touch = (func))
#define SHR_SET_DIE(ent, func) ((ent)->die = (func))

#define SHR_CVAR(cv) (cv)
#define SHR_ZERO { 0 }

// ps.friction in MP: 0 is "nobody set one" (6, as SP starts with), so no friction at all has a value of its own
#define PS_FRICTION_NONE 255
#define SHR_FRICTION_TO_PS(value) ((value) > 0 ? (value) : PS_FRICTION_NONE)
#define SHR_FRICTION_FROM_PS(value) ((value) == 0 ? 6 : (value) == PS_FRICTION_NONE ? 0 : (value))

#define SHR_Trace(tr, start, mins, maxs, end, pass, mask) \
	trap->Trace((tr), (start), (mins), (maxs), (end), (pass), (mask), qfalse, 0, 0)
#define SHR_AdjustAreaPortalState(e, open) trap->AdjustAreaPortalState((sharedEntity_t*)(e), (open))
#define SHR_Argc trap->Argc
#define SHR_Cvar_VariableStringBuffer trap->Cvar_VariableStringBuffer
#define SHR_FS_Close trap->FS_Close
#define SHR_FS_Open trap->FS_Open
#define SHR_FS_Read trap->FS_Read
#define SHR_FS_Write trap->FS_Write
#define SHR_GetConfigstring trap->GetConfigstring
#define SHR_GetUserinfo trap->GetUserinfo
#define SHR_InPVS trap->InPVS
#define SHR_LinkEntity(e) trap->LinkEntity((sharedEntity_t*)(e))
#define SHR_ModelIndex G_model_index
#define SHR_PointContents trap->PointContents
#define SHR_Print trap->Print
#define SHR_SetBrushModel(e, name) trap->SetBrushModel((sharedEntity_t*)(e), (name))
#define SHR_SetConfigstring trap->SetConfigstring
#define SHR_Sound(ent, index) G_Sound((ent), CHAN_AUTO, (index))
#define SHR_UnlinkEntity(e) trap->UnlinkEntity((sharedEntity_t*)(e))

#endif
