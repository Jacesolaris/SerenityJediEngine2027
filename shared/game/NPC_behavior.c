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

#include "game/shr_names.h"

#ifdef SP_GAME
//NPC_behavior.cpp
/*
FIXME - MCG:
These all need to make use of the snapshots.  Write something that can look for only specific
things in a snapshot or just go through the snapshot every frame and save the info in case
we need it...
*/

#include "qcommon/q_shared.h"
#include "cgame/cg_local.h"
#include "game/g_navigator.h"
#include "game/Q3_Interface.h"
#endif
//NPC_behavior.cpp
/*
FIXME - MCG:
These all need to make use of the snapshots.  Write something that can look for only specific
things in a snapshot or just go through the snapshot every frame and save the info in case
we need it...
*/

#include "game/b_local.h"
#ifdef SP_GAME
#include "game/g_functions.h"
#else
#include "game/NPC_steer.h"
#endif
#include "game/g_nav.h"

#ifdef SP_GAME
extern cvar_t* g_AIsurrender;
extern qboolean showBBoxes;
static vec3_t NPCDEBUG_BLUE = { 0.0, 0.0, 1.0 };
extern void CG_Cube(vec3_t mins, vec3_t maxs, vec3_t color, float alpha);
extern void NPC_CheckGetNewWeapon();
#else
#include "game/Q3_Interface.h"

