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

//g_camera.cpp
#include "g_local.h"
#include "../cgame/cg_camera.h"
#include "g_functions.h"

//-------------------------------------------------
//	Bezier camera stuff
//-------------------------------------------------

static void cam_point_link(gentity_t* ent)
{}

static void cam_ctrl_point_link(gentity_t* ent)
{
	/*	gentity_t	*target2 = NULL;

		target2 = G_Find( NULL, FOFS(targetname), ent->target2 );

		if ( !target2 )
		{
			// Bah, you fool!  Target2 not found
			Com_Printf( "cam_point_link: target2 specified but not found: %s\n", ent->target2 );
			G_FreeEntity( ent );
			return;
		}

		// Store the control point here
		VectorCopy( target2->s.origin, ent->pos1 );

		//---------------------
		if ( ent->target )
		{
			gentity_t	*target = NULL;

			target = G_Find( NULL, FOFS(targetname), ent->target );

			if ( !target )
			{
				// Bah, you fool!  Target not found
				Com_Printf( "cam_point_link: target specified but not found: %s\n", ent->target );
				G_FreeEntity( ent );
				return;
			}

			ent->nextTrain = target;
		}
	*/
}

/*QUAK-ED cam_point (0.25 0 0.5) (-2 -2 -2) (2 2 2)
Under development -- DONT USE ME!!!!!
A camera point used to construct a camera bezier path

Every cam_point MUST be targeted (target2) at one and only one control point
*/
static void SP_cam_point(gentity_t* ent)
{
	/*	if ( !ent->target2 )
		{
			// Bah, you fool!  Target2 not found so we have no idea how to make the curve
			Com_Printf( "cam_point_link: target2 was required but not found\n" );
			G_FreeEntity( ent );
			return;
		}

		// The thing we are targeting may not be spawned in yet so, wait a bit to try and link to it
		ent->e_ThinkFunc = thinkF_cam_ctrl_point_link;
		ent->nextthink = level.time + 200;

		// Save our position and link us up!
		G_SetOrigin( ent, ent->s.origin );
		gi.linkentity( ent );
	*/
}