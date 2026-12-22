/*
===========================================================================
Copyright (C) 1999 - 2005, Id Software, Inc.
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

/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///
///																																///
///																																///
///													SERENITY JEDI ENGINE														///
///										          LIGHTSABER COMBAT SYSTEM													    ///
///																																///
///						      System designed by Serenity and modded by JaceSolaris. (c) 2026 SJE   		                    ///
///								    https://www.moddb.com/mods/serenityjediengine-20											///
///																																///
/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///

#include "g_local.h"
#include "g_functions.h"
#include "../cgame/cg_local.h"
#include "Q3_Interface.h"
#include "wp_saber.h"
#include "g_vehicles.h"
#include "b_local.h"
#include "game/bg_modelanims.h" // SJE 2026-12-03: Vader / Yoda models' sprint speed

constexpr auto SLOWDOWN_DIST = 128.0f;
constexpr auto MIN_NPC_SPEED = 16.0f;
extern qboolean Q3_TaskIDPending(const gentity_t* ent, taskID_t taskType);
extern void TryUse(gentity_t* ent);
extern void ChangeWeapon(const gentity_t* ent, int new_weapon);
extern void ScoreBoardReset();
extern void wp_saber_update(gentity_t* self, const usercmd_t* ucmd);
extern void WP_SaberBlasterThink(gentity_t* ent, usercmd_t* ucmd); // SS_BLASTER (2026-10-14)
extern void WP_SaberBlasterCinematicThink(gentity_t* ent); // SS_BLASTER: none in cutscenes (2026-10-27)
extern void wp_saber_start_missile_block_check(gentity_t* self, const usercmd_t* ucmd);
extern void WP_ForcePowersUpdate(gentity_t* self, usercmd_t* ucmd);
extern void WP_BlockPointsUpdate(const gentity_t* self);
extern qboolean InFront(vec3_t spot, vec3_t from, vec3_t from_angles, float thresh_hold = 0.0f);
extern void NPC_SetLookTarget(const gentity_t* self, int entNum, int clear_time);
extern qboolean PM_LockAngles(gentity_t* ent, usercmd_t* ucmd);
extern qboolean PM_AdjustAnglesToGripper(gentity_t* gent, usercmd_t* cmd);
extern qboolean PM_AdjustAnglesToPuller(gentity_t* ent, const gentity_t* puller, usercmd_t* ucmd, qboolean face_away);
extern qboolean PM_AdjustAngleForWallRun(gentity_t* ent, usercmd_t* ucmd, qboolean doMove);
extern void PM_WallRunChain(gentity_t* ent, const usercmd_t* ucmd);
extern qboolean PM_AdjustAngleForWallRunUp(gentity_t* ent, usercmd_t* ucmd, qboolean doMove);
extern qboolean PM_AdjustAnglesForSpinningFlip(gentity_t* ent, usercmd_t* ucmd, qboolean angles_only);
extern qboolean PM_AdjustAnglesForBackAttack(gentity_t* ent, usercmd_t* ucmd);
extern qboolean PM_AdjustAnglesForSaberLock(gentity_t* ent, usercmd_t* ucmd);
extern qboolean PM_AdjustAnglesForKnockdown(gentity_t* ent, usercmd_t* ucmd, qboolean angle_clamp_only);
extern qboolean PM_AdjustAnglesForDualJumpAttack(gentity_t* ent, usercmd_t* ucmd);
extern qboolean PM_AdjustAnglesForLongJump(gentity_t* ent, usercmd_t* ucmd);
extern qboolean PM_AdjustAnglesForGrapple(gentity_t* ent, usercmd_t* ucmd);
extern qboolean PM_AdjustAngleForWallJump(gentity_t* ent, usercmd_t* ucmd, qboolean doMove);
extern qboolean pm_adjust_angles_for_bf_kick(gentity_t* ent, usercmd_t* ucmd, vec3_t fwd_angs, qboolean aim_front);
extern qboolean PM_AdjustAnglesForStabDown(gentity_t* ent, usercmd_t* ucmd);
extern qboolean PM_AdjustAnglesForSpinProtect(gentity_t* ent, usercmd_t* ucmd);
extern qboolean PM_AdjustAnglesForWallRunUpFlipAlt(gentity_t* ent, usercmd_t* ucmd);
extern qboolean PM_AdjustAnglesForHeldByMonster(gentity_t* ent, const gentity_t* monster, usercmd_t* ucmd);
extern qboolean PM_HasAnimation(const gentity_t* ent, int animation);
extern qboolean PM_LeapingSaberAnim(int anim);
extern qboolean PM_SpinningSaberAnim(int anim);
extern qboolean PM_SaberInAttack(int move);
extern qboolean PM_KickingAnim(int anim);
extern int PM_AnimLength(const int index, const animNumber_t anim);
extern qboolean PM_InKnockDown(const playerState_t* ps);
extern qboolean PM_InGetUp(const playerState_t* ps);
extern qboolean PM_InRoll(const playerState_t* ps);
extern void PM_CmdForRoll(playerState_t* ps, usercmd_t* p_Cmd);
extern qboolean PM_InAttackRoll(int anim);
extern qboolean PM_CrouchAnim(int anim);
extern qboolean PM_FlippingAnim(int anim);
extern qboolean PM_InCartwheel(int anim);
extern qboolean PM_StandingAnim(int anim);
extern qboolean PM_InForceGetUp(const playerState_t* ps);
extern qboolean PM_GetupAnimNoMove(int legsAnim);
extern qboolean PM_SuperBreakLoseAnim(int anim);
extern qboolean PM_SuperBreakWinAnim(int anim);
extern qboolean PM_MeleeblockHoldAnim(int anim);
extern qboolean PM_MeleeblockAnim(int anim);
extern qboolean PM_CanRollFromSoulCal(const playerState_t* ps);
extern qboolean BG_FullBodyTauntAnim(int anim);
extern qboolean FlyingCreature(const gentity_t* ent);
extern Vehicle_t* G_IsRidingVehicle(const gentity_t* pEnt);
extern void CG_TargetLockViewOrg(vec3_t out); // cg_draw.cpp: the camera position (cg.refdef.vieworg)
extern qboolean CG_TargetLockEntOrigin(int num, vec3_t out); // cg_draw.cpp: the interpolated origin (cg_entities lerpOrigin)
extern void G_AttachToVehicle(gentity_t* ent, usercmd_t** ucmd);
extern void G_GetBoltPosition(gentity_t* self, int boltIndex, vec3_t pos, int modelIndex = 0);
extern void G_UpdateEmplacedWeaponData(gentity_t* ent);
extern void RunEmplacedWeapon(gentity_t* ent, usercmd_t** ucmd);
extern qboolean G_PointInBounds(const vec3_t point, const vec3_t mins, const vec3_t maxs);
extern void NPC_SetPainEvent(gentity_t* self);
extern qboolean G_HasKnockdownAnims(const gentity_t* ent);
extern int G_GetEntsNearBolt(gentity_t* self, gentity_t** radius_ents, float radius, int boltIndex, vec3_t bolt_org);
extern qboolean PM_InOnGroundAnim(playerState_t* ps);
extern qboolean PM_LockedAnim(int anim);
extern qboolean WP_SabersCheckLock2(gentity_t* attacker, gentity_t* defender, sabersLockMode_t lockMode);
extern qboolean G_JediInNormalAI(const gentity_t* ent);
extern void WP_SaberFatigueRegenerate(playerState_t* ps, int override_amt);
extern void bg_reduce_blaster_mishap_level_advanced(playerState_t* ps);
extern qboolean BG_InSlowBounce(const playerState_t* ps);
extern void WP_ForcePowerDrain(const gentity_t* self, forcePowers_t force_power, int override_amt);
extern qboolean manual_saberblocking(const gentity_t* defender);
extern float manual_running_and_saberblocking(const gentity_t* defender);
extern qboolean manual_meleeblocking(const gentity_t* defender);
extern qboolean manual_melee_dodging(const gentity_t* defender);
extern qboolean WP_ForcePowerUsable(const gentity_t* self, forcePowers_t force_power, int override_amt);
extern int PM_InGrappleMove(int move);
extern qboolean WalkCheck(const gentity_t* self);
extern qboolean PM_SaberInBrokenParry(int move);
extern qboolean BG_SprintAnim(int anim);
extern qboolean BG_SaberSprintAnim(int anim);
extern qboolean BG_WeaponSprintAnim(int anim);
extern void Weapon_GrapplingHook_Fire(gentity_t* ent);
extern qboolean PlayerAffectedByStasis();
extern void sab_beh_animate_slow_bounce_blocker(gentity_t* blocker);
extern void Player_CheckBurn(const gentity_t* self);
extern void Player_CheckFreeze(const gentity_t* self);
extern qboolean PM_SaberInAttackPure(int move);
extern qboolean PM_RunningAnim(int anim);
extern qboolean PM_WalkingAnim(int anim);
extern qboolean PM_SaberInTransition(int move);
extern int IsPressingDashButton(const gentity_t* self);
extern qboolean PM_SaberInTransitionAny(int move);
extern void WP_BlockPointsDrain(const gentity_t* self, int fatigue);
extern void G_AddVoiceEvent(const gentity_t* self, int event, int speak_debounce_time);
extern void AddFatigueMeleeBonus(const gentity_t* attacker, const gentity_t* victim);
extern qboolean PM_SaberInMassiveBounce(const int anim);
extern qboolean PM_Saberinstab(int move);
extern float manual_npc_saberblocking(const gentity_t* defender);
extern float Manual_NPCKickAbsorbing(const gentity_t* defender);
extern qboolean BG_FullBodyEmoteAnim(int anim);
extern qboolean BG_FullBodyCowerAnim(int anim);
extern cvar_t* d_slowmoaction;
extern cvar_t* g_SaberPerfectBlockingTimerEasy;
extern cvar_t* g_SaberPerfectBlockingTimerNormal;
extern cvar_t* g_SaberPerfectBlockingTimerHard;
extern qboolean WP_SaberPerfectBlockPress(const gentity_t* ent, int window);
extern void G_StartStasisEffect(const gentity_t* ent, int me_flags = 0, int length = 1000, float time_scale = 0.0f, int spin_time = 0);
extern qboolean IsSurrendering(const gentity_t* self);
extern qboolean IsRespecting(const gentity_t* self);
extern qboolean IsCowering(const gentity_t* self);
extern qboolean IsAnimRequiresResponce(const gentity_t* self);
extern qboolean IsSurrenderingAnimRequiresResponce(const gentity_t* self);
extern qboolean BG_InKnockDown(int anim);
extern qboolean PM_SaberInSpecialAttack(int anim);
extern qboolean PM_SaberInBounce(const int move);
extern qboolean PM_SaberInKnockaway(int move);
extern qboolean PM_KickMove(int move);
extern bool in_camera;
extern qboolean player_locked;
extern qboolean stop_icarus;
extern qboolean MatrixMode;
extern cvar_t* g_spskill;
extern cvar_t* g_timescale;
extern cvar_t* g_saberMoveSpeed;
extern cvar_t* g_speederControlScheme;
extern cvar_t* d_slowmodeath;
extern vmCvar_t cg_thirdPersonAlpha;
extern vmCvar_t cg_thirdPersonAutoAlpha;
extern void G_Stumble(gentity_t* hitEnt);
extern qboolean PM_SaberInBashedAnim(const int anim);
extern int PlayerCanAbsorbKick(const gentity_t* defender, const vec3_t push_dir);
extern int BotCanAbsorbKick(const gentity_t* defender, const vec3_t push_dir);
extern void WP_DeactivateSaber(const gentity_t* self, qboolean clear_length);
extern qboolean PM_ReloadAnim(int anim);
extern qboolean JET_Flying(const gentity_t* self);
extern qboolean PM_InAmputateMove(int anim);
void ClientEndPowerUps(const gentity_t* ent);
extern qboolean PM_Dyinganim(const playerState_t* ps);
extern int IsPressingKickButton(const gentity_t* self);
extern qboolean NPC_Should_Block(const gentity_t* npc);
extern qboolean Manual_NPCSaberblocking(const gentity_t* defender);
extern qboolean PM_PainAnim(int anim);

static int G_FindLookItem(gentity_t* self)
{
	int bestEntNum = ENTITYNUM_NONE;
	static gentity_t* entity_list[MAX_GENTITIES];
	vec3_t center = {}, mins{}, maxs{}, fwdangles{}, forward = {};
	constexpr float radius = 256;
	float bestRating = 0.0f;

	fwdangles[1] = self->client->ps.viewangles[1];
	AngleVectors(fwdangles, forward, nullptr, nullptr);

	VectorCopy(self->currentOrigin, center);

	for (int i = 0; i < 3; i++)
	{
		mins[i] = center[i] - radius;
		maxs[i] = center[i] + radius;
	}
	const int num_listed_entities = gi.EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);

	if (!num_listed_entities)
	{
		return ENTITYNUM_NONE;
	}

	for (int e = 0; e < num_listed_entities; e++)
	{
		vec3_t dir = {};
		const gentity_t* ent = entity_list[e];

		if (!ent->item)
		{
			continue;
		}
		if (ent->s.eFlags & EF_NODRAW)
		{
			continue;
		}
		if (ent->spawnflags & 4)
		{
			//NPCs only
			continue;
		}
		if (!BG_CanItemBeGrabbed(&ent->s, &self->client->ps))
		{
			//don't need it
			continue;
		}
		if (!gi.inPVS(self->currentOrigin, ent->currentOrigin))
		{
			//not even potentially visible
			continue;
		}

		if (!G_ClearLOS(self, self->client->renderInfo.eyePoint, ent))
		{
			//can't see him
			continue;
		}
		if (ent->item->giType == IT_WEAPON && ent->item->giTag == WP_SABER)
		{
			//a weapon_saber pickup
			if (self->client->ps.dualSabers //using 2 sabers already
				|| self->client->ps.saber[0].saberFlags & SFL_TWO_HANDED) //using a 2-handed saber
			{
				//hands are full already, don't look at saber pickups
				continue;
			}
		}
		//rate him based on how close & how in front he is
		VectorSubtract(ent->currentOrigin, center, dir);
		float rating = 1.0f - VectorNormalize(dir) / radius;
		rating *= DotProduct(forward, dir);
		if (ent->item->giType == IT_HOLDABLE && ent->item->giTag == INV_SECURITY_KEY)
		{
			//security keys are of the highest importance
			rating *= 2.0f;
		}
		if (rating > bestRating)
		{
			bestEntNum = ent->s.number;
			bestRating = rating;
		}
	}
	return bestEntNum;
}

extern void CG_SetClientViewAngles(vec3_t angles, qboolean override_view_ent);

qboolean G_ClearViewEntity(gentity_t* ent)
{
	if (!ent->client->ps.viewEntity)
		return qfalse;

	if (ent->client->ps.viewEntity > 0 && ent->client->ps.viewEntity < ENTITYNUM_NONE)
	{
		if (&g_entities[ent->client->ps.viewEntity])
		{
			g_entities[ent->client->ps.viewEntity].svFlags &= ~SVF_BROADCAST;
			if (g_entities[ent->client->ps.viewEntity].NPC)
			{
				g_entities[ent->client->ps.viewEntity].NPC->controlledTime = 0;
				SetClientViewAngle(&g_entities[ent->client->ps.viewEntity],
					g_entities[ent->client->ps.viewEntity].currentAngles);
				G_SetAngles(&g_entities[ent->client->ps.viewEntity],
					g_entities[ent->client->ps.viewEntity].currentAngles);
				VectorCopy(g_entities[ent->client->ps.viewEntity].currentAngles,
					g_entities[ent->client->ps.viewEntity].NPC->lastPathAngles);
				g_entities[ent->client->ps.viewEntity].NPC->desiredYaw = g_entities[ent->client->ps.viewEntity].
					currentAngles[YAW];
			}
		}
		CG_SetClientViewAngles(ent->pos4, qtrue);
		SetClientViewAngle(ent, ent->pos4);
	}
	ent->client->ps.viewEntity = 0;
	return qtrue;
}

void G_SetViewEntity(gentity_t* self, gentity_t* viewEntity)
{
	if (!self || !self->client || !viewEntity)
	{
		return;
	}

	if (self->s.number == 0 && cg.zoomMode)
	{
		// yeah, it should really toggle them so it plays the end sound....
		cg.zoomMode = 0;
	}
	if (viewEntity->s.number == self->client->ps.viewEntity)
	{
		return;
	}
	//clear old one first
	G_ClearViewEntity(self);
	//set new one
	self->client->ps.viewEntity = viewEntity->s.number;
	viewEntity->svFlags |= SVF_BROADCAST;
	//remember current angles
	VectorCopy(self->client->ps.viewangles, self->pos4);
	if (viewEntity->client)
	{
		CG_SetClientViewAngles(viewEntity->client->ps.viewangles, qtrue);
	}
	if (!self->s.number)
	{
		CG_CenterPrint("@SP_INGAME_EXIT_VIEW", SCREEN_HEIGHT * 0.95);
	}
}

qboolean G_ControlledByPlayer(const gentity_t* self)
{
	if (self && self->NPC && self->NPC->controlledTime > level.time)
	{
		//being controlled
		const gentity_t* controller = &g_entities[0];
		if (controller->client && controller->client->ps.viewEntity == self->s.number)
		{
			//we're the player's viewEntity
			return qtrue;
		}
	}
	return qfalse;
}

static qboolean G_ValidateLookEnemy(gentity_t* self, gentity_t* enemy)
{
	if (!enemy)
	{
		return qfalse;
	}

	if (enemy->flags & FL_NOTARGET)
	{
		return qfalse;
	}

	if (enemy->s.eFlags & EF_NODRAW)
	{
		return qfalse;
	}

	if (!enemy || enemy == self || !enemy->inuse)
	{
		return qfalse;
	}
	if (!enemy->client || !enemy->NPC)
	{
		//not valid
		if (enemy->svFlags & SVF_NONNPC_ENEMY
			&& enemy->s.weapon == WP_TURRET
			&& enemy->noDamageTeam != self->client->playerTeam
			&& enemy->health > 0)
		{
			//a turret
			//return qtrue;
		}
		else
		{
			return qfalse;
		}
	}
	else
	{
		if (self->client->playerTeam != TEAM_FREE //evil player hates everybody
			&& enemy->client->playerTeam == self->client->playerTeam)
		{
			//on same team
			return qfalse;
		}

		const Vehicle_t* p_veh = G_IsRidingVehicle(self);
		if (p_veh && p_veh == enemy->m_pVehicle)
		{
			return qfalse;
		}

		if (enemy->health <= 0 && (level.time - enemy->s.time > 3000 || !InFront(
			enemy->currentOrigin, self->currentOrigin, self->client->ps.viewangles, 0.2f) || DistanceHorizontal(
				enemy->currentOrigin, self->currentOrigin) > 16384)) //>128
		{
			//corpse, been dead too long or too out of sight to be interesting
			if (!enemy->message)
			{
				return qfalse;
			}
		}
	}

	if ((!InFront(enemy->currentOrigin, self->currentOrigin, self->client->ps.viewangles, 0.0f) || !G_ClearLOS(
		self, self->client->renderInfo.eyePoint, enemy))
		&& (DistanceHorizontalSquared(enemy->currentOrigin, self->currentOrigin) > 65536 || fabs(
			enemy->currentOrigin[2] - self->currentOrigin[2]) > 384))
	{
		//(not in front or not clear LOS) & greater than 256 away
		return qfalse;
	}

	//LOS?

	return qtrue;
}

static void G_ChooseLookEnemy(gentity_t* self, const usercmd_t* ucmd)
{
	gentity_t* best_ent = nullptr;

	// FIX: move large array off the stack
	static gentity_t* entity_list[MAX_GENTITIES];

	vec3_t center = {}, mins{}, maxs{}, fwdangles = {}, forward = {};
	constexpr float radius = 256.0f;
	float best_rating = 0.0f;

	// Build forward vector (yaw only)
	VectorClear(fwdangles);
	fwdangles[1] = self->client->ps.viewangles[1];
	AngleVectors(fwdangles, forward, nullptr, nullptr);

	VectorCopy(self->currentOrigin, center);

	for (int i = 0; i < 3; i++)
	{
		mins[i] = center[i] - radius;
		maxs[i] = center[i] + radius;
	}

	const int num_listed_entities =
		gi.EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);

	if (num_listed_entities <= 0)
	{
		return;
	}

	for (int e = 0; e < num_listed_entities; e++)
	{
		vec3_t dir = {};
		gentity_t* ent = entity_list[e];

		if (!gi.inPVS(self->currentOrigin, ent->currentOrigin))
		{
			continue;
		}

		if (!G_ValidateLookEnemy(self, ent))
		{
			continue;
		}

		if (!G_ClearLOS(self, self->client->renderInfo.eyePoint, ent))
		{
			continue;
		}

		// Rate based on distance + angle
		VectorSubtract(ent->currentOrigin, center, dir);
		float rating = 1.0f - VectorNormalize(dir) / radius;
		rating *= DotProduct(forward, dir) + 1.0f;

		// Dead enemies are less important unless attacking
		if (ent->health <= 0)
		{
			if (ucmd->buttons & BUTTON_ATTACK ||
				ucmd->buttons & BUTTON_ALT_ATTACK ||
				ucmd->buttons & BUTTON_FORCE_FOCUS)
			{
				continue;
			}

			if (ent->message)
			{
				rating *= 0.5f; // keyholder
			}
			else
			{
				rating *= 0.1f;
			}
		}

		// Saber users are more important
		if (ent->s.weapon == WP_SABER)
		{
			rating *= 2.0f;
		}

		// If he's targeting me, he's more important
		if (ent->enemy == self)
		{
			rating *= 2.0f;
		}
		else if (ent->NPC &&
			ent->NPC->blockedSpeechDebounceTime > level.time - 6000)
		{
			// Recently detected me
			if (ent->NPC->blockedSpeechDebounceTime > level.time + 4000)
			{
				rating *= 1.5f;
			}
			else
			{
				rating += rating *
					(static_cast<float>(ent->NPC->blockedSpeechDebounceTime - level.time) + 6000.0f) /
					20000.0f;
			}
		}

		if (rating > best_rating)
		{
			best_ent = ent;
			best_rating = rating;
		}
	}

	if (best_ent)
	{
		self->enemy = best_ent;
	}
}

/*
===============
G_DamageFeedback

Called just before a snapshot is sent to the given player.
Totals up all damage and generates both the player_state_t
damage values to that client for pain blends and kicks, and
global pain sound events for all clients.
===============
*/
static void P_DamageFeedback(const gentity_t* player)
{
	gclient_t* client = player->client;
	if (client->ps.pm_type == PM_DEAD)
	{
		return;
	}

	// total points of damage shot at the player this frame
	float count = client->damage_blood + client->damage_armor;
	if (count == 0)
	{
		return; // didn't take any damage
	}

	if (count > 255)
	{
		count = 255;
	}

	// send the information to the client

	// world damage (falling, slime, etc) uses a special code
	// to make the blend blob centered instead of positional
	if (client->damage_fromWorld)
	{
		client->ps.damagePitch = 255;
		client->ps.damageYaw = 255;

		client->damage_fromWorld = false;
	}
	else
	{
		vec3_t angles = {};
		vectoangles(client->damage_from, angles);
		client->ps.damagePitch = angles[PITCH] / 360.0 * 256;
		client->ps.damageYaw = angles[YAW] / 360.0 * 256;
	}

	client->ps.damageCount = count;

	//
	// clear totals
	//
	client->damage_blood = 0;
	client->damage_armor = 0;
}

/*
=============
P_WorldEffects

Check for lava / slime contents and drowning
=============
*/

extern void WP_ForcePowerStart(gentity_t* self, forcePowers_t force_power, int override_amt);

extern void G_SetOnFire(gentity_t* self, gentity_t* attacker); // burning (wp_saber.cpp)

static void P_WorldEffects(gentity_t* ent)
{
	int mouthContents = 0;

	if (ent->client->noclip)
	{
		ent->client->airOutTime = level.time + 12000; // don't need air
		return;
	}

	if (!in_camera)
	{
		if (gi.totalMapContents() & (CONTENTS_WATER | CONTENTS_SLIME))
		{
			mouthContents = gi.pointcontents(ent->client->renderInfo.eyePoint, ent->s.number);
		}
	}
	//
	// check for drowning
	//

	if (mouthContents & (CONTENTS_WATER | CONTENTS_SLIME))
	{
		if (ent->client->NPC_class == CLASS_SWAMPTROOPER)
		{
			//they have air tanks
			ent->client->airOutTime = level.time + 12000; // don't need air
			ent->damage = 2;
		}
		else if (ent->client->airOutTime < level.time)
		{
			// if out of air, start drowning
			// drown!
			ent->client->airOutTime += 1000;
			if (ent->health > 0)
			{
				// take more damage the longer underwater
				ent->damage += 2;
				if (ent->damage > 15)
					ent->damage = 15;

				// play a gurp sound instead of a normal pain sound
				if (ent->health <= ent->damage)
				{
					G_AddEvent(ent, EV_WATER_DROWN, 0);
				}
				else
				{
					G_AddEvent(ent, Q_irand(EV_WATER_GURP1, EV_WATER_GURP2), 0);
				}

				// don't play a normal pain sound
				ent->painDebounceTime = level.time + 200;

				G_Damage(ent, nullptr, nullptr, nullptr, nullptr, ent->damage, DAMAGE_NO_ARMOR, MOD_WATER);
				if (ent->health > 0)
				{	// the last 4 hits before drowning: BOTH_PAIN16, 17, 18, then BOTH_CHOKE3 (then BOTH_DEATH19) (DH 2026-10-25)
					static const int drownPain[4] = { BOTH_PAIN16, BOTH_PAIN17, BOTH_PAIN18, BOTH_CHOKE3 };
					int hitsLeft = 0, dmg = ent->damage, total = 0;

					while (total < ent->health && hitsLeft < 5)
					{	// each hit does 2 more, at most 15
						dmg = dmg + 2 < 15 ? dmg + 2 : 15;
						total += dmg;
						hitsLeft++;
					}
					if (hitsLeft >= 1 && hitsLeft <= 4)
					{
						NPC_SetAnim(ent, SETANIM_TORSO, drownPain[4 - hitsLeft], SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
				}
			}
		}
	}
	else
	{
		ent->client->airOutTime = level.time + 12000;
		ent->damage = 2;
	}

	//
	// check for sizzle damage (move to pmove?)
	//
	if (ent->waterlevel && ent->watertype & (CONTENTS_LAVA | CONTENTS_SLIME))
	{
		if (ent->health > 0 && ent->painDebounceTime < level.time)
		{
			if (ent->watertype & CONTENTS_LAVA)
			{
				G_Damage(ent, nullptr, nullptr, nullptr, nullptr, 15 * ent->waterlevel, 0, MOD_LAVA);
				G_SetOnFire(ent, nullptr); // burning: lava sets them alight
			}

			if (ent->watertype & CONTENTS_SLIME)
			{
				G_Damage(ent, nullptr, nullptr, nullptr, nullptr, 1, 0, MOD_SLIME);
			}
		}
	}

	if (ent->health > 0 &&
		ent->painDebounceTime < level.time &&
		gi.WE_IsOutsideCausingPain(ent->currentOrigin) &&
		TIMER_Done(ent, "AcidPainDebounce"))
	{
		if (ent->NPC && ent->client && ent->client->ps.forcePowersKnown & 1 << FP_PROTECT)
		{
			if (!(ent->client->ps.forcePowersActive & 1 << FP_PROTECT))
			{
				WP_ForcePowerStart(ent, FP_PROTECT, 0);
			}
		}
		else
		{
			G_Damage(ent, nullptr, nullptr, nullptr, nullptr, 5, 0, MOD_SLIME);
		}
	}

	// Poisoned?
	if (ent->client->poisonDamage && ent->client->poisonTime < level.time)
	{
		ent->client->poisonDamage -= 4;
		ent->client->poisonTime = level.time + 1000;
		G_Damage(ent, nullptr, nullptr, nullptr, nullptr, 4, DAMAGE_NO_KNOCKBACK | DAMAGE_NO_ARMOR, MOD_UNKNOWN);

		if (ent->client->poisonDamage < 0)
		{
			ent->client->poisonDamage = 0;
		}
	}

	// stunned?
	if (ent->client->stunDamage && ent->client->stunTime < level.time)
	{
		ent->client->stunDamage -= 3;
		ent->client->stunTime = level.time + 1000;
		G_Damage(ent, nullptr, nullptr, nullptr, nullptr, 3, DAMAGE_NO_KNOCKBACK | DAMAGE_NO_ARMOR, MOD_UNKNOWN);

		if (ent->client->stunDamage < 0)
		{
			ent->client->stunDamage = 0;
		}
	}

	if (ent->client->AmputateDamage && ent->client->AmputateTime < level.time)
	{
		ent->client->AmputateDamage -= 2;
		ent->client->AmputateTime = level.time + 1000;

		if (ent->s.number && ent->health > 100)
		{
			G_Damage(ent, nullptr, nullptr, nullptr, nullptr, 200, DAMAGE_NO_KNOCKBACK | DAMAGE_NO_ARMOR, MOD_UNKNOWN);
		}
		else
		{
			G_Damage(ent, nullptr, nullptr, nullptr, nullptr, 25, DAMAGE_NO_KNOCKBACK | DAMAGE_NO_ARMOR, MOD_UNKNOWN);
		}

		if (ent->client->AmputateDamage < 0)
		{
			ent->client->AmputateDamage = 0;
		}
	}

	//in space?
	if (ent->client->inSpaceIndex && ent->client->inSpaceIndex != ENTITYNUM_NONE)
	{
		//we're in space, check for suffocating and for exiting
		gentity_t* spacetrigger = &g_entities[ent->client->inSpaceIndex];

		if (!spacetrigger->inuse || !
			G_PointInBounds(ent->client->ps.origin, spacetrigger->absmin, spacetrigger->absmax))
		{
			//no longer in space then I suppose
			ent->client->inSpaceIndex = 0;
		}
		else
		{
			//check for suffocation
			if (ent->client->inSpaceSuffocation < level.time)
			{
				//suffocate!
				//(not a vehicle: it is in space for its gravity only. In MP this runs for players alone; here it runs for
				//every NPC, and a ship lost 20 to 40 points every second or two it spent in a trigger_space)
				if (ent->health > 0 && ent->client->NPC_class != CLASS_VEHICLE)
				{
					//if they're still alive..
					G_Damage(ent, spacetrigger, spacetrigger, nullptr, ent->client->ps.origin, Q_irand(20, 40),
						DAMAGE_NO_ARMOR, MOD_SUICIDE);

					if (ent->health > 0)
					{
						//did that last one kill them?
						//play the choking sound
						G_SoundOnEnt(ent, CHAN_VOICE, va("*choke%d.wav", Q_irand(1, 3)));

						if (ent->health > 70)
						{
							//make them grasp their throat
							NPC_SetAnim(ent, SETANIM_BOTH, BOTH_CHOKE4, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else if (ent->health > 50)
						{
							//make them grasp their throat
							NPC_SetAnim(ent, SETANIM_BOTH, BOTH_CHOKE3, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							if (ent->client->NPC_class == CLASS_OBJECT)
							{
								//
							}
							else
							{
								G_SoundOnEnt(ent, CHAN_BODY, "sound/weapons/force/grab.mp3");
							}
						}
						else
						{
							//make them grasp their throat
							NPC_SetAnim(ent, SETANIM_BOTH, BOTH_CHOKE1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
					}
				}

				ent->client->inSpaceSuffocation = level.time + Q_irand(1000, 2000);
			}
		}
	}
}

/*
===============
G_SetClientSound
===============
*/
static void G_SetClientSound(gentity_t* ent)
{
	if (ent->client && ent->client->isHacking)
	{ //loop hacking sound
		ent->s.loopSound = G_SoundIndex("sound/player/hacking.wav");
	}
	else if (ent->s.loopSound && ent->s.loopSound == G_SoundIndex("sound/player/hacking.wav"))
	{
		// SJE 2026-12-03: only the hacking loop stops here. Clearing every loop each frame (MP's version) silenced the
		// jetpack loop and the force power loops (speed, rage, protect ...) that SP sets on s.loopSound; MD9 does not
		// clear them either
		ent->s.loopSound = 0;
	}
}

//==============================================================
extern void G_Knockdown(gentity_t* self, gentity_t* attacker, const vec3_t push_dir, float strength, const qboolean breakSaberLock);
extern void G_StartMatrixEffect(const gentity_t* ent, int me_flags = 0, int length = 1000, float time_scale = 0.0f,
	int spin_time = 0);

void G_GetMassAndVelocityForEnt(const gentity_t* ent, float* mass, vec3_t velocity)
{
	if (ent->client)
	{
		VectorCopy(ent->client->ps.velocity, velocity);
		if (!ent->mass)
		{
			*mass = 10;
		}
		else
		{
			*mass = ent->mass;
		}
	}
	else
	{
		VectorCopy(ent->s.pos.trDelta, velocity);
		if (ent->s.pos.trType == TR_GRAVITY)
		{
			velocity[2] -= 0.25f * g_gravity->value;
		}
		if (!ent->mass)
		{
			*mass = 1;
		}
		else if (ent->mass <= 10)
		{
			*mass = 10;
		}
		else
		{
			*mass = ent->mass; ///10;
		}
	}
}

void DoImpact(gentity_t* self, gentity_t* other, const qboolean damageSelf, const trace_t* trace)
{
	float magnitude = 0.0f, my_mass = 0.0f;
	bool thrown = false;
	vec3_t velocity = {};
	const char* info = CG_ConfigString(CS_SERVERINFO);
	const char* s = Info_ValueForKey(info, "mapname");

	Vehicle_t* p_self_veh = nullptr;
	const Vehicle_t* p_other_veh = nullptr;

	// See if either of these guys are vehicles, if so, keep a pointer to the vehicle npc.
	if (self->client && self->client->NPC_class == CLASS_VEHICLE)
	{
		p_self_veh = self->m_pVehicle;
	}
	if (other->client && other->client->NPC_class == CLASS_VEHICLE)
	{
		p_other_veh = other->m_pVehicle;
	}

	G_GetMassAndVelocityForEnt(self, &my_mass, velocity);

	if (p_self_veh)
	{
		magnitude = VectorLength(velocity) * p_self_veh->m_pVehicleInfo->mass / 50.0f;
	}
	else
	{
		magnitude = VectorLength(velocity) * my_mass / 50;
	}

	// Check For Vehicle On Vehicle Impact (Ramming)
	//-----------------------------------------------
	if (p_self_veh &&
		p_self_veh->m_pVehicleInfo->type != VH_ANIMAL &&
		p_other_veh &&
		p_self_veh->m_pVehicleInfo == p_other_veh->m_pVehicleInfo)
	{
		const gentity_t* attacker = self;
		const Vehicle_t* attacker_veh = p_self_veh;
		gentity_t* victim = other;
		const Vehicle_t* victim_veh = p_other_veh;

		// Is The Attacker Actually Not Attacking?
		//-----------------------------------------
		if (!(attacker_veh->m_ulFlags & VEH_STRAFERAM))
		{
			// Ok, So Is The Victim Actually Attacking?
			//------------------------------------------
			if (victim_veh->m_ulFlags & VEH_STRAFERAM)
			{
				// Ah, Ok.  Swap Who Is The Attacker Then
				//----------------------------------------
				attacker = other;
				attacker_veh = p_other_veh;
				victim = self;
				victim_veh = p_self_veh;
			}
			else
			{
				// No Attackers, So Stop
				//-----------------------
				attacker = victim = nullptr;
			}
		}

		if (attacker && victim)
		{
			vec3_t attacker_move_dir = {};
			vec3_t victim_move_dir = {};
			vec3_t victim_toward_attacker = {};
			vec3_t victim_right = {};

			VectorCopy(attacker->client->ps.velocity, attacker_move_dir);
			VectorCopy(victim->client->ps.velocity, victim_move_dir);

			AngleVectors(victim->currentAngles, nullptr, victim_right, nullptr);

			VectorSubtract(victim->currentOrigin, attacker->currentOrigin, victim_toward_attacker);
			VectorNormalize(victim_toward_attacker);

			const float victim_right_accuracy = DotProduct(victim_toward_attacker, victim_right);

			if (fabsf(victim_right_accuracy) > 0.25)
			{
				thrown = true;
				vec3_t victim_angles = {};
				VectorCopy(victim->currentAngles, victim_angles);
				victim_angles[2] = 0;
				AngleVectors(victim_angles, nullptr, victim_right, nullptr);

				if (attacker_veh->m_fStrafeTime < 0)
				{
					VectorScale(victim_right, -1.0f, victim_right);
				}
				if (!(victim->flags & FL_NO_KNOCKBACK))
				{
					G_Throw(victim, victim_right, 250);
				}
				if (victim_veh->m_pVehicleInfo->iImpactFX)
				{
					G_PlayEffect(victim_veh->m_pVehicleInfo->iImpactFX, victim->currentOrigin, trace->plane.normal);
				}
			}
		}
	}

	if (!self->client || self->client->ps.lastOnGround + 300 < level.time || self->client->ps.lastOnGround + 100 < level
		.time)
	{
		float force = 0;
		qboolean vehicle_hit_owner = qfalse;

		if (other->material == MAT_GLASS
			|| other->material == MAT_GLASS_METAL
			|| other->material == MAT_GRATE1
			|| other->svFlags & SVF_BBRUSH
			&& other->spawnflags & 8)
		{
			//glass and thin breakable brushes (axially aligned only, unfortunately) take more impact damage
			magnitude *= 2;
		}

		// See if the vehicle has crashed into the ground.
		if (p_self_veh && p_self_veh->m_pVehicleInfo->type != VH_ANIMAL)
		{
			if (magnitude >= 80 && self->painDebounceTime < level.time)
			{
				// Setup Some Variables
				//----------------------
				vec3_t veh_fwd = {};
				VectorCopy(velocity, veh_fwd);
				const float veh_speed = VectorNormalize(veh_fwd);
				float veh_toughness_against_other = p_self_veh->m_pVehicleInfo->toughness;
				const float veh_hit_percent = fabsf(DotProduct(veh_fwd, trace->plane.normal));
				int veh_d_flags = DAMAGE_NO_ARMOR;
				const bool veh_piloted_by_player = p_self_veh->m_pPilot && p_self_veh->m_pPilot->s.number < MAX_CLIENTS;
				const bool veh_in_turbo = p_self_veh->m_iTurboTime > level.time;

				self->painDebounceTime = level.time + 200;

				// Modify Magnitude By Hit Percent And Toughness Against Other
				//-------------------------------------------------------------
				if (p_self_veh->m_ulFlags & VEH_OUTOFCONTROL)
				{
					veh_toughness_against_other *= 0.01f; // If Out Of Control, No Damage Resistance
				}
				else
				{
					if (veh_piloted_by_player)
					{
						veh_toughness_against_other *= 1.5f;
					}
					if (other && other->client)
					{
						veh_toughness_against_other *= 15.0f; // Very Tough against other clients (NPCS, Player, etc)
					}
				}
				if (veh_toughness_against_other > 0.0f)
				{
					magnitude *= veh_hit_percent / veh_toughness_against_other;
				}
				else
				{
					magnitude *= veh_hit_percent;
				}

				// If We Hit Architecture
				//------------------------
				if (!other || !other->client)
				{
					// Turbo Hurts
					//-------------
					if (veh_in_turbo)
					{
						magnitude *= 5.0f;
					}

					else if (trace->plane.normal[2] > 0.75f && veh_hit_percent < 0.2f)
					{
						magnitude /= 10.0f;
					}

					// If No Pilot, Blow This Thing Now
					//----------------------------------
					if (veh_hit_percent > 0.9f && !p_self_veh->m_pPilot && veh_speed > 1000.0f)
					{
						veh_d_flags |= DAMAGE_IMPACT_DIE;
					}

					// If Out Of Control, And We Hit A Wall Or Landed Or Head On
					//------------------------------------------------------------
					if (p_self_veh->m_ulFlags & VEH_OUTOFCONTROL && (veh_hit_percent > 0.5f || trace->plane.normal[2] < 0.5f
						|| velocity[2] < -50.0f))
					{
						veh_d_flags |= DAMAGE_IMPACT_DIE;
					}

					// If This Is A Direct Impact (Debounced By 4 Seconds)
					//-----------------------------------------------------
					if (veh_hit_percent > 0.9f && level.time - self->lastImpact > 2000 && veh_speed > 300.0f)
					{
						self->lastImpact = level.time;

						// The Player Has Harder Requirements to Explode
						//-----------------------------------------------
						if (veh_piloted_by_player)
						{
							if (veh_hit_percent > 0.99f && veh_speed > 1000.0f && !Q_irand(0, 30) ||
								veh_hit_percent > 0.999f && veh_in_turbo)
							{
								veh_d_flags |= DAMAGE_IMPACT_DIE;
							}
						}
						else if (player && G_IsRidingVehicle(player) &&
							Distance(self->currentOrigin, player->currentOrigin) < 800.0f &&
							(veh_in_turbo || !Q_irand(0, 1) || veh_hit_percent > 0.999f))
						{
							veh_d_flags |= DAMAGE_IMPACT_DIE;
						}
					}

					// Make Sure He Dies This Time.  I will accept no excuses.
					//---------------------------------------------------------
					if (veh_d_flags & DAMAGE_IMPACT_DIE)
					{
						// If close enough To The PLayer
						if (player &&
							G_IsRidingVehicle(player) &&
							self->owner &&
							Distance(self->currentOrigin, player->currentOrigin) < 500.0f)
						{
							player->lastEnemy = self->owner;
							G_StartMatrixEffect(
								player, MEF_LOOK_AT_ENEMY | MEF_NO_RANGEVAR | MEF_NO_VERTBOB | MEF_NO_SPIN, 1000);
						}
						magnitude = 100000.0f;
					}
				}

				if (magnitude > 10.0f)
				{
					// Play The Impact Effect
					//------------------------
					if (p_self_veh->m_pVehicleInfo->iImpactFX && veh_speed > 100.0f)
					{
						G_PlayEffect(p_self_veh->m_pVehicleInfo->iImpactFX, self->currentOrigin, trace->plane.normal);
					}

					// Set The Crashing Flag And Pain Debounce Time
					//----------------------------------------------
					p_self_veh->m_ulFlags |= VEH_CRASHING;
				}

				// (a crash counts as the player's doing - the ships chasing him - except for the MP space maps' AI
				// fighters, AI_Fighter.cpp, which fly their own battle: theirs is the world's)
				gentity_t* crash_attacker = player;
				if (p_self_veh->m_pPilot && p_self_veh->m_pPilot->classname
					&& !Q_stricmp(p_self_veh->m_pPilot->classname, "fighter_pilot"))
				{
					crash_attacker = &g_entities[ENTITYNUM_WORLD];
				}
				G_Damage(self, crash_attacker, crash_attacker, nullptr, self->currentOrigin, magnitude, veh_d_flags,
					MOD_FALLING);
			}

			if (self->owner == other || self->activator == other)
			{
				//hit owner/activator
				if (self->m_pVehicle && !self->m_pVehicle->m_pVehicleInfo->Inhabited(self->m_pVehicle))
				{
					//empty swoop
					if (self->client->respawnTime - level.time < 1000)
					{
						//just spawned in a second ago
						//don't actually damage or throw him...
						vehicle_hit_owner = qtrue;
					}
				}
			}
			//if 2 vehicles on same side hit each other, tone it down
			//NOTE: we do this here because we still want the impact effect
			if (p_other_veh)
			{
				if (self->client->playerTeam == other->client->playerTeam)
				{
					magnitude /= 25;
				}
			}
		}
		else if (self->client
			&& (PM_InKnockDown(&self->client->ps) || self->client->ps.eFlags & EF_FORCE_GRIPPED || self->client->ps.
				eFlags & EF_FORCE_GRASPED)
			&& magnitude >= 120)
		{
			//FORCE-SMACKED into something
			if (TIMER_Done(self, "impactEffect"))
			{
				G_PlayEffect(G_EffectIndex("env/impact_dustonly"), trace->endpos, trace->plane.normal);
				G_Sound(self, G_SoundIndex(va("sound/weapons/melee/punch%d", Q_irand(1, 4))));
				TIMER_Set(self, "impactEffect", 1000);
			}
		}

		//damage them
		if (magnitude >= 100 && other->s.number < ENTITYNUM_WORLD)
		{
			vec3_t dir2 = {};
			vec3_t dir1 = {};
			VectorCopy(velocity, dir1);
			VectorNormalize(dir1);
			if (VectorCompare(other->currentOrigin, vec3_origin))
			{
				//a brush with no origin
				VectorCopy(dir1, dir2);
			}
			else
			{
				VectorSubtract(other->currentOrigin, self->currentOrigin, dir2);
				VectorNormalize(dir2);
			}

			const float dot = DotProduct(dir1, dir2);

			if (dot >= 0.2)
			{
				force = dot;
			}
			else
			{
				force = 0;
			}

			force *= magnitude / 50;

			const int cont = gi.pointcontents(other->absmax, other->s.number);
			if (cont & CONTENTS_WATER)
			{
				//water absorbs 2/3 velocity
				force *= 0.33333f;
			}

			if (self->NPC && other->s.number == ENTITYNUM_WORLD)
			{
				//NPCs take less damage
				force *= 0.5f;
			}

			if (self->s.number >= MAX_CLIENTS && self->client && (PM_InKnockDown(&self->client->ps) || self->client->ps.
				eFlags & EF_FORCE_GRIPPED || self->client->ps.eFlags & EF_FORCE_GRASPED))
			{
				//NPC: I was knocked down or being gripped, impact should be harder
				//FIXME: what if I was just thrown - force pushed/pulled or thrown from a grip?
				force *= 10;
			}

			//FIXME: certain NPCs/entities should be TOUGH - like Ion Cannons, AT-STs, Mark1 droids, etc.
			if (p_other_veh)
			{
				//if hit another vehicle, take their toughness into account, too
				force /= p_other_veh->m_pVehicleInfo->toughness;
			}

			if ((force >= 1 || p_self_veh) && other->s.number >= MAX_CLIENTS || force >= 10)
			{
				if (other->svFlags & SVF_GLASS_BRUSH)
				{
					other->splashRadius = (self->maxs[0] - self->mins[0]) / 4.0f;
				}

				if (p_self_veh)
				{
					//if in a vehicle when land on someone, always knockdown, throw, damage
					if (!vehicle_hit_owner)
					{
						//didn't hit owner
						// If the player was hit don't make the damage so bad...
						if (other && other->s.number < MAX_CLIENTS)
						{
							force *= 0.5f;
						}
						//Hmm, maybe knockdown?
						if (!(other->flags & FL_NO_KNOCKBACK))
						{
							G_Throw(other, dir2, force);
						}
						G_Knockdown(other, self, dir2, force, qtrue);

						G_Damage(other, self, self, velocity, self->currentOrigin, force,
							DAMAGE_NO_ARMOR | DAMAGE_EXTRA_KNOCKBACK, MOD_IMPACT);
					}
				}
				else if (self->forcePushTime > level.time - 1000 //was force pushed/pulled in the last 1600 milliseconds
					&& self->forcePuller == other->s.number) //hit the person who pushed/pulled me
				{
					//ignore the impact
				}
				else if (other->takedamage)
				{
					if (!self->client || other->s.number < MAX_CLIENTS || !other->client)
					{
						//aw, fuck it, clients no longer take impact damage from other clients, unless you're the player
						if (other->client //he's a client
							&& self->client //I'm a client
							&& other->client->ps.forceGripentity_num == self->s.number) //he's force-gripping me
						{
							//don't damage the other guy if he's gripping me
						}
						else
						{
							G_Damage(other, self, self, velocity, self->currentOrigin, floor(force), DAMAGE_NO_ARMOR,
								MOD_IMPACT);
						}
					}
					else
					{
						GEntity_PainFunc(other, self, self, self->currentOrigin, force, MOD_IMPACT);
						//Hmm, maybe knockdown?
						if (!thrown)
						{
							if (!(other->flags & FL_NO_KNOCKBACK))
							{
								G_Throw(other, dir2, force);
							}
						}
					}
					if (other->health > 0)
					{
						//still alive?
						//if someone was thrown through the air (in a knockdown or being gripped)
						//		and they hit me hard enough, knock me down
						if (other->client)
						{
							if (self->client)
							{
								if (PM_InKnockDown(&self->client->ps) || self->client->ps.eFlags & EF_FORCE_GRIPPED ||
									self->client->ps.eFlags & EF_FORCE_GRASPED)
								{
									G_Knockdown(other, self, dir2, Q_irand(200, 400), qtrue);
								}
							}
							else if (self->forcePuller != ENTITYNUM_NONE
								&& g_entities[self->forcePuller].client
								&& self->mass > Q_irand(50, 100))
							{
								G_Knockdown(other, &g_entities[self->forcePuller], dir2, Q_irand(200, 400), qtrue);
							}
						}
					}
				}
				else
				{
					//Hmm, maybe knockdown?
					if (!thrown)
					{
						if (!(other->flags & FL_NO_KNOCKBACK))
						{
							G_Throw(other, dir2, force);
						}
					}
				}
			}
		}

		if (damageSelf && self->takedamage && !(self->flags & FL_NO_IMPACT_DMG))
		{
			if (p_self_veh && self->client->ps.forceJumpZStart)
			{
				//we were force-jumping
				if (self->currentOrigin[2] >= self->client->ps.forceJumpZStart)
				{
					//we landed at same height or higher than we landed
					magnitude = 0;
				}
				else
				{
					//FIXME: take off some of it, at least?
					magnitude = (self->client->ps.forceJumpZStart - self->currentOrigin[2]) / 3;
				}
			}

			if (strcmp(s, "doom_shields") == 0) //playing outcast
				//if (IsOutcastMap())//playing outcast
			{
				if (magnitude >= 100 + self->health && self->s.number != 0 && self->s.weapon != WP_SABER || magnitude >=
					700)
				{
					if ((self->s.weapon == WP_SABER || self->s.number == 0) && self->client && self->client->ps.
						groundEntityNum < ENTITYNUM_NONE && magnitude < 1000)
					{
						//players and jedi take less impact damage
						magnitude /= 2;
					}
					magnitude /= 40;

					if (other->bmodel && other->material != MAT_GLASS)
					{
						//take off only a little because we broke architecture (not including glass), that should hurt
						magnitude = magnitude - force / 8;
					}
					else
					{
						//take off half damage we did to it
						magnitude = magnitude - force / 2;
					}

					if (p_self_veh)
					{
						magnitude /= p_self_veh->m_pVehicleInfo->toughness * 1000.0f;

						if (other->bmodel && other->material != MAT_GLASS)
						{
							//broke through some architecture, take a good amount of damage
						}
						else if (p_other_veh)
						{
							//they're tougher
						}
						else
						{
							//take some off because of give
							magnitude /= 10.0f;
						}
						if (magnitude < 1.0f)
						{
							magnitude = 0;
						}
					}

					if (magnitude >= 1)
					{
						if (self->NPC && self->s.weapon == WP_SABER)
						{
							magnitude = 0;
						}
						G_Damage(self, nullptr, nullptr, nullptr, self->currentOrigin, magnitude / 2, DAMAGE_NO_ARMOR,
							MOD_FALLING);
					}
				}
			}
			else
			{
				if (((magnitude >= (100.0f + self->health)) &&
					(self->s.number >= MAX_CLIENTS) &&
					(self->s.weapon != WP_SABER)) ||
					((self->client != nullptr) &&
						(self->client->NPC_class == CLASS_VEHICLE)) ||
					(magnitude >= 700.0f))
				{// players and jedi take less impact damage
					if (((self->s.weapon == WP_SABER) ||
						(self->s.number < MAX_CLIENTS) ||
						((self->client != nullptr) &&
							(self->client->NPC_class == CLASS_BOBAFETT ||
								self->client->NPC_class == CLASS_ROCKETTROOPER))) &&
						(self->client != nullptr) &&
						(self->client->ps.groundEntityNum < ENTITYNUM_NONE) &&
						(magnitude < 1000.0f))
					{
						magnitude /= 2.0f;
					}

					magnitude /= 40.0f;

					if (other->bmodel == qtrue && other->material != MAT_GLASS)
					{
						magnitude = magnitude - (force / 8.0f);
					}
					else
					{
						magnitude = magnitude - (force / 2.0f);
					}

					if (p_self_veh != nullptr)
					{
						magnitude /= (p_self_veh->m_pVehicleInfo->toughness * 1000.0f);

						if (p_other_veh == nullptr && (other->bmodel == qfalse || other->material == MAT_GLASS))
						{
							magnitude /= 10.0f;
						}

						if (magnitude < 1.0f)
						{
							magnitude = 0.0f;
						}
					}

					if (magnitude >= 1.0f)
					{
						if (self->NPC != nullptr && self->s.weapon == WP_SABER)
						{
							magnitude = 0.0f;
						}

						G_Damage(
							self,
							nullptr,
							nullptr,
							nullptr,
							self->currentOrigin,
							magnitude / 2.0f,
							DAMAGE_NO_ARMOR,
							MOD_FALLING
						);
					}
				}
			}
		}
	}
}

/*
==============
ClientImpacts
==============
*/
static void ClientImpacts(gentity_t* ent, const pmove_t* pm)
{
	int j = 0;
	trace_t trace;

	memset(&trace, 0, sizeof trace);
	for (int i = 0; i < pm->numtouch; i++)
	{
		for (j = 0; j < i; j++)
		{
			if (pm->touchents[j] == pm->touchents[i])
			{
				break;
			}
		}
		if (j != i)
		{
			continue; // duplicated
		}
		gentity_t* other = &g_entities[pm->touchents[i]];

		if (ent->NPC != nullptr && ent->e_TouchFunc != touchF_NULL)
		{
			// last check unneccessary
			GEntity_TouchFunc(ent, other, &trace);
		}

		if (other->e_TouchFunc == touchF_NULL)
		{
			// not needed, but I'll leave it I guess (cache-hit issues)
			continue;
		}
		GEntity_TouchFunc(other, ent, &trace);
	}
}

/*
============
G_TouchTriggersLerped

Find all trigger entities that ent's current position touches.
Spectators will only interact with teleporters.

This version checks at 6 unit steps between last and current origins
============
*/
static void G_TouchTriggersLerped(gentity_t* ent)
{
	static gentity_t* touchList[MAX_GENTITIES];   // moved off stack
	static qboolean   touched[MAX_GENTITIES];     // moved off stack

	int        num = 0;
	float      dist = 0.0f;
	gentity_t* hit = nullptr;
	trace_t    trace;
	vec3_t     diff = {};
	constexpr vec3_t range = { 40.0f, 40.0f, 52.0f };
	qboolean   done = qfalse;

	// Only clients can touch triggers
	if (ent == nullptr || ent->client == nullptr)
	{
		return;
	}

	// Dead NPCs don't activate triggers (except special case for clients)
	if (ent->client->ps.stats[STAT_HEALTH] <= 0)
	{
		if (ent->s.number >= MAX_CLIENTS)
		{
			return;
		}
	}

#ifdef _DEBUG
	for (int j = 0; j < 3; j++)
	{
		if (Q_isnan(ent->currentOrigin[j]) == qtrue || Q_isnan(ent->lastOrigin[j]) == qtrue)
		{
			Com_Printf(S_COLOR_RED "G_TouchTriggersLerped: NaN detected in origin component %d — aborting.\n", j);
			return;
		}
	}
#endif

	// Compute movement vector between last and current origin
	VectorSubtract(ent->currentOrigin, ent->lastOrigin, diff);
	dist = VectorNormalize(diff);

#ifdef _DEBUG
	if (dist >= 1024.0f)
	{
		Com_Printf(S_COLOR_RED "G_TouchTriggersLerped: insane distance (%f) — testing the end position only.\n", dist);
	}
#endif

	// Hard safety clamp: don't step along huge moves (teleports, hitches, hyperspace at 10000 u/s),
	// but still test the end position, so a fast vehicle can't skip a trigger (e.g. trigger_hyperspace exit)
	if (dist > 1024.0f)
	{
		dist = 0.0f;
	}

	// Reset touched flags
	for (int i = 0; i < MAX_GENTITIES; i++)
	{
		touched[i] = qfalse;
	}

	// Step along the movement path
	for (float curDist = 0.0f; done == qfalse && ent->maxs[1] > 0.0f; curDist += ent->maxs[1] / 2.0f)
	{
		vec3_t maxs = {};
		vec3_t mins = {};
		vec3_t end = {};

		// Determine test point
		if (curDist >= dist)
		{
			VectorCopy(ent->currentOrigin, end);
			done = qtrue;
		}
		else
		{
			VectorMA(ent->lastOrigin, curDist, diff, end);
		}

		// Broad-phase box
		VectorSubtract(end, range, mins);
		VectorAdd(end, range, maxs);

		num = gi.EntitiesInBox(mins, maxs, touchList, MAX_GENTITIES);

		// Narrow-phase box
		VectorAdd(end, ent->mins, mins);
		VectorAdd(end, ent->maxs, maxs);

		for (int i = 0; i < num; i++)
		{
			hit = touchList[i];

			if (hit == nullptr)
			{
				continue;
			}

			// Skip if neither entity has a touch function
			if (hit->e_TouchFunc == touchF_NULL && ent->e_TouchFunc == touchF_NULL)
			{
				continue;
			}

			// Only triggers matter
			if ((hit->contents & CONTENTS_TRIGGER) == 0)
			{
				continue;
			}

			// Already processed this index
			if (touched[i] == qtrue)
			{
				continue;
			}

			// Dead clients can only touch trigger_teleport with TTSF_DEAD_OK
			if (ent->client->ps.stats[STAT_HEALTH] <= 0)
			{
				if (Q_stricmp("trigger_teleport", hit->classname) != 0 ||
					(hit->spawnflags & 16) == 0)
				{
					continue;
				}
			}

			// Precise contact test
			if (gi.EntityContact(mins, maxs, hit) == qfalse)
			{
				continue;
			}

			touched[i] = qtrue;

			memset(&trace, 0, sizeof(trace));

			if (hit->e_TouchFunc != touchF_NULL)
			{
				GEntity_TouchFunc(hit, ent, &trace);
			}
		}
	}
}

/*
============
G_TouchTriggers

Find all trigger entities that ent's current position touches.
Spectators will only interact with teleporters.
============
*/
static void G_TouchTriggers(gentity_t* ent)
{
	static gentity_t* touchList[MAX_GENTITIES];  // moved off stack

	trace_t trace;
	vec3_t mins = {};
	vec3_t maxs = {};
	constexpr vec3_t range = { 40.0f, 40.0f, 52.0f };

	// Only clients can touch triggers
	if (ent == nullptr || ent->client == nullptr)
	{
		return;
	}

	// Dead clients don't activate triggers
	if (ent->client->ps.stats[STAT_HEALTH] <= 0)
	{
		return;
	}

	// Broad-phase box around player origin
	VectorSubtract(ent->client->ps.origin, range, mins);
	VectorAdd(ent->client->ps.origin, range, maxs);

	const int num = gi.EntitiesInBox(mins, maxs, touchList, MAX_GENTITIES);

	// Narrow-phase box using actual entity bounds
	VectorAdd(ent->client->ps.origin, ent->mins, mins);
	VectorAdd(ent->client->ps.origin, ent->maxs, maxs);

	for (int i = 0; i < num; i++)
	{
		gentity_t* hit = touchList[i];

		if (hit == nullptr)
		{
			continue;
		}

		// Skip if neither entity has a touch function
		if (hit->e_TouchFunc == touchF_NULL && ent->e_TouchFunc == touchF_NULL)
		{
			continue;
		}

		// Only triggers matter
		if ((hit->contents & CONTENTS_TRIGGER) == 0)
		{
			continue;
		}

		// Precise contact test
		if (gi.EntityContact(mins, maxs, hit) == qfalse)
		{
			continue;
		}

		memset(&trace, 0, sizeof(trace));

		// Trigger's touch function
		if (hit->e_TouchFunc != touchF_NULL)
		{
			GEntity_TouchFunc(hit, ent, &trace);
		}

		// NPCs can also touch back
		if (ent->NPC != nullptr && ent->e_TouchFunc != touchF_NULL)
		{
			GEntity_TouchFunc(ent, hit, &trace);
		}
	}
}

/*
============
G_MoverTouchTriggers

Find all trigger entities that ent's current position touches.
Spectators will only interact with teleporters.
============
*/
void g_mover_touch_push_triggers(gentity_t* ent, vec3_t old_org)
{
	static gentity_t* touchList[MAX_GENTITIES];   // moved off stack

	trace_t trace;
	vec3_t  dir = {};
	vec3_t  size = {};
	constexpr vec3_t range = { 40.0f, 40.0f, 52.0f };

	// Non-moving movers don't hit triggers
	if (VectorLengthSquared(ent->s.pos.trDelta) == 0.0f)
	{
		return;
	}

	// Determine step size based on mover bounds
	VectorSubtract(ent->mins, ent->maxs, size);
	float step_size = VectorLength(size);
	if (step_size < 1.0f)
	{
		step_size = 1.0f;
	}

	// Compute movement direction
	VectorSubtract(ent->currentOrigin, old_org, dir);
	const float dist = VectorNormalize(dir);

	// Step along the mover's path
	for (float step = 0.0f; step <= dist; step += step_size)
	{
		vec3_t check_spot = {};
		vec3_t mins = {};
		vec3_t maxs = {};

		// Compute test point
		VectorMA(ent->currentOrigin, step, dir, check_spot);

		// Broad-phase box
		VectorSubtract(check_spot, range, mins);
		VectorAdd(check_spot, range, maxs);

		const int num = gi.EntitiesInBox(mins, maxs, touchList, MAX_GENTITIES);

		// Narrow-phase box using actual mover bounds
		VectorAdd(check_spot, ent->mins, mins);
		VectorAdd(check_spot, ent->maxs, maxs);

		for (int i = 0; i < num; i++)
		{
			gentity_t* hit = touchList[i];

			if (hit == nullptr)
			{
				continue;
			}

			// Only push triggers
			if (hit->s.eType != ET_PUSH_TRIGGER)
			{
				continue;
			}

			// Must have a touch function
			if (hit->e_TouchFunc == touchF_NULL)
			{
				continue;
			}

			// Must be a trigger
			if ((hit->contents & CONTENTS_TRIGGER) == 0)
			{
				continue;
			}

			// Precise contact test
			if (gi.EntityContact(mins, maxs, hit) == qfalse)
			{
				continue;
			}

			memset(&trace, 0, sizeof(trace));

			// Call trigger touch function
			if (hit->e_TouchFunc != touchF_NULL)
			{
				GEntity_TouchFunc(hit, ent, &trace);
			}
		}
	}
}

void G_MatchPlayerWeapon(gentity_t* ent)
{
	if (g_entities[0].inuse && g_entities[0].client)
	{
		//player is around
		int new_weap = 0;
		if (g_entities[0].client->ps.weapon > WP_CONCUSSION)
		{
			new_weap = WP_BLASTER_PISTOL;
		}
		else
		{
			new_weap = g_entities[0].client->ps.weapon;
		}
		if (new_weap != WP_NONE && ent->client->ps.weapon != new_weap)
		{
			G_RemoveWeaponModels(ent);
			BG_SetOnlyWeapon(&ent->client->ps, new_weap);
			ent->client->ps.ammo[weaponData[new_weap].ammoIndex] = 999;
			ChangeWeapon(ent, new_weap);
			ent->client->ps.weapon = new_weap;
			ent->client->ps.weaponstate = WEAPON_READY;
			if (new_weap == WP_SABER)
			{
				//FIXME: AddSound/Sight Event
				const int num_sabers = wp_saber_init_blade_data(ent);
				WP_SaberAddG2SaberModels(ent);
				G_RemoveHolsterModels(ent);
				for (int saberNum = 0; saberNum < num_sabers; saberNum++)
				{
					ent->client->ps.saber[saberNum].type = g_entities[0].client->ps.saber[saberNum].type;
					for (int bladeNum = 0; bladeNum < ent->client->ps.saber[saberNum].numBlades; bladeNum++)
					{
						ent->client->ps.saber[saberNum].blade[0].active = g_entities[0].client->ps.saber[saberNum].
							blade
							[bladeNum].active;
						ent->client->ps.saber[saberNum].blade[0].length = g_entities[0].client->ps.saber[saberNum].
							blade
							[bladeNum].length;
					}
				}
				ent->client->ps.saberAnimLevel = g_entities[0].client->ps.saberAnimLevel;
				ent->client->ps.saberStylesKnown = g_entities[0].client->ps.saberStylesKnown;
			}
			else
			{
				G_CreateG2AttachedWeaponModel(ent, weaponData[new_weap].weaponMdl, ent->handRBolt, 0);
				//holster sabers
				wp_saber_add_holstered_g2_saber_models(ent);
			}
		}
	}
}

static void G_NPCMunroMatchPlayerWeapon(gentity_t* ent)
{
	//special uber hack for cinematic players to match player's weapon
	if (!in_camera)
	{
		if (ent && ent->client && ent->NPC && ent->NPC->aiFlags & NPCAI_MATCHPLAYERWEAPON)
		{
			//we're a Player NPC
			G_MatchPlayerWeapon(ent);
		}
	}
}

/*
==================
ClientTimerActions

Actions that happen once a second
==================
*/
extern void WP_BlasterFatigueRegenerate(playerState_t* ps, int override_amt);
static void ClientTimerActions(gentity_t* ent, const int msec)
{
	gclient_t* client = ent->client;
	client->timeResidual += msec;

	while (client->timeResidual >= 1000)
	{
		client->timeResidual -= 1000;

		/* ---------------------------------------------------------
		   WEAPON REMOVAL WHEN OUT OF AMMO
		--------------------------------------------------------- */
		if (client->ps.ammo[AMMO_THERMAL] == 0)
			client->ps.stats[STAT_WEAPONS] &= ~(1 << WP_THERMAL);

		if (client->ps.ammo[AMMO_TRIPMINE] == 0)
			client->ps.stats[STAT_WEAPONS] &= ~(1 << WP_TRIP_MINE);

		/* ---------------------------------------------------------
		   WEAPON USAGE STATS
		--------------------------------------------------------- */
		if (ent->s.weapon != WP_NONE && ent->s.weapon < MISSION_STATS_WEAPONS)
			client->sess.missionStats.weaponUsed[ent->s.weapon]++;

		/* ---------------------------------------------------------
		   ARMOR REGEN (players only)
		--------------------------------------------------------- */
		if ((ent->s.number < MAX_CLIENTS || G_ControlledByPlayer(ent)) &&
			ent->client->NPC_class != CLASS_GALAKMECH &&
			client->ps.forcePowerLevel[FP_PROTECT] > FORCE_LEVEL_2 &&
			client->ps.forceRageRecoveryTime < level.time &&
			!(client->ps.forcePowersActive & (1 << FP_RAGE)))
		{
			if (client->ps.stats[STAT_ARMOR] < client->ps.stats[STAT_MAX_HEALTH])
				client->ps.stats[STAT_ARMOR]++;
		}

		/* ---------------------------------------------------------
		   HEALTH REGEN (force heal)
		--------------------------------------------------------- */
		if (!PM_SaberInAttack(client->ps.saberMove) &&
			!((client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) &&
			!client->poisonTime &&
			!client->stunTime &&
			!client->AmputateTime &&
			client->ps.forcePowerLevel[FP_HEAL] > FORCE_LEVEL_2 &&
			client->ps.forceRageRecoveryTime < level.time &&
			!(client->ps.forcePowersActive & (1 << FP_RAGE)))
		{
			if (ent->health < client->ps.stats[STAT_MAX_HEALTH])
				ent->health++;
		}

		/* ---------------------------------------------------------
		   ARMOR / HEALTH DECAY WHEN ABOVE MAX
		--------------------------------------------------------- */
		if (client->ps.stats[STAT_ARMOR] > client->ps.stats[STAT_MAX_HEALTH])
			client->ps.stats[STAT_ARMOR]--;

		if (ent->flags & FL_OVERCHARGED_HEALTH)
		{
			if (ent->health > client->ps.stats[STAT_MAX_HEALTH])
			{
				ent->health--;
				client->ps.stats[STAT_HEALTH] = ent->health;
			}
			else
			{
				ent->flags &= ~FL_OVERCHARGED_HEALTH;
			}
		}

		/* ---------------------------------------------------------
		   BLASTER FATIGUE REGEN
		--------------------------------------------------------- */
		if (!(client->ps.pm_flags & PMF_ATTACK_HELD) &&
			!(client->ps.pm_flags & PMF_ALT_ATTACK_HELD) &&
			client->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_MIN &&
			client->ps.weaponTime < 1)
		{
			if (client->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_ELEVEN)
				WP_BlasterFatigueRegenerate(&client->ps, 4);
			else
				WP_BlasterFatigueRegenerate(&client->ps, 1);
		}

		/* ---------------------------------------------------------
		   FORCE SENSE — reduces blaster mishap
		--------------------------------------------------------- */
		if (client->ps.forcePowersActive & (1 << FP_SEE))
			bg_reduce_blaster_mishap_level_advanced(&client->ps);

		/* ---------------------------------------------------------
		   SABER FATIGUE REGEN (players)
		--------------------------------------------------------- */
		if (client->ps.saberFatigueChainCount > MISHAPLEVEL_NONE &&
			(ent->s.number < MAX_CLIENTS || G_ControlledByPlayer(ent)) &&
			!BG_InSlowBounce(&client->ps) &&
			!PM_SaberInBrokenParry(client->ps.saberMove) &&
			!PM_SaberInAttackPure(client->ps.saberMove) &&
			!PM_SaberInAttack(client->ps.saberMove) &&
			!PM_SaberInTransitionAny(client->ps.saberMove) &&
			!PM_InKnockDown(&client->ps) &&
			client->ps.saberLockTime < level.time &&
			client->ps.saberBlockingTime < level.time &&
			client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			if (!((client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0))
			{
				if (client->ps.saberFatigueChainCount > MISHAPLEVEL_HUDFLASH)
				{
					WP_SaberFatigueRegenerate(&client->ps, 2);
				}
				else
				{
					WP_SaberFatigueRegenerate(&client->ps, 1);
				}
			}
		}
		/* ---------------------------------------------------------
		   SABER FATIGUE REGEN (NPCs)
		--------------------------------------------------------- */
		else if (client->ps.saberFatigueChainCount > MISHAPLEVEL_NONE &&
			ent->s.clientNum >= MAX_CLIENTS &&
			!G_ControlledByPlayer(ent) &&
			!BG_InSlowBounce(&client->ps) &&
			!PM_SaberInBrokenParry(client->ps.saberMove) &&
			!PM_SaberInAttackPure(client->ps.saberMove) &&
			!PM_SaberInAttack(client->ps.saberMove) &&
			!PM_SaberInTransitionAny(client->ps.saberMove) &&
			!PM_InKnockDown(&client->ps) &&
			client->ps.saberLockTime < level.time &&
			client->ps.saberBlockingTime < level.time &&
			client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			// Half-speed regeneration: this runs once a second (ClientTimerActions), so regenerate every 2nd second.
			// 2026-11-10 (audit): was (level.time & 1), but level.time moves in whole frames (50 ms), so it was always
			// even (full speed) or, on an MP server with odd frame times, never regenerated at all.
			if (((level.time / 1000) & 1) == 0)
			{
				WP_SaberFatigueRegenerate(&client->ps, 1);
			}
		}

		/* ---------------------------------------------------------
		   NPC BLOCK POINTS REGEN
		--------------------------------------------------------- */
		if (ent->s.clientNum >= MAX_CLIENTS &&
			!G_ControlledByPlayer(ent) &&
			client->ps.blockPoints < BLOCK_POINTS_MAX)
		{
			if (ent->flags & FL_BLOCKPOINTMODE)
			{
				client->ps.blockPoints = BLOCK_POINTS_MAX;
			}
			else
			{
				if (!PM_SaberInMassiveBounce(client->ps.torsoAnim) &&
					!BG_InSlowBounce(&client->ps) &&
					!PM_InKnockDown(&client->ps) &&
					!PM_SaberInBrokenParry(client->ps.saberMove) &&
					client->ps.saberBlockingTime < level.time)
				{
					// Half-speed regeneration: this runs once a second (ClientTimerActions), so regenerate every 2nd second.
					// 2026-11-10 (audit): was (level.time & 1), but level.time moves in whole frames (50 ms), so it was always
					// even (full speed) or, on an MP server with odd frame times, never regenerated at all.
					if (((level.time / 1000) & 1) == 0)
					{
						client->ps.blockPoints++;
					}
				}
			}
		}

		/* ---------------------------------------------------------
		   STATUS EFFECTS
		--------------------------------------------------------- */
		Player_CheckBurn(ent);
		Player_CheckFreeze(ent);
	}
}

/*
====================
ClientIntermissionThink
====================
*/
static qboolean ClientCinematicThink(gclient_t* client)
{
	client->ps.eFlags &= ~EF_FIRING;

	// swap button actions
	client->oldbuttons = client->buttons;
	client->buttons = client->usercmd.buttons;
	if (client->buttons & BUTTON_USE & (client->oldbuttons ^ client->buttons))
	{
		return qtrue;
	}
	return qfalse;
}

/*
================
ClientEvents

Events will be passed on to the clients for presentation,
but any server game effects are handled here
================
*/
extern void WP_SabersDamageTrace(gentity_t* ent, qboolean no_effects = qfalse);
extern void wp_saber_update_old_blade_data(gentity_t* ent);
void cancel_firing(gentity_t* ent);

extern void G_LimbFeet(const gentity_t* ent); // g_combat.cpp

static void ClientEvents(gentity_t* ent, const int old_event_sequence)
{
	int event = 0;
	gclient_t* client = nullptr;
	//int		damage;
#ifndef FINAL_BUILD
	qboolean	fired = qfalse;
#endif

	client = ent->client;

	for (int i = old_event_sequence; i < client->ps.eventSequence; i++)
	{
		event = client->ps.events[i & MAX_PS_EVENTS - 1];

		switch (event)
		{
		case EV_FALL_MEDIUM:
		case EV_FALL_FAR: //these come from bg_pmove, PM_CrashLand
			if (ent->s.eType != ET_PLAYER)
			{
				break; // not in the player model
			}
			break;

		case EV_FIRE_WEAPON:
		{
#ifndef FINAL_BUILD
			if (fired)
			{
				gi.Printf("DOUBLE EV_FIRE_WEAPON AND-OR EV_ALT_FIRE!!\n");
			}
			fired = qtrue;
#endif

			gentity_t* shooter = ent; // ent is the shooter in ClientEvents

			if (shooter->client->reloadTime > 0)
			{
				cancel_firing(shooter);
			}
			else if (PM_PainAnim(shooter->client->ps.torsoAnim))
			{
				// Only cancel if the SHOOTER is in pain
				cancel_firing(shooter);
			}
			else
			{
				FireWeapon(shooter, qfalse);
			}
		}
		break;

		case EV_ALTFIRE:
		{
#ifndef FINAL_BUILD
			if (fired)
			{
				gi.Printf("DOUBLE EV_FIRE_WEAPON AND-OR EV_ALT_FIRE!!\n");
			}
			fired = qtrue;
#endif

			gentity_t* shooter = ent; // ent is the shooter

			if (shooter->client->reloadTime > 0)
			{
				cancel_firing(shooter);
			}
			else if (PM_PainAnim(shooter->client->ps.torsoAnim))
			{
				// Only cancel if the SHOOTER is in pain
				cancel_firing(shooter);
			}
			else
			{
				FireWeapon(shooter, qtrue);
			}
		}
		break;

		default:
			break;
		}
	}
	{
		// DH 2026-11-30: someone who runs kicks the cut-off body parts at his feet along (g_limbPhysics)
		G_LimbFeet(ent);
	}
	//by the way, if you have your saber in hand and it's on, do the damage trace
	if (client->ps.weapon == WP_SABER)
	{
		if (g_timescale->value >= 1.0f || !(client->ps.forcePowersActive & 1 << FP_SPEED))
		{
			constexpr int wait = FRAMETIME / 2;
			//sanity check
			if (client->ps.saberDamageDebounceTime - level.time > wait)
			{
				//when you unpause the game with force speed on, the time gets *really* wiggy...
				client->ps.saberDamageDebounceTime = level.time + wait;
			}
			if (client->ps.saberDamageDebounceTime <= level.time)
			{
				WP_SabersDamageTrace(ent);
				wp_saber_update_old_blade_data(ent);
				client->ps.saberDamageDebounceTime = level.time + wait;
			}
		}
	}
}

void G_ThrownDeathAnimForDeathAnim(gentity_t* hitEnt, vec3_t impactPoint)
{
	int anim = -1;

	if (!hitEnt || !hitEnt->client)
	{
		return;
	}

	switch (hitEnt->client->ps.legsAnim)
	{
	case BOTH_DEATH9: //fall to knees, fall over
	case BOTH_DEATH10: //fall to knees, fall over
	case BOTH_DEATH11: //fall to knees, fall over
	case BOTH_DEATH13: //stumble back, fall over
	case BOTH_DEATH17: //jerky fall to knees, fall over
	case BOTH_DEATH18: //grab gut, fall to knees, fall over
	case BOTH_DEATH19: //grab gut, fall to knees, fall over
	case BOTH_DEATH20: //grab shoulder, fall forward
	case BOTH_DEATH21: //grab shoulder, fall forward
	case BOTH_DEATH3: //knee collapse, twist & fall forward
	case BOTH_DEATH7: //knee collapse, twist & fall forward
	{
		vec3_t dir2Impact = {}, fwdAngles = {}, facing = {};
		VectorSubtract(impactPoint, hitEnt->currentOrigin, dir2Impact);
		dir2Impact[2] = 0;
		VectorNormalize(dir2Impact);
		VectorSet(fwdAngles, 0, hitEnt->client->ps.viewangles[YAW], 0);
		AngleVectors(fwdAngles, facing, nullptr, nullptr);
		const float dot = DotProduct(facing, dir2Impact); //-1 = hit in front, 0 = hit on side, 1 = hit in back

		if (dot > 0.5f)
		{
			//kicked in chest, fly backward
			switch (Q_irand(0, 4))
			{
				//FIXME: don't start at beginning of anim?
			case 0:
				anim = BOTH_DEATH1; //thrown backwards
				break;
			case 1:
				anim = BOTH_DEATH2; //fall backwards
				break;
			case 2:
				anim = BOTH_DEATH15; //roll over backwards
				break;
			case 3:
				anim = BOTH_DEATH22; //fast fall back
				break;
			case 4:
				anim = BOTH_DEATH23; //fast fall back
				break;
			default:;
			}
		}
		else if (dot < -0.5f)
		{
			//kicked in back, fly forward
			switch (Q_irand(0, 5))
			{
				//FIXME: don't start at beginning of anim?
			case 0:
				anim = BOTH_DEATH14;
				break;
			case 1:
				anim = BOTH_DEATH24;
				break;
			case 2:
				anim = BOTH_DEATH25;
				break;
			case 3:
				anim = BOTH_DEATH4; //thrown forwards
				break;
			case 4:
				anim = BOTH_DEATH5; //thrown forwards
				break;
			case 5:
				anim = BOTH_DEATH16; //thrown forwards
				break;
			default:;
			}
		}
		else
		{
			//hit on side, spin
			switch (Q_irand(0, 2))
			{
				//FIXME: don't start at beginning of anim?
			case 0:
				anim = BOTH_DEATH12;
				break;
			case 1:
				anim = BOTH_DEATH14;
				break;
			case 2:
				anim = BOTH_DEATH15;
				break;
			case 3:
				anim = BOTH_DEATH6;
				break;
			case 4:
				anim = BOTH_DEATH8;
				break;
			default:;
			}
		}
	}
	break;
	default:;
	}
	if (anim != -1)
	{
		NPC_SetAnim(hitEnt, SETANIM_BOTH, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	}
}

//general check for performing certain attacks against others
qboolean G_CanBeEnemy(const gentity_t* self, const gentity_t* enemy)
{
	if (!self->inuse || !enemy->inuse || !self->client || !enemy->client)
	{
		return qfalse;
	}

	if (OnSameTeam(self, enemy))
	{
		//ff not on, don't hurt teammates
		return qfalse;
	}

	return qtrue;
}

extern void G_Stagger(gentity_t* hitEnt);

// ============================================================
// Helper: Saber deactivate with correct sound logic (SP version)
// ============================================================
static void WP_SP_SaberDeactivateWithSound(gentity_t* ent)
{
	if (!ent || !ent->client)
		return;

	if (!ent->client->ps.SaberActive())
		return;

	// Play correct saber-off sound depending on which blade is active
	if (ent->client->ps.saber[1].Active())
	{
		G_Sound(ent, ent->client->ps.saber[1].soundOff);
	}
	else if (ent->client->ps.saber[0].Active())
	{
		G_Sound(ent, ent->client->ps.saber[0].soundOff);
	}

	ent->client->ps.SaberDeactivate();
}

extern qboolean PM_KnockDownAnim(int anim);
// ============================================================
// Helper: Knockdown + drain + fatigue + punch sound
// ============================================================
static void WP_KnockdownAndDrain(gentity_t* hitEnt, const gentity_t* pusher, int knockAnimMin, int knockAnimMax, qboolean addFatigueBonus, qboolean useAbsorbDrain)
{
	if (!hitEnt || !hitEnt->client)
	{
		return;
	}

	const qboolean isNPC = (qboolean)(hitEnt->s.clientNum >= MAX_CLIENTS && !G_ControlledByPlayer(hitEnt));

	NPC_SetAnim(hitEnt, SETANIM_BOTH, (knockAnimMin == knockAnimMax) ? knockAnimMin : Q_irand(knockAnimMin, knockAnimMax), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

	if (useAbsorbDrain)
	{
		WP_BlockPointsDrain(hitEnt, FATIGUE_BP_ABSORB);
	}
	else
	{
		WP_BlockPointsDrain(hitEnt, FATIGUE_BLOCKPOINTDRAIN);
	}

	if (addFatigueBonus && pusher)
	{
		AddFatigueMeleeBonus(pusher, hitEnt);
	}

	G_Sound(hitEnt, G_SoundIndex(va("sound/weapons/melee/punch%d", Q_irand(1, 4))));

	WP_SP_SaberDeactivateWithSound(hitEnt);

	if (isNPC)
	{
		hitEnt->client->ps.legsAnimTimer += NPC_KNOCKDOWN_HOLD_EXTRA_TIME;
		hitEnt->client->ps.torsoAnimTimer += NPC_KNOCKDOWN_HOLD_EXTRA_TIME;
	}
	else
	{
		//player holds extra long so you have more time to decide to do the quick getup
		if (PM_KnockDownAnim(hitEnt->client->ps.legsAnim))
		{
			hitEnt->client->ps.legsAnimTimer += PLAYER_KNOCKDOWN_HOLD_EXTRA_TIME;
			hitEnt->client->ps.torsoAnimTimer += PLAYER_KNOCKDOWN_HOLD_EXTRA_TIME;
		}
	}
}

// ============================================================
// FINAL OPTIMIZED FUNCTION
// ============================================================
qboolean WP_AbsorbKick(gentity_t* hitEnt, gentity_t* pusher, vec3_t push_dir)
{
	if (!hitEnt || !hitEnt->client || !pusher || !pusher->client)
	{
		return qfalse;
	}

	// Cached blocking flags
	const qboolean isHoldingBlockAndAttack = (qboolean)((hitEnt->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCKANDATTACK)) != 0);
	const qboolean isHoldingBlock = (qboolean)((hitEnt->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0);
	const qboolean NPCBlocking = (qboolean)((hitEnt->client->ps.ManualBlockingFlags & (1 << MBF_NPCKICKBLOCK)) != 0);
	const qboolean isPlayer = (qboolean)(hitEnt->s.number < MAX_CLIENTS || G_ControlledByPlayer(hitEnt));
	const qboolean isNPC = (qboolean)(hitEnt->s.clientNum >= MAX_CLIENTS && !G_ControlledByPlayer(hitEnt));

	// ============================================================
	// 1. PLAYER ABSORB (manual block)
	// ============================================================
	if (PlayerCanAbsorbKick(hitEnt, push_dir) &&
		(isHoldingBlock || isHoldingBlockAndAttack) &&
		isPlayer)
	{
		if (hitEnt->client->ps.blockPoints > 50)
			G_Stagger(hitEnt);
		else
			G_Stumble(hitEnt);

		WP_BlockPointsDrain(hitEnt, FATIGUE_BP_ABSORB);
		G_Sound(hitEnt, G_SoundIndex(va("sound/weapons/melee/punch%d", Q_irand(1, 4))));
		return qtrue;
	}

	// ============================================================
	// 2. NPC ABSORB
	// ============================================================
	if (BotCanAbsorbKick(hitEnt, push_dir) && NPCBlocking && isNPC)
	{
		// 2026-11-09 (DH: NPCs/bots absorb a kick and turn the knockdown into a backflip). It was the wrong way round: a
		// fresh NPC (BP and FP > 50) staggered AND switched its saber off, a tired one (35-50) backflipped, and the flip
		// was played standing on the floor with no lift. Now a fresh NPC backflips out of it as a real jump (like the
		// player's back-jump flip; the kick's throw in G_KickTrace pushes it back), a tired one only staggers, and the
		// saber stays on. Sabers that forbid flips (SFL_NO_FLIPS) stagger.
		const qboolean can_flip = (qboolean)(!(hitEnt->client->ps.saber[0].saberFlags & SFL_NO_FLIPS)
			&& (!hitEnt->client->ps.dualSabers || !(hitEnt->client->ps.saber[1].saberFlags & SFL_NO_FLIPS)));

		if (hitEnt->client->ps.blockPoints > 50 &&
			hitEnt->client->ps.forcePower > 50 &&
			can_flip)
		{
			NPC_SetAnim(hitEnt, SETANIM_BOTH, Q_irand(BOTH_FLIP_BACK1, BOTH_FLIP_BACK3), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			hitEnt->client->ps.pm_flags |= PMF_JUMP_HELD;
			hitEnt->client->ps.groundEntityNum = ENTITYNUM_NONE;
			hitEnt->client->ps.jumpZStart = hitEnt->currentOrigin[2];
			hitEnt->client->ps.velocity[2] = JUMP_VELOCITY;
			G_AddEvent(hitEnt, EV_JUMP, 0);
			WP_BlockPointsDrain(hitEnt, FATIGUE_BP_ABSORB);
		}
		else
		{
			G_Stagger(hitEnt);
			WP_BlockPointsDrain(hitEnt, FATIGUE_BP_ABSORB);
		}
		G_Sound(hitEnt, G_SoundIndex(va("sound/weapons/melee/punch%d", Q_irand(1, 4))));
		return qtrue;
	}

	// ============================================================
	// 3. NON‑ABSORB: ACTUAL HIT REACTIONS
	// ============================================================

	// -------------------------
	// Uppercut / melee stance
	// -------------------------
	if (pusher->client->ps.torsoAnim == BOTH_MELEEUP ||
		pusher->client->ps.torsoAnim == MELEE_STANCE_HOLD_T ||
		pusher->client->ps.torsoAnim == MELEE_STANCE_HOLD_LT ||
		pusher->client->ps.torsoAnim == MELEE_STANCE_HOLD_RT ||
		pusher->client->ps.torsoAnim == MELEE_STANCE_HOLD_BR ||
		pusher->client->ps.torsoAnim == MELEE_STANCE_HOLD_BL ||
		pusher->client->ps.torsoAnim == MELEE_STANCE_HOLD_B ||
		pusher->client->ps.torsoAnim == MELEE_STANCE_T ||
		pusher->client->ps.torsoAnim == MELEE_STANCE_LT ||
		pusher->client->ps.torsoAnim == MELEE_STANCE_RT ||
		pusher->client->ps.torsoAnim == MELEE_STANCE_BR ||
		pusher->client->ps.torsoAnim == MELEE_STANCE_BL ||
		pusher->client->ps.torsoAnim == MELEE_STANCE_B)
	{
		WP_KnockdownAndDrain(hitEnt, pusher, BOTH_KNOCKDOWN1, BOTH_KNOCKDOWN2, qtrue, qfalse);
		G_Knockdown(hitEnt, pusher, push_dir, 2, qtrue);

		return qtrue;
	}

	// -------------------------
	// Wookie slap / Tusken lunge
	// -------------------------
	if (pusher->client->ps.torsoAnim == BOTH_WOOKIE_SLAP ||
		pusher->client->ps.torsoAnim == BOTH_TUSKENLUNGE1)
	{
		WP_KnockdownAndDrain(hitEnt, pusher, BOTH_SLAPDOWNRIGHT, BOTH_SLAPDOWNLEFT, qtrue, qfalse);
		G_Knockdown(hitEnt, pusher, push_dir, 2, qtrue);

		return qtrue;
	}

	// -------------------------
	// Front kick (A7_KICK_F / F2 / Tusken attacks)
	// -------------------------
	if (pusher->client->ps.legsAnim == BOTH_A7_KICK_F ||
		pusher->client->ps.legsAnim == BOTH_A7_KICK_F2 ||
		pusher->client->ps.torsoAnim == BOTH_TUSKENATTACK1 ||
		pusher->client->ps.torsoAnim == BOTH_TUSKENATTACK2 ||
		pusher->client->ps.torsoAnim == BOTH_TUSKENATTACK3)
	{
		WP_KnockdownAndDrain(hitEnt, pusher, BOTH_KNOCKDOWN1, BOTH_KNOCKDOWN2, qtrue, qfalse);
		G_Knockdown(hitEnt, pusher, push_dir, 2, qtrue);

		// Slowmo stasis effect
		if (d_slowmoaction->integer &&
			hitEnt->health >= 10 &&
			hitEnt->client->ps.blockPoints < BLOCKPOINTS_HALF &&
			isPlayer)
		{
			G_StartStasisEffect(pusher, MEF_NO_SPIN, 300, 0.3f, 0);
		}

		// Extra sounds
		if (pusher->client->ps.legsAnim == BOTH_A7_KICK_F ||
			pusher->client->ps.legsAnim == BOTH_A7_KICK_F2)
		{
			G_Sound(pusher, G_SoundIndex(va("sound/weapons/melee/swing%d", Q_irand(1, 4))));
		}
		else
		{
			G_Sound(hitEnt, G_SoundIndex("sound/movers/objects/saber_slam"));
		}

		return qtrue;
	}

	// -------------------------
	// Roundhouse (A7_KICK_B)
	// -------------------------
	if (pusher->client->ps.legsAnim == BOTH_A7_KICK_B)
	{
		WP_KnockdownAndDrain(hitEnt, pusher, BOTH_KNOCKDOWN1, BOTH_KNOCKDOWN5, qtrue, qfalse);
		G_Knockdown(hitEnt, pusher, push_dir, 2, qtrue);

		return qtrue;
	}

	// -------------------------
	// Backkick (B2)
	// -------------------------
	if (pusher->client->ps.legsAnim == BOTH_A7_KICK_B2)
	{
		WP_KnockdownAndDrain(hitEnt, pusher, BOTH_KNOCKDOWN5, BOTH_KNOCKDOWN5, qtrue, qfalse);
		G_Knockdown(hitEnt, pusher, push_dir, 2, qtrue);

		if (d_slowmoaction->integer &&
			hitEnt->health >= 10 &&
			hitEnt->client->ps.blockPoints < BLOCKPOINTS_HALF &&
			isPlayer)
		{
			G_StartStasisEffect(pusher, MEF_NO_SPIN, 300, 0.3f, 0);
		}

		return qtrue;
	}

	// -------------------------
	// Backkick (B3)
	// -------------------------
	if (pusher->client->ps.legsAnim == BOTH_A7_KICK_B3)
	{
		WP_KnockdownAndDrain(hitEnt, pusher, BOTH_KNOCKDOWN4, BOTH_KNOCKDOWN4, qtrue, qfalse);
		G_Knockdown(hitEnt, pusher, push_dir, 2, qtrue);

		if (d_slowmoaction->integer &&
			hitEnt->health >= 10 &&
			hitEnt->client->ps.blockPoints < BLOCKPOINTS_HALF &&
			isPlayer)
		{
			G_StartStasisEffect(pusher, MEF_NO_SPIN, 300, 0.3f, 0);
		}

		return qtrue;
	}

	// -------------------------
	// Side kicks (R / L)
	// -------------------------
	if (pusher->client->ps.legsAnim == BOTH_A7_KICK_R ||
		pusher->client->ps.legsAnim == BOTH_A7_KICK_L)
	{
		WP_KnockdownAndDrain(hitEnt, pusher, BOTH_KNOCKDOWN2, BOTH_KNOCKDOWN2, qtrue, qfalse);
		G_Knockdown(hitEnt, pusher, push_dir, 2, qtrue);

		return qtrue;
	}

	// -------------------------
	// Right slap
	// -------------------------
	if (pusher->client->ps.torsoAnim == BOTH_A7_SLAP_R ||
		pusher->client->ps.torsoAnim == BOTH_SMACK_R)
	{
		WP_KnockdownAndDrain(hitEnt, pusher, BOTH_SLAPDOWNRIGHT, BOTH_SLAPDOWNRIGHT, qtrue, qfalse);
		G_Knockdown(hitEnt, pusher, push_dir, 2, qtrue);

		if (d_slowmoaction->integer &&
			hitEnt->health >= 10 &&
			hitEnt->client->ps.blockPoints < BLOCKPOINTS_HALF &&
			isPlayer)
		{
			G_StartStasisEffect(pusher, MEF_NO_SPIN, 300, 0.3f, 0);
		}

		return qtrue;
	}

	// -------------------------
	// Left slap
	// -------------------------
	if (pusher->client->ps.torsoAnim == BOTH_A7_SLAP_L ||
		pusher->client->ps.torsoAnim == BOTH_SMACK_L)
	{
		WP_KnockdownAndDrain(hitEnt, pusher, BOTH_SLAPDOWNLEFT, BOTH_SLAPDOWNLEFT, qtrue, qfalse);
		G_Knockdown(hitEnt, pusher, push_dir, 2, qtrue);

		if (d_slowmoaction->integer &&
			hitEnt->health >= 10 &&
			hitEnt->client->ps.blockPoints < BLOCKPOINTS_HALF &&
			isPlayer)
		{
			G_StartStasisEffect(pusher, MEF_NO_SPIN, 300, 0.3f, 0);
		}

		return qtrue;
	}

	// -------------------------
	// Hilt bash
	// -------------------------
	if (pusher->client->ps.torsoAnim == BOTH_A7_HILT)
	{
		NPC_SetAnim(hitEnt, SETANIM_BOTH, BOTH_BASHED1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

		WP_BlockPointsDrain(hitEnt, FATIGUE_BLOCKPOINTDRAIN);
		AddFatigueMeleeBonus(pusher, hitEnt);

		G_Sound(hitEnt, G_SoundIndex("sound/movers/objects/saber_slam"));

		return qtrue;
	}

	// -------------------------
	// Default fallback
	// -------------------------
	WP_KnockdownAndDrain(hitEnt, pusher, BOTH_KNOCKDOWN1, BOTH_KNOCKDOWN2, qfalse, qtrue);
	G_Knockdown(hitEnt, pusher, push_dir, 2, qtrue);

	return qtrue;
}

extern void G_Kick_Throw(gentity_t* targ, const vec3_t new_dir, float push);

static gentity_t* G_KickTrace(gentity_t* ent, vec3_t kick_dir, const float kick_dist, vec3_t kick_end, const int kick_damage,
	const float kick_push,
	const qboolean do_sound_on_walls)
{
	vec3_t trace_org = {};
	vec3_t trace_end = {};
	constexpr vec3_t kick_mins = { -2, -2, -2 };
	constexpr vec3_t kick_maxs = { 4, 4, 4 };
	trace_t trace;
	gentity_t* hitEnt = nullptr;

	if (kick_end && !VectorCompare(kick_end, vec3_origin))
	{
		//they passed us the end point of the trace, just use that
		//this makes the trace flat
		VectorSet(trace_org, ent->currentOrigin[0], ent->currentOrigin[1], kick_end[2]);
		VectorCopy(kick_end, trace_end);
	}
	else
	{
		//extrude
		VectorSet(trace_org, ent->currentOrigin[0], ent->currentOrigin[1], ent->currentOrigin[2] + ent->maxs[2] * 0.5f);
		VectorMA(trace_org, kick_dist, kick_dir, trace_end);
	}

	gi.trace(&trace, trace_org, kick_mins, kick_maxs, trace_end, ent->s.number, MASK_SHOT,
		static_cast<EG2_Collision>(0),
		0); //clipmask ok?

	if (trace.fraction < 1.0f || trace.startsolid && trace.entityNum < ENTITYNUM_NONE)
	{
		hitEnt = &g_entities[trace.entityNum];

		if (ent->client->ps.lastKickedEntNum != trace.entityNum)
		{
			TIMER_Remove(ent, "kickSoundDebounce");
			ent->client->ps.lastKickedEntNum = trace.entityNum;
		}

		if (hitEnt)
		{
			//we hit an entity
			if (hitEnt->client)
			{
				if (!(hitEnt->client->ps.pm_flags & PMF_TIME_KNOCKBACK)
					&& TIMER_Done(hitEnt, "kickedDebounce") && G_CanBeEnemy(ent, hitEnt))
				{
					if (PM_InKnockDown(&hitEnt->client->ps) && !PM_InGetUp(&hitEnt->client->ps))
					{
						//don't hit people who are knocked down or being knocked down (okay to hit people getting up, though)
						return nullptr;
					}
					if (PM_InRoll(&hitEnt->client->ps))
					{
						//can't hit people who are rolling
						return nullptr;
					}
					if (PM_Dyinganim(&hitEnt->client->ps))
					{
						//don't hit people who are in a death anim
						return nullptr;
					}
					//don't hit same ent more than once per kick
					if (hitEnt->takedamage)
					{
						//hurt it
						if (!in_camera && WP_AbsorbKick(hitEnt, ent, kick_dir))
						{
							//but the lucky devil absorbed it by backflipping
							//toss them back a bit and make sure that the kicker gets the kill if the player falls off a cliff or something.
							if (hitEnt->client)
							{
								hitEnt->client->ps.otherKiller = ent->s.number;
								hitEnt->client->ps.otherKillerDebounceTime = level.time + 10000;
								hitEnt->client->ps.otherKillerTime = level.time + 10000;
								hitEnt->client->otherKillerMOD = MOD_MELEE;
								hitEnt->client->otherKillerVehWeapon = 0;
								hitEnt->client->otherKillerWeaponType = WP_NONE;
								hitEnt->client->ps.saberMove = LS_READY;
							}
							// a hilt bash only shoves him a little (MD team 2026-10-29). Each kick counts once: this path never set
							// kickedDebounce, so while the kick anim lasted it hit again each time the knockback timer ran out and each
							// hit added to the throw - a hilt bash could send him flying across the map
							if (ent->client->ps.torsoAnim == BOTH_A7_HILT)
							{
								G_Kick_Throw(hitEnt, kick_dir, 20);
								TIMER_Set(hitEnt, "kickedDebounce", ent->client->ps.torsoAnimTimer > 500 ? ent->client->ps.torsoAnimTimer : 500);
							}
							else
							{
								G_Kick_Throw(hitEnt, kick_dir, 70);
								TIMER_Set(hitEnt, "kickedDebounce", 500);
							}
							return hitEnt;
						}
						G_Damage(hitEnt, ent, ent, kick_dir, trace.endpos, kick_damage * 0.2f, DAMAGE_NO_KNOCKBACK,
							MOD_MELEE);
					}
					//do kick hit sound and impact effect
					if (TIMER_Done(ent, "kickSoundDebounce"))
					{
						if (ent->client->ps.torsoAnim == BOTH_A7_HILT)
						{
							G_Sound(ent, G_SoundIndex("sound/movers/objects/saber_slam"));
						}
						else
						{
							vec3_t fx_org = {}, fx_dir = {};
							VectorCopy(kick_dir, fx_dir);
							VectorMA(trace.endpos, Q_flrand(5.0f, 10.0f), fx_dir, fx_org);
							VectorScale(fx_dir, -1, fx_dir);
							G_PlayEffect(G_EffectIndex("melee/kick_impact.efx"), fx_org, fx_dir);
							G_Sound(ent, G_SoundIndex(va("sound/weapons/melee/punch%d", Q_irand(1, 4))));
						}
						TIMER_Set(ent, "kickSoundDebounce", 1000);
					}
					TIMER_Set(hitEnt, "kickedDebounce", 500);

					if (ent->client->ps.torsoAnim == BOTH_A7_HILT ||
						ent->client->ps.torsoAnim == BOTH_SMACK_L ||
						ent->client->ps.torsoAnim == BOTH_SMACK_R ||
						ent->client->ps.torsoAnim == BOTH_A7_SLAP_R ||
						ent->client->ps.torsoAnim == BOTH_A7_SLAP_L)
					{
						//hit in head
						if (hitEnt->health > 0)
						{
							//knock down
							if (kick_push >= 150.0f && !Q_irand(0, 1))
							{
								//knock them down
								if (!(hitEnt->flags & FL_NO_KNOCKBACK))
								{
									G_Kick_Throw(hitEnt, kick_dir, 80);
								}
								G_Knockdown(hitEnt, ent, kick_dir, 80, qtrue);
							}
							else
							{
								//force them to play a pain anim
								if (hitEnt->s.number < MAX_CLIENTS)
								{
									NPC_SetPainEvent(hitEnt);
								}
								else
								{
									GEntity_PainFunc(hitEnt, ent, ent, hitEnt->currentOrigin, 0, MOD_MELEE);
								}
							}
							//just so we don't hit him again...
							hitEnt->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
							hitEnt->client->ps.pm_time = 100;
						}
						else
						{
							if (!(hitEnt->flags & FL_NO_KNOCKBACK))
							{
								G_Kick_Throw(hitEnt, kick_dir, 80);
							}
							//see if we should play a better looking death on them
							G_ThrownDeathAnimForDeathAnim(hitEnt, trace.endpos);
						}
					}
					else if (ent->client->ps.legsAnim == BOTH_GETUP_BROLL_B
						|| ent->client->ps.legsAnim == BOTH_GETUP_BROLL_F
						|| ent->client->ps.legsAnim == BOTH_GETUP_FROLL_B
						|| ent->client->ps.legsAnim == BOTH_GETUP_FROLL_F)
					{
						if (hitEnt->health > 0)
						{
							//knock down
							if (hitEnt->client->ps.groundEntityNum == ENTITYNUM_NONE)
							{
								//he's in the air?  Send him flying back
								if (!(hitEnt->flags & FL_NO_KNOCKBACK))
								{
									G_Kick_Throw(hitEnt, kick_dir, 80);
								}
							}
							else
							{
								//just so we don't hit him again...
								hitEnt->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
								hitEnt->client->ps.pm_time = 100;
							}
							//knock them down
							G_Knockdown(hitEnt, ent, kick_dir, 80, qtrue);
						}
						else
						{
							if (!(hitEnt->flags & FL_NO_KNOCKBACK))
							{
								G_Kick_Throw(hitEnt, kick_dir, 80);
							}
							//see if we should play a better looking death on them
							G_ThrownDeathAnimForDeathAnim(hitEnt, trace.endpos);
						}
					}
					else if (hitEnt->health <= 0)
					{
						//we kicked a dead guy
						if (!(hitEnt->flags & FL_NO_KNOCKBACK))
						{
							G_Kick_Throw(hitEnt, kick_dir, kick_push * 2);
						}
						G_ThrownDeathAnimForDeathAnim(hitEnt, trace.endpos);
					}
					else
					{
						if (!(hitEnt->flags & FL_NO_KNOCKBACK))
						{
							G_Kick_Throw(hitEnt, kick_dir, 80);
						}
						if ((hitEnt->client->ps.saberFatigueChainCount >= MISHAPLEVEL_HEAVY ||
							hitEnt->client->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_HEAVY)
							&& !((hitEnt->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0))
						{
							//knockdown
							if (hitEnt->client->ps.saberAnimLevel == SS_STAFF)
							{
								sab_beh_animate_slow_bounce_blocker(hitEnt);
							}
							else
							{
								if (kick_push >= 150.0f && !Q_irand(0, 2))
								{
									G_Knockdown(hitEnt, ent, kick_dir, 90, qtrue);
								}
								else
								{
									G_Knockdown(hitEnt, ent, kick_dir, 800, qtrue);
								}
							}
						}
						else if ((ent->client->ps.saberAnimLevel == SS_DESANN || ent->client->ps.saberAnimLevel == SS_BLASTER) // SS_BLASTER (2026-10-14)
							&& (hitEnt->client->ps.saberFatigueChainCount >= MISHAPLEVEL_HEAVY ||
								hitEnt->client->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_HEAVY)
							&& !((hitEnt->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0))
						{
							//knockdown
							if (kick_push >= 150.0f && !Q_irand(0, 2))
							{
								G_Knockdown(hitEnt, ent, kick_dir, 90, qtrue);
							}
							else
							{
								G_Knockdown(hitEnt, ent, kick_dir, 80, qtrue);
							}
						}
						else if (kick_push >= 150.0f && !Q_irand(0, 2))
						{
							G_Knockdown(hitEnt, ent, kick_dir, 90, qtrue);
						}
						else
						{
							//stumble
							AnimateStun(hitEnt, ent);
						}
					}
				}
			}
			else
			{
				if (do_sound_on_walls)
				{
					//do kick hit sound and impact effect
					if (TIMER_Done(ent, "kickSoundDebounce"))
					{
						if (ent->client->ps.torsoAnim == BOTH_A7_HILT)
						{
							G_Sound(ent, G_SoundIndex("sound/movers/objects/saber_slam"));
						}
						else
						{
							G_Sound(ent, G_SoundIndex(va("sound/weapons/melee/punch%d", Q_irand(1, 4))));
							G_PlayEffect(G_EffectIndex("melee/kick_impact.efx"), trace.endpos, trace.plane.normal);
						}
						TIMER_Set(ent, "kickSoundDebounce", 1000);
					}
				}
			}
		}
	}
	return hitEnt;
}

qboolean G_CheckRollSafety(const gentity_t* self, const int anim, const float test_dist)
{
	vec3_t forward = {}, right = {}, test_pos = {}, angles{};
	trace_t trace;
	int contents = CONTENTS_SOLID | CONTENTS_BOTCLIP;

	if (!self || !self->client)
	{
		return qfalse;
	}

	if (self->s.number < MAX_CLIENTS)
	{
		//player
		contents |= CONTENTS_PLAYERCLIP;
	}
	else
	{
		//NPC
		contents |= CONTENTS_MONSTERCLIP;
	}
	if (PM_InAttackRoll(self->client->ps.legsAnim))
	{
		//we don't care if people are in the way, we'll knock them down!
		contents &= ~CONTENTS_BODY;
	}
	angles[PITCH] = angles[ROLL] = 0;
	angles[YAW] = self->client->ps.viewangles[YAW]; //Add ucmd.angles[YAW]?
	AngleVectors(angles, forward, right, nullptr);

	switch (anim)
	{
	case BOTH_GETUP_FROLL_R_MD9:
	case BOTH_GETUP_BROLL_R:
	case BOTH_GETUP_FROLL_R:
		VectorMA(self->currentOrigin, test_dist, right, test_pos);
		break;
	case BOTH_GETUP_BROLL_L:
	case BOTH_GETUP_FROLL_L:
		VectorMA(self->currentOrigin, -test_dist, right, test_pos);
		break;
	case BOTH_GETUP_FROLL_F_MD9:
	case BOTH_GETUP_BROLL_F:
	case BOTH_GETUP_FROLL_F:
		VectorMA(self->currentOrigin, test_dist, forward, test_pos);
		break;
	case BOTH_GETUP_BROLL_B_MD9:
	case BOTH_GETUP_FROLL_B_MD9:
	case BOTH_GETUP_BROLL_B:
	case BOTH_GETUP_FROLL_B:
		VectorMA(self->currentOrigin, -test_dist, forward, test_pos);
		break;
	default: //FIXME: add normal rolls?  Make generic for any forced-movement anim?
		return qtrue;
	}

	gi.trace(&trace, self->currentOrigin, self->mins, self->maxs, test_pos, self->s.number, contents,
		static_cast<EG2_Collision>(0), 0);
	if (trace.fraction < 1.0f
		|| trace.allsolid
		|| trace.startsolid)
	{
		//inside something or will hit something
		return qfalse;
	}
	return qtrue;
}

static void G_CamPullBackForLegsAnim(const gentity_t* ent, const qboolean use_torso = qfalse)
{
	if (ent->s.number < MAX_CLIENTS || G_ControlledByPlayer(ent))
	{
		const float anim_length = PM_AnimLength(ent->client->clientInfo.animFileIndex,
			use_torso
			? static_cast<animNumber_t>(ent->client->ps.torsoAnim)
			: static_cast<animNumber_t>(ent->client->ps.legsAnim));
		const float elapsed_time = anim_length - (use_torso
			? ent->client->ps.torsoAnimTimer
			: ent->client->ps.legsAnimTimer);
		float back_dist = 0.0f;
		if (elapsed_time < anim_length / 2.0f)
		{
			//starting anim
			back_dist = elapsed_time / anim_length * 120.0f;
		}
		else
		{
			//ending anim
			back_dist = (anim_length - elapsed_time) / anim_length * 120.0f;
		}
		cg.overrides.active |= CG_OVERRIDE_3RD_PERSON_RNG;
		cg.overrides.thirdPersonRange = cg_thirdPersonRange.value + back_dist;
	}
}

static void G_CamCircleForLegsAnim(const gentity_t* ent)
{
	if (ent->s.number < MAX_CLIENTS || G_ControlledByPlayer(ent))
	{
		const float anim_length = PM_AnimLength(ent->client->clientInfo.animFileIndex,
			static_cast<animNumber_t>(ent->client->ps.legsAnim));
		const float elapsed_time = anim_length - ent->client->ps.legsAnimTimer;
		const float angle = elapsed_time / anim_length * 360.0f;
		cg.overrides.active |= CG_OVERRIDE_3RD_PERSON_ANG;
		cg.overrides.thirdPersonAngle = cg_thirdPersonAngle.value + angle;
	}
}

static qboolean G_GrabClient(gentity_t* ent, const usercmd_t* ucmd)
{
	gentity_t* bestEnt = nullptr, * radius_ents[128] = {};
	constexpr float radius = 100.0f;
	constexpr float radiusSquared = radius * radius;
	float bestDistSq = radiusSquared + 1.0f;
	vec3_t bolt_org = {};

	const int num_ents = G_GetEntsNearBolt(ent, radius_ents, radius, ent->handRBolt, bolt_org);

	for (int i = 0; i < num_ents; i++)
	{
		if (!radius_ents[i])
			continue;
		if (!radius_ents[i]->inuse)
		{
			continue;
		}

		if (radius_ents[i] == ent)
		{
			//Skip the rancor ent
			continue;
		}

		if (!radius_ents[i]->inuse || radius_ents[i]->health <= 0)
		{
			//must be alive
			continue;
		}

		if (radius_ents[i]->client == nullptr)
		{
			//must be a client
			continue;
		}

		if (radius_ents[i]->client->ps.eFlags & EF_HELD_BY_RANCOR
			|| radius_ents[i]->client->ps.eFlags & EF_HELD_BY_WAMPA
			|| radius_ents[i]->client->ps.eFlags & EF_HELD_BY_SAND_CREATURE)
		{
			//can't be one being held
			continue;
		}

		if (PM_LockedAnim(radius_ents[i]->client->ps.torsoAnim)
			|| PM_LockedAnim(radius_ents[i]->client->ps.legsAnim))
		{
			//don't interrupt
			continue;
		}
		if (radius_ents[i]->client->ps.groundEntityNum == ENTITYNUM_NONE)
		{
			//must be on ground
			continue;
		}

		if (PM_InOnGroundAnim(&radius_ents[i]->client->ps))
		{
			//must be standing up
			continue;
		}

		if (fabs(radius_ents[i]->currentOrigin[2] - ent->currentOrigin[2]) > 8.0f)
		{
			//have to be close in Z
			continue;
		}

		if (!PM_HasAnimation(radius_ents[i], BOTH_PLAYER_PA_1))
		{
			//doesn't have matching anims
			continue;
		}

		const float distSq = DistanceSquared(radius_ents[i]->currentOrigin, bolt_org);
		if (distSq < bestDistSq)
		{
			bestDistSq = distSq;
			bestEnt = radius_ents[i];
		}
	}

	if (bestEnt != nullptr)
	{
		int lockType = LOCK_KYLE_GRAB1;
		if (ucmd->forwardmove > 0)
		{
			lockType = LOCK_KYLE_GRAB3;
		}
		else if (ucmd->forwardmove < 0)
		{
			lockType = LOCK_KYLE_GRAB2;
		}
		WP_SabersCheckLock2(ent, bestEnt, static_cast<sabersLockMode_t>(lockType));
		return qtrue;
	}
	return qfalse;
}

static qboolean G_PullAttack(gentity_t* ent, usercmd_t* ucmd)
{
	qboolean overridAngles = qfalse;
	if (ent->client->ps.torsoAnim == BOTH_PULL_IMPALE_STAB
		|| ent->client->ps.torsoAnim == BOTH_PULL_IMPALE_SWING)
	{
		//pulling
		if (ent->NPC)
		{
			VectorClear(ent->client->ps.moveDir);
		}
		overridAngles = PM_LockAngles(ent, ucmd) ? qtrue : overridAngles;
		ucmd->forwardmove = ucmd->rightmove = ucmd->upmove = 0;
	}
	else if (ent->client->ps.torsoAnim == BOTH_PULLED_INAIR_B
		|| ent->client->ps.torsoAnim == BOTH_PULLED_INAIR_F)
	{
		//being pulled
		const gentity_t* puller = &g_entities[ent->client->ps.pullAttackEntNum];
		if (puller
			&& puller->inuse
			&& puller->client
			&& (puller->client->ps.torsoAnim == BOTH_PULL_IMPALE_STAB
				|| puller->client->ps.torsoAnim == BOTH_PULL_IMPALE_SWING))
		{
			vec3_t pullDir = {};
			vec3_t pullPos = {};
			vec3_t pullerFwd = {};
			AngleVectors(puller->client->ps.viewangles, pullerFwd, nullptr, nullptr);
			VectorMA(puller->currentOrigin, puller->maxs[0] * 1.5f + 16.0f, pullerFwd, pullPos);
			//pull me towards that pos
			VectorSubtract(pullPos, ent->currentOrigin, pullDir);
			const float pullDist = VectorNormalize(pullDir);
			const int sweetSpotTime = puller->client->ps.torsoAnim == BOTH_PULL_IMPALE_STAB ? 1250 : 1350;
			float pullLength = PM_AnimLength(puller->client->clientInfo.animFileIndex,
				static_cast<animNumber_t>(puller->client->ps.torsoAnim)) - sweetSpotTime;
			if (pullLength <= 0.25f)
			{
				pullLength = 0.25f;
			}
			const float pullSpeed = pullDist * 1000.0f / pullLength;

			VectorScale(pullDir, pullSpeed, ent->client->ps.velocity);
			//slide, if necessary
			ent->client->ps.pm_flags |= PMF_TIME_NOFRICTION;
			ent->client->ps.pm_time = 100;
			//make it so I don't actually hurt them when pulled at them...
			ent->forcePuller = puller->s.number;
			ent->forcePushTime = level.time + 100; // let the push effect last for 100 more ms
			//look at him
			PM_AdjustAnglesToPuller(ent, puller, ucmd,
				static_cast<qboolean>(ent->client->ps.legsAnim == BOTH_PULLED_INAIR_B));
			overridAngles = qtrue;
			//don't move
			if (ent->NPC)
			{
				VectorClear(ent->client->ps.moveDir);
			}
			ucmd->forwardmove = ucmd->rightmove = ucmd->upmove = 0;
		}
	}
	return overridAngles;
}

static void G_FixMins(gentity_t* ent)
{
	//do a trace to make sure it's okay
	const float downdist = DEFAULT_MINS_2 - ent->mins[2];
	vec3_t end = { ent->currentOrigin[0], ent->currentOrigin[1], ent->currentOrigin[2] + downdist };
	trace_t trace;
	gi.trace(&trace, ent->currentOrigin, ent->mins, ent->maxs, end, ent->s.number, ent->clipmask,
		static_cast<EG2_Collision>(0), 0);
	if (!trace.allsolid && !trace.startsolid)
	{
		if (trace.fraction >= 1.0f)
		{
			//all clear
			//drop the bottom of my bbox back down
			ent->mins[2] = DEFAULT_MINS_2;
			if (ent->client)
			{
				ent->client->ps.pm_flags &= ~PMF_FIX_MINS;
			}
		}
		else
		{
			//move me up so the bottom of my bbox will be where the trace ended, at least
			//need to trace up, too
			const float updist = (1.0f - trace.fraction) * -downdist;
			end[2] = ent->currentOrigin[2] + updist;
			gi.trace(&trace, ent->currentOrigin, ent->mins, ent->maxs, end, ent->s.number, ent->clipmask,
				static_cast<EG2_Collision>(0), 0);
			if (!trace.allsolid && !trace.startsolid)
			{
				if (trace.fraction >= 1.0f)
				{
					//all clear
					//move me up
					ent->currentOrigin[2] += updist;
					//drop the bottom of my bbox back down
					ent->mins[2] = DEFAULT_MINS_2;
					G_SetOrigin(ent, ent->currentOrigin);
					gi.linkentity(ent);
					if (ent->client)
					{
						ent->client->ps.pm_flags &= ~PMF_FIX_MINS;
					}
				}
				else
				{
					//crap, no room to expand!
					if (ent->client->ps.legsAnimTimer <= 200)
					{
						//at the end of the anim, and we can't leave ourselves like this
						//so drop the maxs, put the mins back and move us up
						ent->maxs[2] += downdist;
						ent->currentOrigin[2] -= downdist;
						ent->mins[2] = DEFAULT_MINS_2;
						G_SetOrigin(ent, ent->currentOrigin);
						gi.linkentity(ent);
						//this way we'll be in a crouch when we're done
						ent->client->ps.legsAnimTimer = ent->client->ps.torsoAnimTimer = 0;
						ent->client->ps.pm_flags |= PMF_DUCKED;
						//FIXME: do we need to set a crouch anim here?
						if (ent->client)
						{
							ent->client->ps.pm_flags &= ~PMF_FIX_MINS;
						}
					}
				}
			} //crap, stuck
		}
	} //crap, stuck!
}

extern qboolean G_TuskenAttackAnimDamage(gentity_t* self);
extern void Tusken_StaffTracenew(gentity_t* self);
extern void Noghri_StickTracenew(gentity_t* self);

qboolean G_CheckClampUcmd(gentity_t* ent, usercmd_t* ucmd)
{
	qboolean overridAngles = qfalse;

	if (ent->client->NPC_class == CLASS_PROTOCOL
		|| ent->client->NPC_class == CLASS_R2D2
		|| ent->client->NPC_class == CLASS_R5D2
		|| ent->client->NPC_class == CLASS_GONK
		|| ent->client->NPC_class == CLASS_MOUSE)
	{
		//these droids *cannot* strafe (looks bad)
		if (ucmd->rightmove)
		{
			//clear the strafe
			ucmd->rightmove = 0;
			//movedir is invalid now, but PM_WalkMove will rebuild it from the ucmds, with the appropriate speed
			VectorClear(ent->client->ps.moveDir);
		}
	}

	if (ent->client->ps.pullAttackEntNum < ENTITYNUM_WORLD
		&& ent->client->ps.pullAttackTime > level.time)
	{
		return G_PullAttack(ent, ucmd);
	}

	if ((ent->s.number < MAX_CLIENTS || G_ControlledByPlayer(ent))
		&& ent->s.weapon == WP_MELEE
		&& ent->client->ps.torsoAnim == BOTH_KYLE_GRAB)
	{
		//see if we grabbed enemy
		if (ent->client->ps.torsoAnimTimer <= 200)
		{
			//close to end of anim
			if (G_GrabClient(ent, ucmd))
			{
				//grabbed someone!
			}
			else
			{
				//missed
				NPC_SetAnim(ent, SETANIM_BOTH, BOTH_KYLE_MISS, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				ent->client->ps.weaponTime = ent->client->ps.torsoAnimTimer;
			}
		}
		ucmd->rightmove = ucmd->forwardmove = ucmd->upmove = 0;
	}

	if (!ent->s.number && ent->aimDebounceTime > level.time
		|| ent->client->ps.pm_time && ent->client->ps.pm_flags & PMF_TIME_KNOCKBACK
		|| ent->forcePushTime > level.time)
	{
		//being knocked back, can't do anything!
		ucmd->buttons = 0;
		ucmd->forwardmove = 0;
		ucmd->rightmove = 0;
		ucmd->upmove = 0;
		if (ent->NPC)
		{
			VectorClear(ent->client->ps.moveDir);
		}
	}

	if (PM_GetupAnimNoMove(ent->client->ps.legsAnim))
	{
		ucmd->forwardmove = ucmd->rightmove = 0; //ucmd->upmove = ?
	}
	//check saberlock
	if (ent->client->ps.saberLockTime > level.time)
	{
		//in saberlock
		ucmd->forwardmove = ucmd->rightmove = ucmd->upmove = 0;
		if (ent->client->ps.saberLockTime - level.time > SABER_LOCK_DELAYED_TIME)
		{
			//2 second delay before either can push
			ucmd->buttons = 0;
		}
		else
		{
			ucmd->buttons &= ~(ucmd->buttons & ~BUTTON_ATTACK);
		}
		overridAngles = PM_AdjustAnglesForSaberLock(ent, ucmd) ? qtrue : overridAngles;
		if (ent->NPC)
		{
			VectorClear(ent->client->ps.moveDir);
		}
	}

	//the saber lock camera (range, FOV, offsets) is set in cgame now (CG_UpdateCameraBlends), so it can blend in and out

	//check force drain
	if (ent->client->ps.forcePowersActive & 1 << FP_DRAIN)
	{
		//draining
		ucmd->forwardmove = ucmd->rightmove = ucmd->upmove = 0;
		ucmd->buttons &= ~(BUTTON_ATTACK | BUTTON_ALT_ATTACK | BUTTON_FORCE_FOCUS);
		if (ent->NPC)
		{
			VectorClear(ent->client->ps.moveDir);
		}
	}

	if (ent->client->ps.saberMove == LS_A_LUNGE)
	{
		//can't move during lunge
		ucmd->rightmove = ucmd->upmove = 0;
		if (ent->client->ps.legsAnimTimer > 500 && (ent->s.number || !player_locked && !PlayerAffectedByStasis()))
		{
			ucmd->forwardmove = 127;
		}
		else
		{
			ucmd->forwardmove = 0;
		}
		if (ent->NPC)
		{
			//invalid now
			VectorClear(ent->client->ps.moveDir);
		}
	}

	if (ent->client->ps.legsAnim == BOTH_FORCEWALLRUNFLIP_ALT
		&& ent->client->ps.legsAnimTimer)
	{
		vec3_t vFwd = {}, fwdAng = { 0, ent->currentAngles[YAW], 0 };
		AngleVectors(fwdAng, vFwd, nullptr, nullptr);
		if (ent->client->ps.groundEntityNum == ENTITYNUM_NONE)
		{
			float savZ = ent->client->ps.velocity[2];
			VectorScale(vFwd, 100, ent->client->ps.velocity);
			ent->client->ps.velocity[2] = savZ;
		}
		ucmd->forwardmove = ucmd->rightmove = ucmd->upmove = 0;
		overridAngles = PM_AdjustAnglesForWallRunUpFlipAlt(ent, ucmd) ? qtrue : overridAngles;
	}

	if (ent->client->ps.saberMove == LS_A_JUMP_T__B_ || ent->client->ps.saberMove == LS_A_JUMP_PALP_)
	{
		//can't move during leap
		if (ent->client->ps.groundEntityNum != ENTITYNUM_NONE || !ent->s.number && (player_locked ||
			PlayerAffectedByStasis()))
		{
			//hit the ground
			ucmd->forwardmove = 0;
		}
		if (ent->NPC)
		{
			//invalid now
			VectorClear(ent->client->ps.moveDir);
		}
	}
	else if (ent->client->ps.legsAnim == BOTH_GRIEVOUS_SPIN || ent->client->ps.torsoAnim == BOTH_GRIEVOUS_SPIN || ent->
		client->ps.saberMove == LS_GRIEVOUS_SPECIAL)
	{
		ucmd->forwardmove = ucmd->rightmove = ucmd->upmove = 0;
	}

	if (ent->client->ps.saberMove == LS_A_BACKFLIP_ATK
		&& ent->client->ps.legsAnim == BOTH_JUMPATTACK7)
	{
		//backflip attack
		if (ent->client->ps.legsAnimTimer > 800 //not at end
			&& PM_AnimLength(ent->client->clientInfo.animFileIndex, BOTH_JUMPATTACK7) - ent->client->ps.legsAnimTimer >=
			400) //not in beginning
		{
			//middle of anim
			if (ent->client->ps.groundEntityNum != ENTITYNUM_NONE)
			{
				//still on ground?
				vec3_t yawAngles = {}, backDir = {};

				//push backwards some?
				VectorSet(yawAngles, 0, ent->client->ps.viewangles[YAW] + 180, 0);
				AngleVectors(yawAngles, backDir, nullptr, nullptr);
				VectorScale(backDir, 100, ent->client->ps.velocity);

				//jump!
				ent->client->ps.velocity[2] = 180;
				ent->client->ps.forceJumpZStart = ent->client->ps.origin[2];
				//so we don't take damage if we land at same height
				ent->client->ps.pm_flags |= PMF_JUMPING | PMF_SLOW_MO_FALL;

				//FIXME: NPCs yell?
				G_AddEvent(ent, EV_JUMP, 0);
				if (ent->client->ps.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
				{
					//short burst
					G_SoundOnEnt(ent, CHAN_BODY, "sound/weapons/force/jumpsmall.mp3");
				}
				else
				{
					//holding it
					G_SoundOnEnt(ent, CHAN_BODY, "sound/weapons/force/jump.mp3");
				}
				ucmd->upmove = 0; //clear any actual jump command
			}
		}
		ucmd->forwardmove = ucmd->rightmove = ucmd->upmove = 0;
		if (ent->NPC)
		{
			//invalid now
			VectorClear(ent->client->ps.moveDir);
		}
	}

	if (ent->client->ps.legsAnim == BOTH_JUMPATTACK6
		&& ent->client->ps.legsAnimTimer > 0)
	{
		ucmd->forwardmove = ucmd->rightmove = ucmd->upmove = 0;
		//FIXME: don't slide off people/obstacles?
		if (ent->client->ps.legsAnimTimer >= 100 //not at end
			&& PM_AnimLength(ent->client->clientInfo.animFileIndex, BOTH_JUMPATTACK6) - ent->client->ps.legsAnimTimer >=
			250) //not in beginning
		{
			//middle of anim
			//push forward
			ucmd->forwardmove = 127;
		}

		if (ent->client->ps.legsAnimTimer >= 900 //not at end
			&& PM_AnimLength(ent->client->clientInfo.animFileIndex, BOTH_JUMPATTACK6) - ent->client->ps.legsAnimTimer >=
			950 //not in beginning
			|| ent->client->ps.legsAnimTimer >= 1600
			&& PM_AnimLength(ent->client->clientInfo.animFileIndex, BOTH_JUMPATTACK6) - ent->client->ps.legsAnimTimer >=
			400) //not in beginning
		{
			//one of the two jumps
			if (ent->client->ps.groundEntityNum != ENTITYNUM_NONE)
			{
				//still on ground?
				//jump!
				ent->client->ps.velocity[2] = 250;
				ent->client->ps.forceJumpZStart = ent->client->ps.origin[2];
				//so we don't take damage if we land at same height
				ent->client->ps.pm_flags |= PMF_JUMPING; //|PMF_SLOW_MO_FALL;
				//FIXME: NPCs yell?
				G_AddEvent(ent, EV_JUMP, 0);
				if (ent->client->ps.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
				{
					//short burst
					G_SoundOnEnt(ent, CHAN_BODY, "sound/weapons/force/jumpsmall.mp3");
				}
				else
				{
					//holding it
					G_SoundOnEnt(ent, CHAN_BODY, "sound/weapons/force/jump.mp3");
				}
			}
			else
			{
				//FIXME: if this is the second jump, maybe we should just stop the anim?
			}
		}
		//else
		{
			//disallow turning unless in the middle frame when you're on the ground
			//overridAngles = (PM_AdjustAnglesForDualJumpAttack( ent, ucmd )?qtrue:overridAngles);
		}

		//dynamically reduce bounding box to let character sail over heads of enemies
		if (ent->client->ps.legsAnimTimer >= 1450
			&& PM_AnimLength(ent->client->clientInfo.animFileIndex, BOTH_JUMPATTACK6) - ent->client->ps.legsAnimTimer >=
			400
			|| ent->client->ps.legsAnimTimer >= 400
			&& PM_AnimLength(ent->client->clientInfo.animFileIndex, BOTH_JUMPATTACK6) - ent->client->ps.legsAnimTimer >=
			1100)
		{
			//in a part of the anim that we're pretty much sideways in, raise up the mins
			ent->mins[2] = 0;
			ent->client->ps.pm_flags |= PMF_FIX_MINS;
		}
		else if (ent->client->ps.pm_flags & PMF_FIX_MINS)
		{
			//drop the mins back down
			G_FixMins(ent);
		}
		if (ent->NPC)
		{
			//invalid now
			VectorClear(ent->client->ps.moveDir);
		}
	}
	else if (ent->client->ps.pm_flags & PMF_FIX_MINS)
	{
		G_FixMins(ent);
	}

	if (ent->client->ps.legsAnim == BOTH_BUTTERFLY_FL1
		&& ent->client->ps.saberMove == LS_JUMPATTACK_STAFF_LEFT
		|| ent->client->ps.legsAnim == BOTH_BUTTERFLY_FR1
		&& ent->client->ps.saberMove == LS_JUMPATTACK_STAFF_RIGHT
		|| ent->client->ps.legsAnim == BOTH_BUTTERFLY_RIGHT
		&& ent->client->ps.saberMove == LS_BUTTERFLY_RIGHT
		|| ent->client->ps.legsAnim == BOTH_BUTTERFLY_LEFT
		&& ent->client->ps.saberMove == LS_BUTTERFLY_LEFT)
	{
		//forward flip/spin attack
		ucmd->forwardmove = ucmd->rightmove = ucmd->upmove = 0;

		/*if ( ent->client->ps.legsAnim == BOTH_BUTTERFLY_FL1
			|| ent->client->ps.legsAnim == BOTH_BUTTERFLY_FR1
			|| ent->client->ps.legsAnim == BOTH_BUTTERFLY_LEFT
			|| ent->client->ps.legsAnim == BOTH_BUTTERFLY RIGHT )*/
		{
			//FIXME: don't slide off people/obstacles?
			if (ent->client->ps.legsAnim != BOTH_BUTTERFLY_LEFT
				&& ent->client->ps.legsAnim != BOTH_BUTTERFLY_RIGHT)
			{
				if (ent->client->ps.legsAnimTimer >= 100 //not at end
					&& PM_AnimLength(ent->client->clientInfo.animFileIndex,
						static_cast<animNumber_t>(ent->client->ps.legsAnim)) - ent->client->ps.
					legsAnimTimer >= 250) //not in beginning
				{
					//middle of anim
					//push forward
					ucmd->forwardmove = 127;
				}
			}

			if (ent->client->ps.legsAnimTimer >= 1700 && ent->client->ps.legsAnimTimer < 1800)
			{
				//one of the two jumps
				if (ent->client->ps.groundEntityNum != ENTITYNUM_NONE)
				{
					//still on ground?
					//jump!
					ent->client->ps.velocity[2] = 250;
					ent->client->ps.forceJumpZStart = ent->client->ps.origin[2];
					//so we don't take damage if we land at same height
					ent->client->ps.pm_flags |= PMF_JUMPING; //|PMF_SLOW_MO_FALL;
					//FIXME: NPCs yell?
					G_AddEvent(ent, EV_JUMP, 0);
					if (ent->client->ps.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
					{
						//short burst
						G_SoundOnEnt(ent, CHAN_BODY, "sound/weapons/force/jumpsmall.mp3");
					}
					else
					{
						//holding it
						G_SoundOnEnt(ent, CHAN_BODY, "sound/weapons/force/jump.mp3");
					}
				}
				else
				{
					//FIXME: if this is the second jump, maybe we should just stop the anim?
				}
			}

			//disallow turning unless in the middle frame when you're on the ground
			//overridAngles = (PM_AdjustAnglesForDualJumpAttack( ent, ucmd )?qtrue:overridAngles);
		}

		if (ent->NPC)
		{
			//invalid now
			VectorClear(ent->client->ps.moveDir);
		}
	}

	if (ent->client->ps.legsAnim == BOTH_A7_SOULCAL
		&& ent->client->ps.saberMove == LS_STAFF_SOULCAL)
	{
		//forward spinning staff attack
		ucmd->upmove = 0;

		if (PM_CanRollFromSoulCal(&ent->client->ps))
		{
			ucmd->upmove = -127;
		}
		else
		{
			ucmd->rightmove = 0;
			//FIXME: don't slide off people/obstacles?
			if (ent->client->ps.legsAnimTimer >= 2750)
			{
				//not at end
				//push forward
				ucmd->forwardmove = 64;
			}
			else
			{
				ucmd->forwardmove = 0;
			}
		}
		if (ent->client->ps.legsAnimTimer >= 2650
			&& ent->client->ps.legsAnimTimer < 2850)
		{
			//the jump
			if (ent->client->ps.groundEntityNum != ENTITYNUM_NONE)
			{
				//still on ground?
				//jump!
				ent->client->ps.velocity[2] = 250;
				ent->client->ps.forceJumpZStart = ent->client->ps.origin[2];
				//so we don't take damage if we land at same height
				ent->client->ps.pm_flags |= PMF_JUMPING; //|PMF_SLOW_MO_FALL;
				//FIXME: NPCs yell?
				G_AddEvent(ent, EV_JUMP, 0);
				if (ent->client->ps.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
				{
					//short burst
					G_SoundOnEnt(ent, CHAN_BODY, "sound/weapons/force/jumpsmall.mp3");
				}
				else
				{
					//holding it
					G_SoundOnEnt(ent, CHAN_BODY, "sound/weapons/force/jump.mp3");
				}
			}
		}

		if (ent->NPC)
		{
			//invalid now
			VectorClear(ent->client->ps.moveDir);
		}
	}

	if (ent->client->ps.torsoAnim == BOTH_LK_DL_S_T_SB_1_W)
	{
		G_CamPullBackForLegsAnim(ent, qtrue);
	}

	if (ent->client->ps.torsoAnim == BOTH_A6_FB
		|| ent->client->ps.torsoAnim == BOTH_A6_LR)
	{
		//can't turn or move during dual attack
		if (ent->NPC)
		{
			VectorClear(ent->client->ps.moveDir);
		}
		overridAngles = PM_LockAngles(ent, ucmd) ? qtrue : overridAngles;
		ucmd->forwardmove = ucmd->rightmove = ucmd->upmove = 0;
	}
	else if (ent->client->ps.legsAnim == BOTH_ROLL_STAB)
	{
		if (ent->NPC)
		{
			VectorClear(ent->client->ps.moveDir);
		}
		overridAngles = PM_LockAngles(ent, ucmd) ? qtrue : overridAngles;
		ucmd->forwardmove = ucmd->rightmove = ucmd->upmove = 0;
		if (ent->client->ps.legsAnimTimer)
		{
			ucmd->upmove = -127;
		}
		if (ent->client->ps.dualSabers && ent->client->ps.saber[1].Active())
		{
			G_CamPullBackForLegsAnim(ent);
		}
	}
	else if (PM_SuperBreakLoseAnim(ent->client->ps.torsoAnim))
	{
		//can't turn during Kyle's grappling
		if (ent->NPC)
		{
			VectorClear(ent->client->ps.moveDir);
		}
		overridAngles = PM_LockAngles(ent, ucmd) ? qtrue : overridAngles;
		ucmd->forwardmove = ucmd->rightmove = ucmd->upmove = 0;
		if (ent->client->ps.legsAnim == BOTH_LK_DL_ST_T_SB_1_L)
		{
			PM_CmdForRoll(&ent->client->ps, ucmd);
			if (ent->NPC)
			{
				//invalid now
				VectorClear(ent->client->ps.moveDir);
			}
			ent->client->ps.speed = 400;
		}
	}
	else if (ent->client->ps.torsoAnim == BOTH_FORCE_DRAIN_GRAB_START
		|| ent->client->ps.torsoAnim == BOTH_FORCE_DRAIN_GRAB_HOLD
		|| ent->client->ps.torsoAnim == BOTH_FORCE_DRAIN_GRAB_END
		|| ent->client->ps.legsAnim == BOTH_FORCE_DRAIN_GRABBED)
	{
		//can't turn or move
		if (ent->s.number < MAX_CLIENTS
			|| G_ControlledByPlayer(ent))
		{
			//player
			float forceDrainAngle = 90.0f;
			if (ent->client->ps.torsoAnim == BOTH_FORCE_DRAIN_GRAB_START)
			{
				//starting drain
				float animLength = PM_AnimLength(ent->client->clientInfo.animFileIndex,
					static_cast<animNumber_t>(ent->client->ps.torsoAnim));
				float elapsedTime = animLength - ent->client->ps.legsAnimTimer;
				float angle = elapsedTime / animLength * forceDrainAngle;
				cg.overrides.active |= CG_OVERRIDE_3RD_PERSON_ANG;
				cg.overrides.thirdPersonAngle = cg_thirdPersonAngle.value + angle;
			}
			else if (ent->client->ps.torsoAnim == BOTH_FORCE_DRAIN_GRAB_HOLD)
			{
				//draining
				cg.overrides.active |= CG_OVERRIDE_3RD_PERSON_ANG;
				cg.overrides.thirdPersonAngle = cg_thirdPersonAngle.value + forceDrainAngle;
			}
			else if (ent->client->ps.torsoAnim == BOTH_FORCE_DRAIN_GRAB_END)
			{
				//ending drain
				float animLength = PM_AnimLength(ent->client->clientInfo.animFileIndex,
					static_cast<animNumber_t>(ent->client->ps.torsoAnim));
				float elapsedTime = animLength - ent->client->ps.legsAnimTimer;
				float angle = forceDrainAngle - elapsedTime / animLength * forceDrainAngle;
				cg.overrides.active |= CG_OVERRIDE_3RD_PERSON_ANG;
				cg.overrides.thirdPersonAngle = cg_thirdPersonAngle.value + angle;
			}
		}

		if (ent->NPC)
		{
			VectorClear(ent->client->ps.moveDir);
		}
		ucmd->forwardmove = ucmd->rightmove = ucmd->upmove = 0;
		overridAngles = PM_LockAngles(ent, ucmd) ? qtrue : overridAngles;
	}
	else if (ent->client->ps.legsAnim == BOTH_PLAYER_PA_1
		|| ent->client->ps.legsAnim == BOTH_PLAYER_PA_2
		|| ent->client->ps.legsAnim == BOTH_PLAYER_PA_3
		|| ent->client->ps.legsAnim == BOTH_PLAYER_PA_3_FLY
		|| ent->client->ps.legsAnim == BOTH_KYLE_PA_1
		|| ent->client->ps.legsAnim == BOTH_KYLE_PA_2
		|| ent->client->ps.legsAnim == BOTH_KYLE_PA_3)
	{
		//can't turn during Kyle's grappling
		if (ent->NPC)
		{
			VectorClear(ent->client->ps.moveDir);
		}
		overridAngles = PM_AdjustAnglesForGrapple(ent, ucmd) ? qtrue : overridAngles;
		{
			//actually do some damage during sequence
			int dflags = DAMAGE_NO_KNOCKBACK | DAMAGE_NO_ARMOR | DAMAGE_NO_KILL;
			if (TIMER_Done(ent, "grappleDamageDebounce"))
			{
				int damage = 0;
				switch (ent->client->ps.legsAnim)
				{
				case BOTH_PLAYER_PA_1:
					if (ent->client->ps.legsAnimTimer <= 3150
						&& ent->client->ps.legsAnimTimer > 3050)
					{
						TIMER_Set(ent, "grappleDamageDebounce", 150);
						if (ent->s.number < MAX_CLIENTS)
						{
							//special case
							damage = Q_irand(1, 3);
						}
						else
						{
							damage = Q_irand(3, 5);
						}
					}
					if (ent->client->ps.legsAnimTimer <= 1150
						&& ent->client->ps.legsAnimTimer > 1050)
					{
						TIMER_Set(ent, "grappleDamageDebounce", 150);
						if (ent->s.number < MAX_CLIENTS)
						{
							//special case
							damage = Q_irand(3, 5);
						}
						else
						{
							damage = Q_irand(5, 8);
						}
					}
					if (ent->client->ps.legsAnimTimer <= 100)
					{
						TIMER_Set(ent, "grappleDamageDebounce", 150);
						if (ent->s.number < MAX_CLIENTS)
						{
							//special case
							damage = Q_irand(5, 8);
						}
						else
						{
							damage = Q_irand(10, 20);
						}
						dflags &= ~DAMAGE_NO_KILL;
					}
					break;
				case BOTH_PLAYER_PA_2_MD9:
				case BOTH_PLAYER_PA_2:
					if (ent->client->ps.legsAnimTimer <= 5700
						&& ent->client->ps.legsAnimTimer > 5600)
					{
						TIMER_Set(ent, "grappleDamageDebounce", 150);
						if (ent->s.number < MAX_CLIENTS)
						{
							//special case
							damage = Q_irand(3, 6);
						}
						else
						{
							damage = Q_irand(7, 10);
						}
					}
					if (ent->client->ps.legsAnimTimer <= 5200
						&& ent->client->ps.legsAnimTimer > 5100)
					{
						TIMER_Set(ent, "grappleDamageDebounce", 150);
						if (ent->s.number < MAX_CLIENTS)
						{
							//special case
							damage = Q_irand(1, 3);
						}
						else
						{
							damage = Q_irand(3, 5);
						}
					}
					if (ent->client->ps.legsAnimTimer <= 4550
						&& ent->client->ps.legsAnimTimer > 4450)
					{
						TIMER_Set(ent, "grappleDamageDebounce", 150);
						if (ent->s.number < MAX_CLIENTS)
						{
							//special case
							damage = Q_irand(3, 6);
						}
						else
						{
							damage = Q_irand(10, 15);
						}
					}
					if (ent->client->ps.legsAnimTimer <= 3550
						&& ent->client->ps.legsAnimTimer > 3450)
					{
						TIMER_Set(ent, "grappleDamageDebounce", 150);
						if (ent->s.number < MAX_CLIENTS)
						{
							//special case
							damage = Q_irand(3, 6);
						}
						else
						{
							damage = Q_irand(10, 20);
						}
						dflags &= ~DAMAGE_NO_KILL;
					}
					break;
				case BOTH_PLAYER_PA_3:
					if (ent->client->ps.legsAnimTimer <= 3800
						&& ent->client->ps.legsAnimTimer > 3700)
					{
						TIMER_Set(ent, "grappleDamageDebounce", 150);
						if (ent->s.number < MAX_CLIENTS)
						{
							//special case
							damage = Q_irand(2, 5);
						}
						else
						{
							damage = Q_irand(5, 8);
						}
					}
					if (ent->client->ps.legsAnimTimer <= 3100
						&& ent->client->ps.legsAnimTimer > 3000)
					{
						TIMER_Set(ent, "grappleDamageDebounce", 150);
						if (ent->s.number < MAX_CLIENTS)
						{
							//special case
							damage = Q_irand(2, 5);
						}
						else
						{
							damage = Q_irand(5, 8);
						}
					}
					if (ent->client->ps.legsAnimTimer <= 1650
						&& ent->client->ps.legsAnimTimer > 1550)
					{
						TIMER_Set(ent, "grappleDamageDebounce", 150);
						if (ent->s.number < MAX_CLIENTS)
						{
							//special case
							damage = Q_irand(3, 6);
						}
						else
						{
							damage = Q_irand(7, 12);
						}
					}
					break;
				case BOTH_PLAYER_PA_3_FLY:
					if (ent->client->ps.legsAnimTimer <= 100)
					{
						TIMER_Set(ent, "grappleDamageDebounce", 150);
						damage = Q_irand(10, 20);
						dflags &= ~DAMAGE_NO_KILL;
					}
					break;
				default:;
				}
				if (damage)
				{
					G_Damage(ent, ent->enemy, ent->enemy, nullptr, ent->currentOrigin, damage, dflags, MOD_MELEE);
				}
			}
		}
		qboolean clearMove = qtrue;
		int endOfAnimTime = 100;
		if (ent->s.number < MAX_CLIENTS
			&& ent->client->ps.legsAnim == BOTH_PLAYER_PA_3_FLY)
		{
			//player holds extra long so you have more time to decide to do the quick getup
			if (ent->client->ps.legsAnimTimer <= endOfAnimTime)
			{
				clearMove = qfalse;
			}
		}
		if (clearMove)
		{
			ucmd->forwardmove = ucmd->rightmove = ucmd->upmove = 0;
		}

		if (ent->client->ps.legsAnimTimer <= endOfAnimTime)
		{
			//pretty much done with the anim, so get up now
			if (ent->client->ps.legsAnim == BOTH_PLAYER_PA_3)
			{
				vec3_t ang = { 10, ent->currentAngles[YAW], 0 };
				vec3_t throwDir = {};
				AngleVectors(ang, throwDir, nullptr, nullptr);
				if (!(ent->flags & FL_NO_KNOCKBACK))
				{
					G_Throw(ent, throwDir, -100);
				}
				ent->client->ps.legsAnimTimer = ent->client->ps.torsoAnimTimer = 0;
				NPC_SetAnim(ent, SETANIM_BOTH, BOTH_PLAYER_PA_3_FLY, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				ent->client->ps.weaponTime = ent->client->ps.legsAnimTimer;
				//force-thrown - FIXME: start earlier?
				ent->forcePushTime = level.time + 500;
			}
			else if (ent->client->ps.legsAnim == BOTH_PLAYER_PA_1)
			{
				vec3_t ang = { 10, ent->currentAngles[YAW], 0 };
				vec3_t throwDir = {};
				AngleVectors(ang, throwDir, nullptr, nullptr);
				if (!(ent->flags & FL_NO_KNOCKBACK))
				{
					G_Throw(ent, throwDir, -100);
				}
				ent->client->ps.legsAnimTimer = ent->client->ps.torsoAnimTimer = 0;
				NPC_SetAnim(ent, SETANIM_BOTH, BOTH_KNOCKDOWN2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				ent->client->ps.weaponTime = ent->client->ps.legsAnimTimer;
				if (ent->s.number < MAX_CLIENTS)
				{
					//player holds extra long so you have more time to decide to do the quick getup
					ent->client->ps.legsAnimTimer += PLAYER_KNOCKDOWN_HOLD_EXTRA_TIME;
					ent->client->ps.torsoAnimTimer += PLAYER_KNOCKDOWN_HOLD_EXTRA_TIME;
				}
			}
		}
		if (d_slowmodeath->integer <= 3
			&& ent->s.number < MAX_CLIENTS)
		{
			//no matrix effect, so slide the camera back and to the side
			G_CamPullBackForLegsAnim(ent);
			G_CamCircleForLegsAnim(ent);
		}
	}
	else if (ent->client->ps.legsAnim == BOTH_FORCELONGLEAP_START
		|| ent->client->ps.legsAnim == BOTH_FORCELONGLEAP_ATTACK
		|| ent->client->ps.legsAnim == BOTH_FORCELONGLEAP_LAND
		|| ent->client->ps.legsAnim == BOTH_FORCEJUMPDASH_START // nor during the force jump dash
		|| ent->client->ps.legsAnim == BOTH_FORCEJUMPDASH_ATTACK
		|| ent->client->ps.legsAnim == BOTH_FORCEJUMPDASH_LAND)
	{
		//can't turn during force leap
		if (ent->NPC)
		{
			VectorClear(ent->client->ps.moveDir);
		}
		overridAngles = PM_AdjustAnglesForLongJump(ent, ucmd) ? qtrue : overridAngles;
	}
	else if (ent->s.number < MAX_CLIENTS && G_TuskenAttackAnimDamage(ent) &&
		(ent->s.weapon == WP_NOGHRI_STICK || ent->s.weapon == WP_TUSKEN_RIFLE || ent->s.weapon == WP_TUSKEN_STAFF))
	{
		//reuse saber trace timer for this. these traces are only meant to be called every 50ms
		//really should rework to be more like other traces.

		int wait = FRAMETIME / 2;
		//sanity check

		if (ent->client->ps.saberDamageDebounceTime - level.time > wait)
		{
			//when you unpause the game with force speed on, the time gets *really* wiggy...
			ent->client->ps.saberDamageDebounceTime = level.time + wait;
		}
		if (ent->client->ps.saberDamageDebounceTime <= level.time)
		{
			if (ent->s.weapon == WP_NOGHRI_STICK)
				Noghri_StickTracenew(ent);
			else if (ent->s.weapon == WP_TUSKEN_RIFLE || ent->s.weapon == WP_TUSKEN_STAFF)
				Tusken_StaffTracenew(ent);

			ent->client->ps.saberDamageDebounceTime = level.time + wait;
		}
	}
	else if (PM_KickingAnim(ent->client->ps.legsAnim)
		|| ent->client->ps.legsAnim == BOTH_ARIAL_F1
		|| ent->client->ps.legsAnim == BOTH_ARIAL_LEFT
		|| ent->client->ps.legsAnim == BOTH_ARIAL_RIGHT
		|| ent->client->ps.legsAnim == BOTH_CARTWHEEL_LEFT
		|| ent->client->ps.legsAnim == BOTH_CARTWHEEL_RIGHT
		|| ent->client->ps.legsAnim == BOTH_JUMPATTACK7
		|| ent->client->ps.legsAnim == BOTH_BUTTERFLY_FL1
		|| ent->client->ps.legsAnim == BOTH_BUTTERFLY_FR1
		|| ent->client->ps.legsAnim == BOTH_BUTTERFLY_RIGHT
		|| ent->client->ps.legsAnim == BOTH_BUTTERFLY_LEFT
		|| ent->client->ps.legsAnim == BOTH_A7_SOULCAL)
	{
		//can't move, check for damage frame
		if (PM_KickingAnim(ent->client->ps.legsAnim))
		{
			ucmd->forwardmove = ucmd->rightmove = 0;
			if (ent->NPC)
			{
				VectorClear(ent->client->ps.moveDir);
			}
		}
		vec3_t kickDir = { 0, 0, 0 }, kickDir2 = { 0, 0, 0 }, kickEnd = { 0, 0, 0 }, kickEnd2 = { 0, 0, 0 }, fwdAngs = { 0, ent->client->ps.viewangles[YAW], 0 };
		float animLength = PM_AnimLength(ent->client->clientInfo.animFileIndex, static_cast<animNumber_t>(ent->client->ps.legsAnim));
		float elapsedTime = animLength - ent->client->ps.legsAnimTimer;
		float remainingTime = animLength - elapsedTime;
		float kickDist = ent->maxs[0] * 1.5f + STAFF_KICK_RANGE + 8.0f; //fudge factor of 8
		float kickDist2 = kickDist;
		int kickDamage = Q_irand(3, 8);
		int kickDamage2 = Q_irand(3, 8);
		int kickPush = Q_flrand(50.0f, 100.0f);
		int kickPush2 = Q_flrand(50.0f, 100.0f);
		qboolean doKick = qfalse;
		qboolean doKick2 = qfalse;
		qboolean kickSoundOnWalls = qfalse;

		if (ent->client->ps.torsoAnim == BOTH_A7_HILT)
		{
			if (elapsedTime >= 250 && remainingTime >= 250)
			{
				//front
				doKick = qtrue;
				if (ent->handRBolt != -1)
				{
					//actually trace to a bolt
					G_GetBoltPosition(ent, ent->handRBolt, kickEnd);
					VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
					kickDir[2] = 0; //ah, flatten it, I guess...
					VectorNormalize(kickDir);
					//NOTE: have to fudge this a little because it's not getting enough range with the anim as-is
					VectorMA(kickEnd, 8.0f, kickDir, kickEnd);
				}
				else
				{
					//guess
					AngleVectors(fwdAngs, kickDir, nullptr, nullptr);
				}
			}
		}
		else
		{
			switch (ent->client->ps.legsAnim)
			{
			case BOTH_A7_SOULCAL:
				kickPush = Q_flrand(150.0f, 250.0f);
				if (elapsedTime >= 1400 && elapsedTime <= 1500)
				{
					//right leg
					doKick = qtrue;
					if (ent->footRBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, ent->footRBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 8.0f, kickDir, kickEnd);
					}
					else
					{
						//guess
						AngleVectors(fwdAngs, kickDir, nullptr, nullptr);
					}
				}
				break;
			case BOTH_ARIAL_F1:
				if (elapsedTime >= 550 && elapsedTime <= 1000)
				{
					//right leg
					doKick = qtrue;
					if (ent->footRBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, ent->footRBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 8.0f, kickDir, kickEnd);
					}
					else
					{
						//guess
						AngleVectors(fwdAngs, kickDir, nullptr, nullptr);
					}
				}
				if (elapsedTime >= 800 && elapsedTime <= 1200)
				{
					//left leg
					doKick2 = qtrue;
					if (ent->footLBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, ent->footLBolt, kickEnd2);
						VectorSubtract(kickEnd2, ent->currentOrigin, kickDir2);
						kickDir2[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir2);
						VectorMA(kickEnd2, 8.0f, kickDir2, kickEnd2);
					}
					else
					{
						//guess
						AngleVectors(fwdAngs, kickDir2, nullptr, nullptr);
					}
				}
				break;
			case BOTH_ARIAL_LEFT_MD9:
			case BOTH_ARIAL_RIGHT_MD9:
			case BOTH_ARIAL_LEFT:
			case BOTH_ARIAL_RIGHT:
				if (elapsedTime >= 200 && elapsedTime <= 600)
				{
					//lead leg
					int footBolt = ent->client->ps.legsAnim == BOTH_ARIAL_LEFT ? ent->footRBolt : ent->footLBolt;
					//mirrored anims
					doKick = qtrue;
					if (footBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, footBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 8.0f, kickDir, kickEnd);
					}
					else
					{
						//guess
						AngleVectors(fwdAngs, kickDir, nullptr, nullptr);
					}
				}
				if (elapsedTime >= 400 && elapsedTime <= 850)
				{
					//trailing leg
					int footBolt = ent->client->ps.legsAnim == BOTH_ARIAL_LEFT ? ent->footLBolt : ent->footRBolt;
					//mirrored anims
					doKick2 = qtrue;
					if (footBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, footBolt, kickEnd2);
						VectorSubtract(kickEnd2, ent->currentOrigin, kickDir2);
						kickDir2[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir2);
						VectorMA(kickEnd2, 8.0f, kickDir2, kickEnd2);
					}
					else
					{
						//guess
						AngleVectors(fwdAngs, kickDir2, nullptr, nullptr);
					}
				}
				break;
			case BOTH_CARTWHEEL_LEFT:
			case BOTH_CARTWHEEL_RIGHT:
				if (elapsedTime >= 200 && elapsedTime <= 600)
				{
					//lead leg
					int footBolt = ent->client->ps.legsAnim == BOTH_CARTWHEEL_LEFT ? ent->footRBolt : ent->footLBolt;
					//mirrored anims
					doKick = qtrue;
					if (footBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, footBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 8.0f, kickDir, kickEnd);
					}
					else
					{
						//guess
						AngleVectors(fwdAngs, kickDir, nullptr, nullptr);
					}
				}
				if (elapsedTime >= 350 && elapsedTime <= 650)
				{
					//trailing leg
					int footBolt = ent->client->ps.legsAnim == BOTH_CARTWHEEL_LEFT ? ent->footLBolt : ent->footRBolt;
					//mirrored anims
					doKick2 = qtrue;
					if (footBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, footBolt, kickEnd2);
						VectorSubtract(kickEnd2, ent->currentOrigin, kickDir2);
						kickDir2[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir2);
						VectorMA(kickEnd2, 8.0f, kickDir2, kickEnd2);
					}
					else
					{
						//guess
						AngleVectors(fwdAngs, kickDir2, nullptr, nullptr);
					}
				}
				break;
			case BOTH_JUMPATTACK7:
				if (elapsedTime >= 300 && elapsedTime <= 900)
				{
					//right knee
					doKick = qtrue;
					if (ent->kneeRBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, ent->kneeRBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 8.0f, kickDir, kickEnd);
					}
					else
					{
						//guess
						AngleVectors(fwdAngs, kickDir, nullptr, nullptr);
					}
				}
				if (elapsedTime >= 600 && elapsedTime <= 900)
				{
					//left leg
					doKick2 = qtrue;
					if (ent->footLBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, ent->footLBolt, kickEnd2);
						VectorSubtract(kickEnd2, ent->currentOrigin, kickDir2);
						kickDir2[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir2);
						VectorMA(kickEnd2, 8.0f, kickDir2, kickEnd2);
					}
					else
					{
						//guess
						AngleVectors(fwdAngs, kickDir2, nullptr, nullptr);
					}
				}
				break;
			case BOTH_BUTTERFLY_FL1_MD9:
			case BOTH_BUTTERFLY_FL1:
			case BOTH_BUTTERFLY_FR1:
				if (elapsedTime >= 950 && elapsedTime <= 1300)
				{
					//lead leg
					int footBolt = ent->client->ps.legsAnim == BOTH_BUTTERFLY_FL1 ? ent->footRBolt : ent->footLBolt;
					//mirrored anims
					doKick = qtrue;
					if (footBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, footBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 8.0f, kickDir, kickEnd);
					}
					else
					{
						//guess
						AngleVectors(fwdAngs, kickDir, nullptr, nullptr);
					}
				}
				if (elapsedTime >= 1150 && elapsedTime <= 1600)
				{
					//trailing leg
					int footBolt = ent->client->ps.legsAnim == BOTH_BUTTERFLY_FL1 ? ent->footLBolt : ent->footRBolt;
					//mirrored anims
					doKick2 = qtrue;
					if (footBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, footBolt, kickEnd2);
						VectorSubtract(kickEnd2, ent->currentOrigin, kickDir2);
						kickDir2[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir2);
						VectorMA(kickEnd2, 8.0f, kickDir2, kickEnd2);
					}
					else
					{
						//guess
						AngleVectors(fwdAngs, kickDir2, nullptr, nullptr);
					}
				}
				break;
			case BOTH_BUTTERFLY_LEFT:
			case BOTH_BUTTERFLY_RIGHT:
				if (elapsedTime >= 100 && elapsedTime <= 450
					|| elapsedTime >= 1100 && elapsedTime <= 1350)
				{
					//lead leg
					int footBolt = ent->client->ps.legsAnim == BOTH_BUTTERFLY_LEFT ? ent->footLBolt : ent->footRBolt;
					//mirrored anims
					doKick = qtrue;
					if (footBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, footBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 8.0f, kickDir, kickEnd);
					}
					else
					{
						//guess
						AngleVectors(fwdAngs, kickDir, nullptr, nullptr);
					}
				}
				if (elapsedTime >= 900 && elapsedTime <= 1600)
				{
					//trailing leg
					int footBolt = ent->client->ps.legsAnim == BOTH_BUTTERFLY_LEFT ? ent->footRBolt : ent->footLBolt;
					//mirrored anims
					doKick2 = qtrue;
					if (footBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, footBolt, kickEnd2);
						VectorSubtract(kickEnd2, ent->currentOrigin, kickDir2);
						kickDir2[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir2);
						VectorMA(kickEnd2, 8.0f, kickDir2, kickEnd2);
					}
					else
					{
						//guess
						AngleVectors(fwdAngs, kickDir2, nullptr, nullptr);
					}
				}
				break;
			case BOTH_GETUP_BROLL_B_MD9:
			case BOTH_GETUP_FROLL_B_MD9:
			case BOTH_GETUP_FROLL_F_MD9:
			case BOTH_GETUP_BROLL_B:
			case BOTH_GETUP_BROLL_F:
			case BOTH_GETUP_FROLL_B:
			case BOTH_GETUP_FROLL_F:
				kickPush = Q_flrand(150.0f, 250.0f); //Q_flrand( 75.0f, 125.0f );
				if (elapsedTime >= 250 && remainingTime >= 250)
				{
					//front
					doKick = qtrue;
					if (ent->footRBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, ent->footRBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 8.0f, kickDir, kickEnd);
					}
					else
					{
						//guess
						AngleVectors(fwdAngs, kickDir, nullptr, nullptr);
					}
				}
				if (ent->client->ps.legsAnim == BOTH_GETUP_BROLL_B
					|| ent->client->ps.legsAnim == BOTH_GETUP_FROLL_B)
				{
					//rolling back, pull back the view
					G_CamPullBackForLegsAnim(ent);
				}
				break;
			case BOTH_FLYING_KICK:
			case BOTH_FLYING_KICK_GALEN:
			case BOTH_A7_KICK_F_AIR2:
			case BOTH_A7_KICK_F_AIR:
				kickPush = Q_flrand(150.0f, 250.0f);
				kickSoundOnWalls = qtrue;
				if (elapsedTime >= 100 && remainingTime >= 500)
				{
					//front
					doKick = qtrue;
					if (ent->footRBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, ent->footRBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 8.0f, kickDir, kickEnd);
					}
					else
					{
						//guess
						AngleVectors(fwdAngs, kickDir, nullptr, nullptr);
					}
				}
				break;
			case BOTH_A7_KICK_F:
			case BOTH_A7_KICK_F2:
				kickSoundOnWalls = qtrue;
				//FIXME: push forward?
				if (elapsedTime >= 250 && remainingTime >= 250)
				{
					//front
					doKick = qtrue;
					if (ent->footRBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, ent->footRBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 8.0f, kickDir, kickEnd);
					}
					else
					{
						//guess
						AngleVectors(fwdAngs, kickDir, nullptr, nullptr);
					}
				}
				break;
			case BOTH_A7_KICK_B_AIR:
				kickPush = Q_flrand(150.0f, 250.0f); //Q_flrand( 75.0f, 125.0f );
				kickSoundOnWalls = qtrue;
				if (elapsedTime >= 100 && remainingTime >= 400)
				{
					//back
					doKick = qtrue;
					if (ent->footRBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, ent->footRBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 8.0f, kickDir, kickEnd);
					}
					else
					{
						//guess
						AngleVectors(fwdAngs, kickDir, nullptr, nullptr);
						VectorScale(kickDir, -1, kickDir);
					}
				}
				break;
			case BOTH_A7_KICK_B3_MD9:
			case BOTH_A7_KICK_B:
			case BOTH_A7_KICK_B3:
			case BOTH_A7_KICK_B2:
				kickSoundOnWalls = qtrue;
				if (elapsedTime >= 250 && remainingTime >= 250)
				{
					//back
					doKick = qtrue;
					if (ent->footRBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, ent->footRBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 8.0f, kickDir, kickEnd);
					}
					else
					{
						//guess
						AngleVectors(fwdAngs, kickDir, nullptr, nullptr);
						VectorScale(kickDir, -1, kickDir);
					}
				}
				break;
			case BOTH_A7_KICK_R_AIR:
				kickPush = Q_flrand(150.0f, 250.0f); //Q_flrand( 75.0f, 125.0f );
				kickSoundOnWalls = qtrue;
				if (elapsedTime >= 150 && remainingTime >= 300)
				{
					//left
					doKick = qtrue;
					if (ent->footLBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, ent->footLBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 8.0f, kickDir, kickEnd);
					}
					else
					{
						//guess
						AngleVectors(fwdAngs, nullptr, kickDir, nullptr);
						VectorScale(kickDir, -1, kickDir);
					}
				}
				break;
			case BOTH_A7_KICK_R:
				kickSoundOnWalls = qtrue;
				//FIXME: push right?
				if (elapsedTime >= 250 && remainingTime >= 250)
				{
					//right
					doKick = qtrue;
					if (ent->footRBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, ent->footRBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 8.0f, kickDir, kickEnd);
					}
					else
					{
						//guess
						AngleVectors(fwdAngs, nullptr, kickDir, nullptr);
					}
				}
				break;
			case BOTH_A7_SLAP_R_GALEN:
			case BOTH_A7_SLAP_R_MD9:
			case BOTH_A7_SLAP_R:
				if (level.framenum & 1)
				{
					//back
					int handBolt = ent->client->ps.legsAnim == BOTH_A7_SLAP_R ? ent->handRBolt : ent->handLBolt;
					//mirrored anims
					doKick = qtrue;
					kickDist = 80;
					if (handBolt != -1) //changed to accomadate teh new hand hand anim
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, handBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 20.0f, kickDir, kickEnd);
					}
				}
				else if (ent->handLBolt != -1) //for hand slap
				{
					//actually trace to a bolt
					if (elapsedTime >= 250 && remainingTime >= 250)
					{
						//right, though either would do
						doKick = qtrue;
						kickDist = 80;
						G_GetBoltPosition(ent, ent->handLBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0;
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 20.0f, kickDir, kickEnd);
					}
				}
				else if (ent->elbowLBolt != -1) //for hand slap
				{
					//actually trace to a bolt
					if (elapsedTime >= 250 && remainingTime >= 250)
					{
						//right, though either would do
						doKick = qtrue;
						kickDist = 80;
						G_GetBoltPosition(ent, ent->elbowLBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0;
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 20.0f, kickDir, kickEnd);
					}
				}
				break;
			case BOTH_SMACK_L:
				kickSoundOnWalls = qtrue;
				//FIXME: push left?
				if (level.framenum & 1)
				{
					//right
					doKick = qtrue;
					if (ent->handLBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, ent->handLBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 20.0f, kickDir, kickEnd);
					}
					else if (ent->elbowLBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, ent->elbowLBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 20.0f, kickDir, kickEnd);
					}
					else
					{
						//guess
						AngleVectors(fwdAngs, nullptr, kickDir, nullptr);
						VectorScale(kickDir, -1, kickDir);
					}
				}
				break;
			case BOTH_SMACK_R:
				kickSoundOnWalls = qtrue;
				//FIXME: push right?
				if (level.framenum & 1)
				{
					//right
					doKick = qtrue;
					if (ent->handRBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, ent->handRBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 20.0f, kickDir, kickEnd);
					}
					else if (ent->elbowRBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, ent->elbowRBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 20.0f, kickDir, kickEnd);
					}
					else
					{
						//guess
						AngleVectors(fwdAngs, nullptr, kickDir, nullptr);
					}
				}
				break;
			case BOTH_MELEEUP_MD9:
			case MELEE_STANCE_HOLD_T: //right slap
			case MELEE_STANCE_HOLD_RT: //right slap
			case MELEE_STANCE_HOLD_BR:
			case MELEE_STANCE_T: //right slap
			case MELEE_STANCE_RT: //right slap
			case MELEE_STANCE_BR:
			case BOTH_MELEE_R: //right slap
			case BOTH_MELEE2: //right slap
			case BOTH_MELEE4: //right slap
			case BOTH_MELEEUP: //right slap
			case BOTH_WOOKIE_SLAP:
			case BOTH_FJSS_TL_BR:
				kickSoundOnWalls = qtrue;
				//FIXME: push right?
				if (level.framenum & 1)
				{
					//right
					doKick = qtrue;
					if (ent->handRBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, ent->handRBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 20.0f, kickDir, kickEnd);
					}
					else if (ent->handLBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, ent->handLBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 20.0f, kickDir, kickEnd);
					}
					else if (ent->elbowRBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, ent->elbowRBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 20.0f, kickDir, kickEnd);
					}
					else if (ent->elbowLBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, ent->elbowLBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 20.0f, kickDir, kickEnd);
					}
					else
					{
						//guess
						AngleVectors(fwdAngs, nullptr, kickDir, nullptr);
					}
				}
				break;
			case BOTH_TUSKENLUNGE1:
			case BOTH_TUSKENATTACK2:
				kickSoundOnWalls = qtrue;
				//FIXME: push right?
				if (level.framenum & 1)
				{
					//right
					doKick = qtrue;
					if (ent->handRBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, ent->handRBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 20.0f, kickDir, kickEnd);
					}
					else if (ent->handLBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, ent->handLBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 20.0f, kickDir, kickEnd);
					}
					else if (ent->elbowRBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, ent->elbowRBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 20.0f, kickDir, kickEnd);
					}
					else if (ent->elbowLBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, ent->elbowLBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 20.0f, kickDir, kickEnd);
					}
					else
					{
						//guess
						AngleVectors(fwdAngs, nullptr, kickDir, nullptr);
					}
				}
				break;
			case BOTH_A7_KICK_L_AIR:
				kickPush = Q_flrand(150.0f, 250.0f); //Q_flrand( 75.0f, 125.0f );
				kickSoundOnWalls = qtrue;
				if (elapsedTime >= 150 && remainingTime >= 300)
				{
					//left
					doKick = qtrue;
					if (ent->footLBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, ent->footLBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 8.0f, kickDir, kickEnd);
					}
					else
					{
						//guess
						AngleVectors(fwdAngs, nullptr, kickDir, nullptr);
						VectorScale(kickDir, -1, kickDir);
					}
				}
				break;
			case BOTH_A7_KICK_L:
				kickSoundOnWalls = qtrue;
				//FIXME: push left?
				if (elapsedTime >= 250 && remainingTime >= 250)
				{
					//left
					doKick = qtrue;
					if (ent->footLBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, ent->footLBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 8.0f, kickDir, kickEnd);
					}
					else
					{
						//guess
						AngleVectors(fwdAngs, nullptr, kickDir, nullptr);
						VectorScale(kickDir, -1, kickDir);
					}
				}
				break;
			case BOTH_A7_SLAP_L_GALEN:
			case BOTH_A7_SLAP_L_MD9:
			case BOTH_A7_SLAP_L:
				if (level.framenum & 1)
				{
					//back
					int handBolt = ent->client->ps.legsAnim == BOTH_A7_SLAP_L ? ent->handRBolt : ent->handLBolt;
					//mirrored anims
					doKick = qtrue;
					kickDist = 80;
					if (handBolt != -1) //changed to accomadate teh new hand hand anim
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, handBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 20.0f, kickDir, kickEnd);
					}
				}
				else if (ent->handLBolt != -1) //for hand slap
				{
					//actually trace to a bolt
					if (elapsedTime >= 250 && remainingTime >= 250)
					{
						//right, though either would do
						doKick = qtrue;
						kickDist = 80;
						G_GetBoltPosition(ent, ent->handLBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0;
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 20.0f, kickDir, kickEnd);
					}
				}
				else if (ent->elbowLBolt != -1) //for hand slap
				{
					//actually trace to a bolt
					if (elapsedTime >= 250 && remainingTime >= 250)
					{
						//right, though either would do
						doKick = qtrue;
						kickDist = 80;
						G_GetBoltPosition(ent, ent->elbowLBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0;
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 20.0f, kickDir, kickEnd);
					}
				}
				break;
			case BOTH_FJSS_TR_BL_MD9:
			case BOTH_MELEE3_MD9:
			case MELEE_STANCE_HOLD_LT: //left slap
			case MELEE_STANCE_HOLD_BL: //left slap
			case MELEE_STANCE_HOLD_B: //left slap
			case MELEE_STANCE_LT: //left slap
			case MELEE_STANCE_BL: //left slap
			case MELEE_STANCE_B: //left slap
			case BOTH_MELEE_L: //left slap
			case BOTH_MELEE1: //left slap
			case BOTH_MELEE3: //left slap
			case BOTH_FJSS_TR_BL:
				kickSoundOnWalls = qtrue;
				//FIXME: push left?
				if (level.framenum & 1)
				{
					//right
					doKick = qtrue;
					if (ent->handLBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, ent->handLBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 20.0f, kickDir, kickEnd);
					}
					else if (ent->handRBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, ent->handRBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 20.0f, kickDir, kickEnd);
					}
					else if (ent->elbowLBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, ent->elbowLBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 20.0f, kickDir, kickEnd);
					}
					else if (ent->elbowRBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, ent->elbowRBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 20.0f, kickDir, kickEnd);
					}
					else
					{
						//guess
						AngleVectors(fwdAngs, nullptr, kickDir, nullptr);
						VectorScale(kickDir, -1, kickDir);
					}
				}
				break;
			case BOTH_TUSKENATTACK1:
			case BOTH_TUSKENATTACK3:
				kickSoundOnWalls = qtrue;
				//FIXME: push left?
				if (level.framenum & 1)
				{
					//right
					doKick = qtrue;
					if (ent->handLBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, ent->handLBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 20.0f, kickDir, kickEnd);
					}
					else if (ent->handRBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, ent->handRBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 20.0f, kickDir, kickEnd);
					}
					else if (ent->elbowLBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, ent->elbowLBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 20.0f, kickDir, kickEnd);
					}
					else if (ent->elbowRBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, ent->elbowRBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						VectorMA(kickEnd, 20.0f, kickDir, kickEnd);
					}
					else
					{
						//guess
						AngleVectors(fwdAngs, nullptr, kickDir, nullptr);
						VectorScale(kickDir, -1, kickDir);
					}
				}
				break;
			case BOTH_A7_KICK_S:
				kickPush = Q_flrand(150.0f, 250.0f); //Q_flrand( 75.0f, 125.0f );
				if (ent->footRBolt != -1)
				{
					//actually trace to a bolt
					if (elapsedTime >= 550
						&& elapsedTime <= 1050)
					{
						doKick = qtrue;
						G_GetBoltPosition(ent, ent->footRBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						//NOTE: have to fudge this a little because it's not getting enough range with the anim as-is
						VectorMA(kickEnd, 8.0f, kickDir, kickEnd);
					}
				}
				else
				{
					//guess
					if (elapsedTime >= 400 && elapsedTime < 500)
					{
						//front
						doKick = qtrue;
						AngleVectors(fwdAngs, kickDir, nullptr, nullptr);
					}
					else if (elapsedTime >= 500 && elapsedTime < 600)
					{
						//front-right?
						doKick = qtrue;
						fwdAngs[YAW] += 45;
						AngleVectors(fwdAngs, kickDir, nullptr, nullptr);
					}
					else if (elapsedTime >= 600 && elapsedTime < 700)
					{
						//right
						doKick = qtrue;
						AngleVectors(fwdAngs, nullptr, kickDir, nullptr);
					}
					else if (elapsedTime >= 700 && elapsedTime < 800)
					{
						//back-right?
						doKick = qtrue;
						fwdAngs[YAW] += 45;
						AngleVectors(fwdAngs, nullptr, kickDir, nullptr);
					}
					else if (elapsedTime >= 800 && elapsedTime < 900)
					{
						//back
						doKick = qtrue;
						AngleVectors(fwdAngs, kickDir, nullptr, nullptr);
						VectorScale(kickDir, -1, kickDir);
					}
					else if (elapsedTime >= 900 && elapsedTime < 1000)
					{
						//back-left?
						doKick = qtrue;
						fwdAngs[YAW] += 45;
						AngleVectors(fwdAngs, kickDir, nullptr, nullptr);
					}
					else if (elapsedTime >= 1000 && elapsedTime < 1100)
					{
						//left
						doKick = qtrue;
						AngleVectors(fwdAngs, nullptr, kickDir, nullptr);
						VectorScale(kickDir, -1, kickDir);
					}
					else if (elapsedTime >= 1100 && elapsedTime < 1200)
					{
						//front-left?
						doKick = qtrue;
						fwdAngs[YAW] += 45;
						AngleVectors(fwdAngs, nullptr, kickDir, nullptr);
						VectorScale(kickDir, -1, kickDir);
					}
				}
				break;
			case BOTH_A7_KICK_BF:
				kickPush = Q_flrand(150.0f, 250.0f); //Q_flrand( 75.0f, 125.0f );
				if (elapsedTime < 1500)
				{
					//auto-aim!
					overridAngles = pm_adjust_angles_for_bf_kick(ent, ucmd, fwdAngs,
						static_cast<qboolean>(elapsedTime < 850))
						? qtrue
						: overridAngles;
				}
				if (ent->footRBolt != -1)
				{
					//actually trace to a bolt
					if (elapsedTime >= 750 && elapsedTime < 850
						|| elapsedTime >= 1400 && elapsedTime < 1500)
					{
						//right, though either would do
						doKick = qtrue;
						G_GetBoltPosition(ent, ent->footRBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						//NOTE: have to fudge this a little because it's not getting enough range with the anim as-is
						VectorMA(kickEnd, 8, kickDir, kickEnd);
					}
				}
				else
				{
					//guess
					if (elapsedTime >= 250 && elapsedTime < 350)
					{
						//front
						doKick = qtrue;
						AngleVectors(fwdAngs, kickDir, nullptr, nullptr);
					}
					else if (elapsedTime >= 350 && elapsedTime < 450)
					{
						//back
						doKick = qtrue;
						AngleVectors(fwdAngs, kickDir, nullptr, nullptr);
						VectorScale(kickDir, -1, kickDir);
					}
				}
				break;
			case BOTH_A7_KICK_RL:
				kickSoundOnWalls = qtrue;
				kickPush = Q_flrand(150.0f, 250.0f);
				if (elapsedTime >= 250 && elapsedTime < 350)
				{
					//right
					doKick = qtrue;
					if (ent->footRBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, ent->footRBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						//NOTE: have to fudge this a little because it's not getting enough range with the anim as-is
						VectorMA(kickEnd, 8, kickDir, kickEnd);
					}
					else
					{
						//guess
						AngleVectors(fwdAngs, nullptr, kickDir, nullptr);
					}
				}
				else if (elapsedTime >= 350 && elapsedTime < 450)
				{
					//left
					doKick = qtrue;
					if (ent->footLBolt != -1)
					{
						//actually trace to a bolt
						G_GetBoltPosition(ent, ent->footLBolt, kickEnd);
						VectorSubtract(kickEnd, ent->currentOrigin, kickDir);
						kickDir[2] = 0; //ah, flatten it, I guess...
						VectorNormalize(kickDir);
						//NOTE: have to fudge this a little because it's not getting enough range with the anim as-is
						VectorMA(kickEnd, 8, kickDir, kickEnd);
					}
					else
					{
						//guess
						AngleVectors(fwdAngs, nullptr, kickDir, nullptr);
						VectorScale(kickDir, -1, kickDir);
					}
				}
				break;
			default:;
			}
		}
		if (doKick)
		{
			G_KickTrace(ent, kickDir, kickDist, kickEnd, kickDamage, kickPush, kickSoundOnWalls);
		}
		if (doKick2)
		{
			G_KickTrace(ent, kickDir2, kickDist2, kickEnd2, kickDamage2, kickPush2, kickSoundOnWalls);
		}
	}
	else if (ent->client->ps.saberMove == LS_DUAL_FB)
	{
		//pull back the view
		G_CamPullBackForLegsAnim(ent);
	}
	else if (ent->client->ps.saberMove == LS_A_BACK || ent->client->ps.saberMove == LS_A_BACK_CR
		|| ent->client->ps.saberMove == LS_A_BACKSTAB || ent->client->ps.saberMove == LS_A_BACKSTAB_B)
	{
		//can't move or turn during back attacks
		ucmd->forwardmove = ucmd->rightmove = 0;
		if (ent->NPC)
		{
			VectorClear(ent->client->ps.moveDir);
		}
		if ((overridAngles = PM_AdjustAnglesForBackAttack(ent, ucmd) ? qtrue : overridAngles) == qtrue)
		{
			//pull back the view
			G_CamPullBackForLegsAnim(ent);
		}
	}
	else if (ent->client->ps.torsoAnim == BOTH_WALL_FLIP_BACK1
		|| ent->client->ps.torsoAnim == BOTH_WALL_FLIP_BACK2
		|| ent->client->ps.legsAnim == BOTH_FORCEWALLRUNFLIP_END
		|| ent->client->ps.legsAnim == BOTH_FORCEWALLREBOUND_BACK)
	{
		//pull back the view
		G_CamPullBackForLegsAnim(ent);
	}
	else if ((ent->client->ps.torsoAnim == BOTH_A6_SABERPROTECT || ent->client->ps.torsoAnim == BOTH_A6_SABERPROTECT_GRIEV) || ent->client->ps.torsoAnim == BOTH_GRIEVOUS_PROTECT)
	{
		ucmd->forwardmove = ucmd->rightmove = ucmd->upmove = 0;
		if (ent->NPC)
		{
			VectorClear(ent->client->ps.moveDir);
			ent->client->ps.forceJumpCharge = 0;
		}
		if (!ent->s.number)
		{
			float animLength = PM_AnimLength(ent->client->clientInfo.animFileIndex,
				static_cast<animNumber_t>(ent->client->ps.torsoAnim));
			float elapsedTime = animLength - ent->client->ps.torsoAnimTimer;
			float backDist = 0;
			if (elapsedTime <= 300.0f)
			{
				//starting anim
				backDist = elapsedTime / 300.0f * 90.0f;
			}
			else if (ent->client->ps.torsoAnimTimer <= 300.0f)
			{
				//ending anim
				backDist = ent->client->ps.torsoAnimTimer / 300.0f * 90.0f;
			}
			else
			{
				//in middle of anim
				backDist = 90.0f;
			}
			//back off and look down
			cg.overrides.active |= CG_OVERRIDE_3RD_PERSON_RNG | CG_OVERRIDE_3RD_PERSON_POF;
			cg.overrides.thirdPersonRange = cg_thirdPersonRange.value + backDist;
			cg.overrides.thirdPersonPitchOffset = cg_thirdPersonPitchOffset.value + backDist / 2.0f;
		}
		overridAngles = PM_AdjustAnglesForSpinProtect(ent, ucmd) ? qtrue : overridAngles;
	}
	else if (ent->client->ps.torsoAnim == BOTH_SMASHDOWN_SINGLE || ent->client->ps.torsoAnim == BOTH_SMASHDOWN_SINGLE_MD9 ||
		ent->client->ps.torsoAnim == BOTH_SMASHDOWN_STAFF ||
		ent->client->ps.torsoAnim == BOTH_SMASHDOWN_DUAL)
	{
		ucmd->forwardmove = ucmd->rightmove = ucmd->upmove = 0;
		if (ent->NPC)
		{
			VectorClear(ent->client->ps.moveDir);
			ent->client->ps.forceJumpCharge = 0;
		}
		if (!ent->s.number)
		{
			float animLength = PM_AnimLength(ent->client->clientInfo.animFileIndex, static_cast<animNumber_t>(ent->client->ps.torsoAnim));
			float elapsedTime = animLength - ent->client->ps.torsoAnimTimer;
			float backDist = 0;
			if (elapsedTime <= 300.0f)
			{
				//starting anim
				backDist = elapsedTime / 300.0f * 45.0f;
			}
			else if (ent->client->ps.torsoAnimTimer <= 300.0f)
			{
				//ending anim
				backDist = ent->client->ps.torsoAnimTimer / 300.0f * 45.0f;
			}
			else
			{
				//in middle of anim
				backDist = 45.0f;
			}
			//back off and look down
			cg.overrides.active |= CG_OVERRIDE_3RD_PERSON_RNG | CG_OVERRIDE_3RD_PERSON_POF;
			cg.overrides.thirdPersonRange = cg_thirdPersonRange.value + backDist;
			cg.overrides.thirdPersonPitchOffset = cg_thirdPersonPitchOffset.value + backDist / 2.0f;
		}
	}
	else if (ent->client->ps.legsAnim == BOTH_A5_SPECIAL)
	{
		//push forward
		float animLength = PM_AnimLength(ent->client->clientInfo.animFileIndex,
			static_cast<animNumber_t>(ent->client->ps.torsoAnim));
		float elapsedTime = animLength - ent->client->ps.torsoAnimTimer;
		ucmd->upmove = ucmd->rightmove = 0;
		ucmd->forwardmove = 0;
		if (elapsedTime >= 350 && elapsedTime < 1500)
		{
			//push forward
			ucmd->forwardmove = 64;
			ent->client->ps.speed = 200.0f;
		}
		//FIXME: pull back camera?
	}
	else if (ent->client->ps.legsAnim == BOTH_A4_SPECIAL)
	{
		//push forward
		float animLength = PM_AnimLength(ent->client->clientInfo.animFileIndex,
			static_cast<animNumber_t>(ent->client->ps.torsoAnim));
		float elapsedTime = animLength - ent->client->ps.torsoAnimTimer;
		ucmd->upmove = ucmd->rightmove = 0;
		ucmd->forwardmove = 0;
		if (elapsedTime >= 350 && elapsedTime < 1500)
		{
			//push forward
			ucmd->forwardmove = 64;
			ent->client->ps.speed = 200.0f;
		}
		//FIXME: pull back camera?
	}
	else if (ent->client->ps.legsAnim == BOTH_A3_SPECIAL)
	{
		//push forward
		float animLength = PM_AnimLength(ent->client->clientInfo.animFileIndex,
			static_cast<animNumber_t>(ent->client->ps.torsoAnim));
		float elapsedTime = animLength - ent->client->ps.torsoAnimTimer;
		ucmd->upmove = ucmd->rightmove = 0;
		ucmd->forwardmove = 0;
		if (elapsedTime >= 350 && elapsedTime < 1500)
		{
			//push forward
			ucmd->forwardmove = 64;
			ent->client->ps.speed = 200.0f;
		}
		//FIXME: pull back camera?
	}
	else if (ent->client->ps.legsAnim == BOTH_A2_SPECIAL || ent->client->ps.legsAnim == BOTH_GRIEVOUS_SPIN)
	{
		//push forward
		ucmd->upmove = ucmd->rightmove = 0;
		ucmd->forwardmove = 0;
		if (ent->client->ps.legsAnimTimer > 200.0f)
		{
			float animLength = PM_AnimLength(ent->client->clientInfo.animFileIndex,
				static_cast<animNumber_t>(ent->client->ps.torsoAnim));
			float elapsedTime = animLength - ent->client->ps.torsoAnimTimer;
			if (elapsedTime < 750
				|| elapsedTime >= 1650 && elapsedTime < 2400)
			{
				//push forward
				ucmd->forwardmove = 64;
				ent->client->ps.speed = 200.0f;
			}
		}
		//FIXME: pull back camera?
	} //FIXME: fast special?
	else if (ent->client->ps.legsAnim == BOTH_A1_SPECIAL || ent->client->ps.legsAnim == BOTH_A1_SPECIAL_YODA || ent->client->ps.legsAnim == BOTH_YODA_SPECIAL
		&& (ucmd->forwardmove || ucmd->rightmove || VectorCompare(ent->client->ps.moveDir, vec3_origin) && ent->client->
			ps.speed > 0))
	{
		//moving during full-body fast special
		ent->client->ps.legsAnimTimer = 0; //don't hold this legsAnim, allow them to run
		//FIXME: just add this to the list of overridable special moves in PM_Footsteps?
	}
	else if (ent->client->ps.legsAnim == BOTH_FLIP_LAND)
	{
		//moving during full-body fast special
		float animLength = PM_AnimLength(ent->client->clientInfo.animFileIndex,
			static_cast<animNumber_t>(ent->client->ps.torsoAnim));
		float elapsedTime = animLength - ent->client->ps.torsoAnimTimer;
		ucmd->upmove = ucmd->rightmove = ucmd->forwardmove = 0;
		if (elapsedTime > 600 && elapsedTime < 800
			&& ent->client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			//jump - FIXME: how do we stop double-jumps?
			ent->client->ps.pm_flags |= PMF_JUMP_HELD;
			ent->client->ps.groundEntityNum = ENTITYNUM_NONE;
			ent->client->ps.jumpZStart = ent->currentOrigin[2];
			ent->client->ps.velocity[2] = JUMP_VELOCITY;
			G_AddEvent(ent, EV_JUMP, 0);
		}
	}
	else if ((PM_SuperBreakWinAnim(ent->client->ps.torsoAnim)
		|| PM_SuperBreakLoseAnim(ent->client->ps.torsoAnim))
		&& ent->client->ps.torsoAnimTimer)
	{
		//can't move or turn
		ucmd->forwardmove = ucmd->rightmove = ucmd->upmove = 0;
		if (ent->NPC)
		{
			VectorClear(ent->client->ps.moveDir);
			ent->client->ps.forceJumpCharge = 0;
		}
		overridAngles = PM_LockAngles(ent, ucmd) ? qtrue : overridAngles;
	}
	else if (ent->client->ps.legsAnim == BOTH_DODGE_HOLD_BL ||
		ent->client->ps.legsAnim == BOTH_DODGE_HOLD_BR ||
		ent->client->ps.legsAnim == BOTH_DODGE_HOLD_FL ||
		ent->client->ps.legsAnim == BOTH_DODGE_HOLD_L ||
		ent->client->ps.legsAnim == BOTH_DODGE_HOLD_R ||
		ent->client->ps.legsAnim == BOTH_DODGE_HOLD_FR)
	{
		///can't move
		ucmd->rightmove = 0;
		ucmd->upmove = 0;
		ucmd->forwardmove = 0;
	}
	else if (ent->client->ps.legsAnim == BOTH_DODGE_BL ||
		ent->client->ps.legsAnim == BOTH_DODGE_BR ||
		ent->client->ps.legsAnim == BOTH_DODGE_FL ||
		ent->client->ps.legsAnim == BOTH_DODGE_L ||
		ent->client->ps.legsAnim == BOTH_DODGE_R ||
		ent->client->ps.legsAnim == BOTH_DODGE_FR)
	{
		//can't move
		ucmd->rightmove = 0;
		ucmd->upmove = 0;
		ucmd->forwardmove = 0;
	}
	else if (ent->client->ps.legsAnim == BOTH_GRIEVOUS_SPIN || ent->client->ps.torsoAnim == BOTH_GRIEVOUS_SPIN || ent->
		client->ps.saberMove == LS_GRIEVOUS_SPECIAL)
	{
		ucmd->rightmove = 0;
		ucmd->upmove = 0;
		ucmd->forwardmove = 0;
	}
	else if (ent->client->ps.legsAnim == BOTH_PULL_IMPALE_STAB)
	{
		//can't move during a pull stab
		ucmd->rightmove = 0;
		ucmd->upmove = 0;
		ucmd->forwardmove = 0;
	}
	else if (ent->client->ps.torsoAnim == BOTH_CONSOLE1)
	{
		ucmd->rightmove = 0;
		ucmd->upmove = 0;
		ucmd->forwardmove = 0;
		ucmd->buttons = 0;
		if (ent->NPC)
		{
			VectorClear(ent->client->ps.moveDir);
			ent->client->ps.forceJumpCharge = 0;
		}
		overridAngles = PM_LockAngles(ent, ucmd) ? qtrue : overridAngles;
	}
	else if (PM_InAmputateMove(ent->client->ps.legsAnim))
	{
		//can't move during a pull stab
		ucmd->rightmove = 0;
		ucmd->upmove = 0;
		ucmd->forwardmove = 0;
	}
	else if (BG_FullBodyTauntAnim(ent->client->ps.legsAnim))
	{
		if (ucmd->buttons & BUTTON_ATTACK
			|| ucmd->buttons & BUTTON_ALT_ATTACK
			|| ucmd->buttons & BUTTON_USE_FORCE
			|| ucmd->buttons & BUTTON_FORCEGRIP
			|| ucmd->buttons & BUTTON_FORCE_LIGHTNING
			|| ucmd->buttons & BUTTON_FORCE_DRAIN
			|| ucmd->buttons & BUTTON_BLOCK
			|| ucmd->buttons & BUTTON_KICK
			|| ucmd->buttons & BUTTON_USE
			|| ucmd->buttons & BUTTON_DASH
			|| ucmd->buttons & BUTTON_FORCEGRASP
			|| ucmd->buttons & BUTTON_REPULSE
			|| ucmd->rightmove
			|| ucmd->forwardmove
			|| ucmd->upmove)
		{
			//stop the anim
			if (ent->client->ps.legsAnim == BOTH_MEDITATE)
			{
				NPC_SetAnim(ent, SETANIM_BOTH, BOTH_MEDITATE_END, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
			}
			else if (ent->client->ps.legsAnim == BOTH_MEDITATE1)
			{
				NPC_SetAnim(ent, SETANIM_BOTH, BOTH_MEDITATE_END1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
			}
			else
			{
				ent->client->ps.legsAnimTimer = ent->client->ps.torsoAnimTimer = 0;
			}
		}
		else
		{
			if (ent->client->ps.legsAnim == BOTH_MEDITATE)
			{
				if (ent->client->ps.legsAnimTimer < 100)
				{
					ent->client->ps.legsAnimTimer = 100;
				}
			}
			if (ent->client->ps.legsAnim == BOTH_MEDITATE1)
			{
				if (ent->client->ps.legsAnimTimer < 100)
				{
					ent->client->ps.legsAnimTimer = 100;
				}
			}
			if (ent->client->ps.legsAnimTimer > 0 || ent->client->ps.torsoAnimTimer > 0)
			{
				ucmd->rightmove = 0;
				ucmd->upmove = 0;
				ucmd->forwardmove = 0;
				ucmd->buttons = 0;
				if (ent->NPC)
				{
					VectorClear(ent->client->ps.moveDir);
					ent->client->ps.forceJumpCharge = 0;
				}
				overridAngles = PM_LockAngles(ent, ucmd) ? qtrue : overridAngles;
			}
		}
	}
	else if (ent->client->ps.legsAnim == BOTH_MEDITATE_END && ent->client->ps.legsAnimTimer > 0)
	{
		ucmd->rightmove = 0;
		ucmd->upmove = 0;
		ucmd->forwardmove = 0;
		ucmd->buttons = 0;
		if (ent->NPC)
		{
			VectorClear(ent->client->ps.moveDir);
			ent->client->ps.forceJumpCharge = 0;
		}
		overridAngles = PM_LockAngles(ent, ucmd) ? qtrue : overridAngles;
	}
	else if (ent->client->ps.legsAnim == BOTH_MEDITATE_END1 && ent->client->ps.legsAnimTimer > 0)
	{
		ucmd->rightmove = 0;
		ucmd->upmove = 0;
		ucmd->forwardmove = 0;
		ucmd->buttons = 0;
		if (ent->NPC)
		{
			VectorClear(ent->client->ps.moveDir);
			ent->client->ps.forceJumpCharge = 0;
		}
		overridAngles = PM_LockAngles(ent, ucmd) ? qtrue : overridAngles;
	}
	//EMOTE SYSTEM
	else if (BG_FullBodyEmoteAnim(ent->client->ps.torsoAnim))
	{
		if (ucmd->buttons & BUTTON_ATTACK
			|| ucmd->buttons & BUTTON_ALT_ATTACK
			|| ucmd->buttons & BUTTON_USE_FORCE
			|| ucmd->buttons & BUTTON_FORCEGRIP
			|| ucmd->buttons & BUTTON_FORCE_LIGHTNING
			|| ucmd->buttons & BUTTON_FORCE_DRAIN
			|| ucmd->buttons & BUTTON_BLOCK
			|| ucmd->buttons & BUTTON_KICK
			|| ucmd->buttons & BUTTON_USE
			|| ucmd->buttons & BUTTON_DASH
			|| ucmd->rightmove
			|| ucmd->forwardmove
			|| ucmd->upmove)
		{
			//stop the anim
			if (ent->client->ps.torsoAnim == PLAYER_SURRENDER_START)
			{
				NPC_SetAnim(ent, SETANIM_BOTH, PLAYER_SURRENDER_STOP, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
			}
			else
			{
				ent->client->ps.legsAnimTimer = ent->client->ps.torsoAnimTimer = 0;
			}
		}
		else
		{
			if (ent->client->ps.torsoAnim == PLAYER_SURRENDER_START)
			{
				if (ent->client->ps.torsoAnimTimer < 100)
				{
					ent->client->ps.legsAnimTimer = 100;
				}
			}
			if (ent->client->ps.legsAnimTimer > 0 || ent->client->ps.torsoAnimTimer > 0)
			{
				ucmd->rightmove = 0;
				ucmd->upmove = 0;
				ucmd->forwardmove = 0;
				ucmd->buttons = 0;
				if (ent->NPC)
				{
					VectorClear(ent->client->ps.moveDir);
					ent->client->ps.forceJumpCharge = 0;
				}
				overridAngles = PM_LockAngles(ent, ucmd) ? qtrue : overridAngles;
			}
		}
	}
	else if (ent->client->ps.torsoAnim == PLAYER_SURRENDER_STOP && ent->client->ps.torsoAnimTimer > 0)
	{
		ucmd->rightmove = 0;
		ucmd->upmove = 0;
		ucmd->forwardmove = 0;
		ucmd->buttons = 0;
		if (ent->NPC)
		{
			VectorClear(ent->client->ps.moveDir);
			ent->client->ps.forceJumpCharge = 0;
		}
		overridAngles = PM_LockAngles(ent, ucmd) ? qtrue : overridAngles;
	}
	else if (BG_FullBodyCowerAnim(ent->client->ps.torsoAnim))
	{
		if (ucmd->buttons & BUTTON_ATTACK
			|| ucmd->buttons & BUTTON_ALT_ATTACK
			|| ucmd->buttons & BUTTON_USE_FORCE
			|| ucmd->buttons & BUTTON_FORCEGRIP
			|| ucmd->buttons & BUTTON_FORCE_LIGHTNING
			|| ucmd->buttons & BUTTON_FORCE_DRAIN
			|| ucmd->buttons & BUTTON_BLOCK
			|| ucmd->buttons & BUTTON_KICK
			|| ucmd->buttons & BUTTON_USE
			|| ucmd->buttons & BUTTON_DASH
			|| ucmd->rightmove
			|| ucmd->forwardmove
			|| ucmd->upmove)
		{
			//stop the anim
			if (ent->client->ps.torsoAnim == BOTH_COWER1)
			{
				NPC_SetAnim(ent, SETANIM_BOTH, BOTH_COWER1_STOP, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
			}
			else
			{
				ent->client->ps.legsAnimTimer = ent->client->ps.torsoAnimTimer = 0;
			}
		}
		else
		{
			if (ent->client->ps.torsoAnim == BOTH_COWER1)
			{
				if (ent->client->ps.torsoAnimTimer < 100)
				{
					ent->client->ps.legsAnimTimer = 100;
				}
			}
			if (ent->client->ps.legsAnimTimer > 0 || ent->client->ps.torsoAnimTimer > 0)
			{
				ucmd->rightmove = 0;
				ucmd->upmove = 0;
				ucmd->forwardmove = 0;
				ucmd->buttons = 0;
				if (ent->NPC)
				{
					VectorClear(ent->client->ps.moveDir);
					ent->client->ps.forceJumpCharge = 0;
				}
				overridAngles = PM_LockAngles(ent, ucmd) ? qtrue : overridAngles;
			}
		}
	}
	else if (ent->client->ps.legsAnim == BOTH_COWER1_STOP && ent->client->ps.legsAnimTimer > 0)
	{
		ucmd->rightmove = 0;
		ucmd->upmove = 0;
		ucmd->forwardmove = 0;
		ucmd->buttons = 0;
		if (ent->NPC)
		{
			VectorClear(ent->client->ps.moveDir);
			ent->client->ps.forceJumpCharge = 0;
		}
		overridAngles = PM_LockAngles(ent, ucmd) ? qtrue : overridAngles;
	}
	else if (PM_MeleeblockHoldAnim(ent->client->ps.torsoAnim) || PM_MeleeblockAnim(ent->client->ps.torsoAnim))
	{
		ucmd->rightmove = 0;
		ucmd->upmove = 0;
		ucmd->forwardmove = 0;
		if (ent->NPC)
		{
			VectorClear(ent->client->ps.moveDir);
			ent->client->ps.forceJumpCharge = 0;
		}
	} //stiffenedup
	else if (!in_camera && (ent->s.clientNum >= MAX_CLIENTS && !G_ControlledByPlayer(ent)
		&& PM_SaberInMassiveBounce(ent->client->ps.torsoAnim) && ent->client->ps.torsoAnimTimer))
	{
		//npc can't move or turn
		ucmd->forwardmove = ucmd->rightmove = ucmd->upmove = 0;
		if (ent->NPC)
		{
			VectorClear(ent->client->ps.moveDir);
			ent->client->ps.forceJumpCharge = 0;
		}
	}
	//END EMOTE
	// manualdodge
	else if (ent->client->ps.legsAnim == BOTH_DODGE_MANUAL_BL ||
		ent->client->ps.legsAnim == BOTH_DODGE_MANUAL_BR ||
		ent->client->ps.legsAnim == BOTH_DODGE_MANUAL_FL ||
		ent->client->ps.legsAnim == BOTH_DODGE_MANUAL_L ||
		ent->client->ps.legsAnim == BOTH_DODGE_MANUAL_R ||
		ent->client->ps.legsAnim == BOTH_DODGE_MANUAL_FR)
	{
		//can't move
		ucmd->rightmove = 0;
		ucmd->upmove = 0;
		ucmd->forwardmove = 0;
	}
	else if (ent->client->ps.legsAnim == BOTH_MANUAL_BL ||
		ent->client->ps.legsAnim == BOTH_MANUAL_BR ||
		ent->client->ps.legsAnim == BOTH_MANUAL_FL ||
		ent->client->ps.legsAnim == BOTH_MANUAL_L ||
		ent->client->ps.legsAnim == BOTH_MANUAL_R ||
		ent->client->ps.legsAnim == BOTH_DODGE_B ||
		ent->client->ps.legsAnim == BOTH_CROUCHDODGE ||
		ent->client->ps.legsAnim == BOTH_MANUAL_FR)
	{
		//can't move
		ucmd->rightmove = 0;
		ucmd->upmove = 0;
		ucmd->forwardmove = 0;
	}
	else if (ent->client->ps.legsAnim == MELEE_STANCE_HOLD_BL ||
		ent->client->ps.legsAnim == MELEE_STANCE_HOLD_BR ||
		ent->client->ps.legsAnim == MELEE_STANCE_HOLD_LT ||
		ent->client->ps.legsAnim == MELEE_STANCE_HOLD_RT ||
		ent->client->ps.legsAnim == MELEE_STANCE_HOLD_T ||
		ent->client->ps.legsAnim == MELEE_STANCE_HOLD_B)
	{
		//can't move
		ucmd->rightmove = 0;
		ucmd->upmove = 0;
		ucmd->forwardmove = 0;
	}
	else if (ent->client->ps.legsAnim == MELEE_STANCE_BL ||
		ent->client->ps.legsAnim == MELEE_STANCE_BR ||
		ent->client->ps.legsAnim == MELEE_STANCE_LT ||
		ent->client->ps.legsAnim == MELEE_STANCE_RT ||
		ent->client->ps.legsAnim == MELEE_STANCE_T ||
		ent->client->ps.legsAnim == MELEE_STANCE_B)
	{
		//can't move
		ucmd->rightmove = 0;
		ucmd->upmove = 0;
		ucmd->forwardmove = 0;
	}
	else if (ent->client->ps.legsAnim == BOTH_GRIEVOUS_LUNGE)
	{
		//can't move
		ucmd->rightmove = 0;
		ucmd->upmove = 0;
		if (ent->client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			//hit the ground
			ucmd->forwardmove = 0;
		}
	}
	else if (PM_InLedgeMove(ent->client->ps.torsoAnim))
	{
		overridAngles = PM_LockAngles(ent, ucmd) ? qtrue : overridAngles;
	}
	else if (ent->client->ps.forcePowersActive & 1 << FP_REPULSE && (ent->client->ps.torsoAnim ==
		BOTH_FORCE_PROTECT_FAST || ent->client->ps.torsoAnim == BOTH_FORCE_REPULSE))
	{
		ucmd->rightmove = 0;
		ucmd->upmove = 0;
		ucmd->forwardmove = 0;
		if (ent->NPC)
		{
			VectorClear(ent->client->ps.moveDir);
			ent->client->ps.forceJumpCharge = 0;
		}
		overridAngles = PM_LockAngles(ent, ucmd) ? qtrue : overridAngles;
	}
	else if (ent->client->ps.repulseChargeStart)
	{
		ucmd->rightmove = 0;
		ucmd->upmove = 0;
		ucmd->forwardmove = 0;
		if (ent->NPC)
		{
			VectorClear(ent->client->ps.moveDir);
			ent->client->ps.forceJumpCharge = 0;
		}
		overridAngles = PM_LockAngles(ent, ucmd) ? qtrue : overridAngles;
	}
	else if (ent->client->ps.torsoAnim == BOTH_SUPERPUSH)
	{
		ucmd->rightmove = 0;
		ucmd->upmove = 0;
		ucmd->forwardmove = 0;
		if (ent->NPC)
		{
			VectorClear(ent->client->ps.moveDir);
			ent->client->ps.forceJumpCharge = 0;
		}
		overridAngles = PM_LockAngles(ent, ucmd) ? qtrue : overridAngles;
	}
	else if (!ent->s.number)
	{
		if (ent->client->NPC_class != CLASS_ATST)
		{
			// Not in a vehicle.
			if (ent->s.m_iVehicleNum == 0)
			{
				if (!MatrixMode && !(cg.renderingThirdPerson && cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING) && g_saberLockCinematicCamera->integer))
				{
					cg.overrides.active &= ~(CG_OVERRIDE_3RD_PERSON_RNG | CG_OVERRIDE_3RD_PERSON_POF | CG_OVERRIDE_3RD_PERSON_ANG);
					cg.overrides.thirdPersonRange = 0;
				}
			}
		}
	}

	if (ent->client->ps.userInt3 == qtrue)
	{
		ucmd->buttons &= ~(BUTTON_ATTACK);
		ucmd->buttons &= ~(BUTTON_ALT_ATTACK);
		ucmd->buttons &= ~(BUTTON_GRAPPLE);
	}

	if (PM_InRoll(&ent->client->ps))
	{
		if (ent->s.number >= MAX_CLIENTS || !player_locked && !PlayerAffectedByStasis())
		{
			//FIXME: NPCs should try to face us during this roll, so they roll around us...?
			PM_CmdForRoll(&ent->client->ps, ucmd);
			if (ent->s.number >= MAX_CLIENTS)
			{
				//make sure it doesn't roll me off a ledge
				if (!G_CheckRollSafety(ent, ent->client->ps.legsAnim, 24))
				{
					//crap!  I guess all we can do is stop...  UGH
					ucmd->rightmove = ucmd->forwardmove = 0;
				}
			}
		}
		if (ent->NPC)
		{
			//invalid now
			VectorClear(ent->client->ps.moveDir);
		}
		ent->client->ps.speed = 400;
	}

	if (PM_InCartwheel(ent->client->ps.legsAnim))
	{
		//can't keep moving in cartwheel
		if (ent->client->ps.legsAnimTimer > 100)
		{
			//still have time left in the anim
			ucmd->forwardmove = ucmd->rightmove = ucmd->upmove = 0;
			if (ent->NPC)
			{
				//invalid now
				VectorClear(ent->client->ps.moveDir);
			}
			if (ent->s.number || !player_locked && !PlayerAffectedByStasis())
			{
				switch (ent->client->ps.legsAnim)
				{
				case BOTH_ARIAL_LEFT_MD9:
				case BOTH_ARIAL_LEFT:
				case BOTH_CARTWHEEL_LEFT:
					ucmd->rightmove = -127;
					break;
				case BOTH_ARIAL_RIGHT_MD9:
				case BOTH_ARIAL_RIGHT:
				case BOTH_CARTWHEEL_RIGHT:
					ucmd->rightmove = 127;
					break;
				case BOTH_ARIAL_F1:
					ucmd->forwardmove = 127;
					break;
				default:
					break;
				}
			}
		}
	}

	if (ent->client->ps.legsAnim == BOTH_BUTTERFLY_LEFT
		|| ent->client->ps.legsAnim == BOTH_BUTTERFLY_RIGHT)
	{
		if (ent->client->ps.legsAnimTimer > 100)
		{
			//still have time left in the anim
			ucmd->forwardmove = ucmd->rightmove = ucmd->upmove = 0;
			if (ent->NPC)
			{
				//invalid now
				VectorClear(ent->client->ps.moveDir);
			}
			if (ent->s.number || !player_locked && !PlayerAffectedByStasis())
			{
				if (ent->client->ps.legsAnimTimer > 450)
				{
					switch (ent->client->ps.legsAnim)
					{
					case BOTH_BUTTERFLY_LEFT:
						ucmd->rightmove = -127;
						break;
					case BOTH_BUTTERFLY_RIGHT:
						ucmd->rightmove = 127;
						break;
					default:
						break;
					}
				}
			}
		}
	}

	overridAngles = PM_AdjustAnglesForStabDown(ent, ucmd) ? qtrue : overridAngles;
	overridAngles = PM_AdjustAngleForWallJump(ent, ucmd, qtrue) ? qtrue : overridAngles;
	overridAngles = PM_AdjustAngleForWallRunUp(ent, ucmd, qtrue) ? qtrue : overridAngles;
	overridAngles = PM_AdjustAngleForWallRun(ent, ucmd, qtrue) ? qtrue : overridAngles;
	PM_WallRunChain(ent, ucmd); // wall-to-wall jump: a new wall-run on the far wall
	overridAngles = PM_AdjustAnglesForKnockdown(ent, ucmd, qfalse) ? qtrue : overridAngles;

	return overridAngles;
}

static void BG_AddPushVecToUcmd(const gentity_t* self, usercmd_t* ucmd)
{
	vec3_t forward = {}, right = {}, moveDir = {};

	if (!self->client)
	{
		return;
	}
	const float pushSpeed = VectorLengthSquared(self->client->pushVec);
	if (!pushSpeed)
	{
		//not being pushed
		return;
	}

	AngleVectors(self->client->ps.viewangles, forward, right, nullptr);
	VectorScale(forward, ucmd->forwardmove / 127.0f * self->client->ps.speed, moveDir);
	VectorMA(moveDir, ucmd->rightmove / 127.0f * self->client->ps.speed, right, moveDir);
	//moveDir is now our intended move velocity

	VectorAdd(moveDir, self->client->pushVec, moveDir);
	self->client->ps.speed = VectorNormalize(moveDir);
	//moveDir is now our intended move velocity plus our push Vector

	const float fMove = 127.0 * DotProduct(forward, moveDir);
	const float rMove = 127.0 * DotProduct(right, moveDir);
	ucmd->forwardmove = floor(fMove); //If in the same dir , will be positive
	ucmd->rightmove = floor(rMove); //If in the same dir , will be positive

	if (self->client->pushVecTime < level.time)
	{
		VectorClear(self->client->pushVec);
	}
}

static void NPC_Accelerate(const gentity_t* ent, const qboolean fullWalkAcc, const qboolean fullRunAcc)
{
	if (!ent->client || !ent->NPC)
	{
		return;
	}

	if (!ent->NPC->stats.acceleration)
	{
		//No acceleration means just start and stop
		ent->NPC->currentSpeed = ent->NPC->desiredSpeed;
	}
	//FIXME:  in cinematics always accel/decel?
	else if (ent->NPC->desiredSpeed <= ent->NPC->stats.walkSpeed)
	{
		//Only accelerate if at walkSpeeds
		if (ent->NPC->desiredSpeed > ent->NPC->currentSpeed + ent->NPC->stats.acceleration)
		{
			//ent->client->ps.friction = 0;
			ent->NPC->currentSpeed += ent->NPC->stats.acceleration;
		}
		else if (ent->NPC->desiredSpeed > ent->NPC->currentSpeed)
		{
			//ent->client->ps.friction = 0;
			ent->NPC->currentSpeed = ent->NPC->desiredSpeed;
		}
		else if (fullWalkAcc && ent->NPC->desiredSpeed < ent->NPC->currentSpeed - ent->NPC->stats.acceleration)
		{
			//decelerate even when walking
			ent->NPC->currentSpeed -= ent->NPC->stats.acceleration;
		}
		else if (ent->NPC->desiredSpeed < ent->NPC->currentSpeed)
		{
			//stop on a dime
			ent->NPC->currentSpeed = ent->NPC->desiredSpeed;
		}
	}
	else //  if ( ent->NPC->desiredSpeed > ent->NPC->stats.walkSpeed )
	{
		//Only decelerate if at runSpeeds
		if (fullRunAcc && ent->NPC->desiredSpeed > ent->NPC->currentSpeed + ent->NPC->stats.acceleration)
		{
			//Accelerate to runspeed
			//ent->client->ps.friction = 0;
			ent->NPC->currentSpeed += ent->NPC->stats.acceleration;
		}
		else if (ent->NPC->desiredSpeed > ent->NPC->currentSpeed)
		{
			//accelerate instantly
			//ent->client->ps.friction = 0;
			ent->NPC->currentSpeed = ent->NPC->desiredSpeed;
		}
		else if (fullRunAcc && ent->NPC->desiredSpeed < ent->NPC->currentSpeed - ent->NPC->stats.acceleration)
		{
			ent->NPC->currentSpeed -= ent->NPC->stats.acceleration;
		}
		else if (ent->NPC->desiredSpeed < ent->NPC->currentSpeed)
		{
			ent->NPC->currentSpeed = ent->NPC->desiredSpeed;
		}
	}
}

/*
-------------------------
NPC_GetWalkSpeed
-------------------------
*/

static int NPC_GetWalkSpeed(const gentity_t* ent)
{
	int walk_speed = 0;

	if (ent->client == nullptr || ent->NPC == nullptr)
		return 0;

	switch (ent->client->playerTeam)
	{
	case TEAM_PLAYER: //To shutup compiler, will add entries later (this is stub code)
	default:
		walk_speed = ent->NPC->stats.walkSpeed;
		break;
	}

	return walk_speed;
}

/*
-------------------------
NPC_GetRunSpeed
-------------------------
*/
static int NPC_GetRunSpeed(const gentity_t* ent)
{
	int run_speed = 0;

	if (ent->client == nullptr || ent->NPC == nullptr)
		return 0;

	// team no longer indicates species/race.  Use NPC_class to adjust speed for specific npc types
	switch (ent->client->NPC_class)
	{
	case CLASS_PROBE: // droid cases here to shut-up compiler
	case CLASS_GONK:
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_MARK1:
	case CLASS_MARK2:
	case CLASS_PROTOCOL:
	case CLASS_ATST: // hmm, not really your average droid
	case CLASS_MOUSE:
	case CLASS_SEEKER:
	case CLASS_REMOTE:
		run_speed = ent->NPC->stats.runSpeed;
		break;

	default:
		run_speed = ent->NPC->stats.runSpeed;
		break;
	}

	return run_speed;
}

static void G_HeldByMonster(gentity_t* ent, usercmd_t** ucmd)
{
	if (ent && ent->activator && ent->activator->inuse && ent->activator->health > 0)
	{
		gentity_t* monster = ent->activator;
		//take the monster's waypoint as your own
		ent->waypoint = monster->waypoint;

		//update the actual origin of the victim
		mdxaBone_t boltMatrix = {};

		// Getting the bolt here
		int boltIndex = monster->gutBolt; //default to being held in his mouth
		if (monster->count == 1)
		{
			//being held in hand rather than the mouth, so use *that* bolt
			boltIndex = monster->handRBolt;
		}
		vec3_t monAngles = { 0 };
		monAngles[YAW] = monster->currentAngles[YAW]; //only use YAW when passing angles to G2
		gi.G2API_GetBoltMatrix(monster->ghoul2, monster->playerModel, boltIndex,
			&boltMatrix, monAngles, monster->currentOrigin, cg.time ? cg.time : level.time,
			nullptr, monster->s.modelScale);
		// Storing ent position, bolt position, and bolt axis
		gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, ent->client->ps.origin);
		gi.linkentity(ent);
		//lock view angles
		PM_AdjustAnglesForHeldByMonster(ent, monster, *ucmd);
		if (monster->client && monster->client->NPC_class == CLASS_WAMPA)
		{
			//can only hit attack button
			(*ucmd)->buttons &= ~((*ucmd)->buttons & ~BUTTON_ATTACK);
		}
	}
	else if (ent)
	{
		//doh, my captor died!
		ent->activator = nullptr;
		if (ent->client)
		{
			ent->client->ps.eFlags &= ~(EF_HELD_BY_WAMPA | EF_HELD_BY_RANCOR);
		}
	}
	// don't allow movement, weapon switching, and most kinds of button presses
	(*ucmd)->forwardmove = 0;
	(*ucmd)->rightmove = 0;
	(*ucmd)->upmove = 0;
}

// yes...   so stop skipping...
void G_StopCinematicSkip()
{
	gi.cvar_set("skippingCinematic", "0");
	gi.cvar_set("timescale", "1");
}

void G_StartCinematicSkip()
{
	if (cinematicSkipScript[0])
	{
		Quake3Game()->RunScript(&g_entities[0], cinematicSkipScript);

		cinematicSkipScript[0] = 0;
		gi.cvar_set("skippingCinematic", "1");
		gi.cvar_set("timescale", "100");
	}
	else
	{
		// no... so start skipping...
		gi.cvar_set("skippingCinematic", "1");
		gi.cvar_set("timescale", "100");
	}
}

extern qboolean PM_GunStanceStanding(const gentity_t* ent, const usercmd_t* cmd, int* gun_class); // bg_pmove.cpp

static void G_CheckClientIdleSabers(gentity_t* ent, const usercmd_t* ucmd)
{
	if (!ent || !ent->client || ent->health <= 0)
	{
		return;
	}

	if (ent && ent->client->ps.torsoAnim == BOTH_WIND)
	{
		return;
	}
	if (PM_GunStanceStanding(ent, ucmd, nullptr))
	{
		return; // a gun stance has its own idle clip (PM_GunStance) - Raven's rest poses are for the split
	}

	if (!ent->s.number && /*!cg.renderingThirdPerson ||*/ cg.zoomMode)
	{
		if (ent->client->idleTime < level.time)
		{
			ent->client->idleTime = level.time;
		}
		return;
	}
	// (2026-12-20) Choosing another weapon ends an idle gesture, like moving or pressing a button does. The gesture
	// holds the torso (SETANIM_FLAG_HOLD) and PM_WeaponLightsaber starts a weapon change only while torsoAnimTimer
	// is 0, so after standing still the mouse wheel and the weapon wheel did nothing until the gesture had played
	// out (measured: 2 to 5 seconds). Player only: an NPC's command weapon is not a choice.
	const bool wants_other_weapon = !ent->s.number && ucmd->weapon != ent->client->ps.weapon;

	if (!VectorCompare(vec3_origin, ent->client->ps.velocity)
		|| ucmd->buttons || ucmd->forwardmove || ucmd->rightmove || ucmd->upmove
		|| !PM_StandingAnim(ent->client->ps.legsAnim)
		|| ent->enemy
		|| wants_other_weapon
		|| ent->client->ps.legsAnimTimer
		|| ent->client->ps.torsoAnimTimer)
	{
		//FIXME: also check for turning?
		if (!VectorCompare(vec3_origin, ent->client->ps.velocity)
			|| ucmd->buttons || ucmd->forwardmove || ucmd->rightmove || ucmd->upmove
			|| ent->enemy
			|| wants_other_weapon)
		{
			//if in an idle, break out
			switch (ent->client->ps.legsAnim)
			{
			case BOTH_STAND1IDLE1_YODA:
			case BOTH_STAND1IDLE1_VADER:
			case BOTH_STAND1IDLE1_GALEN:
			case BOTH_STAND1IDLE1_JANGO:
			case BOTH_STAND1IDLE1_BDROID:
			case BOTH_STAND1IDLE1_CAL:
			case BOTH_STAND1IDLE1_GRIEV:
			case BOTH_STAND1IDLE1_PAL:
			case BOTH_STAND1IDLE1_MAUL:
			case BOTH_STAND9IDLE1_ANI:
			case BOTH_STAND9IDLE1_MD:
			case BOTH_STAND_SABER_ON_IDLE_DUELS:
			case BOTH_STAND_SABER_ON_IDLE_STAFF:
			case BOTH_STAND2IDLE1_ANI:
			case BOTH_STAND2IDLE1_VADER:
			case BOTH_STAND2IDLE1_GALEN:
			case BOTH_STAND2IDLE1_LUKE:
			case BOTH_STAND2IDLE1_GON:
			case BOTH_STAND2IDLE1_MACE:
			case BOTH_STAND2IDLE1_OBI:
			case BOTH_STAND2IDLE1_KOTOR:
			case BOTH_STAND2IDLE1_DF2:
			case BOTH_STAND2IDLE1_OBI3:
			case BOTH_STAND2IDLE1_REN:
			case BOTH_STAND2IDLE1_REY:
			case BOTH_STAND2IDLE1_PAL:
			case BOTH_STAND3IDLE1_BDROID:
			case BOTH_STAND3IDLE1_JANGO:
			case BOTH_STANDYODAIDLE_STICK:
			case BOTH_STANDYODAIDLE_STICK_YODA:
			case BOTH_STAND1IDLE1:
			case BOTH_STAND2IDLE1:
			case BOTH_SABERDESANN_STANCE_JKA_CAL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
			case BOTH_STAND2IDLE2:
			case BOTH_STAND3IDLE1:
			case BOTH_STAND5IDLE1:
			case BOTH_MENUIDLE1:
				ent->client->ps.legsAnimTimer = 0;
				break;
			default:;
			}
			switch (ent->client->ps.torsoAnim)
			{
			case BOTH_STAND1IDLE1_YODA:
			case BOTH_STAND1IDLE1_VADER:
			case BOTH_STAND1IDLE1_GALEN:
			case BOTH_STAND1IDLE1_JANGO:
			case BOTH_STAND1IDLE1_BDROID:
			case BOTH_STAND1IDLE1_CAL:
			case BOTH_STAND1IDLE1_GRIEV:
			case BOTH_STAND1IDLE1_PAL:
			case BOTH_STAND1IDLE1_MAUL:
			case BOTH_STAND9IDLE1_ANI:
			case BOTH_STAND9IDLE1_MD:
			case BOTH_STAND_SABER_ON_IDLE_DUELS:
			case BOTH_STAND_SABER_ON_IDLE_STAFF:
			case BOTH_STAND2IDLE1_ANI:
			case BOTH_STAND2IDLE1_VADER:
			case BOTH_STAND2IDLE1_GALEN:
			case BOTH_STAND2IDLE1_LUKE:
			case BOTH_STAND2IDLE1_GON:
			case BOTH_STAND2IDLE1_MACE:
			case BOTH_STAND2IDLE1_OBI:
			case BOTH_STAND2IDLE1_KOTOR:
			case BOTH_STAND2IDLE1_DF2:
			case BOTH_STAND2IDLE1_OBI3:
			case BOTH_STAND2IDLE1_REN:
			case BOTH_STAND2IDLE1_REY:
			case BOTH_STAND2IDLE1_PAL:
			case BOTH_STAND3IDLE1_BDROID:
			case BOTH_STAND3IDLE1_JANGO:
			case BOTH_STANDYODAIDLE_STICK:
			case BOTH_STANDYODAIDLE_STICK_YODA:
			case BOTH_STAND1IDLE1:
			case BOTH_STAND2IDLE1:
			case BOTH_SABERDESANN_STANCE_JKA_CAL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
			case BOTH_STAND2IDLE2:
			case BOTH_STAND3IDLE1:
			case BOTH_STAND5IDLE1:
			case BOTH_MENUIDLE1:
				ent->client->ps.torsoAnimTimer = 0;
				break;
			default:;
			}
		}
		//
		if (ent->client->idleTime < level.time)
		{
			ent->client->idleTime = level.time;
		}
	}
	else if (level.time - ent->client->idleTime > 2000)
	{
		//been idle for 5 seconds
		int idleAnim = -1;

		switch (ent->client->ps.legsAnim)
		{
		case BOTH_STAND1_BDROID:
		case BOTH_STAND1_REELO:
		case BOTH_STAND1:
		case BOTH_STAND6:
			idleAnim = BOTH_STAND1IDLE1;
			break;
		case BOTH_STAND2: //single-saber, medium style
			idleAnim = BOTH_STAND2IDLE2;
			break;
		case BOTH_SABERTAVION_STANCE_JKA_BEN:
		case BOTH_SABERTAVION_STANCE_JKA_YODA:
		case BOTH_SABERTAVION_STANCE_JKA_VADER:
		case BOTH_SABERTAVION_STANCE_JKA_MAUL:
		case BOTH_SABERTAVION_STANCE_JKA_MACE:
		case BOTH_SABERTAVION_STANCE_JKA_DF2:
		case BOTH_SABERTAVION_STANCE_JKA_OBI3:
		case BOTH_SABERTAVION_STANCE_JKA_REN:
		case BOTH_SABERDESANN_STANCE_JKA:
		case BOTH_SABERDESANN_STANCE_JKA_ANI:
		case BOTH_SABERDESANN_STANCE_JKA_DOOKU:
		case BOTH_SABERDESANN_STANCE_JKA_MACE:
		case BOTH_SABERDESANN_STANCE_JKA_DF2:
		case BOTH_SABERDESANN_STANCE_JKA_CAL:
		case BOTH_SABERFAST_STANCE_JKA:
		case BOTH_SABERFAST_STANCE_JKA_ANI:
		case BOTH_SABERFAST_STANCE_JKA_BEN:
		case BOTH_SABERFAST_STANCE_JKA_VADER:
		case BOTH_SABERFAST_STANCE_JKA_PAL:
		case BOTH_SABERFAST_STANCE_JKA_DOOKU:
		case BOTH_SABERFAST_STANCE_JKA_MAUL:
		case BOTH_SABERFAST_STANCE_JKA_LUKE:
		case BOTH_SABERFAST_STANCE_JKA_MACE:
		case BOTH_SABERFAST_STANCE_JKA_OBI:
		case BOTH_SABERFAST_STANCE_JKA_KOTOR:
		case BOTH_SABERFAST_STANCE_JKA_DF2:
		case BOTH_SABERFAST_STANCE_JKA_OBI3:
		case BOTH_SABERFAST_STANCE_JKA_REN:
		case BOTH_SABERFAST_STANCE_JKA_REY:
		case BOTH_SABERFAST_STANCE_JKA_CAL:
		case BOTH_SABERSLOW_STANCE_JKA:
		case BOTH_SABERSLOW_STANCE_JKA_ANI:
		case BOTH_SABERSLOW_STANCE_JKA_BEN:
		case BOTH_SABERSLOW_STANCE_JKA_VADER:
		case BOTH_SABERSLOW_STANCE_JKA_GALEN:
		case BOTH_SABERSLOW_STANCE_JKA_LUKE:
		case BOTH_SABERSLOW_STANCE_JKA_GON:
		case BOTH_SABERSLOW_STANCE_JKA_OBI:
		case BOTH_SABERSLOW_STANCE_JKA_KOTOR:
		case BOTH_SABERSLOW_STANCE_JKA_DF2:
		case BOTH_SABERSLOW_STANCE_JKA_OBI3:
		case BOTH_SABERSLOW_STANCE_JKA_REN:
		case BOTH_SABERSLOW_STANCE_JKA_REY:
		case BOTH_SABERSLOW_STANCE_JKA_PAL:
		case BOTH_SABERSLOW_STANCE_JKA_MAUL:
		case BOTH_SABERDUAL_STANCE_JKA:
		case BOTH_SABERDUAL_STANCE_JKA_GALEN:
		case BOTH_SABERDUAL_STANCE_JKA_MD:
		case BOTH_SABERDUAL_STANCE_JKA_KOTOR:
		case BOTH_SABERDUAL_STANCE_JKA_DF2:
		case BOTH_SABERDUAL_STANCE_JKA_CAL:
		case BOTH_SABERDUAL_STANCE_JKA_GRIEV:
		case BOTH_SABERDUAL_STANCE_JKA_PAL:
		case BOTH_SABERDUAL_STANCE_JKA_MAUL:
		case BOTH_STAND_SABER_ON_DUELS:
		case BOTH_SABERSTAFF_STANCE_JKA:
		case BOTH_SABERSTAFF_STANCE_JKA_MD:
		case BOTH_SABERSTAFF_STANCE_JKA_KOTOR:
		case BOTH_SABERSTAFF_STANCE_JKA_DF2:
		case BOTH_SABERSTAFF_STANCE_JKA_BDROID:
		case BOTH_SABERSTAFF_STANCE_JKA_CAL:
		case BOTH_SABERSTAFF_STANCE_JKA_MAUL:
		case BOTH_STAND_SABER_ON_STAFF:
		case BOTH_SABER_REY_STANCE_MD9:
		case BOTH_SABERDUAL_STANCE_GRIEVOUS_MD9:
		case BOTH_SABEREADY_STANCE_MD9:
		case BOTH_SABERYODA_STANCE_MD9:
		case BOTH_SABERFAST_STANCE: //single-saber, fast style
		case BOTH_SABERSLOW_STANCE: //single-saber, strong style
		case BOTH_SABERSTAFF_STANCE: //saber staff style
		case BOTH_SABERDUAL_STANCE: //dual saber style
		case BOTH_SABERDUAL_STANCE_GRIEVOUS: //dual saber style
		case BOTH_SABERTAVION_STANCE: //tavion saberstyle
		case BOTH_SABERDESANN_STANCE: //desann saber style
		case BOTH_SABERSTANCE_STANCE: //similar to stand2
		case BOTH_SABERYODA_STANCE: //YODA saber style
		case BOTH_SABERBACKHAND_STANCE: //BACKHAND saber style
		case BOTH_SABEROBI_STANCE: //obiwan
		case BOTH_SABEREADY_STANCE: //ready
		case BOTH_SABER_REY_STANCE: //rey
			idleAnim = Q_irand(BOTH_STAND2IDLE1, BOTH_STAND2IDLE2);
			break;
		case BOTH_STAND3:
		case BOTH_GUARD_IDLE1_BDROID: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
			idleAnim = BOTH_STAND3IDLE1;
			break;
		case BOTH_STAND5_REELO:
		case BOTH_STAND5_MD9:
		case BOTH_SABERSTAFF_STANCE_ALT_MD9:
		case BOTH_SABERSTAFF_STANCE_IDLE_MD9:
		case BOTH_STAND5:
		case BOTH_SABERSTANCE_STANCE_ALT: //alt idle
		case BOTH_SABERSTAFF_STANCE_IDLE: //saber staff style
		case BOTH_SABERSTAFF_STANCE_ALT: //alt staff
		case BOTH_SABERDUAL_STANCE_IDLE: //dual saber style
		case BOTH_SABERDUAL_STANCE_ALT: //alt dual
			idleAnim = BOTH_STAND5IDLE1;
			break;
		case BOTH_STAND1IDLE1_YODA:
		case BOTH_STAND1IDLE1_VADER:
		case BOTH_STAND1IDLE1_GALEN:
		case BOTH_STAND1IDLE1_JANGO:
		case BOTH_STAND1IDLE1_BDROID:
		case BOTH_STAND1IDLE1_CAL:
		case BOTH_STAND1IDLE1_GRIEV:
		case BOTH_STAND1IDLE1_PAL:
		case BOTH_STAND1IDLE1_MAUL:
		case BOTH_STAND9IDLE1_ANI:
		case BOTH_STAND9IDLE1_MD:
		case BOTH_STAND_SABER_ON_IDLE_DUELS:
		case BOTH_STAND_SABER_ON_IDLE_STAFF:
		case BOTH_STAND2IDLE1_ANI:
		case BOTH_STAND2IDLE1_VADER:
		case BOTH_STAND2IDLE1_GALEN:
		case BOTH_STAND2IDLE1_LUKE:
		case BOTH_STAND2IDLE1_GON:
		case BOTH_STAND2IDLE1_MACE:
		case BOTH_STAND2IDLE1_OBI:
		case BOTH_STAND2IDLE1_KOTOR:
		case BOTH_STAND2IDLE1_DF2:
		case BOTH_STAND2IDLE1_OBI3:
		case BOTH_STAND2IDLE1_REN:
		case BOTH_STAND2IDLE1_REY:
		case BOTH_STAND2IDLE1_PAL:
		case BOTH_STAND3IDLE1_BDROID:
		case BOTH_STAND3IDLE1_JANGO:
		case BOTH_STANDYODAIDLE_STICK:
		case BOTH_STANDYODAIDLE_STICK_YODA:
		case BOTH_MENUIDLE1:
			idleAnim = BOTH_MENUIDLE1;
			break;
		default:;
		}
		if (idleAnim != -1 && PM_HasAnimation(ent, idleAnim))
		{
			NPC_SetAnim(ent, SETANIM_BOTH, idleAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			//don't idle again after this anim for a while
			//ent->client->idleTime = level.time + PM_AnimLength(ent->client->clientInfo.animFileIndex, (animNumber_t)idleAnim) + Q_irand(0, 5000);
		}
	}
}

static qboolean GunisMelee(const gentity_t* ent)
{
	switch (ent->s.weapon)
	{
	case WP_MELEE:
	case WP_STUN_BATON:
		return qtrue;
	default:;
	}
	return qfalse;
}

static qboolean GunisShort(const gentity_t* ent)
{
	switch (ent->s.weapon)
	{
	case WP_BOT_LASER:
	case WP_BRYAR_PISTOL:
	case WP_SBD_PISTOL:
	case WP_JAWA:
	case WP_BLASTER_PISTOL:
		return qtrue;
	default:;
	}
	return qfalse;
}

static qboolean GunisLong(const gentity_t* ent)
{
	switch (ent->s.weapon)
	{
	case WP_NOGHRI_STICK:
	case WP_BLASTER:
	case WP_BOWCASTER:
	case WP_REPEATER:
	case WP_Z6_ROTARY_CANNON:
	case WP_DEMP2:
	case WP_FLECHETTE:
		return qtrue;
	default:;
	}
	return qfalse;
}

static qboolean GunisMassive(const gentity_t* ent)
{
	switch (ent->s.weapon)
	{
	case WP_DISRUPTOR:
	case WP_TUSKEN_RIFLE:
	case WP_CONCUSSION:
	case WP_ROCKET_LAUNCHER:
	case WP_Z6_ROTARY_CANNON:
		return qtrue;
	default:;
	}
	return qfalse;
}

static qboolean GunisBomb(const gentity_t* ent)
{
	switch (ent->s.weapon)
	{
	case WP_THERMAL:
	case WP_TRIP_MINE:
	case WP_DET_PACK:
		return qtrue;
	default:;
	}
	return qfalse;
}

extern void G_GunStanceReloadClip(gentity_t* ent); // bg_pmove.cpp
static void G_CheckClientIdleGuns(gentity_t* ent, const usercmd_t* ucmd)
{
	if (!ent || !ent->client || ent->health <= 0)
	{
		return;
	}

	if (ent && ent->client->ps.torsoAnim == BOTH_WIND)
	{
		return;
	}
	if (!ent->s.number && /*!cg.renderingThirdPerson ||*/ cg.zoomMode)
	{
		if (ent->client->idleTime < level.time)
		{
			ent->client->idleTime = level.time;
		}
		return;
	}
	if (!VectorCompare(vec3_origin, ent->client->ps.velocity)
		|| ucmd->buttons || ucmd->forwardmove || ucmd->rightmove || ucmd->upmove
		|| !PM_StandingAnim(ent->client->ps.legsAnim)
		|| ent->enemy
		|| ent->client->ps.legsAnimTimer
		|| ent->client->ps.torsoAnimTimer)
	{
		if (!VectorCompare(vec3_origin, ent->client->ps.velocity)
			|| ucmd->buttons || ucmd->forwardmove || ucmd->rightmove || ucmd->upmove
			|| ent->enemy)
		{
			//if in an idle, break out
			switch (ent->client->ps.legsAnim)
			{
			case BOTH_STAND1IDLE1_YODA:
			case BOTH_STAND1IDLE1_VADER:
			case BOTH_STAND1IDLE1_GALEN:
			case BOTH_STAND1IDLE1_JANGO:
			case BOTH_STAND1IDLE1_BDROID:
			case BOTH_STAND1IDLE1_CAL:
			case BOTH_STAND1IDLE1_GRIEV:
			case BOTH_STAND1IDLE1_PAL:
			case BOTH_STAND1IDLE1_MAUL:
			case BOTH_STAND2IDLE1_ANI:
			case BOTH_STAND2IDLE1_VADER:
			case BOTH_STAND2IDLE1_GALEN:
			case BOTH_STAND2IDLE1_LUKE:
			case BOTH_STAND2IDLE1_GON:
			case BOTH_STAND2IDLE1_MACE:
			case BOTH_STAND2IDLE1_OBI:
			case BOTH_STAND2IDLE1_KOTOR:
			case BOTH_STAND2IDLE1_DF2:
			case BOTH_STAND2IDLE1_OBI3:
			case BOTH_STAND2IDLE1_REN:
			case BOTH_STAND2IDLE1_REY:
			case BOTH_STAND2IDLE1_PAL:
			case BOTH_STAND3IDLE1_BDROID:
			case BOTH_STAND3IDLE1_JANGO:
			case BOTH_STAND9IDLE1_ANI:
			case BOTH_STAND9IDLE1_MD:
			case BOTH_STANDYODAIDLE_STICK:
			case BOTH_STANDYODAIDLE_STICK_YODA:
			case TORSO_WEAPONREST2:
			case TORSO_WEAPONREST2_JANGO:
			case TORSO_WEAPONREST2_CLO:
			case TORSO_WEAPONREST3:
			case TORSO_WEAPONREST3_BDROID:
			case TORSO_WEAPONREST4:
			case TORSO_WEAPONIDLE2_JANGO:
			case TORSO_WEAPONIDLE2_CLO:
			case TORSO_WEAPONIDLE2_REB:
			case BOTH_WEAPONREST2P:
			case TORSO_WEAPONIDLE2_MD9:
			case BOTH_STAND1IDLE1:
			case BOTH_STAND2IDLE1:
			case BOTH_SABERDESANN_STANCE_JKA_CAL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
			case BOTH_STAND2IDLE2:
			case BOTH_STAND3IDLE1:
			case BOTH_STAND5IDLE1:
			case BOTH_STAND9IDLE1:
			case BOTH_MENUIDLE1:
			case TORSO_WEAPONIDLE2:
			case TORSO_WEAPONIDLE3:
			case TORSO_WEAPONIDLE3_BDROID: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
			case TORSO_WEAPONIDLE4:
			case TORSO_WEAPONIDLE4_BDROID: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
				ent->client->ps.legsAnimTimer = 0;
				break;
			default:;
			}
			switch (ent->client->ps.torsoAnim)
			{
			case BOTH_STAND1IDLE1_YODA:
			case BOTH_STAND1IDLE1_VADER:
			case BOTH_STAND1IDLE1_GALEN:
			case BOTH_STAND1IDLE1_JANGO:
			case BOTH_STAND1IDLE1_BDROID:
			case BOTH_STAND1IDLE1_CAL:
			case BOTH_STAND1IDLE1_GRIEV:
			case BOTH_STAND1IDLE1_PAL:
			case BOTH_STAND1IDLE1_MAUL:
			case BOTH_STAND2IDLE1_ANI:
			case BOTH_STAND2IDLE1_VADER:
			case BOTH_STAND2IDLE1_GALEN:
			case BOTH_STAND2IDLE1_LUKE:
			case BOTH_STAND2IDLE1_GON:
			case BOTH_STAND2IDLE1_MACE:
			case BOTH_STAND2IDLE1_OBI:
			case BOTH_STAND2IDLE1_KOTOR:
			case BOTH_STAND2IDLE1_DF2:
			case BOTH_STAND2IDLE1_OBI3:
			case BOTH_STAND2IDLE1_REN:
			case BOTH_STAND2IDLE1_REY:
			case BOTH_STAND2IDLE1_PAL:
			case BOTH_STAND3IDLE1_BDROID:
			case BOTH_STAND3IDLE1_JANGO:
			case BOTH_STAND9IDLE1_ANI:
			case BOTH_STAND9IDLE1_MD:
			case BOTH_STANDYODAIDLE_STICK:
			case BOTH_STANDYODAIDLE_STICK_YODA:
			case TORSO_WEAPONREST2:
			case TORSO_WEAPONREST2_JANGO:
			case TORSO_WEAPONREST2_CLO:
			case TORSO_WEAPONREST3:
			case TORSO_WEAPONREST3_BDROID:
			case TORSO_WEAPONREST4:
			case TORSO_WEAPONIDLE2_JANGO:
			case TORSO_WEAPONIDLE2_CLO:
			case TORSO_WEAPONIDLE2_REB:
			case BOTH_WEAPONREST2P:
			case TORSO_WEAPONIDLE2_MD9:
			case BOTH_STAND1IDLE1:
			case BOTH_STAND2IDLE1:
			case BOTH_SABERDESANN_STANCE_JKA_CAL: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
			case BOTH_STAND2IDLE2:
			case BOTH_STAND3IDLE1:
			case BOTH_STAND5IDLE1:
			case BOTH_STAND9IDLE1:
			case BOTH_MENUIDLE1:
			case TORSO_WEAPONIDLE2:
			case TORSO_WEAPONIDLE3:
			case TORSO_WEAPONIDLE3_BDROID: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
			case TORSO_WEAPONIDLE4:
			case TORSO_WEAPONIDLE4_BDROID: // SJE 2026-12-03: model anim (game/bg_modelanims.h)
				ent->client->ps.torsoAnimTimer = 0;
				break;
			default:;
			}
		}
		//
		if (ent->client->idleTime < level.time)
		{
			ent->client->idleTime = level.time;
		}
	}
	else if (GunisMelee(ent) && level.time - ent->client->idleTime > 5000)
	{
		//been idle for 2 seconds

		constexpr int idleAnim = BOTH_STAND1IDLE1;

		if (PM_HasAnimation(ent, idleAnim))
		{
			NPC_SetAnim(ent, SETANIM_BOTH, idleAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
	}
	else if (GunisShort(ent) && level.time - ent->client->idleTime > 5000)
	{
		//been idle for 2 seconds

		constexpr int idleAnim = BOTH_STAND9IDLE1;

		if (PM_HasAnimation(ent, idleAnim))
		{
			NPC_SetAnim(ent, SETANIM_TORSO, idleAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
	}
	else if (GunisLong(ent) && level.time - ent->client->idleTime > 5000)
	{
		//been idle for 2 seconds

		constexpr int idleAnim = BOTH_STAND3IDLE1;

		if (PM_HasAnimation(ent, idleAnim))
		{
			NPC_SetAnim(ent, SETANIM_TORSO, idleAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
	}
	else if (GunisMassive(ent) && level.time - ent->client->idleTime > 5000)
	{
		//been idle for 2 seconds

		constexpr int idleAnim = BOTH_STAND3IDLE1;

		if (PM_HasAnimation(ent, idleAnim))
		{
			NPC_SetAnim(ent, SETANIM_TORSO, idleAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
	}
	else if (GunisBomb(ent) && level.time - ent->client->idleTime > 3000)
	{
		//been idle for 2 seconds

		constexpr int idleAnim = BOTH_STAND9IDLE1;

		if (PM_HasAnimation(ent, idleAnim))
		{
			NPC_SetAnim(ent, SETANIM_BOTH, idleAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
	}
	else
	{
		if (level.time - ent->client->idleTime > 5000)
		{
			//been idle for 2 seconds

			constexpr int idleAnim = BOTH_STAND1IDLE1;

			if (PM_HasAnimation(ent, idleAnim))
			{
				NPC_SetAnim(ent, SETANIM_BOTH, idleAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
		}
	}
}

static void G_CheckMovingLoopingSounds(gentity_t* ent, const usercmd_t* ucmd)
{
	if (ent->client)
	{
		if (ent->NPC && !VectorCompare(vec3_origin, ent->client->ps.moveDir) //moving using moveDir
			|| ucmd->forwardmove || ucmd->rightmove //moving using ucmds
			|| ucmd->upmove && FlyingCreature(ent) //flier using ucmds to move
			|| FlyingCreature(ent) && !VectorCompare(vec3_origin, ent->client->ps.velocity) && ent->health > 0)
			//flier using velocity to move
		{
			switch (ent->client->NPC_class)
			{
			case CLASS_R2D2:
				ent->s.loopSound = G_SoundIndex("sound/chars/r2d2/misc/r2_move_lp.wav");
				break;
			case CLASS_R5D2:
				ent->s.loopSound = G_SoundIndex("sound/chars/r2d2/misc/r2_move_lp2.wav");
				break;
			case CLASS_MARK2:
				ent->s.loopSound = G_SoundIndex("sound/chars/mark2/misc/mark2_move_lp");
				break;
			case CLASS_MOUSE:
				ent->s.loopSound = G_SoundIndex("sound/chars/mouse/misc/mouse_lp");
				break;
			case CLASS_PROBE:
				ent->s.loopSound = G_SoundIndex("sound/chars/probe/misc/probedroidloop");
				break;
			default:
				break;
			}
		}
		else
		{
			//not moving under your own control, stop loopSound
			if (ent->client->NPC_class == CLASS_R2D2 || ent->client->NPC_class == CLASS_R5D2
				|| ent->client->NPC_class == CLASS_MARK2 || ent->client->NPC_class == CLASS_MOUSE
				|| ent->client->NPC_class == CLASS_PROBE)
			{
				ent->s.loopSound = 0;
			}
		}
	}
}

/*
==============
CommandNPCtoAttack

This will mark an enemy. If our friend is an NPC, order them to attack.
==============
*/

static void CommandNPCtoAttack(gentity_t* caller, gentity_t* ourFriend)
{
	trace_t tr;
	vec3_t endTrace = {}, forward = {};
	vec3_t eyes = {};
	gentity_t* player = &g_entities[0];

	VectorCopy(caller->currentOrigin, eyes);
	eyes[2] += 20.0f;
	AngleVectors(caller->client->ps.viewangles, forward, nullptr, nullptr);
	VectorMA(eyes, 16384, forward, endTrace);
	gi.trace(&tr, eyes, vec3_origin, vec3_origin, endTrace, caller->s.number, MASK_SHOT, G2_NOCOLLIDE, 0);

	if (tr.fraction >= 1.0f)
	{// nothing was hit, so just target the point in space
		return;
	}

	if (tr.entityNum == ENTITYNUM_WORLD)
	{// we hit the world, so just target the point in space
		return;
	}

	gentity_t* tracedEnemy = &g_entities[tr.entityNum]; // The entity we are looking at

	if (tracedEnemy->s.eType != ET_PLAYER)
	{// we are not looking at a player, so just target the point in space
		return;
	}

	if (tracedEnemy->health <= 0)
	{// Player is dead, ignore
		return;
	}

	if (tracedEnemy->client->playerTeam == ourFriend->client->playerTeam)
	{// Player is on the same team, ignore
		return;
	}

	if (caller->s.number == 0)
	{// caller is the player, so we want to order our friend to attack the enemy we are looking at
		NPC_FollowerOrdered(ourFriend, tracedEnemy);
		G_SetEnemy(ourFriend, tracedEnemy);
	}

	NPC_SetAnim(player, SETANIM_TORSO, TORSO_HANDSIGNAL3, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	//BOTH_ATTACK_COMMAND

	if (Distance(ourFriend->currentOrigin, tracedEnemy->currentOrigin) >= 512)
	{// if the enemy is far away, use a long range callout
		G_AddEvent(caller, Q_irand(EV_CHASE1, EV_CHASE3), 0);
		NPC_SetAnim(ourFriend, SETANIM_TORSO, TORSO_HANDSIGNAL4, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		//BOTH_ORDER_RECIVED
	}
	else
	{
		// ally -> enemy direction against the ally's facing (was a dot product with the view angles,
		// so front/behind was close to random)
		vec3_t dir = {}, friend_fwd = {};
		VectorSubtract(tracedEnemy->currentOrigin, ourFriend->currentOrigin, dir);
		dir[2] = 0.0f;
		VectorNormalize(dir);
		const vec3_t friend_yaw = { 0.0f, ourFriend->currentAngles[YAW], 0.0f };
		AngleVectors(friend_yaw, friend_fwd, nullptr, nullptr);
		const vec_t angle = DotProduct(friend_fwd, dir); // 1 = straight ahead, -1 = behind
		if (angle >= 0.2f)
		{// enemy is in front of us, use a front callout
			G_AddEvent(caller, Q_irand(EV_ANGER1, EV_ANGER3), 0);
			NPC_SetAnim(ourFriend, SETANIM_TORSO, TORSO_HANDSIGNAL1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			//BOTH_ORDER_RECIVED
		}
		else
		{// enemy is behind us, use a back callout
			G_AddEvent(caller, Q_irand(EV_LOOK1, EV_LOOK2), 0);
			NPC_SetAnim(ourFriend, SETANIM_TORSO, TORSO_HANDSIGNAL2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			//BOTH_ORDER_RECIVED
		}
	}

	tracedEnemy->markTime = level.time + 5000;
	caller->calloutTime = level.time + 5000;
}

/*
==============
ClientAlterSpeed

This function is called ONLY from ClientThinkReal, and is responsible for setting client ps.speed
==============
*/
extern qboolean g_standard_humanoid(gentity_t* self);

static void ClientAlterSpeed(gentity_t* ent, usercmd_t* ucmd, const qboolean controlledByPlayer,
	float vehicleFrameTimeModifier)
{
	gclient_t* client = ent->client;
	if (!client)
	{
		return; // client is used unchecked below
	}
	const Vehicle_t* p_veh = nullptr;

	if (ent->client && ent->client->NPC_class == CLASS_VEHICLE)
	{
		p_veh = ent->m_pVehicle;
	}
	//don't allow movement during viewlocks.
	if (ent->client && ent->client->ps.userInt1)
	{
		client->ps.speed = 0;
	}

	// set speed
	// This may be wrong: If we're an npc and we are in a vehicle???
	if (ent->NPC != nullptr && ent->client && ent->s.m_iVehicleNum != 0)
	{
		//we don't actually scale the ucmd, we use actual speeds
		if (ent->NPC->combatMove == qfalse)
		{
			if (!(ucmd->buttons & BUTTON_USE))
			{
				//Not leaning
				const auto Flying = static_cast<qboolean>(ucmd->upmove && ent->client->moveType == MT_FLYSWIM);
				const auto Climbing = static_cast<qboolean>(ucmd->upmove && ent->watertype & CONTENTS_LADDER);

				client->ps.friction = 6;

				if (ucmd->forwardmove || ucmd->rightmove || Flying)
				{
					//In - Formation NPCs set thier desiredSpeed themselves
					if (ucmd->buttons & BUTTON_WALKING)
					{
						ent->NPC->desiredSpeed = NPC_GetWalkSpeed(ent);
					}
					else //running
					{
						ent->NPC->desiredSpeed = NPC_GetRunSpeed(ent);
					}

					if (ent->NPC->currentSpeed >= 80 && !controlledByPlayer)
					{
						//At higher speeds, need to slow down close to stuff
						//Slow down as you approach your goal
						if (ent->NPC->distToGoal < SLOWDOWN_DIST && !(ent->NPC->aiFlags & NPCAI_NO_SLOWDOWN)) //128
						{
							if (ent->NPC->desiredSpeed > MIN_NPC_SPEED)
							{
								const float slowdownSpeed = static_cast<float>(ent->NPC->desiredSpeed) * ent->NPC->
									distToGoal / SLOWDOWN_DIST;

								ent->NPC->desiredSpeed = ceil(slowdownSpeed);
								if (ent->NPC->desiredSpeed < MIN_NPC_SPEED)
								{
									//don't slow down too much
									ent->NPC->desiredSpeed = MIN_NPC_SPEED;
								}
							}
						}
					}
				}
				else if (Climbing)
				{
					ent->NPC->desiredSpeed = ent->NPC->stats.walkSpeed;
				}
				else
				{
					//We want to stop
					ent->NPC->desiredSpeed = 0;
				}

				NPC_Accelerate(ent, qfalse, qfalse);

				if (ent->NPC->currentSpeed <= 24 && ent->NPC->desiredSpeed < ent->NPC->currentSpeed)
				{
					//No-one walks this slow
					client->ps.speed = ent->NPC->currentSpeed = 0; //Full stop
					ucmd->forwardmove = 0;
					ucmd->rightmove = 0;
				}
				else
				{
					if (ent->NPC->currentSpeed <= ent->NPC->stats.walkSpeed)
					{
						//Play the walkanim
						ucmd->buttons |= BUTTON_WALKING;
					}
					else
					{
						ucmd->buttons &= ~(BUTTON_WALKING);
					}

					if (ent->NPC->currentSpeed > 0)
					{
						//We should be moving
						if (Climbing || Flying)
						{
							if (!ucmd->upmove)
							{
								//We need to force them to take a couple more steps until stopped
								ucmd->upmove = ent->NPC->last_ucmd.upmove; //was last_upmove;
							}
						}
						else if (!ucmd->forwardmove && !ucmd->rightmove)
						{
							//We need to force them to take a couple more steps until stopped
							ucmd->forwardmove = ent->NPC->last_ucmd.forwardmove; //was last_forwardmove;
							ucmd->rightmove = ent->NPC->last_ucmd.rightmove; //was last_rightmove;
						}
					}

					client->ps.speed = ent->NPC->currentSpeed;
					if (player && player->client && player->client->ps.viewEntity == ent->s.number)
					{
					}
					else
					{
						//Slow down on turns - don't orbit!!!
						float turndelta = 0.0f;
						// if the NPC is locked into a Yaw, we want to check the lockedDesiredYaw...otherwise the NPC can't walk backwards, because it always thinks it trying to turn according to desiredYaw
						if (client->renderInfo.renderFlags & RF_LOCKEDANGLE)
							// yeah I know the RF_ flag is a pretty ugly hack...
						{
							turndelta = (180 - fabs(AngleDelta(ent->currentAngles[YAW], ent->NPC->lockedDesiredYaw))) /
								180;
						}
						else
						{
							turndelta = (180 - fabs(AngleDelta(ent->currentAngles[YAW], ent->NPC->desiredYaw))) / 180;
						}

						if (turndelta < 0.75f)
						{
							client->ps.speed = 0;
						}
						else if (ent->NPC->distToGoal < 100 && turndelta < 1.0)
						{
							//Turn is greater than 45 degrees or closer than 100 to goal
							client->ps.speed = floor(static_cast<float>(client->ps.speed) * turndelta);
						}
					}
				}
			}
		}
		else
		{
			ent->NPC->desiredSpeed = ucmd->buttons & BUTTON_WALKING ? NPC_GetWalkSpeed(ent) : NPC_GetRunSpeed(ent);

			client->ps.speed = ent->NPC->desiredSpeed;
		}
	}
	else
	{
		//Client sets ucmds and such for speed alterations
		client->ps.speed = g_speed->value;

		float sprintMul = 1.0f;

		// ----------------------------------------------------------------------
		// Safety: ensure ent->client is valid before accessing playerState
		// ----------------------------------------------------------------------
		if (ent == nullptr || ent->client == nullptr)
		{
			// Non-player entity → skip movement speed logic
			return;
		}

		// ----------------------------------------------------------------------
		// Slow movement when holding another client
		// ----------------------------------------------------------------------
		if (client->ps.heldClient >= 0 && client->ps.heldClient < ENTITYNUM_WORLD)
		{
			client->ps.speed *= 0.3f;
		}

		// ----------------------------------------------------------------------
		// Low-health movement penalties
		// ----------------------------------------------------------------------
		else if ((client->ps.stats[STAT_HEALTH] <= 25 && client->ps.stats[STAT_MAX_HEALTH] >= 100) ||
			(client->ps.stats[STAT_HEALTH] <= (client->ps.stats[STAT_MAX_HEALTH] / 3) &&
				client->ps.stats[STAT_MAX_HEALTH] < 100))
		{
			client->ps.speed *= 0.85f;
		}
		else if ((client->ps.stats[STAT_HEALTH] <= 40 && client->ps.stats[STAT_MAX_HEALTH] >= 100) ||
			(client->ps.stats[STAT_HEALTH] <= (client->ps.stats[STAT_MAX_HEALTH] / 2) &&
				client->ps.stats[STAT_MAX_HEALTH] < 100))
		{
			client->ps.speed *= 0.90f;
		}

		// ----------------------------------------------------------------------
		// Sprint animation speed boosts
		// ----------------------------------------------------------------------
		else if (!(ent->client->ps.communicatingflags & (1 << CF_DASHING)) &&
			(BG_SaberSprintAnim(ent->client->ps.legsAnim) == qtrue ||
				BG_SprintAnim(ent->client->ps.legsAnim) == qtrue ||
				BG_WeaponSprintAnim(ent->client->ps.legsAnim) == qtrue))
		{
			if ((ent->client->ps.PlayerEffectFlags & (1 << PEF_SPRINTING)) != 0)
			{
				if ((ent->s.number < MAX_CLIENTS) || (G_ControlledByPlayer(ent) == qtrue))
				{
					if (client->NPC_class == CLASS_VADER) sprintMul *= 1.15f;
					else if (client->NPC_class != CLASS_YODA && ent->playerModel >= 0 && ent->ghoul2.size() > ent->playerModel
						&& BG_ModelSprintScale(ent->ghoul2[ent->playerModel].mFileName) > 0.0f)
					{
						sprintMul *= BG_ModelSprintScale(ent->ghoul2[ent->playerModel].mFileName); // SJE 2026-12-03: Vader / Yoda models (MD9)
					}
					else if (client->NPC_class == CLASS_PROTOCOL) sprintMul *= 1.10f;
					else if (client->NPC_class == CLASS_GONK) sprintMul *= 1.10f;
					else if (client->NPC_class == CLASS_YODA) sprintMul *= 1.65f;
					else sprintMul *= 1.60f;
				}
			}

			if ((ent->client->ps.PlayerEffectFlags & (1 << PEF_WEAPONSPRINTING)) != 0)
			{
				if ((ent->s.number < MAX_CLIENTS) || (G_ControlledByPlayer(ent) == qtrue))
				{
					if (client->NPC_class == CLASS_VADER) sprintMul *= 1.10f;
					else if (client->NPC_class == CLASS_PROTOCOL) sprintMul *= 1.10f;
					else if (client->NPC_class == CLASS_GONK) sprintMul *= 1.10f;
					else if (client->NPC_class == CLASS_YODA) sprintMul *= 1.60f;
					else sprintMul *= 1.50f;
				}
			}

			client->ps.speed *= sprintMul;
		}

		// ----------------------------------------------------------------------
		// Slow-move weapons when NOT sprinting
		// ----------------------------------------------------------------------
		else if ((client->ps.weapon == WP_BRYAR_PISTOL ||
			client->ps.weapon == WP_THERMAL ||
			client->ps.weapon == WP_DET_PACK ||
			client->ps.weapon == WP_TRIP_MINE) &&
			((ent->client->ps.PlayerEffectFlags & (1 << PEF_SPRINTING)) == 0) &&
			((ent->client->ps.PlayerEffectFlags & (1 << PEF_WEAPONSPRINTING)) == 0))
		{
			client->ps.speed *= 0.85f;
		}

		// ----------------------------------------------------------------------
		// Saber backwards attack speed reduction
		// ----------------------------------------------------------------------
		else if (PM_SaberInAttack(client->ps.saberMove) == qtrue && ucmd->forwardmove < 0)
		{
			switch (client->ps.saberAnimLevel)
			{
			case SS_TAVION:
			case SS_FAST:
			case SS_BLASTER: // SS_BLASTER (2026-10-14)
				client->ps.speed *= 0.85f;
				break;
			case SS_MEDIUM:
			case SS_DUAL:
			case SS_STAFF:
				client->ps.speed *= 0.70f;
				break;
			case SS_DESANN:
			case SS_STRONG:
				client->ps.speed *= 0.55f;
				break;
			default:;
			}

			if (g_saberMoveSpeed->value != 1.0f)
			{
				client->ps.speed *= g_saberMoveSpeed->value;
			}
		}

		// ----------------------------------------------------------------------
		// Leaping saber anim — no speed mod
		// ----------------------------------------------------------------------
		else if (PM_LeapingSaberAnim(client->ps.legsAnim) == qtrue)
		{
			// no speed change
		}

		// ----------------------------------------------------------------------
		// Spinning saber anim
		// ----------------------------------------------------------------------
		else if (PM_SpinningSaberAnim(client->ps.legsAnim) == qtrue)
		{
			client->ps.speed *= 0.5f;

			if (g_saberMoveSpeed->value != 1.0f)
			{
				client->ps.speed *= g_saberMoveSpeed->value;
			}
		}

		// ----------------------------------------------------------------------
		// Saber attack while running
		// ----------------------------------------------------------------------
		else if (client->ps.weapon == WP_SABER && (ucmd->buttons & BUTTON_ATTACK))
		{
			switch (client->ps.saberAnimLevel)
			{
			case SS_TAVION:
			case SS_FAST:
				client->ps.speed *= 0.80f;
				break;
			case SS_MEDIUM:
			case SS_DUAL:
			case SS_STAFF:
			case SS_BLASTER: // SS_BLASTER (2026-10-14)
				client->ps.speed *= 0.85f;
				break;
			case SS_DESANN:
			case SS_STRONG:
				client->ps.speed *= 0.70f;
				break;
			default:;
			}

			if (g_saberMoveSpeed->value != 1.0f)
			{
				client->ps.speed *= g_saberMoveSpeed->value;
			}
		}
		else if (client->ps.weapon == WP_SABER &&
			client->ps.saberAnimLevel == FORCE_LEVEL_3 &&
			PM_SaberInTransition(client->ps.saberMove) == qtrue)
		{
			if (ucmd->forwardmove < 0)
			{
				client->ps.speed *= 0.4f;
			}
			else
			{
				client->ps.speed *= 0.6f;
			}
		}
	}

	// ATST / Droideka start/stop ramp-up hack
	if ((client->NPC_class == CLASS_ATST || client->NPC_class == CLASS_DROIDEKA) &&
		(client->ps.legsAnim == BOTH_RUN1START ||
			client->ps.legsAnim == BOTH_RUN1STOP))
	{
		if (client->ps.legsAnimTimer > 100)
		{
			client->ps.speed = 0;
		}
	}

	//Apply forced movement
	if (client->forced_forwardmove)
	{
		ucmd->forwardmove = client->forced_forwardmove;
		if (!client->ps.speed)
		{
			if (ent->NPC != nullptr)
			{
				client->ps.speed = ent->NPC->stats.runSpeed;
			}
			else
			{
				client->ps.speed = g_speed->value; //default is 320
			}
		}
	}

	if (client->forced_rightmove)
	{
		ucmd->rightmove = client->forced_rightmove;
		if (!client->ps.speed)
		{
			if (ent->NPC != nullptr)
			{
				client->ps.speed = ent->NPC->stats.runSpeed;
			}
			else
			{
				client->ps.speed = g_speed->value; //default is 320
			}
		}
	}

	if (!p_veh)
	{
		if (ucmd->forwardmove < 0 && !(ucmd->buttons & BUTTON_WALKING) && client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			//running backwards is slower than running forwards
			client->ps.speed *= 0.75f;
		}

		if (ucmd->forwardmove < 0 && ucmd->buttons & BUTTON_WALKING && client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			//walking backwards also makes a player move a little slower
			if ((client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0)
			{
				client->ps.speed *= 0.75f + 0.2f;
			}
			else
			{
				client->ps.speed *= 0.70f;
			}
		}

		if (!ucmd->forwardmove
			&& ucmd->rightmove
			&& !(ucmd->buttons & BUTTON_WALKING)
			&& client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			//pure strafe running is slower.
			client->ps.speed *= 0.75f;
		}

		if (client->ps.forceRageRecoveryTime > level.time)
		{
			client->ps.speed *= 0.75f;
		}

		if (client->ps.weapon == WP_SABER)
		{
			if (client->ps.saber[0].moveSpeedScale != 1.0f)
			{
				client->ps.speed *= client->ps.saber[0].moveSpeedScale;
			}
			if (client->ps.dualSabers
				&& client->ps.saber[1].moveSpeedScale != 1.0f)
			{
				client->ps.speed *= client->ps.saber[1].moveSpeedScale;
			}
		}
	}
}

extern qboolean ForceDrain2(gentity_t* ent);
extern void ForceGripAdvanced(gentity_t* ent);
extern void ForceGripBasic(gentity_t* ent);
extern void ForceLightning(gentity_t* ent);
extern void ForceProtect(gentity_t* ent);
extern void ForceRage(gentity_t* ent);
extern void ForceSeeing(gentity_t* ent);
extern void ForceTelepathy(gentity_t* ent);
extern void ForceAbsorb(gentity_t* ent);
extern void ForceHeal(gentity_t* ent);
extern void ForceStasis(gentity_t* ent);
extern void ForceDarkStasis(gentity_t* ent);
extern void ForceProjection(gentity_t* self);
extern qboolean G_IsForceProjection(const gentity_t* ent);
extern void G_ForceProjectionThink(gentity_t* ent);
extern void ForceDestruction(gentity_t* ent);
extern void ForceRepulse(gentity_t* ent);
extern void ForceGrasp(gentity_t* ent);
extern void ForceLightningStrike(gentity_t* ent);
extern void ForceFear(gentity_t* ent);
extern void ForceDeadlySight(gentity_t* ent);
extern void ForceBlast(gentity_t* self);
extern void ForceInsanity(gentity_t* ent);
extern void ForceBlinding(gentity_t* ent);

static void ProcessGenericCmd(gentity_t* ent, const byte cmd)
{
	switch (cmd)
	{
	default:
		break;
	case GENCMD_FORCE_HEAL:
		ForceHeal(ent);
		break;
	case GENCMD_FORCE_SPEED:
		ForceSpeed(ent);
		break;
	case GENCMD_FORCE_THROW:
		ForceThrow(ent, qfalse);
		break;
	case GENCMD_FORCE_PULL:
		ForceThrow(ent, qtrue);
		break;
	case GENCMD_FORCE_DISTRACT:
		ForceTelepathy(ent);
		break;
	case GENCMD_FORCE_GRIP:
		if (ent->client->ps.forcePower < 90)
		{
			ForceGripBasic(ent);
		}
		else
		{
			ForceGripAdvanced(ent);
		}
		break;
	case GENCMD_FORCE_LIGHTNING:
		ForceLightning(ent);
		break;
	case GENCMD_FORCE_RAGE:
		ForceRage(ent);
		break;
	case GENCMD_FORCE_PROTECT:
		ForceProtect(ent);
		break;
	case GENCMD_FORCE_ABSORB:
		ForceAbsorb(ent);
		break;
	case GENCMD_FORCE_DRAIN:
		ForceDrain2(ent);
		break;
	case GENCMD_FORCE_SEEING:
		ForceSeeing(ent);
		break;
	case GENCMD_FORCE_STASIS:
		ForceStasis(ent);
		break;
	case GENCMD_FORCE_DESTRUCTION:
		ForceDestruction(ent);
		break;
	case GENCMD_FORCE_GRASP:
		ForceGrasp(ent);
		break;
	case GENCMD_FORCE_REPULSE:
		ForceRepulse(ent);
		ent->client->ps.powerups[PW_INVINCIBLE] = level.time + ent->client->ps.torsoAnimTimer + 2000;
		break;
	case GENCMD_FORCE_LIGHTNING_STRIKE:
		ForceLightningStrike(ent);
		break;
	case GENCMD_FORCE_FEAR:
		ForceFear(ent);
		break;
	case GENCMD_FORCE_DEADLYSIGHT:
		ForceDeadlySight(ent);
		break;
	case GENCMD_FORCE_DARK_STASIS:
		ForceDarkStasis(ent);
		break;
	case GENCMD_FORCE_PROJECTION:
		ForceProjection(ent);
		break;
	case GENCMD_FORCE_BLAST:
		ForceBlast(ent);
		break;
	case GENCMD_FORCE_INSANITY:
		ForceInsanity(ent);
		break;
	case GENCMD_FORCE_BLINDING:
		ForceBlinding(ent);
		break;
	}
}

/*
==============
ClientThink

This will be called once for each client frame, which will
usually be a couple times for each server frame on fast clients.

==============
*/static void CG_DamagedBreathPuffs(const gentity_t* ent)
{
	// ---------------------------------------------------------
	// Safety: ent must be valid before any dereference
	// ---------------------------------------------------------
	if (ent == nullptr || ent->client == nullptr)
	{
		Com_Printf("CG_DamagedBreathPuffs: NULL ent or ent->client\n");
		return;
	}

	gclient_t* client = ent->client;

	// ---------------------------------------------------------
	// Early outs: dead or breathing cooldown
	// ---------------------------------------------------------
	if (ent->health < 1 || client->VaderBreathTime > cg.time)
	{
		return;
	}

	// No breathing sounds during cinematics
	if (in_camera == qtrue)
	{
		return;
	}

	// ---------------------------------------------------------
	// Helper lambdas for clarity (no behaviour change)
	// ---------------------------------------------------------
	auto IsNPCType = [&](const char* name) -> qboolean
		{
			if (ent->NPC_type == nullptr)
			{
				return qfalse;
			}
			return (Q_stricmp(name, ent->NPC_type) == 0) ? qtrue : qfalse;
		};

	auto PlayBreath = [&](qboolean damaged)
		{
			if (damaged == qtrue)
			{
				G_SoundOnEnt(ent, CHAN_VOICE, "sound/chars/darthvader/misc/breathingdamaged.mp3");
			}
			else
			{
				G_SoundOnEnt(ent, CHAN_VOICE, "sound/chars/darthvader/misc/breathing.mp3");
			}
		};

	const qboolean damaged = (ent->health > 50) ? qfalse : qtrue;

	// ---------------------------------------------------------
	// DESANN
	// ---------------------------------------------------------
	if (client->NPC_class == CLASS_DESANN)
	{
		if (damaged == qtrue)
		{
			PlayBreath(qtrue);
		}
	}

	// ---------------------------------------------------------
	// GALAK MECH
	// ---------------------------------------------------------
	else if (client->NPC_class == CLASS_GALAKMECH ||
		IsNPCType("Galak_Mech") == qtrue)
	{
		PlayBreath(damaged);
	}

	// ---------------------------------------------------------
	// VADER CLASS
	// ---------------------------------------------------------
	else if (client->NPC_class == CLASS_VADER)
	{
		if (IsNPCType("md_vader_ep3") == qtrue ||
			IsNPCType("md_vader_anh") == qtrue ||
			IsNPCType("md_vad_tfu") == qtrue ||
			IsNPCType("md_vad_vr") == qtrue ||
			IsNPCType("md_vader") == qtrue)
		{
			PlayBreath(damaged);
		}
		else if (IsNPCType("md_vader_bw") == qtrue ||
			IsNPCType("md_vad2_tfu") == qtrue)
		{
			PlayBreath(qtrue);
		}
		else
		{
			PlayBreath(damaged);
		}
	}

	// ---------------------------------------------------------
	// NON‑VADER NPCs USING VADER MODELS
	// ---------------------------------------------------------
	else if (IsNPCType("md_vader_ep3") == qtrue ||
		IsNPCType("md_vader_anh") == qtrue ||
		IsNPCType("md_vad_tfu") == qtrue ||
		IsNPCType("md_vad_vr") == qtrue ||
		IsNPCType("md_vader") == qtrue)
	{
		PlayBreath(damaged);
	}
	else if (IsNPCType("md_vader_bw") == qtrue ||
		IsNPCType("md_vad2_tfu") == qtrue)
	{
		PlayBreath(damaged);
	}

	// ---------------------------------------------------------
	// BREATHING COOLDOWN LOGIC
	// ---------------------------------------------------------
	if (gi.VoiceVolume[ent->s.number] > 0)
	{
		client->VaderBreathTime = cg.time + 2000; // 2 seconds
	}
	else if (PM_SaberInAttack(client->ps.saberMove) == qtrue ||
		PM_RunningAnim(client->ps.legsAnim) == qtrue)
	{
		client->VaderBreathTime = cg.time + 3000; // 3 seconds
	}
	else
	{
		client->VaderBreathTime = cg.time + 6000; // 6 seconds
	}
}

extern int G_FindLocalInterestPoint(gentity_t* self);
extern float G_CanJumpToEnemyVeh(Vehicle_t* p_veh, const usercmd_t* pUmcd);

// ============================================================================
// G_RemoveGunnerAimFlagEnt
//
// Server-side version of gunner aim flag removal.
// Called from g_active.c when reloading or other actions should stop aiming.
// ============================================================================
static void G_RemoveGunnerAimFlagEnt(gentity_t* ent, qboolean removeFlag)
{
	// ----------------------------------------------------------------------
	// Safety: validate ent and ent->client
	// ----------------------------------------------------------------------
	if (ent == NULL || ent->client == NULL)
	{
		Com_Printf("PM_RemoveGunnerAimFlagENT ERROR: ent or ent->client is NULL\n");
		return;
	}

	// ----------------------------------------------------------------------
	// Only remove aiming flag when explicitly requested
	// ----------------------------------------------------------------------
	if (removeFlag == qtrue)
	{
		// Check if aiming flag is active
		if ((ent->client->ps.communicatingflags & (1u << CF_AIMINGGUN)) != 0)
		{
			// Clear aiming gun flag
			ent->client->ps.communicatingflags &= ~(1u << CF_AIMINGGUN);

			// Mirror server-side aiming state
			ent->client->IsAiming = qfalse;
		}
	}
}

//// reload ////

static int ReloadTime(const gentity_t* ent)
{
	if (ent->client->ps.weapon == WP_FLECHETTE)
	{
		return 1000;
	}
	if (ent->client->ps.weapon == WP_ROCKET_LAUNCHER)
	{
		return 3000;
	}
	return 300;
}

static int PainTime(const gentity_t* ent)
{
	if (ent->client->ps.weapon == WP_FLECHETTE)
	{
		return 250;
	}
	if (ent->client->ps.weapon == WP_ROCKET_LAUNCHER)
	{
		return 500;
	}
	return 150;
}

int fire_deley_time()
{
	return 500;
}

qboolean IsHoldingReloadableGun(const gentity_t* ent)
{
	switch (ent->s.weapon)
	{
	case WP_BLASTER_PISTOL:
	case WP_BLASTER:
	case WP_DISRUPTOR:
	case WP_BOWCASTER:
	case WP_REPEATER:
	case WP_Z6_ROTARY_CANNON:
	case WP_DEMP2:
	case WP_FLECHETTE:
	case WP_ROCKET_LAUNCHER:
	case WP_CONCUSSION:
	case WP_BRYAR_PISTOL:
		return qtrue;
	default:;
	}
	return qfalse;
}

static int ClipSize(const int ammo, gentity_t* ent)
{
	switch (ammo)
	{
	case AMMO_BLASTER:
		return 20;
	case AMMO_POWERCELL:
		return 30;
	case AMMO_METAL_BOLTS:
		return 50;
	case AMMO_ROCKETS:
		return 2;
	default:;
	}
	return -1;
}

static int MagazineSize(const int ammo, gentity_t* ent)
{
	if (ammo == AMMO_METAL_BOLTS && ent->s.weapon == WP_Z6_ROTARY_CANNON)
	{
		return 150; // the minigun's belt (MovieDuels)
	}
	switch (ammo)
	{
	case AMMO_BLASTER:
		return 75;
	case AMMO_POWERCELL:
		return 75;
	case AMMO_METAL_BOLTS:
		return 100;
	case AMMO_ROCKETS:
		return 3;
	default:;
	}
	return -1;
}

void WP_ReloadGun(gentity_t* ent)
{
	if (ent->reloadCooldown > level.time)
	{
		return;
	}

	if (ent->client->ps.weaponTime > 0 && ent->client->ps.weaponstate != WEAPON_READY)
	{
		// Weapon is busy, cannot reload at this moment
		return;
	}
	if (ent->client->ps.weaponstate == WEAPON_CHARGING)
	{
		return;
	}

	if (ent->client->ps.communicatingflags & (1u << CF_AIMINGGUN))
	{
		G_RemoveGunnerAimFlagEnt(ent, qtrue);
	}

	if (IsHoldingReloadableGun(ent))
	{
		if (ent->client->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_TWELVE)
		{
			if (ent->s.weapon == WP_DROIDEKA)
			{
				NPC_SetAnim(ent, SETANIM_TORSO, BOTH_RELOAD_DEKA, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			else
			{
				NPC_SetAnim(ent, SETANIM_TORSO, BOTH_RELOADFAIL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			G_SoundOnEnt(ent, CHAN_WEAPON, "sound/weapons/reloadfail.mp3");
			G_SoundOnEnt(ent, CHAN_VOICE_ATTEN, "*pain25.wav");
			G_Damage(ent, nullptr, nullptr, nullptr, ent->currentOrigin, 2, DAMAGE_NO_ARMOR, MOD_LAVA);
			ent->reloadTime = level.time + PainTime(ent);
		}
		else
		{
			if (ent->s.weapon == WP_BLASTER_PISTOL || ent->s.weapon == WP_BLASTER || ent->s.weapon == WP_BRYAR_PISTOL)
			{
				if (ent->client->ps.ammo[AMMO_BLASTER] < ClipSize(AMMO_BLASTER, ent))
				{
					ent->client->ps.ammo[AMMO_BLASTER] += MagazineSize(AMMO_BLASTER, ent);
					NPC_SetAnim(ent, SETANIM_TORSO, BOTH_RELOAD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					G_SoundOnEnt(ent, CHAN_WEAPON, "sound/weapons/reload.mp3");
					ent->reloadTime = level.time + ReloadTime(ent);
				}
				else
				{
					NPC_SetAnim(ent, SETANIM_TORSO, BOTH_RECHARGE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					G_SoundOnEnt(ent, CHAN_WEAPON, "sound/weapons/recharge.mp3");
				}
			}
			else if (ent->s.weapon == WP_DROIDEKA)
			{
				NPC_SetAnim(ent, SETANIM_TORSO, BOTH_RELOAD_DEKA, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			else if (ent->s.weapon == WP_DISRUPTOR || ent->s.weapon == WP_BOWCASTER || ent->s.weapon == WP_DEMP2)
			{
				if (ent->client->ps.ammo[AMMO_POWERCELL] < ClipSize(AMMO_POWERCELL, ent))
				{
					ent->client->ps.ammo[AMMO_POWERCELL] += MagazineSize(AMMO_POWERCELL, ent);
					NPC_SetAnim(ent, SETANIM_TORSO, BOTH_RELOAD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					G_SoundOnEnt(ent, CHAN_WEAPON, "sound/weapons/reload.mp3");
					ent->reloadTime = level.time + ReloadTime(ent);
				}
				else
				{
					NPC_SetAnim(ent, SETANIM_TORSO, BOTH_RECHARGE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					G_SoundOnEnt(ent, CHAN_WEAPON, "sound/weapons/recharge.mp3");
				}
			}
			else if (ent->s.weapon == WP_REPEATER || ent->s.weapon == WP_Z6_ROTARY_CANNON || ent->s.weapon == WP_FLECHETTE || ent->s.weapon == WP_CONCUSSION)
			{
				if (ent->client->ps.ammo[AMMO_METAL_BOLTS] < ClipSize(AMMO_METAL_BOLTS, ent))
				{
					ent->client->ps.ammo[AMMO_METAL_BOLTS] += MagazineSize(AMMO_METAL_BOLTS, ent);
					NPC_SetAnim(ent, SETANIM_TORSO, BOTH_RELOAD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					G_SoundOnEnt(ent, CHAN_WEAPON, "sound/weapons/reload.mp3");
					ent->reloadTime = level.time + ReloadTime(ent);
				}
				else
				{
					NPC_SetAnim(ent, SETANIM_TORSO, BOTH_RECHARGE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					G_SoundOnEnt(ent, CHAN_WEAPON, "sound/weapons/recharge.mp3");
				}
			}
			else if (ent->s.weapon == WP_ROCKET_LAUNCHER)
			{
				if (ent->client->ps.ammo[AMMO_ROCKETS] < ClipSize(AMMO_ROCKETS, ent))
				{
					ent->client->ps.ammo[AMMO_ROCKETS] += MagazineSize(AMMO_ROCKETS, ent);
					NPC_SetAnim(ent, SETANIM_TORSO, BOTH_RELOAD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					G_SoundOnEnt(ent, CHAN_WEAPON, "sound/weapons/reload.mp3");
					ent->reloadTime = level.time + ReloadTime(ent);
				}
				else
				{
					NPC_SetAnim(ent, SETANIM_TORSO, BOTH_RECHARGE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					G_SoundOnEnt(ent, CHAN_WEAPON, "sound/weapons/recharge.mp3");
				}
			}
			else
			{
				ent->reloadTime = 0;
			}
			G_GunStanceReloadClip(ent); // standing in a gun stance: the set's whole-body reload / recharge / fail clip
			ent->client->ps.weaponTime = ent->client->ps.torsoAnimTimer;
			bg_reduce_blaster_mishap_level_advanced(&ent->client->ps);
			ent->client->ps.muzzleOverheatTime = 0;
		}

		if (ent->s.number == 0 && cg.zoomMode)
		{
			// yeah, it should really toggle them so it plays the end sound....
			cg.zoomMode = 0;
		}

		ent->client->ps.weaponstate = WEAPON_RELOADING;
	}
}

void FireOverheatFail(gentity_t* ent)
{
	if (IsHoldingReloadableGun(ent))
	{
		if (ent->s.weapon == WP_DROIDEKA)
		{
			NPC_SetAnim(ent, SETANIM_TORSO, BOTH_RELOAD_DEKA, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
		else
		{
			NPC_SetAnim(ent, SETANIM_TORSO, BOTH_RELOADFAIL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
		G_SoundOnEnt(ent, CHAN_WEAPON, "sound/weapons/reloadfail.mp3");
		G_SoundOnEnt(ent, CHAN_VOICE_ATTEN, "*pain25.wav");
		G_Damage(ent, nullptr, nullptr, nullptr, ent->currentOrigin, 2, DAMAGE_NO_ARMOR, MOD_LAVA);
		ent->reloadTime = level.time + PainTime(ent);

		if (ent->client->ps.communicatingflags & (1u << CF_AIMINGGUN))
		{
			G_RemoveGunnerAimFlagEnt(ent, qtrue);
		}
	}
}

void CancelReload(gentity_t* ent)
{
	ent->reloadTime = 0;
	ent->reloadCooldown = level.time + 500;

	if (ent->client->ps.communicatingflags & (1u << CF_AIMINGGUN))
	{
		G_RemoveGunnerAimFlagEnt(ent, qtrue);
	}
}

void cancel_firing(gentity_t* ent)
{
	ent->reloadTime = 0;
	ent->weaponfiredelaytime = level.time + 500;

	if (ent->client->ps.communicatingflags & (1u << CF_AIMINGGUN))
	{
		G_RemoveGunnerAimFlagEnt(ent, qtrue);
	}
}

////////////////////// reload

extern void Weapon_AltStun_Fire(gentity_t* ent);
extern void Ent_CheckBarrierIsAllowed(gentity_t* ent);
extern void Ent_CheckBarrierIsAllowed_WithSaber(gentity_t* ent);
extern qboolean droideka_npc(const gentity_t* ent);

extern void WP_SaberWearThink(gentity_t* ent, int msec);

// ---------------------------------------------------------------------------------------------------------------
// Saber block target lock (g_saberTargetLock, 2026-11-15, off by default)
// While the player holds block with a saber, the view turns smoothly (yaw only, pitch stays free) towards the
// enemy nearest the crosshair: inside a 20 degree cone and 256 units of the camera (where the crosshair names show), in sight, alive, not an ally or neutral.
// Releasing block frees it. The lock breaks on the target's death, 750 ms out of sight, past 272 units from the camera, or a fast
// turn of the player's own (mouse or stick, 40 degrees in 250 ms); 300 ms after such a flick the enemy nearest the
// crosshair is taken again, so a flick switches targets. Turning away from the target (stick held against the lock) stops the pull at once and lets go after 1 s; that target is not taken again until block is released. No lock in cutscenes, saberlocks, vehicles, or while
// controlling another entity, and no turning while sprinting. It only aims: no block, parry or block point rule
// changes. cg_draw.cpp turns the crosshair red and draws red brackets around it.
// ---------------------------------------------------------------------------------------------------------------
int g_saberTargetLockEnt = ENTITYNUM_NONE;

constexpr float TARGETLOCK_RANGE = 256.0f; // from the camera: the distance the crosshair names show at (cg_draw.cpp)
constexpr float TARGETLOCK_BREAK_RANGE = 272.0f; // from the camera (the brackets have faded out at 256, as the names)
constexpr float TARGETLOCK_CONE = 20.0f; // degrees off the crosshair
constexpr float TARGETLOCK_TURN_RATE = 10.0f; // per second: about 63% of the angle left is turned in 100 ms
constexpr float TARGETLOCK_MAX_TURN = 540.0f; // degrees per second
constexpr float TARGETLOCK_DEADZONE = 1.5f; // degrees: the pull fades in over this many degrees (a hard edge pulsed)
constexpr float TARGETLOCK_FLICK = 40.0f; // degrees of the player's own turning...
constexpr int TARGETLOCK_FLICK_MS = 250; // ...inside this time breaks the lock
constexpr int TARGETLOCK_LOS_MS = 750;
constexpr int TARGETLOCK_RETRY_MS = 300;
constexpr float TARGETLOCK_TURNAWAY_RATE = 15.0f; // degrees a second of the player's own turn away from the target...
constexpr int TARGETLOCK_TURNAWAY_MS = 1000; // ...this long lets the lock go (DH: holding the stick against it shook the view)
constexpr int TARGETLOCK_TURNAWAY_GRACE = 150; // input gaps shorter than this still count as turning away
constexpr float TARGETLOCK_AIM_SMOOTH = 12.0f; // per second: the aim point follows the target smoothly (DH: a target moving sideways shook)

extern Vehicle_t* G_IsRidingVehicle(const gentity_t* pEnt);

static void G_TargetLockEye(const gentity_t* self, vec3_t eye)
{
	VectorCopy(self->currentOrigin, eye);
	eye[2] += self->client->ps.viewheight;
}

static void G_TargetLockCenter(const gentity_t* ent, vec3_t center)
{
	VectorCopy(ent->currentOrigin, center);
	center[2] += (ent->mins[2] + ent->maxs[2]) * 0.5f;
}

extern qboolean G_ValidEnemy(const gentity_t* self, const gentity_t* enemy);

// The one rule for every target lock (saber, vehicle, gun; 2026-12-17): only an enemy of mine - an NPC that is after
// me or would fight me (its own enemy rules, G_ValidEnemy: my team is its enemy team, a rampaging creature, everyone
// when I play the dark side), never an ally, a follower of mine, a Force Projection copy of my side or a neutral that
// is not after me.
static qboolean G_TargetLockEnemy(const gentity_t* self, const gentity_t* other)
{
	if (!other || !other->inuse || !other->client || other == self || other->health <= 0 || other->flags & FL_NOTARGET
		|| !self || !self->client)
	{
		return qfalse;
	}
	if (other->client->leader == self)
	{
		//our followers
		return qfalse;
	}
	if (other->enemy == self)
	{
		//anyone who is after us
		return qtrue;
	}
	if (other->client->playerTeam == self->client->playerTeam && self->client->playerTeam != TEAM_FREE)
	{
		//allies
		return qfalse;
	}
	if (other->client->playerTeam == TEAM_NEUTRAL)
	{
		//neutrals only when they are after us
		return qfalse;
	}
	if (other->client->playerTeam == self->client->enemyTeam && self->client->enemyTeam != TEAM_FREE)
	{
		//on my enemy team
		return qtrue;
	}
	return G_ValidEnemy(other, self);
}

static qboolean G_TargetLockValid(const gentity_t* self, const gentity_t* ent)
{
	if (!ent || !ent->inuse || ent == self || !ent->client || ent->health <= 0)
	{
		return qfalse;
	}
	if (ent->flags & FL_NOTARGET || ent->svFlags & SVF_NOCLIENT || ent->s.eFlags & EF_NODRAW)
	{
		return qfalse;
	}
	if (ent->client->NPC_class == CLASS_VEHICLE)
	{
		return qfalse;
	}
	return G_TargetLockEnemy(self, ent);
}

static gentity_t* G_TargetLockAcquire(gentity_t* self, const int skip)
{
	static gentity_t* entity_list[MAX_GENTITIES];
	vec3_t eye = {}, view = {}, forward = {}, mins{}, maxs{};

	G_TargetLockEye(self, eye);
	CG_TargetLockViewOrg(view);
	AngleVectors(self->client->ps.viewangles, forward, nullptr, nullptr);

	for (int i = 0; i < 3; i++)
	{
		mins[i] = view[i] - TARGETLOCK_RANGE;
		maxs[i] = view[i] + TARGETLOCK_RANGE;
	}

	const int num = gi.EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);
	const float min_dot = cosf(DEG2RAD(TARGETLOCK_CONE));
	gentity_t* best = nullptr;
	float best_dot = min_dot;

	for (int e = 0; e < num; e++)
	{
		gentity_t* ent = entity_list[e];

		if (!G_TargetLockValid(self, ent) || ent->s.number == skip)
		{
			continue;
		}

		vec3_t center = {}, dir = {};
		G_TargetLockCenter(ent, center);
		if (Distance(view, center) > TARGETLOCK_RANGE)
		{
			continue;
		}
		VectorSubtract(center, eye, dir);
		if (VectorNormalize(dir) < 1.0f)
		{
			continue;
		}
		const float dot = DotProduct(dir, forward);
		if (dot < best_dot)
		{
			continue;
		}
		if (!G_ClearLOS(self, eye, ent))
		{
			continue;
		}
		best = ent;
		best_dot = dot;
	}
	return best;
}

static void G_SaberTargetLock(gentity_t* ent, const usercmd_t* ucmd)
{
	static int last_cmd_time = 0;
	static int last_cmd_yaw = 0;
	static int flick_start = 0;
	static float flick_sum = 0.0f;
	static int lost_los_time = 0;
	static int retry_time = 0;
	static int debug_time = 0;
	static int turn_away_ms = 0;
	static int turn_away_last = 0;
	static int turn_away_skip = ENTITYNUM_NONE; // let go by turning away: not taken again until block is released
	static float smooth_yaw = 0.0f;
	static int smooth_ent = ENTITYNUM_NONE;
	static float yaw_rest = 0.0f;

	gclient_t* client = ent->client;

	int dt = ucmd->serverTime - last_cmd_time;
	if (dt < 0 || dt > 100)
	{
		dt = dt < 0 ? 0 : 100;
	}
	const float own_turn = AngleSubtract(SHORT2ANGLE(ucmd->angles[YAW]), SHORT2ANGLE(last_cmd_yaw));
	last_cmd_time = ucmd->serverTime;
	last_cmd_yaw = ucmd->angles[YAW];

	const qboolean want = g_saberTargetLock && g_saberTargetLock->integer
		&& ent->s.number == 0 && ent->health > 0
		&& client->ps.weapon == WP_SABER
		&& client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK
		&& ucmd->buttons & BUTTON_BLOCK
		&& !in_camera
		&& client->ps.saberLockTime < level.time
		&& !(client->ps.communicatingflags & 1 << CF_SABERLOCKING)
		&& !G_IsRidingVehicle(ent)
		&& (client->ps.viewEntity <= 0 || client->ps.viewEntity >= ENTITYNUM_WORLD)
		? qtrue : qfalse;

	if (g_saberTargetLock && g_saberTargetLock->integer > 1 && level.time >= debug_time)
	{
		//g_saberTargetLock 2: twice a second, why the lock is on or off
		debug_time = level.time + 500;
		gi.Printf("TARGETLOCK want %d saber %d holdblock %d button %d camera %d saberlock %d target %d turnaway %d turn %.2f\n", want,
			client->ps.weapon == WP_SABER, (client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0,
			(ucmd->buttons & BUTTON_BLOCK) != 0, in_camera ? 1 : 0, client->ps.saberLockTime >= level.time,
			g_saberTargetLockEnt, turn_away_ms, own_turn);
	}

	if (!want)
	{
		g_saberTargetLockEnt = ENTITYNUM_NONE;
		retry_time = 0;
		flick_sum = 0.0f;
		turn_away_ms = 0;
		turn_away_skip = ENTITYNUM_NONE;
		smooth_ent = ENTITYNUM_NONE;
		return;
	}

	gentity_t* target = g_saberTargetLockEnt < ENTITYNUM_WORLD ? &g_entities[g_saberTargetLockEnt] : nullptr;
	vec3_t eye = {}, center = {};
	G_TargetLockEye(ent, eye);

	if (target)
	{
		//a fast turn of the player's own breaks the lock
		if (ucmd->serverTime - flick_start > TARGETLOCK_FLICK_MS)
		{
			flick_start = ucmd->serverTime;
			flick_sum = 0.0f;
		}
		flick_sum += own_turn;

		qboolean keep = G_TargetLockValid(ent, target);

		if (keep)
		{
			G_TargetLockCenter(target, center);
			vec3_t view = {};
			CG_TargetLockViewOrg(view);
			if (Distance(view, center) > TARGETLOCK_BREAK_RANGE)
			{
				keep = qfalse;
			}
			else if (!G_ClearLOS(ent, eye, target))
			{
				if (!lost_los_time)
				{
					lost_los_time = level.time;
				}
				else if (level.time - lost_los_time > TARGETLOCK_LOS_MS)
				{
					keep = qfalse;
				}
			}
			else
			{
				lost_los_time = 0;
			}
		}

		if (fabsf(flick_sum) > TARGETLOCK_FLICK)
		{
			keep = qfalse;
			retry_time = level.time + TARGETLOCK_RETRY_MS;
		}

		if (!keep)
		{
			target = nullptr;
			g_saberTargetLockEnt = ENTITYNUM_NONE;
		}
	}

	if (!target && level.time >= retry_time)
	{
		target = G_TargetLockAcquire(ent, turn_away_skip);
		if (target)
		{
			g_saberTargetLockEnt = target->s.number;
			lost_los_time = 0;
			flick_start = ucmd->serverTime;
			flick_sum = 0.0f;
		}
	}

	if (!target || client->ps.PlayerEffectFlags & 1 << PEF_SPRINTING)
	{
		return;
	}

	//turn smoothly towards it: the interpolated position (game frames move NPCs in steps) and a smoothed aim point,
	//so a target moving sideways is followed without shaking
	vec3_t dir = {}, lerp_org = {};
	G_TargetLockCenter(target, center);
	if (CG_TargetLockEntOrigin(target->s.number, lerp_org))
	{
		center[0] += lerp_org[0] - target->currentOrigin[0];
		center[1] += lerp_org[1] - target->currentOrigin[1];
	}
	VectorSubtract(center, eye, dir);
	const float aim_yaw = vectoyaw(dir);
	if (smooth_ent != target->s.number)
	{
		smooth_ent = target->s.number;
		smooth_yaw = aim_yaw;
		yaw_rest = 0.0f;
	}
	else if (dt > 0)
	{
		smooth_yaw = AngleNormalize360(smooth_yaw + AngleSubtract(aim_yaw, smooth_yaw) * (1.0f - expf(-TARGETLOCK_AIM_SMOOTH * dt * 0.001f)));
	}
	const float diff = AngleSubtract(smooth_yaw, client->ps.viewangles[YAW]);

	// the player turning away from the target: no pull while he does (pulling against the stick shook the view), and
	// after TARGETLOCK_TURNAWAY_MS the lock lets go of this target until block is released
	const float own_rate = dt > 0 ? fabsf(own_turn) * 1000.0f / dt : 0.0f;
	if (fabsf(diff) > TARGETLOCK_DEADZONE && own_turn * diff < 0.0f && own_rate > TARGETLOCK_TURNAWAY_RATE)
	{
		if (!turn_away_ms)
		{
			turn_away_ms = level.time; // when the turning away started
		}
		turn_away_last = level.time;
	}
	else if (level.time - turn_away_last > TARGETLOCK_TURNAWAY_GRACE)
	{
		turn_away_ms = 0;
	}
	if (turn_away_ms > 0)
	{
		if (level.time - turn_away_ms > TARGETLOCK_TURNAWAY_MS)
		{
			turn_away_skip = target->s.number;
			g_saberTargetLockEnt = ENTITYNUM_NONE;
			turn_away_ms = 0;
		}
		return;
	}

	if (dt > 0)
	{
		const float secs = dt * 0.001f;
		float step = diff * (1.0f - expf(-TARGETLOCK_TURN_RATE * secs));
		const float max_step = TARGETLOCK_MAX_TURN * secs;
		if (step > max_step)
		{
			step = max_step;
		}
		else if (step < -max_step)
		{
			step = -max_step;
		}
		// soft dead zone: the pull fades in over the first TARGETLOCK_DEADZONE degrees instead of switching on and off
		float weight = fabsf(diff) / TARGETLOCK_DEADZONE;
		weight = weight > 1.0f ? 1.0f : weight;
		step *= weight * weight * (3.0f - 2.0f * weight);
		// whole delta_angles units, the rest carried to the next frame (tiny steps were cut off towards 0)
		const float total = step + yaw_rest;
		const int units = static_cast<int>(floorf(total * (65536.0f / 360.0f) + 0.5f));
		yaw_rest = total - units * (360.0f / 65536.0f);
		client->ps.delta_angles[YAW] = (client->ps.delta_angles[YAW] + units) & 65535;
	}
}

// ---------------------------------------------------------------------------------------------------------------
// Vehicle target lock (g_vehicleTargetLock, 2026-12-12, off by default)
// Piloting any vehicle with a weapon (speeder, swoop, fighter, walker, animal...), holding block steers it gently
// towards the enemy nearest the crosshair: inside a 25 degree cone and 3000 units of the pilot, in sight, alive, not an
// ally or neutral (a vehicle counts when an enemy pilots it; a rider is left to his vehicle). The pull turns the view
// - the vehicle follows the view - in yaw, and in pitch for a fighter, at most 60 degrees a second, so the pilot can
// always steer away: turning away stops the pull at once and lets go of that target after 1 s, a fast turn (40 degrees
// in 250 ms) switches targets. The lock breaks on the target's death, 750 ms out of sight, or past 3300 units.
// A new lock plays the lock alarm; cg_draw.cpp draws brackets around the crosshair and turns it red.
// It only steers: weapons, damage and the homing missiles' own lock are unchanged.
// ---------------------------------------------------------------------------------------------------------------
int g_vehicleTargetLockEnt = ENTITYNUM_NONE;

constexpr float VEHLOCK_RANGE = 6000.0f; // from the pilot's eye (2026-12-12: 3000 was far too short)
constexpr float VEHLOCK_BREAK_RANGE = 6600.0f;
constexpr float VEHLOCK_RANGE_FIGHTER = 32000.0f; // fighters fight much further out (2026-12-12, Jace: 8000 far too short)
constexpr float VEHLOCK_BREAK_FIGHTER = 35000.0f;
constexpr float VEHLOCK_CONE = 25.0f; // degrees off the crosshair
constexpr float VEHLOCK_TURN_RATE = 3.0f; // per second (the saber lock: 10): a gentle pull
constexpr float VEHLOCK_MAX_TURN = 60.0f; // degrees per second
constexpr float VEHLOCK_DEADZONE = 2.0f; // degrees: the pull fades in over this many degrees
#define VEHLOCK_SOUND "sound/vehicles/common/lockalarm3.mp3"

// the vehicle self pilots, when it has a weapon
static Vehicle_t* G_VehicleLockRide(const gentity_t* self)
{
	Vehicle_t* veh = G_IsRidingVehicle(self);

	if (!veh || !veh->m_pVehicleInfo || veh->m_pPilot != self)
	{
		return nullptr;
	}
	if (veh->m_pVehicleInfo->weapon[0].ID <= VEH_WEAPON_BASE && veh->m_pVehicleInfo->weapon[1].ID <= VEH_WEAPON_BASE)
	{
		//no weapon
		return nullptr;
	}
	return veh;
}

static qboolean G_VehicleLockEnemy(const gentity_t* self, const gentity_t* other)
{
	if (!other || !other->inuse || !other->client || other == self || other->health <= 0 || other->flags & FL_NOTARGET)
	{
		return qfalse;
	}
	return G_TargetLockEnemy(self, other); // the one enemy rule of all the target locks
}

static qboolean G_VehicleLockValid(const gentity_t* self, const Vehicle_t* my_veh, const gentity_t* ent)
{
	if (!ent || !ent->inuse || !ent->client || ent == self || ent->health <= 0 || ent->flags & FL_NOTARGET
		|| ent->svFlags & SVF_NOCLIENT)
	{
		return qfalse;
	}
	if (my_veh && ent == my_veh->m_pParentEntity)
	{
		return qfalse;
	}
	if (ent->client->NPC_class == CLASS_VEHICLE)
	{
		//a vehicle, when an enemy pilots it
		return ent->m_pVehicle && ent->m_pVehicle->m_pPilot ? G_VehicleLockEnemy(self, ent->m_pVehicle->m_pPilot) : qfalse;
	}
	if (ent->s.eFlags & EF_NODRAW || G_IsRidingVehicle(ent))
	{
		//a rider: his vehicle is the target
		return qfalse;
	}
	return G_VehicleLockEnemy(self, ent);
}

static qboolean G_VehicleLockLOS(const gentity_t* self, const Vehicle_t* my_veh, vec3_t eye, const gentity_t* target, vec3_t center)
{
	trace_t tr;
	const int skip = my_veh && my_veh->m_pParentEntity ? my_veh->m_pParentEntity->s.number : self->s.number;

	gi.trace(&tr, eye, vec3_origin, vec3_origin, center, skip, CONTENTS_SOLID | CONTENTS_TERRAIN, static_cast<EG2_Collision>(0), 0);
	return tr.fraction >= 1.0f || tr.entityNum == target->s.number ? qtrue : qfalse;
}

static gentity_t* G_VehicleLockAcquire(gentity_t* self, const Vehicle_t* my_veh, const int skip, const float range)
{
	static gentity_t* entity_list[MAX_GENTITIES];
	vec3_t eye = {}, forward = {}, mins{}, maxs{};

	G_TargetLockEye(self, eye);
	AngleVectors(self->client->ps.viewangles, forward, nullptr, nullptr);
	for (int i = 0; i < 3; i++)
	{
		mins[i] = eye[i] - range;
		maxs[i] = eye[i] + range;
	}

	const int num = gi.EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);
	gentity_t* best = nullptr;
	float best_dot = cosf(DEG2RAD(VEHLOCK_CONE));

	for (int e = 0; e < num; e++)
	{
		gentity_t* ent = entity_list[e];

		if (!G_VehicleLockValid(self, my_veh, ent) || ent->s.number == skip)
		{
			continue;
		}
		vec3_t center = {}, dir = {};
		G_TargetLockCenter(ent, center);
		VectorSubtract(center, eye, dir);
		const float dist = VectorNormalize(dir);
		if (dist < 1.0f || dist > range)
		{
			continue;
		}
		const float dot = DotProduct(dir, forward);
		if (dot < best_dot || !G_VehicleLockLOS(self, my_veh, eye, ent, center))
		{
			continue;
		}
		best = ent;
		best_dot = dot;
	}
	return best;
}

// one axis of the pull: a step towards diff (degrees), into delta_angles with the rest carried to the next frame
static void G_VehicleLockStep(gclient_t* client, const int axis, const float diff, const float secs, float& rest)
{
	float step = diff * (1.0f - expf(-VEHLOCK_TURN_RATE * secs));
	const float max_step = VEHLOCK_MAX_TURN * secs;

	if (step > max_step)
	{
		step = max_step;
	}
	else if (step < -max_step)
	{
		step = -max_step;
	}
	float weight = fabsf(diff) / VEHLOCK_DEADZONE;
	weight = weight > 1.0f ? 1.0f : weight;
	step *= weight * weight * (3.0f - 2.0f * weight);
	const float total = step + rest;
	const int units = static_cast<int>(floorf(total * (65536.0f / 360.0f) + 0.5f));
	rest = total - units * (360.0f / 65536.0f);
	client->ps.delta_angles[axis] = (client->ps.delta_angles[axis] + units) & 65535;
}

static void G_VehicleTargetLock(gentity_t* ent, const usercmd_t* ucmd)
{
	static int last_cmd_time = 0;
	static int last_cmd_yaw = 0;
	static int last_cmd_pitch = 0;
	static int flick_start = 0;
	static float flick_sum = 0.0f;
	static int lost_los_time = 0;
	static int retry_time = 0;
	static int turn_away_ms = 0;
	static int turn_away_last = 0;
	static int turn_away_skip = ENTITYNUM_NONE; // let go by turning away: not taken again until block is released
	static float smooth_yaw = 0.0f;
	static float smooth_pitch = 0.0f;
	static int smooth_ent = ENTITYNUM_NONE;
	static float yaw_rest = 0.0f;
	static float pitch_rest = 0.0f;
	static int sound_ent = ENTITYNUM_NONE;

	gclient_t* client = ent->client;

	int dt = ucmd->serverTime - last_cmd_time;
	if (dt < 0 || dt > 100)
	{
		dt = dt < 0 ? 0 : 100;
	}
	const float own_turn = AngleSubtract(SHORT2ANGLE(ucmd->angles[YAW]), SHORT2ANGLE(last_cmd_yaw));
	const float own_pitch = AngleSubtract(SHORT2ANGLE(ucmd->angles[PITCH]), SHORT2ANGLE(last_cmd_pitch));
	last_cmd_time = ucmd->serverTime;
	last_cmd_yaw = ucmd->angles[YAW];
	last_cmd_pitch = ucmd->angles[PITCH];

	Vehicle_t* veh = g_vehicleTargetLock && g_vehicleTargetLock->integer && ent->s.number == 0 && ent->health > 0 && client
		&& ucmd->buttons & BUTTON_BLOCK && !in_camera
		&& (client->ps.viewEntity <= 0 || client->ps.viewEntity >= ENTITYNUM_WORLD)
		? G_VehicleLockRide(ent) : nullptr;

	if (!veh)
	{
		g_vehicleTargetLockEnt = ENTITYNUM_NONE;
		retry_time = 0;
		flick_sum = 0.0f;
		turn_away_ms = 0;
		turn_away_skip = ENTITYNUM_NONE;
		smooth_ent = ENTITYNUM_NONE;
		sound_ent = ENTITYNUM_NONE;
		return;
	}

	const qboolean fighter = veh->m_pVehicleInfo->type == VH_FIGHTER ? qtrue : qfalse;
	const float range = fighter ? VEHLOCK_RANGE_FIGHTER : VEHLOCK_RANGE;
	const float break_range = fighter ? VEHLOCK_BREAK_FIGHTER : VEHLOCK_BREAK_RANGE;
	gentity_t* target = g_vehicleTargetLockEnt < ENTITYNUM_WORLD ? &g_entities[g_vehicleTargetLockEnt] : nullptr;
	vec3_t eye = {}, center = {};
	G_TargetLockEye(ent, eye);

	if (target)
	{
		//a fast turn of the pilot's own breaks the lock
		if (ucmd->serverTime - flick_start > TARGETLOCK_FLICK_MS)
		{
			flick_start = ucmd->serverTime;
			flick_sum = 0.0f;
		}
		flick_sum += fighter ? fabsf(own_turn) + fabsf(own_pitch) : own_turn;

		qboolean keep = G_VehicleLockValid(ent, veh, target);

		if (keep)
		{
			G_TargetLockCenter(target, center);
			if (Distance(eye, center) > break_range)
			{
				keep = qfalse;
			}
			else if (!G_VehicleLockLOS(ent, veh, eye, target, center))
			{
				if (!lost_los_time)
				{
					lost_los_time = level.time;
				}
				else if (level.time - lost_los_time > TARGETLOCK_LOS_MS)
				{
					keep = qfalse;
				}
			}
			else
			{
				lost_los_time = 0;
			}
		}

		if (fabsf(flick_sum) > TARGETLOCK_FLICK)
		{
			keep = qfalse;
			retry_time = level.time + TARGETLOCK_RETRY_MS;
		}

		if (!keep)
		{
			target = nullptr;
			g_vehicleTargetLockEnt = ENTITYNUM_NONE;
		}
	}

	if (!target && level.time >= retry_time)
	{
		target = G_VehicleLockAcquire(ent, veh, turn_away_skip, range);
		if (target)
		{
			g_vehicleTargetLockEnt = target->s.number;
			lost_los_time = 0;
			flick_start = ucmd->serverTime;
			flick_sum = 0.0f;
			if (sound_ent != target->s.number)
			{
				//locked on: the lock alarm
				sound_ent = target->s.number;
				G_SoundOnEnt(ent, CHAN_AUTO, VEHLOCK_SOUND);
			}
		}
	}

	if (!target)
	{
		return;
	}

	//steer smoothly towards it: the interpolated position and a smoothed aim point
	vec3_t dir = {}, lerp_org = {}, aim = {};
	G_TargetLockCenter(target, center);
	if (CG_TargetLockEntOrigin(target->s.number, lerp_org))
	{
		center[0] += lerp_org[0] - target->currentOrigin[0];
		center[1] += lerp_org[1] - target->currentOrigin[1];
		center[2] += lerp_org[2] - target->currentOrigin[2];
	}
	VectorSubtract(center, eye, dir);
	vectoangles(dir, aim);
	if (smooth_ent != target->s.number)
	{
		smooth_ent = target->s.number;
		smooth_yaw = aim[YAW];
		smooth_pitch = aim[PITCH];
		yaw_rest = pitch_rest = 0.0f;
	}
	else if (dt > 0)
	{
		const float k = 1.0f - expf(-TARGETLOCK_AIM_SMOOTH * dt * 0.001f);
		smooth_yaw = AngleNormalize360(smooth_yaw + AngleSubtract(aim[YAW], smooth_yaw) * k);
		smooth_pitch = AngleNormalize360(smooth_pitch + AngleSubtract(aim[PITCH], smooth_pitch) * k);
	}
	const float diff = AngleSubtract(smooth_yaw, client->ps.viewangles[YAW]);
	const float diff_pitch = fighter ? AngleSubtract(smooth_pitch, client->ps.viewangles[PITCH]) : 0.0f;

	// the pilot steering away from the target: no pull while he does, and after TARGETLOCK_TURNAWAY_MS the lock lets go
	// of this target until block is released
	const float own_rate = dt > 0 ? fabsf(own_turn) * 1000.0f / dt : 0.0f;
	const float own_pitch_rate = dt > 0 ? fabsf(own_pitch) * 1000.0f / dt : 0.0f;
	const qboolean away_yaw = fabsf(diff) > VEHLOCK_DEADZONE && own_turn * diff < 0.0f && own_rate > TARGETLOCK_TURNAWAY_RATE
		? qtrue : qfalse;
	const qboolean away_pitch = fighter && fabsf(diff_pitch) > VEHLOCK_DEADZONE && own_pitch * diff_pitch < 0.0f
		&& own_pitch_rate > TARGETLOCK_TURNAWAY_RATE ? qtrue : qfalse;
	if (away_yaw || away_pitch)
	{
		if (!turn_away_ms)
		{
			turn_away_ms = level.time;
		}
		turn_away_last = level.time;
	}
	else if (level.time - turn_away_last > TARGETLOCK_TURNAWAY_GRACE)
	{
		turn_away_ms = 0;
	}
	if (turn_away_ms > 0)
	{
		if (level.time - turn_away_ms > TARGETLOCK_TURNAWAY_MS)
		{
			turn_away_skip = target->s.number;
			g_vehicleTargetLockEnt = ENTITYNUM_NONE;
			turn_away_ms = 0;
		}
		return;
	}

	if (dt > 0)
	{
		const float secs = dt * 0.001f;
		G_VehicleLockStep(client, YAW, diff, secs, yaw_rest);
		if (fighter)
		{
			G_VehicleLockStep(client, PITCH, diff_pitch, secs, pitch_rest);
		}
	}
}

// ---------------------------------------------------------------------------------------------------------------
// Gun target lock (g_gunTargetLock, 2026-12-17, off by default) - as the saber and vehicle target locks
// 1: while the player aims a gun (walk + block, the aim mode: CF_AIMINGGUN); 2: whenever a gun is in his hand.
// The enemy nearest the crosshair inside a small cone (6 degrees) and 4096 units of the eyes, in sight, alive, not an
// ally or neutral, is locked: the view (yaw and pitch) is pulled onto its chest quickly, so the shot goes spot on.
// The player can always aim away: turning against the pull stops it at once and lets go of that target after 1 s, a
// fast turn (40 degrees in 250 ms) switches targets. The lock breaks on the target's death, 750 ms out of sight, past
// 4500 units, or outside 12 degrees. cg_draw.cpp draws the small box around the crosshair and turns it red. It only
// aims: weapons and damage are unchanged.
// ---------------------------------------------------------------------------------------------------------------
int g_gunTargetLockEnt = ENTITYNUM_NONE;

constexpr float GUNLOCK_RANGE = 4096.0f;
constexpr float GUNLOCK_BREAK_RANGE = 4500.0f;
constexpr float GUNLOCK_CONE = 6.0f; // degrees off the crosshair: a small arc
constexpr float GUNLOCK_BREAK_CONE = 12.0f;
constexpr float GUNLOCK_TURN_RATE = 14.0f; // per second: quick, the aim is corrected
constexpr float GUNLOCK_MAX_TURN = 240.0f; // degrees per second
constexpr float GUNLOCK_DEADZONE = 0.3f; // degrees

// a gun: not the saber, fists, stun baton or a thrown / placed explosive
static qboolean G_GunLockWeapon(const int weapon)
{
	switch (weapon)
	{
	case WP_NONE:
	case WP_SABER:
	case WP_MELEE:
	case WP_STUN_BATON:
	case WP_THERMAL:
	case WP_TRIP_MINE:
	case WP_DET_PACK:
		return qfalse;
	default:
		return weapon > WP_NONE && weapon < WP_NUM_WEAPONS ? qtrue : qfalse;
	}
}

static void G_GunLockSpot(const gentity_t* target, vec3_t spot)
{
	CalcEntitySpot(target, SPOT_CHEST, spot);
}

extern qboolean WP_PlayerAimRay(const gentity_t* ent, vec3_t start, vec3_t dir); // g_weapon.cpp

// The ray the crosshair and the shot go along (2026-12-17, DH: the lock was off aim): with g_aimConverge the line
// through the middle of the screen from the camera (the third person camera sits beside and above the eyes, so a
// line from the eyes put the crosshair, and the shots, beside the target); otherwise the eyes along the view angles.
static void G_GunLockRay(const gentity_t* self, vec3_t start, vec3_t forward)
{
	if (!WP_PlayerAimRay(self, start, forward))
	{
		G_TargetLockEye(self, start);
		AngleVectors(self->client->ps.viewangles, forward, nullptr, nullptr);
	}
}

static gentity_t* G_GunLockAcquire(gentity_t* self, const int skip)
{
	static gentity_t* entity_list[MAX_GENTITIES];
	vec3_t eye = {}, forward = {}, mins{}, maxs{}, ray_start = {};

	G_TargetLockEye(self, eye);
	G_GunLockRay(self, ray_start, forward);
	for (int i = 0; i < 3; i++)
	{
		mins[i] = eye[i] - GUNLOCK_RANGE;
		maxs[i] = eye[i] + GUNLOCK_RANGE;
	}
	const int num = gi.EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);
	gentity_t* best = nullptr;
	float best_dot = cosf(DEG2RAD(GUNLOCK_CONE));

	for (int e = 0; e < num; e++)
	{
		gentity_t* ent = entity_list[e];
		if (!G_TargetLockValid(self, ent) || ent->s.number == skip || G_IsRidingVehicle(ent))
		{
			continue;
		}
		vec3_t spot = {}, dir = {};
		G_GunLockSpot(ent, spot);
		VectorSubtract(spot, ray_start, dir);
		const float dist = VectorNormalize(dir);
		if (dist < 1.0f || dist > GUNLOCK_RANGE)
		{
			continue;
		}
		const float dot = DotProduct(dir, forward);
		if (dot < best_dot || !G_ClearLOS(self, eye, ent))
		{
			continue;
		}
		best = ent;
		best_dot = dot;
	}
	return best;
}

static void G_GunLockStep(gclient_t* client, const int axis, const float diff, const float secs, float& rest)
{
	float step = diff * (1.0f - expf(-GUNLOCK_TURN_RATE * secs));
	const float max_step = GUNLOCK_MAX_TURN * secs;

	if (step > max_step)
	{
		step = max_step;
	}
	else if (step < -max_step)
	{
		step = -max_step;
	}
	float weight = fabsf(diff) / GUNLOCK_DEADZONE;
	weight = weight > 1.0f ? 1.0f : weight;
	step *= weight * weight * (3.0f - 2.0f * weight);
	const float total = step + rest;
	const int units = static_cast<int>(floorf(total * (65536.0f / 360.0f) + 0.5f));
	rest = total - units * (360.0f / 65536.0f);
	client->ps.delta_angles[axis] = (client->ps.delta_angles[axis] + units) & 65535;
}

static void G_GunTargetLock(gentity_t* ent, const usercmd_t* ucmd)
{
	static int last_cmd_time = 0;
	static int last_cmd_yaw = 0;
	static int last_cmd_pitch = 0;
	static int flick_start = 0;
	static float flick_sum = 0.0f;
	static int lost_los_time = 0;
	static int retry_time = 0;
	static int turn_away_ms = 0;
	static int turn_away_last = 0;
	static int turn_away_skip = ENTITYNUM_NONE;
	static float smooth_yaw = 0.0f;
	static float smooth_pitch = 0.0f;
	static int smooth_ent = ENTITYNUM_NONE;
	static float yaw_rest = 0.0f;
	static float pitch_rest = 0.0f;

	gclient_t* client = ent->client;

	int dt = ucmd->serverTime - last_cmd_time;
	if (dt < 0 || dt > 100)
	{
		dt = dt < 0 ? 0 : 100;
	}
	const float own_turn = AngleSubtract(SHORT2ANGLE(ucmd->angles[YAW]), SHORT2ANGLE(last_cmd_yaw));
	const float own_pitch = AngleSubtract(SHORT2ANGLE(ucmd->angles[PITCH]), SHORT2ANGLE(last_cmd_pitch));
	last_cmd_time = ucmd->serverTime;
	last_cmd_yaw = ucmd->angles[YAW];
	last_cmd_pitch = ucmd->angles[PITCH];

	const int mode = g_gunTargetLock ? g_gunTargetLock->integer : 0;
	const qboolean want = mode && ent->s.number == 0 && ent->health > 0 && client
		&& G_GunLockWeapon(client->ps.weapon)
		&& (mode > 1 || client->ps.communicatingflags & 1u << CF_AIMINGGUN)
		&& !in_camera && !G_IsRidingVehicle(ent)
		&& (client->ps.viewEntity <= 0 || client->ps.viewEntity >= ENTITYNUM_WORLD)
		? qtrue : qfalse;

	if (!want)
	{
		g_gunTargetLockEnt = ENTITYNUM_NONE;
		retry_time = 0;
		flick_sum = 0.0f;
		turn_away_ms = 0;
		turn_away_skip = ENTITYNUM_NONE;
		smooth_ent = ENTITYNUM_NONE;
		return;
	}

	gentity_t* target = g_gunTargetLockEnt < ENTITYNUM_WORLD ? &g_entities[g_gunTargetLockEnt] : nullptr;
	vec3_t eye = {}, spot = {}, forward = {}, ray_start = {};
	G_TargetLockEye(ent, eye);
	G_GunLockRay(ent, ray_start, forward);

	if (target)
	{
		if (ucmd->serverTime - flick_start > TARGETLOCK_FLICK_MS)
		{
			flick_start = ucmd->serverTime;
			flick_sum = 0.0f;
		}
		flick_sum += fabsf(own_turn) + fabsf(own_pitch);

		qboolean keep = G_TargetLockValid(ent, target) && !G_IsRidingVehicle(target) ? qtrue : qfalse;
		if (keep)
		{
			vec3_t dir = {};
			G_GunLockSpot(target, spot);
			VectorSubtract(spot, ray_start, dir);
			if (VectorNormalize(dir) > GUNLOCK_BREAK_RANGE || DotProduct(dir, forward) < cosf(DEG2RAD(GUNLOCK_BREAK_CONE)))
			{
				keep = qfalse;
			}
			else if (!G_ClearLOS(ent, eye, target))
			{
				if (!lost_los_time)
				{
					lost_los_time = level.time;
				}
				else if (level.time - lost_los_time > TARGETLOCK_LOS_MS)
				{
					keep = qfalse;
				}
			}
			else
			{
				lost_los_time = 0;
			}
		}
		if (flick_sum > TARGETLOCK_FLICK)
		{
			keep = qfalse;
			retry_time = level.time + TARGETLOCK_RETRY_MS;
		}
		if (!keep)
		{
			target = nullptr;
			g_gunTargetLockEnt = ENTITYNUM_NONE;
		}
	}

	if (!target && level.time >= retry_time)
	{
		target = G_GunLockAcquire(ent, turn_away_skip);
		if (target)
		{
			g_gunTargetLockEnt = target->s.number;
			lost_los_time = 0;
			flick_start = ucmd->serverTime;
			flick_sum = 0.0f;
		}
	}
	if (!target)
	{
		return;
	}

	// onto its chest: the interpolated position and a smoothed aim point (no shaking on a moving target)
	vec3_t dir = {}, lerp_org = {}, aim = {};
	G_GunLockSpot(target, spot);
	if (CG_TargetLockEntOrigin(target->s.number, lerp_org))
	{
		spot[0] += lerp_org[0] - target->currentOrigin[0];
		spot[1] += lerp_org[1] - target->currentOrigin[1];
		spot[2] += lerp_org[2] - target->currentOrigin[2];
	}
	// the view angles that put the crosshair's ray through the spot: the ray's own angles can differ from the view
	// angles (the camera's pitch / angle offsets), so the turn the ray needs is put on the view angles
	VectorSubtract(spot, ray_start, dir);
	vectoangles(dir, aim);
	{
		vec3_t ray_angles = {};
		vectoangles(forward, ray_angles);
		aim[YAW] = AngleNormalize360(client->ps.viewangles[YAW] + AngleSubtract(aim[YAW], ray_angles[YAW]));
		aim[PITCH] = AngleNormalize360(client->ps.viewangles[PITCH] + AngleSubtract(aim[PITCH], ray_angles[PITCH]));
	}
	if (smooth_ent != target->s.number)
	{
		smooth_ent = target->s.number;
		smooth_yaw = aim[YAW];
		smooth_pitch = aim[PITCH];
		yaw_rest = pitch_rest = 0.0f;
	}
	else if (dt > 0)
	{
		const float k = 1.0f - expf(-TARGETLOCK_AIM_SMOOTH * 2.0f * dt * 0.001f);
		smooth_yaw = AngleNormalize360(smooth_yaw + AngleSubtract(aim[YAW], smooth_yaw) * k);
		smooth_pitch = AngleNormalize360(smooth_pitch + AngleSubtract(aim[PITCH], smooth_pitch) * k);
	}
	const float diff = AngleSubtract(smooth_yaw, client->ps.viewangles[YAW]);
	const float diff_pitch = AngleSubtract(smooth_pitch, client->ps.viewangles[PITCH]);

	// aiming away from the target: no pull while he does, after TARGETLOCK_TURNAWAY_MS this target is let go
	const float own_rate = dt > 0 ? fabsf(own_turn) * 1000.0f / dt : 0.0f;
	const float own_pitch_rate = dt > 0 ? fabsf(own_pitch) * 1000.0f / dt : 0.0f;
	const qboolean away = fabsf(diff) > GUNLOCK_DEADZONE && own_turn * diff < 0.0f && own_rate > TARGETLOCK_TURNAWAY_RATE
		|| fabsf(diff_pitch) > GUNLOCK_DEADZONE && own_pitch * diff_pitch < 0.0f && own_pitch_rate > TARGETLOCK_TURNAWAY_RATE
		? qtrue : qfalse;
	if (away)
	{
		if (!turn_away_ms)
		{
			turn_away_ms = level.time;
		}
		turn_away_last = level.time;
	}
	else if (level.time - turn_away_last > TARGETLOCK_TURNAWAY_GRACE)
	{
		turn_away_ms = 0;
	}
	if (turn_away_ms > 0)
	{
		if (level.time - turn_away_ms > TARGETLOCK_TURNAWAY_MS)
		{
			turn_away_skip = target->s.number;
			g_gunTargetLockEnt = ENTITYNUM_NONE;
			turn_away_ms = 0;
		}
		return;
	}

	if (dt > 0)
	{
		const float secs = dt * 0.001f;
		G_GunLockStep(client, YAW, diff, secs, yaw_rest);
		G_GunLockStep(client, PITCH, diff_pitch, secs, pitch_rest);
	}
}

#define NOCROUCH_TAUNT_COOLDOWN 3000
extern qboolean PM_GentCantCrouch(const gentity_t* gent);
extern qboolean G_DroidTauntSound(const gentity_t* ent, int taunt);
extern qboolean CG_TryPlayCustomSound(vec3_t origin, int entityNum, soundChannel_t channel, const char* sound_name,
	int custom_sound_set);

// The crouch key of a model with no crouch anim (PM_GentCantCrouch: protocol droid, R2/R5, gonk...; pmove keeps it
// standing at full height) plays a taunt instead, as the jump key of a model that can't jump does in MP (G_NoJumpTaunt):
// the model's own taunt-like anim when it has one, and its taunt sound (*taunt / *anger / *victory / *gloat, the
// sound-less droids their own chatter). The player (or the NPC the player controls), once per press, at most every
// NOCROUCH_TAUNT_COOLDOWN ms.
static void G_NoCrouchTaunt(gentity_t* ent, const usercmd_t* ucmd)
{
	// BOTH_TALK1: the protocol droid's gesturing (its only taunt-like anim; long, so on the torso only)
	static const int taunt_anims[] = { BOTH_ENGAGETAUNT, BOTH_GESTURE1, TORSO_HANDSIGNAL4, BOTH_ALERT1, BOTH_STAND1TO2, BOTH_TALK1 };
	static qboolean held = qfalse;
	static int next_time = 0;
	gclient_t* client = ent->client;
	const qboolean pressed = ucmd->upmove < 0 ? qtrue : qfalse;
	const qboolean was_held = held;

	held = pressed;

	if (!pressed || was_held || !client)
	{
		return;
	}
	if (next_time > level.time && next_time - level.time <= NOCROUCH_TAUNT_COOLDOWN) // (a time from another level is stale)
	{
		return;
	}
	if (!PM_GentCantCrouch(ent))
	{
		return;
	}
	if (client->ps.stats[STAT_HEALTH] <= 0
		|| client->ps.pm_type != PM_NORMAL
		|| client->ps.groundEntityNum == ENTITYNUM_NONE
		|| client->ps.weaponTime > 0
		|| client->moveType == MT_FLYSWIM
		|| client->NPC_class == CLASS_VEHICLE
		|| ent->waterlevel >= 2
		|| G_IsRidingVehicle(ent))
	{
		return;
	}

	for (const int anim : taunt_anims)
	{
		if (PM_HasAnimation(ent, anim))
		{
			const qboolean standing = client->ps.velocity[0] * client->ps.velocity[0]
				+ client->ps.velocity[1] * client->ps.velocity[1] < 100.0f ? qtrue : qfalse;
			NPC_SetAnim(ent, standing && anim != BOTH_TALK1 ? SETANIM_BOTH : SETANIM_TORSO, anim,
				SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			break;
		}
	}

	// droids: their own chatter (G_DroidTauntSound, g_cmds.cpp); everyone else the model's taunt sound
	if (!G_DroidTauntSound(ent, -1)
		&& !CG_TryPlayCustomSound(nullptr, ent->s.number, CHAN_VOICE, va("*taunt%d.wav", Q_irand(1, 5)), CS_TRY_ALL)
		&& !CG_TryPlayCustomSound(nullptr, ent->s.number, CHAN_VOICE, va("*anger%d.wav", Q_irand(1, 3)), CS_TRY_ALL)
		&& !CG_TryPlayCustomSound(nullptr, ent->s.number, CHAN_VOICE, va("*victory%d.wav", Q_irand(1, 3)), CS_TRY_ALL))
	{
		CG_TryPlayCustomSound(nullptr, ent->s.number, CHAN_VOICE, va("*gloat%d.wav", Q_irand(1, 3)), CS_TRY_ALL);
	}
	next_time = level.time + NOCROUCH_TAUNT_COOLDOWN;
}

extern qboolean G_JoltRagLeadBox(const gentity_t* ent, vec3_t mins, vec3_t maxs);
extern qboolean G_JoltRagged(const gentity_t* ent);
extern qboolean G_JoltRagLed(const gentity_t* ent);
extern void G_JoltRagBox(gentity_t* ent, qboolean fresh);

static void ClientThink_real(gentity_t* ent, usercmd_t* ucmd)
{
	gclient_t* client = nullptr;
	pmove_t pm = {};
	vec3_t old_origin = {};
	int old_event_sequence = 0;
	int msec = 0;
	qboolean in_spin_flip_attack = PM_AdjustAnglesForSpinningFlip(ent, ucmd, qfalse);
	qboolean controlled_by_player = qfalse;
	Vehicle_t* p_veh = nullptr;

	qboolean HoldingStun = ent->client->ps.communicatingflags & 1 << CF_STUNNING ? qtrue : qfalse;

	if (ent->client->NPC_class == CLASS_VEHICLE)
	{
		p_veh = ent->m_pVehicle;
	}

	// weapon variants (2026-10-31): gunner NPCs each get their own gun (SJE guns), before the move fires it
	G_WeaponVariantThink(ent);

	//Don't let the player do anything if in a camera
	if (ent->s.eFlags & EF_HELD_BY_RANCOR
		|| ent->s.eFlags & EF_HELD_BY_WAMPA)
	{
		G_HeldByMonster(ent, &ucmd);
	}

	if (ent->client->ps.Manual_m_blockingTime <= level.time && ent->client->ps.Manual_m_blockingTime > 0)
	{
		ent->client->ps.userInt3 &= ~(1 << FLAG_BLOCKING);
		ent->client->ps.Manual_m_blockingTime = 0;
	}

	if (ent->client->ps.powerups[PW_GALAK_SHIELD] && !droideka_npc(ent))
	{
		if (ent->client->ps.weapon == WP_SABER)
		{
			Ent_CheckBarrierIsAllowed_WithSaber(ent);
		}
		else
		{
			Ent_CheckBarrierIsAllowed(ent);
		}
	}

	if (ent->s.number == 0)
	{
		extern cvar_t* g_skippingcin;

		if (ent->s.eFlags & EF_LOCKED_TO_WEAPON)
		{
			G_UpdateEmplacedWeaponData(ent);
			RunEmplacedWeapon(ent, &ucmd);
		}
		if (ent->client->ps.saberLockTime > level.time && ent->client->ps.saberLockEnemy != ENTITYNUM_NONE)
		{
			NPC_SetLookTarget(ent, ent->client->ps.saberLockEnemy, level.time + 1000);
		}
		if (ent->client->renderInfo.lookTargetClearTime < level.time
			//NOTE: here this is used as a debounce, not an actual timer
			&& ent->health > 0 //must be alive
			&& (!ent->enemy || ent->client->ps.saberMove != LS_A_BACKSTAB)
			&& (!ent->enemy || ent->client->ps.saberMove != LS_A_BACKSTAB_B))
			//don't update if in backstab unless don't currently have an enemy
		{
			//NOTE: doesn't keep updating to nearest enemy once you're dead
			int newLookTarget = 0;
			if (!G_ValidateLookEnemy(ent, ent->enemy))
			{
				ent->enemy = nullptr;
			}
			//FIXME: make this a little prescient?
			G_ChooseLookEnemy(ent, ucmd);
			if (ent->enemy)
			{
				//target
				newLookTarget = ent->enemy->s.number;
				//so we don't change our minds in the next 1 second
				ent->client->renderInfo.lookTargetClearTime = level.time + 1000;
				ent->client->renderInfo.lookMode = LM_ENT;
			}
			else
			{
				//no target
				//FIXME: what about sightalerts and missiles?
				newLookTarget = ENTITYNUM_NONE;
				newLookTarget = G_FindLocalInterestPoint(ent);
				if (newLookTarget != ENTITYNUM_NONE)
				{
					//found something of interest
					ent->client->renderInfo.lookMode = LM_INTEREST;
				}
				else
				{
					//okay, no interesting things and no enemies, so look for items
					newLookTarget = G_FindLookItem(ent);
					ent->client->renderInfo.lookMode = LM_ENT;
				}
			}
			if (ent->client->renderInfo.lookTarget != newLookTarget)
			{
				//transitioning
				NPC_SetLookTarget(ent, newLookTarget, level.time + 1000);
			}
		}
		if (in_camera)
		{
			WP_SaberBlasterCinematicThink(ent); // Kyle leaves SS_BLASTER for the cutscene (DH 2026-10-27)

			// watch the code here, you MUST "return" within this IF(), *unless* you're stopping the cinematic skip.
			//
			if (ClientCinematicThink(ent->client))
			{
				if (g_skippingcin->integer) // already doing cinematic skip?
				{
					// yes...   so stop skipping...
					G_StopCinematicSkip();
				}
				else
				{
					// no... so start skipping...
					G_StartCinematicSkip();
					return;
				}
			}
			else
			{
				return;
			}
		}
		// If he's riding the vehicle...
		else if (ent->s.m_iVehicleNum != 0 && ent->health > 0)
		{
		}
		else
		{
			if (g_skippingcin->integer)
			{
				//We're skipping the cinematic and it's over now
				gi.cvar_set("timescale", "1");
				gi.cvar_set("skippingCinematic", "0");
			}
			if (ent->client->ps.pm_type == PM_DEAD && cg.missionStatusDeadTime < level.time)
			{
				//mission status screen is up because player is dead, stop all scripts
				stop_icarus = qtrue;
			}
		}

		if (!in_camera &&
			!PM_SaberInTransitionAny(ent->client->ps.saberMove) //not going to/from/between an attack anim
			&& !PM_SaberInAttack(ent->client->ps.saberMove) //not in attack anim
			&& ent->client->ps.weaponTime <= 0 && //not waiting for a weapon anim to finish
			g_entities[0].nearAllies != ENTITYNUM_NONE && //player has allies
			!(ent->client->ps.userInt3 & 1 << FLAG_ATTACKFAKE) && //not fake attacking
			!(ent->client->ps.communicatingflags & 1 << CF_SABERLOCKING) && //not saber locking
			ucmd->buttons & BUTTON_USE && //using
			g_entities[0].calloutTime <= level.time) //callout timer is up
		{
			CommandNPCtoAttack(&g_entities[0], &g_entities[g_entities[0].nearAllies]);
		}

		if (cg.zoomMode == 2)
		{
			// Any kind of movement when the player is NOT ducked when the disruptor gun is zoomed will cause us to auto-magically un-zoom
			if ((ucmd->forwardmove || ucmd->rightmove)
				&& ucmd->upmove >= 0 //crouching-moving is ok
				&& !(ucmd->buttons & BUTTON_USE) /*leaning is ok*/
				|| ucmd->upmove > 0) //jumping not allowed
			{
				// already zooming, so must be wanting to turn it off
				G_Sound(ent, G_SoundIndex("sound/weapons/disruptor/zoomend.wav"));
				cg.zoomMode = 0;
				cg.zoomTime = cg.time;
				cg.zoomLocked = qfalse;
			}
		}

		if ((player_locked
			|| PlayerAffectedByStasis()
			|| ent->client->ps.eFlags & EF_FORCE_GRIPPED
			|| ent->client->ps.eFlags & EF_FORCE_DRAINED
			|| ent->client->ps.eFlags & EF_FORCE_GRASPED
			|| ent->client->ps.legsAnim == BOTH_PLAYER_PA_1
			|| ent->client->ps.legsAnim == BOTH_PLAYER_PA_2
			|| ent->client->ps.legsAnim == BOTH_PLAYER_PA_3)
			&& ent->client->ps.pm_type < PM_DEAD) // unless dead
		{
			//lock out player control
			if (!player_locked && !PlayerAffectedByStasis())
			{
				VectorClearM(ucmd->angles);
			}
			ucmd->forwardmove = 0;
			ucmd->rightmove = 0;
			ucmd->buttons = 0;
			ucmd->upmove = 0;
			PM_AdjustAnglesToGripper(ent, ucmd);
		}
		if (ent->client->ps.leanofs)
		{
			//no shooting while leaning
			ucmd->buttons &= ~(BUTTON_ATTACK);
			if (ent->client->ps.weapon != WP_DISRUPTOR)
			{
				//can still zoom around corners
				ucmd->buttons &= ~(BUTTON_ALT_ATTACK);
			}
		}
	}
	else
	{
		if (ent->s.eFlags & EF_LOCKED_TO_WEAPON)
		{
			G_UpdateEmplacedWeaponData(ent);
		}
		if (player && player->client && player->client->ps.viewEntity == ent->s.number)
		{
			controlled_by_player = qtrue;
			int sav_weapon = ucmd->weapon;
			memcpy(ucmd, &player->client->usercmd, sizeof(usercmd_t));
			ucmd->weapon = sav_weapon;
			ent->client->usercmd = *ucmd;
		}

		// Transfer over our driver's commands to us (the vehicle).
		if (ent->owner && ent->client->NPC_class == CLASS_VEHICLE)
		{
			memcpy(ucmd, &ent->owner->client->usercmd, sizeof(usercmd_t));
			ucmd->buttons &= ~BUTTON_USE; //Vehicles NEVER try to use ANYTHING!!!
			// (2026-12-14) but the vehicle keeps the NPC clock (NPC.c: level.time - 50), not the driver's: his command time
			// came from the client and moved the ship 45..58 ms worth per 50 ms server frame - the cgame spreads every frame
			// over 50 ms, so the flight sped up and slowed down by up to 15 % twenty times a second.
			ucmd->serverTime = level.time - 50;
			//ucmd->weapon = ent->client->ps.weapon;	// but keep our weapon.
			ent->client->usercmd = *ucmd;
		}

		G_NPCMunroMatchPlayerWeapon(ent);
	}

	CG_DamagedBreathPuffs(ent);

	// If we are a vehicle, update ourself.
	if (p_veh
		&& (p_veh->m_pVehicleInfo->Inhabited(p_veh)
			|| p_veh->m_iBoarding != 0
			|| p_veh->m_pVehicleInfo->type != VH_ANIMAL))
	{
		p_veh->m_pVehicleInfo->Update(p_veh, ucmd);
	}
	else
	{
		//this is any client that is not a vehicle (OR: is a vehicle and it not being ridden, is not being boarded, or is a TaunTaun...!
		if (ent->client->NPC_class == CLASS_GONK ||
			ent->client->NPC_class == CLASS_MOUSE ||
			ent->client->NPC_class == CLASS_R2D2 ||
			ent->client->NPC_class == CLASS_R5D2)
		{
			//no jumping or strafing in these guys
			ucmd->upmove = ucmd->rightmove = 0;
		}
		else if (ent->client->NPC_class == CLASS_ATST || ent->client->NPC_class == CLASS_RANCOR)
		{
			//no jumping in atst
			if (ent->client->ps.pm_type != PM_NOCLIP)
			{
				ucmd->upmove = 0;
			}
			if (ent->client->ps.groundEntityNum != ENTITYNUM_NONE)
			{
				//ATST crushes anything underneath it
				gentity_t* under = &g_entities[ent->client->ps.groundEntityNum];
				if (under && under->health && under->takedamage)
				{
					vec3_t down = { 0, 0, -1 };
					//FIXME: we'll be doing traces down from each foot, so we'll have a real impact origin
					G_Damage(under, ent, ent, down, under->currentOrigin, 100, 0, MOD_CRUSH);
				}
				//so they know to run like hell when I get close
				//FIXME: project this in the direction I'm moving?
				if (ent->client->NPC_class != CLASS_RANCOR && !Q_irand(0, 10))
				{
					//not so often...
					AddSoundEvent(ent, ent->currentOrigin, ent->maxs[1] * 5, AEL_DANGER, qfalse, qtrue);
					AddSightEvent(ent, ent->currentOrigin, ent->maxs[1] * 5, AEL_DANGER, 100);
				}
			}
		}
		else if (ent->client->ps.groundEntityNum < ENTITYNUM_WORLD && !ent->client->ps.forceJumpCharge)
		{
			//standing on an entity and not currently force jumping
			gentity_t* groundEnt = &g_entities[ent->client->ps.groundEntityNum];
			if (groundEnt && groundEnt->client)
			{
				// If you landed on a speeder or animal vehicle...
				if (groundEnt->client && groundEnt->client->NPC_class == CLASS_VEHICLE)
				{
					if (ent->client->NPC_class != CLASS_VEHICLE)
					{
						//um... vehicles shouldn't ride other vehicles, mmkay?
						if (groundEnt->m_pVehicle->m_pVehicleInfo->type == VH_ANIMAL && PM_HasAnimation(
							ent, BOTH_VT_IDLE)
							|| groundEnt->m_pVehicle->m_pVehicleInfo->type == VH_SPEEDER && PM_HasAnimation(
								ent, BOTH_VS_IDLE))
						{
							//groundEnt->m_pVehicle->m_iBoarding = -3;	// Land From Behind
							groundEnt->m_pVehicle->m_pVehicleInfo->Board(groundEnt->m_pVehicle, ent);
						}
					}
				}
				else if (groundEnt->client && groundEnt->client->NPC_class == CLASS_SAND_CREATURE
					&& G_HasKnockdownAnims(ent))
				{
					//step on a sand creature = *you* fall down
					G_Knockdown(ent, groundEnt, vec3_origin, 300, qtrue);
				}
				else if (groundEnt->client && groundEnt->client->NPC_class == CLASS_RANCOR)
				{
					//step on a Rancor, it bucks & throws you off
					if ((groundEnt->client->ps.legsAnim != BOTH_ATTACK3 && groundEnt->client->ps.legsAnim != BOTH_ATTACK3_BDROID)
						&& (groundEnt->client->ps.legsAnim != BOTH_ATTACK4 && groundEnt->client->ps.legsAnim != BOTH_ATTACK3_BDROID)
						&& groundEnt->client->ps.legsAnim != BOTH_BUCK_RIDER)
					{
						//don't interrupt special anims
						vec3_t throwDir = {}, right = {};
						AngleVectors(groundEnt->currentAngles, throwDir, right, nullptr);
						VectorScale(throwDir, -1, throwDir);
						VectorMA(throwDir, Q_flrand(-0.5f, 0.5f), right, throwDir);
						throwDir[2] = 0.2f;
						VectorNormalize(throwDir);
						if (!(ent->flags & FL_NO_KNOCKBACK))
						{
							G_Throw(ent, throwDir, Q_flrand(50, 200));
						}
						if (G_HasKnockdownAnims(ent))
						{
							G_Knockdown(ent, groundEnt, vec3_origin, 300, qtrue);
						}
						NPC_SetAnim(groundEnt, SETANIM_BOTH, BOTH_BUCK_RIDER,
							SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
				}
				else if (groundEnt->client->ps.groundEntityNum != ENTITYNUM_NONE &&
					groundEnt->health > 0 && !PM_InRoll(&groundEnt->client->ps)
					&& !(groundEnt->client->ps.eFlags & EF_LOCKED_TO_WEAPON)
					&& !(groundEnt->client->ps.eFlags & EF_HELD_BY_RANCOR)
					&& !(groundEnt->client->ps.eFlags & EF_HELD_BY_WAMPA)
					&& !(groundEnt->client->ps.eFlags & EF_HELD_BY_SAND_CREATURE)
					&& !in_spin_flip_attack)

				{
					//landed on a live client who is on the ground, jump off them and knock them down
					qboolean forceKnockdown = qfalse;

					// If in a vehicle when land on someone, always knockdown.
					if (p_veh)
					{
						forceKnockdown = qtrue;
					}
					else if (ent->s.number
						&& ent->NPC
						&& ent->client->ps.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0) //ent->s.weapon == WP_SABER )
					{
						//force-jumper landed on someone
						//don't jump off, too many ledges, plus looks weird
						if (groundEnt->client->playerTeam != ent->client->playerTeam)
						{
							//don't knock down own guys
							forceKnockdown = static_cast<qboolean>(Q_irand(0, RANK_CAPTAIN + 4) < ent->NPC->rank);
						}
						//now what... push the groundEnt out of the way?
						if (!ent->client->ps.velocity[0]
							&& !ent->client->ps.velocity[1])
						{
							//not moving, shove us a little
							vec3_t slideFwd = {};
							AngleVectors(ent->client->ps.viewangles, slideFwd, nullptr, nullptr);
							slideFwd[2] = 0.0f;
							VectorNormalize(slideFwd);
							ent->client->ps.velocity[0] = slideFwd[0] * 10.0f;
							ent->client->ps.velocity[1] = slideFwd[1] * 10.0f;
						}
						//slide for a little
						ent->client->ps.pm_flags |= PMF_TIME_NOFRICTION;
						ent->client->ps.pm_time = 100;
					}
					else if (ent->health > 0)
					{
						if (!PM_InRoll(&ent->client->ps)
							&& !PM_FlippingAnim(ent->client->ps.legsAnim))
						{
							if (ent->s.number && ent->s.weapon == WP_SABER)
							{
								ent->client->ps.forceJumpCharge = 320; //FIXME: calc this intelligently?
							}
							else if (!ucmd->upmove)
							{
								//if not ducking (which should cause a roll), then jump
								ucmd->upmove = 127;
							}
							if (!ucmd->forwardmove && !ucmd->rightmove)
							{
								//  If not moving, don't want to jump straight up
								//FIXME: trace for clear di?
								if (!Q_irand(0, 3))
								{
									ucmd->forwardmove = 127;
								}
								else if (!Q_irand(0, 3))
								{
									ucmd->forwardmove = -127;
								}
								else if (!Q_irand(0, 1))
								{
									ucmd->rightmove = 127;
								}
								else
								{
									ucmd->rightmove = -127;
								}
							}
							if (!ent->s.number && ucmd->upmove < 0)
							{
								//player who should roll- force it
								int rollAnim = BOTH_ROLL_F;
								if (ucmd->forwardmove >= 0)
								{
									rollAnim = BOTH_ROLL_F;
								}
								else if (ucmd->forwardmove < 0)
								{
									rollAnim = BOTH_ROLL_B;
								}
								else if (ucmd->rightmove > 0)
								{
									rollAnim = BOTH_ROLL_R;
								}
								else if (ucmd->rightmove < 0)
								{
									rollAnim = BOTH_ROLL_L;
								}
								NPC_SetAnim(ent, SETANIM_BOTH, rollAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								G_AddEvent(ent, EV_ROLL, 0);
								ent->client->ps.saberMove = LS_NONE;
							}
						}
					}
					else
					{
						//a corpse?  Shit
						//Hmm, corpses should probably *always* knockdown...
						forceKnockdown = qtrue;
						ent->clipmask &= ~CONTENTS_BODY;
					}
					//FIXME: need impact sound event
					GEntity_PainFunc(groundEnt, ent, ent, groundEnt->currentOrigin, 0, MOD_CRUSH);
					if (!forceKnockdown
						&& (groundEnt->client->NPC_class == CLASS_DESANN ||
							groundEnt->client->NPC_class == CLASS_SITHLORD
							|| groundEnt->client->NPC_class == CLASS_VADER)
						&& ent->client->NPC_class != CLASS_LUKE)
					{
						//can't knock down desann unless you're luke
						//FIXME: should he smack you away like Galak Mech?
					}
					else if (forceKnockdown //forced
						|| ent->client->NPC_class == CLASS_DESANN
						|| ent->client->NPC_class == CLASS_SITHLORD
						|| ent->client->NPC_class == CLASS_VADER //desann always knocks people down
						|| (groundEnt->s.number && (groundEnt->s.weapon != WP_SABER || !groundEnt->NPC || groundEnt->NPC
							->rank < Q_irand(RANK_CIVILIAN, RANK_CAPTAIN + 1))
							//an NPC who is either not a saber user or passed the rank-based probability test
							|| (!ent->s.number || G_ControlledByPlayer(groundEnt)) && !Q_irand(0, 3) && cg.
							renderingThirdPerson && !cg.zoomMode) //or a player in third person, 25% of the time
						&& groundEnt->client->playerTeam != ent->client->playerTeam //and not on the same team
						&& ent->client->ps.legsAnim != BOTH_JUMPATTACK6
						&& ent->client->ps.legsAnim != BOTH_GRIEVOUS_LUNGE) //not in the sideways-spinning jump attack
					{
						int knockAnim = BOTH_KNOCKDOWN1;
						if (PM_CrouchAnim(groundEnt->client->ps.legsAnim))
						{
							//knockdown from crouch
							knockAnim = BOTH_KNOCKDOWN4;
						}
						else
						{
							vec3_t gEFwd = {}, gEAngles = { 0, groundEnt->client->ps.viewangles[YAW], 0 };
							AngleVectors(gEAngles, gEFwd, nullptr, nullptr);
							if (DotProduct(ent->client->ps.velocity, gEFwd) > 50)
							{
								//pushing him forward
								knockAnim = BOTH_KNOCKDOWN3;
							}
						}
						NPC_SetAnim(groundEnt, SETANIM_BOTH, knockAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
				}
			}
		}
	}

	client = ent->client;

	// mark the time, so the connection sprite can be removed
	client->lastCmdTime = level.time;
	client->pers.lastCommand = *ucmd;

	// sanity check the command time to prevent speedup cheating
	if (ucmd->serverTime > level.time + 200)
	{
		ucmd->serverTime = level.time + 200;
	}
	if (ucmd->serverTime < level.time - 1000)
	{
		ucmd->serverTime = level.time - 1000;
	}

	msec = ucmd->serverTime - client->ps.commandTime;
	if (msec < 1)
	{
		msec = 1;
	}
	if (msec > 200)
	{
		msec = 200;
	}

	if (client->noclip)
	{
		client->ps.pm_type = PM_NOCLIP;
	}
	else if (client->ps.stats[STAT_HEALTH] <= 0)
	{
		client->ps.pm_type = PM_DEAD;
	}
	else
	{
		client->ps.pm_type = PM_NORMAL;
	}

	//FIXME: if global gravity changes this should update everyone's personal gravity...
	if (!(ent->svFlags & SVF_CUSTOM_GRAVITY))
	{
		if (client->inSpaceIndex && client->inSpaceIndex != ENTITYNUM_NONE)
		{
			//in space, so no gravity...
			client->ps.gravity = 0.0f;
		}
		else if (ent->m_pVehicle && client->ps.hyperSpaceTime
			&& level.time - client->ps.hyperSpaceTime < HYPERSPACE_TIME)
		{
			//a ship going to hyperspace flies dead straight, also when the jump starts over a planet. (In MP the
			//fighter code zeroes the gravity inside pmove; here this runs after it and put the full gravity
			//back: the ship sank out of the bottom of the trigger_hyperspace and was never teleported.)
			client->ps.gravity = 0.0f;
		}
		else
		{
			if (client->ps.eFlags2 & EF2_SHIP_DEATH)
			{
				//float there
				VectorClear(client->ps.velocity);
				client->ps.gravity = 1.0f;
			}
			else
			{
				client->ps.gravity = g_gravity->value;
			}
		}
	}

	// Activate the Blocking flags
	if ((ent->NPC == nullptr) &&
		((ent->s.number < MAX_CLIENTS) || (G_ControlledByPlayer(ent) == qtrue)) &&
		(client->ps.weapon == WP_SABER) &&
		(PM_SaberInMassiveBounce(client->ps.torsoAnim) == qfalse) &&
		(PM_SaberInBashedAnim(client->ps.torsoAnim) == qfalse) &&
		(PM_Saberinstab(client->ps.saberMove) == qfalse))
	{
		if (manual_running_and_saberblocking(ent))
		{
			if (!((client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0))
			{
				client->ps.ManualBlockingFlags |= 1 << MBF_HOLDINGBLOCK;
				client->ps.userInt3 |= 1 << FLAG_BLOCKING;
				client->ps.ManualBlockingTime = level.time; //Blocking time 1 on
			}
		}
		else if (manual_saberblocking(ent))
		{// only block if not running
			if (!((client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0))
			{
				client->ps.ManualBlockingFlags |= 1 << MBF_HOLDINGBLOCK;
				client->ps.userInt3 |= 1 << FLAG_BLOCKING;
				client->ps.ManualBlockingTime = level.time; //Blocking time 1 on

				if (client->ps.weapon == WP_SABER && !client->ps.SaberActive() &&
					client->NPC_class != CLASS_YODA &&
					!manual_running_and_saberblocking(ent)) // not yoda he can block lightning with a saber off in his hand
				{
					//return qfalse;
					client->ps.SaberActivate();
				}
			}

			if (client->usercmd.buttons & BUTTON_WALKING)
			{
				if (!(client->ps.ManualBlockingFlags & 1 << MBF_BLOCKWALKING) && (ucmd->forwardmove || ucmd->rightmove))
				{
					client->ps.ManualBlockingFlags |= 1 << MBF_BLOCKWALKING;
				}
				client->usercmd.buttons &= ~BUTTON_WALKING;
			}

			if (client->usercmd.buttons & BUTTON_ATTACK)
			{
				if (!(client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCKANDATTACK))
				{
					client->ps.ManualBlockingFlags |= 1 << MBF_HOLDINGBLOCKANDATTACK;
					client->ps.Manual_m_blockingTime = level.time;
				}
				client->usercmd.buttons &= ~BUTTON_ATTACK;

				// --------------------------------------------------------------
				// PERFECT BLOCKING WINDOW (difficulty‑based)
				// --------------------------------------------------------------
				// 2026-11-10: the window comes from g_SaberPerfectBlockingTimerEasy / Normal / Hard (500 / 200 / 80,
				// the same in SJE + MD 9, SP + MP), and a press too soon after one that parried nothing opens no
				// window (mash lockout, WP_SaberPerfectBlockPress in wp_saberblocking.cpp).
				const int window = g_spskill->integer <= 0 ? g_SaberPerfectBlockingTimerEasy->integer
					: g_spskill->integer == 1 ? g_SaberPerfectBlockingTimerNormal->integer
					: g_SaberPerfectBlockingTimerHard->integer;

				if (client->ps.ManualblockStartTime <= 0)
				{
					client->ps.ManualblockStartTime = level.time;

					if (WP_SaberPerfectBlockPress(ent, window))
					{
						client->ps.ManualBlockingFlags |= (1 << MBF_PERFECTBLOCKING);
					}
					else
					{
						client->ps.ManualBlockingFlags &= ~(1 << MBF_PERFECTBLOCKING);
					}
				}
				else
				{
					if (((client->ps.ManualBlockingFlags & (1 << MBF_PERFECTBLOCKING)) != 0) &&
						(level.time - client->ps.ManualblockStartTime >= window))
					{
						client->ps.ManualBlockingFlags &= ~(1 << MBF_PERFECTBLOCKING);
					}
				}

				if (client->ps.pm_flags & PMF_ACCURATE_MISSILE_BLOCK_HELD)
				{
					// started function
					if (client->ps.BoltblockStartTime <= 0) //fresh start
					{
						// They just pressed block. Mark the time...
						client->ps.BoltblockStartTime = level.time; //start the timer

						if (!(client->ps.ManualBlockingFlags & 1 << MBF_ACCURATEMISSILEBLOCKING))
						{
							client->ps.ManualBlockingFlags |= 1 << MBF_ACCURATEMISSILEBLOCKING; // activate the function
						}
					}
					else if (client->ps.ManualBlockingFlags & 1 << MBF_ACCURATEMISSILEBLOCKING &&
						level.time - client->ps.BoltblockStartTime >= 3000)
					{
						// Been holding block for too long....let go.
						client->ps.ManualBlockingFlags &= ~(1 << MBF_ACCURATEMISSILEBLOCKING);
					}
				}
				else
				{
					// not doing it so reset
					client->ps.BoltblockStartTime = 0;
					client->ps.ManualBlockingFlags &= ~(1 << MBF_ACCURATEMISSILEBLOCKING);
				}
			}
			else
			{
				// No longer pressed, but we still need to make sure they are not spamming.
				client->ps.ManualblockStartTime = 0;
				client->ps.ManualBlockingFlags &= ~(1 << MBF_HOLDINGBLOCKANDATTACK);
				client->ps.ManualBlockingFlags &= ~(1 << MBF_PERFECTBLOCKING);
				client->ps.ManualBlockingFlags &= ~(1 << MBF_ACCURATEMISSILEBLOCKING);
			}
		}
		else
		{
			client->ps.ManualBlockingFlags &= ~(1 << MBF_HOLDINGBLOCK);
			client->ps.ManualBlockingFlags &= ~(1 << MBF_HOLDINGBLOCKANDATTACK);
			client->ps.ManualBlockingFlags &= ~(1 << MBF_PERFECTBLOCKING);
			client->ps.ManualBlockingFlags &= ~(1 << MBF_ACCURATEMISSILEBLOCKING);
			client->ps.userInt3 &= ~(1 << FLAG_BLOCKING);
			client->ps.ManualBlockingTime = 0; //Blocking time 1 on
			client->ps.Manual_m_blockingTime = 0;
			client->ps.ManualBlockingFlags &= ~(1 << MBF_BLOCKWALKING);
		}
	}

	if (manual_meleeblocking(ent))
	{
		if (client->ps.MeleeblockStartTime <= 0 && level.time - client->ps.MeleeblockLastStartTime >= 1000)
		{
			// They just pressed block. Mark the time... 3000 wait between allowed presses.
			client->ps.MeleeblockStartTime = level.time; //Blocking 2
			client->ps.MeleeblockLastStartTime = level.time; //Blocking 3

			if (!(client->ps.ManualBlockingFlags & 1 << MBF_MELEEBLOCK))
			{
				client->ps.ManualBlockingFlags |= 1 << MBF_MELEEBLOCK;
			}
		}
		else
		{
			if (level.time - client->ps.MeleeblockStartTime >= 800) //Blocking 3
			{
				// When block was pressed, wait 200 before letting go of block.
				client->ps.MeleeblockStartTime = 0; //Blocking 2
				client->ps.ManualBlockingFlags &= ~(1 << MBF_MELEEBLOCK);
			}
		}
	}
	else
	{
		client->ps.ManualBlockingFlags &= ~(1 << MBF_MELEEBLOCK);
	}

	if (client->ps.ManualBlockingFlags & 1 << MBF_MISSILESTASIS)
	{
		// started function
		if (client->ps.BoltstasisStartTime <= 0) //fresh start
		{
			// They just pressed block. Mark the time...
			client->ps.BoltstasisStartTime = level.time; //start the timer
		}
		else if (client->ps.ManualBlockingFlags & 1 << MBF_MISSILESTASIS && level.time - client->ps.BoltstasisStartTime >= 3000) //3 sec
		{
			// Been holding for too long....let go.
			client->ps.ManualBlockingFlags &= ~(1 << MBF_MISSILESTASIS);
		}
	}
	else
	{
		// not doing it so reset
		client->ps.BoltstasisStartTime = 0;
		client->ps.ManualBlockingFlags &= ~(1 << MBF_MISSILESTASIS);
	}

	if (manual_melee_dodging(ent))
	{
		if (client->ps.DodgeStartTime <= 0 && level.time - client->ps.DodgeLastStartTime >= 1300)
		{
			// They just pressed block. Mark the time... 3000 wait between allowed presses.
			client->ps.DodgeStartTime = level.time; //Blocking 2
			client->ps.DodgeLastStartTime = level.time; //Blocking 3

			if (!(client->ps.ManualBlockingFlags & 1 << MBF_MELEEDODGE))
			{
				client->ps.ManualBlockingFlags |= 1 << MBF_MELEEDODGE;
			}
		}
		else
		{
			if (level.time - client->ps.DodgeStartTime >= 800) //Blocking 3
			{
				// When block was pressed, wait 200 before letting go of block.
				client->ps.DodgeStartTime = 0; //Blocking 2
				client->ps.ManualBlockingFlags &= ~(1 << MBF_MELEEDODGE);
			}
		}
	}
	else
	{
		client->ps.ManualBlockingFlags &= ~(1 << MBF_MELEEDODGE);
	}

	// NPC-only logic (no players, no player-controlled entities)
	if (ent->s.clientNum >= MAX_CLIENTS && G_ControlledByPlayer(ent) == qfalse)
	{
		// Safety: must have a client
		if (client == NULL)
		{
			return;
		}

		// Unified block stance logic
		if (NPC_Should_Block(ent) == qtrue)
		{
			// Activate stance flag if not already active
			if ((client->ps.ManualBlockingFlags & (1 << MBF_NPCBLOCKSTANCE)) == 0)
			{
				client->ps.ManualBlockingFlags |= (1 << MBF_NPCBLOCKSTANCE);

				if (d_combatinfo->integer != 0)
				{
					Com_Printf(S_COLOR_ORANGE "NPC MANUAL BLOCK activated (NPC_Should_Block)\n");
				}
			}
		}
		else
		{
			// Ensure stance flag is OFF
			client->ps.ManualBlockingFlags &= ~(1 << MBF_NPCBLOCKSTANCE);
		}

		// Saber blocking flag (unchanged logic, cleaned)
		if (Manual_NPCSaberblocking(ent) == qtrue)
		{
			if ((client->ps.ManualBlockingFlags & (1 << MBF_NPCBLOCKING)) == 0)
			{
				client->ps.ManualBlockingFlags |= (1 << MBF_NPCBLOCKING);
				client->ps.userInt3 |= (1 << FLAG_NPCBLOCKING);

				if (d_combatinfo->integer != 0)
				{
					Com_Printf(S_COLOR_ORANGE "NPC MANUAL BLOCK activated (Manual_NPCSaberblocking)\n");
				}
			}
		}
		else
		{
			client->ps.ManualBlockingFlags &= ~(1 << MBF_NPCBLOCKING);
			client->ps.userInt3 &= ~(1 << FLAG_NPCBLOCKING);
		}
	}

	if ((ent->NPC || ent->s.clientNum >= MAX_CLIENTS && !G_ControlledByPlayer(ent)) &&
		client->ps.weapon == WP_SABER &&
		client->ps.SaberActive() &&
		!PM_SaberInMassiveBounce(client->ps.torsoAnim) &&
		!PM_SaberInBashedAnim(client->ps.torsoAnim) &&
		!PM_Saberinstab(client->ps.saberMove))
	{
		if (manual_npc_saberblocking(ent))
		{
			if (!(client->ps.ManualBlockingFlags & 1 << MBF_NPCBLOCKING))
			{
				client->ps.ManualBlockingFlags |= 1 << MBF_NPCBLOCKING;
			}
		}
		else
		{
			client->ps.ManualBlockingFlags &= ~(1 << MBF_NPCBLOCKING);
		}
		if (Manual_NPCKickAbsorbing(ent))
		{
			if (!(client->ps.ManualBlockingFlags & 1 << MBF_NPCKICKBLOCK))
			{
				client->ps.ManualBlockingFlags |= 1 << MBF_NPCKICKBLOCK;
			}
		}
		else
		{
			client->ps.ManualBlockingFlags &= ~(1 << MBF_NPCKICKBLOCK);
		}
	}
	else if (ent->NPC || ent->s.clientNum >= MAX_CLIENTS && !G_ControlledByPlayer(ent))
	{
		// saber off, thrown or bashed: no kick absorb. The flag used to stay set from the last frame the saber was on,
		// so an NPC could keep absorbing kicks with its saber off (2026-11-09)
		client->ps.ManualBlockingFlags &= ~(1 << MBF_NPCKICKBLOCK);
	}

	// Activate the flags
	if (ent->s.number < MAX_CLIENTS || G_ControlledByPlayer(ent))
	{
		if ((client->ps.dashstartTime > level.time) ||
			(client->ps.dashlaststartTime > level.time))
		{
			client->ps.dashstartTime = 0;
			client->ps.dashlaststartTime = 0;
			client->ps.Dash_Count = 0;
			client->ps.communicatingflags &= ~(1 << CF_DASHING);
		}
		if ((client->ps.SaberSmashStartTime > level.time) ||
			(client->ps.SaberSmashLastStartTime > level.time))
		{
			client->ps.SaberSmashStartTime = 0;
			client->ps.SaberSmashLastStartTime = 0;
			client->ps.Smash_Count = 0;
			client->ps.communicatingflags &= ~(1 << CF_SABERSMASHING);
		}
		if (IsRespecting(ent))
		{
			client->ps.respectingtime = level.time;

			if (client->ps.respectingstartTime <= 0 && level.time - client->ps.respectinglaststartTime >= 8000)
			{
				// They just pressed respect. Mark the time... 8000 wait between allowed Respecting.
				client->ps.respectingstartTime = level.time;
				client->ps.respectinglaststartTime = level.time;

				if (!(client->ps.communicatingflags & 1 << CF_RESPECTING))
				{
					client->ps.communicatingflags |= 1 << CF_RESPECTING;
				}
			}
			else
			{
				if (level.time - client->ps.respectingstartTime >= 3000)
				{
					// When respect was pressed, wait 3000 before letting go of respect.
					client->ps.respectingstartTime = 0;
					client->ps.communicatingflags &= ~(1 << CF_RESPECTING);
				}
			}
		}
		else if (IsAnimRequiresResponce(ent))
		{
			client->ps.gesturingtime = level.time;

			if (client->ps.gesturingstartTime <= 0 && level.time - client->ps.gesturinglaststartTime >= 8000)
			{
				// They just pressed respect. Mark the time... 8000 wait between allowed Respecting.
				client->ps.gesturingstartTime = level.time;
				client->ps.gesturinglaststartTime = level.time;

				if (!(client->ps.communicatingflags & 1 << CF_GESTURING))
				{
					client->ps.communicatingflags |= 1 << CF_GESTURING;
				}
			}
			else
			{
				if (level.time - client->ps.gesturingstartTime >= 3000)
				{
					// When respect was pressed, wait 3000 before letting go of respect.
					client->ps.gesturingstartTime = 0;
					client->ps.communicatingflags &= ~(1 << CF_GESTURING);
				}
			}
		}
		else if (IsSurrenderingAnimRequiresResponce(ent))
		{
			client->ps.surrendertimeplayer = level.time;

			if (client->ps.surrenderstartTime <= 0 && level.time - client->ps.surrenderlaststartTime >= 8000)
			{
				// They just pressed surrender. Mark the time... 8000 wait between allowed surrender.
				client->ps.surrenderstartTime = level.time;
				client->ps.surrenderlaststartTime = level.time;

				if (!(client->ps.communicatingflags & 1 << CF_SURRENDERING))
				{
					client->ps.communicatingflags |= 1 << CF_SURRENDERING;
				}
			}
			else
			{
				if (level.time - client->ps.surrenderstartTime >= 3000)
				{
					// When respect was pressed, wait 3000 before letting go of respect.
					client->ps.surrenderstartTime = 0;
					client->ps.communicatingflags &= ~(1 << CF_SURRENDERING);
				}
			}
		}
		else if (IsPressingDashButton(ent) == qtrue)
		{
			if (client->ps.Dash_Count < 2)
			{
				if ((client->ps.dashstartTime <= 0) &&
					((level.time - client->ps.dashlaststartTime) >= 100))
				{
					client->ps.dashstartTime = level.time;
					client->ps.dashlaststartTime = level.time;
					client->ps.Dash_Count++;

					// fire event when Dash_Count becomes 2
					if (client->ps.Dash_Count == 2)
					{
						gentity_t* te = G_TempEntity(ent->client->ps.origin, EV_DASHTIMER);
						te->s.time = level.time;
						te->s.time2 = 2500;

						// server-side owner pointer
						te->owner = ent;

						// networked index for cgame
						te->s.otherEntityNum = ent->s.number;

						// ensure the updated entityState is linked so clients get the time/time2 and otherEntityNum
						gi.linkentity(te);
					}

					if ((client->ps.communicatingflags & (1 << CF_DASHING)) == 0)
					{
						client->ps.communicatingflags |= (1 << CF_DASHING);
					}
				}
				else if ((level.time - client->ps.dashlaststartTime) >= 10)
				{
					client->ps.dashstartTime = 0;
					client->ps.communicatingflags &= ~(1 << CF_DASHING);
				}
			}
			else
			{
				if ((client->ps.dashstartTime <= 0) &&
					((level.time - client->ps.dashlaststartTime) >= 2500))
				{
					client->ps.dashstartTime = level.time;
					client->ps.dashlaststartTime = level.time;

					if ((client->ps.communicatingflags & (1 << CF_DASHING)) == 0)
					{
						client->ps.communicatingflags |= (1 << CF_DASHING);
					}
				}
				else if ((level.time - client->ps.dashlaststartTime) >= 2500)
				{
					client->ps.dashstartTime = 0;
					client->ps.Dash_Count = 0;
					client->ps.communicatingflags &= ~(1 << CF_DASHING);
				}
			}
		}
		else if (client->ps.saberSmashTriggered == qtrue)
		{
			if (client->ps.Smash_Count < 1)
			{
				if ((client->ps.SaberSmashStartTime <= 0) &&
					((level.time - client->ps.SaberSmashLastStartTime) >= 100))
				{
					client->ps.SaberSmashStartTime = level.time;
					client->ps.SaberSmashLastStartTime = level.time;
					client->ps.Smash_Count++;

					// fire event when Smash_Count becomes 1
					if (client->ps.Smash_Count == 1)
					{
						gentity_t* te = G_TempEntity(ent->client->ps.origin, EV_SLAMTIMER);
						te->s.time = level.time;
						te->s.time2 = SABER_SMASH_COOLDOWN_MS;

						// server-side owner pointer
						te->owner = ent;

						// networked index for cgame
						te->s.otherEntityNum = ent->s.number;

						// ensure the updated entityState is linked so clients get the time/time2 and otherEntityNum
						gi.linkentity(te);
					}

					if ((client->ps.communicatingflags & (1 << CF_SABERSMASHING)) == 0)
					{
						client->ps.communicatingflags |= (1 << CF_SABERSMASHING);
					}
				}
				else if ((level.time - client->ps.SaberSmashLastStartTime) >= 10)
				{
					client->ps.SaberSmashStartTime = 0;
					client->ps.communicatingflags &= ~(1 << CF_SABERSMASHING);
				}
			}
			else
			{
				if ((client->ps.SaberSmashStartTime <= 0) &&
					((level.time - client->ps.SaberSmashLastStartTime) >= SABER_SMASH_COOLDOWN_MS))
				{
					client->ps.SaberSmashStartTime = level.time;
					client->ps.SaberSmashLastStartTime = level.time;

					if ((client->ps.communicatingflags & (1 << CF_SABERSMASHING)) == 0)
					{
						client->ps.communicatingflags |= (1 << CF_SABERSMASHING);
					}
				}
				else if ((level.time - client->ps.SaberSmashLastStartTime) >= SABER_SMASH_COOLDOWN_MS)
				{
					// cooldown fully finished: reset everything, including trigger
					client->ps.SaberSmashStartTime = 0;
					client->ps.Smash_Count = 0;
					client->ps.communicatingflags &= ~(1 << CF_SABERSMASHING);
					ent->client->ps.saberSmashTriggered = qfalse;
				}
			}
		}
		else if (IsPressingKickButton(ent))
		{
			// A kick press opens a 0.5 s window for the kick / slap to start. The 1.5 s spacing between kicks starts
			// only when one really starts, so a press made while no kick can happen (mid swing, blocking, rolling,
			// knocked down...) is not used up and the next press works (DH 2026-11-23: kicks took up to 3 tries).
			if (client->ps.kickstartTime > 0
				&& (PM_KickMove(client->ps.saberMove) || PM_KickingAnim(client->ps.legsAnim) || PM_KickingAnim(client->ps.torsoAnim)))
			{
				client->ps.kicklaststartTime = level.time;
				client->ps.kickstartTime = 0;
				client->ps.communicatingflags &= ~(1 << CF_KICKING);
			}
			else if (client->ps.kickstartTime <= 0 && level.time - client->ps.kicklaststartTime >= 1500)
			{
				client->ps.kickstartTime = level.time;
				client->ps.communicatingflags |= 1 << CF_KICKING;
			}
			else if (client->ps.kickstartTime > 0 && level.time - client->ps.kickstartTime >= 500)
			{
				client->ps.kickstartTime = 0;
				client->ps.communicatingflags &= ~(1 << CF_KICKING);
			}
		}
		else if (client->ps.weapon == WP_STUN_BATON && client->usercmd.buttons & BUTTON_ALT_ATTACK && !(client->usercmd.buttons & BUTTON_BLOCK))
		{
			client->ps.grappletimeplayer = level.time;

			if (client->ps.grapplestartTime <= 0 && level.time - client->ps.grapplelaststartTime >= 3000)
			{
				// They just pressed grapple. Mark the time... 3000 wait between allowed grapple.
				client->ps.grapplestartTime = level.time;
				client->ps.grapplelaststartTime = level.time;

				if (!(client->ps.communicatingflags & 1 << CF_STUNNING))
				{
					client->ps.communicatingflags |= 1 << CF_STUNNING;
					client->usercmd.buttons &= ~(BUTTON_BLOCK); // don't allow block to be held down while stunning
				}
			}
			else
			{
				if (level.time - client->ps.grapplestartTime >= 3000)
				{
					// When grapple was pressed, wait 1500 before letting go of grapple.
					client->ps.grapplestartTime = 0;
					client->ps.communicatingflags &= ~(1 << CF_STUNNING);
				}
			}
		}
		else if (client->ps.saberLockTime > level.time)
		{
			if (!(client->ps.communicatingflags & 1 << CF_SABERLOCKING))
			{
				client->ps.communicatingflags |= 1 << CF_SABERLOCKING;
			}

			if (ucmd->rightmove > 0 || ucmd->forwardmove > 0)
			{
				if (!(client->ps.communicatingflags & 1 << CF_SABERLOCK_ADVANCE))
				{
					client->ps.communicatingflags |= 1 << CF_SABERLOCK_ADVANCE;
				}
			}
			else
			{
				client->ps.communicatingflags &= ~(1 << CF_SABERLOCK_ADVANCE);
			}
		}
		else
		{
			client->ps.communicatingflags &= ~(1 << CF_SABERLOCK_ADVANCE);
			client->ps.communicatingflags &= ~(1 << CF_SABERLOCKING);
			client->ps.communicatingflags &= ~(1 << CF_SURRENDERING);
			client->ps.communicatingflags &= ~(1 << CF_RESPECTING);
			client->ps.communicatingflags &= ~(1 << CF_GESTURING);
			client->ps.communicatingflags &= ~(1 << CF_DASHING);
			client->ps.communicatingflags &= ~(1 << CF_KICKING);
			client->ps.communicatingflags &= ~(1 << CF_UNDERSIZEDJEDI);
			client->ps.communicatingflags &= ~(1 << CF_OVERSIZEDGUNNER);
			client->ps.communicatingflags &= ~(1 << CF_UNDERSIZEDGUNNER);
			client->ps.communicatingflags &= ~(1 << CF_SABERSMASHING);
			if (client->ps.weapon != WP_STUN_BATON ||
				(client->ps.communicatingflags |= client->ps.grapplestartTime >= 3000))
			{
				client->ps.communicatingflags &= ~(1 << CF_STUNNING);
			}
		}
	}

	if (ent->s.number == 0)
	{
		ClientAlterSpeed(ent, ucmd, controlled_by_player, 0);
	}

	//FIXME: need to do this before check to avoid walls and cliffs (or just cliffs?)
	BG_AddPushVecToUcmd(ent, ucmd);

	G_CheckClampUcmd(ent, ucmd);

	// a model with no crouch anim: the crouch key plays a taunt (pmove keeps it standing)
	if ((ent->s.number == 0 && !(ent->client->ps.viewEntity > 0 && ent->client->ps.viewEntity < ENTITYNUM_WORLD))
		|| controlled_by_player)
	{
		G_NoCrouchTaunt(ent, ucmd);
	}

	WP_SaberBlasterThink(ent, ucmd); // SS_BLASTER (2026-10-14): left hand pistol, filters alt attack

	WP_ForcePowersUpdate(ent, ucmd);

	if (client->ps.blockPoints < BLOCK_POINTS_MAX)
	{
		WP_BlockPointsUpdate(ent);
	}

	//if we have the saber in hand, check for starting a block to reflect shots
	if (ent->s.number < MAX_CLIENTS || ent->NPC && G_JediInNormalAI(ent)) //NPC jedi not in a special AI mode
	{
		wp_saber_start_missile_block_check(ent, ucmd);
	}

	// Update the position of the saber, and check to see if we're throwing it
	if (client->ps.saberEntityNum != ENTITYNUM_NONE)
	{
		int updates = 1;
		if (ent->NPC)
		{
			updates = 3; //simulate player update rate?
		}
		for (int update = 0; update < updates; update++)
		{
			wp_saber_update(ent, ucmd);
		}
	}

	//NEED to do this every frame, since these overrides do not go into the save/load data
	if (ent->s.m_iVehicleNum != 0 && !ent->s.number && !MatrixMode)
	{
		//FIXME: extern and read from g_vehicleInfo?
		Vehicle_t* pPlayerVeh = ent->owner->m_pVehicle;
		if (pPlayerVeh && pPlayerVeh->m_pVehicleInfo->cameraOverride)
		{
			// Vehicle Camera Overrides
			//--------------------------
			//(not the FOV: MP does not use the .veh cameraFOV, it keeps cg_fov, and the ships are made to look right with
			//that. With it - 100 for most fighters - the same ship at the same range looked a good deal smaller here.)
			cg.overrides.active |= CG_OVERRIDE_3RD_PERSON_RNG | CG_OVERRIDE_3RD_PERSON_VOF | CG_OVERRIDE_3RD_PERSON_POF;
			cg.overrides.thirdPersonRange = pPlayerVeh->m_pVehicleInfo->cameraRange;
			if (cg_fighterCamTight.integer && pPlayerVeh->m_pVehicleInfo->type == VH_FIGHTER)
			{
				//(2026-10-13) cg_fighterCamTight: a closer chase camera for the fighter's pilot, as MP
				cg.overrides.thirdPersonRange *= 0.8f;
			}
			cg.overrides.thirdPersonVertOffset = pPlayerVeh->m_pVehicleInfo->cameraVertOffset;
			cg.overrides.thirdPersonPitchOffset = pPlayerVeh->m_pVehicleInfo->cameraPitchOffset;

			if (pPlayerVeh->m_pVehicleInfo->cameraAlpha)
			{
				cg.overrides.active |= CG_OVERRIDE_3RD_PERSON_APH;
			}

			// If In A Speeder (NOT DURING TURBO)
			//------------------------------------
			if (level.time > pPlayerVeh->m_iTurboTime && pPlayerVeh->m_pVehicleInfo->type == VH_SPEEDER)
			{
				// If Using Strafe And Use Keys
				//------------------------------
				if (pPlayerVeh->m_ucmd.rightmove != 0 &&
					pPlayerVeh->m_ucmd.buttons & BUTTON_USE)
				{
					cg.overrides.active |= CG_OVERRIDE_3RD_PERSON_ANG; // Turn On Angle Offset
					cg.overrides.thirdPersonRange *= -2; // Camera In Front Of Player
					cg.overrides.thirdPersonAngle = pPlayerVeh->m_ucmd.rightmove > 0 ? 20 : -20;
				}

				// Auto Pullback Of Camera To Show Enemy
				//---------------------------------------
				else
				{
					cg.overrides.active &= ~CG_OVERRIDE_3RD_PERSON_ANG; // Turn Off Angle Offset
					if (ent->enemy)
					{
						vec3_t actorDirection = {};
						vec3_t enemyDirection = {};

						AngleVectors(ent->currentAngles, actorDirection, nullptr, nullptr);
						VectorSubtract(ent->enemy->currentOrigin, ent->currentOrigin, enemyDirection);
						float enemyDistance = VectorNormalize(enemyDirection);

						if (enemyDistance > cg.overrides.thirdPersonRange && enemyDistance < 400 && DotProduct(
							actorDirection, enemyDirection) < -0.5f)
						{
							cg.overrides.thirdPersonRange = enemyDistance;
						}
					}
				}
			}
		}
	}
	else if (client->ps.eFlags & EF_IN_ATST)
	{
		cg.overrides.active |= CG_OVERRIDE_3RD_PERSON_RNG | CG_OVERRIDE_3RD_PERSON_POF | CG_OVERRIDE_3RD_PERSON_VOF;
		cg.overrides.thirdPersonRange = 240;
		if (cg_thirdPersonAutoAlpha.integer)
		{
			if (ent->health > 0 && ent->client->ps.viewangles[PITCH] < 15 && ent->client->ps.viewangles[PITCH] > 0)
			{
				cg.overrides.active |= CG_OVERRIDE_3RD_PERSON_APH;
				if (cg.overrides.thirdPersonAlpha > 0.525f)
				{
					cg.overrides.thirdPersonAlpha -= 0.025f;
				}
				else if (cg.overrides.thirdPersonAlpha > 0.5f)
				{
					cg.overrides.thirdPersonAlpha = 0.5f;
				}
			}
			else if (cg.overrides.active & CG_OVERRIDE_3RD_PERSON_APH)
			{
				if (cg.overrides.thirdPersonAlpha > cg_thirdPersonAlpha.value)
				{
					cg.overrides.active &= ~CG_OVERRIDE_3RD_PERSON_APH;
				}
				else if (cg.overrides.thirdPersonAlpha < cg_thirdPersonAlpha.value - 0.1f)
				{
					cg.overrides.thirdPersonAlpha += 0.1f;
				}
				else if (cg.overrides.thirdPersonAlpha < cg_thirdPersonAlpha.value)
				{
					cg.overrides.thirdPersonAlpha = cg_thirdPersonAlpha.value;
					cg.overrides.active &= ~CG_OVERRIDE_3RD_PERSON_APH;
				}
			}
		}
		if (ent->client->ps.viewangles[PITCH] > 0)
		{
			cg.overrides.thirdPersonPitchOffset = ent->client->ps.viewangles[PITCH] * -0.75;
			cg.overrides.thirdPersonVertOffset = 300 + ent->client->ps.viewangles[PITCH] * -10;
			if (cg.overrides.thirdPersonVertOffset < 0)
			{
				cg.overrides.thirdPersonVertOffset = 0;
			}
		}
		else if (ent->client->ps.viewangles[PITCH] < 0)
		{
			cg.overrides.thirdPersonPitchOffset = ent->client->ps.viewangles[PITCH] * -0.75;
			cg.overrides.thirdPersonVertOffset = 300 + ent->client->ps.viewangles[PITCH] * -5;
			if (cg.overrides.thirdPersonVertOffset > 300)
			{
				cg.overrides.thirdPersonVertOffset = 300;
			}
		}
		else
		{
			cg.overrides.thirdPersonPitchOffset = 0;
			cg.overrides.thirdPersonVertOffset = 200;
		}
	}

	//play/stop any looping sounds tied to controlled movement
	G_CheckMovingLoopingSounds(ent, ucmd);

	if (ent->s.number == 0)
	{
		G_SaberTargetLock(ent, ucmd); // g_saberTargetLock: turns the view to the locked enemy while block is held
		G_VehicleTargetLock(ent, ucmd); // g_vehicleTargetLock: steers the vehicle to the locked enemy while block is held
		G_GunTargetLock(ent, ucmd); // g_gunTargetLock: pulls a gun's aim onto the enemy nearest the crosshair
	}

	//remember your last angles
	VectorCopy(client->ps.viewangles, ent->lastAngles);
	// set up for pmove
	old_event_sequence = client->ps.eventSequence;

	memset(&pm, 0, sizeof pm);

	pm.gent = ent;
	pm.ps = &client->ps;
	pm.cmd = *ucmd;
	pm.tracemask = ent->clipmask | CONTENTS_FIGUREMOVE;
	pm.trace = gi.trace;
	pm.pointcontents = gi.pointcontents;
	pm.debugLevel = g_debugMove->integer;
	pm.noFootsteps = qfalse;

	if (ent->NPC)
	{
		pm.cmd.weapon = ent->client->ps.weapon;
	}

	VectorCopy(client->ps.origin, old_origin);
	vec3_t jolt_rag_vel = {};
	VectorCopy(client->ps.velocity, jolt_rag_vel);
	// a Jolt ragdoll held up by a grip: pmove moves it with a small box, its own (its limbs) is put back after
	// (G_JoltRagLeadBox, g_ragphys.cpp: a body that had lain a while stuck in the floor and could not be lifted)
	vec3_t jolt_lead_mins = {}, jolt_lead_maxs = {};
	VectorCopy(ent->mins, jolt_lead_mins);
	VectorCopy(ent->maxs, jolt_lead_maxs);
	const qboolean jolt_lead = G_JoltRagLeadBox(ent, ent->mins, ent->maxs);

	// perform a pmove
	Pmove(&pm);
	pm.gent = nullptr;
	{
		// a body the physics moves (a Jolt ragdoll, g_ragphys.cpp) stays where its hips lie: pmove does not let it fall or
		// slide on as a box, nor brakes its speed (what a blow, a push adds to it goes to its limbs: G_JoltRagBeforeStep).
		// One held up by a grip is moved by pmove, as before.
		if (G_JoltRagged(ent) && !G_JoltRagLed(ent))
		{
			VectorCopy(old_origin, client->ps.origin);
			VectorCopy(jolt_rag_vel, client->ps.velocity);
		}
	}

	ProcessGenericCmd(ent, pm.cmd.generic_cmd);

	// save results of pmove
	if (ent->client->ps.eventSequence != old_event_sequence)
	{
		ent->eventTime = level.time;
		{
			int seq = 0;

			seq = ent->client->ps.eventSequence - 1 & MAX_PS_EVENTS - 1;
			ent->s.event = ent->client->ps.events[seq] | (ent->client->ps.eventSequence & 3) << 8;
			ent->s.eventParm = ent->client->ps.eventParms[seq];
		}
	}
	PlayerStateToEntityState(&ent->client->ps, &ent->s);

	VectorCopy(ent->currentOrigin, ent->lastOrigin);
#if 1
	// use the precise origin for linking
	VectorCopy(ent->client->ps.origin, ent->currentOrigin);
#else
	//We don't use prediction anymore, so screw this
	// use the snapped origin for linking so it matches client predicted versions
	VectorCopy(ent->s.pos.trBase, ent->currentOrigin);
#endif

	//Had to leave this in, some legacy code must still be using s.angles
	//Shouldn't interfere with interpolation of angles, should it?
	VectorCopy(ent->client->ps.viewangles, ent->currentAngles);

	VectorCopy(pm.mins, ent->mins);
	VectorCopy(pm.maxs, ent->maxs);
	if (jolt_lead)
	{
		VectorCopy(jolt_lead_mins, ent->mins); // (its own box again: G_JoltRagBox takes it on from there)
		VectorCopy(jolt_lead_maxs, ent->maxs);
	}
	G_JoltRagBox(ent, qtrue); // (a Jolt ragdoll: its box takes in its parts - g_ragphys.cpp)

	ent->waterlevel = pm.waterlevel;
	ent->watertype = pm.watertype;

	VectorCopyM(ucmd->angles, client->pers.cmd_angles);

	// execute client events
	ClientEvents(ent, old_event_sequence);

	if (pm.useEvent)
	{
		TryUse(ent);
	}

	// link entity now, after any personal teleporters have been used
	gi.linkentity(ent);
	ent->client->hiddenDist = 0;
	if (!ent->client->noclip)
	{
		G_TouchTriggersLerped(ent);
	}

	// touch other objects
	ClientImpacts(ent, &pm);

	// swap and latch button actions
	client->oldbuttons = client->buttons;
	client->buttons = ucmd->buttons;
	client->latched_buttons |= client->buttons & ~client->oldbuttons;

	// burning (wp_saber.cpp): the effect, the damage ticks, put out by rolling / water / death
	Player_CheckBurn(ent);

	// check for respawning
	if (client->ps.stats[STAT_HEALTH] <= 0)
	{
		// wait for the attack button to be pressed
		if (ent->NPC == nullptr && level.time > client->respawnTime)
		{
			// pressing attack or use is the normal respawn method
			if (ucmd->buttons & BUTTON_ATTACK)
			{
				respawn(ent);
			}
		}
		if (ent
			&& !ent->s.number
			&& ent->enemy
			&& ent->enemy != ent
			&& ent->enemy->s.number < ENTITYNUM_WORLD
			&& ent->enemy->inuse
			&& !(cg.overrides.active & CG_OVERRIDE_3RD_PERSON_ANG))
		{
			//keep facing enemy
			vec3_t deadDir = {};
			float deadYaw = 0.0f;
			VectorSubtract(ent->enemy->currentOrigin, ent->currentOrigin, deadDir);
			deadYaw = AngleNormalize180(vectoyaw(deadDir));
			if (deadYaw > ent->client->ps.stats[STAT_DEAD_YAW] + 1)
			{
				ent->client->ps.stats[STAT_DEAD_YAW]++;
			}
			else if (deadYaw < ent->client->ps.stats[STAT_DEAD_YAW] - 1)
			{
				ent->client->ps.stats[STAT_DEAD_YAW]--;
			}
			else
			{
				ent->client->ps.stats[STAT_DEAD_YAW] = deadYaw;
			}
		}
		return;
	}

	WP_SaberWearThink(ent, msec); // breakable saber staffs (wp_saberblocking.cpp)

	// perform once-a-second actions
	ClientTimerActions(ent, msec);

	if (ent->NPC && G_IsForceProjection(ent))
	{
		// a Force Projection copy fades away (NPC_spawn.cpp)
		G_ForceProjectionThink(ent);
	}

	ClientEndPowerUps(ent);

	//try some idle anims on ent if getting no input and not moving for some time
	if (ent->client->ps.weapon == WP_SABER)
	{
		G_CheckClientIdleSabers(ent, ucmd);
	}
	else
	{
		G_CheckClientIdleGuns(ent, ucmd);
	}

	if (ent->client->ps.weapon == WP_MELEE)
	{
		if (ucmd->buttons & BUTTON_GRAPPLE && !(ucmd->buttons & BUTTON_WALKING) &&
			!PM_RunningAnim(ent->client->ps.legsAnim) &&
			!PM_WalkingAnim(ent->client->ps.legsAnim)
			&& ent->client->ps.pm_type != PM_DEAD
			&& !ent->client->hookhasbeenfired)
		{
			if (ent->client->hookDebounceTime > level.time)
			{
				if (ent->client->hook)
				{
					Weapon_HookFree(ent->client->hook);
				}
			}
			else
			{
				if (ent->client->moveType == MT_FLYSWIM ||
					ent->s.groundEntityNum == ENTITYNUM_NONE ||
					JET_Flying(ent) ||
					PM_CrouchAnim(ent->client->ps.legsAnim))
				{
					Boba_FireWristMissile(ent, BOBA_MISSILE_VIBROBLADE);
				}
				else
				{
					Weapon_GrapplingHook_Fire(ent);
					ent->client->hookhasbeenfired = qtrue;
					NPC_SetAnim(ent, SETANIM_BOTH, BOTH_PULL_IMPALE_STAB, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
					G_SoundOnEnt(ent, CHAN_ITEM, "sound/weapons/grapple/hookfire.wav");
					ent->client->hookDebounceTime = level.time + 0;
				}
			}
		}
		else if (client->hook && (client->fireHeld == qfalse ||
			!(ucmd->buttons & BUTTON_GRAPPLE) ||
			ucmd->buttons & BUTTON_USE ||
			ucmd->buttons & BUTTON_BLOCK ||
			PM_RunningAnim(ent->client->ps.legsAnim) ||
			PM_WalkingAnim(ent->client->ps.legsAnim) ||
			ent->client->ps.pm_type == PM_DEAD))
		{
			Weapon_HookFree(client->hook);
		}
	}
	else if (ent->client->ps.weapon == WP_STUN_BATON && HoldingStun && !(ucmd->buttons & BUTTON_BLOCK))
	{
		if (ent->client->ps.pm_type != PM_DEAD && !ent->client->stunhasbeenfired)
		{
			if (ent->client->stunDebounceTime > level.time)
			{
				if (client->stun)
				{
					Weapon_StunFree(client->stun);
				}
			}
			else
			{
				Weapon_AltStun_Fire(ent);
				ent->client->stunhasbeenfired = qtrue;
				G_SoundOnEnt(ent, CHAN_ITEM, "sound/weapons/noghri/fire.mp3");
				ent->client->stunDebounceTime = level.time + 0;
				ucmd->buttons &= ~(BUTTON_BLOCK); // don't allow block to be held down while stunning
			}
		}
		else if (client->stun && (client->stunHeld == qfalse ||
			!HoldingStun ||
			ucmd->buttons & BUTTON_USE ||
			ent->client->ps.pm_type == PM_DEAD))
		{
			Weapon_StunFree(client->stun);
		}
	}
	else
	{
		if (client->hook && (client->fireHeld == qfalse ||
			!(ucmd->buttons & BUTTON_GRAPPLE) ||
			ucmd->buttons & BUTTON_USE ||
			PM_RunningAnim(ent->client->ps.legsAnim) ||
			PM_WalkingAnim(ent->client->ps.legsAnim) ||
			ent->client->ps.pm_type == PM_DEAD))
		{
			Weapon_HookFree(client->hook);
		}

		if (client->stun && (client->stunHeld == qfalse ||
			!HoldingStun ||
			ucmd->buttons & BUTTON_USE ||
			ucmd->buttons & BUTTON_BLOCK ||
			ent->client->ps.pm_type == PM_DEAD))
		{
			Weapon_StunFree(client->stun);
		}

		if (!(ent->client->ps.eFlags & EF_FIRING))
		{
			client->fireHeld = qfalse;
			client->stunHeld = qfalse;
		}
	}
}

/*
==================
ClientThink

A new command has arrived from the client
==================
*/
extern void PM_CheckForceUseButton(gentity_t* ent, usercmd_t* ucmd);
extern qboolean PM_GentCantJump(const gentity_t* gent);

extern qboolean CG_MDWheel_BlocksButtons();

extern void G_NPCReviveThink(gentity_t* player, usercmd_t* ucmd); // g_combat.cpp (2026-12-17)

void ClientThink(const int clientNum, usercmd_t* ucmd)
{
	gentity_t* ent = g_entities + clientNum;
	if (!ent->client)
	{
		return;
	}

	// the weapon / force wheel (cgame, cg_main.cpp) has the player's attack buttons while it is open (attack picks there),
	// and the press that closed it doesn't fire
	if (clientNum == 0 && CG_MDWheel_BlocksButtons())
	{
		ucmd->buttons &= ~(BUTTON_ATTACK | BUTTON_ALT_ATTACK);
	}

	if (clientNum == 0)
	{
		G_NPCReviveThink(ent, ucmd); // (2026-12-17: USE held next to a downed mission NPC revives it, g_combat.cpp)
	}

	qboolean restore_ucmd = qfalse;
	usercmd_t sav_ucmd = { 0 };

	if (ent->s.number < MAX_CLIENTS)
	{
		if (ent->client->ps.viewEntity > 0 && ent->client->ps.viewEntity < ENTITYNUM_WORLD)
		{
			//you're controlling another NPC
			const gentity_t* controlled = &g_entities[ent->client->ps.viewEntity];
			qboolean freed = qfalse;

			if (controlled->NPC
				&& controlled->NPC->controlledTime
				&& ent->client->ps.forcePowerLevel[FP_TELEPATHY] > FORCE_LEVEL_3)
			{
				//An NPC I'm controlling with mind trick
				if (controlled->NPC->controlledTime < level.time)
				{
					//time's up!
					G_ClearViewEntity(ent);
					freed = qtrue;
				}
				else if (ucmd->upmove > 0 || ucmd->buttons & BUTTON_BLOCK)
				{
					//jumping gets you out of it
					G_ClearViewEntity(ent);
					ucmd->upmove = 0;
					ent->aimDebounceTime = level.time + 500;
					freed = qtrue;
				}
			}
			else if (controlled->client
				&& PM_GentCantJump(controlled)
				&& controlled->client->moveType != MT_FLYSWIM)
			{
				if (ucmd->upmove > 0 || ucmd->buttons & BUTTON_BLOCK)
				{
					G_ClearViewEntity(ent);
					ucmd->upmove = 0;
					ent->aimDebounceTime = level.time + 500;
					freed = qtrue;
				}
			}
			else
			{
				if (ucmd->buttons & BUTTON_BLOCK)
				{
					G_ClearViewEntity(ent);
					ucmd->buttons = 0;
					freed = qtrue;
				}
			}

			if (!freed)
			{
				restore_ucmd = qtrue;
				memcpy(&sav_ucmd, ucmd, sizeof(usercmd_t));
				memset(ucmd, 0, sizeof(usercmd_t));

				ucmd->angles[PITCH] = ANGLE2SHORT(ent->client->ps.viewangles[PITCH]) - ent->client->ps.delta_angles[PITCH];
				ucmd->angles[YAW] = ANGLE2SHORT(ent->client->ps.viewangles[YAW]) - ent->client->ps.delta_angles[YAW];
				ucmd->angles[ROLL] = 0;

				if (controlled->NPC)
				{
					VectorClear(controlled->client->ps.moveDir);
					controlled->client->ps.speed =
						(sav_ucmd.buttons & BUTTON_WALKING)
						? controlled->NPC->stats.walkSpeed
						: controlled->NPC->stats.runSpeed;
				}
			}
			else
			{
				ucmd->angles[PITCH] = ANGLE2SHORT(ent->client->ps.viewangles[PITCH]) - ent->client->ps.delta_angles[PITCH];
				ucmd->angles[YAW] = ANGLE2SHORT(ent->client->ps.viewangles[YAW]) - ent->client->ps.delta_angles[YAW];
				ucmd->angles[ROLL] = 0;
			}
		}
		else if (ent->client->NPC_class == CLASS_ATST)
		{
			if (ucmd->upmove > 0)
			{
				GEntity_UseFunc(ent->activator, ent, ent);
				ucmd->upmove = 0;
			}
		}

		PM_CheckForceUseButton(ent, ucmd);
	}

	Vehicle_t* p_vehicle = nullptr;

	if ((p_vehicle = G_IsRidingVehicle(ent)) != nullptr)
	{
		if (p_vehicle->m_pVehicleInfo->UpdateRider(p_vehicle, ent, ucmd))
		{
			restore_ucmd = qtrue;
			memcpy(&sav_ucmd, ucmd, sizeof(usercmd_t));
			memset(ucmd, 0, sizeof(usercmd_t));

			ucmd->angles[PITCH] = sav_ucmd.angles[PITCH];
			ucmd->angles[YAW] = sav_ucmd.angles[YAW];
			ucmd->angles[ROLL] = sav_ucmd.angles[ROLL];

			ucmd->weapon = sav_ucmd.weapon;
			ucmd->buttons = sav_ucmd.buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK);
		}
	}

	ent->client->usercmd = *ucmd;

	ClientThink_real(ent, ucmd);

	if (ent->client && ent->client->NPC_class == CLASS_VEHICLE)
	{
		p_vehicle = ent->m_pVehicle;
		p_vehicle->m_pVehicleInfo->AttachRiders(p_vehicle);
	}

	if (restore_ucmd && ent->client)
	{
		memcpy(&ent->client->usercmd, &sav_ucmd, sizeof(usercmd_t));
	}

	if (ent->s.number)
	{
		P_WorldEffects(ent);
	}
}

void ClientEndPowerUps(const gentity_t* ent)
{
	if (ent == nullptr || ent->client == nullptr)
	{
		return;
	}
	// turn off any expired powerups
	for (int i = 0; i < MAX_POWERUPS; i++)
	{
		if (ent->client->ps.powerups[i] < level.time)
		{
			ent->client->ps.powerups[i] = 0;
		}
	}
}

/*
==============
ClientEndFrame

Called at the end of each server frame for each connected client
A fast client will have multiple ClientThink for each ClientEdFrame,
while a slow client may have multiple ClientEndFrame between ClientThink.
==============
*/
void ClientEndFrame(gentity_t* ent)
{
	// If the end of unit layout is displayed, don't give
	// the player any normal movement attributes
	//

	// burn from lava, etc
	P_WorldEffects(ent);

	// apply all the damage taken this frame
	P_DamageFeedback(ent);

	ent->client->ps.stats[STAT_HEALTH] = ent->health; // FIXME: get rid of ent->health...

	// the exe's level-transition save (playersave) holds STAT_WEAPONS only: keep the weapons from 32 on (the Z-6) in a
	// cvar for Player_RestoreFromPrevLevel
	if (ent->s.number == 0)
	{
		static int savedWeapons2 = -1;
		if (savedWeapons2 != ent->client->ps.stats[STAT_WEAPONS2])
		{
			savedWeapons2 = ent->client->ps.stats[STAT_WEAPONS2];
			gi.cvar_set("sje_playersave_weapons2", va("%i", savedWeapons2));
		}
	}

	G_SetClientSound(ent);
}

qboolean NPC_IsNotHavingEnoughForceSight(const gentity_t* self)
{
	if (self->client && (!(self->client->ps.forcePowersActive & 1 << FP_SEE))) //sight is not on OR
	{//force sight 2+ gives perfect aim
		return qtrue;
	}
	if (self->client && (self->client->ps.forcePowersActive & 1 << FP_SEE && self->client->ps.forcePowerLevel[FP_SEE] < FORCE_LEVEL_2)) //sight is on but lower than 3
	{//force sight 2+ gives perfect aim
		return qtrue;
	}

	return qfalse;
}