extern qboolean showBBoxes;
extern vec3_t NPCDEBUG_BLUE;
extern void G_Cube(vec3_t mins, vec3_t maxs, vec3_t color, float alpha);
extern void NPC_CheckGetNewWeapon(void);
#endif
extern qboolean PM_InKnockDown(const playerState_t* ps);
extern void NPC_AimAdjust(int change);
#ifdef SP_GAME
extern qboolean g_standard_humanoid(gentity_t* self);
/*
 void NPC_BSAdvanceFight (void)

Advance towards your captureGoal and shoot anyone you can along the way.
*/
void NPC_BSAdvanceFight()
{
	//Make sure we're still headed where we want to capture
	if (NPCInfo->captureGoal)
	{
		NPC_SetMoveGoal(NPC, NPCInfo->captureGoal->currentOrigin, 16, qtrue);

		NPCInfo->goalTime = level.time + 100000;
	}

	NPC_CheckEnemy(qtrue, qfalse);

	//FIXME: Need melee code
	if (NPC->enemy)
	{
#else
extern qboolean NPC_SomeoneLookingAtMe(const gentity_t* ent);

void NPC_BSAdvanceFight(void)
{
	//Make sure we're still headed where we want to capture
	if (NPCS.NPCInfo->captureGoal)
	{
		NPC_SetMoveGoal(NPCS.NPC, NPCS.NPCInfo->captureGoal->r.currentOrigin, 16, qtrue, -1, NULL);
		NPCS.NPCInfo->goalTime = level.time + 100000;
	}

	NPC_CheckEnemy(qtrue, qfalse, qtrue);

	//FIXME: Need melee code
	if (NPCS.NPC->enemy)
	{
#endif
		//See if we can shoot him
		vec3_t delta = { 0 };
		vec3_t angle_to_enemy = { 0 };
		vec3_t muzzle = { 0 }, enemy_org = { 0 };
		qboolean attack_ok = qfalse;
		qboolean dead_on = qfalse;
		float attack_scale = 1.0;

		//Yaw to enemy
#ifdef SP_GAME
		VectorMA(NPC->enemy->absmin, 0.5, NPC->enemy->maxs, enemy_org);
		CalcEntitySpot(NPC, SPOT_WEAPON, muzzle);
#else
		VectorMA(NPCS.NPC->enemy->r.absmin, 0.5, NPCS.NPC->enemy->r.maxs, enemy_org);
		CalcEntitySpot(NPCS.NPC, SPOT_WEAPON, muzzle);
#endif

		VectorSubtract(enemy_org, muzzle, delta);
		vectoangles(delta, angle_to_enemy);
		const float distance_to_enemy = VectorNormalize(delta);

#ifdef SP_GAME
		if (!NPC_EnemyTooFar(NPC->enemy, distance_to_enemy * distance_to_enemy, qtrue))
		{
#else
		if (!NPC_EnemyTooFar(NPCS.NPC->enemy, distance_to_enemy * distance_to_enemy, qtrue))
		{
#endif
			attack_ok = qtrue;
		}

		if (attack_ok)
		{
			NPC_UpdateShootAngles(angle_to_enemy, qfalse, qtrue);

#ifdef SP_GAME
			NPCInfo->enemyLastVisibility = enemyVisibility;
			enemyVisibility = NPC_CheckVisibility(NPC->enemy, CHECK_FOV); //CHECK_360|//CHECK_PVS|

			if (enemyVisibility == VIS_FOV)
			{
#else
			NPCS.NPCInfo->enemyLastVisibility = NPCS.enemyVisibility;
			NPCS.enemyVisibility = NPC_CheckVisibility(NPCS.NPC->enemy, CHECK_FOV); //CHECK_360|//CHECK_PVS|

			if (NPCS.enemyVisibility == VIS_FOV)
			{
#endif
				vec3_t enemy_head = { 0 };
				vec3_t hitspot = { 0 };
				//He's in our FOV
				attack_ok = qtrue;
#ifdef SP_GAME
				CalcEntitySpot(NPC->enemy, SPOT_HEAD, enemy_head);

				if (attack_ok)
				{
					trace_t tr;
					//are we gonna hit him if we shoot at his center?
					gi.trace(&tr, muzzle, nullptr, nullptr, enemy_org, NPC->s.number, MASK_SHOT,
						static_cast<EG2_Collision>(0), 0);
#else
				CalcEntitySpot(NPCS.NPC->enemy, SPOT_HEAD, enemy_head);

				if (attack_ok)
				{
					trace_t tr = { 0 };
					//are we gonna hit him if we shoot at his center?
					trap->Trace(&tr, muzzle, NULL, NULL, enemy_org, NPCS.NPC->s.number, MASK_SHOT, qfalse, 0, 0);
#endif
					const gentity_t* traceEnt = &g_entities[tr.entityNum];
#ifdef SP_GAME
					if (traceEnt != NPC->enemy &&
						(!traceEnt || !traceEnt->client || !NPC->client->enemyTeam || NPC->client->enemyTeam !=
							traceEnt
							->client->playerTeam))
					{
						//no, so shoot for the head
						attack_scale *= 0.75;
						gi.trace(&tr, muzzle, nullptr, nullptr, enemy_head, NPC->s.number, MASK_SHOT,
							static_cast<EG2_Collision>(0), 0);
#else
					if (traceEnt != NPCS.NPC->enemy &&
						(!traceEnt || !traceEnt->client || !NPCS.NPC->client->enemyTeam || NPCS.NPC->client->enemyTeam
							!= traceEnt->client->playerTeam))
					{
						//no, so shoot for the head
						attack_scale *= 0.75;
						trap->Trace(&tr, muzzle, NULL, NULL, enemy_head, NPCS.NPC->s.number, MASK_SHOT, qfalse, 0, 0);
#endif
						traceEnt = &g_entities[tr.entityNum];
					}

					VectorCopy(tr.endpos, hitspot);

#ifdef SP_GAME
					if (traceEnt == NPC->enemy || traceEnt->client && NPC->client->enemyTeam && NPC->client->enemyTeam
						== traceEnt->client->playerTeam)
					{
						dead_on = qtrue;
					}
					else
					{
						attack_scale *= 0.5;
						if (NPC->client->playerTeam)
						{
#else
					if (traceEnt == NPCS.NPC->enemy || traceEnt->client && NPCS.NPC->client->enemyTeam && NPCS.NPC->
						client->enemyTeam == traceEnt->client->playerTeam)
					{
						dead_on = qtrue;
					}
					else
					{
						attack_scale *= 0.5;
						if (NPCS.NPC->client->playerTeam)
						{
#endif
							if (traceEnt && traceEnt->client && traceEnt->client->playerTeam)
							{
#ifdef SP_GAME
								if (NPC->client->playerTeam == traceEnt->client->playerTeam)
								{
#else
								if (NPCS.NPC->client->playerTeam == traceEnt->client->playerTeam)
								{
#endif
									//Don't shoot our own team
									attack_ok = qfalse;
								}
							}
						}
					}
				}

				if (attack_ok)
				{
					//ok, now adjust pitch aim
					VectorSubtract(hitspot, muzzle, delta);
					vectoangles(delta, angle_to_enemy);
#ifdef SP_GAME
					NPC->NPC->desiredPitch = angle_to_enemy[PITCH];
#else
					NPCS.NPCInfo->desiredPitch = angle_to_enemy[PITCH];
#endif
					NPC_UpdateShootAngles(angle_to_enemy, qtrue, qfalse);

					if (!dead_on)
					{
#ifdef SP_GAME
						constexpr float max_aim_off = 64;
						vec3_t diff = {};
						vec3_t forward = {};
						//We're not going to hit him directly, try a suppressing fire
						//see if where we're going to shoot is too far from his origin
						AngleVectors(NPCInfo->shootAngles, forward, nullptr, nullptr);
#else
						const float max_aim_off = 64;
						vec3_t diff = { 0 };
						vec3_t forward = { 0 };
						//We're not going to hit him directly, try a suppressing fire
						//see if where we're going to shoot is too far from his origin
						AngleVectors(NPCS.NPCInfo->shootAngles, forward, NULL, NULL);
#endif
						VectorMA(muzzle, distance_to_enemy, forward, hitspot);
						VectorSubtract(hitspot, enemy_org, diff);
						float aim_off = VectorLength(diff);
						if (aim_off > Q_flrand(0.0f, 1.0f) * max_aim_off) //FIXME: use aim value to allow poor aim?
						{
							attack_scale *= 0.75;
							//see if where we're going to shoot is too far from his head
							VectorSubtract(hitspot, enemy_head, diff);
							aim_off = VectorLength(diff);
							if (aim_off > Q_flrand(0.0f, 1.0f) * max_aim_off)
							{
								attack_ok = qfalse;
							}
						}
						attack_scale *= (max_aim_off - aim_off + 1) / max_aim_off;
					}
				}
			}
		}

		if (attack_ok)
		{
			if (NPC_CheckAttack(attack_scale))
			{
				//check aggression to decide if we should shoot
#ifdef SP_GAME
				enemyVisibility = VIS_SHOOT;
				WeaponThink();
			}
		}
	}
	else
	{
		//FIXME:
		NPC_UpdateShootAngles(NPC->client->ps.viewangles, qtrue, qtrue);
	}

	if (!ucmd.forwardmove && !ucmd.rightmove)
	{
		//We reached our captureGoal
		if (NPC->m_iIcarusID != IIcarusInterface::ICARUS_INVALID /*NPC->task_manager*/)
		{
			Q3_TaskIDComplete(NPC, TID_BSTATE);
#else
				NPCS.enemyVisibility = VIS_SHOOT;
				WeaponThink();
			}
		}
		//Don't do this- only for when stationary and trying to shoot an enemy
		//		else
		//			NPC->cantHitEnemyCounter++;
	}
	else
	{
		//FIXME:
		NPC_UpdateShootAngles(NPCS.NPC->client->ps.viewangles, qtrue, qtrue);
	}

	if (!NPCS.ucmd.forwardmove && !NPCS.ucmd.rightmove)
	{
		//We reached our captureGoal
		if (trap->ICARUS_IsInitialized(NPCS.NPC->s.number))
		{
			trap->ICARUS_TaskIDComplete((sharedEntity_t*)NPCS.NPC, TID_BSTATE);
#endif
		}
	}
}

void Disappear(gentity_t* ent)
{
	ent->s.eFlags |= EF_NODRAW;
#ifdef SP_GAME
	ent->e_ThinkFunc = thinkF_NULL;
	ent->nextthink = -1;
}
#else
	ent->think = 0;
	ent->nextthink = -1;
}

void MakeOwnerInvis(gentity_t* self);
#endif

static void BeamOut(gentity_t* self)
{
	self->nextthink = level.time + 1500;
#ifdef SP_GAME
	self->e_ThinkFunc = thinkF_Disappear;
	self->client->playerTeam = TEAM_FREE;
	self->svFlags |= SVF_BEAMING;
}

void NPC_BSCinematic()
{
	if (NPCInfo->scriptFlags & SCF_FIRE_WEAPON)
	{
		WeaponThink();
	}
	if (NPCInfo->scriptFlags & SCF_FIRE_WEAPON_NO_ANIM)
	{
		if (TIMER_Done(NPC, "NoAnimFireDelay"))
		{
			TIMER_Set(NPC, "NoAnimFireDelay", NPC_AttackDebounceForWeapon());
			FireWeapon(NPC, static_cast<qboolean>((NPCInfo->scriptFlags & SCF_ALT_FIRE) != 0));
		}
	}

	if (UpdateGoal())
	{
		//have a goalEntity
		//move toward goal, should also face that goal
		NPC_MoveToGoal(qtrue);
	}

	if (NPCInfo->watchTarget)
	{
		//have an entity which we want to keep facing
		//NOTE: this will override any angles set by NPC_MoveToGoal
		vec3_t eyes = {}, view_spot = {}, viewvec = {}, viewangles = {};

		CalcEntitySpot(NPC, SPOT_HEAD_LEAN, eyes);
		CalcEntitySpot(NPCInfo->watchTarget, SPOT_HEAD_LEAN, view_spot);

		VectorSubtract(view_spot, eyes, viewvec);

		vectoangles(viewvec, viewangles);

		NPCInfo->lockedDesiredYaw = NPCInfo->desiredYaw = viewangles[YAW];
		NPCInfo->lockedDesiredPitch = NPCInfo->desiredPitch = viewangles[PITCH];
	}

	NPC_UpdateAngles(qtrue, qtrue);
}

void NPC_BSWait()
{
#else
	self->think = Disappear;
	self->client->squadname = NULL;
	self->client->playerTeam = self->s.teamowner = NPCTEAM_FREE;
}

extern void G_MissionSceneActorLate(gentity_t* npc); // g_ICARUScb.c

extern qboolean NPC_TryJump_Gent(gentity_t* goal, float max_xy_dist, float max_z_diff);
extern qboolean NPC_Jumping(void);

#define SCENE_BLOCKED_JUMP	2000	// SP (g_navigator.cpp STEER::DeActivate): blocked for that long, he tries a jump

// (2026-12-22) as SP (STEER::GoTo, Seek): within four times the goal's radius he slows down with the way that is left, and so
// stops at the radius. At full speed he went on up to 5 units: in md_twj_jedi's opening Anakin stopped on the window's step
// instead of before it, his head out of the picture
static void NPC_SceneSlowDown(void)
{
	const gentity_t* goal = NPCS.NPCInfo->goalEntity;
	const float slowing = NPCS.NPCInfo->goalRadius * 4.0f;

	if (!goal || slowing <= 0.0f)
	{
		return;
	}
	const float left = DistanceHorizontal(NPCS.NPC->r.currentOrigin, goal->r.currentOrigin);

	if (left < slowing)
	{
		const float part = left > slowing * 0.25f ? left / slowing : 0.25f;

		NPCS.ucmd.forwardmove = (signed char)(NPCS.ucmd.forwardmove * part);
		NPCS.ucmd.rightmove = (signed char)(NPCS.ucmd.rightmove * part);
	}
}

extern void G_UcmdMoveForDir(const gentity_t* self, usercmd_t* cmd, vec3_t dir); // NPC_move.c

// (2026-12-23) as SP (STEER::DeActivate): he goes straight to his mark from the first step on and turns into his way
// meanwhile. NPC_MoveToGoal lets him walk where he looks, so he went in a bow till he had turned; and only one who has a
// move direction walks at his full speed (PM_NPCWalks): at 51 to 55 the friction held him at 30 to 40. In md_twj_jedi's
// fourth scene Barriss stopped 26 units before SP's place when her script's time was up
static void NPC_SceneStraightWay(void)
{
	gentity_t* npc = NPCS.NPC;
	const int buttons = NPCS.ucmd.buttons;
	navInfo_t way = { 0 };
	vec3_t angles = { 0 }, dir = { 0 };

	NAV_GetLastMove(&way);
	if (way.flags & (NIF_MACRO_NAV | NIF_COLLISION))
	{
		// over the net or around somebody he turns first, as before, and for half a second more: at a waypoint his way can
		// change there and back from one frame to the next, and at full speed he would run to and fro there
		TIMER_Set(npc, "sceneNet", 500);
		return;
	}
	if (!TIMER_Done(npc, "sceneNet"))
	{
		return;
	}
	if (NPCS.ucmd.forwardmove != 127 || NPCS.ucmd.rightmove || NPCS.ucmd.upmove || NPCS.NPCInfo->aiFlags & NPCAI_JUMP
		|| npc->client->ps.groundEntityNum == ENTITYNUM_NONE || npc->client->ps.eFlags2 & EF2_FLYING
		|| npc->client->NPC_class == CLASS_VEHICLE)
	{
		return; // (he faces something else and has his direction already, or he does not walk)
	}
	angles[YAW] = NPCS.NPCInfo->lastPathAngles[YAW];
	AngleVectors(angles, dir, NULL, NULL);
	G_UcmdMoveForDir(npc, &NPCS.ucmd, dir);
	NPCS.ucmd.buttons = buttons; // (walk or run is his script's)
}

/*
A cutscene's actor on his way to his mark (2026-12-21). SP lets whoever has a force jump leap to his mark once his way has
been blocked for two seconds; that is how Qui-Gon comes down from the catwalk in md_dotf (Sith side, stage 4 to 5). Here he
only stood and faced the mark, his script waited for him for good, and the next duel never began.
*/
static void NPC_CinematicMoveToGoal(void)
{
	gentity_t* npc = NPCS.NPC;
	gNPC_t* info = NPCS.NPCInfo;

	if (level.gametype != GT_SINGLE_PLAYER)
	{
		NPC_MoveToGoal(qtrue);
		return;
	}
	if (NPC_Jumping())
	{
		return;
	}
	if (NPC_MoveToGoal(qtrue) || !info->goalEntity)
	{
		info->blockedDebounceTime = 0;
		NPC_SceneStraightWay();
		NPC_SceneSlowDown();
		return;
	}
	if (!info->blockedDebounceTime || info->blockedDebounceTime > level.time)
	{
		info->blockedDebounceTime = level.time;
	}
	else if (level.time - info->blockedDebounceTime > SCENE_BLOCKED_JUMP
		&& npc->client->ps.fd.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0)
	{
		// (who has a force jump when he spawns has SCF_NAV_CAN_JUMP, as SP; one who got it from a script: for this one jump)
		const int could = info->scriptFlags & SCF_NAV_CAN_JUMP;

		info->scriptFlags |= SCF_NAV_CAN_JUMP;
		if (NPC_TryJump_Gent(info->goalEntity, 0, 0) && info->jumpTime)
		{
			info->blockedDebounceTime = 0;
		}
		if (!could)
		{
			info->scriptFlags &= ~SCF_NAV_CAN_JUMP;
		}
	}
}

void G_ActorEyePoint(const gentity_t* ent, vec3_t point); // g_ICARUScb.c

// the point an actor looks from or at: over the middle of his body, at the height of his eyes in the pose he plays (as SP)
static void NPC_ActorEyes(const gentity_t* ent, vec3_t point)
{
	CalcEntitySpot(ent, SPOT_HEAD_LEAN, point);
	if (ent->client && ent->client->NPC_class != CLASS_ATST)
	{
		vec3_t eyes = { 0 };
		G_ActorEyePoint(ent, eyes);
		point[2] = eyes[2];
	}
}

void NPC_BSCinematic(void)
{
	if (NPCS.NPCInfo->scriptFlags & SCF_FIRE_WEAPON)
	{
		WeaponThink();
	}
	if (NPCS.NPCInfo->scriptFlags & SCF_FIRE_WEAPON_NO_ANIM)
	{
		if (TIMER_Done(NPCS.NPC, "NoAnimFireDelay"))
		{
			TIMER_Set(NPCS.NPC, "NoAnimFireDelay", NPC_AttackDebounceForWeapon());
			FireWeapon(NPCS.NPC, (NPCS.NPCInfo->scriptFlags & SCF_ALT_FIRE) != 0);
		}
	}

	G_MissionSceneActorLate(NPCS.NPC); // (missions: a shut door bars his way to his mark, 2026-12-21: g_ICARUScb.c)
	if (UpdateGoal())
	{
		//have a goalEntity
		//move toward goal, should also face that goal
		NPC_CinematicMoveToGoal();
	}

	if (NPCS.NPCInfo->watchTarget)
	{
		//have an entity which we want to keep facing
		//NOTE: this will override any angles set by NPC_MoveToGoal
		vec3_t eyes = { 0 }, viewSpot = { 0 }, viewvec = { 0 }, viewangles = { 0 };

		NPC_ActorEyes(NPCS.NPC, eyes);
		NPC_ActorEyes(NPCS.NPCInfo->watchTarget, viewSpot);

		VectorSubtract(viewSpot, eyes, viewvec);

		vectoangles(viewvec, viewangles);

		NPCS.NPCInfo->lockedDesiredYaw = NPCS.NPCInfo->desiredYaw = viewangles[YAW];
		NPCS.NPCInfo->lockedDesiredPitch = NPCS.NPCInfo->desiredPitch = viewangles[PITCH];
	}

	NPC_UpdateAngles(qtrue, qtrue);
}

void NPC_BSWait(void)
{
#endif
	NPC_UpdateAngles(qtrue, qtrue);
}

qboolean NPC_CheckInvestigate(const int alert_event_num)
{
	gentity_t* owner = level.alertEvents[alert_event_num].owner;
	const int inv_add = level.alertEvents[alert_event_num].level;
	vec3_t sound_pos = { 0 };
	const float sound_rad = level.alertEvents[alert_event_num].radius;
#ifdef SP_GAME
	const float earshot = NPCInfo->stats.earshot;
#else
	const float earshot = NPCS.NPCInfo->stats.earshot;
#endif

	VectorCopy(level.alertEvents[alert_event_num].position, sound_pos);

	//NOTE: Trying to preserve previous investigation behavior
	if (!owner)
	{
		return qfalse;
	}

#ifdef SP_GAME
	if (owner->s.eType != ET_PLAYER && owner == NPCInfo->goalEntity)
	{
#else
	if (owner->s.eType != ET_PLAYER && owner->s.eType != ET_NPC && owner == NPCS.NPCInfo->goalEntity)
	{
#endif
		return qfalse;
	}

	if (owner->s.eFlags & EF_NODRAW)
	{
		return qfalse;
	}

	if (owner->flags & FL_NOTARGET)
	{
		return qfalse;
	}

	if (sound_rad < earshot)
	{
		return qfalse;
	}

#ifdef SP_GAME
	if (!gi.inPVS(sound_pos, NPC->currentOrigin))
	{
		//can hear through doors?
		return qfalse;
	}

	if (owner->client && owner->client->playerTeam && NPC->client->playerTeam && owner->client->playerTeam != NPC->
		client->playerTeam)
	{
		if (static_cast<float>(NPCInfo->investigateCount) >= NPCInfo->stats.vigilance * 200 && owner)
		{
			//If investigateCount == 10, just take it as enemy and go
			if (NPC_ValidEnemy(owner))
			{
				//FIXME: run angerscript
				G_SetEnemy(NPC, owner);
				NPCInfo->goalEntity = NPC->enemy;
				NPCInfo->goalRadius = 12;
				NPCInfo->behaviorState = BS_HUNT_AND_KILL;
				return qtrue;
			}
		}
		else
		{
			NPCInfo->investigateCount += inv_add;
		}
		//run awakescript
		G_ActivateBehavior(NPC, BSET_AWAKE);

		NPCInfo->eventOwner = owner;
		VectorCopy(sound_pos, NPCInfo->investigateGoal);
		if (NPCInfo->investigateCount > 20)
		{
			NPCInfo->investigateDebounceTime = level.time + 10000;
		}
		else
		{
			NPCInfo->investigateDebounceTime = level.time + NPCInfo->investigateCount * 500;
		}
		NPCInfo->tempBehavior = BS_INVESTIGATE;
		return qtrue;
	}

	return qfalse;
}

/*
void NPC_BSSleep( )
*/
void NPC_BSSleep()
{
	const int alert_event = NPC_CheckAlertEvents(qtrue, qfalse);

	//There is an event to look at
	if (alert_event >= 0)
	{
		G_ActivateBehavior(NPC, BSET_AWAKE);
	}
}
#else
	//if(!trap->InPVSIgnorePortals(ent->r.currentOrigin, NPC->r.currentOrigin))//should we be able to hear through areaportals?
	if (!trap->InPVS(sound_pos, NPCS.NPC->r.currentOrigin))
	{
		//can hear through doors?
		return qfalse;
	}

	if (owner->client && owner->client->playerTeam && NPCS.NPC->client->playerTeam && owner->client->playerTeam != NPCS.
		NPC->client->playerTeam)
	{
		if ((float)NPCS.NPCInfo->investigateCount >= NPCS.NPCInfo->stats.vigilance * 200 && owner)
		{
			//If investigateCount == 10, just take it as enemy and go
			if (ValidEnemy(owner))
			{
				//FIXME: run angerscript
				G_SetEnemy(NPCS.NPC, owner);
				NPCS.NPCInfo->goalEntity = NPCS.NPC->enemy;
				NPCS.NPCInfo->goalRadius = 12;
				NPCS.NPCInfo->behaviorState = BS_HUNT_AND_KILL;
				return qtrue;
			}
		}
		else
		{
			NPCS.NPCInfo->investigateCount += inv_add;
		}
		//run awakescript
		G_ActivateBehavior(NPCS.NPC, BSET_AWAKE);

		/*
		if ( Q_irand(0, 10) > 7 )
		{
			NPC_AngerSound();
		}
		*/

		//NPCInfo->hlookCount = NPCInfo->vlookCount = 0;
		NPCS.NPCInfo->eventOwner = owner;
		VectorCopy(sound_pos, NPCS.NPCInfo->investigateGoal);
		if (NPCS.NPCInfo->investigateCount > 20)
		{
			NPCS.NPCInfo->investigateDebounceTime = level.time + 10000;
		}
		else
		{
			NPCS.NPCInfo->investigateDebounceTime = level.time + NPCS.NPCInfo->investigateCount * 500;
		}
		NPCS.NPCInfo->tempBehavior = BS_INVESTIGATE;
		return qtrue;
	}

	return qfalse;
}

/*
void NPC_BSSleep( void )
*/
void NPC_BSSleep(void)
{
	const int alert_event = NPC_CheckAlertEvents(qtrue, qfalse, -1, qfalse, AEL_MINOR);

	//There is an event to look at
	if (alert_event >= 0)
	{
		G_ActivateBehavior(NPCS.NPC, BSET_AWAKE);
	}
}
#endif

extern qboolean NPC_MoveDirClear(int forwardmove, int rightmove, qboolean reset);

#ifdef SP_GAME
static bool NPC_BSFollowLeader_UpdateLeader()
{
	if (NPC->client->leader //have a leader
		&& NPC->client->leader->s.number < MAX_CLIENTS //player
		&& NPC->client->leader->client //player is a client
		&& !NPC->client->leader->client->pers.enterTime) //player has not finished spawning in yet
	{
		//don't do anything just yet, but don't clear the leader either
		return false;
	}

	if (NPC->client->leader && NPC->client->leader->health <= 0)
	{
		NPC->client->leader = nullptr;
	}

	if (!NPC->client->leader)
	{
		//ok, stand guard until we find an enemy
		if (NPCInfo->tempBehavior == BS_HUNT_AND_KILL)
		{
			NPCInfo->tempBehavior = BS_DEFAULT;
		}
		else
		{
			NPCInfo->tempBehavior = BS_STAND_GUARD;
			NPC_BSStandGuard();
		}
		if (NPCInfo->behaviorState == BS_FOLLOW_LEADER)
		{
			NPCInfo->behaviorState = BS_DEFAULT;
		}
		if (NPCInfo->defaultBehavior == BS_FOLLOW_LEADER)
		{
			NPCInfo->defaultBehavior = BS_DEFAULT;
		}
		return false;
	}
	return true;
}

static void NPC_BSFollowLeader_UpdateEnemy()
{
	if (!NPC->enemy)
	{
		//no enemy, find one
		NPC_CheckEnemy(static_cast<qboolean>(NPCInfo->confusionTime < level.time && NPCInfo->insanityTime < level.time),
			qfalse); //don't find new enemy if this is tempbehav
		if (NPC->enemy)
		{
			//just found one
			NPCInfo->enemyCheckDebounceTime = level.time + Q_irand(3000, 10000);
		}
		else
		{
			if (!(NPCInfo->scriptFlags & SCF_IGNORE_ALERTS))
			{
				const int event_id = NPC_CheckAlertEvents(qtrue, qtrue);
				if (event_id > -1 && level.alertEvents[event_id].level >= AEL_SUSPICIOUS && NPCInfo->scriptFlags &
					SCF_LOOK_FOR_ENEMIES)
				{
					//NPCInfo->lastAlertID = level.alertEvents[eventID].ID;
					if (!level.alertEvents[event_id].owner ||
						!level.alertEvents[event_id].owner->client ||
						level.alertEvents[event_id].owner->health <= 0 ||
						level.alertEvents[event_id].owner->client->playerTeam != NPC->client->enemyTeam ||
						!NPC_FollowerMayFight(level.alertEvents[event_id].owner))
					{
						//not an enemy
					}
					else
					{
						//FIXME: what if can't actually see enemy, don't know where he is... should we make them just become very alert and start looking for him?  Or just let combat AI handle this... (act as if you lost him)
						G_SetEnemy(NPC, level.alertEvents[event_id].owner);
						NPCInfo->enemyCheckDebounceTime = level.time + Q_irand(3000, 10000);
						NPCInfo->enemyLastSeenTime = level.time;
						TIMER_Set(NPC, "attackDelay", Q_irand(500, 1000));
					}
				}
			}
		}
		if (!NPC->enemy)
		{
			if (NPC->client->leader
				&& NPC->client->leader->enemy
				&& NPC->client->leader->enemy != NPC
				&& (NPC->client->leader->enemy->client && NPC->client->leader->enemy->client->playerTeam == NPC->client
					->enemyTeam
					|| NPC->client->leader->enemy->svFlags & SVF_NONNPC_ENEMY && NPC->client->leader->enemy->
					noDamageTeam == NPC->client->enemyTeam)
				&& NPC->client->leader->enemy->health > 0
				&& NPC_FollowerMayFight(NPC->client->leader->enemy))
			{
				G_SetEnemy(NPC, NPC->client->leader->enemy);
				NPCInfo->enemyCheckDebounceTime = level.time + Q_irand(3000, 10000);
				NPCInfo->enemyLastSeenTime = level.time;
			}
		}
	}
	else
	{
		if (NPC->enemy->health <= 0 || NPC->enemy->flags & FL_NOTARGET || !NPC_FollowerMayFight(NPC->enemy))
		{
			G_ClearEnemy(NPC);
			if (NPCInfo->enemyCheckDebounceTime > level.time + 1000)
			{
				NPCInfo->enemyCheckDebounceTime = level.time + Q_irand(1000, 2000);
			}
		}
		else if (NPC->client->ps.weapon && NPCInfo->enemyCheckDebounceTime < level.time)
		{
			NPC_CheckEnemy(
				static_cast<qboolean>(NPCInfo->confusionTime < level.time && NPCInfo->insanityTime < level.time ||
					NPCInfo->
					tempBehavior != BS_FOLLOW_LEADER), qfalse); //don't find new enemy if this is tempbehav
		}
	}
}

static bool NPC_BSFollowLeader_AttackEnemy()
{
	if (NPC->client->ps.weapon == WP_SABER)
	{
		//lightsaber user or charmed enemy
		if (NPCInfo->tempBehavior != BS_FOLLOW_LEADER)
		{
			//not already in a temp b_state
			//go after the guy
			NPCInfo->tempBehavior = BS_HUNT_AND_KILL;
			NPC_UpdateAngles(qtrue, qtrue);
			return true;
		}
	}

	enemyVisibility = NPC_CheckVisibility(NPC->enemy, CHECK_FOV | CHECK_SHOOT); //CHECK_360|CHECK_PVS|
	if (enemyVisibility > VIS_PVS)
	{
#else
extern qboolean in_camera;
static qboolean NPC_BSFollowLeader_UpdateLeader(void)
{
	//racc - checks the status of our leader.  If the leader is invalid, do some backup behavior.
	if (NPCS.NPC->client->leader //have a leader
		&& NPCS.NPC->client->leader->s.number < MAX_CLIENTS //player
		&& NPCS.NPC->client->leader->client //player is a client
		&& !NPCS.NPC->client->leader->client->pers.enterTime) //player has not finished spawning in yet
	{
		//don't do anything just yet, but don't clear the leader either
		return qfalse;
	}

	if (NPCS.NPC->client->leader && NPCS.NPC->client->leader->health <= 0)
	{
		if (NPCS.NPC->client->leader->s.number < MAX_CLIENTS)
		{
			//leader is a player.  Check to look for another player on this
			//team to follow.  Otherwise just wait, we don't want to lose
			//our leader.
			gentity_t* ClosestPlayer = FindClosestPlayer(NPCS.NPC->client->leader->r.currentOrigin,
				NPCS.NPC->client->playerTeam);
			if (ClosestPlayer)
			{
				NPCS.NPC->client->leader = ClosestPlayer;
			}
		}
		else
		{
			NPCS.NPC->client->leader = NULL;
		}
	}

	if (!NPCS.NPC->client->leader)
	{
		//ok, stand guard until we find an enemy
		if (NPCS.NPCInfo->tempBehavior == BS_HUNT_AND_KILL)
		{
			NPCS.NPCInfo->tempBehavior = BS_DEFAULT;
		}
		else
		{
			NPCS.NPCInfo->tempBehavior = BS_STAND_GUARD;
			NPC_BSStandGuard();
		}
		if (NPCS.NPCInfo->behaviorState == BS_FOLLOW_LEADER)
		{
			NPCS.NPCInfo->behaviorState = BS_DEFAULT;
		}
		if (NPCS.NPCInfo->defaultBehavior == BS_FOLLOW_LEADER)
		{
			NPCS.NPCInfo->defaultBehavior = BS_DEFAULT;
		}
		return qfalse;
	}
	return qtrue;
}

void NPC_BSFollowLeader_UpdateEnemy(void)
{
	if (!NPCS.NPC->enemy)
	{
		//no enemy, find one
		NPC_CheckEnemy(NPCS.NPCInfo->confusionTime < level.time, qfalse, qtrue);
		//don't find new enemy if this is tempbehav
		if (NPCS.NPC->enemy)
		{
			//just found one
			NPCS.NPCInfo->enemyCheckDebounceTime = level.time + Q_irand(3000, 10000);
		}
		else
		{
			if (!(NPCS.NPCInfo->scriptFlags & SCF_IGNORE_ALERTS))
			{
				//RACC - check for enemies that you can see thru alerts.
				const int event_id = NPC_CheckAlertEvents(qtrue, qtrue, -1, qfalse, AEL_MINOR);
				if (event_id > -1 && level.alertEvents[event_id].level >= AEL_SUSPICIOUS && NPCS.NPCInfo->scriptFlags &
					SCF_LOOK_FOR_ENEMIES)
				{
					//NPCInfo->lastAlertID = level.alertEvents[eventID].ID;
					if (!level.alertEvents[event_id].owner ||
						!level.alertEvents[event_id].owner->client ||
						level.alertEvents[event_id].owner->health <= 0 ||
						level.alertEvents[event_id].owner->client->playerTeam != NPCS.NPC->client->enemyTeam ||
						!NPC_FollowerMayFight(level.alertEvents[event_id].owner))
					{
						//not an enemy
					}
					else
					{
						//RACC - noticed an enemy.
						//FIXME: what if can't actually see enemy, don't know where he is... should we make them just become very alert and start looking for him?  Or just let combat AI handle this... (act as if you lost him)
						G_SetEnemy(NPCS.NPC, level.alertEvents[event_id].owner);
						NPCS.NPCInfo->enemyCheckDebounceTime = level.time + Q_irand(3000, 10000);
						NPCS.NPCInfo->enemyLastSeenTime = level.time;
						TIMER_Set(NPCS.NPC, "attackDelay", Q_irand(500, 1000));
					}
				}
			}
		}
		if (!NPCS.NPC->enemy)
		{
			//racc - still no dice.
			if (NPCS.NPC->client->leader
				&& NPCS.NPC->client->leader->enemy
				&& NPCS.NPC->client->leader->enemy != NPCS.NPC
				&& (NPCS.NPC->client->leader->enemy->client && NPCS.NPC->client->leader->enemy->client->playerTeam ==
					NPCS.NPC->client->enemyTeam)
				&& NPCS.NPC->client->leader->enemy->health > 0
				&& NPC_FollowerMayFight(NPCS.NPC->client->leader->enemy))
			{
				//racc - our leader has a valid enemy.  Attack them.
				G_SetEnemy(NPCS.NPC, NPCS.NPC->client->leader->enemy);
				NPCS.NPCInfo->enemyCheckDebounceTime = level.time + Q_irand(3000, 10000);
				NPCS.NPCInfo->enemyLastSeenTime = level.time;
			}
		}
	}
	else
	{
		//already have an enemy targeted
		if (NPCS.NPC->enemy->health <= 0 || NPCS.NPC->enemy->flags & FL_NOTARGET || !NPC_FollowerMayFight(NPCS.NPC->enemy))
		{
			//dead enemy or can't target this enemy anymore.
			G_ClearEnemy(NPCS.NPC);
			if (NPCS.NPCInfo->enemyCheckDebounceTime > level.time + 1000)
			{
				//refresh the debounce if it's already fairly active.
				NPCS.NPCInfo->enemyCheckDebounceTime = level.time + Q_irand(1000, 2000);
			}
		}
		else if (NPCS.NPC->client->ps.weapon && NPCS.NPCInfo->enemyCheckDebounceTime < level.time)
		{
			//we have a weapon and we need to check for an enemy.
			NPC_CheckEnemy(NPCS.NPCInfo->confusionTime < level.time || NPCS.NPCInfo->tempBehavior != BS_FOLLOW_LEADER,
				qfalse, qtrue); //don't find new enemy if this is tempbehav
		}
	}
}

qboolean NPC_BSFollowLeader_AttackEnemy(void)
{
	//attack our enemy!
	if (NPCS.NPC->client->ps.weapon == WP_SABER) //|| NPCInfo->confusionTime>level.time )
	{
		//lightsaber user or charmed enemy
		if (NPCS.NPCInfo->tempBehavior != BS_FOLLOW_LEADER)
		{
			//not already in a temp b_state
			//go after the guy
			NPCS.NPCInfo->tempBehavior = BS_HUNT_AND_KILL;
			NPC_UpdateAngles(qtrue, qtrue);
			return qtrue;
		}
	}

	NPCS.enemyVisibility = NPC_CheckVisibility(NPCS.NPC->enemy, CHECK_FOV | CHECK_SHOOT); //CHECK_360|CHECK_PVS|
	if (NPCS.enemyVisibility > VIS_PVS)
	{
#endif
		//face
		vec3_t enemy_org = { 0 }, muzzle = { 0 }, delta = { 0 }, angleToEnemy = { 0 };

#ifdef SP_GAME
		CalcEntitySpot(NPC->enemy, SPOT_HEAD, enemy_org);
		NPC_AimWiggle(enemy_org);

		CalcEntitySpot(NPC, SPOT_WEAPON, muzzle);
#else
		CalcEntitySpot(NPCS.NPC->enemy, SPOT_HEAD, enemy_org);
		NPC_AimWiggle(enemy_org);

		CalcEntitySpot(NPCS.NPC, SPOT_WEAPON, muzzle);
#endif

		VectorSubtract(enemy_org, muzzle, delta);
		vectoangles(delta, angleToEnemy);
#ifdef SP_GAME
		VectorNormalize(delta);

		NPCInfo->desiredYaw = angleToEnemy[YAW];
		NPCInfo->desiredPitch = angleToEnemy[PITCH];
		NPC_UpdateFiringAngles(qtrue, qtrue);

		if (enemyVisibility >= VIS_SHOOT)
		{
			//shoot
			NPC_AimAdjust(2);
			if (NPC_GetHFOVPercentage(NPC->enemy->currentOrigin, NPC->currentOrigin, NPC->client->ps.viewangles,
				NPCInfo->stats.hfov) > 0.6f
				&& NPC_GetHFOVPercentage(NPC->enemy->currentOrigin, NPC->currentOrigin, NPC->client->ps.viewangles,
					NPCInfo->stats.vfov) > 0.5f)
			{
#else
		float distanceToEnemy = VectorNormalize(delta);

		NPCS.NPCInfo->desiredYaw = angleToEnemy[YAW];
		NPCS.NPCInfo->desiredPitch = angleToEnemy[PITCH];
		NPC_UpdateFiringAngles(qtrue, qtrue);

		if (NPCS.enemyVisibility >= VIS_SHOOT)
		{
			//shoot
			NPC_AimAdjust(2);
			if (NPC_GetHFOVPercentage(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin,
				NPCS.NPC->client->ps.viewangles, NPCS.NPCInfo->stats.hfov) > 0.6f
				&& NPC_GetHFOVPercentage(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin,
					NPCS.NPC->client->ps.viewangles, NPCS.NPCInfo->stats.vfov) > 0.5f)
			{
#endif
				//actually withing our front cone
				WeaponThink();
			}
		}
		else
		{
			//focus more on aiming
			NPC_AimAdjust(1);
		}

		//NPC_CheckCanAttack(1.0, qfalse);
	}
	else
	{
		//defocus aim
		NPC_AimAdjust(-1);
	}
#ifdef SP_GAME
	return false;
}

static bool NPC_BSFollowLeader_CanAttack()
{
	return NPC->enemy
		&& NPC->client->ps.weapon
		&& !(NPCInfo->aiFlags & NPCAI_HEAL_ROSH) //Kothos twins never go after their enemy
		;
}

static bool NPC_BSFollowLeader_InFullBodyAttack()
{
	return NPC->client->ps.legsAnim == BOTH_ATTACK1 ||
		(NPC->client->ps.legsAnim == BOTH_ATTACK2 || NPC->client->ps.legsAnim == BOTH_ATTACK2_CLO || NPC->client->ps.legsAnim == BOTH_ATTACK2_JANGO) ||
		(NPC->client->ps.legsAnim == BOTH_ATTACK_DUAL || NPC->client->ps.legsAnim == BOTH_ATTACK_DUAL_JANGO) ||
		(NPC->client->ps.legsAnim == BOTH_ATTACK_FP || NPC->client->ps.legsAnim == BOTH_ATTACK_FP_JANGO) ||
		(NPC->client->ps.legsAnim == BOTH_ATTACK3 || NPC->client->ps.legsAnim == BOTH_ATTACK3_BDROID) ||
		NPC->client->ps.legsAnim == BOTH_MELEE1 ||
		NPC->client->ps.legsAnim == BOTH_MELEE2 ||
		NPC->client->ps.legsAnim == BOTH_MELEE3 ||
		NPC->client->ps.legsAnim == BOTH_MELEE4 ||
		NPC->client->ps.legsAnim == BOTH_MELEE5 ||
		NPC->client->ps.legsAnim == BOTH_MELEE6 ||
		NPC->client->ps.legsAnim == BOTH_MELEE_L ||
		NPC->client->ps.legsAnim == BOTH_MELEE_R ||
		NPC->client->ps.legsAnim == BOTH_MELEEUP ||
		NPC->client->ps.legsAnim == BOTH_WOOKIE_SLAP;
}

static void NPC_BSFollowLeader_LookAtLeader()
{
	vec3_t head = {}, leader_head = {}, delta = {}, angle_to_leader = {};

	CalcEntitySpot(NPC->client->leader, SPOT_HEAD, leader_head);
	CalcEntitySpot(NPC, SPOT_HEAD, head);
	VectorSubtract(leader_head, head, delta);
	vectoangles(delta, angle_to_leader);
	VectorNormalize(delta);
	NPC->NPC->desiredYaw = angle_to_leader[YAW];
	NPC->NPC->desiredPitch = angle_to_leader[PITCH];

	NPC_UpdateAngles(qtrue, qtrue);
}

// g_allyTactics (2026-11-22, AI audit item 20; archived, 1 = on, 0 = the old behaviour): a following ally
// (NPC_BSFollowLeader) with a player leader (1) steps sideways out of his line of fire when it stands in front of him
// (within 400 units, 40 units of his aim line) while he holds a gun, and (2) shouts a warning and turns on an enemy
// that is close behind him (within 256 units, out of his view, in the ally's sight), at most every 20 s.
extern qboolean G_ControlledByPlayer(const gentity_t* self);
#else
	return qfalse;
}

qboolean NPC_BSFollowLeader_CanAttack(void)
{
	//check to see if we can attack
	return NPCS.NPC->enemy
		&& NPCS.NPC->client->ps.weapon
		&& !(NPCS.NPCInfo->aiFlags & NPCAI_HEAL_ROSH) //Kothos twins never go after their enemy
		;
}

qboolean NPC_BSFollowLeader_InFullBodyAttack(void)
{
	//check to see if we're melee attacking.  Used to prevent us from accidently hitting
	//our leader I think.
	return NPCS.NPC->client->ps.legsAnim == BOTH_ATTACK1 ||
		(NPCS.NPC->client->ps.legsAnim == BOTH_ATTACK2 || NPCS.NPC->client->ps.legsAnim == BOTH_ATTACK2_CLO || NPCS.NPC->client->ps.legsAnim == BOTH_ATTACK2_JANGO) ||
		(NPCS.NPC->client->ps.legsAnim == BOTH_ATTACK3 || NPCS.NPC->client->ps.legsAnim == BOTH_ATTACK3_BDROID) ||
		NPCS.NPC->client->ps.legsAnim == BOTH_MELEE1 ||
		NPCS.NPC->client->ps.legsAnim == BOTH_MELEE2;
}

void NPC_BSFollowLeader_LookAtLeader(void)
{
	//look at our leader
	vec3_t head = { 0 }, leaderHead = { 0 }, delta = { 0 }, angleToLeader = { 0 };

	CalcEntitySpot(NPCS.NPC->client->leader, SPOT_HEAD, leaderHead);
	CalcEntitySpot(NPCS.NPC, SPOT_HEAD, head);
	VectorSubtract(leaderHead, head, delta);
	vectoangles(delta, angleToLeader);
	VectorNormalize(delta);
	NPCS.NPC->NPC->desiredYaw = angleToLeader[YAW];
	NPCS.NPC->NPC->desiredPitch = angleToLeader[PITCH];

	NPC_UpdateAngles(qtrue, qtrue);
}
#endif

// g_allyTactics (2026-11-22, AI audit item 20; archived, 1 = on, 0 = the old behaviour): a following ally
// (NPC_BSFollowLeader) with a player leader (1) steps sideways out of his line of fire when it stands in front of him
// (within 400 units, 40 units of his aim line) while he holds a gun, and (2) shouts a warning and turns on an enemy
// that is close behind him (within 256 units, out of his view, in the ally's sight), at most every 20 s.
extern void G_AddVoiceEvent(const gentity_t* self, int event, int speak_debounce_time);
static void NPC_FollowLeader_AllyTactics(void)
{
#ifdef SP_GAME
	static cvar_t* g_allyTactics = nullptr;
	if (!g_allyTactics)
	{
		g_allyTactics = gi.cvar("g_allyTactics", "1", CVAR_ARCHIVE);
	}
	if (!g_allyTactics || !g_allyTactics->integer || !NPC || !NPC->client)
	{
		return;
	}
	gentity_t* leader = NPC->client->leader;
	if (!leader || !leader->client || leader->health <= 0 || (leader->s.number >= MAX_CLIENTS && !G_ControlledByPlayer(leader)))
	{
		return; // only for a player leader
	}
	vec3_t fwd = {}, lright = {};
#else
	static vmCvar_t g_allyTactics;
	static qboolean registered = qfalse;
	gentity_t* leader = NULL;
	vec3_t fwd = { 0 }, lright = { 0 };
	int lw = 0;

	if (!registered)
	{
		trap->Cvar_Register(&g_allyTactics, "g_allyTactics", "1", CVAR_ARCHIVE);
		registered = qtrue;
	}
	else
	{
		trap->Cvar_Update(&g_allyTactics);
	}
	if (!g_allyTactics.integer || !NPCS.NPC || !NPCS.NPC->client)
	{
		return;
	}
	leader = NPCS.NPC->client->leader;
	if (!leader || !leader->client || leader->health <= 0 || leader->s.number >= MAX_CLIENTS || (leader->r.svFlags & SVF_BOT))
	{
		return; // only for a human player leader
	}
#endif
	AngleVectors(leader->client->ps.viewangles, fwd, lright, NULL);

	// (1) out of the player's line of fire
#ifdef SP_GAME
	const int lw = leader->client->ps.weapon;
#else
	lw = leader->client->ps.weapon;
#endif
	if (lw != WP_NONE && lw != WP_SABER && lw != WP_MELEE)
	{
		vec3_t to_me = { 0 }, closest = { 0 }, off = { 0 };
#ifdef SP_GAME
		VectorSubtract(NPC->currentOrigin, leader->currentOrigin, to_me);
		const float along = DotProduct(to_me, fwd);
#else
		float along = 0;
		VectorSubtract(NPCS.NPC->r.currentOrigin, leader->r.currentOrigin, to_me);
		along = DotProduct(to_me, fwd);
#endif
		if (along > 0.0f && along < 400.0f)
		{
			VectorMA(leader->SHR_currentOrigin, along, fwd, closest);
#ifdef SP_GAME
			VectorSubtract(NPC->currentOrigin, closest, off);
#else
			VectorSubtract(NPCS.NPC->r.currentOrigin, closest, off);
#endif
			off[2] = 0.0f;
			if (VectorLengthSquared(off) < 40.0f * 40.0f)
			{
				vec3_t want = { 0 }, my_fwd = { 0 }, my_right = { 0 };
#ifndef SP_GAME
				float r = 0, f = 0;
#endif
				VectorScale(lright, DotProduct(off, lright) >= 0.0f ? 1.0f : -1.0f, want);
#ifdef SP_GAME
				AngleVectors(NPC->client->ps.viewangles, my_fwd, my_right, nullptr);
				const float r = DotProduct(want, my_right);
				const float f = DotProduct(want, my_fwd);
				ucmd.rightmove = r > 0.3f ? 127 : r < -0.3f ? -127 : 0;
				ucmd.forwardmove = f > 0.3f ? 127 : f < -0.3f ? -127 : 0;
			}
		}
	}

	// (2) "behind you": an enemy close behind the player
	if (TIMER_Done(NPC, "allyWarn"))
	{
		static gentity_t* list[MAX_GENTITIES];
		vec3_t mins = {}, maxs = {};
		for (int i = 0; i < 3; i++)
		{
#else
				AngleVectors(NPCS.NPC->client->ps.viewangles, my_fwd, my_right, NULL);
				r = DotProduct(want, my_right);
				f = DotProduct(want, my_fwd);
				NPCS.ucmd.rightmove = r > 0.3f ? 127 : r < -0.3f ? -127 : 0;
				NPCS.ucmd.forwardmove = f > 0.3f ? 127 : f < -0.3f ? -127 : 0;
			}
		}
	}

	// (2) "behind you": an enemy close behind the player
	if (TIMER_Done(NPCS.NPC, "allyWarn"))
	{
		static int list[MAX_GENTITIES];
		vec3_t mins = { 0 }, maxs = { 0 };
		int i = 0, num = 0;
		for (i = 0; i < 3; i++)
		{
#endif
			mins[i] = leader->SHR_currentOrigin[i] - 256.0f;
			maxs[i] = leader->SHR_currentOrigin[i] + 256.0f;
		}
#ifdef SP_GAME
		const int num = gi.EntitiesInBox(mins, maxs, list, MAX_GENTITIES);
		for (int i = 0; i < num; i++)
		{
			gentity_t* e = list[i];
			vec3_t to_e = {};
			if (!e || !e->inuse || !e->client || e->health <= 0 || e == NPC || e == leader
				|| e->client->playerTeam != NPC->client->enemyTeam)
			{
#else
		num = trap->EntitiesInBox(mins, maxs, list, MAX_GENTITIES);
		for (i = 0; i < num; i++)
		{
			gentity_t* e = &g_entities[list[i]];
			vec3_t to_e = { 0 };
			if (!e->inuse || !e->client || e->health <= 0 || e == NPCS.NPC || e == leader
				|| e->client->playerTeam != NPCS.NPC->client->enemyTeam)
			{
#endif
				continue;
			}
			VectorSubtract(e->SHR_currentOrigin, leader->SHR_currentOrigin, to_e);
#ifdef SP_GAME
			if (DotProduct(to_e, fwd) >= 0.0f || !NPC_ClearLOS(e))
			{
				continue;
			}
			G_AddVoiceEvent(NPC, Q_irand(EV_DETECTED1, EV_DETECTED5), 3000);
			if (!NPC->enemy)
			{
				G_SetEnemy(NPC, e);
			}
			TIMER_Set(NPC, "allyWarn", 20000);
			break;
		}
	}
}

void NPC_BSFollowLeader()
{
#else
			if (DotProduct(to_e, fwd) >= 0.0f || !NPC_ClearLOS4(e))
			{
				continue;
			}
			G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_DETECTED1, EV_DETECTED5), 3000);
			if (!NPCS.NPC->enemy)
			{
				G_SetEnemy(NPCS.NPC, e);
			}
			TIMER_Set(NPCS.NPC, "allyWarn", 20000);
			break;
		}
	}
}

void NPC_BSFollowLeader(void)
{
#endif
	// If In A Jump, Return
	//----------------------
	if (NPC_Jumping())
	{
		return;
	}

	// If There Is No Leader, Return
	//-------------------------------
	if (!NPC_BSFollowLeader_UpdateLeader())
	{
		return;
	}

	// Don't Do Anything Else If In A Full Body Attack
	//-------------------------------------------------
	if (NPC_BSFollowLeader_InFullBodyAttack())
	{
		return;
	}

	// Update The Enemy
	//------------------
	NPC_FollowerThink();
	NPC_BSFollowLeader_UpdateEnemy();

	// Do Any Attacking
	//------------------
	if (NPC_BSFollowLeader_CanAttack() && !NPC_FollowerHoldsBack())
	{
		if (NPC_BSFollowLeader_AttackEnemy())
		{
			return;
		}
	}
#ifndef SP_GAME
	else if (in_camera)
	{
		NPC_UpdateAngles(qtrue, qtrue); // (his leader is at the camera, see below)
	}
#endif
	else
	{
		NPC_BSFollowLeader_LookAtLeader();
	}

#ifdef SP_GAME
	const float follow_dist = NPCInfo->followDist ? NPCInfo->followDist : 110.0f;

	STEER::Activate(NPC);
	{
		if (NPC->client->leader->client && NPC->client->leader->client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			// If Too Close, Back Away Some
			//------------------------------
			if (STEER::Reached(NPC, NPC->client->leader, 65.0f))
			{
				STEER::Evade(NPC, NPC->client->leader);
			}
			else
			{
				// Attempt To Steer Directly To Our Goal
				//---------------------------------------
				bool move_success = STEER::GoTo(NPC, NPC->client->leader, follow_dist);

				// Perhaps Not Close Enough?  Try To Use The Navigation Grid
				//-----------------------------------------------------------
				if (!move_success)
				{
					move_success = NAV::GoTo(NPC, NPC->client->leader);
					if (!move_success)
					{
						STEER::Stop(NPC);
					}
				}
			}
		}
		else
		{
			STEER::Stop(NPC);
		}
	}
	STEER::DeActivate(NPC, &ucmd);
#else
	//leader visible?

	//Follow leader, stay within visibility and a certain distance, maintain a distance from.
	{
		const visibility_t leaderVis = NPC_CheckVisibility(NPCS.NPC->client->leader, CHECK_PVS | CHECK_360 | CHECK_SHOOT);
		vec3_t vec = { 0 };
		//Don't move toward leader if we're in a full-body attack anim
		float follow_dist = NPCS.NPCInfo->followDist ? NPCS.NPCInfo->followDist : 110.0f;

		if (NPCS.NPCInfo->followDist)
		{
			follow_dist = NPCS.NPCInfo->followDist;
		}
		const float backupdist = follow_dist / 2.0f;
		const float walkdist = follow_dist * 0.83;
		const float minrundist = follow_dist * 1.33;

		VectorSubtract(NPCS.NPC->client->leader->r.currentOrigin, NPCS.NPC->r.currentOrigin, vec);
		const float leaderDist = VectorLength(vec);
		vec[2] = 0;
		const float leaderHDist = VectorLength(vec);
		if (NPCS.NPC->client->leader->client && (in_camera || !NPCS.NPC->client->leader->client->ps.m_iVehicleNum
			&& NPCS.NPC->client->leader->client->ps.groundEntityNum == ENTITYNUM_NONE))
		{
			// (2026-12-22) SP: he waits while his leader is in the air (not on a vehicle). And while a cutscene is shown, the
			// players are held at its camera here (UpdatePlayerCameraPos): he ran to the camera, a prisoner of artus_topside
			// over an edge
		}
		else if (leaderHDist > backupdist && (leaderVis != VIS_SHOOT || leaderDist > walkdist))
		{
			//We should close in?
			NPCS.NPCInfo->goalEntity = NPCS.NPC->client->leader;

			NPC_SlideMoveToGoal();
			if (leaderVis == VIS_SHOOT && leaderDist < minrundist)
			{
				NPCS.ucmd.buttons |= BUTTON_WALKING;
			}
		}
		else if (leaderDist < backupdist)
		{
			//We should back off?
			NPCS.NPCInfo->goalEntity = NPCS.NPC->client->leader;
			NPC_SlideMoveToGoal();

			//reversing direction
			NPCS.ucmd.forwardmove = -NPCS.ucmd.forwardmove;
			NPCS.ucmd.rightmove = -NPCS.ucmd.rightmove;
			VectorScale(NPCS.NPC->client->ps.moveDir, -1, NPCS.NPC->client->ps.moveDir);
		} //otherwise, stay where we are

		// who flies goes up and down to his leader too, and keeps his height near him: SP's steering sets his whole speed
		// (2026-12-22: nothing did here - each hit pushes a training droid up a little, and it rose into the sky)
		if (NPCS.NPC->client->ps.eFlags2 & EF2_FLYING)
		{
			const float up = NPCS.NPC->client->leader->r.currentOrigin[2] - NPCS.NPC->r.currentOrigin[2];

			NPCS.NPC->client->ps.velocity[2] = fabsf(up) > backupdist ? Com_Clamp(-64.0f, 64.0f, up) : 0.0f;
		}
		//check for do not enter and stop if there's one there...
		if (NPCS.ucmd.forwardmove || NPCS.ucmd.rightmove || VectorCompare(vec3_origin, NPCS.NPC->client->ps.moveDir))
		{
			NPC_MoveDirClear(NPCS.ucmd.forwardmove, NPCS.ucmd.rightmove, qtrue);
		}
	}
#endif
	NPC_FollowLeader_AllyTactics(); // g_allyTactics (2026-11-22)
}

#ifdef SP_GAME
constexpr auto APEX_HEIGHT = 200.0f;
#else
#define	APEX_HEIGHT		200.0f
#endif
#define	PARA_WIDTH		(sqrt(APEX_HEIGHT)+sqrt(APEX_HEIGHT))
#ifdef SP_GAME
constexpr auto JUMP_SPEED = 200.0f;

void NPC_BSJump()
{
#else
#define	JUMP_SPEED		200.0f

void NPC_BSJump(void)
{
#endif
	vec3_t dir = { 0 }, p1 = { 0 }, p2 = { 0 }, apex = { 0 };
	float time = 0.0f, height = 0.0f, forward = 0.0f, z = 0.0f, xy = 0.0f, dist = 0.0f, apexHeight = 0.0f;

#ifdef SP_GAME
	if (!NPCInfo->goalEntity)
	{
		//Should have task completed the navgoal
		return;
	}

	if (NPCInfo->jumpState != JS_JUMPING && NPCInfo->jumpState != JS_LANDING)
	{
		vec3_t angles = {};
		//Face navgoal
		VectorSubtract(NPCInfo->goalEntity->currentOrigin, NPC->currentOrigin, dir);
		vectoangles(dir, angles);
		NPCInfo->desiredPitch = NPCInfo->lockedDesiredPitch = AngleNormalize360(angles[PITCH]);
		NPCInfo->desiredYaw = NPCInfo->lockedDesiredYaw = AngleNormalize360(angles[YAW]);
	}

	NPC_UpdateAngles(qtrue, qtrue);
	const float yaw_error = AngleDelta(NPC->client->ps.viewangles[YAW], NPCInfo->desiredYaw);
	//We don't really care about pitch here

	switch (NPCInfo->jumpState)
	{
#else
	if (!NPCS.NPCInfo->goalEntity)
	{
		//Should have task completed the navgoal
		return;
	}

	if (NPCS.NPCInfo->jumpState != JS_JUMPING && NPCS.NPCInfo->jumpState != JS_LANDING)
	{
		vec3_t angles = { 0 };
		//Face navgoal
		VectorSubtract(NPCS.NPCInfo->goalEntity->r.currentOrigin, NPCS.NPC->r.currentOrigin, dir);
		vectoangles(dir, angles);
		NPCS.NPCInfo->desiredPitch = NPCS.NPCInfo->lockedDesiredPitch = AngleNormalize360(angles[PITCH]);
		NPCS.NPCInfo->desiredYaw = NPCS.NPCInfo->lockedDesiredYaw = AngleNormalize360(angles[YAW]);
	}

	NPC_UpdateAngles(qtrue, qtrue);
	const float yaw_error = AngleDelta(NPCS.NPC->client->ps.viewangles[YAW], NPCS.NPCInfo->desiredYaw);
	//We don't really care about pitch here

	switch (NPCS.NPCInfo->jumpState)
	{
#endif
	case JS_FACING:
		if (yaw_error < MIN_ANGLE_ERROR)
		{
			//Facing it, Start crouching
#ifdef SP_GAME
			NPC_SetAnim(NPC, SETANIM_LEGS, BOTH_CROUCH1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			NPCInfo->jumpState = JS_CROUCHING;
		}
		break;
	case JS_CROUCHING:
		if (NPC->client->ps.legsAnimTimer > 0)
		{
			//Still playing crouching anim
			return;
		}

		//Create a parabola

		if (NPC->currentOrigin[2] > NPCInfo->goalEntity->currentOrigin[2])
		{
			VectorCopy(NPC->currentOrigin, p1);
			VectorCopy(NPCInfo->goalEntity->currentOrigin, p2);
		}
		else if (NPC->currentOrigin[2] < NPCInfo->goalEntity->currentOrigin[2])
		{
			VectorCopy(NPCInfo->goalEntity->currentOrigin, p1);
			VectorCopy(NPC->currentOrigin, p2);
		}
		else
		{
			VectorCopy(NPC->currentOrigin, p1);
			VectorCopy(NPCInfo->goalEntity->currentOrigin, p2);
#else
			NPC_SetAnim(NPCS.NPC, SETANIM_LEGS, BOTH_CROUCH1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			NPCS.NPCInfo->jumpState = JS_CROUCHING;
		}
		break;
	case JS_CROUCHING:
		if (NPCS.NPC->client->ps.legsTimer > 0)
		{
			//Still playing crouching anim
			return;
		}

		//Create a parabola

		if (NPCS.NPC->r.currentOrigin[2] > NPCS.NPCInfo->goalEntity->r.currentOrigin[2])
		{
			VectorCopy(NPCS.NPC->r.currentOrigin, p1);
			VectorCopy(NPCS.NPCInfo->goalEntity->r.currentOrigin, p2);
		}
		else if (NPCS.NPC->r.currentOrigin[2] < NPCS.NPCInfo->goalEntity->r.currentOrigin[2])
		{
			VectorCopy(NPCS.NPCInfo->goalEntity->r.currentOrigin, p1);
			VectorCopy(NPCS.NPC->r.currentOrigin, p2);
		}
		else
		{
			VectorCopy(NPCS.NPC->r.currentOrigin, p1);
			VectorCopy(NPCS.NPCInfo->goalEntity->r.currentOrigin, p2);
#endif
		}

		//z = xy*xy
		VectorSubtract(p2, p1, dir);
		dir[2] = 0;

		//Get xy and z diffs
		xy = VectorNormalize(dir);
		z = p1[2] - p2[2];

		apexHeight = APEX_HEIGHT / 2;

		//FIXME: length of xy will change curve of parabola, need to account for this
		//somewhere... PARA_WIDTH

		z = sqrt(apexHeight + z) - sqrt(apexHeight);

		assert(z >= 0);

		//		gi.Printf("apex is %4.2f percent from p1: ", (xy-z)*0.5/xy*100.0f);

		// Don't need to set apex xy if NPC is jumping directly up.
		if (xy > 0.0f)
		{
			xy -= z;
			xy *= 0.5;

			assert(xy > 0);
		}

		VectorMA(p1, xy, dir, apex);
		apex[2] += apexHeight;

#ifdef SP_GAME
		VectorCopy(apex, NPC->pos1);

		//Now we have the apex, aim for it
		height = apex[2] - NPC->currentOrigin[2];
		if (NPC->client->ps.gravity <= 0 || height <= 0)
		{
			// gravity is still 0 before the NPC's first Pmove: the jump velocity below would be NaN
			return;
		}
		time = sqrt(height / (.5 * NPC->client->ps.gravity));
		if (!time)
		{
			//			gi.Printf("ERROR no time in jump\n");
			return;
		}

		// set s.origin2 to the push velocity
		VectorSubtract(apex, NPC->currentOrigin, NPC->client->ps.velocity);
		NPC->client->ps.velocity[2] = 0;
		dist = VectorNormalize(NPC->client->ps.velocity);

		forward = dist / time;
		VectorScale(NPC->client->ps.velocity, forward, NPC->client->ps.velocity);

		NPC->client->ps.velocity[2] = time * NPC->client->ps.gravity;

		//		gi.Printf( "%s jumping %s, gravity at %4.0f percent\n", NPC->targetname, vtos(NPC->client->ps.velocity), NPC->client->ps.gravity/8.0f );

		NPCInfo->jumpState = JS_JUMPING;
		//FIXME: jumpsound?
		break;
	case JS_JUMPING:

		if (showBBoxes)
		{
			VectorAdd(NPC->mins, NPC->pos1, p1);
			VectorAdd(NPC->maxs, NPC->pos1, p2);
			CG_Cube(p1, p2, NPCDEBUG_BLUE, 0.5);
		}

		if (NPC->s.groundEntityNum != ENTITYNUM_NONE)
		{
			//Landed, start landing anim
			//FIXME: if the
			VectorClear(NPC->client->ps.velocity);
			NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_LAND1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			NPCInfo->jumpState = JS_LANDING;
			//FIXME: landsound?
		}
		else if (NPC->client->ps.legsAnimTimer > 0)
		{
			//Still playing jumping anim
		}
		else
		{
			//still in air, but done with jump anim, play inair anim
			NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_INAIR1, SETANIM_FLAG_OVERRIDE);
		}
		break;
	case JS_LANDING:
	{
		if (NPC->client->ps.legsAnimTimer > 0)
		{
			//Still playing landing anim
			return;
		}
		NPCInfo->jumpState = JS_WAITING;

		NPCInfo->goalEntity = UpdateGoal();
		// If he made it to his goal or his task is no longer pending.
		if (!NPCInfo->goalEntity || !Q3_TaskIDPending(NPC, TID_MOVE_NAV))
		{
			NPC_ClearGoal();
			NPCInfo->goalTime = level.time;
			NPCInfo->aiFlags &= ~NPCAI_MOVING;
			ucmd.forwardmove = 0;
			NPC->flags &= ~FL_NO_KNOCKBACK;
			//Return that the goal was reached
			Q3_TaskIDComplete(NPC, TID_MOVE_NAV);
		}
	}
	break;
	case JS_WAITING:
	default:
		NPCInfo->jumpState = JS_FACING;
		break;
	}
}

void NPC_BSRemove()
{
	NPC_UpdateAngles(qtrue, qtrue);
	if (!gi.inPVS(NPC->currentOrigin, g_entities[0].currentOrigin)) //FIXME: use cg.vieworg?
	{
		G_UseTargets2(NPC, NPC, NPC->target3);
		NPC->s.eFlags |= EF_NODRAW;
		NPC->svFlags &= ~SVF_NPC;
		NPC->s.eType = ET_INVISIBLE;
		NPC->contents = 0;
		NPC->health = 0;
		NPC->targetname = nullptr;

		//Disappear in half a second
		NPC->e_ThinkFunc = thinkF_G_FreeEntity;
		NPC->nextthink = level.time + FRAMETIME;
	} //FIXME: else allow for out of FOV???
}

void NPC_BSSearch()
{
	NPC_CheckAlertEvents(qtrue, qtrue, -1, qfalse, AEL_DANGER, qfalse);
	//FIXME: do something with these alerts...?
	//FIXME: do the Stormtrooper alert reaction?  (investigation)
	if (NPCInfo->scriptFlags & SCF_LOOK_FOR_ENEMIES
		&& NPC->client->enemyTeam != TEAM_NEUTRAL)
	{
		//look for enemies
		NPC_CheckEnemy(qtrue, qfalse);
		if (NPC->enemy)
		{
			//found one
			if (NPCInfo->tempBehavior == BS_SEARCH)
			{
				//if tempbehavior, set tempbehavior to default
				NPCInfo->tempBehavior = BS_DEFAULT;
			}
			else
			{
				//if b_state, change to run and shoot
				NPCInfo->behaviorState = BS_HUNT_AND_KILL;
				NPC_BSRunAndShoot();
			}
			return;
		}
	}

	if (!NPCInfo->investigateDebounceTime)
	{
		//On our way to a tempGoal
		float min_goal_reached_dist_squared = 32 * 32;
		vec3_t vec = {};

		//Keep moving toward our tempGoal
		NPCInfo->goalEntity = NPCInfo->tempGoal;

		VectorSubtract(NPCInfo->tempGoal->currentOrigin, NPC->currentOrigin, vec);
		if (vec[2] < 24)
		{
			vec[2] = 0;
		}

		if (NPCInfo->tempGoal->waypoint != WAYPOINT_NONE)
		{
			min_goal_reached_dist_squared = 32 * 32;
		}

		if (VectorLengthSquared(vec) < min_goal_reached_dist_squared)
		{
			//Close enough, just got there
			NPC->waypoint = NAV::GetNearestNode(NPC);

			if (NPCInfo->homeWp == WAYPOINT_NONE || NPC->waypoint == WAYPOINT_NONE)
			{
				//Heading for or at an invalid waypoint, get out of this b_state
				if (NPCInfo->tempBehavior == BS_SEARCH)
				{
					//if tempbehavior, set tempbehavior to default
					NPCInfo->tempBehavior = BS_DEFAULT;
				}
				else
				{
					//if b_state, change to stand guard
					NPCInfo->behaviorState = BS_STAND_GUARD;
					NPC_BSRunAndShoot();
				}
				return;
			}

			if (NPC->waypoint == NPCInfo->homeWp)
			{
				//Just Reached our homeWp, if this is the first time, run your lostenemyscript
				if (NPCInfo->aiFlags & NPCAI_ENROUTE_TO_HOMEWP)
				{
					NPCInfo->aiFlags &= ~NPCAI_ENROUTE_TO_HOMEWP;
					G_ActivateBehavior(NPC, BSET_LOSTENEMY);
				}
			}

			//gi.Printf("Got there.\n");
			//gi.Printf("Looking...");
			if (!Q_irand(0, 1))
			{
				NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_GUARD_LOOKAROUND1, SETANIM_FLAG_NORMAL);
			}
			else
			{
				NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_GUARD_IDLE1, SETANIM_FLAG_NORMAL);
			}
			NPCInfo->investigateDebounceTime = level.time + Q_irand(3000, 10000);
		}
		else
		{
			NPC_MoveToGoal(qtrue);
		}
	}
	else
	{
		//We're there
		if (NPCInfo->investigateDebounceTime > level.time)
		{
			//Still waiting around for a bit
			//Turn angles every now and then to look around
			if (NPCInfo->tempGoal->waypoint != WAYPOINT_NONE)
			{
				if (!Q_irand(0, 30))
				{
					// NAV_TODO: What if there are no neighbors?
					vec3_t branch_pos = {}, look_dir = {};

					NAV::GetNodePosition(NAV::ChooseRandomNeighbor(NPCInfo->tempGoal->waypoint), branch_pos);

					VectorSubtract(branch_pos, NPCInfo->tempGoal->currentOrigin, look_dir);
					NPCInfo->desiredYaw = AngleNormalize360(vectoyaw(look_dir) + Q_flrand(-45, 45));
				}
			}
		}
		else
		{
			//Just finished waiting
			NPC->waypoint = NAV::GetNearestNode(NPC);

			if (NPC->waypoint == NPCInfo->homeWp)
			{
				// NAV_TODO: What if there are no neighbors?

				const int next_wp = NAV::ChooseRandomNeighbor(NPCInfo->tempGoal->waypoint);
				NAV::GetNodePosition(next_wp, NPCInfo->tempGoal->currentOrigin);
				NPCInfo->tempGoal->waypoint = next_wp;
			}
			else
			{
				//At a branch, so return home
				NAV::GetNodePosition(NPCInfo->homeWp, NPCInfo->tempGoal->currentOrigin);
				NPCInfo->tempGoal->waypoint = NPCInfo->homeWp;
			}

			NPCInfo->investigateDebounceTime = 0;
			//Start moving toward our tempGoal
			NPCInfo->goalEntity = NPCInfo->tempGoal;
			NPC_MoveToGoal(qtrue);
		}
	}

	NPC_UpdateAngles(qtrue, qtrue);
}

/*
-------------------------
NPC_BSSearchStart
-------------------------
*/

void NPC_BSSearchStart(const int home_wp, const bState_t b_state)
{
	//FIXME: Reimplement
	NPCInfo->homeWp = home_wp;
	NPCInfo->tempBehavior = b_state;
	NPCInfo->aiFlags |= NPCAI_ENROUTE_TO_HOMEWP;
	NPCInfo->investigateDebounceTime = 0;
	NAV::GetNodePosition(home_wp, NPCInfo->tempGoal->currentOrigin);
	NPCInfo->tempGoal->waypoint = home_wp;
}

/*
-------------------------
NPC_BSNoClip

  Use in extreme circumstances only
-------------------------
*/

void NPC_BSNoClip()
{
#else
		VectorCopy(apex, NPCS.NPC->pos1);

		//Now we have the apex, aim for it
		height = apex[2] - NPCS.NPC->r.currentOrigin[2];
		if (NPCS.NPC->client->ps.gravity <= 0 || height <= 0)
		{
			// gravity is still 0 before the NPC's first Pmove: the jump velocity below would be NaN
			return;
		}
		time = sqrt(height / (.5 * NPCS.NPC->client->ps.gravity));
		if (!time)
		{
			return;
		}

		// set s.origin2 to the push velocity
		VectorSubtract(apex, NPCS.NPC->r.currentOrigin, NPCS.NPC->client->ps.velocity);
		NPCS.NPC->client->ps.velocity[2] = 0;
		dist = VectorNormalize(NPCS.NPC->client->ps.velocity);

		forward = dist / time;
		VectorScale(NPCS.NPC->client->ps.velocity, forward, NPCS.NPC->client->ps.velocity);

		NPCS.NPC->client->ps.velocity[2] = time * NPCS.NPC->client->ps.gravity;

		NPCS.NPCInfo->jumpState = JS_JUMPING;
		break;
	case JS_JUMPING:

		if (showBBoxes)
		{
			VectorAdd(NPCS.NPC->r.mins, NPCS.NPC->pos1, p1);
			VectorAdd(NPCS.NPC->r.maxs, NPCS.NPC->pos1, p2);
			G_Cube(p1, p2, NPCDEBUG_BLUE, 0.5);
		}

		if (NPCS.NPC->s.groundEntityNum != ENTITYNUM_NONE)
		{
			//Landed, start landing anim
			VectorClear(NPCS.NPC->client->ps.velocity);
			NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_LAND1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			NPCS.NPCInfo->jumpState = JS_LANDING;
		}
		else if (NPCS.NPC->client->ps.legsTimer > 0)
		{
			//Still playing jumping anim
		}
		else
		{
			//still in air, but done with jump anim, play inair anim
			NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_INAIR1, SETANIM_FLAG_OVERRIDE);
		}
		break;
	case JS_LANDING:
	{
		if (NPCS.NPC->client->ps.legsTimer > 0)
		{
			//Still playing landing anim
			return;
		}
		NPCS.NPCInfo->jumpState = JS_WAITING;
		NPCS.NPCInfo->goalEntity = UpdateGoal();
		// If he made it to his goal or his task is no longer pending.
		if (!NPCS.NPCInfo->goalEntity || !trap->ICARUS_TaskIDPending((sharedEntity_t*)NPCS.NPC, TID_MOVE_NAV))
		{
			NPC_ClearGoal();
			NPCS.NPCInfo->goalTime = level.time;
			NPCS.NPCInfo->aiFlags &= ~NPCAI_MOVING;
			NPCS.ucmd.forwardmove = 0;
			NPCS.NPC->flags &= ~FL_NO_KNOCKBACK;
			//Return that the goal was reached
			trap->ICARUS_TaskIDComplete((sharedEntity_t*)NPCS.NPC, TID_MOVE_NAV);
		}
	}
	break;
	case JS_WAITING:
	default:
		NPCS.NPCInfo->jumpState = JS_FACING;
		break;
	}
}

extern qboolean InPlayersPVS(vec3_t point);

void NPC_BSRemove(void)
{
	NPC_UpdateAngles(qtrue, qtrue);

	if (!InPlayersPVS(NPCS.NPC->r.currentOrigin))
	{
		//Care about all clients instead of just 0?
		G_UseTargets2(NPCS.NPC, NPCS.NPC, NPCS.NPC->target3);
		NPCS.NPC->s.eFlags |= EF_NODRAW;
		NPCS.NPC->s.eType = ET_INVISIBLE;
		NPCS.NPC->r.contents = 0;
		NPCS.NPC->health = 0;
		NPCS.NPC->targetname = NULL;

		//Disappear in half a second
		NPCS.NPC->think = G_FreeEntity;
		NPCS.NPC->nextthink = level.time + FRAMETIME;
	}
}

void NPC_BSSearch(void)
{
	NPC_CheckAlertEvents(qtrue, qtrue, -1, qfalse, AEL_DANGER);

	if (NPCS.NPCInfo->scriptFlags & SCF_LOOK_FOR_ENEMIES
		&& NPCS.NPC->client->enemyTeam != NPCTEAM_NEUTRAL)
	{
		//look for enemies
		NPC_CheckEnemy(qtrue, qfalse, qtrue);
		if (NPCS.NPC->enemy)
		{
			//found one
			if (NPCS.NPCInfo->tempBehavior == BS_SEARCH)
			{
				//if tempbehavior, set tempbehavior to default
				NPCS.NPCInfo->tempBehavior = BS_DEFAULT;
			}
			else
			{
				//if b_state, change to run and shoot
				NPCS.NPCInfo->behaviorState = BS_DEFAULT; //BS_HUNT_AND_KILL;
			}
			return;
		}
	}

	if (!NPCS.NPCInfo->investigateDebounceTime)
	{
		//On our way to a tempGoal
		float min_goal_reached_dist_squared = 32 * 32;
		vec3_t vec = { 0 };

		//Keep moving toward our tempGoal
		NPCS.NPCInfo->goalEntity = NPCS.NPCInfo->tempGoal;

		VectorSubtract(NPCS.NPCInfo->tempGoal->r.currentOrigin, NPCS.NPC->r.currentOrigin, vec);
		if (vec[2] < 24)
		{
			vec[2] = 0;
		}

		if (NPCS.NPCInfo->tempGoal->waypoint != WAYPOINT_NONE)
		{
			min_goal_reached_dist_squared = 32 * 32;
		}

		if (VectorLengthSquared(vec) < min_goal_reached_dist_squared)
		{
			//Close enough, just got there
			NPCS.NPC->waypoint = NAV_FindClosestWaypointForEnt(NPCS.NPC, WAYPOINT_NONE);

			if (NPCS.NPCInfo->homeWp == WAYPOINT_NONE || NPCS.NPC->waypoint == WAYPOINT_NONE)
			{
				//Heading for or at an invalid waypoint, get out of this b_state
				if (NPCS.NPCInfo->tempBehavior == BS_SEARCH)
				{
					//if tempbehavior, set tempbehavior to default
					NPCS.NPCInfo->tempBehavior = BS_DEFAULT;
				}
				else
				{
					//if b_state, change to stand guard
					NPCS.NPCInfo->behaviorState = BS_STAND_GUARD;
					NPC_BSRunAndShoot();
				}
				return;
			}

			if (NPCS.NPC->waypoint == NPCS.NPCInfo->homeWp)
			{
				//Just Reached our homeWp, if this is the first time, run your lostenemyscript
				if (NPCS.NPCInfo->aiFlags & NPCAI_ENROUTE_TO_HOMEWP)
				{
					NPCS.NPCInfo->aiFlags &= ~NPCAI_ENROUTE_TO_HOMEWP;
					G_ActivateBehavior(NPCS.NPC, BSET_LOSTENEMY);
				}
			}

			//Com_Printf("Got there.\n");
			//Com_Printf("Looking...");
			if (!Q_irand(0, 1))
			{
				NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_GUARD_LOOKAROUND1, SETANIM_FLAG_NORMAL);
			}
			else
			{
				NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_GUARD_IDLE1, SETANIM_FLAG_NORMAL);
			}
			NPCS.NPCInfo->investigateDebounceTime = level.time + Q_irand(3000, 10000);
		}
		else
		{
			NPC_MoveToGoal(qtrue);
		}
	}
	else
	{
		//We're there
		if (NPCS.NPCInfo->investigateDebounceTime > level.time)
		{
			//Still waiting around for a bit
			//Turn angles every now and then to look around
			if (NPCS.NPCInfo->tempGoal->waypoint != WAYPOINT_NONE)
			{
				if (!Q_irand(0, 30))
				{
					const int next_wp = trap->Nav_GetNodeNumEdges(NPCS.NPCInfo->tempGoal->waypoint);

					if (next_wp != WAYPOINT_NONE)
					{
						const int branchNum = Q_irand(0, next_wp - 1);

						vec3_t branch_pos = { 0 }, lookDir = { 0 };

						const int nextWp = trap->Nav_GetNodeEdge(NPCS.NPCInfo->tempGoal->waypoint, branchNum);
						trap->Nav_GetNodePosition(nextWp, branch_pos);

						VectorSubtract(branch_pos, NPCS.NPCInfo->tempGoal->r.currentOrigin, lookDir);
						NPCS.NPCInfo->desiredYaw = AngleNormalize360(vectoyaw(lookDir) + flrand(-45, 45));
					}
				}
			}
		}
		else
		{
			//Just finished waiting
			NPCS.NPC->waypoint = NAV_FindClosestWaypointForEnt(NPCS.NPC, WAYPOINT_NONE);

			if (NPCS.NPC->waypoint == NPCS.NPCInfo->homeWp)
			{
				const int next_wp = trap->Nav_GetNodeNumEdges(NPCS.NPCInfo->tempGoal->waypoint);

				if (next_wp != WAYPOINT_NONE)
				{
					const int branchNum = Q_irand(0, next_wp - 1);

					const int nextWp = trap->Nav_GetNodeEdge(NPCS.NPCInfo->homeWp, branchNum);
					trap->Nav_GetNodePosition(nextWp, NPCS.NPCInfo->tempGoal->r.currentOrigin);
					NPCS.NPCInfo->tempGoal->waypoint = nextWp;
				}
			}
			else
			{
				//At a branch, so return home
				trap->Nav_GetNodePosition(NPCS.NPCInfo->homeWp, NPCS.NPCInfo->tempGoal->r.currentOrigin);
				NPCS.NPCInfo->tempGoal->waypoint = NPCS.NPCInfo->homeWp;
				/*
				VectorCopy( waypoints[NPCInfo->homeWp].origin, NPCInfo->tempGoal->r.currentOrigin );
				NPCInfo->tempGoal->waypoint = NPCInfo->homeWp;
				//Com_Printf("\nHeading for wp %d...\n", NPCInfo->homeWp);
				*/
			}

			NPCS.NPCInfo->investigateDebounceTime = 0;
			//Start moving toward our tempGoal
			NPCS.NPCInfo->goalEntity = NPCS.NPCInfo->tempGoal;
			NPC_MoveToGoal(qtrue);
		}
	}

	NPC_UpdateAngles(qtrue, qtrue);
}

/*
-------------------------
NPC_BSSearchStart
-------------------------
*/

void NPC_BSSearchStart(const int home_wp, const bState_t b_state)
{
	NPCS.NPCInfo->homeWp = home_wp;
	NPCS.NPCInfo->tempBehavior = b_state;
	NPCS.NPCInfo->aiFlags |= NPCAI_ENROUTE_TO_HOMEWP;
	NPCS.NPCInfo->investigateDebounceTime = 0;
	trap->Nav_GetNodePosition(home_wp, NPCS.NPCInfo->tempGoal->r.currentOrigin);
	NPCS.NPCInfo->tempGoal->waypoint = home_wp;
}

/*
-------------------------
NPC_BSNoClip

  Use in extreme circumstances only
-------------------------
*/

void NPC_BSNoClip(void)
{
#endif
	if (UpdateGoal())
	{
		vec3_t dir = { 0 }, forward = { 0 }, right = { 0 }, angles = { 0 };
#ifdef SP_GAME
		constexpr vec3_t up = { 0, 0, 1 };

		VectorSubtract(NPCInfo->goalEntity->currentOrigin, NPC->currentOrigin, dir);

		vectoangles(dir, angles);
		NPCInfo->desiredYaw = angles[YAW];

		AngleVectors(NPC->currentAngles, forward, right, nullptr);
#else
		const vec3_t up = { 0, 0, 1 };

		VectorSubtract(NPCS.NPCInfo->goalEntity->r.currentOrigin, NPCS.NPC->r.currentOrigin, dir);

		vectoangles(dir, angles);
		NPCS.NPCInfo->desiredYaw = angles[YAW];

		AngleVectors(NPCS.NPC->r.currentAngles, forward, right, NULL);
#endif

		VectorNormalize(dir);

		const float f_dot = DotProduct(forward, dir) * 127;
		const float r_dot = DotProduct(right, dir) * 127;
		const float u_dot = DotProduct(up, dir) * 127;

#ifdef SP_GAME
		ucmd.forwardmove = floor(f_dot);
		ucmd.rightmove = floor(r_dot);
		ucmd.upmove = floor(u_dot);
	}
	else
	{
		//Cut velocity?
		VectorClear(NPC->client->ps.velocity);
	}

	NPC_UpdateAngles(qtrue, qtrue);
}

void NPC_BSWander()
{
	//FIXME: don't actually go all the way to the next waypoint, just move in fits and jerks...?
	NPC_CheckAlertEvents(qtrue, qtrue, -1, qfalse, AEL_DANGER, qfalse);
	//FIXME: do something with these alerts...?
	//FIXME: do the Stormtrooper alert reaction?  (investigation)
	if (NPCInfo->scriptFlags & SCF_LOOK_FOR_ENEMIES
		&& NPC->client->enemyTeam != TEAM_NEUTRAL)
	{
		//look for enemies
		NPC_CheckEnemy(qtrue, qfalse);
		if (NPC->enemy)
		{
			//found one
			if (NPCInfo->tempBehavior == BS_WANDER)
			{
				//if tempbehavior, set tempbehavior to default
				NPCInfo->tempBehavior = BS_DEFAULT;
			}
			else
			{
				//if b_state, change to run and shoot
				NPCInfo->behaviorState = BS_HUNT_AND_KILL;
				NPC_BSRunAndShoot();
			}
			return;
		}
	}

	STEER::Activate(NPC);

	// Are We Doing A Path?
	//----------------------
	bool has_path = NAV::HasPath(NPC);
	if (has_path)
	{
		has_path = NAV::UpdatePath(NPC);
		if (has_path)
		{
			STEER::Path(NPC); // Follow The Path
			STEER::AvoidCollisions(NPC);

			if (NPCInfo->aiFlags & NPCAI_BLOCKED && level.time - NPCInfo->blockedDebounceTime > 1000)
			{
				has_path = false; // find a new one
			}
		}
	}

	if (!has_path)
	{
		// If Debounce Time Has Expired, Choose A New Sub State
		//------------------------------------------------------
		if (NPCInfo->investigateDebounceTime < level.time ||
			NPCInfo->aiFlags & NPCAI_BLOCKED && level.time - NPCInfo->blockedDebounceTime > 1000)
		{
			// Clear Out Flags From The Previous Substate
			//--------------------------------------------
			NPCInfo->aiFlags &= ~NPCAI_OFF_PATH;
			NPCInfo->aiFlags &= ~NPCAI_WALKING;

			// Pick Another Spot
			//-------------------
			const int nextsubstate = Q_irand(0, 10);

			const bool random_path_node = nextsubstate < 9; //(NEXTSUBSTATE<4);

			// Random Path Node
			//------------------
			if (random_path_node)
			{
				// Sometimes, Walk
				//-----------------
				if (Q_irand(0, 1) == 0)
				{
					NPCInfo->aiFlags |= NPCAI_WALKING;
				}

				NPCInfo->investigateDebounceTime = level.time + Q_irand(3000, 10000);
				NAV::FindPath(NPC, NAV::ChooseRandomNeighbor(NAV::GetNearestNode(NPC)));
			}

			// Pathless Wandering
			//--------------------
			else
			{
				NPCInfo->investigateDebounceTime = level.time + Q_irand(2000, 10000);
				NPC_SetAnim(NPC, SETANIM_BOTH, Q_irand(0, 1) == 0 ? BOTH_GUARD_LOOKAROUND1 : BOTH_GUARD_IDLE1,
					SETANIM_FLAG_NORMAL);
			}
		}

		// Ok, So We Don't Have A Path, And Debounce Time Is Still Active, So We Are Either Wandering Or Looking Around
		//--------------------------------------------------------------------------------------------------------------
		else
		{
			if (NPCInfo->aiFlags & NPCAI_OFF_PATH)
			{
				STEER::Wander(NPC);
				STEER::AvoidCollisions(NPC);
			}
			else
			{
				STEER::Stop(NPC);
			}
		}
	}
	STEER::DeActivate(NPC, &ucmd);

	NPC_UpdateAngles(qtrue, qtrue);
}

/*
-------------------------
NPC_BSFlee
-------------------------
*/
extern void G_AddVoiceEvent(const gentity_t* self, int event, int speak_debounce_time);
extern void WP_DropWeapon(gentity_t* dropper, vec3_t velocity);
extern void ChangeWeapon(const gentity_t* ent, int new_weapon);
extern int g_crosshairEntNum;

static qboolean NPC_CanSurrender()
{
	if (NPC->client)
	{
		switch (NPC->client->NPC_class)
		{
#else
		NPCS.ucmd.forwardmove = floor(f_dot);
		NPCS.ucmd.rightmove = floor(r_dot);
		NPCS.ucmd.upmove = floor(u_dot);
	}
	else
	{
		//Cut velocity?
		VectorClear(NPCS.NPC->client->ps.velocity);
	}

	NPC_UpdateAngles(qtrue, qtrue);
}

void NPC_BSWander(void)
{
	//FIXME: don't actually go all the way to the next waypoint, just move in fits and jerks...?
	NPC_CheckAlertEvents(qtrue, qtrue, -1, qfalse, AEL_DANGER);

	if (NPCS.NPCInfo->scriptFlags & SCF_LOOK_FOR_ENEMIES
		&& NPCS.NPC->client->enemyTeam != NPCTEAM_NEUTRAL)
	{
		//look for enemies
		NPC_CheckEnemy(qtrue, qfalse, qtrue);
		if (NPCS.NPC->enemy)
		{
			//found one
			if (NPCS.NPCInfo->tempBehavior == BS_WANDER)
			{
				//if tempbehavior, set tempbehavior to default
				NPCS.NPCInfo->tempBehavior = BS_DEFAULT;
			}
			else
			{
				//if b_state, change to run and shoot
				NPCS.NPCInfo->behaviorState = BS_DEFAULT;
			}
			return;
		}
	}
	if (!NPCS.NPCInfo->investigateDebounceTime)
	{
		//Starting out
		float has_path = 64; //32*32;
		vec3_t vec = { 0 };

		//Keep moving toward our tempGoal
		NPCS.NPCInfo->goalEntity = NPCS.NPCInfo->tempGoal;

		VectorSubtract(NPCS.NPCInfo->tempGoal->r.currentOrigin, NPCS.NPC->r.currentOrigin, vec);

		if (NPCS.NPCInfo->tempGoal->waypoint != WAYPOINT_NONE)
		{
			has_path = 64;
		}

		if (VectorLengthSquared(vec) < has_path)
		{
			//Close enough, just got there
			NPCS.NPC->waypoint = NAV_FindClosestWaypointForEnt(NPCS.NPC, WAYPOINT_NONE);

			if (!Q_irand(0, 1))
			{
				NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_GUARD_LOOKAROUND1, SETANIM_FLAG_NORMAL);
			}
			else
			{
				NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_GUARD_IDLE1, SETANIM_FLAG_NORMAL);
			}
			//Just got here, so Look around for a while
			NPCS.NPCInfo->investigateDebounceTime = level.time + Q_irand(3000, 10000);
		}
		else
		{
			//Keep moving toward goal
			NPC_MoveToGoal(qtrue);
		}
	}
	else
	{
		//We're there
		if (NPCS.NPCInfo->investigateDebounceTime > level.time)
		{
			//Still waiting around for a bit
			//Turn angles every now and then to look around
			if (NPCS.NPCInfo->tempGoal->waypoint != WAYPOINT_NONE)
			{
				if (!Q_irand(0, 30))
				{
					const int numEdges = trap->Nav_GetNodeNumEdges(NPCS.NPCInfo->tempGoal->waypoint);

					if (numEdges != WAYPOINT_NONE)
					{
						const int branchNum = Q_irand(0, numEdges - 1);

						vec3_t branchPos = { 0 }, lookDir = { 0 };

						const int nextWp = trap->Nav_GetNodeEdge(NPCS.NPCInfo->tempGoal->waypoint, branchNum);
						trap->Nav_GetNodePosition(nextWp, branchPos);

						VectorSubtract(branchPos, NPCS.NPCInfo->tempGoal->r.currentOrigin, lookDir);
						NPCS.NPCInfo->desiredYaw = AngleNormalize360(vectoyaw(lookDir) + flrand(-45, 45));
					}
				}
			}
		}
		else
		{
			//Just finished waiting
			NPCS.NPC->waypoint = NAV_FindClosestWaypointForEnt(NPCS.NPC, WAYPOINT_NONE);

			if (NPCS.NPC->waypoint != WAYPOINT_NONE)
			{
				const int numEdges = trap->Nav_GetNodeNumEdges(NPCS.NPC->waypoint);

				if (numEdges != WAYPOINT_NONE)
				{
					const int branchNum = Q_irand(0, numEdges - 1);

					const int nextWp = trap->Nav_GetNodeEdge(NPCS.NPC->waypoint, branchNum);
					trap->Nav_GetNodePosition(nextWp, NPCS.NPCInfo->tempGoal->r.currentOrigin);
					NPCS.NPCInfo->tempGoal->waypoint = nextWp;
				}

				NPCS.NPCInfo->investigateDebounceTime = 0;
				//Start moving toward our tempGoal
				NPCS.NPCInfo->goalEntity = NPCS.NPCInfo->tempGoal;
				NPC_MoveToGoal(qtrue);
			}
		}
	}

	NPC_UpdateAngles(qtrue, qtrue);
}

//check to see if this type of NPC can surrender
extern qboolean g_standard_humanoid(gentity_t* self);

qboolean NPC_CanSurrender(void)
{
	if (NPCS.NPC->client)
	{
		switch (NPCS.NPC->client->NPC_class)
		{
#endif
		case CLASS_ATST:
		case CLASS_CLAW:
		case CLASS_DESANN:
#ifdef SP_GAME
		case CLASS_VADER:
#endif
		case CLASS_FISH:
		case CLASS_FLIER2:
		case CLASS_GALAK:
		case CLASS_GLIDER:
		case CLASS_GONK: // droid
		case CLASS_HOWLER:
		case CLASS_RANCOR:
		case CLASS_SAND_CREATURE:
		case CLASS_WAMPA:
		case CLASS_INTERROGATOR: // droid
		case CLASS_JAN:
		case CLASS_JEDI:
		case CLASS_KYLE:
		case CLASS_LANDO:
		case CLASS_LIZARD:
		case CLASS_LUKE:
		case CLASS_MARK1: // droid
		case CLASS_MARK2: // droid
		case CLASS_GALAKMECH: // droid
		case CLASS_MINEMONSTER:
		case CLASS_MONMOTHA:
		case CLASS_MORGANKATARN:
		case CLASS_MOUSE: // droid
		case CLASS_MURJJ:
		case CLASS_PROBE: // droid
		case CLASS_PROTOCOL: // droid
		case CLASS_R2D2: // droid
		case CLASS_R5D2: // droid
		case CLASS_REBORN:
		case CLASS_REELO:
		case CLASS_REMOTE:
		case CLASS_SEEKER: // droid
		case CLASS_SENTRY:
		case CLASS_SHADOWTROOPER:
		case CLASS_SWAMP:
		case CLASS_TAVION:
		case CLASS_ALORA:
		case CLASS_TUSKEN:
		case CLASS_BOBAFETT:
		case CLASS_ROCKETTROOPER:
		case CLASS_SABER_DROID:
		case CLASS_ASSASSIN_DROID:
		case CLASS_DROIDEKA:
		case CLASS_SBD:
		case CLASS_HAZARD_TROOPER:
		case CLASS_PLAYER:
		case CLASS_VEHICLE:
		case CLASS_MANDO:
		case CLASS_WOOKIE:
#ifdef SP_GAME
		case CLASS_YODA:
			return qfalse;
		default:
			break;
		}
		if (!g_standard_humanoid(NPC))
		{
			return qfalse;
		}
		if (NPC->client->ps.weapon == WP_SABER)
		{
			return qfalse;
		}
	}
	if (NPCInfo)
	{
		if (NPCInfo->aiFlags & NPCAI_BOSS_CHARACTER)
		{
			return qfalse;
		}
		if (NPCInfo->aiFlags & NPCAI_SUBBOSS_CHARACTER)
		{
			return qfalse;
		}
		if (NPCInfo->aiFlags & NPCAI_ROSH)
		{
			return qfalse;
		}
		if (NPCInfo->aiFlags & NPCAI_HEAL_ROSH)
		{
			return qfalse;
		}
	}
	return qtrue;
}

static void NPC_Surrender()
{
	//FIXME: say "don't shoot!" if we weren't already surrendering
	if (NPC->client->ps.weaponTime || PM_InKnockDown(&NPC->client->ps))
	{
		return;
	}
	if (!NPC_CanSurrender())
	{
		return;
	}
	if (NPC->s.weapon != WP_NONE &&
		NPC->s.weapon != WP_MELEE &&
		NPC->s.weapon != WP_SABER)
	{
		WP_DropWeapon(NPC, nullptr);
	}
	if (NPCInfo->surrenderTime < level.time - 5000)
	{
		//haven't surrendered for at least 6 seconds, tell them what you're doing
		//FIXME: need real dialogue EV_SURRENDER
		NPCInfo->blockedSpeechDebounceTime = 0; //make sure we say this
		G_AddVoiceEvent(NPC, Q_irand(EV_PUSHED1, EV_PUSHED3), 3000);
	}

	// Already Surrendering?  If So, Just Update Animations
	//------------------------------------------------------
	if (NPCInfo->surrenderTime > level.time)
	{
		if (NPC->client->ps.torsoAnim == BOTH_COWER1_START && NPC->client->ps.torsoAnimTimer <= 100)
		{
			NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_COWER1, SETANIM_FLAG_HOLD | SETANIM_FLAG_OVERRIDE);
			NPCInfo->surrenderTime = level.time + NPC->client->ps.torsoAnimTimer;
		}
		if (NPC->client->ps.torsoAnim == BOTH_COWER1 && NPC->client->ps.torsoAnimTimer <= 100)
		{
			NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_COWER1_STOP, SETANIM_FLAG_HOLD | SETANIM_FLAG_OVERRIDE);
			NPCInfo->surrenderTime = level.time + NPC->client->ps.torsoAnimTimer;
		}
	}

	// New To The Surrender, So Start The Animation
	//----------------------------------------------
	else
	{
		if (NPC->client->NPC_class == CLASS_JAWA && NPC->client->ps.weapon == WP_NONE)
		{
			//an unarmed Jawa is very scared
			NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_COWER1, SETANIM_FLAG_HOLD | SETANIM_FLAG_OVERRIDE);
			//FIXME: stop doing this if decide to take off and run
		}
		else
		{
			// A Big Monster?  OR: Being Tracked By A Homing Rocket?  So Do The Cower Sequence
			//------------------------------------------
			if (NPC->enemy && NPC->enemy->client && NPC->enemy->client->NPC_class == CLASS_RANCOR || !TIMER_Done(
				NPC, "rocketChasing"))
			{
				NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_COWER1_START, SETANIM_FLAG_HOLD | SETANIM_FLAG_OVERRIDE);
			}

			// Otherwise, Use The Old Surrender "Arms In Air" Animation
			//----------------------------------------------------------
			else
			{
				NPC_SetAnim(NPC, SETANIM_TORSO, TORSO_SURRENDER_START, SETANIM_FLAG_HOLD | SETANIM_FLAG_OVERRIDE);
				NPC->client->ps.torsoAnimTimer = Q_irand(3000, 8000); // Pretend the anim lasts longer
			}
		}
		NPCInfo->surrenderTime = level.time + NPC->client->ps.torsoAnimTimer + 1000;
	}
}

qboolean NPC_CheckSurrender()
{
	if (!g_AIsurrender->integer
		&& NPC->client->NPC_class != CLASS_UGNAUGHT
		&& NPC->client->NPC_class != CLASS_JAWA)
	{
		//not enabled
		return qfalse;
	}
	if (!Q3_TaskIDPending(NPC, TID_MOVE_NAV) //not scripted to go somewhere
		&& NPC->client->ps.groundEntityNum != ENTITYNUM_NONE //not in the air
		&& !NPC->client->ps.weaponTime && !PM_InKnockDown(&NPC->client->ps) //not firing and not on the ground
		&& NPC->enemy && NPC->enemy->client && NPC->enemy->enemy == NPC && NPC->enemy->s.weapon != WP_NONE && (NPC->
			enemy->s.weapon != WP_MELEE || (NPC->enemy->client->NPC_class == CLASS_RANCOR || NPC->enemy->client->
				NPC_class == CLASS_WAMPA)) //enemy is using a weapon or is a Rancor or Wampa
		&& NPC->enemy->health > 20 && NPC->enemy->painDebounceTime < level.time - 3000 && NPC->enemy->client->ps.
		forcePowerDebounce[FP_SABER_DEFENSE] < level.time - 1000)
	{
		//don't surrender if scripted to run somewhere or if we're in the air or if we're busy or if we don't have an enemy or if the enemy is not mad at me or is hurt or not a threat or busy being attacked
		//FIXME: even if not in a group, don't surrender if there are other enemies in the PVS and within a certain range?
		if (NPC->s.weapon != WP_ROCKET_LAUNCHER
			&& NPC->s.weapon != WP_CONCUSSION
			&& NPC->s.weapon != WP_REPEATER
			&& NPC->s.weapon != WP_Z6_ROTARY_CANNON
			&& NPC->s.weapon != WP_FLECHETTE
			&& NPC->s.weapon != WP_SABER)
		{
			//jedi and heavy weapons guys never surrender
			//FIXME: rework all this logic into some orderly fashion!!!
			if (NPC->s.weapon != WP_NONE)
			{
				//they have a weapon so they'd have to drop it to surrender
				//don't give up unless low on health
				if (NPC->health > 25 || NPC->health >= NPC->max_health)
				{
					return qfalse;
				}
				if (g_crosshairEntNum == NPC->s.number && NPC->painDebounceTime > level.time)
				{
					//if he just shot me, always give up
					//fall through
				}
				else
				{
					//don't give up unless facing enemy and he's very close
					if (!InFOV(player, NPC, 60, 30))
					{
						//I'm not looking at them
						return qfalse;
					}
					if (DistanceSquared(NPC->currentOrigin, player->currentOrigin) < 65536/*256*256*/)
					{
						//they're not close
						return qfalse;
					}
					if (!gi.inPVS(NPC->currentOrigin, player->currentOrigin))
					{
						//they're not in the same room
						return qfalse;
					}
				}
			}
			if (!NPCInfo->group || NPCInfo->group && NPCInfo->group->numGroup <= 1)
			{
				//I'm alone but I was in a group//FIXME: surrender anyway if just melee or no weap?
				if (NPC->s.weapon == WP_NONE
					//NPC has a weapon
					|| NPC->enemy == player
					// SJE: enemy can be NULL here - guard the two lines below
					|| NPC->enemy && NPC->enemy->s.weapon == WP_SABER && NPC->enemy->client && NPC->enemy->client->ps.SaberActive()
					|| NPC->enemy && NPC->enemy->NPC && NPC->enemy->NPC->group && NPC->enemy->NPC->group->numGroup > 2)
				{
					//surrender only if have no weapon or fighting a player or jedi or if we are outnumbered at least 3 to 1
					if (NPC->enemy == player)
					{
						//player is the guy I'm running from
						if (g_crosshairEntNum == NPC->s.number)
						{
							//give up if player is aiming at me
							NPC_Surrender();
							NPC_UpdateAngles(qtrue, qtrue);
							return qtrue;
						}
						if (player->s.weapon == WP_SABER)
						{
							//player is using saber
							if (InFOV(NPC, player, 60, 30))
							{
								//they're looking at me
								if (DistanceSquared(NPC->currentOrigin, player->currentOrigin) < 16384/*128*128*/)
								{
									//they're close
									if (gi.inPVS(NPC->currentOrigin, player->currentOrigin))
									{
										//they're in the same room
										NPC_Surrender();
										NPC_UpdateAngles(qtrue, qtrue);
										return qtrue;
									}
								}
							}
						}
					}
					else if (NPC->enemy)
					{
						//???
						//should NPC's surrender to others?
						if (InFOV(NPC, NPC->enemy, 30, 30))
						{
							//they're looking at me
							float max_dist = 64 + NPC->maxs[0] * 1.5 + NPC->enemy->maxs[0] * 1.5;
							max_dist *= max_dist;
							if (DistanceSquared(NPC->currentOrigin, NPC->enemy->currentOrigin) < max_dist)
							{
								//they're close
								if (gi.inPVS(NPC->currentOrigin, NPC->enemy->currentOrigin))
								{
									//they're in the same room
									//FIXME: should player-team NPCs not fire on surrendered NPCs?
									NPC_Surrender();
									NPC_UpdateAngles(qtrue, qtrue);
									return qtrue;
								}
							}
						}
					}
				}
			}
		}
	}
	return qfalse;
}

extern int NPC_CheckMultipleEnemies(const gentity_t* closest_to, int enemy_team, qboolean check_vis);
extern void WP_MeleeTime(gentity_t* meleer);

static qboolean NPC_CheckSubmit(const qboolean no_escape = qfalse)
{
	if (!g_AIsurrender->integer
		&& NPC->client->NPC_class != CLASS_UGNAUGHT
		&& NPC->client->NPC_class != CLASS_JAWA)
	{
		//not enabled
		return qfalse;
	}
	if (NPC->s.weapon != WP_NONE && NPC->s.weapon != WP_MELEE)
	{
		return qfalse;
	}
	if (!Q3_TaskIDPending(NPC, TID_MOVE_NAV) //not scripted to go somewhere
		&& NPC->client->ps.groundEntityNum != ENTITYNUM_NONE //not in the air
		&& !NPC->client->ps.weaponTime && !PM_InKnockDown(&NPC->client->ps) //not firing and not on the ground
		&& NPC->enemy && NPC->enemy->client && NPC->enemy->s.weapon != WP_NONE && (NPC->enemy->s.weapon != WP_MELEE || (
			NPC->enemy->client->NPC_class == CLASS_RANCOR || NPC->enemy->client->NPC_class == CLASS_WAMPA))
		//enemy is using a weapon or is a Rancor or Wampa
		&& NPC->enemy->health > 20 && NPC->enemy->painDebounceTime < level.time - 3000 && NPC->enemy->client->ps.
		forcePowerDebounce[FP_SABER_DEFENSE] < level.time - 1000)
	{
		//don't surrender if scripted to run somewhere or if we're in the air or if we're busy or if we don't have an enemy or if the enemy is not mad at me or is hurt or not a threat or busy being attacked
		//FIXME: even if not in a group, don't surrender if there are other enemies in the PVS and within a certain range?

		//we "might" surrender, check number of enemies
		const int numEnemies = NPC_CheckMultipleEnemies(NPC, NPC->client->enemyTeam, qtrue);
		if (NPCInfo->group)

			//0 means there is a 1-1 ratio, < 0 means my group is bigger by x, > 0 means my group is smaller by x

			if (numEnemies == 1 && (NPC->enemy->s.weapon == WP_MELEE || NPC->enemy->s.weapon == WP_NONE))
			{
				//maybe we should try to melee fight? Or at least don't officially surrender... just kind of stand there
				WP_MeleeTime(NPC);
			}

		if (no_escape)
		{
			//I was fleeing but I got cornered, I don't have other options so have to give up...
			NPC_Surrender();
			NPC_UpdateAngles(qtrue, qtrue);
			return qtrue;
		}

		if (NPCInfo->group && NPCInfo->group->numGroup > 1
			|| NPCInfo->group && NPCInfo->group->numGroup > numEnemies)
		{
			//FIXME: I'm not alone... maybe less likely to surrender?
		}

		if (NPC->s.weapon == WP_NONE)
		{
			//surrender only if have no weapon or fighting a player or jedi or if we are outnumbered at least 3 to 1
			if (NPC->enemy == player)
			{
				//player is the guy I'm running from
				if (g_crosshairEntNum == NPC->s.number && InFOV(player, NPC, 60, 30)
					|| DistanceSquared(NPC->currentOrigin, player->currentOrigin) < 256 * 256
					|| DistanceSquared(NPC->currentOrigin, player->currentOrigin) < 512 * 512 && (InFOV(
						NPC, player, 60, 30) || numEnemies > 1))
				{
					//give up if I see player aiming at me, player is very close, or player is near and watching me/has buddies
					NPC_Surrender();
					NPC_UpdateAngles(qtrue, qtrue);
					return qtrue;
				}
			}
			else if (NPC->enemy)
			{
				//running from another NPC
				if (InFOV(NPC, NPC->enemy, 30, 30) || numEnemies > 1)
				{
					//they're looking at me or have friends
					float max_dist = 256;
					float max_dist_mult_enemies = 512;
					max_dist *= max_dist;
					max_dist_mult_enemies *= max_dist_mult_enemies;
					if (DistanceSquared(NPC->currentOrigin, NPC->enemy->currentOrigin) < max_dist
						|| numEnemies > 1 && DistanceSquared(NPC->currentOrigin, NPC->enemy->currentOrigin) <
						max_dist_mult_enemies
						|| NPC->painDebounceTime > level.time)
					{
						//they're very close, or somewhat close and multiple enemies, or they just hit me
						if (gi.inPVS(NPC->currentOrigin, NPC->enemy->currentOrigin))
						{
							//they're in the same room
							NPC_Surrender();
							NPC_UpdateAngles(qtrue, qtrue);
							return qtrue;
						}
					}
				}
			}
		}
	}

	return qfalse;
}

static void NPC_JawaFleeSound()
{
	if (NPC
		&& NPC->client
		&& NPC->client->NPC_class == CLASS_JAWA
		&& !Q_irand(0, 3)
		&& NPCInfo->blockedSpeechDebounceTime < level.time
		&& !Q3_TaskIDPending(NPC, TID_CHAN_VOICE))
	{
		//ooteenee!!!!
		//Com_Printf( "ooteenee!!!!\n" );
		G_SoundOnEnt(NPC, CHAN_VOICE, "sound/chars/jawa/misc/ooh-tee-nee.mp3");
		NPCInfo->blockedSpeechDebounceTime = level.time + 2000;
	}
}

extern gentity_t* NPC_SearchForWeapons();
#else
			return qfalse;
		default:
			break;
		}
		if (!g_standard_humanoid(NPCS.NPC))
		{
			return qfalse;
		}
		if (NPCS.NPC->client->ps.weapon == WP_SABER)
		{
			return qfalse;
		}
	}

	if (NPCS.NPCInfo)
	{
		if (NPCS.NPCInfo->aiFlags & NPCAI_BOSS_CHARACTER)
		{
			return qfalse;
		}
		if (NPCS.NPCInfo->aiFlags & NPCAI_SUBBOSS_CHARACTER)
		{
			return qfalse;
		}
		if (NPCS.NPCInfo->aiFlags & NPCAI_ROSH)
		{
			return qfalse;
		}
		if (NPCS.NPCInfo->aiFlags & NPCAI_HEAL_ROSH)
		{
			return qfalse;
		}
	}
	return qtrue;
}

/*
-------------------------
NPC_BSFlee
-------------------------
*/
extern void G_AddVoiceEvent(const gentity_t* self, int event, int speak_debounce_time);
extern void WP_DropWeapon(gentity_t* dropper, vec3_t velocity);
extern void ChangeWeapon(const gentity_t* ent, int new_weapon);

void NPC_Surrender(void)
{
	//FIXME: say "don't shoot!" if we weren't already surrendering
	if (NPCS.NPC->client->ps.weaponTime || PM_InKnockDown(&NPCS.NPC->client->ps))
	{
		return;
	}
	//certain NPC classes should surrender
	if (!NPC_CanSurrender())
	{
		return;
	}
	if (NPCS.NPC->s.weapon != WP_NONE &&
		NPCS.NPC->s.weapon != WP_MELEE &&
		NPCS.NPC->s.weapon != WP_SABER)
	{
		vec3_t tossAngle = { 0 };

		AngleVectors(NPCS.NPC->client->ps.viewangles, tossAngle, NULL, NULL);

		TossClientWeapon(NPCS.NPC, tossAngle, 500);
	}
	if (NPCS.NPCInfo->surrenderTime < level.time - 5000)
	{
		//haven't surrendered for at least 6 seconds, tell them what you're doing
		//FIXME: need real dialogue EV_SURRENDER
		NPCS.NPCInfo->blockedSpeechDebounceTime = 0; //make sure we say this
		G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_PUSHED1, EV_PUSHED3), 3000);
	}
	// Already Surrendering?  If So, Just Update Animations
	//------------------------------------------------------
	if (NPCS.NPCInfo->surrenderTime > level.time)
	{
		if (NPCS.NPC->client->ps.torsoAnim == BOTH_COWER1_START && NPCS.NPC->client->ps.torsoTimer <= 100)
		{
			NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_COWER1, SETANIM_FLAG_HOLD | SETANIM_FLAG_OVERRIDE);
			NPCS.NPCInfo->surrenderTime = level.time + NPCS.NPC->client->ps.torsoTimer;
		}
		if (NPCS.NPC->client->ps.torsoAnim == BOTH_COWER1 && NPCS.NPC->client->ps.torsoTimer <= 100)
		{
			NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_COWER1_STOP, SETANIM_FLAG_HOLD | SETANIM_FLAG_OVERRIDE);
			NPCS.NPCInfo->surrenderTime = level.time + NPCS.NPC->client->ps.torsoTimer;
		}
	}

	// New To The Surrender, So Start The Animation
	//----------------------------------------------
	else
	{
		if (NPCS.NPC->client->NPC_class == CLASS_JAWA && NPCS.NPC->client->ps.weapon == WP_NONE)
		{
			//an unarmed Jawa is very scared
			NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_COWER1, SETANIM_FLAG_HOLD | SETANIM_FLAG_OVERRIDE);
		}
		else
		{
			// A Big Monster?  OR: Being Tracked By A Homing Rocket?  So Do The Cower Sequence
			//------------------------------------------
			if (NPCS.NPC->enemy && NPCS.NPC->enemy->client && NPCS.NPC->enemy->client->NPC_class == CLASS_RANCOR || !
				TIMER_Done(NPCS.NPC, "rocketChasing"))
			{
				NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_COWER1_START, SETANIM_FLAG_HOLD | SETANIM_FLAG_OVERRIDE);
			}

			// Otherwise, Use The Old Surrender "Arms In Air" Animation
			//----------------------------------------------------------
			else
			{
				NPC_SetAnim(NPCS.NPC, SETANIM_TORSO, TORSO_SURRENDER_START, SETANIM_FLAG_HOLD | SETANIM_FLAG_OVERRIDE);
				NPCS.NPC->client->ps.torsoTimer = Q_irand(3000, 8000); // Pretend the anim lasts longer
			}
		}
		NPCS.NPCInfo->surrenderTime = level.time + NPCS.NPC->client->ps.torsoTimer + 1000;
	}
}

qboolean NPC_CheckSurrender(void)
{
	if (!g_AIsurrender.integer
		&& NPCS.NPC->client->NPC_class != CLASS_UGNAUGHT
		&& NPCS.NPC->client->NPC_class != CLASS_JAWA)
	{
		//not enabled (SP: g_AIsurrender)
		return qfalse;
	}
	if (!trap->ICARUS_TaskIDPending((sharedEntity_t*)NPCS.NPC, TID_MOVE_NAV)
		&& NPCS.NPC->client->ps.groundEntityNum != ENTITYNUM_NONE
		&& !NPCS.NPC->client->ps.weaponTime && !PM_InKnockDown(&NPCS.NPC->client->ps)
		&& NPCS.NPC->enemy && NPCS.NPC->enemy->client && NPCS.NPC->enemy->enemy == NPCS.NPC && NPCS.NPC->enemy->s.weapon
		!= WP_NONE && NPCS.NPC->enemy->s.weapon != WP_STUN_BATON
		&& NPCS.NPC->enemy->health > 20 && NPCS.NPC->enemy->painDebounceTime < level.time - 3000 && NPCS.NPC->enemy->
		client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] < level.time - 1000)
	{
		//don't surrender if scripted to run somewhere or if we're in the air or if we're busy or if we don't have an enemy or if the enemy is not mad at me or is hurt or not a threat or busy being attacked
		//FIXME: even if not in a group, don't surrender if there are other enemies in the PVS and within a certain range?
		if (NPCS.NPC->s.weapon != WP_ROCKET_LAUNCHER
			&& NPCS.NPC->s.weapon != WP_CONCUSSION
			&& NPCS.NPC->s.weapon != WP_REPEATER
			&& NPCS.NPC->s.weapon != WP_FLECHETTE
			&& NPCS.NPC->s.weapon != WP_SABER)
		{
			//jedi and heavy weapons guys never surrender
			//FIXME: rework all this logic into some orderly fashion!!!
			if (NPCS.NPC->s.weapon != WP_NONE)
			{
				//they have a weapon so they'd have to drop it to surrender
				//don't give up unless low on health
				if (NPCS.NPC->health > 25 || NPCS.NPC->health >= NPCS.NPC->client->pers.maxHealth)
				{
					//rwwFIXMEFIXME: Keep max health not a ps state?
					return qfalse;
				}
				//if ( g_crosshairEntNum == NPC->s.number && NPC->painDebounceTime > level.time )
				if (NPC_SomeoneLookingAtMe(NPCS.NPC) && NPCS.NPC->painDebounceTime > level.time)
				{
					//if he just shot me, always give up
					//fall through
				}
				else
				{
					//don't give up unless facing enemy and he's very close
					if (!InFOV(NPCS.NPC->enemy, NPCS.NPC, 60, 30))
					{
						//I'm not looking at them
						return qfalse;
					}
					if (DistanceSquared(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin) < 65536/*256*256*/)
					{
						//they're not close
						return qfalse;
					}
					if (!trap->InPVS(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin))
					{
						//they're not in the same room
						return qfalse;
					}
				}
			}

			if (!NPCS.NPCInfo->group || NPCS.NPCInfo->group && NPCS.NPCInfo->group->numGroup <= 1)
			{
				//I'm alone but I was in a group//FIXME: surrender anyway if just melee or no weap?
				if (NPCS.NPC->s.weapon == WP_NONE
					//NPC has a weapon
					|| NPCS.NPC->enemy && NPCS.NPC->enemy->s.number < MAX_CLIENTS
					// SJE: enemy can be NULL here (it is tested on the line above) - guard the two lines below
					|| NPCS.NPC->enemy && NPCS.NPC->enemy->s.weapon == WP_SABER && NPCS.NPC->enemy->client && NPCS.NPC->enemy->client->ps.
					saberHolstered < 2
					|| NPCS.NPC->enemy && NPCS.NPC->enemy->NPC && NPCS.NPC->enemy->NPC->group && NPCS.NPC->enemy->NPC->group->numGroup > 2)
				{
					//surrender only if have no weapon or fighting a player or jedi or if we are outnumbered at least 3 to 1
					if (NPCS.NPC->enemy && NPCS.NPC->enemy->s.number < MAX_CLIENTS)
					{
						//player is the guy I'm running from
						if (NPC_SomeoneLookingAtMe(NPCS.NPC))
						{
							//give up if player is aiming at me
							NPC_Surrender();
							NPC_UpdateAngles(qtrue, qtrue);
							return qtrue;
						}
						if (NPCS.NPC->enemy->s.weapon == WP_SABER)
						{
							//player is using saber
							if (InFOV(NPCS.NPC, NPCS.NPC->enemy, 60, 30))
							{
								//they're looking at me
								if (DistanceSquared(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin) <
									16384)
								{
									//they're close
									if (trap->InPVS(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin))
									{
										//they're in the same room
										NPC_Surrender();
										NPC_UpdateAngles(qtrue, qtrue);
										return qtrue;
									}
								}
							}
						}
					}
					else if (NPCS.NPC->enemy)
					{
						//???
						//should NPC's surrender to others?
						if (InFOV(NPCS.NPC, NPCS.NPC->enemy, 30, 30))
						{
							//they're looking at me
							float max_dist = 64 + NPCS.NPC->r.maxs[0] * 1.5 + NPCS.NPC->enemy->r.maxs[0] * 1.5;
							max_dist *= max_dist;
							if (DistanceSquared(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin) < max_dist)
							{
								//they're close
								if (trap->InPVS(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin))
								{
									//they're in the same room
									NPC_Surrender();
									NPC_UpdateAngles(qtrue, qtrue);
									return qtrue;
								}
							}
						}
					}
				}
			}
		}
	}
	return qfalse;
}

extern void G_SoundOnEnt(gentity_t* ent, soundChannel_t channel, const char* sound_path);

void NPC_JawaFleeSound(void)
{
	if (NPCS.NPC
		&& NPCS.NPC->client
		&& NPCS.NPC->client->NPC_class == CLASS_JAWA
		&& !Q_irand(0, 3)
		&& NPCS.NPCInfo->blockedSpeechDebounceTime < level.time
		&& !trap->ICARUS_TaskIDPending((sharedEntity_t*)NPCS.NPC, TID_CHAN_VOICE))
	{
		//ooteenee!!!!
		G_SoundOnEnt(NPCS.NPC, CHAN_VOICE, "sound/chars/jawa/misc/ooh-tee-nee.mp3");
		NPCS.NPCInfo->blockedSpeechDebounceTime = level.time + 2000;
	}
}

extern gentity_t* NPC_SearchForWeapons(void);
#endif
extern qboolean G_CanPickUpWeapons(const gentity_t* other);

#ifdef SP_GAME
qboolean NPC_BSFlee()
{
	float enemy_too_close_dist = 50.0f;
	bool reached_escape_point = false;
	const bool in_surrender = level.time < NPCInfo->surrenderTime;

	if (NPCInfo->surrenderTime - level.time < 4000 && NPC_CheckSubmit())
	{
		//currently or just finished surrendering
		return qfalse;
	}

	if (TIMER_Done(NPC, "flee") && NPCInfo->tempBehavior == BS_FLEE)
	{
		NPCInfo->tempBehavior = BS_DEFAULT;
		NPCInfo->squadState = SQUAD_IDLE;
	}
	// Check For Enemies And Alert Events
	//------------------------------------
	NPC_CheckEnemy(qtrue, qfalse);
	NPC_CheckAlertEvents(qtrue, qtrue, -1, qfalse, AEL_DANGER, qfalse);

	if (NPC->enemy && G_ClearLOS(NPC, NPC->enemy))
	{
		NPCInfo->enemyLastSeenTime = level.time;
	}
	const bool enemy_recently_seen = NPC->enemy && level.time - NPCInfo->enemyLastSeenTime < 3000;
	if (enemy_recently_seen)
	{
		if (NPC->enemy->client && NPC->enemy->client->NPC_class == CLASS_RANCOR)
		{
			enemy_too_close_dist = 400.0f;
		}
		enemy_too_close_dist += NPC->maxs[0] + NPC->enemy->maxs[0];
	}

	// Look For Weapons To Pick Up
	//-----------------------------
	if (enemy_recently_seen && // Is There An Enemy Near?
		NPC->client->NPC_class != CLASS_PRISONER && // Prisoners can't pickup weapons
		NPCInfo->rank > RANK_CIVILIAN && // Neither can civilians
		TIMER_Done(NPC, "panic") && // Panic causes him to run for a bit, don't pickup weapons
		TIMER_Done(NPC, "CheckForWeaponToPickup") &&
		G_CanPickUpWeapons(NPC) //Allowed To Pick Up Dropped Weapons
		)
	{
		gentity_t* found_weap = NPC_SearchForWeapons();

		// Ok, There Is A Weapon!  Try Going To It!
		//------------------------------------------
		if (found_weap && NAV::SafePathExists(NPC->currentOrigin, found_weap->currentOrigin, NPC->enemy->currentOrigin,
			150.0f))
		{
			NAV::ClearPath(NPC); // Remove Any Old Path

			NPCInfo->goalEntity = found_weap; // Change Our Target Goal
			NPCInfo->goalRadius = 30.0f; // 30 good enough?

			TIMER_Set(NPC, "CheckForWeaponToPickup", Q_irand(1000, 5000) * 10);
		}

		// Look Again Soon
		//-----------------
		else
		{
			TIMER_Set(NPC, "CheckForWeaponToPickup", Q_irand(1000, 5000));
		}
	}

	// If Attempting To Get To An Entity That Is Gone, Clear The Pointer
	//-------------------------------------------------------------------
	if (NPCInfo->goalEntity
		&& !Q3_TaskIDPending(NPC, TID_MOVE_NAV)
		&& NPC->enemy
		&& Distance(NPCInfo->goalEntity->currentOrigin, NPC->enemy->currentOrigin) < enemy_too_close_dist)
	{
		//our goal is too close to our enemy, dump it...
		NPCInfo->goalEntity = nullptr;
	}
	if (NPCInfo->goalEntity && !NPCInfo->goalEntity->inuse)
	{
		NPCInfo->goalEntity = nullptr;
	}
	const bool has_escape_point = NPCInfo->goalEntity && NPCInfo->goalRadius != 0.0f;

	STEER::Activate(NPC);
	{
		// Have We Reached The Escape Point?
		//-----------------------------------
		if (has_escape_point && STEER::Reached(NPC, NPCInfo->goalEntity, NPCInfo->goalRadius, false))
		{
			if (Q3_TaskIDPending(NPC, TID_MOVE_NAV))
			{
				Q3_TaskIDComplete(NPC, TID_MOVE_NAV);
			}
			reached_escape_point = true;
		}

		// If Super Close To The Enemy, Run In The Other Direction
		//---------------------------------------------------------
		if (enemy_recently_seen &&
			Distance(NPC->enemy->currentOrigin, NPC->currentOrigin) < enemy_too_close_dist)
		{
			STEER::Evade(NPC, NPC->enemy);
			STEER::AvoidCollisions(NPC);
		}

		// If Already At The Escape Point, Or Surrendering, Don't Move
		//-------------------------------------------------------------
		else if (reached_escape_point || in_surrender)
		{
			STEER::Stop(NPC);
		}
		else
		{
			bool move_success = false;
			// Try To Get To The Escape Point
			//--------------------------------
			if (has_escape_point)
			{
				move_success = STEER::GoTo(NPC, NPCInfo->goalEntity, true);
				if (!move_success)
				{
					move_success = NAV::GoTo(NPC, NPCInfo->goalEntity, 0.3f);
				}
			}

			// Cant Get To The Escape Point, So If There Is An Enemy
			//-------------------------------------------------------
			if (!move_success && enemy_recently_seen)
			{
				// Try To Get To The Farthest Combat Point From Him
				//--------------------------------------------------
				const NAV::TNodeHandle nbr = NAV::ChooseFarthestNeighbor(NPC, NPC->enemy->currentOrigin, 0.25f);
				if (nbr > 0)
				{
					move_success = STEER::GoTo(NPC, NAV::GetNodePosition(nbr), true);
					if (!move_success)
					{
						move_success = NAV::GoTo(NPC, nbr, 0.3f);
					}
				}
			}

			// If We Still Can't (Or Don't Need To) Move, Just Stop
			//------------------------------------------------------
			if (!move_success)
			{
				STEER::Stop(NPC);
			}
		}
	}
	STEER::DeActivate(NPC, &ucmd);

	// Is There An Enemy Around?
	//---------------------------
	if (enemy_recently_seen)
	{
		// Time To Surrender?
		//--------------------
		if (TIMER_Done(NPC, "panic"))
		{
			//done panicking, time to realize we're dogmeat, if we haven't been able to flee for a few seconds
			if (level.time - NPC->lastMoveTime > 3000 && level.time - NPCInfo->surrenderTime > 3000)
				//and haven't just finished surrendering
			{
				NPC_FaceEnemy();
				NPC_Surrender();
			}
		}

		// Time To Choose A New Escape Point?
		//------------------------------------
		if ((!has_escape_point || reached_escape_point) && TIMER_Done(NPC, "FindNewEscapePointDebounce"))
		{
			TIMER_Set(NPC, "FindNewEscapePointDebounce", 2500);

			const int escape_point = NPC_FindCombatPoint(
				NPC->currentOrigin,
				NPC->enemy->currentOrigin,
				NPC->currentOrigin,
				CP_COVER | CP_AVOID_ENEMY | CP_HAS_ROUTE,
				128);
			if (escape_point != -1)
			{
				NPC_JawaFleeSound();
				NPC_SetCombatPoint(escape_point);
				NPC_SetMoveGoal(NPC, level.combatPoints[escape_point].origin, 8, qtrue, escape_point);
			}
		}
	}

	// If Only Temporarly In Flee, Think About Perhaps Returning To Combat
	//---------------------------------------------------------------------
	if (NPCInfo->tempBehavior == BS_FLEE &&
		TIMER_Done(NPC, "flee") &&
		NPC->s.weapon != WP_NONE &&
		NPC->s.weapon != WP_MELEE)
	{
		NPCInfo->tempBehavior = BS_DEFAULT;
	}

	// Always Update Angles
	//----------------------
	NPC_UpdateAngles(qtrue, qtrue);
	if (reached_escape_point)
	{
		return qtrue;
	}

	NPC_CheckGetNewWeapon();
	return qfalse;
}

void NPC_StartFlee(gentity_t* enemy, vec3_t danger_point, const int danger_level, const int flee_time_min,
	const int flee_time_max)
{
	if (Q3_TaskIDPending(NPC, TID_MOVE_NAV))
	{
		//running somewhere that a script requires us to go, don't interrupt that!
		return;
	}

	if (NPCInfo->scriptFlags & SCF_DONT_FLEE) // no flee for you
	{
		return;
	}

	//if have a fleescript, run that instead
	if (G_ActivateBehavior(NPC, BSET_FLEE))
	{
		return;
	}

	//FIXME: play a flee sound?  Appropriate to situation?
	if (enemy)
	{
		NPC_JawaFleeSound();
		G_SetEnemy(NPC, enemy);
	}

	//FIXME: if don't have a weapon, find nearest one we have a route to and run for it?
	int cp = -1;
	if (danger_level > AEL_DANGER || NPC->s.weapon == WP_NONE || (!NPCInfo->group || NPCInfo->group->numGroup <= 1) &&
		NPC->health <= 10)
	{
		//IF either great danger OR I have no weapon OR I'm alone and low on health, THEN try to find a combat point out of PVS
		cp = NPC_FindCombatPoint(NPC->currentOrigin, danger_point, NPC->currentOrigin,
			CP_COVER | CP_AVOID | CP_HAS_ROUTE | CP_NO_PVS, 128);
	}
	//FIXME: still happens too often...
	if (cp == -1)
	{
		//okay give up on the no PVS thing
		cp = NPC_FindCombatPoint(NPC->currentOrigin, danger_point, NPC->currentOrigin,
			CP_COVER | CP_AVOID | CP_HAS_ROUTE, 128);
		if (cp == -1)
		{
			//okay give up on the avoid
			cp = NPC_FindCombatPoint(NPC->currentOrigin, danger_point, NPC->currentOrigin, CP_COVER | CP_HAS_ROUTE, 128);
			if (cp == -1)
			{
				//okay give up on the cover
				cp = NPC_FindCombatPoint(NPC->currentOrigin, danger_point, NPC->currentOrigin, CP_HAS_ROUTE, 128);
			}
		}
	}

	//see if we got a valid one
	if (cp != -1)
	{
		//found a combat point
		NPC_SetCombatPoint(cp);
		NPC_SetMoveGoal(NPC, level.combatPoints[cp].origin, 8, qtrue, cp);
		NPCInfo->behaviorState = BS_HUNT_AND_KILL;
		NPCInfo->tempBehavior = BS_DEFAULT;
	}
	else
	{
		//need to just run like hell!
		if (NPC->s.weapon != WP_NONE)
		{
			return; //let's just not flee?
		}
		//FIXME: other evasion AI?  Duck?  Strafe?  Dodge?
		NPCInfo->tempBehavior = BS_FLEE;
		//Run straight away from here... FIXME: really want to find farthest waypoint/navgoal from this pos... maybe based on alert event radius?
		NPC_SetMoveGoal(NPC, danger_point, 0, qtrue);
		//store the danger point
		VectorCopy(danger_point, NPCInfo->investigateGoal); //FIXME: make a new field for this?
	}

	if (danger_level > AEL_DANGER //geat danger always makes people turn and run
		|| NPC->s.weapon == WP_NONE //melee/unarmed guys turn and run, others keep facing you and shooting
		|| NPC->s.weapon == WP_MELEE
		|| NPC->s.weapon == WP_TUSKEN_STAFF)
	{
		NPCInfo->tempBehavior = BS_FLEE; //we don't want to do this forever!
	}

	//FIXME: localize this Timer?
	TIMER_Set(NPC, "attackDelay", Q_irand(500, 2500));
	//FIXME: is this always applicable?
	NPCInfo->squadState = SQUAD_RETREAT;
	TIMER_Set(NPC, "flee", Q_irand(flee_time_min, flee_time_max));
	TIMER_Set(NPC, "panic", Q_irand(1000, 4000)); //how long to wait before trying to nav to a dropped weapon
	TIMER_Set(NPC, "duck", 0);
	G_AddVoiceEvent(NPC, Q_irand(EV_COVER1, EV_COVER5), 5000 + Q_irand(0, 10000));
}
#else
extern int NPC_CheckMultipleEnemies(const gentity_t* closestTo, int enemyTeam, qboolean checkVis);

// SP WP_MeleeTime (wp_melee.cpp): fight with the fists
static void NPC_MeleeTime(gentity_t* meleer)
{
	//were going to try melee attacks
	if (!meleer || !meleer->client || !meleer->NPC)
	{
		return;
	}

	meleer->client->ps.stats[STAT_WEAPONS] |= 1 << WP_MELEE;

	ChangeWeapon(meleer, WP_MELEE);
	meleer->client->ps.weapon = WP_MELEE;
	meleer->s.weapon = WP_MELEE;
	meleer->NPC->last_ucmd.weapon = WP_MELEE;
}

// SJE SP NPC_CheckSubmit: an unarmed NPC that cannot get away gives up (surrenders) when the enemy is close or watching
// him or has friends; one fighting a single unarmed enemy goes to his fists
static qboolean NPC_CheckSubmit(const qboolean noEscape)
{
	if (!g_AIsurrender.integer
		&& NPCS.NPC->client->NPC_class != CLASS_UGNAUGHT
		&& NPCS.NPC->client->NPC_class != CLASS_JAWA)
	{
		//not enabled
		return qfalse;
	}
	if (NPCS.NPC->s.weapon != WP_NONE && NPCS.NPC->s.weapon != WP_MELEE)
	{
		return qfalse;
	}
	if (!trap->ICARUS_TaskIDPending((sharedEntity_t*)NPCS.NPC, TID_MOVE_NAV) //not scripted to go somewhere
		&& NPCS.NPC->client->ps.groundEntityNum != ENTITYNUM_NONE //not in the air
		&& !NPCS.NPC->client->ps.weaponTime && !PM_InKnockDown(&NPCS.NPC->client->ps) //not firing and not on the ground
		&& NPCS.NPC->enemy && NPCS.NPC->enemy->client && NPCS.NPC->enemy->s.weapon != WP_NONE
		&& (NPCS.NPC->enemy->s.weapon != WP_MELEE || NPCS.NPC->enemy->client->NPC_class == CLASS_RANCOR
			|| NPCS.NPC->enemy->client->NPC_class == CLASS_WAMPA)
		//enemy is using a weapon or is a Rancor or Wampa
		&& NPCS.NPC->enemy->health > 20 && NPCS.NPC->enemy->painDebounceTime < level.time - 3000
		&& NPCS.NPC->enemy->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] < level.time - 1000)
	{
		//don't surrender if scripted to run somewhere or if we're in the air or if we're busy or if we don't have an enemy or if the enemy is not mad at me or is hurt or not a threat or busy being attacked

		//we "might" surrender, check number of enemies
		const int numEnemies = NPC_CheckMultipleEnemies(NPCS.NPC, NPCS.NPC->client->enemyTeam, qtrue);
		if (NPCS.NPCInfo->group)

			//0 means there is a 1-1 ratio, < 0 means my group is bigger by x, > 0 means my group is smaller by x

			if (numEnemies == 1 && (NPCS.NPC->enemy->s.weapon == WP_MELEE || NPCS.NPC->enemy->s.weapon == WP_NONE))
			{
				//maybe we should try to melee fight? Or at least don't officially surrender... just kind of stand there
				NPC_MeleeTime(NPCS.NPC);
			}

		if (noEscape)
		{
			//I was fleeing but I got cornered, I don't have other options so have to give up...
			NPC_Surrender();
			NPC_UpdateAngles(qtrue, qtrue);
			return qtrue;
		}

		if (NPCS.NPC->s.weapon == WP_NONE)
		{
			//surrender only if have no weapon or fighting a player or jedi or if we are outnumbered at least 3 to 1
			if (NPCS.NPC->enemy->s.number < MAX_CLIENTS)
			{
				//player is the guy I'm running from
				const float distSq = DistanceSquared(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin);
				if (NPC_SomeoneLookingAtMe(NPCS.NPC) && InFOV(NPCS.NPC->enemy, NPCS.NPC, 60, 30)
					|| distSq < 256 * 256
					|| distSq < 512 * 512 && (InFOV(NPCS.NPC, NPCS.NPC->enemy, 60, 30) || numEnemies > 1))
				{
					//give up if I see player aiming at me, player is very close, or player is near and watching me/has buddies
					NPC_Surrender();
					NPC_UpdateAngles(qtrue, qtrue);
					return qtrue;
				}
			}
			else
			{
				//running from another NPC
				if (InFOV(NPCS.NPC, NPCS.NPC->enemy, 30, 30) || numEnemies > 1)
				{
					//they're looking at me or have friends
					const float distSq = DistanceSquared(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin);
					if (distSq < 256 * 256
						|| numEnemies > 1 && distSq < 512 * 512
						|| NPCS.NPC->painDebounceTime > level.time)
					{
						//they're very close, or somewhat close and multiple enemies, or they just hit me
						if (trap->InPVS(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin))
						{
							//they're in the same room
							NPC_Surrender();
							NPC_UpdateAngles(qtrue, qtrue);
							return qtrue;
						}
					}
				}
			}
		}
	}

	return qfalse;
}
/*
SP's NPC_BSFlee (DH 2026-11-03, NPC parity batch C): flee on the steering layer (NPC_steer.c). Run straight away from
an enemy that is too close, else to the escape point (a combat point away from the enemy, re-chosen every 2.5 s once
reached) or, failing that, to the waypoint farthest from the enemy; on the way pick up a dropped weapon there is a safe
way to; give up (surrender) when it has not got anywhere for 3 s once the panic is over. SJE: an unarmed one may submit
first (NPC_CheckSubmit). MP keeps its NPC_CheckGetNewWeapon
at the end.
*/
void NPC_BSFlee(void)
{
	float enemy_too_close_dist = 50.0f;
	qboolean reached_escape_point = qfalse;
	const qboolean in_surrender = level.time < NPCS.NPCInfo->surrenderTime ? qtrue : qfalse;

	if (NPCS.NPCInfo->surrenderTime - level.time < 4000 && NPC_CheckSubmit(qfalse))
	{
		//currently or just finished surrendering
		return;
	}

	if (TIMER_Done(NPCS.NPC, "flee") && NPCS.NPCInfo->tempBehavior == BS_FLEE)
	{
		NPCS.NPCInfo->tempBehavior = BS_DEFAULT;
		NPCS.NPCInfo->squadState = SQUAD_IDLE;
	}

	// Check For Enemies And Alert Events
	//------------------------------------
	NPC_CheckEnemy(qtrue, qfalse, qtrue);
	NPC_CheckAlertEvents(qtrue, qtrue, -1, qfalse, AEL_DANGER);
	if (NPCS.NPC->enemy && NPC_ClearLOS4(NPCS.NPC->enemy))
	{
		NPCS.NPCInfo->enemyLastSeenTime = level.time;
	}
	const qboolean enemy_recently_seen = NPCS.NPC->enemy && level.time - NPCS.NPCInfo->enemyLastSeenTime < 3000
		? qtrue
		: qfalse;
	if (enemy_recently_seen)
	{
		if (NPCS.NPC->enemy->client && NPCS.NPC->enemy->client->NPC_class == CLASS_RANCOR)
		{
			enemy_too_close_dist = 400.0f;
		}
		enemy_too_close_dist += NPCS.NPC->r.maxs[0] + NPCS.NPC->enemy->r.maxs[0];
	}

	// Look For Weapons To Pick Up
	//-----------------------------
	if (enemy_recently_seen && // Is There An Enemy Near?
		NPCS.NPC->client->NPC_class != CLASS_PRISONER && // Prisoners can't pickup weapons
		NPCS.NPCInfo->rank > RANK_CIVILIAN && // Neither can civilians
		TIMER_Done(NPCS.NPC, "panic") && // Panic causes him to run for a bit, don't pickup weapons
		TIMER_Done(NPCS.NPC, "CheckForWeaponToPickup") &&
		G_CanPickUpWeapons(NPCS.NPC) //Allowed To Pick Up Dropped Weapons
		)
	{
		gentity_t* found_weap = NPC_SearchForWeapons();

		// Ok, There Is A Weapon!  Try Going To It!
		//------------------------------------------
		if (found_weap && NAV_SafePathExists(NPCS.NPC->r.currentOrigin, found_weap->r.currentOrigin,
			NPCS.NPC->enemy->r.currentOrigin, 150.0f))
		{
			NPCS.NPCInfo->goalEntity = found_weap; // Change Our Target Goal
			NPCS.NPCInfo->goalRadius = 30.0f; // 30 good enough?

			TIMER_Set(NPCS.NPC, "CheckForWeaponToPickup", Q_irand(1000, 5000) * 10);
		}

		// Look Again Soon
		//-----------------
		else
		{
			TIMER_Set(NPCS.NPC, "CheckForWeaponToPickup", Q_irand(1000, 5000));
		}
	}

	// If Attempting To Get To An Entity That Is Gone, Clear The Pointer
	//-------------------------------------------------------------------
	if (NPCS.NPCInfo->goalEntity
		&& !trap->ICARUS_TaskIDPending((sharedEntity_t*)NPCS.NPC, TID_MOVE_NAV)
		&& NPCS.NPC->enemy
		&& Distance(NPCS.NPCInfo->goalEntity->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin) < enemy_too_close_dist)
	{
		//our goal is too close to our enemy, dump it...
		NPCS.NPCInfo->goalEntity = NULL;
	}
	if (NPCS.NPCInfo->goalEntity && !NPCS.NPCInfo->goalEntity->inuse)
	{
		NPCS.NPCInfo->goalEntity = NULL;
	}
	const qboolean has_escape_point = NPCS.NPCInfo->goalEntity && NPCS.NPCInfo->goalRadius != 0.0f ? qtrue : qfalse;

	STEER_Activate(NPCS.NPC);
	{
		// Have We Reached The Escape Point?
		//-----------------------------------
		if (has_escape_point && STEER_Reached(NPCS.NPC, NPCS.NPCInfo->goalEntity->r.currentOrigin, NPCS.NPCInfo->goalRadius))
		{
			if (trap->ICARUS_TaskIDPending((sharedEntity_t*)NPCS.NPC, TID_MOVE_NAV))
			{
				trap->ICARUS_TaskIDComplete((sharedEntity_t*)NPCS.NPC, TID_MOVE_NAV);
			}
			reached_escape_point = qtrue;
		}

		// If Super Close To The Enemy, Run In The Other Direction
		//---------------------------------------------------------
		if (enemy_recently_seen &&
			Distance(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin) < enemy_too_close_dist)
		{
			STEER_Evade(NPCS.NPC, NPCS.NPC->enemy);
			STEER_AvoidCollisions(NPCS.NPC, NULL);
		}

		// If Already At The Escape Point, Or Surrendering, Don't Move
		//-------------------------------------------------------------
		else if (reached_escape_point || in_surrender)
		{
			STEER_Stop(NPCS.NPC);
		}
		else
		{
			qboolean move_success = qfalse;
			// Try To Get To The Escape Point
			//--------------------------------
			if (has_escape_point)
			{
				move_success = STEER_GoToEnt(NPCS.NPC, NPCS.NPCInfo->goalEntity, 1.0f, qtrue); // (SP: GoTo(NPC, goal, true))
				if (!move_success)
				{
					move_success = NAV_GoToPos(NPCS.NPC, NPCS.NPCInfo->goalEntity->r.currentOrigin, NPCS.NPCInfo->goalRadius);
				}
			}

			// Cant Get To The Escape Point, So If There Is An Enemy
			//-------------------------------------------------------
			if (!move_success && enemy_recently_seen)
			{
				// Try To Get To The Farthest Combat Point From Him
				//--------------------------------------------------
				const int nbr = NAV_ChooseFarthestNeighbor(NPCS.NPC, NPCS.NPC->enemy->r.currentOrigin, 0.25f);
				vec3_t nbrPos = { 0 };
				if (nbr > 0 && NAV_NodePosition(nbr, nbrPos))
				{
					move_success = STEER_GoToPos(NPCS.NPC, nbrPos, 1.0f, qtrue);
					if (!move_success)
					{
						move_success = NAV_GoToPos(NPCS.NPC, nbrPos, 16.0f);
					}
				}
			}

			// If We Still Can't (Or Don't Need To) Move, Just Stop
			//------------------------------------------------------
			if (!move_success)
			{
				STEER_Stop(NPCS.NPC);
			}
		}
	}
	STEER_DeActivate(NPCS.NPC, &NPCS.ucmd);

	// Is There An Enemy Around?
	//---------------------------
	if (enemy_recently_seen && NPCS.NPC->enemy) // (MP: still there after the move)
	{
		// Time To Surrender?
		//--------------------
		if (TIMER_Done(NPCS.NPC, "panic"))
		{
			//done panicking, time to realize we're dogmeat, if we haven't been able to flee for a few seconds
			if (level.time - STEER_LastMoveTime(NPCS.NPC) > 3000
				&& level.time - NPCS.NPCInfo->surrenderTime > 3000) //and haven't just finished surrendering
			{
				NPC_FaceEnemy(qtrue);
				NPC_Surrender();
			}
		}

		// Time To Choose A New Escape Point?
		//------------------------------------
		if ((!has_escape_point || reached_escape_point) && TIMER_Done(NPCS.NPC, "FindNewEscapePointDebounce"))
		{
			TIMER_Set(NPCS.NPC, "FindNewEscapePointDebounce", 2500);

			const int escape_point = NPC_FindCombatPoint(
				NPCS.NPC->r.currentOrigin,
				NPCS.NPC->enemy->r.currentOrigin,
				NPCS.NPC->r.currentOrigin,
				CP_COVER | CP_AVOID_ENEMY | CP_HAS_ROUTE,
				128, -1);
			if (escape_point != -1)
			{
				NPC_JawaFleeSound();
				NPC_SetCombatPoint(escape_point);
				NPC_SetMoveGoal(NPCS.NPC, level.combatPoints[escape_point].origin, 8, qtrue, escape_point, NULL);
			}
		}
	}

	// If Only Temporarly In Flee, Think About Perhaps Returning To Combat
	//---------------------------------------------------------------------
	if (NPCS.NPCInfo->tempBehavior == BS_FLEE &&
		TIMER_Done(NPCS.NPC, "flee") &&
		NPCS.NPC->s.weapon != WP_NONE &&
		NPCS.NPC->s.weapon != WP_MELEE
		)
	{
		NPCS.NPCInfo->tempBehavior = BS_DEFAULT;
	}

	// Always Update Angles
	//----------------------
	NPC_UpdateAngles(qtrue, qtrue);
	if (reached_escape_point)
	{
		return;
	}

	NPC_CheckGetNewWeapon();
}

void NPC_StartFlee(gentity_t* enemy, vec3_t danger_point, const int danger_level, const int flee_time_min,
	const int flee_time_max)
{
	int cp = -1;

	if (trap->ICARUS_TaskIDPending((sharedEntity_t*)NPCS.NPC, TID_MOVE_NAV))
	{
		//running somewhere that a script requires us to go, don't interrupt that!
		return;
	}

	if (NPCS.NPCInfo->scriptFlags & SCF_DONT_FLEE) // no flee for you
	{
		return;
	}
	//if have a fleescript, run that instead
	if (G_ActivateBehavior(NPCS.NPC, BSET_FLEE))
	{
		return;
	}
	//FIXME: play a flee sound?  Appropriate to situation?
	if (enemy)
	{
		NPC_JawaFleeSound();
		G_SetEnemy(NPCS.NPC, enemy);
	}

	//FIXME: if don't have a weapon, find nearest one we have a route to and run for it?
	if (danger_level > AEL_DANGER || NPCS.NPC->s.weapon == WP_NONE || (!NPCS.NPCInfo->group || NPCS.NPCInfo->group->
		numGroup <= 1) && NPCS.NPC->health <= 10)
	{
		//IF either great danger OR I have no weapon OR I'm alone and low on health, THEN try to find a combat point out of PVS
		cp = NPC_FindCombatPoint(NPCS.NPC->r.currentOrigin, danger_point, NPCS.NPC->r.currentOrigin,
			CP_COVER | CP_AVOID | CP_HAS_ROUTE | CP_NO_PVS, 128, -1);
	}
	//FIXME: still happens too often...
	if (cp == -1)
	{
		//okay give up on the no PVS thing
		cp = NPC_FindCombatPoint(NPCS.NPC->r.currentOrigin, danger_point, NPCS.NPC->r.currentOrigin,
			CP_COVER | CP_AVOID | CP_HAS_ROUTE, 128, -1);
		if (cp == -1)
		{
			//okay give up on the avoid
			cp = NPC_FindCombatPoint(NPCS.NPC->r.currentOrigin, danger_point, NPCS.NPC->r.currentOrigin,
				CP_COVER | CP_HAS_ROUTE, 128, -1);
			if (cp == -1)
			{
				//okay give up on the cover
				cp = NPC_FindCombatPoint(NPCS.NPC->r.currentOrigin, danger_point, NPCS.NPC->r.currentOrigin,
					CP_HAS_ROUTE, 128, -1);
			}
		}
	}

	//see if we got a valid one
	if (cp != -1)
	{
		//found a combat point
		NPC_SetCombatPoint(cp);
		NPC_SetMoveGoal(NPCS.NPC, level.combatPoints[cp].origin, 8, qtrue, cp, NULL);
	}
	else
	{
		if (NPCS.NPC->s.weapon != WP_NONE)
		{
			return; // (2026-12-22) as in SP: nowhere to go and armed, so he fights on (he stood there as if he fled, without shooting)
		}
		NPC_SetMoveGoal(NPCS.NPC, NPCS.NPC->r.currentOrigin, 0, qtrue, cp, NULL);
	}

	if (danger_level > AEL_DANGER //geat danger always makes people turn and run
		|| NPCS.NPC->s.weapon == WP_NONE //melee/unarmed guys turn and run, others keep facing you and shooting
		|| NPCS.NPC->s.weapon == WP_MELEE) //RAFIXME - impliment weapon?
	{
		NPCS.NPCInfo->tempBehavior = BS_FLEE; //we don't want to do this forever!
	}
	TIMER_Set(NPCS.NPC, "attackDelay", Q_irand(500, 2500));
	//FIXME: is this always applicable?
	NPCS.NPCInfo->squadState = SQUAD_RETREAT;
	TIMER_Set(NPCS.NPC, "flee", Q_irand(flee_time_min, flee_time_max));
	TIMER_Set(NPCS.NPC, "panic", Q_irand(1000, 4000)); //how long to wait before trying to nav to a dropped weapon
	TIMER_Set(NPCS.NPC, "duck", 0);
}
#endif

void G_StartFlee(gentity_t* self, gentity_t* enemy, vec3_t danger_point, const int danger_level, const int flee_time_min,
	const int flee_time_max)
{
	if (!self->NPC)
	{
		//player
		return;
	}
	SaveNPCGlobals();
	SetNPCGlobals(self);

	NPC_StartFlee(enemy, danger_point, danger_level, flee_time_min, flee_time_max);

	RestoreNPCGlobals();
}

#ifdef SP_GAME
void NPC_BSEmplaced()
{
	//Don't do anything if we're hurt
	if (NPC->painDebounceTime > level.time)
	{
		NPC_UpdateAngles(qtrue, qtrue);
		return;
	}

	if (NPCInfo->scriptFlags & SCF_FIRE_WEAPON)
	{
		WeaponThink();
	}

	//If we don't have an enemy, just idle
	if (NPC_CheckEnemyExt() == qfalse)
	{
		if (!Q_irand(0, 30))
		{
			NPCInfo->desiredYaw = NPC->s.angles[1] + Q_irand(-90, 90);
		}
		if (!Q_irand(0, 30))
		{
			NPCInfo->desiredPitch = Q_irand(-20, 20);
		}
		NPC_UpdateAngles(qtrue, qtrue);
		return;
	}

	qboolean enemyLOS = qfalse;
	qboolean enemyCS = qfalse;
	qboolean faceEnemy = qfalse;
	qboolean shoot = qfalse;

	if (NPC_ClearLOS(NPC->enemy))
	{
		vec3_t impact_pos = {};
		enemyLOS = qtrue;

		const int hit = NPC_ShotEntity(NPC->enemy, impact_pos);
#else
void NPC_BSEmplaced(void)
{
	qboolean enemyLOS = qfalse;
	qboolean enemyCS = qfalse;
	qboolean faceEnemy = qfalse;
	qboolean shoot = qfalse;

	//Don't do anything if we're hurt
	if (NPCS.NPC->painDebounceTime > level.time)
	{
		NPC_UpdateAngles(qtrue, qtrue);
		return;
	}

	if (NPCS.NPCInfo->scriptFlags & SCF_FIRE_WEAPON)
	{
		WeaponThink();
	}

	//If we don't have an enemy, just idle
	if (NPC_CheckEnemyExt(qfalse) == qfalse)
	{
		if (!Q_irand(0, 30))
		{
			NPCS.NPCInfo->desiredYaw = NPCS.NPC->s.angles[1] + Q_irand(-90, 90);
		}
		if (!Q_irand(0, 30))
		{
			NPCS.NPCInfo->desiredPitch = Q_irand(-20, 20);
		}
		NPC_UpdateAngles(qtrue, qtrue);
		return;
	}

	if (NPC_ClearLOS4(NPCS.NPC->enemy))
	{
		vec3_t impact_pos = { 0 };
		enemyLOS = qtrue;

		const int hit = NPC_ShotEntity(NPCS.NPC->enemy, impact_pos);
#endif
		const gentity_t* hit_ent = &g_entities[hit];

#ifdef SP_GAME
		if (hit == NPC->enemy->s.number || hit_ent && hit_ent->takedamage)
		{
#else
		if (hit == NPCS.NPC->enemy->s.number || hit_ent && hit_ent->takedamage)
		{
#endif
			//can hit enemy or will hit glass or other minor breakable (or in emplaced gun), so shoot anyway
			enemyCS = qtrue;
			NPC_AimAdjust(2); //adjust aim better longer we have clear shot at enemy
#ifdef SP_GAME
			VectorCopy(NPC->enemy->currentOrigin, NPCInfo->enemyLastSeenLocation);
#else
			VectorCopy(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPCInfo->enemyLastSeenLocation);
#endif
		}
	}

	if (enemyLOS)
	{
		//FIXME: no need to face enemy if we're moving to some other goal and he's too far away to shoot?
		faceEnemy = qtrue;
	}
	if (enemyCS)
	{
		shoot = qtrue;
	}

	if (faceEnemy)
	{
		//face the enemy
		NPC_FaceEnemy(qtrue);
	}
	else
	{
		//we want to face in the dir we're running
		NPC_UpdateAngles(qtrue, qtrue);
	}

#ifdef SP_GAME
	if (NPCInfo->scriptFlags & SCF_DONT_FIRE)
	{
		shoot = qfalse;
	}

	if (NPC->enemy && NPC->enemy->enemy)
	{
		if (NPC->enemy->s.weapon == WP_SABER && NPC->enemy->enemy->s.weapon == WP_SABER)
		{
			//don't shoot at an enemy jedi who is fighting another jedi, for fear of injuring one or causing rogue blaster deflections (a la Obi Wan/Vader duel at end of ANH)
			shoot = qfalse;
		}
	}
	if (shoot)
	{
		//try to shoot if it's time
		if (!(NPCInfo->scriptFlags & SCF_FIRE_WEAPON)) // we've already fired, no need to do it again here
		{
			WeaponThink();
		}
	}
}
#else
	if (NPCS.NPCInfo->scriptFlags & SCF_DONT_FIRE)
	{
		shoot = qfalse;
	}

	if (NPCS.NPC->enemy && NPCS.NPC->enemy->enemy)
	{
		// (2026-12-20) The enemy's enemy need not be a figure. The server crashed here (access violation, crash log of
		// 2026-12-20, map vjun1): a player's enemy pointer still named the slot of an NPC that was gone, and a dropped
		// saber had taken that slot (a saber as its weapon, no client). G_FreeEntity takes such a pointer back now; this
		// check stays for whatever else may get there. SP does not look at the team here at all.
		if (NPCS.NPC->enemy->s.weapon == WP_SABER && NPCS.NPC->enemy->enemy->s.weapon == WP_SABER &&
			NPCS.NPC->enemy->enemy->client &&
			NPCS.NPC->enemy->enemy->client->playerTeam == NPCS.NPC->client->playerTeam)
		{
			//don't shoot at an enemy jedi who is fighting another jedi, for fear of injuring one or causing rogue blaster deflections (a la Obi Wan/Vader duel at end of ANH)
			shoot = qfalse;
		}
	}

	if (shoot)
	{
		//try to shoot if it's time
		if (!(NPCS.NPCInfo->scriptFlags & SCF_FIRE_WEAPON)) // we've already fired, no need to do it again here
		{
			WeaponThink();
		}
	}
}
#endif
