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

// NPC_combat for both games. SP's version is built on C++ classes that the MP game rewrote in C, so this file
// still holds both complete versions; was code/game/NPC_combat.cpp and codemp/game/NPC_combat.c.

#include "game/g_npcshared.h"
extern int G_DynSkill(int base); // wp_saberblocking.cpp / w_saberblocking.c (g_dynamicDifficulty)

#ifdef SP_GAME

/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///
///																																///
///																																///
///													SERENITY JEDI ENGINE														///
///										          LIGHTSABER COMBAT SYSTEM													    ///
///																																///
///						      System designed by Serenity and modded by JaceSolaris. (c) 2023 SJE   		                    ///
///								    https://www.moddb.com/mods/serenityjediengine-20											///
///																																///
/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///

//NPC_combat.cpp

#include "game/b_local.h"
#include "game/g_nav.h"
#include "game/g_navigator.h"
#include "game/wp_saber.h"
#include "game/g_functions.h"

extern void G_AddVoiceEvent(const gentity_t* self, int event, int speak_debounce_time);
extern void G_SetEnemy(gentity_t* self, gentity_t* enemy);
extern qboolean NPC_CheckLookTarget(const gentity_t* self);
extern void NPC_ClearLookTarget(const gentity_t* self);
extern void NPC_Jedi_RateNewEnemy(const gentity_t* self, const gentity_t* enemy);
extern qboolean PM_DroidMelee(int npc_class);
extern int delayedShutDown;
extern qboolean G_ValidEnemy(const gentity_t* self, const gentity_t* enemy);
extern qboolean PM_ReloadAnim(int anim);
void ChangeWeapon(const gentity_t* ent, int new_weapon);
extern void npc_check_speak(gentity_t* speaker_npc);
extern cvar_t* com_outcast;

void G_ClearEnemy(gentity_t* self)
{
	NPC_CheckLookTarget(self);

	if (self->enemy)
	{
		if (G_ValidEnemy(self, self->enemy) && self->svFlags & SVF_LOCKEDENEMY)
		{
			return;
		}

		if (self->client && self->client->renderInfo.lookTarget == self->enemy->s.number)
		{
			NPC_ClearLookTarget(self);
		}

		if (self->NPC && self->enemy == self->NPC->goalEntity)
		{
			self->NPC->goalEntity = nullptr;
		}
		//FIXME: set last enemy?
	}

	self->enemy = nullptr;
}

/*
-------------------------
NPC_AngerAlert
-------------------------
*/

constexpr auto ANGER_ALERT_RADIUS = 512;
constexpr auto ANGER_ALERT_SOUND_RADIUS = 256;

void G_AngerAlert(const gentity_t* self)
{
	if (!self || self->NPC && self->NPC->scriptFlags & SCF_NO_GROUPS)
	{
		//I'm not a team playa...
		return;
	}
	if (!TIMER_Done(self, "interrogating"))
	{
		//I'm interrogating, don't wake everyone else up yet... FIXME: this may never wake everyone else up, though!
		return;
	}
	//FIXME: hmm.... with all the other new alerts now, is this still neccesary or even a good idea...?
	G_AlertTeam(self, self->enemy, ANGER_ALERT_RADIUS, ANGER_ALERT_SOUND_RADIUS);
}

/*
-------------------------
G_TeamEnemy
-------------------------
*/

qboolean G_TeamEnemy(const gentity_t* self)
{
	//FIXME: Probably a better way to do this, is a linked list of your teammates already available?
	if (!self->client || self->client->playerTeam == TEAM_FREE)
	{
		return qfalse;
	}
	if (self->NPC && self->NPC->scriptFlags & SCF_NO_GROUPS)
	{
		//I'm not a team playa...
		return qfalse;
	}

	for (int i = 1; i < MAX_GENTITIES; i++)
	{
		const gentity_t* ent = &g_entities[i];

		if (ent == self)
		{
			continue;
		}

		if (ent->health <= 0)
		{
			continue;
		}

		if (!ent->client)
		{
			continue;
		}

		if (ent->client->playerTeam != self->client->playerTeam)
		{
			//ent is not on my team
			continue;
		}

		if (ent->enemy)
		{
			//they have an enemy
			if (!ent->enemy->client || ent->enemy->client->playerTeam != self->client->playerTeam)
			{
				//the ent's enemy is either a normal ent or is a player/NPC that is not on my team
				return qtrue;
			}
		}
	}

	return qfalse;
}

static qboolean G_CheckSaberAllyAttackDelay(const gentity_t* self, const gentity_t* enemy)
{
	if (!self || !self->enemy)
	{
		return qfalse;
	}
	if (self->NPC
		&& self->client->leader == player
		&& self->enemy
		&& self->enemy->s.weapon != WP_SABER
		&& self->s.weapon == WP_SABER)
	{
		//assisting the player and I'm using a saber and my enemy is not
		TIMER_Set(self, "allyJediDelay", -level.time);
		//use the distance to the enemy to determine how long to delay
		const float distance = Distance(enemy->currentOrigin, self->currentOrigin);
		if (distance < 256)
		{
			return qtrue;
		}
		int delay = 0;
		if (distance > 2048)
		{
			//the farther they are, the shorter the delay
			delay = 5000 - floor(distance); //(6-g_spskill->integer));
			if (delay < 500)
			{
				delay = 500;
			}
		}
		else
		{
			//the close they are, the shorter the delay
			delay = floor(distance * 4); //(6-g_spskill->integer));
			if (delay > 5000)
			{
				delay = 5000;
			}
		}
		TIMER_Set(self, "allyJediDelay", delay);

		return qtrue;
	}
	return qfalse;
}

static void G_AttackDelay(const gentity_t* self, const gentity_t* enemy)
{
	if (enemy && self->client && self->NPC)
	{
		//delay their attack based on how far away they're facing from enemy
		vec3_t fwd = { 0 }, dir = { 0 };

		VectorSubtract(self->client->renderInfo.eyePoint, enemy->currentOrigin, dir); //purposely backwards
		VectorNormalize(dir);
		AngleVectors(self->client->renderInfo.eyeAngles, fwd, nullptr, nullptr);

		int att_delay = (4 - G_DynSkill(g_spskill->integer)) * 500; //initial: from 1000ms delay on hard to 2000ms delay on easy
		if (self->client->playerTeam == TEAM_PLAYER)
		{
			//invert
			att_delay = 2000 - att_delay;
		}
		att_delay += floor((DotProduct(fwd, dir) + 1.0f) * 2000.0f); //add up to 4000ms delay if they're facing away

		switch (self->client->NPC_class)
		{
		case CLASS_IMPERIAL: //they give orders and hang back
			att_delay += Q_irand(500, 1500);
			break;
		case CLASS_STORMTROOPER: //stormtroopers shoot sooner
			if (self->NPC->rank >= RANK_LT)
			{
				//officers shoot even sooner
				att_delay -= Q_irand(500, 1500);
			}
			else
			{
				//normal stormtroopers don't have as fast reflexes as officers
				att_delay -= Q_irand(0, 500);
			}
			break;
		case CLASS_CLONETROOPER: //stormtroopers shoot sooner
			if (self->NPC->rank >= RANK_LT)
			{
				//officers shoot even sooner
				att_delay -= Q_irand(500, 1500);
			}
			else
			{
				//normal stormtroopers don't have as fast reflexes as officers
				att_delay -= Q_irand(0, 500);
			}
			break;
		case CLASS_STORMCOMMANDO: //stormtroopers shoot sooner
			if (self->NPC->rank >= RANK_LT)
			{
				//officers shoot even sooner
				att_delay -= Q_irand(500, 1500);
			}
			else
			{
				//normal stormtroopers don't have as fast reflexes as officers
				att_delay -= Q_irand(0, 500);
			}
			break;
		case CLASS_SWAMPTROOPER: //shoot very quickly?  What about guys in water?
			att_delay -= Q_irand(1000, 2000);
			break;
		case CLASS_IMPWORKER: //they panic, don't fire right away
			att_delay += Q_irand(1000, 2500);
			break;
		case CLASS_TRANDOSHAN:
			att_delay -= Q_irand(500, 1500);
			break;
		case CLASS_JAN:
		case CLASS_SBD:
		case CLASS_DROIDEKA:
		case CLASS_LANDO:
		case CLASS_PRISONER:
		case CLASS_REBEL:
		case CLASS_WOOKIE:
			att_delay -= Q_irand(500, 1500);
			break;
		case CLASS_GALAKMECH:
		case CLASS_ATST:
			att_delay -= Q_irand(1000, 2000);
			break;
		case CLASS_REELO:
		case CLASS_UGNAUGHT:
		case CLASS_JAWA:
			return;
		case CLASS_MINEMONSTER:
		case CLASS_MURJJ:
			return;
		case CLASS_INTERROGATOR:
		case CLASS_PROBE:
		case CLASS_MARK1:
		case CLASS_MARK2:
		case CLASS_SENTRY:
			return;
		case CLASS_REMOTE:
		case CLASS_SEEKER:
			return;
		case CLASS_BATTLEDROID: //stormtroopers shoot sooner
			if (self->NPC->rank >= RANK_LT)
			{
				//officers shoot even sooner
				att_delay -= Q_irand(500, 1500);
			}
			else
			{
				//normal stormtroopers don't have as fast reflexes as officers
				att_delay -= Q_irand(1000, 2000);
			}
			break;
		default:
			break;
		}

		switch (self->s.weapon)
		{
		case WP_NONE:
		case WP_SABER:
			return;
		case WP_BRYAR_PISTOL:
			break;
		case WP_SBD_PISTOL:
			if (self->NPC->scriptFlags & SCF_ALT_FIRE)
			{
				//rapid-fire blasters
				att_delay += Q_irand(0, 500);
			}
			else
			{
				//regular blaster
				att_delay -= Q_irand(0, 500);
			}
			break;
		case WP_BLASTER:
		case WP_WRIST_BLASTER:
			if (self->NPC->scriptFlags & SCF_ALT_FIRE)
			{
				//rapid-fire blasters
				att_delay += Q_irand(0, 500);
			}
			else
			{
				//regular blaster
				att_delay -= Q_irand(0, 500);
			}
			break;
		case WP_BOWCASTER:
			att_delay += Q_irand(0, 500);
			break;
		case WP_REPEATER:
		case WP_Z6_ROTARY_CANNON:
			if (!(self->NPC->scriptFlags & SCF_ALT_FIRE))
			{
				//rapid-fire blasters
				att_delay += Q_irand(0, 500);
			}
			break;
		case WP_FLECHETTE:
			att_delay += Q_irand(500, 1500);
			break;
		case WP_ROCKET_LAUNCHER:
			att_delay += Q_irand(500, 1500);
			break;
		case WP_CONCUSSION:
			att_delay += Q_irand(500, 1500);
			break;
		case WP_BLASTER_PISTOL: // apparently some enemy only version of the blaster
			att_delay -= Q_irand(500, 1500);
			break;
		case WP_DISRUPTOR: //sniper's don't delay?
			return;
		case WP_THERMAL: //grenade-throwing has a built-in delay
			return;
		case WP_MELEE: // Any ol' melee attack
			return;
		case WP_EMPLACED_GUN:
			return;
		case WP_TURRET: // turret guns
			return;
		case WP_BOT_LASER: // Probe droid	- Laser blast
			return;
		case WP_NOGHRI_STICK:
			att_delay += Q_irand(0, 500);
			break;
		case WP_JAWA:
			if (self->NPC->scriptFlags & SCF_ALT_FIRE)
			{
				//rapid-fire blasters
				att_delay += Q_irand(0, 500);
			}
			else
			{
				//regular blaster
				att_delay -= Q_irand(0, 500);
			}
			break;
		case WP_DROIDEKA:
			if (self->NPC->scriptFlags & SCF_ALT_FIRE)
			{
				//rapid-fire blasters
				att_delay += Q_irand(250, 500);
			}
			else
			{
				//regular blaster
				att_delay -= Q_irand(250, 500);
			}
			break;
		default:;
		}

		if (self->client->playerTeam == TEAM_PLAYER)
		{
			//clamp it
			if (att_delay > 2000)
			{
				att_delay = 2000;
			}
		}

		//don't shoot right away
		if (att_delay > 4000 + (2 - G_DynSkill(g_spskill->integer)) * 3000)
		{
			att_delay = 4000 + (2 - G_DynSkill(g_spskill->integer)) * 3000;
		}

		TIMER_Set(self, "attackDelay", att_delay); //Q_irand( 1500, 4500 ) );
		//don't move right away either
		if (att_delay > 4000)
		{
			att_delay = 4000 - Q_irand(500, 1500);
		}
		else
		{
			att_delay -= Q_irand(500, 1500);
		}

		TIMER_Set(self, "roamTime", att_delay); //was Q_irand( 1000, 3500 );
	}
}

/*
-------------------------
G_SetEnemy
-------------------------
*/
extern gentity_t* G_CheckControlledTurretEnemy(const gentity_t* self, gentity_t* enemy, qboolean validate);

void Saboteur_Cloak(gentity_t* self);
void G_AimSet(const gentity_t* self, int aim);

void G_SetEnemy(gentity_t* self, gentity_t* enemy)
{
	int event = 0;

	//Must be valid
	if (enemy == nullptr)
		return;

	//Must be valid
	if (enemy->inuse == 0)
	{
		return;
	}

	enemy = G_CheckControlledTurretEnemy(self, enemy, qtrue);
	if (!enemy)
	{
		return;
	}

	//Don't take the enemy if in notarget
	if (enemy->flags & FL_NOTARGET)
		return;

	if (!self->NPC)
	{
		self->enemy = enemy;
		return;
	}

	// NPC with no client: just store enemy and bail (as MD; the code below uses self->client unchecked)
	if (!self->client)
	{
		self->enemy = enemy;
		return;
	}

	if (self->NPC->confusionTime > level.time)
	{
		//can't pick up enemies if confused
		return;
	}

	if (self->NPC->insanityTime > level.time)
	{
		//can't pick up enemies if confused
		return;
	}

#ifdef _DEBUG
	if (self->s.number)
	{
		assert(enemy != self);
	}
#endif// _DEBUG

	if (self->client && self->NPC && enemy->client && enemy->client->playerTeam == self->client->playerTeam)
	{
		//Probably a damn script!
		if (self->NPC->charmedTime > level.time || self->NPC->darkCharmedTime > level.time)
		{
			//Probably a damn script!
			return;
		}

		// Fix TEAM_ENEMY NPCs trying to target the player who is on their team
		if (self->client->playerTeam != TEAM_FREE && self->client->playerTeam != TEAM_SOLO)
		{
			return;
		}
	}

	if (self->NPC && self->client && self->client->ps.weapon == WP_SABER)
	{
		//when get new enemy, set a base aggression based on what that enemy is using, how far they are, etc.
		NPC_Jedi_RateNewEnemy(self, enemy);
	}

	if (self->enemy == nullptr)
	{
		//TEMP HACK: turn on our saber
		if (self->health > 0)
		{
			self->client->ps.SaberActivate();
		}

		//FIXME: Have to do this to prevent alert cascading
		G_ClearEnemy(self);
		self->enemy = enemy;

		if (self->client && self->client->NPC_class == CLASS_SABOTEUR)
		{
			Saboteur_Cloak(NPC); // Cloak
			TIMER_Set(self, "decloakwait", 3000); // Wait 3 sec before decloak and attack
		}

		//Special case- if player is being hunted by his own people, set the player's team to team_free
		if (self->client && self->client->playerTeam == TEAM_PLAYER
			&& enemy->s.number == 0
			&& enemy->client && enemy->client->ps.weapon != WP_TURRET
			&& enemy->client->playerTeam == TEAM_PLAYER)
		{
			//make the player "evil" so that everyone goes after him
			enemy->client->enemyTeam = TEAM_FREE;
			enemy->client->playerTeam = TEAM_FREE;
		}

		//If have an anger script, run that instead of yelling
		if (G_ActivateBehavior(self, BSET_ANGER))
		{
		}
		else if (self->client
			&& self->client->NPC_class == CLASS_KYLE
			&& self->client->leader == player
			&& !TIMER_Done(self, "kyleAngerSoundDebounce"))
		{
			//don't yell that you have an enemy more than once every five seconds
		}
		else if (self->client && enemy->client && self->client->playerTeam != enemy->client->playerTeam)
		{
			//FIXME: Use anger when entire team has no enemy.
			//		 Basically, you're first one to notice enemies
			if (self->forcePushTime < level.time) // not currently being pushed
			{
				if (!G_TeamEnemy(self) && self->client->NPC_class != CLASS_BOBAFETT
					/*&& self->client->NPC_class != CLASS_MANDO*/)
				{
					//team did not have an enemy previously
					if (self->NPC
						&& self->client->playerTeam == TEAM_PLAYER
						&& enemy->s.number < MAX_CLIENTS
						&& self->client->clientInfo.customBasicSoundDir
						&& self->client->clientInfo.customBasicSoundDir[0]
						&& Q_stricmp("jedi2", self->client->clientInfo.customBasicSoundDir) == 0)
					{
						switch (Q_irand(0, 2))
						{
						case 0:
							G_SoundOnEnt(self, CHAN_VOICE, "sound/chars/jedi2/28je2008.wav");
							break;
						case 1:
							G_SoundOnEnt(self, CHAN_VOICE, "sound/chars/jedi2/28je2009.wav");
							break;
						case 2:
							G_SoundOnEnt(self, CHAN_VOICE, "sound/chars/jedi2/28je2012.wav");
							break;
						default:;
						}
						self->NPC->blockedSpeechDebounceTime = level.time + 2000;
					}
					else
					{
						if (Q_irand(0, 1))
						{
							//hell, we're loading them, might as well use them!
							event = Q_irand(EV_CHASE1, EV_CHASE3);
						}
						else
						{
							event = Q_irand(EV_ANGER1, EV_ANGER3);
						}
					}
				}
			}

			if (event)
			{
				//yell
				if (self->client
					&& self->client->NPC_class == CLASS_KYLE
					&& self->client->leader == player)
				{
					//don't yell that you have an enemy more than once every 4-8 seconds
					TIMER_Set(self, "kyleAngerSoundDebounce", Q_irand(4000, 8000));
				}
				G_AddVoiceEvent(self, event, Q_irand(10000, 13000));
			}
		}

		if (self->s.weapon == WP_BLASTER ||
			self->s.weapon == WP_REPEATER ||
			self->s.weapon == WP_Z6_ROTARY_CANNON ||
			self->s.weapon == WP_THERMAL ||
			self->s.weapon == WP_BLASTER_PISTOL ||
			self->s.weapon == WP_DROIDEKA ||
			self->s.weapon == WP_BOWCASTER)
		{
			//Hmm, how about sniper and bowcaster?
			//When first get mad, aim is bad
			//Hmm, base on game difficulty, too?  Rank?
			if (self->client->playerTeam == TEAM_PLAYER)
			{
				G_AimSet(self, Q_irand(self->NPC->stats.aim - 5 * G_DynSkill(g_spskill->integer),
					self->NPC->stats.aim - G_DynSkill(g_spskill->integer)));
			}
			else
			{
				int minErr = 3;
				int maxErr = 12;
				if (self->client->NPC_class == CLASS_IMPWORKER)
				{
					minErr = 15;
					maxErr = 30;
				}
				else if (self->client->NPC_class == CLASS_STORMTROOPER && self->NPC && self->NPC->rank <= RANK_CREWMAN)
				{
					minErr = 5;
					maxErr = 15;
				}
				else if (self->client->NPC_class == CLASS_CLONETROOPER && self->NPC && self->NPC->rank <= RANK_CREWMAN)
				{
					minErr = 5;
					maxErr = 15;
				}
				else if (self->client->NPC_class == CLASS_STORMCOMMANDO && self->NPC && self->NPC->rank <= RANK_CREWMAN)
				{
					minErr = 5;
					maxErr = 15;
				}
				else if (self->client->NPC_class == CLASS_SBD && self->NPC && self->NPC->rank <= RANK_CREWMAN)
				{
					minErr = 5;
					maxErr = 15;
				}

				G_AimSet(self, Q_irand(self->NPC->stats.aim - maxErr * (3 - G_DynSkill(g_spskill->integer)),
					self->NPC->stats.aim - minErr * (3 - G_DynSkill(g_spskill->integer))));
			}
		}

		//Alert anyone else in the area
		if (Q_stricmp("STCommander", self->NPC_type) != 0 && Q_stricmp("ImpCommander", self->NPC_type) != 0)
		{
			//special enemies exception
			if (!(self->client->ps.eFlags & EF_FORCE_GRIPPED) && !(self->client->ps.eFlags & EF_FORCE_GRASPED))
			{
				//gripped people can't call for help
				G_AngerAlert(self);
			}
		}

		if (!G_CheckSaberAllyAttackDelay(self, enemy))
		{
			//not a saber ally holding back
			//Stormtroopers don't fire right away!
			G_AttackDelay(self, enemy);
		}

		//FIXME: this is a disgusting hack that is supposed to make the Imperials start with their weapon holstered- need a better way
		if (self->client->ps.weapon == WP_NONE && !Q_stricmpn(self->NPC_type, "imp", 3) && !(self->NPC->scriptFlags &
			SCF_FORCED_MARCH))
		{
			if (self->client->ps.stats[STAT_WEAPONS] & 1 << WP_BLASTER)
			{
				ChangeWeapon(self, WP_BLASTER);
				self->client->ps.weapon = WP_BLASTER;
				self->client->ps.weaponstate = WEAPON_READY;
				G_CreateG2AttachedWeaponModel(self, weaponData[WP_BLASTER].weaponMdl, self->handRBolt, 0);
			}
			else if (self->client->ps.stats[STAT_WEAPONS] & 1 << WP_BLASTER_PISTOL)
			{
				ChangeWeapon(self, WP_BLASTER_PISTOL);
				self->client->ps.weapon = WP_BLASTER_PISTOL;
				self->client->ps.weaponstate = WEAPON_READY;
				G_CreateG2AttachedWeaponModel(self, weaponData[WP_BLASTER_PISTOL].weaponMdl, self->handRBolt, 0);
			}
			else if (self->client->ps.stats[STAT_WEAPONS] & 1 << WP_DROIDEKA)
			{
				ChangeWeapon(self, WP_DROIDEKA);
				self->client->ps.weapon = WP_DROIDEKA;
				self->client->ps.weaponstate = WEAPON_READY;
				G_CreateG2AttachedWeaponModel(self, weaponData[WP_DROIDEKA].weaponMdl, self->handRBolt, 0);
			}
		}
		return;
	}

	//Otherwise, just picking up another enemy

	if (event)
	{
		G_AddVoiceEvent(self, event, 2000);
	}

	//Take the enemy
	G_ClearEnemy(self);
	self->enemy = enemy;
}

void ChangeWeapon(const gentity_t* ent, int new_weapon)
{
	if (!ent || !ent->client || !ent->NPC)
	{
		return;
	}

	if (PM_ReloadAnim(ent->client->ps.torsoAnim))
	{
		return;
	}

	if (new_weapon < 0)
	{
		// bug fix. If newWeapon is -1, set it to WP_NONE
		new_weapon = WP_NONE;
	}

	ent->client->ps.weapon = new_weapon;
	ent->NPC->shotTime = 0;
	ent->NPC->burstCount = 0;
	ent->NPC->attackHold = 0;
	ent->NPC->currentAmmo = ent->client->ps.ammo[weaponData[new_weapon].ammoIndex];

	switch (new_weapon)
	{
	case WP_BRYAR_PISTOL:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		ent->NPC->burstSpacing = 1000; //attackdebounce
		break;
	case WP_SBD_PISTOL:
		if (ent->NPC->scriptFlags & SCF_ALT_FIRE)
		{
			ent->NPC->aiFlags |= NPCAI_BURST_WEAPON;
			ent->NPC->burstMin = 3;
			ent->NPC->burstMean = 3;
			ent->NPC->burstMax = 3;
			if (g_spskill->integer == 0)
				ent->NPC->burstSpacing = 1500; //attack debounce
			else if (g_spskill->integer == 1)
				ent->NPC->burstSpacing = 1000; //attack debounce
			else
				ent->NPC->burstSpacing = 500; //attack debounce
		}
		else
		{
			ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
			if (g_spskill->integer == 0)
				ent->NPC->burstSpacing = 1000; //attack debounce
			else if (g_spskill->integer == 1)
				ent->NPC->burstSpacing = 750; //attack debounce
			else
				ent->NPC->burstSpacing = 500; //attack debounce
		}
		break;
	case WP_DROIDEKA:
		if (ent->NPC->scriptFlags & SCF_ALT_FIRE)
		{
			ent->NPC->aiFlags |= NPCAI_BURST_WEAPON;
			ent->NPC->burstMin = 2;
			ent->NPC->burstMean = 2;
			ent->NPC->burstMax = 2;

			ent->NPC->burstSpacing = 1000; //attack debounce
		}
		else
		{
			ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;

			if (ent->weaponModel[1] > 0)
			{
				//commando
				ent->NPC->aiFlags |= NPCAI_BURST_WEAPON;
				ent->NPC->burstMin = 2;
				ent->NPC->burstMean = 2;
				ent->NPC->burstMax = 2;
				ent->NPC->burstSpacing = 600; //attack debounce
			}
			else
			{
				ent->NPC->burstSpacing = 750; //attack debounce
			}
		}
		break;

	case WP_BLASTER_PISTOL:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		if (ent->weaponModel[1] > 0)
		{
			//commando
			ent->NPC->aiFlags |= NPCAI_BURST_WEAPON;
			ent->NPC->burstMin = 4;
			ent->NPC->burstMean = 8;
			ent->NPC->burstMax = 12;
			if (g_spskill->integer == 0)
				ent->NPC->burstSpacing = 600; //attack debounce
			else if (g_spskill->integer == 1)
				ent->NPC->burstSpacing = 400; //attack debounce
			else
				ent->NPC->burstSpacing = 250; //attack debounce
		}
		else if (ent->client->NPC_class == CLASS_SABOTEUR)
		{
			if (g_spskill->integer == 0)
				ent->NPC->burstSpacing = 900; //attack debounce
			else if (g_spskill->integer == 1)
				ent->NPC->burstSpacing = 600; //attack debounce
			else
				ent->NPC->burstSpacing = 400; //attack debounce
		}
		else
		{
			//	ent->NPC->burstSpacing = 1000;//attackdebounce
			if (g_spskill->integer == 0)
				ent->NPC->burstSpacing = 1000; //attack debounce
			else if (g_spskill->integer == 1)
				ent->NPC->burstSpacing = 750; //attack debounce
			else
				ent->NPC->burstSpacing = 500; //attack debounce
		}
		break;

	case WP_BOT_LASER: //probe attack
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		if (g_spskill->integer == 0)
			ent->NPC->burstSpacing = 600; //attack debounce
		else if (g_spskill->integer == 1)
			ent->NPC->burstSpacing = 400; //attack debounce
		else
			ent->NPC->burstSpacing = 200; //attack debounce
		break;

	case WP_SABER:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		ent->NPC->burstSpacing = 0; //attackdebounce
		break;

	case WP_DISRUPTOR:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		if (ent->NPC->scriptFlags & SCF_ALT_FIRE)
		{
			switch (g_spskill->integer)
			{
			case 0:
				ent->NPC->burstSpacing = 2500; //attackdebounce
				break;
			case 1:
				ent->NPC->burstSpacing = 2000; //attackdebounce
				break;
			case 2:
				ent->NPC->burstSpacing = 1500; //attackdebounce
				break;
			default:;
			}
		}
		else
		{
			ent->NPC->burstSpacing = 1000; //attackdebounce
		}
		break;

	case WP_TUSKEN_RIFLE:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		if (ent->NPC->scriptFlags & SCF_ALT_FIRE)
		{
			switch (g_spskill->integer)
			{
			case 0:
				ent->NPC->burstSpacing = 2500; //attackdebounce
				break;
			case 1:
				ent->NPC->burstSpacing = 2000; //attackdebounce
				break;
			case 2:
				ent->NPC->burstSpacing = 1500; //attackdebounce
				break;
			default:;
			}
		}
		else
		{
			ent->NPC->burstSpacing = 1000; //attackdebounce
		}
		break;

	case WP_BOWCASTER:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		if (g_spskill->integer == 0)
			ent->NPC->burstSpacing = 1000; //attack debounce
		else if (g_spskill->integer == 1)
			ent->NPC->burstSpacing = 750; //attack debounce
		else
			ent->NPC->burstSpacing = 500; //attack debounce
		break;

	case WP_REPEATER:
	case WP_Z6_ROTARY_CANNON:
		if (ent->NPC->scriptFlags & SCF_ALT_FIRE)
		{
			ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
			ent->NPC->burstSpacing = 2000; //attackdebounce
		}
		else
		{
			ent->NPC->aiFlags |= NPCAI_BURST_WEAPON;
			ent->NPC->burstMin = 3;
			ent->NPC->burstMean = 6;
			ent->NPC->burstMax = 10;
			if (g_spskill->integer == 0)
				ent->NPC->burstSpacing = 1500; //attack debounce
			else if (g_spskill->integer == 1)
				ent->NPC->burstSpacing = 1000; //attack debounce
			else
				ent->NPC->burstSpacing = 500; //attack debounce
		}
		break;

	case WP_DEMP2:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		ent->NPC->burstSpacing = 1000; //attackdebounce
		break;

	case WP_FLECHETTE:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		if (ent->NPC->scriptFlags & SCF_ALT_FIRE)
		{
			ent->NPC->burstSpacing = 2000; //attackdebounce
		}
		else
		{
			ent->NPC->burstSpacing = 1000; //attackdebounce
		}
		break;

	case WP_ROCKET_LAUNCHER:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		if (g_spskill->integer == 0)
			ent->NPC->burstSpacing = 2500; //attack debounce
		else if (g_spskill->integer == 1)
			ent->NPC->burstSpacing = 2000; //attack debounce
		else
			ent->NPC->burstSpacing = 1500; //attack debounce
		break;

	case WP_CONCUSSION:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		if (ent->NPC->scriptFlags & SCF_ALT_FIRE)
		{
			//beam
			ent->NPC->burstSpacing = 1200; //attackdebounce
		}
		else
		{
			//rocket
			if (g_spskill->integer == 0)
				ent->NPC->burstSpacing = 2300; //attack debounce
			else if (g_spskill->integer == 1)
				ent->NPC->burstSpacing = 1800; //attack debounce
			else
				ent->NPC->burstSpacing = 1200; //attack debounce
		}
		break;

	case WP_THERMAL:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		if (g_spskill->integer == 0)
			ent->NPC->burstSpacing = 4500; //attack debounce
		else if (g_spskill->integer == 1)
			ent->NPC->burstSpacing = 3000; //attack debounce
		else
			ent->NPC->burstSpacing = 2000; //attack debounce
		break;

	case WP_BLASTER:
	case WP_WRIST_BLASTER:
		if (ent->NPC->scriptFlags & SCF_ALT_FIRE)
		{
			ent->NPC->aiFlags |= NPCAI_BURST_WEAPON;
			ent->NPC->burstMin = 3;
			ent->NPC->burstMean = 3;
			ent->NPC->burstMax = 3;
			if (g_spskill->integer == 0)
				ent->NPC->burstSpacing = 1500; //attack debounce
			else if (g_spskill->integer == 1)
				ent->NPC->burstSpacing = 1000; //attack debounce
			else
				ent->NPC->burstSpacing = 500; //attack debounce
		}
		else
		{
			ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
			if (g_spskill->integer == 0)
				ent->NPC->burstSpacing = 1000; //attack debounce
			else if (g_spskill->integer == 1)
				ent->NPC->burstSpacing = 750; //attack debounce
			else
				ent->NPC->burstSpacing = 500; //attack debounce
		}
		break;

	case WP_MELEE:
	case WP_TUSKEN_STAFF:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		ent->NPC->burstSpacing = 1000; //attackdebounce
		break;

	case WP_ATST_MAIN:
	case WP_ATST_SIDE:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		if (g_spskill->integer == 0)
			ent->NPC->burstSpacing = 1000; //attack debounce
		else if (g_spskill->integer == 1)
			ent->NPC->burstSpacing = 750; //attack debounce
		else
			ent->NPC->burstSpacing = 500; //attack debounce
		break;

	case WP_EMPLACED_GUN:
		if (ent->client && ent->client->NPC_class == CLASS_REELO)
		{
			ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
			ent->NPC->burstSpacing = 1000; //attack debounce
		}
		else
		{
			ent->NPC->aiFlags |= NPCAI_BURST_WEAPON;
			ent->NPC->burstMin = 2; // 3 shots, really
			ent->NPC->burstMean = 2;
			ent->NPC->burstMax = 2;

			if (ent->owner)
				// if we have an owner, it should be the chair at this point...so query the chair for its shot debounce times, etc.
			{
				if (g_spskill->integer == 0)
				{
					ent->NPC->burstSpacing = ent->owner->wait + 400; //attack debounce
					ent->NPC->burstMin = ent->NPC->burstMax = 1; // two shots
				}
				else if (g_spskill->integer == 1)
				{
					ent->NPC->burstSpacing = ent->owner->wait + 200; //attack debounce
				}
				else
				{
					ent->NPC->burstSpacing = ent->owner->wait; //attack debounce
				}
			}
			else
			{
				if (g_spskill->integer == 0)
				{
					ent->NPC->burstSpacing = 1200; //attack debounce
					ent->NPC->burstMin = ent->NPC->burstMax = 1; // two shots
				}
				else if (g_spskill->integer == 1)
				{
					ent->NPC->burstSpacing = 1000; //attack debounce
				}
				else
				{
					ent->NPC->burstSpacing = 800; //attack debounce
				}
			}
		}
		break;

	case WP_NOGHRI_STICK:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		if (g_spskill->integer == 0)
			ent->NPC->burstSpacing = 2250; //attack debounce
		else if (g_spskill->integer == 1)
			ent->NPC->burstSpacing = 1500; //attack debounce
		else
			ent->NPC->burstSpacing = 750; //attack debounce
		break;
	case WP_JAWA:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		ent->NPC->burstSpacing = 1000; //attackdebounce
		break;

	default:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		break;
	}
}

extern bool in_camera;

void NPC_ChangeWeapon(const int new_weapon)
{
	qboolean changing = qfalse;
	if (new_weapon != NPC->client->ps.weapon)
	{
		changing = qtrue;
	}
	if (changing)
	{
		G_RemoveWeaponModels(NPC);
	}
	ChangeWeapon(NPC, new_weapon);
	if (changing && NPC->client->ps.weapon != WP_NONE)
	{
		if (NPC->client->ps.weapon == WP_SABER)
		{
			WP_SaberAddG2SaberModels(NPC);
			G_RemoveHolsterModels(NPC);
		}
		else if (NPC->client->ps.weapon == WP_DROIDEKA)
		{
			G_CreateG2AttachedWeaponModel(NPC, weaponData[NPC->client->ps.weapon].weaponMdl, NPC->handRBolt, 0);
			G_CreateG2AttachedWeaponModel(NPC, weaponData[NPC->client->ps.weapon].weaponMdl, NPC->handLBolt, 1);
		}
		else
		{
			G_CreateG2AttachedWeaponModel(NPC, weaponData[NPC->client->ps.weapon].weaponMdl, NPC->handRBolt, 0);
			wp_saber_add_holstered_g2_saber_models(NPC);
		}
	}
}

void NPC_ChangeNPCWeapon(gentity_t* NPC, const int new_weapon)
{
	qboolean changing = qfalse;
	if (new_weapon != NPC->client->ps.weapon)
	{
		changing = qtrue;
	}
	if (changing)
	{
		G_RemoveWeaponModels(NPC);
	}
	ChangeWeapon(NPC, new_weapon);
	if (changing && NPC->client->ps.weapon != WP_NONE)
	{
		if (NPC->client->ps.weapon == WP_SABER)
		{
			WP_SaberAddG2SaberModels(NPC);
			G_RemoveHolsterModels(NPC);
		}
		else if (NPC->client->ps.weapon == WP_DROIDEKA)
		{
			G_CreateG2AttachedWeaponModel(NPC, weaponData[NPC->client->ps.weapon].weaponMdl, NPC->handRBolt, 0);
			G_CreateG2AttachedWeaponModel(NPC, weaponData[NPC->client->ps.weapon].weaponMdl, NPC->handLBolt, 1);
		}
		else
		{
			G_CreateG2AttachedWeaponModel(NPC, weaponData[NPC->client->ps.weapon].weaponMdl, NPC->handRBolt, 0);
			wp_saber_add_holstered_g2_saber_models(NPC);
		}
	}
}

/*
void NPC_ApplyWeaponFireDelay()
How long, if at all, in msec the actual fire should delay from the time the attack was started
*/
void NPC_ApplyWeaponFireDelay()
{
	if (NPC->attackDebounceTime > level.time)
	{
		//Just fired, if attacking again, must be a burst fire, so don't add delay
		return;
	}

	switch (client->ps.weapon)
	{
	case WP_BOT_LASER:
		NPCInfo->burstCount = 0;
		client->fireDelay = 500;
		break;

	case WP_THERMAL:
		if (client->ps.clientNum)
		{
			client->fireDelay = 700;
		}
		break;

	case WP_MELEE:
	case WP_TUSKEN_STAFF:
		if (!PM_DroidMelee(client->NPC_class))
		{
			client->fireDelay = 300;
		}
		break;

	case WP_TUSKEN_RIFLE:
		if (!(NPCInfo->scriptFlags & SCF_ALT_FIRE))
		{
			client->fireDelay = 300;
		}
		break;

	default:
		client->fireDelay = 0;
		break;
	}
};

/*
-------------------------
ShootThink
-------------------------
*/
void ShootThink()
{
	int delay = 0;

	ucmd.buttons |= BUTTON_ATTACK;

	NPCInfo->currentAmmo = client->ps.ammo[weaponData[client->ps.weapon].ammoIndex]; // checkme

	NPC_ApplyWeaponFireDelay();

	if (NPCInfo->aiFlags & NPCAI_BURST_WEAPON)
	{
		if (!NPCInfo->burstCount)
		{
			NPCInfo->burstCount = Q_irand(NPCInfo->burstMin, NPCInfo->burstMax);
			delay = 0;
		}
		else
		{
			NPCInfo->burstCount--;
			if (NPCInfo->burstCount == 0)
			{
				delay = NPCInfo->burstSpacing + Q_irand(-150, 150);
			}
			else
			{
				delay = 0;
			}
		}

		if (!delay)
		{
			// HACK: dirty little emplaced bits, but is done because it would otherwise require some sort of new variable...
			if (client->ps.weapon == WP_EMPLACED_GUN)
			{
				if (NPC->owner) // try and get the debounce values from the chair if we can
				{
					if (g_spskill->integer == 0)
					{
						delay = NPC->owner->random + 150;
					}
					else if (g_spskill->integer == 1)
					{
						delay = NPC->owner->random + 100;
					}
					else
					{
						delay = NPC->owner->random;
					}
				}
				else
				{
					if (g_spskill->integer == 0)
					{
						delay = 350;
					}
					else if (g_spskill->integer == 1)
					{
						delay = 300;
					}
					else
					{
						delay = 200;
					}
				}
			}
		}
	}
	else
	{
		delay = NPCInfo->burstSpacing + Q_irand(-150, 150);
	}

	// weapon variants (2026-10-31): each SJE gun its own rate of fire
	delay = BG_WeaponVariantFireTime(client->ps.weaponVariant, client->ps.weapon, delay, qfalse);
	NPCInfo->shotTime = level.time + delay;
	NPC->attackDebounceTime = level.time + NPC_AttackDebounceForWeapon();
}

extern qboolean IsSurrendering(const gentity_t* self);
extern qboolean IsRespecting(const gentity_t* self);
extern qboolean IsCowering(const gentity_t* self);
extern qboolean IsAnimRequiresResponce(const gentity_t* self);
extern qboolean InFront(vec3_t spot, vec3_t from, vec3_t from_angles, float thresh_hold = 0.0f);
extern void WP_DeactivateSaber(const gentity_t* self, qboolean clear_length = qfalse);
extern qboolean PM_SaberInAttack(int move);
extern qboolean PM_SaberInStart(int move);
extern qboolean PM_SaberInSpecialAttack(int anim);
extern qboolean PM_SpinningSaberAnim(int anim);
extern qboolean PM_SpinningAnim(int anim);
extern void WP_ReloadGun(gentity_t* ent);
extern cvar_t* g_aiReload;

extern void BubbleShield_TurnOn();
extern qboolean droideka_npc(const gentity_t* ent);

void WeaponThink()
{
	ucmd.buttons &= ~BUTTON_ATTACK;

	if (client->ps.weaponstate == WEAPON_RAISING ||
		client->ps.weaponstate == WEAPON_DROPPING ||
		client->ps.weaponstate == WEAPON_RELOADING)
	{
		ucmd.weapon = client->ps.weapon;
		return;
	}

	// can't shoot while shield is up
	if (NPC->flags & FL_SHIELDED && NPC->client->NPC_class == CLASS_ASSASSIN_DROID)
	{
		return;
	}

	// Can't Fire While Cloaked
	if (NPC->client->ps.powerups[PW_CLOAKED]
		|| level.time < NPC->client->ps.powerups[PW_UNCLOAKING]
		|| NPC->client->ps.powerups[PW_STUNNED]
		|| NPC->client->ps.powerups[PW_SHOCKED])
	{
		return;
	}

	if (client->ps.weapon == WP_NONE)
	{
		return;
	}

	if (client->ps.weaponstate != WEAPON_READY && client->ps.weaponstate != WEAPON_FIRING && client->ps.weaponstate !=
		WEAPON_IDLE)
	{
		return;
	}

	if (level.time < NPCInfo->shotTime)
	{
		return;
	}

	// DROIDEKA

	if (droideka_npc(NPC))
	{
		if (in_camera)
		{
			BubbleShield_TurnOn();
		}
		if (~NPC->flags & FL_SHIELDED)
		{
			BubbleShield_TurnOn();
		}
		if (!NPC->client->ps.powerups[PW_GALAK_SHIELD])
		{
			BubbleShield_TurnOn();
		}
		if (NPC->client->ps.powerups[PW_STUNNED])
		{
			return;
		}
	}

	const int most_per_shot = weaponData[client->ps.weapon].altEnergyPerShot > weaponData[client->ps.weapon].energyPerShot
		? weaponData[client->ps.weapon].altEnergyPerShot : weaponData[client->ps.weapon].energyPerShot;

	if (g_aiReload->integer && most_per_shot > 0 && NPC->client->ps.ammo[weaponData[client->ps.weapon].ammoIndex] < most_per_shot * 2)
	{
		// AI clips and reloads (2026-10-31): the clip decides when to reload (G_AIClipShot); the reserve is topped up
		// quietly, as the original NPC code does
		Add_Ammo(NPC, client->ps.weapon, most_per_shot * 20);
	}
	else if (NPC->client->ps.ammo[weaponData[client->ps.weapon].ammoIndex] < weaponData[client->ps.weapon].energyPerShot)
	{
		Add_Ammo(NPC, client->ps.weapon, weaponData[client->ps.weapon].energyPerShot * 10);
		NPC_SetAnim(NPC, SETANIM_TORSO, BOTH_RELOAD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

		NPC->client->ps.weaponstate = WEAPON_RELOADING;
	}
	else if (NPC->client->ps.ammo[weaponData[client->ps.weapon].ammoIndex] < weaponData[client->ps.weapon].
		altEnergyPerShot)
	{
		Add_Ammo(NPC, client->ps.weapon, weaponData[client->ps.weapon].altEnergyPerShot * 5);
		NPC_SetAnim(NPC, SETANIM_TORSO, BOTH_RELOAD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

		NPC->client->ps.weaponstate = WEAPON_RELOADING;
	}

	ucmd.weapon = client->ps.weapon;
	ShootThink();
}

/*
HaveWeapon
*/

qboolean HaveWeapon(const int weapon)
{
	return BG_HasWeapon(&client->ps, weapon);
}

qboolean EntIsGlass(const gentity_t* check)
{
	if (check->classname
		&& (!Q_stricmp("func_breakable", check->classname) || !Q_stricmp("func_glass", check->classname))
		&& check->count == 1 && check->health <= 100)
	{
		return qtrue;
	}

	return qfalse;
}

qboolean ShotThroughGlass(trace_t* tr, const gentity_t* target, vec3_t spot, const int mask)
{
	const gentity_t* hit = &g_entities[tr->entityNum];
	if (hit != target && EntIsGlass(hit))
	{
		//ok to shoot through breakable glass
		const int skip = hit->s.number;
		vec3_t muzzle = { 0 };

		VectorCopy(tr->endpos, muzzle);
		gi.trace(tr, muzzle, nullptr, nullptr, spot, skip, mask, static_cast<EG2_Collision>(0), 0);
		return qtrue;
	}

	return qfalse;
}

/*
CanShoot
determine if NPC can directly target enemy

this function does not check teams, invulnerability, notarget, etc....

Added: If can't shoot center, try head, if not, see if it's close enough to try anyway.
*/
extern qboolean NPC_EntityIsBreakable(const gentity_t* ent);

qboolean CanShoot(const gentity_t* ent, const gentity_t* shooter)
{
	trace_t tr = { qfalse };
	vec3_t muzzle = { 0 };
	vec3_t spot = { 0 }, diff = { 0 };
	const qboolean IS_BREAKABLE = NPC_EntityIsBreakable(ent);

	CalcEntitySpot(shooter, SPOT_WEAPON, muzzle);
	CalcEntitySpot(ent, SPOT_ORIGIN, spot); //FIXME preferred target locations for some weapons (feet for R/L)

	gi.trace(&tr, muzzle, nullptr, nullptr, spot, shooter->s.number, MASK_SHOT, static_cast<EG2_Collision>(0), 0);
	const gentity_t* traceEnt = &g_entities[tr.entityNum];

	// point blank, baby!
	if (!IS_BREAKABLE && tr.startsolid && shooter->NPC && shooter->NPC->touchedByPlayer)
	{
		traceEnt = shooter->NPC->touchedByPlayer;
	}

	if (!IS_BREAKABLE && ShotThroughGlass(&tr, ent, spot, MASK_SHOT))
	{
		traceEnt = &g_entities[tr.entityNum];
	}

	if (IS_BREAKABLE && tr.fraction > 0.8)
	{
		// Close enough...
		return qtrue;
	}

	// shot is dead on
	if (traceEnt == ent)
	{
		return qtrue;
	}
	//MCG - Begin
	//ok, can't hit them in center, try their head
	CalcEntitySpot(ent, SPOT_HEAD, spot);
	gi.trace(&tr, muzzle, nullptr, nullptr, spot, shooter->s.number, MASK_SHOT, static_cast<EG2_Collision>(0), 0);
	traceEnt = &g_entities[tr.entityNum];
	if (traceEnt == ent)
	{
		return qtrue;
	}

	//Actually, we should just check to fire in dir we're facing and if it's close enough,
	//and we didn't hit someone on our own team, shoot
	VectorSubtract(spot, tr.endpos, diff);
	if (VectorLength(diff) < Q_flrand(0.0f, 1.0f) * 32)
	{
		return qtrue;
	}
	//MCG - End
	// shot would hit a non-client
	if (!traceEnt->client)
	{
		return qfalse;
	}

	// shot is blocked by another player

	// he's already dead, so go ahead
	if (traceEnt->health <= 0)
	{
		return qtrue;
	}

	// don't deliberately shoot a teammate
	if (traceEnt->client && traceEnt->client->playerTeam == shooter->client->playerTeam)
	{
		return qfalse;
	}

	// he's just in the wrong place, go ahead
	return qtrue;
}

/*
void NPC_CheckPossibleEnemy( gentity_t *other, visibility_t vis )

Added: hacks for scripted NPCs
*/
void NPC_CheckPossibleEnemy(gentity_t* other, const visibility_t vis)
{
	// is he is already our enemy?
	if (other == NPC->enemy)
		return;

	if (other->flags & FL_NOTARGET)
		return;

	// we already have an enemy and this guy is in our FOV, see if this guy would be better
	if (NPC->enemy && vis == VIS_FOV)
	{
		if (NPCInfo->enemyLastSeenTime - level.time < 2000)
		{
			return;
		}
		if (enemyVisibility == VIS_UNKNOWN)
		{
			enemyVisibility = NPC_CheckVisibility(NPC->enemy, CHECK_360 | CHECK_FOV);
		}
		if (enemyVisibility == VIS_FOV)
		{
			return;
		}
	}

	if (!NPC->enemy)
	{
		//only take an enemy if you don't have one yet
		G_SetEnemy(NPC, other);
	}

	if (vis == VIS_FOV)
	{
		NPCInfo->enemyLastSeenTime = level.time;
		VectorCopy(other->currentOrigin, NPCInfo->enemyLastSeenLocation);
		NPCInfo->enemyLastHeardTime = 0;
		VectorClear(NPCInfo->enemyLastHeardLocation);
	}
	else
	{
		NPCInfo->enemyLastSeenTime = 0;
		VectorClear(NPCInfo->enemyLastSeenLocation);
		NPCInfo->enemyLastHeardTime = level.time;
		VectorCopy(other->currentOrigin, NPCInfo->enemyLastHeardLocation);
	}
}

//==========================================
//MCG Added functions:
//==========================================

/*
int NPC_AttackDebounceForWeapon (void)

DOES NOT control how fast you can fire
Only makes you keep your weapon up after you fire

*/
int NPC_AttackDebounceForWeapon()
{
	switch (NPC->client->ps.weapon)
	{
	case WP_SABER:
	{
		if ((NPC->client->NPC_class == CLASS_KYLE || NPC->client->NPC_class == CLASS_YODA)
			&& NPC->spawnflags & 1)
		{
			return Q_irand(1500, 5000);
		}
		return 0;
	}

	case WP_BOT_LASER:

		if (g_spskill->integer == 0)
			return 2000;

		if (g_spskill->integer == 1)
			return 1500;

		return 1000;

	default:
		return NPCInfo->burstSpacing;
	}
}

//FIXME: need a mindist for explosive weapons
float NPC_MaxDistSquaredForWeapon()
{
	if (NPCInfo->stats.shootDistance > 0)
	{
		//overrides default weapon dist
		return NPCInfo->stats.shootDistance * NPCInfo->stats.shootDistance;
	}

	switch (NPC->s.weapon)
	{
	case WP_BLASTER: //scav rifle
	case WP_BRYAR_PISTOL:
	case WP_SBD_PISTOL:
	case WP_WRIST_BLASTER:
	case WP_JAWA: //prifle
	case WP_BLASTER_PISTOL: //prifle
	case WP_DROIDEKA:
		return 1024 * 1024;

	case WP_DISRUPTOR: //disruptor
	case WP_TUSKEN_RIFLE:
	{
		if (NPCInfo->scriptFlags & SCF_ALT_FIRE)
		{
			return 4096 * 4096;
		}
		return 1024 * 1024;
	}
	case WP_SABER:
	{
		if (NPC->client && NPC->client->ps.SaberLength())
		{
			//FIXME: account for whether enemy and I are heading towards each other!
			return (NPC->client->ps.SaberLength() + NPC->maxs[0] * 1.5) * (NPC->client->ps.SaberLength() + NPC->maxs
				[0] * 1.5);
		}
		return 48 * 48;
	}

	default:
		return 1024 * 1024; //was 0
	}
}

qboolean NPC_EnemyTooFar(const gentity_t* enemy, float dist, const qboolean toShoot)
{
	if (!toShoot)
	{
		//Not trying to actually press fire button with this check
		if (NPC->client->ps.weapon == WP_SABER)
		{
			//Just have to get to him
			return qfalse;
		}
	}

	if (!dist)
	{
		vec3_t vec = { 0 };
		VectorSubtract(NPC->currentOrigin, enemy->currentOrigin, vec);
		dist = VectorLengthSquared(vec);
	}

	if (dist > NPC_MaxDistSquaredForWeapon())
		return qtrue;

	return qfalse;
}

/*
NPC_PickEnemy

Randomly picks a living enemy from the specified team and returns it

FIXME: For now, you MUST specify an enemy team

If you specify choose closest, it will find only the closest enemy

If you specify checkVis, it will return and enemy that is visible

If you specify findPlayersFirst, it will try to find players first

You can mix and match any of those options (example: find closest visible players first)

FIXME: this should go through the snapshot and find the closest enemy
*/
gentity_t* NPC_PickEnemy(const gentity_t* closestTo, const int enemyTeam, const qboolean checkVisIn,
	const qboolean findPlayersFirst,
	const qboolean findClosest)
{
	// only Force Sight 3 NPCs may pick an enemy they can't see (DH 2026-10-24)
	const qboolean checkVis = (checkVisIn || !NPC_SeesThroughWalls(NPC)) ? qtrue : qfalse;

	int num_choices = 0;
	int choice[128]{}; //FIXME: need a different way to determine how many choices?
	gentity_t* newenemy = nullptr;
	gentity_t* closestEnemy = nullptr;
	vec3_t diff = { 0 };
	float relDist = 0.0f;
	float bestDist = 2048.0f;
	qboolean failed = qfalse;
	int visChecks = CHECK_360 | CHECK_FOV | CHECK_VISRANGE;
	int minVis = VIS_FOV;

	if (enemyTeam == TEAM_NEUTRAL)
	{
		return nullptr;
	}

	if (NPCInfo->behaviorState == BS_STAND_AND_SHOOT ||
		NPCInfo->behaviorState == BS_HUNT_AND_KILL)
	{
		//Formations guys don't require inFov to pick up a target
		//These other behavior states are active battle states and should not
		//use FOV.  FOV checks are for enemies who are patrolling, guarding, etc.
		visChecks &= ~CHECK_FOV;
		minVis = VIS_360;
	}

	if (findPlayersFirst)
	{
		//try to find a player first
		newenemy = &g_entities[0];
		if (newenemy->client && !(newenemy->flags & FL_NOTARGET) && !(newenemy->s.eFlags & EF_NODRAW))
		{
			if (newenemy->health > 0)
			{
				if (NPC_ValidEnemy(newenemy))
					//enemyTeam == TEAM_PLAYER || newenemy->client->playerTeam == enemyTeam || ( enemyTeam == TEAM_PLAYER ) )
				{
					//FIXME:  check for range and FOV or vis?
					if (newenemy != NPC->lastEnemy)
					{
						//Make sure we're not just going back and forth here
						if (gi.inPVS(newenemy->currentOrigin, NPC->currentOrigin))
						{
							if (NPCInfo->behaviorState == BS_INVESTIGATE || NPCInfo->behaviorState == BS_PATROL)
							{
								if (!NPC->enemy)
								{
									if (!InVisrange(newenemy))
									{
										failed = qtrue;
									}
									else if (NPC_CheckVisibility(newenemy, CHECK_360 | CHECK_FOV | CHECK_VISRANGE) !=
										VIS_FOV)
									{
										failed = qtrue;
									}
								}
							}

							if (!failed)
							{
								VectorSubtract(closestTo->currentOrigin, newenemy->currentOrigin, diff);
								relDist = VectorLengthSquared(diff);
								if (newenemy->client->hiddenDist > 0)
								{
									if (relDist > newenemy->client->hiddenDist * newenemy->client->hiddenDist)
									{
										//out of hidden range
										if (VectorLengthSquared(newenemy->client->hiddenDir))
										{
											//They're only hidden from a certain direction, check
											VectorNormalize(diff);
											const float dot = DotProduct(newenemy->client->hiddenDir, diff);
											if (dot > 0.5)
											{
												//I'm not looking in the right dir toward them to see them
												failed = qtrue;
											}
											else
											{
												Debug_Printf(debugNPCAI, DEBUG_LEVEL_INFO,
													"%s saw %s trying to hide - hiddenDir %s targetDir %s dot %f\n",
													NPC->targetname, newenemy->targetname,
													vtos(newenemy->client->hiddenDir), vtos(diff), dot);
											}
										}
										else
										{
											failed = qtrue;
										}
									}
									else
									{
										Debug_Printf(debugNPCAI, DEBUG_LEVEL_INFO,
											"%s saw %s trying to hide - hiddenDist %f\n", NPC->targetname,
											newenemy->targetname, newenemy->client->hiddenDist);
									}
								}

								if (!failed)
								{
									if (findClosest)
									{
										if (relDist < bestDist)
										{
											if (!NPC_EnemyTooFar(newenemy, relDist, qfalse))
											{
												if (checkVis)
												{
													if (NPC_CheckVisibility(newenemy, visChecks) == minVis)
													{
														bestDist = relDist;
														closestEnemy = newenemy;
													}
												}
												else
												{
													bestDist = relDist;
													closestEnemy = newenemy;
												}
											}
										}
									}
									else if (!NPC_EnemyTooFar(newenemy, 0, qfalse))
									{
										if (checkVis)
										{
											if (NPC_CheckVisibility(newenemy, CHECK_360 | CHECK_FOV | CHECK_VISRANGE) ==
												VIS_FOV)
											{
												choice[num_choices++] = newenemy->s.number;
											}
										}
										else
										{
											choice[num_choices++] = newenemy->s.number;
										}
									}
								}
							}
						}
					}
				}
			}
		}
	}

	if (findClosest && closestEnemy)
	{
		return closestEnemy;
	}

	if (num_choices)
	{
		return &g_entities[choice[rand() % num_choices]];
	}

	num_choices = 0;
	bestDist = 2048.0f;
	closestEnemy = nullptr;

	for (int entNum = 0; entNum < globals.num_entities; entNum++)
	{
		newenemy = &g_entities[entNum];

		if (newenemy != NPC && (newenemy->client || newenemy->svFlags & SVF_NONNPC_ENEMY) && !(newenemy->flags &
			FL_NOTARGET) && !(newenemy->s.eFlags & EF_NODRAW))
		{
			if (newenemy->health > 0)
			{
				if (newenemy->client && NPC_ValidEnemy(newenemy)
					|| !newenemy->client && newenemy->noDamageTeam == enemyTeam)
				{
					//FIXME:  check for range and FOV or vis?
					if (NPC->client->playerTeam == TEAM_PLAYER && enemyTeam == TEAM_PLAYER)
					{
						//player allies turning on ourselves?  How?
						if (newenemy->s.number)
						{
							//only turn on the player, not other player allies
							continue;
						}
					}

					if (!NPC_FollowerMayFight(newenemy))
					{
						continue; // he follows the player: too far off or not to be got at (2026-12-21)
					}

					if (newenemy != NPC->lastEnemy)
					{
						//Make sure we're not just going back and forth here
						if (!gi.inPVS(newenemy->currentOrigin, NPC->currentOrigin))
						{
							continue;
						}

						if (NPCInfo->behaviorState == BS_INVESTIGATE || NPCInfo->behaviorState == BS_PATROL)
						{
							if (!NPC->enemy)
							{
								if (!InVisrange(newenemy))
								{
									continue;
								}
								if (NPC_CheckVisibility(newenemy, CHECK_360 | CHECK_FOV | CHECK_VISRANGE) != VIS_FOV)
								{
									continue;
								}
							}
						}

						VectorSubtract(closestTo->currentOrigin, newenemy->currentOrigin, diff);
						relDist = VectorLengthSquared(diff);
						if (newenemy->client && newenemy->client->hiddenDist > 0)
						{
							if (relDist > newenemy->client->hiddenDist * newenemy->client->hiddenDist)
							{
								//out of hidden range
								if (VectorLengthSquared(newenemy->client->hiddenDir))
								{
									//They're only hidden from a certain direction, check
									VectorNormalize(diff);
									const float dot = DotProduct(newenemy->client->hiddenDir, diff);
									if (dot > 0.5)
									{
										//I'm not looking in the right dir toward them to see them
										continue;
									}
									Debug_Printf(debugNPCAI, DEBUG_LEVEL_INFO,
										"%s saw %s trying to hide - hiddenDir %s targetDir %s dot %f\n",
										NPC->targetname, newenemy->targetname,
										vtos(newenemy->client->hiddenDir), vtos(diff), dot);
								}
								else
								{
									continue;
								}
							}
							else
							{
								Debug_Printf(debugNPCAI, DEBUG_LEVEL_INFO, "%s saw %s trying to hide - hiddenDist %f\n",
									NPC->targetname, newenemy->targetname, newenemy->client->hiddenDist);
							}
						}

						if (findClosest)
						{
							if (relDist < bestDist)
							{
								if (!NPC_EnemyTooFar(newenemy, relDist, qfalse))
								{
									if (checkVis)
									{
										//FIXME: NPCs need to be able to pick up other NPCs behind them,
										//but for now, commented out because it was picking up enemies it shouldn't
										//if ( NPC_CheckVisibility ( newenemy, CHECK_360|CHECK_VISRANGE ) >= VIS_360 )
										if (NPC_CheckVisibility(newenemy, visChecks) == minVis)
										{
											bestDist = relDist;
											closestEnemy = newenemy;
										}
									}
									else
									{
										bestDist = relDist;
										closestEnemy = newenemy;
									}
								}
							}
						}
						else if (!NPC_EnemyTooFar(newenemy, 0, qfalse))
						{
							if (checkVis)
							{
								//if( NPC_CheckVisibility ( newenemy, CHECK_360|CHECK_FOV|CHECK_VISRANGE ) == VIS_FOV )
								if (NPC_CheckVisibility(newenemy, CHECK_360 | CHECK_VISRANGE) >= VIS_360)
								{
									choice[num_choices++] = newenemy->s.number;
								}
							}
							else
							{
								choice[num_choices++] = newenemy->s.number;
							}
						}
					}
				}
			}
		}
	}

	if (findClosest)
	{
		//FIXME: you can pick up an enemy around a corner this way.
		NPC->NPC->enemyLastSeenTime = level.time;
		return closestEnemy;
	}

	if (!num_choices)
	{
		return nullptr;
	}

	return &g_entities[choice[rand() % num_choices]];
}

int NPC_CheckMultipleEnemies(const gentity_t* closest_to, const int enemy_team, const qboolean check_vis)
{
	int vis_checks = CHECK_360 | CHECK_FOV | CHECK_VISRANGE;

	if (enemy_team == TEAM_NEUTRAL)
	{
		return NULL;
	}

	if (NPCInfo->behaviorState == BS_STAND_AND_SHOOT ||
		NPCInfo->behaviorState == BS_HUNT_AND_KILL)
	{
		//Formations guys don't require inFov to pick up a target
		//These other behavior states are active battle states and should not
		//use FOV.  FOV checks are for enemies who are patrolling, guarding, etc.
		vis_checks &= ~CHECK_FOV;
	}

	int num_choices = 0;

	for (int entNum = 0; entNum < globals.num_entities; entNum++)
	{
		const gentity_t* newenemy = &g_entities[entNum];

		if (newenemy != NPC && (newenemy->client || newenemy->svFlags & SVF_NONNPC_ENEMY) && !(newenemy->flags &
			FL_NOTARGET) && !(newenemy->s.eFlags & EF_NODRAW))
		{
			if (newenemy->health > 0)
			{
				if (newenemy->client && NPC_ValidEnemy(newenemy)
					|| !newenemy->client && newenemy->noDamageTeam == enemy_team)
				{
					//FIXME:  check for range and FOV or vis?
					if (NPC->client->playerTeam == TEAM_PLAYER && enemy_team == TEAM_PLAYER)
					{
						//player allies turning on ourselves?  How?
						if (newenemy->s.number)
						{
							//only turn on the player, not other player allies
							continue;
						}
					}

					if (newenemy != NPC->lastEnemy)
					{
						vec3_t diff = { 0 };
						//Make sure we're not just going back and forth here
						if (!gi.inPVS(newenemy->currentOrigin, NPC->currentOrigin))
						{
							continue;
						}

						if (NPCInfo->behaviorState == BS_INVESTIGATE || NPCInfo->behaviorState == BS_PATROL)
						{
							if (!NPC->enemy)
							{
								if (!InVisrange(newenemy))
								{
									continue;
								}
								if (NPC_CheckVisibility(newenemy, CHECK_360 | CHECK_FOV | CHECK_VISRANGE) != VIS_FOV)
								{
									continue;
								}
							}
						}

						VectorSubtract(closest_to->currentOrigin, newenemy->currentOrigin, diff);
						const float rel_dist = VectorLengthSquared(diff);
						if (newenemy->client && newenemy->client->hiddenDist > 0)
						{
							if (rel_dist > newenemy->client->hiddenDist * newenemy->client->hiddenDist)
							{
								//out of hidden range
								if (VectorLengthSquared(newenemy->client->hiddenDir))
								{
									//They're only hidden from a certain direction, check
									VectorNormalize(diff);
									const float dot = DotProduct(newenemy->client->hiddenDir, diff);
									if (dot > 0.5)
									{
										//I'm not looking in the right dir toward them to see them
										continue;
									}
									Debug_Printf(debugNPCAI, DEBUG_LEVEL_INFO,
										"%s saw %s trying to hide - hiddenDir %s targetDir %s dot %f\n",
										NPC->targetname, newenemy->targetname,
										vtos(newenemy->client->hiddenDir), vtos(diff), dot);
								}
								else
								{
									continue;
								}
							}
							else
							{
								Debug_Printf(debugNPCAI, DEBUG_LEVEL_INFO, "%s saw %s trying to hide - hiddenDist %f\n",
									NPC->targetname, newenemy->targetname, newenemy->client->hiddenDist);
							}
						}

						if (!NPC_EnemyTooFar(newenemy, 0, qfalse))
						{
							int choice[128]{};
							if (check_vis)
							{
								if (NPC_CheckVisibility(newenemy, CHECK_360 | CHECK_VISRANGE) >= VIS_360)
								{
									choice[num_choices++] = newenemy->s.number;
								}
							}
							else
							{
								choice[num_choices++] = newenemy->s.number;
							}
						}
					}
				}
			}
		}
	}

	if (!num_choices)
	{
		return 0;
	}

	return num_choices;
}

gentity_t* NPC_PickAlly(const qboolean facingEachOther, const float range, const qboolean ignoreGroup,
	const qboolean movingOnly)
{
	gentity_t* closestAlly = nullptr;
	float bestDist = range;

	for (int entNum = 0; entNum < globals.num_entities; entNum++)
	{
		gentity_t* ally = &g_entities[entNum];

		if (ally->client)
		{
			if (ally->health > 0)
			{
				if (ally->client->playerTeam == NPC->client->playerTeam || NPC->client->playerTeam == TEAM_ENEMY)
				{
					vec3_t diff = { 0 };
					//if on same team or if player is disguised as your team
					if (ignoreGroup)
					{
						if (ally == NPC->client->leader)
						{
							//reject
							continue;
						}
						if (ally->client->leader && ally->client->leader == NPC)
						{
							//reject
							continue;
						}
					}

					if (!gi.inPVS(ally->currentOrigin, NPC->currentOrigin))
					{
						continue;
					}

					if (movingOnly)
					{
						//They have to be moving relative to each other
						if (!DistanceSquared(ally->client->ps.velocity, NPC->client->ps.velocity))
						{
							continue;
						}
					}

					VectorSubtract(NPC->currentOrigin, ally->currentOrigin, diff);
					const float relDist = VectorNormalize(diff);
					if (relDist < bestDist)
					{
						if (facingEachOther)
						{
							vec3_t vf = { 0 };

							AngleVectors(ally->client->ps.viewangles, vf, nullptr, nullptr);
							VectorNormalize(vf);
							float dot = DotProduct(diff, vf);

							if (dot < 0.5)
							{
								//Not facing in dir to me
								continue;
							}
							//He's facing me, am I facing him?
							AngleVectors(NPC->client->ps.viewangles, vf, nullptr, nullptr);
							VectorNormalize(vf);
							dot = DotProduct(diff, vf);

							if (dot > -0.5)
							{
								//I'm not facing opposite of dir to me
								continue;
							}
							//I am facing him
						}

						if (NPC_CheckVisibility(ally, CHECK_360 | CHECK_VISRANGE) >= VIS_360)
						{
							bestDist = relDist;
							closestAlly = ally;
						}
					}
				}
			}
		}
	}

	return closestAlly;
}

gentity_t* NPC_CheckEnemy(const qboolean find_new, const qboolean too_far_ok, const qboolean set_enemy)
{
	qboolean forcefind_new = qfalse;
	gentity_t* new_enemy = nullptr;

	if (NPC->enemy)
	{
		if (!NPC->enemy->inuse)
		{
			if (set_enemy)
			{
				G_ClearEnemy(NPC);
			}
		}
	}

	if (NPC->svFlags & SVF_IGNORE_ENEMIES)
	{
		//We're ignoring all enemies for now
		if (set_enemy)
		{
			G_ClearEnemy(NPC);
		}
		return nullptr;
	}

	// Kyle does not get new enemies if not close to his leader
	if ((NPC->client->NPC_class == CLASS_KYLE || NPC->client->NPC_class == CLASS_YODA) &&
		NPC->client->leader &&
		Distance(NPC->client->leader->currentOrigin, NPC->currentOrigin) > 3000)
	{
		if (NPC->enemy)
		{
			G_ClearEnemy(NPC);
		}
		return nullptr;
	}

	if (NPC->svFlags & SVF_LOCKEDENEMY)
	{
		//keep this enemy until dead
		if (NPC->enemy)
		{
			if (!NPC->NPC && !(NPC->svFlags & SVF_NONNPC_ENEMY) || NPC->enemy->health > 0)
			{
				//Enemy never had health (a train or info_not_null, etc) or did and is now dead (NPCs, turrets, etc)
				return nullptr;
			}
		}
		NPC->svFlags &= ~SVF_LOCKEDENEMY;
	}

	if (NPC->enemy)
	{
		if (NPC_EnemyTooFar(NPC->enemy, 0, qfalse))
		{
			if (find_new)
			{
				//See if there is a close one and take it if so, else keep this one
				forcefind_new = qtrue;
			}
			else if (!too_far_ok) //FIXME: don't need this extra bool any more
			{
				if (set_enemy)
				{
					G_ClearEnemy(NPC);
				}
			}
		}
		else if (!gi.inPVS(NPC->currentOrigin, NPC->enemy->currentOrigin))
		{
			//FIXME: should this be a line-of site check?
			if (NPC->enemy->client && NPC->enemy->client->hiddenDist)
			{
				//He ducked into shadow while we weren't looking
				//Drop enemy and see if we should search for him
				NPC_LostEnemyDecideChase();
			}
			else
			{
				//If we're not chasing him, we need to lose him
			}
		}
	}

	if (NPC->enemy)
	{
		if (NPC->enemy->health <= 0 || NPC->enemy->flags & FL_NOTARGET)
		{
			if (set_enemy)
			{
				G_ClearEnemy(NPC);
			}
		}
	}

	const gentity_t* closest_to = NPC;

	if (NPCInfo->defendEnt)
	{
		//Trying to protect someone
		if (NPCInfo->defendEnt->health > 0)
		{
			//Still alive, We presume we're close to them, navigation should handle this?
			if (NPCInfo->defendEnt->enemy)
			{
				//They were shot or acquired an enemy
				if (NPC->enemy != NPCInfo->defendEnt->enemy)
				{
					//They have a different enemy, take it!
					new_enemy = NPCInfo->defendEnt->enemy;
					if (set_enemy)
					{
						G_SetEnemy(NPC, NPCInfo->defendEnt->enemy);
					}
				}
			}
			else if (NPC->enemy == nullptr)
			{
				//We don't have an enemy, so find closest to defendEnt
				closest_to = NPCInfo->defendEnt;
			}
		}
	}

	if (!NPC->enemy || NPC->enemy && NPC->enemy->health <= 0 || forcefind_new)
	{
		qboolean foundenemy = qfalse;

		if (!find_new)
		{
			if (set_enemy)
			{
				NPC->lastEnemy = NPC->enemy;
				G_ClearEnemy(NPC);
			}
			return nullptr;
		}

		//If enemy dead or un shootable, look for others on out enemy's team
		if (NPC->client->enemyTeam != TEAM_NEUTRAL)
		{
			new_enemy = NPC_PickEnemy(closest_to, NPC->client->enemyTeam, qtrue, qfalse, qtrue);
			//3rd parm was (NPC->enemyTeam == TEAM_STARFLEET)

			if (new_enemy)
			{
				foundenemy = qtrue;
				if (set_enemy)
				{
					G_SetEnemy(NPC, new_enemy);
				}
			}
		}

		if (!forcefind_new)
		{
			if (!foundenemy)
			{
				if (set_enemy)
				{
					NPC->lastEnemy = NPC->enemy;
					G_ClearEnemy(NPC);
				}
			}

			NPC->cantHitEnemyCounter = 0;
		}
	}

	if (NPC->enemy && NPC->enemy->client)
	{
		if (NPC->enemy->client->playerTeam
			&& NPC->enemy->client->playerTeam != TEAM_FREE)
		{
			if (NPC->client->playerTeam != NPC->enemy->client->playerTeam
				&& NPC->client->enemyTeam != TEAM_FREE
				&& NPC->client->enemyTeam != NPC->enemy->client->playerTeam)
			{
				NPC->client->enemyTeam = NPC->enemy->client->playerTeam;
			}
		}
	}

	npc_check_speak(NPC);

	return new_enemy;
}

/*
-------------------------
NPC_ClearShot
-------------------------
*/

qboolean NPC_ClearShot(const gentity_t* ent)
{
	if (NPC == nullptr || ent == nullptr)
		return qfalse;

	vec3_t muzzle = { 0 };
	trace_t tr = { qfalse };

	CalcEntitySpot(NPC, SPOT_WEAPON, muzzle);

	// add aim error
	// use weapon instead of specific npc types, although you could add certain npc classes if you wanted
	if (NPC->s.weapon == WP_BLASTER || NPC->s.weapon == WP_BLASTER_PISTOL || NPC->s.weapon == WP_DROIDEKA) // any other guns to check for?
	{
		constexpr vec3_t mins = { -2, -2, -2 };
		constexpr vec3_t maxs = { 2, 2, 2 };

		gi.trace(&tr, muzzle, mins, maxs, ent->currentOrigin, NPC->s.number, MASK_SHOT, static_cast<EG2_Collision>(0),
			0);
	}
	else
	{
		gi.trace(&tr, muzzle, nullptr, nullptr, ent->currentOrigin, NPC->s.number, MASK_SHOT,
			static_cast<EG2_Collision>(0), 0);
	}

	if (tr.startsolid || tr.allsolid)
	{
		return qfalse;
	}

	if (tr.entityNum == ent->s.number)
		return qtrue;

	return qfalse;
}

/*
-------------------------
NPC_ShotEntity
-------------------------
*/

int NPC_ShotEntity(const gentity_t* ent, vec3_t impactPos)
{
	if (NPC == nullptr || ent == nullptr)
		return qfalse;

	vec3_t muzzle = { 0 };
	vec3_t targ = { 0 };
	trace_t tr = { qfalse };

	if (NPC->s.weapon == WP_THERMAL)
	{
		//thermal aims from slightly above head
		//FIXME: what about low-angle shots, rolling the thermal under something?
		vec3_t angles = { 0 }, forward = { 0 }, end = { 0 };

		CalcEntitySpot(NPC, SPOT_HEAD, muzzle);
		VectorSet(angles, 0, NPC->client->ps.viewangles[1], 0);
		AngleVectors(angles, forward, nullptr, nullptr);
		VectorMA(muzzle, 8, forward, end);
		end[2] += 24;
		gi.trace(&tr, muzzle, vec3_origin, vec3_origin, end, NPC->s.number, MASK_SHOT, static_cast<EG2_Collision>(0),
			0);
		VectorCopy(tr.endpos, muzzle);
	}
	else
	{
		CalcEntitySpot(NPC, SPOT_WEAPON, muzzle);
	}
	CalcEntitySpot(ent, SPOT_CHEST, targ);

	// add aim error
	// use weapon instead of specific npc types, although you could add certain npc classes if you wanted
	if (NPC->s.weapon == WP_BLASTER || NPC->s.weapon == WP_BLASTER_PISTOL || NPC->s.weapon == WP_DROIDEKA) // any other guns to check for?
	{
		constexpr vec3_t mins = { -2, -2, -2 };
		constexpr vec3_t maxs = { 2, 2, 2 };

		gi.trace(&tr, muzzle, mins, maxs, targ, NPC->s.number, MASK_SHOT, static_cast<EG2_Collision>(0), 0);
	}
	else
	{
		gi.trace(&tr, muzzle, nullptr, nullptr, targ, NPC->s.number, MASK_SHOT, static_cast<EG2_Collision>(0), 0);
	}
	//FIXME: if using a bouncing weapon like the bowcaster, should we check the reflection of the wall, too?
	if (impactPos)
	{
		//they want to know *where* the hit would be, too
		VectorCopy(tr.endpos, impactPos);
	}
	/* // NPCs should be able to shoot even if the muzzle would be inside their target
		if ( tr.startsolid || tr.allsolid )
		{
			return ENTITYNUM_NONE;
		}
	*/
	return tr.entityNum;
}

qboolean NPC_EvaluateShot(const int hit, qboolean glassOK)
{
	if (!NPC->enemy)
	{
		return qfalse;
	}

	if (hit == NPC->enemy->s.number || g_entities[hit].svFlags & SVF_GLASS_BRUSH)
	{
		//can hit enemy or will hit glass, so shoot anyway
		return qtrue;
	}
	return qfalse;
}

/*
NPC_CheckAttack

Simply checks aggression and returns true or false
*/

qboolean NPC_CheckAttack(float scale)
{
	if (!scale)
		scale = 1.0;

	if (static_cast<float>(NPCInfo->stats.aggression) * scale < Q_flrand(0, 4))
	{
		return qfalse;
	}

	if (NPCInfo->shotTime > level.time)
		return qfalse;

	return qtrue;
}

/*
NPC_CheckDefend

Simply checks evasion and returns true or false
*/

qboolean NPC_CheckDefend(float scale)
{
	if (!scale)
		scale = 1.0;

	if (static_cast<float>(NPCInfo->stats.evasion) > Q_flrand(0.0f, 1.0f) * 4 * scale)
		return qtrue;

	return qfalse;
}

//NOTE: BE SURE TO CHECK PVS BEFORE THIS!
qboolean NPC_CheckCanAttack(float attack_scale, qboolean stationary)
{
	vec3_t delta = { 0 };
	vec3_t angleToEnemy = { 0 };
	vec3_t muzzle = { 0 }, enemy_org = { 0 }; //, enemy_head;
	qboolean attack_ok = qfalse;
	//	qboolean	duck_ok = qfalse;
	qboolean dead_on = qfalse;
	const float max_aim_off = 128 - 16 * static_cast<float>(NPCInfo->stats.aim);
	trace_t tr = { qfalse };

	if (NPC->enemy->flags & FL_NOTARGET)
	{
		return qfalse;
	}

	//FIXME: only check to see if should duck if that provides cover from the
	//enemy!!!
	if (!attack_scale)
	{
		attack_scale = 1.0;
	}
	//Yaw to enemy
	CalcEntitySpot(NPC->enemy, SPOT_HEAD, enemy_org);
	NPC_AimWiggle(enemy_org);

	CalcEntitySpot(NPC, SPOT_WEAPON, muzzle);

	VectorSubtract(enemy_org, muzzle, delta);
	vectoangles(delta, angleToEnemy);
	const float distanceToEnemy = VectorNormalize(delta);

	NPC->NPC->desiredYaw = angleToEnemy[YAW];
	NPC_UpdateFiringAngles(qfalse, qtrue);

	if (NPC_EnemyTooFar(NPC->enemy, distanceToEnemy * distanceToEnemy, qtrue))
	{
		//Too far away?  Do not attack
		return qfalse;
	}

	if (client->fireDelay > 0)
	{
		//already waiting for a shot to fire
		NPC->NPC->desiredPitch = angleToEnemy[PITCH];
		NPC_UpdateFiringAngles(qtrue, qfalse);
		return qfalse;
	}

	if (NPCInfo->scriptFlags & SCF_DONT_FIRE)
	{
		return qfalse;
	}

	NPCInfo->enemyLastVisibility = enemyVisibility;
	//See if they're in our FOV and we have a clear shot to them
	enemyVisibility = NPC_CheckVisibility(NPC->enemy, CHECK_360 | CHECK_FOV); ////CHECK_PVS|

	if (enemyVisibility >= VIS_FOV)
	{
		vec3_t hitspot = { 0 };
		const gentity_t* traceEnt = nullptr;
		vec3_t forward = { 0 };
		//He's in our FOV
		attack_ok = qtrue;
		//CalcEntitySpot( NPC->enemy, SPOT_HEAD, enemy_head);

		//Check to duck
		if (NPC->enemy->client)
		{
			if (NPC->enemy->enemy == NPC)
			{
				if (NPC->enemy->client->buttons & BUTTON_ATTACK)
				{
					//FIXME: determine if enemy fire angles would hit me or get close
					if (NPC_CheckDefend(1.0)) //FIXME: Check self-preservation?  Health?
					{
						//duck and don't shoot
						attack_ok = qfalse;
						ucmd.upmove = -127;
					}
				}
			}
		}

		if (attack_ok)
		{
			//are we gonna hit him
			//NEW: use actual forward facing
			AngleVectors(client->ps.viewangles, forward, nullptr, nullptr);
			VectorMA(muzzle, distanceToEnemy, forward, hitspot);
			gi.trace(&tr, muzzle, nullptr, nullptr, hitspot, NPC->s.number, MASK_SHOT, static_cast<EG2_Collision>(0),
				0);
			ShotThroughGlass(&tr, NPC->enemy, hitspot, MASK_SHOT);
			/*
			//OLD: trace regardless of facing
			gi.trace ( &tr, muzzle, NULL, NULL, enemy_org, NPC->s.number, MASK_SHOT );
			ShotThroughGlass(&tr, NPC->enemy, enemy_org, MASK_SHOT);
			*/

			traceEnt = &g_entities[tr.entityNum];

			/*
			if( traceEnt != NPC->enemy &&//FIXME: if someone on our team is in the way, suggest that they duck if possible
				(!traceEnt || !traceEnt->client || !NPC->client->enemyTeam || NPC->client->enemyTeam != traceEnt->client->playerTeam) )
			{//no, so shoot for somewhere between the head and torso
				//NOTE: yes, I know this looks weird, but it works
				enemy_org[0] += 0.3*Q_flrand(NPC->enemy->mins[0], NPC->enemy->maxs[0]);
				enemy_org[1] += 0.3*Q_flrand(NPC->enemy->mins[1], NPC->enemy->maxs[1]);
				enemy_org[2] -= NPC->enemy->maxs[2]*Q_flrand(0.0f, 1.0f);

				attack_scale *= 0.75;
				gi.trace ( &tr, muzzle, NULL, NULL, enemy_org, NPC->s.number, MASK_SHOT );
				ShotThroughGlass(&tr, NPC->enemy, enemy_org, MASK_SHOT);
				traceEnt = &g_entities[tr.entityNum];
			}
			*/

			VectorCopy(tr.endpos, hitspot);

			if (traceEnt == NPC->enemy || traceEnt->client && NPC->client->enemyTeam && NPC->client->enemyTeam ==
				traceEnt->client->playerTeam)
			{
				dead_on = qtrue;
			}
			else
			{
				attack_scale *= 0.5;
				if (NPC->client->playerTeam)
				{
					if (traceEnt && traceEnt->client && traceEnt->client->playerTeam)
					{
						if (NPC->client->playerTeam == traceEnt->client->playerTeam)
						{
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
			vectoangles(delta, angleToEnemy);
			NPC->NPC->desiredPitch = angleToEnemy[PITCH];
			NPC_UpdateFiringAngles(qtrue, qfalse);

			if (!dead_on)
			{
				vec3_t diff = { 0 };
				//We're not going to hit him directly, try a suppressing fire
				//see if where we're going to shoot is too far from his origin
				if (traceEnt && (traceEnt->health <= 30 || EntIsGlass(traceEnt)))
				{
					//easy to kill - go for it
					if (traceEnt->e_DieFunc == dieF_ExplodeDeath_Wait && traceEnt->splashDamage)
					{
						//going to explode, don't shoot if close to self
						VectorSubtract(NPC->currentOrigin, traceEnt->currentOrigin, diff);
						if (VectorLengthSquared(diff) < traceEnt->splashRadius * traceEnt->splashRadius)
						{
							//Too close to shoot!
							attack_ok = qfalse;
						}
						else
						{
							//Hey, it might kill him, do it!
							attack_scale *= 2; //
						}
					}
				}
				else
				{
					AngleVectors(client->ps.viewangles, forward, nullptr, nullptr);
					VectorMA(muzzle, distanceToEnemy, forward, hitspot);
					VectorSubtract(hitspot, enemy_org, diff);
					float aim_off = VectorLength(diff);
					if (aim_off > Q_flrand(0.0f, 1.0f) * max_aim_off) //FIXME: use aim value to allow poor aim?
					{
						attack_scale *= 0.75;
						//see if where we're going to shoot is too far from his head
						VectorSubtract(hitspot, enemy_org, diff);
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
	else
	{
		//Update pitch anyway
		NPC->NPC->desiredPitch = angleToEnemy[PITCH];
		NPC_UpdateFiringAngles(qtrue, qfalse);
	}

	if (attack_ok)
	{
		if (NPC_CheckAttack(attack_scale))
		{
			//check aggression to decide if we should shoot
			enemyVisibility = VIS_SHOOT;
			WeaponThink();
		}
		else
			attack_ok = qfalse;
	}

	return attack_ok;
}

//========================================================================================
//OLD id-style hunt and kill
//========================================================================================
/*
ideal_distance

determines what the NPC's ideal distance from it's enemy should
be in the current situation
*/
float ideal_distance()
{
	float ideal = 225 - 20 * NPCInfo->stats.aggression;
	switch (NPC->s.weapon)
	{
	case WP_ROCKET_LAUNCHER:
		ideal += 200;
		break;

	case WP_CONCUSSION:
		ideal += 200;
		break;

	case WP_THERMAL:
		ideal += 50;
		break;

	case WP_SABER:
	case WP_BRYAR_PISTOL:
	case WP_SBD_PISTOL:
	case WP_WRIST_BLASTER:
	case WP_BLASTER_PISTOL:
	case WP_BLASTER:
	case WP_DROIDEKA:
	case WP_JAWA:
	default:
		break;
	}

	return ideal;
}

/*QUAKED point_combat (0.7 0 0.7) (-20 -20 -24) (20 20 45) DUCK FLEE INVESTIGATE SQUAD LEAN SNIPE
NPCs in b_state BS_COMBAT_POINT will find their closest empty combat_point

DUCK - NPC will duck and fire from this point, NOT IMPLEMENTED?
FLEE - Will choose this point when running
INVESTIGATE - Will look here if a sound is heard near it
SQUAD - NOT IMPLEMENTED
LEAN - Lean-type cover, NOT IMPLEMENTED
SNIPE - Snipers look for these first, NOT IMPLEMENTED
*/

void SP_point_combat(gentity_t* self)
{
	if (level.numCombatPoints >= MAX_COMBAT_POINTS)
	{
#ifndef FINAL_BUILD
		gi.Printf(S_COLOR_RED"ERROR:  Too many combat points, limit is %d\n", MAX_COMBAT_POINTS);
#endif
		G_FreeEntity(self);
		return;
	}

	self->s.origin[2] += 0.125;
	G_SetOrigin(self, self->s.origin);
	gi.linkentity(self);

	if (G_CheckInSolid(self, qtrue))
	{
#ifndef FINAL_BUILD
		gi.Printf(S_COLOR_RED"ERROR: combat point at %s in solid!\n", vtos(self->currentOrigin));
#endif
	}

	VectorCopy(self->currentOrigin, level.combatPoints[level.numCombatPoints].origin);

	level.combatPoints[level.numCombatPoints].flags = self->spawnflags;
	level.combatPoints[level.numCombatPoints].occupied = qfalse;

	level.numCombatPoints++;

	SpawnedPoint(self, NAV::PT_COMBATNODE);

	G_FreeEntity(self);
};

void CP_FindCombatPointWaypoints()
{
	if ((com_outcast && com_outcast->integer == 1) || (com_outcast && com_outcast->integer == 4)) //playing outcast
	{
		for (int i = 0; i < level.numCombatPoints; i++)
		{
			level.combatPoints[i].waypoint = NAV::GetNearestNode(level.combatPoints[i].origin);
			if (level.combatPoints[i].waypoint == WAYPOINT_NONE)
			{
				// JK2 maps: their combat points can sit above or below the nearest node, so allow a node at another height
				level.combatPoints[i].waypoint = NAV::GetNearestNode(level.combatPoints[i].origin, 0, 0, ENTITYNUM_NONE, true);
			}
#ifndef FINAL_BUILD
			if (level.combatPoints[i].waypoint == WAYPOINT_NONE)
			{
				// as JK2: a warning, not an assert / shutdown (a combat point without a waypoint is only used by the
				// clear-path checks)
				gi.Printf(S_COLOR_YELLOW"WARNING: Combat Point at %s has no waypoint\n", vtos(level.combatPoints[i].origin));
			}
#endif
		}
	}
	else
	{
		for (int i = 0; i < level.numCombatPoints; i++)
		{
			level.combatPoints[i].waypoint = NAV::GetNearestNode(level.combatPoints[i].origin);
			if (level.combatPoints[i].waypoint == WAYPOINT_NONE)
			{
				assert(0);
				level.combatPoints[i].waypoint = NAV::GetNearestNode(level.combatPoints[i].origin);
				gi.Printf(S_COLOR_RED"ERROR: Combat Point at %s has no waypoint!\n", vtos(level.combatPoints[i].origin));
				delayedShutDown = level.time + 100;
			}
		}
	}
}

/*
-------------------------
NPC_CollectCombatPoints
-------------------------
*/

using combatPoint_m = std::map<float, int>;

static int NPC_CollectCombatPoints(const vec3_t origin, const float radius, combatPoint_m& points, const int flags)
{
	const float radiusSqr = radius * radius;
	float distance = 0.0f;

	//Collect all nearest
	for (int i = 0; i < level.numCombatPoints; i++)
	{
		//Must be vacant
		if (level.combatPoints[i].occupied == static_cast<int>(qtrue))
			continue;

		//If we want a duck space, make sure this is one
		if (flags & CP_DUCK && !(level.combatPoints[i].flags & CPF_DUCK))
			continue;

		//If we want a flee point, make sure this is one
		if (flags & CP_FLEE && !(level.combatPoints[i].flags & CPF_FLEE))
			continue;

		//If we want a snipe point, make sure this is one
		if (flags & CP_SNIPE && !(level.combatPoints[i].flags & CPF_SNIPE))
			continue;

		///Make sure this is an investigate combat point
		if (flags & CP_INVESTIGATE && level.combatPoints[i].flags & CPF_INVESTIGATE)
			continue;

		//Squad points are only valid if we're looking for them
		if (level.combatPoints[i].flags & CPF_SQUAD && (flags & CP_SQUAD) == qfalse)
			continue;

		if (flags & CP_NO_PVS)
		{
			//must not be within PVS of mu current origin
			if (gi.inPVS(origin, level.combatPoints[i].origin))
			{
				continue;
			}
		}

		if (flags & CP_HORZ_DIST_COLL)
		{
			distance = DistanceHorizontalSquared(origin, level.combatPoints[i].origin);
		}
		else
		{
			distance = DistanceSquared(origin, level.combatPoints[i].origin);
		}

		if (distance < radiusSqr)
		{
			//Using a map will sort nearest automatically
			points[distance] = i;
		}
	}

	return points.size();
}

/*
-------------------------
NPC_FindCombatPoint
-------------------------
*/

constexpr auto MIN_AVOID_DOT = 0.7f;
constexpr auto MIN_AVOID_DISTANCE = 128;
#define MIN_AVOID_DISTANCE_SQUARED	( MIN_AVOID_DISTANCE * MIN_AVOID_DISTANCE )
constexpr auto CP_COLLECT_RADIUS = 512.0f;

int NPC_FindCombatPoint(const vec3_t position, const vec3_t avoidPosition, vec3_t dest_position, const int flags,
	float avoidDist, const int ignorePoint)
{
	combatPoint_m points;

	constexpr int best = -1; //, cost, bestCost = Q3_INFINITE, waypoint = WAYPOINT_NONE, destWaypoint = WAYPOINT_NONE;
	trace_t tr = { qfalse };
	float collRad = CP_COLLECT_RADIUS;
	vec3_t enemyPosition = { 0 };
	const float visRangeSq = NPCInfo->stats.visrange * NPCInfo->stats.visrange;
	const bool useHorizDist = NPC->s.weapon == WP_THERMAL || flags & CP_HORZ_DIST_COLL;

	if (NPC->enemy)
	{
		VectorCopy(NPC->enemy->currentOrigin, enemyPosition);
	}
	else if (avoidPosition)
	{
		VectorCopy(avoidPosition, enemyPosition);
	}
	else if (dest_position)
	{
		VectorCopy(dest_position, enemyPosition);
	}
	else
	{
		VectorCopy(NPC->currentOrigin, enemyPosition);
	}

	if (avoidDist <= 0)
	{
		avoidDist = MIN_AVOID_DISTANCE_SQUARED;
	}
	else
	{
		avoidDist *= avoidDist;
	}

	//Collect our nearest points
	if (flags & CP_NO_PVS || flags & CP_TRYFAR)
	{
		//much larger radius since most will be dropped?
		collRad = CP_COLLECT_RADIUS * 4;
	}
	NPC_CollectCombatPoints(dest_position, collRad, points, flags); //position

	for (const auto& point : points)
	{
		const int i = point.second;

		//Must not be one we want to ignore
		if (i == ignorePoint)
		{
			continue;
		}

		//Get some distances for reasoning
		//distSqPointToNPC		= (*cpi).first;

		float distSqPointToEnemy = DistanceSquared(level.combatPoints[i].origin, enemyPosition);
		float distSqPointToEnemyHoriz = DistanceHorizontalSquared(level.combatPoints[i].origin, enemyPosition);
		const float distSqPointToEnemyCheck = useHorizDist ? distSqPointToEnemyHoriz : distSqPointToEnemy;

		float distSqNPCToEnemy = DistanceSquared(NPC->currentOrigin, enemyPosition);
		float distSqNPCToEnemyHoriz = DistanceHorizontalSquared(NPC->currentOrigin, enemyPosition);
		const float distSqNPCToEnemyCheck = useHorizDist ? distSqNPCToEnemyHoriz : distSqNPCToEnemy;

		//Ignore points that are farther than currently located
		if (flags & CP_APPROACH_ENEMY && distSqPointToEnemyCheck > distSqNPCToEnemyCheck)
		{
			continue;
		}

		//Ignore points that are closer than currently located
		if (flags & CP_RETREAT && distSqPointToEnemyCheck < distSqNPCToEnemyCheck)
		{
			continue;
		}

		//Ignore points that are out of vis range
		if (flags & CP_CLEAR && distSqPointToEnemyCheck > visRangeSq)
		{
			continue;
		}

		//Avoid this position?
		if (avoidPosition && !(flags & CP_AVOID_ENEMY) && flags & CP_AVOID && DistanceSquared(
			level.combatPoints[i].origin, avoidPosition) < avoidDist)
		{
			continue;
		}

		//We want a point on other side of the enemy from current pos
		if (flags & CP_FLANK)
		{
			vec3_t eDir2CP = { 0 };
			vec3_t eDir2Me = { 0 };
			VectorSubtract(position, enemyPosition, eDir2Me);
			VectorNormalize(eDir2Me);

			VectorSubtract(level.combatPoints[i].origin, enemyPosition, eDir2CP);
			VectorNormalize(eDir2CP);

			const float dotToCp = DotProduct(eDir2Me, eDir2CP);

			//Not far enough behind enemy from current pos
			if (dotToCp >= 0.4)
			{
				continue;
			}
		}

		//we must have a route to the combat point
		if (flags & CP_HAS_ROUTE && !NAV::InSameRegion(NPC, level.combatPoints[i].origin))
		{
			continue;
		}

		//See if we're trying to avoid our enemy
		if (flags & CP_AVOID_ENEMY)
		{
			//Can't be too close to the enemy
			if (distSqPointToEnemy < avoidDist)
			{
				continue;
			}

			// otherwise, if currently safe and the path is not safe, ignore this point
			if (distSqNPCToEnemy > avoidDist &&
				!NAV::SafePathExists(position, level.combatPoints[i].origin, enemyPosition, avoidDist))
			{
				continue;
			}
		}

		//Okay, now make sure it's not blocked
		gi.trace(&tr, level.combatPoints[i].origin, NPC->mins, NPC->maxs, level.combatPoints[i].origin, NPC->s.number,
			NPC->clipmask, static_cast<EG2_Collision>(0), 0);
		if (tr.allsolid || tr.startsolid)
		{
			continue;
		}

		if (NPC->enemy)
		{
			// Ignore Points That Do Not Have A Clear LOS To The Player
			if (flags & CP_CLEAR)
			{
				vec3_t weaponOffset = { 0 };
				CalcEntitySpot(NPC, SPOT_WEAPON, weaponOffset);
				VectorSubtract(weaponOffset, NPC->currentOrigin, weaponOffset);
				VectorAdd(weaponOffset, level.combatPoints[i].origin, weaponOffset);

				if (NPC_ClearLOS(weaponOffset, NPC->enemy) == qfalse)
				{
					continue;
				}
			}

			// Ignore points that are not behind cover
			if (flags & CP_COVER && NPC_ClearLOS(level.combatPoints[i].origin, NPC->enemy) == qtrue)
			{
				continue;
			}
		}

		//they are sorted by this distance, so the first one to get this far is the closest
		return i;
	}

	return best;
}

int NPC_FindCombatPointRetry(const vec3_t position,
	const vec3_t avoidPosition,
	vec3_t dest_position,
	int* cpFlags,
	const float avoidDist,
	const int ignorePoint)
{
	int cp = NPC_FindCombatPoint(position,
		avoidPosition,
		dest_position,
		*cpFlags,
		avoidDist,
		ignorePoint);
	while (cp == -1 && (*cpFlags & ~CP_HAS_ROUTE) != CP_ANY)
	{
		//start "OR"ing out certain flags to see if we can find *any* point
		if (*cpFlags & CP_INVESTIGATE)
		{
			//don't need to investigate
			*cpFlags &= ~CP_INVESTIGATE;
		}
		else if (*cpFlags & CP_SQUAD)
		{
			//don't need to stick to squads
			*cpFlags &= ~CP_SQUAD;
		}
		else if (*cpFlags & CP_DUCK)
		{
			//don't need to duck
			*cpFlags &= ~CP_DUCK;
		}
		else if (*cpFlags & CP_NEAREST)
		{
			//don't need closest one to me
			*cpFlags &= ~CP_NEAREST;
		}
		else if (*cpFlags & CP_FLANK)
		{
			//don't need to flank enemy
			*cpFlags &= ~CP_FLANK;
		}
		else if (*cpFlags & CP_SAFE)
		{
			//don't need one that hasn't been shot at recently
			*cpFlags &= ~CP_SAFE;
		}
		else if (*cpFlags & CP_CLOSEST)
		{
			//don't need to get closest to enemy
			*cpFlags &= ~CP_CLOSEST;
			//but let's try to approach at least
			*cpFlags |= CP_APPROACH_ENEMY;
		}
		else if (*cpFlags & CP_APPROACH_ENEMY)
		{
			//don't need to approach enemy
			*cpFlags &= ~CP_APPROACH_ENEMY;
		}
		else if (*cpFlags & CP_COVER)
		{
			//don't need cover
			*cpFlags &= ~CP_COVER;
			//but let's pick one that makes us duck
			//*cpFlags |= CP_DUCK;
		}
		else if (*cpFlags & CP_RETREAT)
		{
			//don't need to retreat
			*cpFlags &= ~CP_RETREAT;
		}
		else if (*cpFlags & CP_FLEE)
		{
			//don't need to flee
			*cpFlags &= ~CP_FLEE;
			//but at least avoid enemy and pick one that gives cover
			*cpFlags |= CP_COVER | CP_AVOID_ENEMY;
		}
		else if (*cpFlags & CP_AVOID)
		{
			//okay, even pick one right by me
			*cpFlags &= ~CP_AVOID;
		}
		else if (*cpFlags & CP_SHORTEST_PATH)
		{
			//okay, don't need the one with the shortest path
			*cpFlags &= ~CP_SHORTEST_PATH;
		}
		else
		{
			//screw it, we give up!
			return -1;
		}
		//now try again
		cp = NPC_FindCombatPoint(position,
			avoidPosition,
			dest_position,
			*cpFlags,
			avoidDist,
			ignorePoint);
	}
	return cp;
}

/*
-------------------------
NPC_FindSquadPoint
-------------------------
*/

int NPC_FindSquadPoint(vec3_t position)
{
	float nearestDist = static_cast<float>(WORLD_SIZE) * static_cast<float>(WORLD_SIZE);
	int nearestPoint = -1;

	//float			playerDist = DistanceSquared( g_entities[0].currentOrigin, NPC->currentOrigin );

	for (int i = 0; i < level.numCombatPoints; i++)
	{
		//Squad points are only valid if we're looking for them
		if ((level.combatPoints[i].flags & CPF_SQUAD) == qfalse)
			continue;

		//Must be vacant
		if (level.combatPoints[i].occupied == qtrue)
			continue;

		const float dist = DistanceSquared(position, level.combatPoints[i].origin);

		//The point cannot take us past the player
		//if ( dist > ( playerDist * DotProduct( dirToPlayer, playerDir ) ) )	//FIXME: Retain this
		//	continue;

		//See if this is closer than the others
		if (dist < nearestDist)
		{
			nearestPoint = i;
			nearestDist = dist;
		}
	}

	return nearestPoint;
}

/*
-------------------------
NPC_ReserveCombatPoint
-------------------------
*/

qboolean NPC_ReserveCombatPoint(const int combatPointID)
{
	//Make sure it's valid
	// -1 means "no combat point" and is passed in by many callers; valid IDs are 0..numCombatPoints-1
	if (combatPointID < 0 || combatPointID >= level.numCombatPoints)
		return qfalse;

	//Make sure it's not already occupied
	if (level.combatPoints[combatPointID].occupied)
		return qfalse;

	//Reserve it
	level.combatPoints[combatPointID].occupied = qtrue;

	return qtrue;
}

/*
-------------------------
NPC_FreeCombatPoint
-------------------------
*/

qboolean NPC_FreeCombatPoint(const int combatPointID, const qboolean failed)
{
	if (failed)
	{
		//remember that this one failed for us
		NPCInfo->lastFailedCombatPoint = combatPointID;
	}
	//Make sure it's valid
	// -1 means "no combat point" and is passed in by many callers; valid IDs are 0..numCombatPoints-1
	if (combatPointID < 0 || combatPointID >= level.numCombatPoints)
		return qfalse;

	//Make sure it's currently occupied
	if (level.combatPoints[combatPointID].occupied == qfalse)
		return qfalse;

	//Free it
	level.combatPoints[combatPointID].occupied = qfalse;

	return qtrue;
}

/*
-------------------------
NPC_SetCombatPoint
-------------------------
*/

qboolean NPC_SetCombatPoint(const int combatPointID)
{
	if (combatPointID == NPCInfo->combatPoint)
	{
		return qtrue;
	}

	//Free a combat point if we already have one
	if (NPCInfo->combatPoint != -1)
	{
		NPC_FreeCombatPoint(NPCInfo->combatPoint);
	}

	if (NPC_ReserveCombatPoint(combatPointID) == qfalse)
		return qfalse;

	NPCInfo->combatPoint = combatPointID;

	return qtrue;
}

extern qboolean CheckItemCanBePickedUpByNPC(const gentity_t* item, const gentity_t* pickerupper);

gentity_t* NPC_SearchForWeapons()
{
	gentity_t* bestFound = nullptr;
	float bestDist = Q3_INFINITE;
	for (int i = 0; i < globals.num_entities; i++)
	{
		if (!PInUse(i))
			continue;

		gentity_t* found = &g_entities[i];

		if (found->s.eType != ET_ITEM)
		{
			continue;
		}
		if (found->item->giType != IT_WEAPON)
		{
			continue;
		}
		if (found->s.eFlags & EF_NODRAW)
		{
			continue;
		}
		if (CheckItemCanBePickedUpByNPC(found, NPC))
		{
			if (gi.inPVS(found->currentOrigin, NPC->currentOrigin))
			{
				const float dist = DistanceSquared(found->currentOrigin, NPC->currentOrigin);
				if (dist < bestDist)
				{
					if (NAV::InSameRegion(NPC, found))
					{
						//can nav to it
						bestDist = dist;
						bestFound = found;
					}
				}
			}
		}
	}

	return bestFound;
}

static void NPC_SetPickUpGoal(gentity_t* found_weap)
{
	vec3_t org = { 0 };

	VectorCopy(found_weap->currentOrigin, org);
	org[2] += 24 - found_weap->mins[2] * -1; //adjust the origin so that I am on the ground
	NPC_SetMoveGoal(NPC, org, found_weap->maxs[0] * 0.75, qfalse, -1, found_weap);
	NPCInfo->tempGoal->waypoint = found_weap->waypoint;
	NPCInfo->tempBehavior = BS_DEFAULT;
	NPCInfo->squadState = SQUAD_TRANSITION;
}

extern void Q3_TaskIDComplete(gentity_t* ent, taskID_t taskType);
extern qboolean G_CanPickUpWeapons(const gentity_t* other);

void NPC_CheckGetNewWeapon()
{
	if (NPC->client
		&& !G_CanPickUpWeapons(NPC))
	{
		//this NPC can't pick up weapons...
		return;
	}
	if (NPC->s.weapon == WP_NONE || NPC->s.weapon == WP_MELEE && NPC->enemy)
	{
		//if running away because dropped weapon...
		if (NPCInfo->goalEntity
			&& NPCInfo->goalEntity == NPCInfo->tempGoal
			&& NPCInfo->goalEntity->enemy
			&& !NPCInfo->goalEntity->enemy->inuse)
		{
			//maybe was running at a weapon that was picked up
			NPC_ClearGoal();
			Q3_TaskIDComplete(NPC, TID_MOVE_NAV);
		}
		if (TIMER_Done(NPC, "panic") && NPCInfo->goalEntity == nullptr)
		{
			//need a weapon, any lying around?
			gentity_t* foundWeap = NPC_SearchForWeapons();
			if (foundWeap)
			{
				NPC_SetPickUpGoal(foundWeap);
			}
		}
	}
}

void NPC_AimAdjust(const int change)
{
	if (!TIMER_Exists(NPC, "aimDebounce"))
	{
		const int debounce = 500 + (3 - g_spskill->integer) * 100;
		TIMER_Set(NPC, "aimDebounce", Q_irand(debounce, debounce + 1000));
		//int debounce = 1000+(3-g_spskill->integer)*500;
		//TIMER_Set( NPC, "aimDebounce", Q_irand( debounce, debounce+2000 ) );
		return;
	}
	if (TIMER_Done(NPC, "aimDebounce"))
	{
		NPCInfo->currentAim += change;
		if (NPCInfo->currentAim > NPCInfo->stats.aim)
		{
			//can never be better than max aim
			NPCInfo->currentAim = NPCInfo->stats.aim;
		}
		else if (NPCInfo->currentAim < -30)
		{
			//can never be worse than this
			NPCInfo->currentAim = -30;
		}

		//Com_Printf( "%s new aim = %d\n", NPC->NPC_type, NPCInfo->currentAim );

		const int debounce = 500 + (3 - g_spskill->integer) * 100;
		TIMER_Set(NPC, "aimDebounce", Q_irand(debounce, debounce + 1000));
		//int debounce = 1000+(3-g_spskill->integer)*500;
		//TIMER_Set( NPC, "aimDebounce", Q_irand( debounce, debounce+2000 ) );
	}
}

void G_AimSet(const gentity_t* self, const int aim)
{
	if (self->NPC)
	{
		self->NPC->currentAim = aim;
		//Com_Printf( "%s new aim = %d\n", self->NPC_type, self->NPC->currentAim );

		const int debounce = 500 + (3 - g_spskill->integer) * 100;
		TIMER_Set(self, "aimDebounce", Q_irand(debounce, debounce + 1000));
		//	int debounce = 1000+(3-g_spskill->integer)*500;
		//	TIMER_Set( self, "aimDebounce", Q_irand( debounce,debounce+2000 ) );
	}
}

#else // MP game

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

//NPC_combat.cpp
#include "game/b_local.h"
#include "game/g_nav.h"
#include "game/bg_public.h"
#include "game/g_public.h"

extern void G_AddVoiceEvent(const gentity_t* self, int event, int speak_debounce_time);
extern void G_SetEnemy(gentity_t* self, gentity_t* enemy);
extern qboolean NPC_CheckLookTarget(const gentity_t* self);
extern void NPC_ClearLookTarget(const gentity_t* self);
extern void NPC_Jedi_RateNewEnemy(const gentity_t* self, const gentity_t* enemy);
extern int NAV_FindClosestWaypointForPoint2(vec3_t point);
extern int NAV_GetNearestNode(gentity_t* self, int lastNode);
extern qboolean PM_DroidMelee(int npc_class);
extern qboolean PM_ReloadAnim(int anim);
void ChangeWeapon(const gentity_t* ent, int new_weapon);
qboolean G_ValidEnemy(const gentity_t* self, const gentity_t* enemy);

void G_ClearEnemy(gentity_t* self)
{
	NPC_CheckLookTarget(self);

	if (self->enemy)
	{
		//don't lose locked enemies
		// (self may be a player or a ship, no NPC: a player shot by an AI ship of the space maps, ai_fighter.c)
		if (self->NPC && G_ValidEnemy(self, self->enemy) && self->NPC->aiFlags2 & NPCAI2_LOCKEDENEMY)
		{
			return;
		}
		if (self->client && self->client->renderInfo.lookTarget == self->enemy->s.number)
		{
			NPC_ClearLookTarget(self);
		}

		if (self->NPC && self->enemy == self->NPC->goalEntity)
		{
			self->NPC->goalEntity = NULL;
		}
		//FIXME: set last enemy?
	}

	self->enemy = NULL;
}

/*
-------------------------
NPC_AngerAlert
-------------------------
*/
#define ANGER_ALERT_RADIUS        512
#define ANGER_ALERT_SOUND_RADIUS  256

// Alert nearby allies when this NPC becomes angry.
// Behaviour preserved; only safety and structure improved.
void G_AngerAlert(const gentity_t* self)
{
	// SAFETY FIX: self may be NULL in edge cases (bad spawns, scripts)
	if (self == NULL)
	{
		return;
	}

	// NPC pointer may also be NULL
	if (self->NPC && (self->NPC->scriptFlags & SCF_NO_GROUPS))
	{
		// I'm not a team playa...
		return;
	}

	// Check interrogation timer
	if (TIMER_Done(self, "interrogating") == qfalse)
	{
		// I'm interrogating, don't wake everyone else up yet...
		return;
	}

	// Alert nearby allies
	G_AlertTeam(self, self->enemy, ANGER_ALERT_RADIUS, ANGER_ALERT_SOUND_RADIUS);
}

/*
-------------------------
G_TeamEnemy
-------------------------
*/

// Determine if any teammate of 'self' currently has an enemy that is not on our team.
// Behaviour preserved; only safety and structure improved.
qboolean G_TeamEnemy(const gentity_t* self)
{
	// SAFETY FIX: self may be NULL in edge cases (bad spawns, scripts)
	if (self == NULL)
	{
		return qfalse;
	}

	// Must have a client and must not be NPCTEAM_FREE
	if (self->client == NULL || self->client->playerTeam == NPCTEAM_FREE)
	{
		return qfalse;
	}

	// NPC may be NULL
	if (self->NPC && (self->NPC->scriptFlags & SCF_NO_GROUPS))
	{
		// I'm not a team playa...
		return qfalse;
	}

	// Iterate through all entities
	for (int i = 1; i < level.num_entities; i++)
	{
		const gentity_t* ent = &g_entities[i];

		if (ent == self)
		{
			continue;
		}

		if (ent->health <= 0)
		{
			continue;
		}

		if (ent->client == NULL)
		{
			continue;
		}

		// Must be on the same team
		if (ent->client->playerTeam != self->client->playerTeam)
		{
			continue;
		}

		// If teammate has an enemy
		if (ent->enemy != NULL)
		{
			// Enemy must have a client and must NOT be on our team
			if (ent->enemy->client == NULL ||
				ent->enemy->client->playerTeam != self->client->playerTeam)
			{
				// Teammate is fighting someone not on our team
				return qtrue;
			}
		}
	}

	return qfalse;
}

extern qboolean G_IsForceProjection(const gentity_t* ent); // w_force.c
static qboolean G_CheckSaberAllyAttackDelay(const gentity_t* self, const gentity_t* enemy)
{
	//sets a delay for attacking non-saber attackers when we're a saber user
	//assisting our human ally.
	if (!self || !self->enemy)
	{
		return qfalse;
	}
	if (self->NPC
		&& self->client->leader
		&& self->client->leader->client
		&& self->client->leader->client->ps.clientNum < MAX_CLIENTS
		&& self->enemy
		&& self->enemy->s.weapon != WP_SABER
		&& self->s.weapon == WP_SABER)
	{
		//assisting the player and I'm using a saber and my enemy is not
		TIMER_Set(self, "allyJediDelay", -level.time);
		if (G_IsForceProjection(self))
		{
			return qtrue; // a Force Projection copy (w_force.c): it lives a few seconds and is there to fight at once
		}
		//use the distance to the enemy to determine how long to delay
		const float distance = Distance(enemy->r.currentOrigin, self->r.currentOrigin);
		if (distance < 256)
		{
			return qtrue;
		}
		int delay = 0;
		if (distance > 2048)
		{
			//the farther they are, the shorter the delay
			delay = 5000 - floor(distance); //(6-g_spskill->integer));
			if (delay < 500)
			{
				delay = 500;
			}
		}
		else
		{
			//the close they are, the shorter the delay
			delay = floor(distance * 4); //(6-g_spskill->integer));
			if (delay > 5000)
			{
				delay = 5000;
			}
		}
		TIMER_Set(self, "allyJediDelay", delay);

		return qtrue;
	}
	return qfalse;
}

static void G_AttackDelay(const gentity_t* self, const gentity_t* enemy)
{
	if (enemy && self->client && self->NPC)
	{
		//delay their attack based on how far away they're facing from enemy
		vec3_t fwd = { 0 }, dir = { 0 };

		VectorSubtract(self->client->renderInfo.eyePoint, enemy->r.currentOrigin, dir); //purposely backwards
		VectorNormalize(dir);
		AngleVectors(self->client->renderInfo.eyeAngles, fwd, NULL, NULL);
		//dir[2] = fwd[2] = 0;//ignore z diff?

		int attDelay = (4 - g_npcspskill.integer) * 500; //initial: from 1000ms delay on hard to 2000ms delay on easy
		if (self->client->playerTeam == NPCTEAM_PLAYER)
		{
			//invert
			attDelay = 2000 - attDelay;
		}
		attDelay += floor((DotProduct(fwd, dir) + 1.0f) * 2000.0f); //add up to 4000ms delay if they're facing away

		//FIXME: should distance matter, too?

		//Now modify the delay based on NPC_class, weapon, and team
		//NOTE: attDelay should be somewhere between 1000 to 6000 milliseconds
		switch (self->client->NPC_class)
		{
		case CLASS_IMPERIAL: //they give orders and hang back
			attDelay += Q_irand(500, 1500);
			break;
		case CLASS_STORMTROOPER: //stormtroopers shoot sooner
		case CLASS_STORMCOMMANDO: //stormtroopers shoot sooner
			if (self->NPC->rank >= RANK_LT)
			{
				//officers shoot even sooner
				attDelay -= Q_irand(500, 1500);
			}
			else
			{
				//normal stormtroopers don't have as fast reflexes as officers
				attDelay -= Q_irand(0, 1000);
			}
			break;
		case CLASS_CLONETROOPER: //stormtroopers shoot sooner
			if (self->NPC->rank >= RANK_LT)
			{
				//officers shoot even sooner
				attDelay -= Q_irand(500, 1500);
			}
			else
			{
				//normal stormtroopers don't have as fast reflexes as officers
				attDelay -= Q_irand(0, 1000);
			}
			break;
		case CLASS_SWAMPTROOPER: //shoot very quickly?  What about guys in water?
			attDelay -= Q_irand(1000, 2000);
			break;
		case CLASS_IMPWORKER: //they panic, don't fire right away
			attDelay += Q_irand(1000, 2500);
			break;
		case CLASS_TRANDOSHAN:
			attDelay -= Q_irand(500, 1500);
			break;
		case CLASS_JAN:
		case CLASS_SBD:
		case CLASS_DROIDEKA:
		case CLASS_LANDO:
		case CLASS_PRISONER:
		case CLASS_REBEL:
		case CLASS_WOOKIE:
			attDelay -= Q_irand(500, 1500);
			break;
		case CLASS_GALAKMECH:
		case CLASS_ATST:
			attDelay -= Q_irand(1000, 2000);
			break;
		case CLASS_REELO:
		case CLASS_UGNAUGHT:
		case CLASS_JAWA:
			return;
		case CLASS_MINEMONSTER:
		case CLASS_MURJJ:
			return;
		case CLASS_INTERROGATOR:
		case CLASS_PROBE:
		case CLASS_MARK1:
		case CLASS_MARK2:
		case CLASS_SENTRY:
			return;
		case CLASS_REMOTE:
		case CLASS_SEEKER:
			return;
			/*
				case CLASS_GRAN:
				case CLASS_RODIAN:
				case CLASS_WEEQUAY:
					break;
				case CLASS_JEDI:
				case CLASS_SHADOWTROOPER:
				case CLASS_TAVION:
				case CLASS_REBORN:
				case CLASS_LUKE:
				case CLASS_DESANN:
					break;
				*/
		default:
			break;
		}

		switch (self->s.weapon)
		{
		case WP_NONE:
		case WP_SABER:
			return;
		case WP_BRYAR_PISTOL:
			break;
		case WP_BLASTER:
		case WP_DROIDEKA:
			if (self->NPC->scriptFlags & SCF_ALT_FIRE)
			{
				//rapid-fire blasters
				attDelay += Q_irand(0, 500);
			}
			else
			{
				//regular blaster
				attDelay -= Q_irand(0, 500);
			}
			break;
		case WP_BOWCASTER:
			attDelay += Q_irand(0, 500);
			break;
		case WP_REPEATER:
			if (!(self->NPC->scriptFlags & SCF_ALT_FIRE))
			{
				//rapid-fire blasters
				attDelay += Q_irand(0, 500);
			}
			break;
		case WP_FLECHETTE:
			attDelay += Q_irand(500, 1500);
			break;
		case WP_ROCKET_LAUNCHER:
			attDelay += Q_irand(500, 1500);
			break;
		case WP_CONCUSSION:
			attDelay += Q_irand(500, 1500);
			break;
			//		case WP_BLASTER_PISTOL:	// apparently some enemy only version of the blaster
			//			attDelay -= Q_irand( 500, 1500 );
			//			break;
			//rwwFIXMEFIXME: Have this weapon for NPCs?
		case WP_DISRUPTOR: //sniper's don't delay?
			return;
		case WP_THERMAL: //grenade-throwing has a built-in delay
			return;
		case WP_MELEE: // Any ol' melee attack
			return;
		case WP_EMPLACED_GUN:
			return;
			// (DH 2026-11-03: SP NPC_combat.cpp G_AttackDelay for the weapons MP had no case for)
		case WP_NOGHRI_STICK:
			attDelay += Q_irand(0, 500);
			break;
		case WP_Z6_ROTARY_CANNON:
			if (self->NPC->scriptFlags & SCF_ALT_FIRE)
			{
				//rapid-fire blasters
				attDelay += Q_irand(0, 500);
			}
			else
			{
				//regular blaster
				attDelay -= Q_irand(0, 500);
			}
			break;
		case WP_TURRET: // turret guns
			return;
		default:;
			/*
					case WP_DEMP2:
						break;
					case WP_TRIP_MINE:
						break;
					case WP_DET_PACK:
						break;
					case WP_STUN_BATON:
						break;
					case WP_ATST_MAIN:
						break;
					case WP_ATST_SIDE:
						break;
					case WP_TIE_FIGHTER:
						break;
					case WP_RAPID_FIRE_CONC:
						break;
					*/
		}

		if (self->client->playerTeam == NPCTEAM_PLAYER)
		{
			//clamp it
			if (attDelay > 2000)
			{
				attDelay = 2000;
			}
		}

		//don't shoot right away
		if (attDelay > 4000 + (2 - g_npcspskill.integer) * 3000)
		{
			attDelay = 4000 + (2 - g_npcspskill.integer) * 3000;
		}
		TIMER_Set(self, "attackDelay", attDelay); //Q_irand( 1500, 4500 ) );
		//don't move right away either
		if (attDelay > 4000)
		{
			attDelay = 4000 - Q_irand(500, 1500);
		}
		else
		{
			attDelay -= Q_irand(500, 1500);
		}

		TIMER_Set(self, "roamTime", attDelay); //was Q_irand( 1000, 3500 );
	}
}

static void G_ForceSaberOn(gentity_t* ent)
{
	if (ent->client->ps.saberInFlight)
	{
		//alright, can't turn it on now in any case, so forget it.
		return;
	}

	if (!ent->client->ps.saberHolstered)
	{
		//it's already on!
		return;
	}

	if (ent->client->ps.weapon != WP_SABER)
	{
		//This probably should never happen. But if it does we'll just return without complaining.
		return;
	}

	//Well then, turn it on.
	ent->client->ps.saberHolstered = 0;

	if (ent->client->saber[0].soundOn)
	{
		G_Sound(ent, CHAN_AUTO, ent->client->saber[0].soundOn);
	}
	if (ent->client->saber[1].soundOn)
	{
		G_Sound(ent, CHAN_AUTO, ent->client->saber[1].soundOn);
	}
}

/*
-------------------------
G_SetEnemy
-------------------------
*/
void G_AimSet(const gentity_t* self, int aim);
extern void Saboteur_Cloak(gentity_t* self);
extern gentity_t* G_CheckControlledTurretEnemy(const gentity_t* self, gentity_t* enemy, qboolean validate);
extern void G_SoundOnEnt(gentity_t* ent, soundChannel_t channel, const char* sound_path);

void G_SetEnemy(gentity_t* self, gentity_t* enemy)
{
	int event = 0;

	// Must be valid self
	if (self == NULL)
	{
		return;
	}

	// Must be valid enemy
	if (enemy == NULL)
	{
		return;
	}

	if (enemy->inuse == 0)
	{
		return;
	}

	enemy = G_CheckControlledTurretEnemy(self, enemy, qtrue);
	if (enemy == NULL)
	{
		return;
	}

	// Don't take the enemy if in notarget
	if (enemy->flags & FL_NOTARGET)
	{
		return;
	}

	if (self->NPC == NULL)
	{
		self->enemy = enemy;
		return;
	}

	if (self->NPC->confusionTime > level.time)
	{
		// can't pick up enemies if confused
		return;
	}

	if (self->client && enemy->client)
	{
		if (enemy->client->playerTeam == self->client->playerTeam)
		{
			// Probably a damn script!
			if (self->NPC->charmedTime > level.time)
			{
				return;
			}

			// Fix TEAM_ENEMY NPCs trying to target the player who is on their team
			if (self->client->playerTeam != NPCTEAM_FREE && self->client->playerTeam != NPCTEAM_SOLO)
			{
				return;
			}
		}
	}

	if (self->client && self->client->ps.weapon == WP_SABER)
	{
		// when get new enemy, set a base aggression based on what that enemy is using, how far they are, etc.
		NPC_Jedi_RateNewEnemy(self, enemy);
	}

	// NOTE: this is not necessarily true!
	// self->NPC->enemyLastSeenTime = level.time;

	if (self->enemy == NULL)
	{
		// TEMP HACK: turn on our saber
		if (self->health > 0)
		{
			G_ForceSaberOn(self);
		}

		// FIXME: Have to do this to prevent alert cascading
		G_ClearEnemy(self);
		self->enemy = enemy;

		if (self->client && self->client->NPC_class == CLASS_SABOTEUR)
		{
			// saboteurs cloak before initially attacking.
			Saboteur_Cloak(NPCS.NPC); // Cloak
			TIMER_Set(self, "decloakwait", 3000); // Wait 3 sec before decloak and attack
		}

		// Special case- if player is being hunted by his own people, set their enemy team correctly
		if (self->client &&
			self->client->playerTeam == NPCTEAM_PLAYER &&
			enemy->s.number < MAX_CLIENTS &&
			enemy->client &&
			enemy->client->playerTeam == NPCTEAM_PLAYER)
		{
			// make the player "evil" so that everyone goes after him
			enemy->client->enemyTeam = (npcteam_t)(team_t)TEAM_FREE;
			enemy->client->playerTeam = (npcteam_t)(team_t)TEAM_FREE;
		}

		// If have an anger script, run that instead of yelling
		if (G_ActivateBehavior(self, BSET_ANGER))
		{
		}
		else if (self->client
			&& self->client->NPC_class == CLASS_KYLE
			&& self->client->leader
			&& self->client->leader->client->ps.clientNum < MAX_CLIENTS
			&& !TIMER_Done(self, "kyleAngerSoundDebounce"))
		{
			// Kyle ally NPC doesn't yell if you have an enemy more than once every five seconds
		}
		else if (self->client && enemy->client && self->client->playerTeam != enemy->client->playerTeam)
		{
			// Basically, you're first one to notice enemies
			if (self->client->pushEffectTime < level.time) // not currently being pushed
			{
				// say something if we're not getting pushed.
				if (!G_TeamEnemy(self) && self->client->NPC_class != CLASS_BOBAFETT)
				{
					// team did not have an enemy previously and we're not Boba Fett
					if (self->NPC
						&& self->client->playerTeam == NPCTEAM_PLAYER
						&& enemy->s.number < MAX_CLIENTS
						&& Q_stricmp("Jedi2", self->NPC_type) == 0)
					{
						// jedi2 use different sounds
						switch (Q_irand(0, 2))
						{
						case 0:
							G_SoundOnEnt(self, CHAN_VOICE, "sound/chars/jedi2/28je2008.wav");
							break;
						case 1:
							G_SoundOnEnt(self, CHAN_VOICE, "sound/chars/jedi2/28je2009.wav");
							break;
						case 2:
							G_SoundOnEnt(self, CHAN_VOICE, "sound/chars/jedi2/28je2012.wav");
							break;
						default:;
						}
						self->NPC->blockedSpeechDebounceTime = level.time + 2000;
					}
					else
					{
						if (Q_irand(0, 1))
						{
							// hell, we're loading them, might as well use them!
							event = Q_irand(EV_CHASE1, EV_CHASE3);
						}
						else
						{
							event = Q_irand(EV_ANGER1, EV_ANGER3);
						}
					}
				}
			}

			if (event)
			{
				// yell
				if (self->client
					&& self->client->NPC_class == CLASS_KYLE
					&& self->client->leader
					&& self->client->leader->client->ps.clientNum < MAX_CLIENTS)
				{
					// don't yell that you have an enemy more than once every 4-8 seconds
					TIMER_Set(self, "kyleAngerSoundDebounce", Q_irand(4000, 8000));
				}
				G_AddVoiceEvent(self, event, 2000);
			}
		}

		if (self->s.weapon == WP_BLASTER ||
			self->s.weapon == WP_REPEATER ||
			self->s.weapon == WP_THERMAL ||
			self->s.weapon == WP_BOWCASTER)
		{
			// When first get mad, aim is bad
			if (self->client && self->NPC)
			{
				if (self->client->playerTeam == NPCTEAM_PLAYER)
				{
					G_AimSet(self, Q_irand(self->NPC->stats.aim - 5 * G_DynSkill(g_npcspskill.integer),
						self->NPC->stats.aim - G_DynSkill(g_npcspskill.integer)));
				}
				else
				{
					int minErr = 3;
					int maxErr = 12;

					if (self->client->NPC_class == CLASS_IMPWORKER)
					{
						minErr = 15;
						maxErr = 30;
					}
					else if (self->client->NPC_class == CLASS_STORMTROOPER && self->NPC && self->NPC->rank <=
						RANK_CREWMAN)
					{
						minErr = 5;
						maxErr = 15;
					}
					else if (self->client->NPC_class == CLASS_CLONETROOPER && self->NPC && self->NPC->rank <=
						RANK_CREWMAN)
					{
						minErr = 5;
						maxErr = 15;
					}
					else if (self->client->NPC_class == CLASS_STORMCOMMANDO && self->NPC && self->NPC->rank <=
						RANK_CREWMAN)
					{
						minErr = 5;
						maxErr = 15;
					}
					else if (self->client->NPC_class == CLASS_SBD && self->NPC && self->NPC->rank <= RANK_CREWMAN)
					{
						minErr = 5;
						maxErr = 15;
					}

					G_AimSet(self, Q_irand(self->NPC->stats.aim - maxErr * (3 - G_DynSkill(g_npcspskill.integer)),
						self->NPC->stats.aim - minErr * (3 - G_DynSkill(g_npcspskill.integer))));
				}
			}
		}

		// Alert anyone else in the area
		if (self->NPC &&
			Q_stricmp("STCommander", self->NPC_type) != 0 &&
			Q_stricmp("ImpCommander", self->NPC_type) != 0)
		{
			// special enemies exception
			if (self->client &&
				self->client->ps.fd.forceGripBeingGripped < level.time)
			{
				// gripped people can't call for help
				G_AngerAlert(self);
			}
		}

		if (!G_CheckSaberAllyAttackDelay(self, enemy))
		{
			// not a saber ally holding back
			// Stormtroopers don't fire right away!
			G_AttackDelay(self, enemy);
		}

		// FIXME: this is a disgusting hack that is supposed to make the Imperials start with their weapon holstered- need a better way
		if (self->client &&
			self->client->ps.weapon == WP_NONE &&
			!Q_strncmp(self->NPC_type, "imp", 3) &&
			!(self->NPC->scriptFlags & SCF_FORCED_MARCH))
		{
			if (BG_HasWeapon(self->client->ps.stats, WP_BLASTER))
			{
				ChangeWeapon(self, WP_BLASTER);
				self->client->ps.weapon = WP_BLASTER;
				self->client->ps.weaponstate = WEAPON_READY;
			}
			else if (BG_HasWeapon(self->client->ps.stats, WP_BRYAR_PISTOL))
			{
				ChangeWeapon(self, WP_BRYAR_PISTOL);
				self->client->ps.weapon = WP_BRYAR_PISTOL;
				self->client->ps.weaponstate = WEAPON_READY;
			}
		}
		return;
	}

	// Otherwise, just picking up another enemy

	if (event)
	{
		G_AddVoiceEvent(self, event, 2000);
	}

	// Take the enemy
	G_ClearEnemy(self);
	self->enemy = enemy;
}

extern void npc_check_speak(gentity_t* speaker_npc); // NPC_AI_Stormtrooper.c (SP: idle combat chatter, g_Advancedaitalk)

void ChangeWeapon(const gentity_t* ent, int new_weapon)
{
	if (!ent || !ent->client || !ent->NPC)
	{
		return;
	}

	if (PM_ReloadAnim(ent->client->ps.torsoAnim))
	{
		return;
	}

	if (new_weapon < 0)
	{
		new_weapon = WP_NONE;
	}

	ent->client->ps.weapon = new_weapon;
	ent->client->pers.cmd.weapon = new_weapon;
	ent->NPC->shotTime = 0;
	ent->NPC->burstCount = 0;
	ent->NPC->attackHold = 0;
	ent->NPC->currentAmmo = ent->client->ps.ammo[weaponData[new_weapon].ammoIndex];

	switch (new_weapon)
	{
	case WP_BRYAR_PISTOL: //prifle
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		ent->NPC->burstSpacing = 1000; //attackdebounce
		break;

	case WP_BRYAR_OLD:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		if (g_npcspskill.integer == 0)
			ent->NPC->burstSpacing = 1000; //attack debounce
		else if (g_npcspskill.integer == 1)
			ent->NPC->burstSpacing = 750; //attack debounce
		else
			ent->NPC->burstSpacing = 500; //attack debounce
		break;

	case WP_SABER:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		ent->NPC->burstSpacing = 500; //attackdebounce
		break;

	case WP_DISRUPTOR:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		if (ent->NPC->scriptFlags & SCF_ALT_FIRE)
		{
			switch (g_npcspskill.integer)
			{
			case 0:
				ent->NPC->burstSpacing = 2500; //attackdebounce
				break;
			case 1:
				ent->NPC->burstSpacing = 2000; //attackdebounce
				break;
			case 2:
				ent->NPC->burstSpacing = 1500; //attackdebounce
				break;
			default:;
			}
		}
		else
		{
			ent->NPC->burstSpacing = 1000; //attackdebounce
		}
		break;

	case WP_BOWCASTER:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		if (g_npcspskill.integer == 0)
			ent->NPC->burstSpacing = 1000; //attack debounce
		else if (g_npcspskill.integer == 1)
			ent->NPC->burstSpacing = 750; //attack debounce
		else
			ent->NPC->burstSpacing = 500; //attack debounce
		break;

	case WP_REPEATER:
		if (ent->NPC->scriptFlags & SCF_ALT_FIRE)
		{
			ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
			ent->NPC->burstSpacing = 2000; //attackdebounce
		}
		else
		{
			ent->NPC->aiFlags |= NPCAI_BURST_WEAPON;
			ent->NPC->burstMin = 3;
			ent->NPC->burstMean = 6;
			ent->NPC->burstMax = 10;
			if (g_npcspskill.integer == 0)
				ent->NPC->burstSpacing = 1500; //attack debounce
			else if (g_npcspskill.integer == 1)
				ent->NPC->burstSpacing = 1000; //attack debounce
			else
				ent->NPC->burstSpacing = 500; //attack debounce
		}
		break;

	case WP_DEMP2:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		ent->NPC->burstSpacing = 1000; //attackdebounce
		break;

	case WP_FLECHETTE:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		if (ent->NPC->scriptFlags & SCF_ALT_FIRE)
		{
			ent->NPC->burstSpacing = 2000; //attackdebounce
		}
		else
		{
			ent->NPC->burstSpacing = 1000; //attackdebounce
		}
		break;

	case WP_ROCKET_LAUNCHER:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		//	ent->NPC->burstSpacing = 2500;//attackdebounce
		if (g_npcspskill.integer == 0)
			ent->NPC->burstSpacing = 2500; //attack debounce
		else if (g_npcspskill.integer == 1)
			ent->NPC->burstSpacing = 2000; //attack debounce
		else
			ent->NPC->burstSpacing = 1500; //attack debounce
		break;
	case WP_CONCUSSION:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		if (ent->NPC->scriptFlags & SCF_ALT_FIRE)
		{
			//beam
			ent->NPC->burstSpacing = 1200; //attackdebounce
		}
		else
		{
			//rocket
			if (g_npcspskill.integer == 0)
				ent->NPC->burstSpacing = 2300; //attack debounce
			else if (g_npcspskill.integer == 1)
				ent->NPC->burstSpacing = 1800; //attack debounce
			else
				ent->NPC->burstSpacing = 1200; //attack debounce
		}
		break;

	case WP_THERMAL:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		//	ent->NPC->burstSpacing = 3000;//attackdebounce
		if (g_npcspskill.integer == 0)
			ent->NPC->burstSpacing = 4500; //attack debounce
		else if (g_npcspskill.integer == 1)
			ent->NPC->burstSpacing = 3000; //attack debounce
		else
			ent->NPC->burstSpacing = 2000; //attack debounce
		break;

		/*
		case WP_SABER:
			ent->NPC->aiFlags |= NPCAI_BURST_WEAPON;
			ent->NPC->burstMin = 5;//0.5 sec
			ent->NPC->burstMean = 10;//1 second
			ent->NPC->burstMax = 20;//3 seconds
			ent->NPC->burstSpacing = 2000;//2 seconds
			ent->NPC->attackHold = 1000;//Hold attack button for a 1-second burst
			break;
		*/

	case WP_BLASTER:
	case WP_DROIDEKA:
		if (ent->NPC->scriptFlags & SCF_ALT_FIRE)
		{
			ent->NPC->aiFlags |= NPCAI_BURST_WEAPON;
			ent->NPC->burstMin = 3;
			ent->NPC->burstMean = 3;
			ent->NPC->burstMax = 3;
			if (g_npcspskill.integer == 0)
				ent->NPC->burstSpacing = 1500; //attack debounce
			else if (g_npcspskill.integer == 1)
				ent->NPC->burstSpacing = 1000; //attack debounce
			else
				ent->NPC->burstSpacing = 500; //attack debounce
		}
		else
		{
			ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
			if (g_npcspskill.integer == 0)
				ent->NPC->burstSpacing = 1000; //attack debounce
			else if (g_npcspskill.integer == 1)
				ent->NPC->burstSpacing = 750; //attack debounce
			else
				ent->NPC->burstSpacing = 500; //attack debounce
			//	ent->NPC->burstSpacing = 1000;//attackdebounce
		}
		break;

	case WP_MELEE:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		ent->NPC->burstSpacing = 1000; //attackdebounce
		break;

		/*
		case WP_ATST_MAIN:
		case WP_ATST_SIDE:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		//	ent->NPC->burstSpacing = 1000;//attackdebounce
			if ( g_npcspskill.integer == 0 )
				ent->NPC->burstSpacing = 1000;//attack debounce
			else if ( g_npcspskill.integer == 1 )
				ent->NPC->burstSpacing = 750;//attack debounce
			else
				ent->NPC->burstSpacing = 500;//attack debounce
		break;
		*/
		//rwwFIXMEFIXME: support for atst weaps

	case WP_EMPLACED_GUN:
		//FIXME: give some designer-control over this?
		if (ent->client && ent->client->NPC_class == CLASS_REELO)
		{
			ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
			ent->NPC->burstSpacing = 1000; //attack debounce
		}
		else
		{
			ent->NPC->aiFlags |= NPCAI_BURST_WEAPON;
			ent->NPC->burstMin = 2; // 3 shots, really
			ent->NPC->burstMean = 2;
			ent->NPC->burstMax = 2;

			if (ent->parent)
				// if we have an owner, it should be the chair at this point...so query the chair for its shot debounce times, etc.
			{
				if (g_npcspskill.integer == 0)
				{
					ent->NPC->burstSpacing = ent->parent->wait + 400; //attack debounce
					ent->NPC->burstMin = ent->NPC->burstMax = 1; // two shots
				}
				else if (g_npcspskill.integer == 1)
				{
					ent->NPC->burstSpacing = ent->parent->wait + 200; //attack debounce
				}
				else
				{
					ent->NPC->burstSpacing = ent->parent->wait; //attack debounce
				}
			}
			else
			{
				if (g_npcspskill.integer == 0)
				{
					ent->NPC->burstSpacing = 1200; //attack debounce
					ent->NPC->burstMin = ent->NPC->burstMax = 1; // two shots
				}
				else if (g_npcspskill.integer == 1)
				{
					ent->NPC->burstSpacing = 1000; //attack debounce
				}
				else
				{
					ent->NPC->burstSpacing = 800; //attack debounce
				}
			}
		}
		break;

		// (DH 2026-11-03: SP NPC_combat.cpp ChangeWeapon for the weapons MP had no case for: their fire rate / bursts)
	case WP_TUSKEN_RIFLE:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		if (ent->NPC->scriptFlags & SCF_ALT_FIRE)
		{
			switch (g_npcspskill.integer)
			{
			case 0:
				ent->NPC->burstSpacing = 2500; //attackdebounce
				break;
			case 1:
				ent->NPC->burstSpacing = 2000; //attackdebounce
				break;
			default:
				ent->NPC->burstSpacing = 1750; //attackdebounce
				break;
			}
		}
		else
		{
			ent->NPC->burstSpacing = 2000; //attackdebounce
		}
		break;

	case WP_TUSKEN_STAFF:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		ent->NPC->burstSpacing = 2500; //attackdebounce
		break;

	case WP_NOGHRI_STICK:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		if (g_npcspskill.integer == 0)
			ent->NPC->burstSpacing = 2250; //attack debounce
		else if (g_npcspskill.integer == 1)
			ent->NPC->burstSpacing = 1500; //attack debounce
		else
			ent->NPC->burstSpacing = 1000; //attack debounce
		break;

	case WP_Z6_ROTARY_CANNON:
		ent->NPC->aiFlags |= NPCAI_BURST_WEAPON;
		ent->NPC->burstMin = 6;
		ent->NPC->burstMean = 12;
		ent->NPC->burstMax = 18;
		if (g_npcspskill.integer == 0)
			ent->NPC->burstSpacing = 3000; //attack debounce
		else if (g_npcspskill.integer == 1)
			ent->NPC->burstSpacing = 2750; //attack debounce
		else
			ent->NPC->burstSpacing = 2500; //attack debounce
		break;

	default:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		break;
	}
}

void NPC_ChangeWeapon(const int new_weapon)
{
	if (new_weapon != NPCS.NPC->client->ps.weapon)
	{
		G_AddEvent(NPCS.NPC, EV_GENERAL_SOUND, G_SoundIndex("sound/weapons/change.wav"));
	}
	ChangeWeapon(NPCS.NPC, new_weapon);
}

/*
void NPC_ApplyWeaponFireDelay(void)
How long, if at all, in msec the actual fire should delay from the time the attack was started
*/
void NPC_ApplyWeaponFireDelay(void)
{
	if (NPCS.NPC->attackDebounceTime > level.time)
	{
		//Just fired, if attacking again, must be a burst fire, so don't add delay
		return;
	}

	switch (NPCS.client->ps.weapon)
	{
		/*
	case WP_BOT_LASER:
		NPCInfo->burstCount = 0;
		client->ps.weaponTime = 500;
		break;
		*/ //rwwFIXMEFIXME: support for this

	case WP_THERMAL:
		if (NPCS.client->ps.clientNum)
		{
			NPCS.client->ps.weaponTime = 700;
		}
		break;
	case WP_MELEE:
		NPCS.client->ps.weaponTime = 300;
		break;

	default:
		NPCS.client->ps.weaponTime = 0;
		break;
	}
}

/*
-------------------------
ShootThink
-------------------------
*/
void ShootThink(void)
{
	int delay = 0;

	NPCS.ucmd.buttons |= BUTTON_ATTACK;

	NPCS.NPCInfo->currentAmmo = NPCS.client->ps.ammo[weaponData[NPCS.client->ps.weapon].ammoIndex];
	// checkme

	NPC_ApplyWeaponFireDelay();

	if (NPCS.NPCInfo->aiFlags & NPCAI_BURST_WEAPON)
	{
		if (!NPCS.NPCInfo->burstCount)
		{
			NPCS.NPCInfo->burstCount = Q_irand(NPCS.NPCInfo->burstMin, NPCS.NPCInfo->burstMax);
			delay = 0;
		}
		else
		{
			NPCS.NPCInfo->burstCount--;
			if (NPCS.NPCInfo->burstCount == 0)
			{
				delay = NPCS.NPCInfo->burstSpacing + Q_irand(-150, 150);
			}
			else
			{
				delay = 0;
			}
		}

		if (!delay)
		{
			// HACK: dirty little emplaced bits, but is done because it would otherwise require some sort of new variable...
			if (NPCS.client->ps.weapon == WP_EMPLACED_GUN)
			{
				if (NPCS.NPC->parent) // try and get the debounce values from the chair if we can
				{
					if (g_npcspskill.integer == 0)
					{
						delay = NPCS.NPC->parent->random + 150;
					}
					else if (g_npcspskill.integer == 1)
					{
						delay = NPCS.NPC->parent->random + 100;
					}
					else
					{
						delay = NPCS.NPC->parent->random;
					}
				}
				else
				{
					if (g_npcspskill.integer == 0)
					{
						delay = 350;
					}
					else if (g_npcspskill.integer == 1)
					{
						delay = 300;
					}
					else
					{
						delay = 200;
					}
				}
			}
		}
	}
	else
	{
		delay = NPCS.NPCInfo->burstSpacing + Q_irand(-150, 150);
	}

	NPCS.NPCInfo->shotTime = level.time + delay;
	NPCS.NPC->attackDebounceTime = level.time + NPC_AttackDebounceForWeapon();
}

// Handle NPC weapon logic and firing conditions.
// Behaviour preserved; only safety and structure improved.
void WeaponThink(void)
{
	// SAFETY FIX: NPC and client must exist
	if (NPCS.NPC == NULL || NPCS.NPC->client == NULL || NPCS.client == NULL)
	{
		return;
	}

	// Clear attack button (SP: not for a saber NPC, the saber AI keeps it pressed)
	if (NPCS.client->ps.weapon != WP_SABER)
	{
		NPCS.ucmd.buttons &= ~BUTTON_ATTACK;
	}

	// Cannot fire while raising, dropping or reloading the weapon (SP: WEAPON_RELOADING; MP's reload is an anim)
	if (NPCS.client->ps.weaponstate == WEAPON_RAISING ||
		NPCS.client->ps.weaponstate == WEAPON_DROPPING ||
		PM_ReloadAnim(NPCS.client->ps.torsoAnim))
	{
		NPCS.ucmd.weapon = NPCS.client->ps.weapon;
		return;
	}

	// Cannot fire while cloaked
	if (NPCS.NPC->client->ps.powerups[PW_CLOAKED] != 0)
	{
		return;
	}

	// Assassin droid shield prevents firing (SP)
	if (NPCS.NPC->flags & FL_SHIELDED && NPCS.NPC->client->NPC_class == CLASS_ASSASSIN_DROID)
	{
		return;
	}

	// No weapon equipped
	if (NPCS.client->ps.weapon == WP_NONE)
	{
		return;
	}

	// Only fire when weapon is ready/firing/idle
	if (NPCS.client->ps.weaponstate != WEAPON_READY &&
		NPCS.client->ps.weaponstate != WEAPON_FIRING &&
		NPCS.client->ps.weaponstate != WEAPON_IDLE)
	{
		return;
	}

	// Fire rate timing
	if (level.time < NPCS.NPCInfo->shotTime)
	{
		return;
	}

	// Ammo check (behaviour preserved: NPCs never run out)
	const int ammoIndex = weaponData[NPCS.client->ps.weapon].ammoIndex;
	const int energyPerShot = weaponData[NPCS.client->ps.weapon].energyPerShot;
	const int altEnergyPerShot = weaponData[NPCS.client->ps.weapon].altEnergyPerShot;

	if (NPCS.NPC->client->ps.ammo[ammoIndex] < energyPerShot)
	{
		Add_Ammo(NPCS.NPC, NPCS.client->ps.weapon, energyPerShot * 10);
	}
	else if (NPCS.NPC->client->ps.ammo[ammoIndex] < altEnergyPerShot)
	{
		Add_Ammo(NPCS.NPC, NPCS.client->ps.weapon, altEnergyPerShot * 5);
	}

	// Set weapon for firing
	NPCS.ucmd.weapon = NPCS.client->ps.weapon;

	// Execute firing logic
	ShootThink();
}

/*
HaveWeapon
*/

qboolean HaveWeapon(const int weapon)
{
	return BG_HasWeapon(NPCS.client->ps.stats, weapon);
}

int NPC_HaveBetterWeapon(const int weapon)
{
	if (weapon != WP_NONE && weapon != WP_MELEE && weapon != WP_STUN_BATON)
		return 0;

	for (int i = WP_SABER; i < WP_NUM_WEAPONS; i++)
	{
		if (HaveWeapon(i))
		{
			if (weapon == WP_NONE)
				return 2;
			return 1;
		}
	}

	return 0;
}

qboolean EntIsGlass(const gentity_t* check)
{
	if (check->classname
		&& (!Q_stricmp("func_breakable", check->classname) || !
			Q_stricmp("func_glass", check->classname))
		&& check->count == 1 && check->health <= 100)
	{
		return qtrue;
	}

	return qfalse;
}

qboolean ShotThroughGlass(trace_t* tr, const gentity_t* target, vec3_t spot, const int mask)
{
	const gentity_t* hit = &g_entities[tr->entityNum];
	if (hit != target && EntIsGlass(hit))
	{
		//ok to shoot through breakable glass
		const int skip = hit->s.number;
		vec3_t muzzle = { 0 };

		VectorCopy(tr->endpos, muzzle);
		trap->Trace(tr, muzzle, NULL, NULL, spot, skip, mask, qfalse, 0, 0);
		return qtrue;
	}

	return qfalse;
}

/*
CanShoot
determine if NPC can directly target enemy

this function does not check teams, invulnerability, notarget, etc....

Added: If can't shoot center, try head, if not, see if it's close enough to try anyway.
*/
qboolean CanShoot(const gentity_t* ent, const gentity_t* shooter)
{
	trace_t tr = { 0 };
	vec3_t muzzle = { 0 };
	vec3_t spot = { 0 }, diff = { 0 };

	CalcEntitySpot(shooter, SPOT_WEAPON, muzzle);
	CalcEntitySpot(ent, SPOT_ORIGIN, spot);
	//FIXME preferred target locations for some weapons (feet for R/L)

	trap->Trace(&tr, muzzle, NULL, NULL, spot, shooter->s.number, MASK_SHOT, qfalse, 0, 0);
	const gentity_t* traceEnt = &g_entities[tr.entityNum];

	// point blank, baby!
	if (tr.startsolid && shooter->NPC && shooter->NPC->touchedByPlayer)
	{
		traceEnt = shooter->NPC->touchedByPlayer;
	}

	if (ShotThroughGlass(&tr, ent, spot, MASK_SHOT))
	{
		traceEnt = &g_entities[tr.entityNum];
	}

	// shot is dead on
	if (traceEnt == ent)
	{
		return qtrue;
	}
	//MCG - Begin
	//ok, can't hit them in center, try their head
	CalcEntitySpot(ent, SPOT_HEAD, spot);
	trap->Trace(&tr, muzzle, NULL, NULL, spot, shooter->s.number, MASK_SHOT, qfalse, 0, 0);
	traceEnt = &g_entities[tr.entityNum];
	if (traceEnt == ent)
	{
		return qtrue;
	}

	//Actually, we should just check to fire in dir we're facing and if it's close enough,
	//and we didn't hit someone on our own team, shoot
	VectorSubtract(spot, tr.endpos, diff);
	if (VectorLength(diff) < Q_flrand(0.0f, 1.0f) * 32)
	{
		return qtrue;
	}
	//MCG - End
	// shot would hit a non-client
	if (!traceEnt->client)
	{
		return qfalse;
	}

	// shot is blocked by another player

	// he's already dead, so go ahead
	if (traceEnt->health <= 0)
	{
		return qtrue;
	}

	// don't deliberately shoot a teammate
	if (traceEnt->client && traceEnt->client->playerTeam == shooter->client->playerTeam)
	{
		return qfalse;
	}

	// he's just in the wrong place, go ahead
	return qtrue;
}

/*
void NPC_CheckPossibleEnemy( gentity_t *other, visibility_t vis )

Added: hacks for scripted NPCs
*/
void NPC_CheckPossibleEnemy(gentity_t* other, const visibility_t vis)
{
	// is he is already our enemy?
	if (other == NPCS.NPC->enemy)
		return;

	if (other->flags & FL_NOTARGET)
		return;

	// we already have an enemy and this guy is in our FOV, see if this guy would be better
	if (NPCS.NPC->enemy && vis == VIS_FOV)
	{
		if (NPCS.NPCInfo->enemyLastSeenTime - level.time < 2000)
		{
			return;
		}
		if (NPCS.enemyVisibility == VIS_UNKNOWN)
		{
			NPCS.enemyVisibility = NPC_CheckVisibility(NPCS.NPC->enemy, CHECK_360 | CHECK_FOV);
		}
		if (NPCS.enemyVisibility == VIS_FOV)
		{
			return;
		}
	}

	if (!NPCS.NPC->enemy)
	{
		//only take an enemy if you don't have one yet
		G_SetEnemy(NPCS.NPC, other);
	}

	if (vis == VIS_FOV)
	{
		NPCS.NPCInfo->enemyLastSeenTime = level.time;
		VectorCopy(other->r.currentOrigin, NPCS.NPCInfo->enemyLastSeenLocation);
		NPCS.NPCInfo->enemyLastHeardTime = 0;
		VectorClear(NPCS.NPCInfo->enemyLastHeardLocation);
	}
	else
	{
		NPCS.NPCInfo->enemyLastSeenTime = 0;
		VectorClear(NPCS.NPCInfo->enemyLastSeenLocation);
		NPCS.NPCInfo->enemyLastHeardTime = level.time;
		VectorCopy(other->r.currentOrigin, NPCS.NPCInfo->enemyLastHeardLocation);
	}
}

//==========================================
//MCG Added functions:
//==========================================

/*
int NPC_AttackDebounceForWeapon (void)

DOES NOT control how fast you can fire
Only makes you keep your weapon up after you fire

*/
int NPC_AttackDebounceForWeapon(void)
{
	switch (NPCS.NPC->client->ps.weapon)
	{
	case WP_SABER:
	{
		if ((NPCS.NPC->client->NPC_class == CLASS_KYLE || NPCS.NPC->client->NPC_class == CLASS_YODA)
			&& NPCS.NPC->spawnflags & 1)
		{
			return Q_irand(1500, 5000);
		}
		return 0;
	}
	default:
		return NPCS.NPCInfo->burstSpacing;
	}
}

//FIXME: need a mindist for explosive weapons
float NPC_MaxDistSquaredForWeapon(void)
{
	if (NPCS.NPCInfo->stats.shootDistance > 0)
	{
		//overrides default weapon dist
		return NPCS.NPCInfo->stats.shootDistance * NPCS.NPCInfo->stats.shootDistance;
	}

	switch (NPCS.NPC->s.weapon)
	{
	case WP_BLASTER: //scav rifle
	case WP_DROIDEKA:
	case WP_NOGHRI_STICK:
	case WP_TUSKEN_RIFLE:
		return 1024 * 1024; //should be shorter?

	case WP_BRYAR_PISTOL: //prifle
		return 1024 * 1024;

		/*
		case WP_BLASTER_PISTOL://prifle
			return 1024 * 1024;
			break;
			*/

	case WP_DISRUPTOR: //disruptor
	{
		if (NPCS.NPCInfo->scriptFlags & SCF_ALT_FIRE)
		{
			return 4096 * 4096;
		}
		return 1024 * 1024;
	}
	/*
			case WP_SABER:
				return 1024 * 1024;
				break;
		*/
	case WP_SABER:
	{
		if (NPCS.NPC->client && NPCS.NPC->client->saber[0].blade[0].lengthMax)
		{
			//FIXME: account for whether enemy and I are heading towards each other!
			return (NPCS.NPC->client->saber[0].blade[0].lengthMax + NPCS.NPC->r.maxs[0] * 1.5) * (NPCS.NPC->
				client->
				saber[0].blade[0].lengthMax + NPCS.NPC->r.maxs[0] * 1.5);
		}
		return 48 * 48;
	}

	case WP_TUSKEN_STAFF:
		return 80 * 80; // a swing reaches 78

	default:
		return 1024 * 1024; //was 0
	}
}

extern qboolean G_IsForceProjection(const gentity_t* ent); // w_force.c

//This replaces ValidEnemy.
qboolean G_ValidEnemy(const gentity_t* self, const gentity_t* enemy)
{
	//Must be a valid pointer
	if (enemy == NULL)
		return qfalse;

	//Must not be me
	if (enemy == self)
		return qfalse;

	//Must not be deleted
	if (enemy->inuse == qfalse)
		return qfalse;

	//Must be alive
	if (enemy->health <= 0)
		return qfalse;

	//In case they're in notarget mode
	if (enemy->flags & FL_NOTARGET)
		return qfalse;

	//Must be an NPC
	if (enemy->client == NULL)
	{
		if (enemy->s.eType != ET_NPC)
		{
			//still potentially valid
			if (enemy->alliedTeam == self->client->playerTeam)
			{
				return qfalse;
			}
			return qtrue;
		}
		return qfalse;
	}
	if (enemy->client && enemy->client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		//don't go after spectators
		return qfalse;
	}
	if (enemy->client && self->client->leader == enemy)
	{
		return qfalse;
	}
	if (enemy->client && self->client->leader && self->client->leader->client && enemy->s.number < MAX_CLIENTS
		&& level.gametype >= GT_TEAM && G_IsForceProjection(self) && OnSameTeam(self->client->leader, enemy))
	{
		return qfalse; // a Force Projection copy (w_force.c) leaves its caster's team mates alone
	}

	if (enemy->client->playerTeam == NPCTEAM_FREE && enemy->s.number < MAX_CLIENTS)
	{
		//An evil player, everyone attacks him
		return qtrue;
	}

	if (self->client->playerTeam == NPCTEAM_SOLO || enemy->client->playerTeam == NPCTEAM_SOLO)
	{
		//	A new team which will attack anyone and everyone.
		return qtrue;
	}

	//Can't be on the same team
	if (enemy->client->playerTeam == self->client->playerTeam)
	{
		return qfalse;
	}

	if (enemy->client->playerTeam == self->client->enemyTeam //simplest case: they're on my enemy team
		|| self->client->enemyTeam == NPCTEAM_FREE && enemy->client->NPC_class != self->client->
		NPC_class
		//I get mad at anyone and this guy isn't the same class as me
		|| enemy->client->NPC_class == CLASS_WAMPA && enemy->enemy //a rampaging wampa
		|| enemy->client->NPC_class == CLASS_RANCOR && enemy->enemy //a rampaging rancor
		|| enemy->client->playerTeam == NPCTEAM_FREE && enemy->client->enemyTeam == NPCTEAM_FREE &&
		enemy->enemy
		&& enemy->enemy->client && (enemy->enemy->client->playerTeam == self->client->playerTeam
			|| enemy->enemy->client->playerTeam != NPCTEAM_ENEMY && self->client->playerTeam ==
			NPCTEAM_PLAYER))
	{
		return qtrue;
	}
	//all other cases = false?
	return qfalse;
}

/*
-------------------------
ValidEnemy
-------------------------
*/

qboolean NPC_ValidEnemy(const gentity_t* ent)
{
	return G_ValidEnemy(NPCS.NPC, ent);
}

qboolean ValidEnemy(const gentity_t* ent)
{
	return G_ValidEnemy(NPCS.NPC, ent);
}

qboolean NPC_EnemyTooFar(const gentity_t* enemy, float dist, const qboolean toShoot)
{
	if (!toShoot)
	{
		//Not trying to actually press fire button with this check
		if (NPCS.NPC->client->ps.weapon == WP_SABER)
		{
			//Just have to get to him
			return qfalse;
		}
	}

	if (!dist)
	{
		vec3_t vec = { 0 };
		VectorSubtract(NPCS.NPC->r.currentOrigin, enemy->r.currentOrigin, vec);
		dist = VectorLengthSquared(vec);
	}

	if (dist > NPC_MaxDistSquaredForWeapon())
		return qtrue;

	return qfalse;
}

/*
NPC_PickEnemy

Randomly picks a living enemy from the specified team and returns it

FIXME: For now, you MUST specify an enemy team

If you specify choose closest, it will find only the closest enemy

If you specify checkVis, it will return and enemy that is visible

If you specify findPlayersFirst, it will try to find players first

You can mix and match any of those options (example: find closest visible players first)

FIXME: this should go through the snapshot and find the closest enemy
*/
gentity_t* NPC_PickEnemy(const gentity_t* closestTo, const int enemyTeam, const qboolean checkVisIn,
	const qboolean findPlayersFirst,
	const qboolean findClosest)
{
	// only Force Sight 3 NPCs may pick an enemy they can't see (DH 2026-10-24)
	const qboolean checkVis = (checkVisIn || !NPC_SeesThroughWalls(NPCS.NPC)) ? qtrue : qfalse;

	int num_choices = 0;
	int choice[128] = { 0 }; //FIXME: need a different way to determine how many choices?
	gentity_t* newenemy = NULL;
	gentity_t* closestEnemy = NULL;
	vec3_t diff = { 0 };
	float relDist = 0.0f;
	float bestDist = 2048.0f;
	qboolean failed = qfalse;
	int visChecks = CHECK_360 | CHECK_FOV | CHECK_VISRANGE;
	int minVis = VIS_FOV;

	if (enemyTeam == NPCTEAM_NEUTRAL)
	{
		return NULL;
	}

	if (NPCS.NPCInfo->behaviorState == BS_STAND_AND_SHOOT ||
		NPCS.NPCInfo->behaviorState == BS_HUNT_AND_KILL)
	{
		//Formations guys don't require inFov to pick up a target
		//These other behavior states are active battle states and should not
		//use FOV.  FOV checks are for enemies who are patrolling, guarding, etc.
		visChecks &= ~CHECK_FOV;
		minVis = VIS_360;
	}

	if (findPlayersFirst)
	{
		//try to find a player first
		for (int i = 0; i < MAX_CLIENTS; i++)
		{
			newenemy = &g_entities[i];
			//newenemy = &g_entities[0];
			if (newenemy->client && !(newenemy->flags & FL_NOTARGET) && !(newenemy->s.eFlags &
				EF_NODRAW))
			{
				//racc - this dude is valid and is targetable.
				if (newenemy->health > 0)
				{
					//enemy is alive.
					if (NPC_ValidEnemy(newenemy))
					{
						//FIXME:  check for range and FOV or vis?
						if (newenemy != NPCS.NPC->lastEnemy)
						{
							//Make sure we're not just going back and forth here
							if (trap->InPVS(newenemy->r.currentOrigin, NPCS.NPC->r.currentOrigin))
							{
								//racc - can possibly see this enemy.
								if (NPCS.NPCInfo->behaviorState == BS_INVESTIGATE || NPCS.NPCInfo->
									behaviorState
									== BS_PATROL)
								{
									//racc - specifically looking for enemies.
									if (!NPCS.NPC->enemy)
									{
										//racc - don't currently have an enemy.
										//racc - visibility checks.
										if (!InVisrange(newenemy))
										{
											failed = qtrue;
										}
										else if (NPC_CheckVisibility(
											newenemy, CHECK_360 | CHECK_FOV | CHECK_VISRANGE) !=
											VIS_FOV)
										{
											failed = qtrue;
										}
									}
								}

								if (!failed)
								{
									//racc - still good.
									VectorSubtract(closestTo->r.currentOrigin,
										newenemy->r.currentOrigin, diff);
									relDist = VectorLengthSquared(diff);
									if (newenemy->client->hiddenDist > 0)
									{
										//racc - enemy has a set distance at which they can be detected.
										if (relDist > newenemy->client->hiddenDist * newenemy->client->
											hiddenDist)
										{
											//racc - outside detection range.
											//out of hidden range
											if (VectorLengthSquared(newenemy->client->hiddenDir))
											{
												//They're only hidden from a certain direction, check
												VectorNormalize(diff);
												const float dot = DotProduct(
													newenemy->client->hiddenDir, diff);
												if (dot > 0.5)
												{
													//I'm not looking in the right dir toward them to see them
													failed = qtrue;
												}
												else
												{
													Debug_Printf(
														&d_npcai, DEBUG_LEVEL_INFO,
														"%s saw %s trying to hide - hiddenDir %s targetDir %s dot %f\n",
														NPCS.NPC->targetname, newenemy->targetname,
														vtos(newenemy->client->hiddenDir), vtos(diff),
														dot);
												}
											}
											else
											{
												failed = qtrue;
											}
										}
										else
										{
											Debug_Printf(&d_npcai, DEBUG_LEVEL_INFO,
												"%s saw %s trying to hide - hiddenDist %f\n",
												NPCS.NPC->targetname, newenemy->targetname,
												newenemy->client->hiddenDist);
										}
									}

									if (!failed)
									{
										if (findClosest)
										{
											//racc - if we're suppose to find the closest enemy.
											if (relDist < bestDist)
											{
												if (!NPC_EnemyTooFar(newenemy, relDist, qfalse))
												{
													if (checkVis)
													{
														if (NPC_CheckVisibility(newenemy, visChecks) ==
															minVis)
														{
															bestDist = relDist;
															closestEnemy = newenemy;
														}
													}
													else
													{
														bestDist = relDist;
														closestEnemy = newenemy;
													}
												}
											}
										}
										else if (!NPC_EnemyTooFar(newenemy, 0, qfalse))
										{
											if (checkVis)
											{
												if (NPC_CheckVisibility(
													newenemy,
													CHECK_360 | CHECK_FOV | CHECK_VISRANGE) ==
													VIS_FOV)
												{
													choice[num_choices++] = newenemy->s.number;
												}
											}
											else
											{
												choice[num_choices++] = newenemy->s.number;
											}
										}
									}
								}
							}
						}
					}
				}
			}
		}
	}

	if (findClosest && closestEnemy)
	{
		return closestEnemy;
	}

	if (num_choices)
	{
		return &g_entities[choice[rand() % num_choices]];
	}

	num_choices = 0;
	bestDist = 2048.0f;
	closestEnemy = NULL;

	for (int entNum = 0; entNum < level.num_entities; entNum++)
	{
		newenemy = &g_entities[entNum];

		if (newenemy->client && !(newenemy->flags & FL_NOTARGET) && !(newenemy->s.eFlags & EF_NODRAW))
		{
			if (newenemy->health > 0)
			{
				if (newenemy->client && NPC_ValidEnemy(newenemy)
					|| !newenemy->client && newenemy->alliedTeam == enemyTeam)
				{
					//FIXME:  check for range and FOV or vis?
					if (NPCS.NPC->client->playerTeam == NPCTEAM_PLAYER && enemyTeam == NPCTEAM_PLAYER)
					{
						//player allies turning on ourselves?  How?
						if (newenemy->s.number >= MAX_CLIENTS)
						{
							//only turn on the player, not other player allies
							continue;
						}
					}

					if (newenemy != NPCS.NPC->lastEnemy)
					{
						//Make sure we're not just going back and forth here
						if (!trap->InPVS(newenemy->r.currentOrigin, NPCS.NPC->r.currentOrigin))
						{
							continue;
						}

						if (!NPC_FollowerMayFight(newenemy))
						{
							continue; // he follows the player: too far off or not to be got at (2026-12-21)
						}

						if (NPCS.NPCInfo->behaviorState == BS_INVESTIGATE || NPCS.NPCInfo->behaviorState
							==
							BS_PATROL)
						{
							if (!NPCS.NPC->enemy)
							{
								if (!InVisrange(newenemy))
								{
									continue;
								}
								if (NPC_CheckVisibility(
									newenemy, CHECK_360 | CHECK_FOV | CHECK_VISRANGE) !=
									VIS_FOV)
								{
									continue;
								}
							}
						}

						VectorSubtract(closestTo->r.currentOrigin, newenemy->r.currentOrigin, diff);
						relDist = VectorLengthSquared(diff);
						if (newenemy->client && newenemy->client->hiddenDist > 0)
						{
							if (relDist > newenemy->client->hiddenDist * newenemy->client->hiddenDist)
							{
								//out of hidden range
								if (VectorLengthSquared(newenemy->client->hiddenDir))
								{
									//They're only hidden from a certain direction, check

									VectorNormalize(diff);
									const float dot = DotProduct(newenemy->client->hiddenDir, diff);
									if (dot > 0.5)
									{
										//I'm not looking in the right dir toward them to see them
										continue;
									}
									Debug_Printf(&d_npcai, DEBUG_LEVEL_INFO,
										"%s saw %s trying to hide - hiddenDir %s targetDir %s dot %f\n",
										NPCS.NPC->targetname, newenemy->targetname,
										vtos(newenemy->client->hiddenDir), vtos(diff), dot);
								}
								else
								{
									continue;
								}
							}
							else
							{
								Debug_Printf(&d_npcai, DEBUG_LEVEL_INFO,
									"%s saw %s trying to hide - hiddenDist %f\n",
									NPCS.NPC->targetname,
									newenemy->targetname, newenemy->client->hiddenDist);
							}
						}

						if (findClosest)
						{
							if (relDist < bestDist)
							{
								if (!NPC_EnemyTooFar(newenemy, relDist, qfalse))
								{
									if (checkVis)
									{
										if (NPC_CheckVisibility(newenemy, visChecks) == minVis)
										{
											bestDist = relDist;
											closestEnemy = newenemy;
										}
									}
									else
									{
										bestDist = relDist;
										closestEnemy = newenemy;
									}
								}
							}
						}
						else if (!NPC_EnemyTooFar(newenemy, 0, qfalse))
						{
							if (checkVis)
							{
								if (NPC_CheckVisibility(newenemy, CHECK_360 | CHECK_VISRANGE) >=
									VIS_360)
								{
									choice[num_choices++] = newenemy->s.number;
								}
							}
							else
							{
								choice[num_choices++] = newenemy->s.number;
							}
						}
					}
				}
			}
		}
	}

	if (findClosest)
	{
		//FIXME: you can pick up an enemy around a corner this way.
		NPCS.NPC->NPC->enemyLastSeenTime = level.time;
		return closestEnemy;
	}

	if (!num_choices)
	{
		return NULL;
	}

	return &g_entities[choice[rand() % num_choices]];
}

// Pick the closest ally within range, optionally requiring facing and movement.
// Behaviour preserved; only safety and structure improved.
gentity_t* NPC_PickAlly(const qboolean facingEachOther, const float range,
	const qboolean ignoreGroup, const qboolean movingOnly)
{
	// SAFETY FIX: NPC and NPC->client must exist
	if (NPCS.NPC == NULL || NPCS.NPC->client == NULL)
	{
		return NULL;
	}

	gentity_t* closestAlly = NULL;
	float bestDist = range;

	for (int entNum = 0; entNum < level.num_entities; entNum++)
	{
		gentity_t* ally = &g_entities[entNum];

		if (ally->client == NULL)
		{
			continue;
		}

		if (ally->health <= 0)
		{
			continue;
		}

		// Same team OR disguised as enemy team
		if (ally->client->playerTeam == NPCS.NPC->client->playerTeam ||
			NPCS.NPC->client->playerTeam == NPCTEAM_ENEMY)
		{
			vec3_t diff = { 0 };

			// Ignore group logic
			if (ignoreGroup == qtrue)
			{
				if (ally == NPCS.NPC->client->leader)
				{
					continue;
				}
				if (ally->client->leader && ally->client->leader == NPCS.NPC)
				{
					continue;
				}
			}

			// Must be in PVS
			if (!trap->InPVS(ally->r.currentOrigin, NPCS.NPC->r.currentOrigin))
			{
				continue;
			}

			// Movement requirement
			if (movingOnly == qtrue)
			{
				if (!DistanceSquared(ally->client->ps.velocity, NPCS.NPC->client->ps.velocity))
				{
					continue;
				}
			}

			// Distance check
			VectorSubtract(NPCS.NPC->r.currentOrigin, ally->r.currentOrigin, diff);
			const float relDist = VectorNormalize(diff);

			if (relDist < bestDist)
			{
				// Facing requirement
				if (facingEachOther == qtrue)
				{
					vec3_t vf = { 0 };

					// Ally facing NPC?
					AngleVectors(ally->client->ps.viewangles, vf, NULL, NULL);
					VectorNormalize(vf);
					float dot = DotProduct(diff, vf);

					if (dot < 0.5f)
					{
						continue;
					}

					// NPC facing ally?
					AngleVectors(NPCS.NPC->client->ps.viewangles, vf, NULL, NULL);
					VectorNormalize(vf);
					dot = DotProduct(diff, vf);

					if (dot > -0.5f)
					{
						continue;
					}
				}

				// Visibility check
				if (NPC_CheckVisibility(ally, CHECK_360 | CHECK_VISRANGE) >= VIS_360)
				{
					bestDist = relDist;
					closestAlly = ally;
				}
			}
		}
	}

	return closestAlly;
}

gentity_t* NPC_CheckEnemy(const qboolean find_new, const qboolean too_far_ok, const qboolean set_enemy)
{
	qboolean forcefindNew = qfalse;
	gentity_t* newEnemy = NULL;

	if (NPCS.NPC->enemy)
	{
		if (!NPCS.NPC->enemy->inuse)
			//|| NPC->enemy == NPC )//wtf?  NPCs should never get mad at themselves!
		{
			if (set_enemy)
			{
				G_ClearEnemy(NPCS.NPC);
			}
		}
	}

	if (NPCS.NPC->NPC->scriptFlags & SCF_IGNORE_ENEMIES)
	{
		//We're ignoring all enemies for now
		if (set_enemy)
		{
			G_ClearEnemy(NPCS.NPC);
		}
		return NULL;
	}

	// Kyle does not get new enemies if not close to his leader
	if (NPCS.NPC->client->NPC_class == CLASS_KYLE &&
		NPCS.NPC->client->leader &&
		Distance(NPCS.NPC->client->leader->r.currentOrigin, NPCS.NPC->r.currentOrigin) > 3000)
	{
		if (NPCS.NPC->enemy)
		{
			G_ClearEnemy(NPCS.NPC);
		}
		return NULL;
	}

	if (NPCS.NPC->NPC->aiFlags2 & NPCAI2_LOCKEDENEMY)
	{
		//keep this enemy until dead
		if (NPCS.NPC->enemy)
		{
			if (!NPCS.NPC->NPC
				&& NPCS.NPC->enemy->s.eType == ET_NPC
				|| NPCS.NPC->enemy->health > 0)
			{
				//Enemy never had health (a train or info_not_null, etc) or did and is now dead (NPCs, turrets, etc)
				return NULL;
			}
		}
		NPCS.NPC->NPC->aiFlags2 &= ~NPCAI2_LOCKEDENEMY;
	}

	if (NPCS.NPC->enemy)
	{
		if (NPC_EnemyTooFar(NPCS.NPC->enemy, 0, qfalse))
		{
			if (find_new)
			{
				//See if there is a close one and take it if so, else keep this one
				forcefindNew = qtrue;
			}
			else if (!too_far_ok) //FIXME: don't need this extra bool any more
			{
				if (set_enemy)
				{
					G_ClearEnemy(NPCS.NPC);
				}
			}
		}
		else if (!trap->InPVS(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin))
		{
			//FIXME: should this be a line-of site check?
			//FIXME: a lot of things check PVS AGAIN when deciding whether
			//or not to shoot, redundant!
			//Should we lose the enemy?
			//FIXME: if lose enemy, run lostenemyscript
			if (NPCS.NPC->enemy->client && NPCS.NPC->enemy->client->hiddenDist)
			{
				//He ducked into shadow while we weren't looking
				//Drop enemy and see if we should search for him
				NPC_LostEnemyDecideChase();
			}
			else
			{
				//If we're not chasing him, we need to lose him
				//NOTE: since we no longer have bStates, really, this logic doesn't work, so never give him up

				/*
				switch( NPCInfo->behaviorState )
				{
				case BS_HUNT_AND_KILL:
					//Okay to lose PVS, we're chasing them
					break;
				case BS_RUN_AND_SHOOT:
				//FIXME: only do this if !(NPCInfo->scriptFlags&SCF_CHASE_ENEMY)
					//If he's not our goalEntity, we're running somewhere else, so lose him
					if ( NPC->enemy != NPCInfo->goalEntity )
					{
						G_ClearEnemy( NPC );
					}
					break;
				default:
					//We're not chasing him, so lose him as an enemy
					G_ClearEnemy( NPC );
					break;
				}
				*/
			}
		}
	}

	if (NPCS.NPC->enemy)
	{
		if (NPCS.NPC->enemy->health <= 0 || NPCS.NPC->enemy->flags & FL_NOTARGET)
		{
			if (set_enemy)
			{
				G_ClearEnemy(NPCS.NPC);
			}
		}
	}

	const gentity_t* closestTo = NPCS.NPC;
	//FIXME: check your defendEnt, if you have one, see if their enemy is different
	//than yours, or, if they don't have one, pick the closest enemy to THEM?
	if (NPCS.NPCInfo->defendEnt)
	{
		//Trying to protect someone
		if (NPCS.NPCInfo->defendEnt->health > 0)
		{
			//Still alive, We presume we're close to them, navigation should handle this?
			if (NPCS.NPCInfo->defendEnt->enemy)
			{
				//They were shot or acquired an enemy
				if (NPCS.NPC->enemy != NPCS.NPCInfo->defendEnt->enemy)
				{
					//They have a different enemy, take it!
					newEnemy = NPCS.NPCInfo->defendEnt->enemy;
					if (set_enemy)
					{
						G_SetEnemy(NPCS.NPC, NPCS.NPCInfo->defendEnt->enemy);
					}
				}
			}
			else if (NPCS.NPC->enemy == NULL)
			{
				//We don't have an enemy, so find closest to defendEnt
				closestTo = NPCS.NPCInfo->defendEnt;
			}
		}
	}

	if (!NPCS.NPC->enemy || NPCS.NPC->enemy && NPCS.NPC->enemy->health <= 0 || forcefindNew)
	{
		//FIXME: NPCs that are moving after an enemy should ignore the can't hit enemy counter- that should only be for NPCs that are standing still
		//NOTE: cantHitEnemyCounter >= 100 means we couldn't hit enemy for a full
		//	10 seconds, so give up.  This means even if we're chasing him, we would
		//	try to find another enemy after 10 seconds (assuming the cantHitEnemyCounter
		//	is allowed to increment in a chasing b_state)
		qboolean foundenemy = qfalse;

		if (!find_new)
		{
			if (set_enemy)
			{
				NPCS.NPC->lastEnemy = NPCS.NPC->enemy;
				G_ClearEnemy(NPCS.NPC);
			}
			return NULL;
		}

		//If enemy dead or unshootable, look for others on out enemy's team
		if (NPCS.NPC->client->enemyTeam != NPCTEAM_NEUTRAL)
		{
			//NOTE:  this only checks vis if can't hit enemy for 10 tries, which I suppose
			//			means they need to find one that in more than just PVS
			//newenemy = NPC_PickEnemy( closestTo, NPC->client->enemyTeam, (NPC->cantHitEnemyCounter > 10), qfalse, qtrue );//3rd parm was (NPC->enemyTeam == TEAM_STARFLEET)
			//For now, made it so you ALWAYS have to check VIS
			newEnemy = NPC_PickEnemy(closestTo, NPCS.NPC->client->enemyTeam, qtrue, qfalse, qtrue);
			//3rd parm was (NPC->enemyTeam == TEAM_STARFLEET)
			if (newEnemy)
			{
				foundenemy = qtrue;
				if (set_enemy)
				{
					G_SetEnemy(NPCS.NPC, newEnemy);
				}
			}
		}

		//if ( !forcefindNew )
		{
			if (!foundenemy)
			{
				if (set_enemy)
				{
					NPCS.NPC->lastEnemy = NPCS.NPC->enemy;
					G_ClearEnemy(NPCS.NPC);
				}
			}

			NPCS.NPC->cantHitEnemyCounter = 0;
		}
		//FIXME: if we can't find any at all, go into independent NPC AI, pursue and kill
	}

	if (NPCS.NPC->enemy && NPCS.NPC->enemy->client)
	{
		if (NPCS.NPC->enemy->client->playerTeam)
		{
			//racc - NPCTEAM_FREE players don't do this.
			if (NPCS.NPC->client->playerTeam != NPCS.NPC->enemy->client->playerTeam
				&& NPCS.NPC->client->enemyTeam != (npcteam_t)(team_t)TEAM_FREE
				&& NPCS.NPC->client->enemyTeam != NPCS.NPC->enemy->client->playerTeam)
			{
				//racc - We're not attacking an ally, this isn't a NPCTEAM_FREE enemy,
				//and our enemy is on a team other than our normal enemyTeam.
				//As such, switch our enemyTeam.
				NPCS.NPC->client->enemyTeam = NPCS.NPC->enemy->client->playerTeam;
			}
		}
	}

	npc_check_speak(NPCS.NPC); // (SP)

	return newEnemy;
}

/*
-------------------------
NPC_ClearShot
-------------------------
*/

qboolean NPC_ClearShot(const gentity_t* ent)
{
	vec3_t muzzle = { 0 };
	trace_t tr = { 0 };

	if (NPCS.NPC == NULL || ent == NULL)
		return qfalse;

	CalcEntitySpot(NPCS.NPC, SPOT_WEAPON, muzzle);

	// add aim error
	// use weapon instead of specific npc types, although you could add certain npc classes if you wanted
	if (NPCS.NPC->s.weapon == WP_BLASTER) // any other guns to check for?
	{
		const vec3_t mins = { -2, -2, -2 };
		const vec3_t maxs = { 2, 2, 2 };

		trap->Trace(&tr, muzzle, mins, maxs, ent->r.currentOrigin, NPCS.NPC->s.number, MASK_SHOT,
			qfalse, 0, 0);
	}
	else
	{
		trap->Trace(&tr, muzzle, NULL, NULL, ent->r.currentOrigin, NPCS.NPC->s.number, MASK_SHOT,
			qfalse, 0, 0);
	}

	if (tr.startsolid || tr.allsolid)
	{
		return qfalse;
	}

	if (tr.entityNum == ent->s.number)
		return qtrue;

	return qfalse;
}

/*
-------------------------
NPC_ShotEntity
-------------------------
*/

int NPC_ShotEntity(const gentity_t* ent, vec3_t impactPos)
{
	vec3_t muzzle = { 0 };
	vec3_t targ = { 0 };
	trace_t tr = { 0 };

	if (!NPCS.NPC || !ent)
		return qfalse;

	if (NPCS.NPC->s.weapon == WP_THERMAL)
	{
		//thermal aims from slightly above head
		//FIXME: what about low-angle shots, rolling the thermal under something?
		vec3_t angles = { 0 }, forward = { 0 }, end = { 0 };

		CalcEntitySpot(NPCS.NPC, SPOT_HEAD, muzzle);
		VectorSet(angles, 0, NPCS.NPC->client->ps.viewangles[1], 0);
		AngleVectors(angles, forward, NULL, NULL);
		VectorMA(muzzle, 8, forward, end);
		end[2] += 24;
		trap->Trace(&tr, muzzle, vec3_origin, vec3_origin, end, NPCS.NPC->s.number, MASK_SHOT, qfalse,
			0, 0);
		VectorCopy(tr.endpos, muzzle);
	}
	else
	{
		CalcEntitySpot(NPCS.NPC, SPOT_WEAPON, muzzle);
	}
	CalcEntitySpot(ent, SPOT_CHEST, targ);

	// add aim error
	// use weapon instead of specific npc types, although you could add certain npc classes if you wanted
	if (NPCS.NPC->s.weapon == WP_BLASTER) // any other guns to check for?
	{
		const vec3_t mins = { -2, -2, -2 };
		const vec3_t maxs = { 2, 2, 2 };

		trap->Trace(&tr, muzzle, mins, maxs, targ, NPCS.NPC->s.number, MASK_SHOT, qfalse, 0, 0);
	}
	else
	{
		trap->Trace(&tr, muzzle, NULL, NULL, targ, NPCS.NPC->s.number, MASK_SHOT, qfalse, 0, 0);
	}
	//FIXME: if using a bouncing weapon like the bowcaster, should we check the reflection of the wall, too?
	if (impactPos)
	{
		//they want to know *where* the hit would be, too
		VectorCopy(tr.endpos, impactPos);
	}
	/* // NPCs should be able to shoot even if the muzzle would be inside their target
		if ( tr.startsolid || tr.allsolid )
		{
			return ENTITYNUM_NONE;
		}
	*/
	return tr.entityNum;
}

// Evaluate whether an NPC should fire based on what the shot trace hit.
// Behaviour preserved; only safety and correctness improved.
qboolean NPC_EvaluateShot(const int hit, qboolean glassOK)
{
	// Must have an enemy
	if (NPCS.NPC == NULL || NPCS.NPC->enemy == NULL)
	{
		return qfalse;
	}

	// Validate hit index
	if (hit < 0 || hit >= MAX_GENTITIES)
	{
		return qfalse;
	}

	gentity_t* ent = &g_entities[hit];

	// If we hit the enemy directly → shoot
	if (hit == NPCS.NPC->enemy->s.number)
	{
		return qtrue;
	}

	// If allowed to shoot through glass and the entity is glass → shoot
	if (glassOK == qtrue && (ent->r.svFlags & SVF_GLASS_BRUSH))
	{
		return qtrue;
	}

	return qfalse;
}

/*
NPC_CheckAttack

Simply checks aggression and returns true or false
*/

qboolean NPC_CheckAttack(float scale)
{
	if (!scale)
		scale = 1.0;

	if ((float)NPCS.NPCInfo->stats.aggression * scale < flrand(0, 4))
	{
		return qfalse;
	}

	if (NPCS.NPCInfo->shotTime > level.time)
		return qfalse;

	return qtrue;
}

/*
NPC_CheckDefend

Simply checks evasion and returns true or false
*/

qboolean NPC_CheckDefend(float scale)
{
	if (!scale)
		scale = 1.0;

	if ((float)NPCS.NPCInfo->stats.evasion > Q_flrand(0.0f, 1.0f) * 4 * scale)
		return qtrue;

	return qfalse;
}

//NOTE: BE SURE TO CHECK PVS BEFORE THIS!
qboolean NPC_CheckCanAttack(float attack_scale, qboolean stationary)
{
	vec3_t delta = { 0 };
	vec3_t angleToEnemy = { 0 };
	vec3_t muzzle = { 0 }, enemy_org = { 0 }; //, enemy_head;
	qboolean attack_ok = qfalse;
	//	qboolean	duck_ok = qfalse;
	qboolean dead_on = qfalse;
	const float max_aim_off = 128 - 16 * (float)NPCS.NPCInfo->stats.aim;
	trace_t tr = { 0 };
	const gentity_t* traceEnt = NULL;

	if (NPCS.NPC->enemy->flags & FL_NOTARGET)
	{
		return qfalse;
	}

	//FIXME: only check to see if should duck if that provides cover from the
	//enemy!!!
	if (!attack_scale)
	{
		attack_scale = 1.0;
	}
	//Yaw to enemy
	CalcEntitySpot(NPCS.NPC->enemy, SPOT_HEAD, enemy_org);
	NPC_AimWiggle(enemy_org);

	CalcEntitySpot(NPCS.NPC, SPOT_WEAPON, muzzle);

	VectorSubtract(enemy_org, muzzle, delta);
	vectoangles(delta, angleToEnemy);
	const float distanceToEnemy = VectorNormalize(delta);

	NPCS.NPC->NPC->desiredYaw = angleToEnemy[YAW];
	NPC_UpdateFiringAngles(qfalse, qtrue);

	if (NPC_EnemyTooFar(NPCS.NPC->enemy, distanceToEnemy * distanceToEnemy, qtrue))
	{
		//Too far away?  Do not attack
		return qfalse;
	}

	if (NPCS.client->ps.weaponTime > 0)
	{
		//already waiting for a shot to fire
		NPCS.NPC->NPC->desiredPitch = angleToEnemy[PITCH];
		NPC_UpdateFiringAngles(qtrue, qfalse);
		return qfalse;
	}

	if (NPCS.NPCInfo->scriptFlags & SCF_DONT_FIRE)
	{
		return qfalse;
	}

	NPCS.NPCInfo->enemyLastVisibility = NPCS.enemyVisibility;
	//See if they're in our FOV and we have a clear shot to them
	NPCS.enemyVisibility = NPC_CheckVisibility(NPCS.NPC->enemy, CHECK_360 | CHECK_FOV); ////CHECK_PVS|

	if (NPCS.enemyVisibility >= VIS_FOV)
	{
		vec3_t hitspot = { 0 };
		vec3_t forward = { 0 };
		//He's in our FOV
		attack_ok = qtrue;
		//CalcEntitySpot( NPC->enemy, SPOT_HEAD, enemy_head);

		//Check to duck
		if (NPCS.NPC->enemy->client)
		{
			if (NPCS.NPC->enemy->enemy == NPCS.NPC)
			{
				if (NPCS.NPC->enemy->client->buttons & BUTTON_ATTACK)
				{
					//FIXME: determine if enemy fire angles would hit me or get close
					if (NPC_CheckDefend(1.0)) //FIXME: Check self-preservation?  Health?
					{
						//duck and don't shoot
						attack_ok = qfalse;
						NPCS.ucmd.upmove = -127;
					}
				}
			}
		}

		if (attack_ok)
		{
			//are we gonna hit him
			//NEW: use actual forward facing
			AngleVectors(NPCS.client->ps.viewangles, forward, NULL, NULL);
			VectorMA(muzzle, distanceToEnemy, forward, hitspot);
			trap->Trace(&tr, muzzle, NULL, NULL, hitspot, NPCS.NPC->s.number, MASK_SHOT, qfalse, 0, 0);
			ShotThroughGlass(&tr, NPCS.NPC->enemy, hitspot, MASK_SHOT);
			/*
			//OLD: trace regardless of facing
			trap->Trace ( &tr, muzzle, NULL, NULL, enemy_org, NPC->s.number, MASK_SHOT );
			ShotThroughGlass(&tr, NPC->enemy, enemy_org, MASK_SHOT);
			*/

			traceEnt = &g_entities[tr.entityNum];

			/*
			if( traceEnt != NPC->enemy &&//FIXME: if someone on our team is in the way, suggest that they duck if possible
				(!traceEnt || !traceEnt->client || !NPC->client->enemyTeam || NPC->client->enemyTeam != traceEnt->client->playerTeam) )
			{//no, so shoot for somewhere between the head and torso
				//NOTE: yes, I know this looks weird, but it works
				enemy_org[0] += 0.3*Q_flrand(NPC->enemy->r.mins[0], NPC->enemy->r.maxs[0]);
				enemy_org[1] += 0.3*Q_flrand(NPC->enemy->r.mins[1], NPC->enemy->r.maxs[1]);
				enemy_org[2] -= NPC->enemy->r.maxs[2]*Q_flrand(0.0f, 1.0f);

				attack_scale *= 0.75;
				trap->Trace ( &tr, muzzle, NULL, NULL, enemy_org, NPC->s.number, MASK_SHOT );
				ShotThroughGlass(&tr, NPC->enemy, enemy_org, MASK_SHOT);
				traceEnt = &g_entities[tr.entityNum];
			}
			*/

			VectorCopy(tr.endpos, hitspot);

			if (traceEnt == NPCS.NPC->enemy || traceEnt->client && NPCS.NPC->client->enemyTeam && NPCS.
				NPC->
				client->enemyTeam == traceEnt->client->playerTeam)
			{
				dead_on = qtrue;
			}
			else
			{
				attack_scale *= 0.5;
				if (NPCS.NPC->client->playerTeam)
				{
					if (traceEnt && traceEnt->client && traceEnt->client->playerTeam)
					{
						if (NPCS.NPC->client->playerTeam == traceEnt->client->playerTeam)
						{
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
			vectoangles(delta, angleToEnemy);
			NPCS.NPC->NPC->desiredPitch = angleToEnemy[PITCH];
			NPC_UpdateFiringAngles(qtrue, qfalse);

			if (!dead_on)
			{
				//We're not going to hit him directly, try a suppressing fire
				//see if where we're going to shoot is too far from his origin
				if (traceEnt && (traceEnt->health <= 30 || EntIsGlass(traceEnt)))
				{
					//easy to kill - go for it
					//if(traceEnt->die == ExplodeDeath_Wait && traceEnt->splashDamage)
				}
				else
				{
					vec3_t diff = { 0 };
					AngleVectors(NPCS.client->ps.viewangles, forward, NULL, NULL);
					VectorMA(muzzle, distanceToEnemy, forward, hitspot);
					VectorSubtract(hitspot, enemy_org, diff);
					float aim_off = VectorLength(diff);
					if (aim_off > Q_flrand(0.0f, 1.0f) * max_aim_off)
						//FIXME: use aim value to allow poor aim?
					{
						attack_scale *= 0.75;
						//see if where we're going to shoot is too far from his head
						VectorSubtract(hitspot, enemy_org, diff);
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
	else
	{
		//Update pitch anyway
		NPCS.NPC->NPC->desiredPitch = angleToEnemy[PITCH];
		NPC_UpdateFiringAngles(qtrue, qfalse);
	}

	if (attack_ok)
	{
		if (NPC_CheckAttack(attack_scale))
		{
			//check aggression to decide if we should shoot
			NPCS.enemyVisibility = VIS_SHOOT;
			WeaponThink();
		}
		else
			attack_ok = qfalse;
	}

	return attack_ok;
}

//========================================================================================
//OLD id-style hunt and kill
//========================================================================================
/*
ideal_distance

determines what the NPC's ideal distance from it's enemy should
be in the current situation
*/
float ideal_distance()
{
	float ideal = 225 - 20 * NPCS.NPCInfo->stats.aggression;
	switch (NPCS.NPC->s.weapon)
	{
	case WP_ROCKET_LAUNCHER:
		ideal += 200;
		break;
	case WP_CONCUSSION:
		ideal += 200;
		break;

	case WP_THERMAL:
		ideal += 50;
		break;

	case WP_SABER:
	case WP_BRYAR_PISTOL:
		//	case WP_BLASTER_PISTOL:
	case WP_BLASTER:
	default:
		break;
	}

	return ideal;
}

/*QUAKED point_combat (0.7 0 0.7) (-16 -16 -24) (16 16 32) DUCK FLEE INVESTIGATE SQUAD LEAN SNIPE
NPCs in b_state BS_COMBAT_POINT will find their closest empty combat_point

DUCK - NPC will duck and fire from this point, NOT IMPLEMENTED?
FLEE - Will choose this point when running
INVESTIGATE - Will look here if a sound is heard near it
SQUAD - NOT IMPLEMENTED
LEAN - Lean-type cover, NOT IMPLEMENTED
SNIPE - Snipers look for these first, NOT IMPLEMENTED
*/

void SP_point_combat(gentity_t* self)
{
	if (level.numCombatPoints >= MAX_COMBAT_POINTS)
	{
#ifndef FINAL_BUILD
		Com_Printf(S_COLOR_RED"ERROR:  Too many combat points, limit is %d\n", MAX_COMBAT_POINTS);
#endif
		G_FreeEntity(self);
		return;
	}

	self->s.origin[2] += 0.125;
	G_SetOrigin(self, self->s.origin);
	trap->LinkEntity((sharedEntity_t*)self);

	if (G_CheckInSolid(self, qtrue))
	{
#ifndef FINAL_BUILD
		Com_Printf(S_COLOR_RED"ERROR: combat point at %s in solid!\n", vtos(self->r.currentOrigin));
#endif
	}

	VectorCopy(self->r.currentOrigin, level.combatPoints[level.numCombatPoints].origin);

	level.combatPoints[level.numCombatPoints].flags = self->spawnflags;
	level.combatPoints[level.numCombatPoints].occupied = qfalse;

	level.numCombatPoints++;

	G_FreeEntity(self);
}

void CP_FindCombatPointWaypoints(void)
{
	for (int i = 0; i < level.numCombatPoints; i++)
	{
		level.combatPoints[i].waypoint = NAV_FindClosestWaypointForPoint2(level.combatPoints[i].origin);
#ifndef FINAL_BUILD
		if (level.combatPoints[i].waypoint == WAYPOINT_NONE)
		{
			Com_Printf(S_COLOR_RED"ERROR: Combat Point at %s has no waypoint!\n", vtos(level.combatPoints[i].origin));
		}
#endif
	}
}

/*
-------------------------
NPC_CollectCombatPoints
-------------------------
*/
typedef struct combatPt_s
{
	float dist;
	int index;
} combatPt_t;

static int NPC_CollectCombatPoints(const vec3_t origin, const float radius, combatPt_t* points,
	const int flags)
{
	const float radiusSqr = radius * radius;
	float distance = 0.0f;
	float bestDistance = Q3_INFINITE;
	int numPoints = 0;

	//Collect all nearest
	for (int i = 0; i < level.numCombatPoints; i++)
	{
		if (numPoints >= MAX_COMBAT_POINTS)
		{
			break;
		}

		//Must be vacant
		if (level.combatPoints[i].occupied == qtrue)
			continue;

		//If we want a duck space, make sure this is one
		if (flags & CP_DUCK && level.combatPoints[i].flags & CPF_DUCK)
			continue;

		//If we want a duck space, make sure this is one
		if (flags & CP_FLEE && level.combatPoints[i].flags & CPF_FLEE)
			continue;

		///Make sure this is an investigate combat point
		if (flags & CP_INVESTIGATE && level.combatPoints[i].flags & CPF_INVESTIGATE)
			continue;

		//Squad points are only valid if we're looking for them
		if (level.combatPoints[i].flags & CPF_SQUAD && (flags & CP_SQUAD) == qfalse)
			continue;

		if (flags & CP_NO_PVS)
		{
			//must not be within PVS of mu current origin
			if (trap->InPVS(origin, level.combatPoints[i].origin))
			{
				continue;
			}
		}

		if (flags & CP_HORZ_DIST_COLL)
		{
			distance = DistanceHorizontalSquared(origin, level.combatPoints[i].origin);
		}
		else
		{
			distance = DistanceSquared(origin, level.combatPoints[i].origin);
		}

		if (distance < radiusSqr)
		{
			if (distance < bestDistance)
			{
				bestDistance = distance;
			}

			points[numPoints].dist = distance;
			points[numPoints].index = i;
			numPoints++;
		}
	}

	return numPoints;
}

/*
-------------------------
NPC_FindCombatPoint
-------------------------
*/

#define	MIN_AVOID_DOT				0.75f
#define MIN_AVOID_DISTANCE			128
#define MIN_AVOID_DISTANCE_SQUARED	( MIN_AVOID_DISTANCE * MIN_AVOID_DISTANCE )
#define	CP_COLLECT_RADIUS			512.0f

int NPC_FindCombatPoint(const vec3_t position, const vec3_t avoidPosition, vec3_t dest_position,
	const int flags, const float avoidDist, const int ignorePoint)
{
	combatPt_t points[MAX_COMBAT_POINTS] = { 0 };
	int best = -1, bestCost = Q3_INFINITE, waypoint = WAYPOINT_NONE;
	float dist = 0.0f;
	trace_t tr = { 0 };
	float collRad = CP_COLLECT_RADIUS;
	float modifiedAvoidDist = avoidDist;

	if (modifiedAvoidDist <= 0)
	{
		modifiedAvoidDist = MIN_AVOID_DISTANCE_SQUARED;
	}
	else
	{
		modifiedAvoidDist *= modifiedAvoidDist;
	}

	if (flags & CP_HAS_ROUTE || flags & CP_NEAREST)
	{
		//going to be doing macro nav tests
		if (NPCS.NPC->waypoint == WAYPOINT_NONE)
		{
			waypoint = NAV_GetNearestNode(NPCS.NPC, NPCS.NPC->lastWaypoint);
		}
		else
		{
			waypoint = NPCS.NPC->waypoint;
		}
	}

	//Collect our nearest points
	if (flags & CP_NO_PVS)
	{
		//much larger radius since most will be dropped?
		collRad = CP_COLLECT_RADIUS * 4;
	}
	const int numPoints = NPC_CollectCombatPoints(dest_position, collRad, points, flags); //position

	for (int j = 0; j < numPoints; j++)
	{
		//const int i = (*cpi).second;
		const int i = points[j].index;
		const float pdist = points[j].dist;

		//Must not be one we want to ignore
		if (i == ignorePoint)
			continue;

		//FIXME: able to mark certain ones as too dangerous to go to for now?  Like a tripmine/thermal/detpack is near or something?
		//If we need a cover point, check this point
		if (flags & CP_COVER && NPC_ClearLOS(level.combatPoints[i].origin, dest_position) == qtrue)
			//Used to use NPC->enemy
			continue;

		//Need a clear LOS to our target... and be within shot range to enemy position (FIXME: make this a separate CS_ flag? and pass in a range?)
		if (flags & CP_CLEAR)
		{
			if (NPC_ClearLOS3(level.combatPoints[i].origin, NPCS.NPC->enemy) == qfalse)
			{
				continue;
			}
			if (NPCS.NPC->s.weapon == WP_THERMAL)
			{
				//horizontal
				dist = DistanceHorizontalSquared(level.combatPoints[i].origin,
					NPCS.NPC->enemy->r.currentOrigin);
			}
			else
			{
				//actual
				dist = DistanceSquared(level.combatPoints[i].origin, NPCS.NPC->enemy->r.currentOrigin);
			}
			if (dist > NPCS.NPCInfo->stats.visrange * NPCS.NPCInfo->stats.visrange)
			{
				continue;
			}
		}

		//Avoid this position?
		if (flags & CP_AVOID && DistanceSquared(level.combatPoints[i].origin, position) <
			modifiedAvoidDist)
			//was using MIN_AVOID_DISTANCE_SQUARED, not passed in modifiedAvoidDist
			continue;

		//Try to find a point closer to the enemy than where we are
		if (flags & CP_APPROACH_ENEMY)
		{
			if (flags & CP_HORZ_DIST_COLL)
			{
				if (pdist > DistanceHorizontalSquared(position, dest_position))
				{
					continue;
				}
			}
			else
			{
				if (pdist > DistanceSquared(position, dest_position))
				{
					continue;
				}
			}
		}
		//Try to find a point farther from the enemy than where we are
		if (flags & CP_RETREAT)
		{
			if (flags & CP_HORZ_DIST_COLL)
			{
				if (pdist < DistanceHorizontalSquared(position, dest_position))
				{
					//it's closer, don't use it
					continue;
				}
			}
			else
			{
				if (pdist < DistanceSquared(position, dest_position))
				{
					//it's closer, don't use it
					continue;
				}
			}
		}

		//We want a point on other side of the enemy from current pos
		if (flags & CP_FLANK)
		{
			vec3_t eDir2Me = { 0 }, eDir2CP = { 0 };

			VectorSubtract(position, dest_position, eDir2Me);
			VectorNormalize(eDir2Me);

			VectorSubtract(level.combatPoints[i].origin, dest_position, eDir2CP);
			VectorNormalize(eDir2CP);

			const float dot = DotProduct(eDir2Me, eDir2CP);

			//Not far enough behind enemy from current pos
			if (dot >= 0.4)
				continue;
		}

		//See if we're trying to avoid our enemy
		if (flags & CP_AVOID_ENEMY)
		{
			vec3_t eDir = { 0 }, gDir = { 0 };
			vec3_t wpOrg = { 0 };

			VectorSubtract(position, dest_position, eDir);
			VectorNormalize(eDir);
			VectorCopy(level.combatPoints[i].origin, wpOrg);
			VectorSubtract(position, wpOrg, gDir);
			VectorNormalize(gDir);

			const float dot = DotProduct(gDir, eDir);

			//Don't want to run at enemy
			if (dot >= MIN_AVOID_DOT)
				continue;

			//Can't be too close to the enemy
			if (DistanceSquared(wpOrg, dest_position) < modifiedAvoidDist)
				continue;
		}

		//Okay, now make sure it's not blocked
		trap->Trace(&tr, level.combatPoints[i].origin, NPCS.NPC->r.mins, NPCS.NPC->r.maxs,
			level.combatPoints[i].origin, NPCS.NPC->s.number, NPCS.NPC->clipmask, qfalse, 0, 0);
		if (tr.allsolid || tr.startsolid)
		{
			continue;
		}

		//we must have a route to the combat point
		if (flags & CP_HAS_ROUTE)
		{
			if (waypoint == WAYPOINT_NONE || level.combatPoints[i].waypoint == WAYPOINT_NONE || trap->
				Nav_GetBestNodeAltRoute2(waypoint, level.combatPoints[i].waypoint, NODE_NONE) ==
				WAYPOINT_NONE)
			{
				//can't possibly have a route to any OR can't possibly have a route to this one OR don't have a route to this one
				if (!NAV_ClearPathToPoint(NPCS.NPC, NPCS.NPC->r.mins, NPCS.NPC->r.maxs,
					level.combatPoints[i].origin, NPCS.NPC->clipmask,
					ENTITYNUM_NONE))
				{
					//don't even have a clear straight path to this one
					continue;
				}
			}
		}

		//We want the one with the shortest path from current pos
		if (flags & CP_NEAREST && waypoint != WAYPOINT_NONE && level.combatPoints[i].waypoint !=
			WAYPOINT_NONE)
		{
			const int cost = trap->Nav_GetPathCost(waypoint, level.combatPoints[i].waypoint);
			if (cost < bestCost)
			{
				bestCost = cost;
				best = i;
			}
			continue;
		}

		//we want the combat point closest to the enemy
		//if ( flags & CP_CLOSEST )
		//they are sorted by this distance, so the first one to get this far is the closest
		return i;
	}

	return best;
}

int NPC_FindCombatPointRetry(const vec3_t position,
	const vec3_t avoidPosition,
	vec3_t dest_position,
	int* cpFlags,
	const float avoidDist,
	const int ignorePoint)
{
	//racc - keeps reattempting to find a combat point by removing point flag requirement
	int cp = NPC_FindCombatPoint(position,
		avoidPosition,
		dest_position,
		*cpFlags,
		avoidDist,
		ignorePoint);
	while (cp == -1 && (*cpFlags & ~CP_HAS_ROUTE) != CP_ANY)
	{
		//start "OR"ing out certain flags to see if we can find *any* point
		if (*cpFlags & CP_INVESTIGATE)
		{
			//don't need to investigate
			*cpFlags &= ~CP_INVESTIGATE;
		}
		else if (*cpFlags & CP_SQUAD)
		{
			//don't need to stick to squads
			*cpFlags &= ~CP_SQUAD;
		}
		else if (*cpFlags & CP_DUCK)
		{
			//don't need to duck
			*cpFlags &= ~CP_DUCK;
		}
		else if (*cpFlags & CP_NEAREST)
		{
			//don't need closest one to me
			*cpFlags &= ~CP_NEAREST;
		}
		else if (*cpFlags & CP_FLANK)
		{
			//don't need to flank enemy
			*cpFlags &= ~CP_FLANK;
		}
		else if (*cpFlags & CP_SAFE)
		{
			//don't need one that hasn't been shot at recently
			*cpFlags &= ~CP_SAFE;
		}
		else if (*cpFlags & CP_CLOSEST)
		{
			//don't need to get closest to enemy
			*cpFlags &= ~CP_CLOSEST;
			//but let's try to approach at least
			*cpFlags |= CP_APPROACH_ENEMY;
		}
		else if (*cpFlags & CP_APPROACH_ENEMY)
		{
			//don't need to approach enemy
			*cpFlags &= ~CP_APPROACH_ENEMY;
		}
		else if (*cpFlags & CP_COVER)
		{
			//don't need cover
			*cpFlags &= ~CP_COVER;
			//but let's pick one that makes us duck
			//*cpFlags |= CP_DUCK;
		}
		else if (*cpFlags & CP_CLEAR)
		{
			//don't need a clear shot to enemy
			*cpFlags &= ~CP_CLEAR;
		}
		else if (*cpFlags & CP_AVOID_ENEMY)
		{
			//don't need to avoid enemy
			*cpFlags &= ~CP_AVOID_ENEMY;
		}
		else if (*cpFlags & CP_RETREAT)
		{
			//don't need to retreat
			*cpFlags &= ~CP_RETREAT;
		}
		else if (*cpFlags & CP_FLEE)
		{
			//don't need to flee
			*cpFlags &= ~CP_FLEE;
			//but at least avoid enemy and pick one that gives cover
			*cpFlags |= CP_COVER | CP_AVOID_ENEMY;
		}
		else if (*cpFlags & CP_AVOID)
		{
			//okay, even pick one right by me
			*cpFlags &= ~CP_AVOID;
		}
		else if (*cpFlags & CP_SHORTEST_PATH)
		{
			//okay, don't need the one with the shortest path
			*cpFlags &= ~CP_SHORTEST_PATH;
		}
		else
		{
			//screw it, we give up!
			return -1;
		}
		//now try again
		cp = NPC_FindCombatPoint(position,
			avoidPosition,
			dest_position,
			*cpFlags,
			avoidDist,
			ignorePoint);
	}
	return cp;
}

/*
-------------------------
NPC_FindSquadPoint
-------------------------
*/

int NPC_FindSquadPoint(vec3_t position)
{
	float nearestDist = (float)WORLD_SIZE * (float)WORLD_SIZE;
	int nearestPoint = -1;

	//float			playerDist = DistanceSquared( g_entities[0].currentOrigin, NPC->r.currentOrigin );

	for (int i = 0; i < level.numCombatPoints; i++)
	{
		//Squad points are only valid if we're looking for them
		if ((level.combatPoints[i].flags & CPF_SQUAD) == qfalse)
			continue;

		//Must be vacant
		if (level.combatPoints[i].occupied == qtrue)
			continue;

		const float dist = DistanceSquared(position, level.combatPoints[i].origin);

		//The point cannot take us past the player
		//if ( dist > ( playerDist * DotProduct( dirToPlayer, playerDir ) ) )	//FIXME: Retain this
		//	continue;

		//See if this is closer than the others
		if (dist < nearestDist)
		{
			nearestPoint = i;
			nearestDist = dist;
		}
	}

	return nearestPoint;
}

/*
-------------------------
NPC_ReserveCombatPoint
-------------------------
*/

qboolean NPC_ReserveCombatPoint(const int combatPointID)
{
	//Make sure it's valid
	// -1 means "no combat point" and is passed in by many callers; valid IDs are 0..numCombatPoints-1
	if (combatPointID < 0 || combatPointID >= level.numCombatPoints)
		return qfalse;

	//Make sure it's not already occupied
	if (level.combatPoints[combatPointID].occupied)
		return qfalse;

	//Reserve it
	level.combatPoints[combatPointID].occupied = qtrue;

	return qtrue;
}

/*
-------------------------
NPC_FreeCombatPoint
-------------------------
*/

qboolean NPC_FreeCombatPoint(const int combatPointID, const qboolean failed)
{
	if (failed)
	{
		//remember that this one failed for us
		NPCS.NPCInfo->lastFailedCombatPoint = combatPointID;
	}
	//Make sure it's valid
	// -1 means "no combat point" and is passed in by many callers; valid IDs are 0..numCombatPoints-1
	if (combatPointID < 0 || combatPointID >= level.numCombatPoints)
		return qfalse;

	//Make sure it's currently occupied
	if (level.combatPoints[combatPointID].occupied == qfalse)
		return qfalse;

	//Free it
	level.combatPoints[combatPointID].occupied = qfalse;

	return qtrue;
}

/*
-------------------------
NPC_SetCombatPoint
-------------------------
*/

qboolean NPC_SetCombatPoint(const int combatPointID)
{
	//Don't set if we're already set to this combatpoint.
	if (combatPointID == NPCS.NPCInfo->combatPoint)
	{
		return qtrue;
	}
	//Free a combat point if we already have one
	if (NPCS.NPCInfo->combatPoint != -1)
	{
		NPC_FreeCombatPoint(NPCS.NPCInfo->combatPoint, qfalse);
	}

	if (NPC_ReserveCombatPoint(combatPointID) == qfalse)
		return qfalse;

	NPCS.NPCInfo->combatPoint = combatPointID;

	return qtrue;
}

extern qboolean G_CanPickUpWeapons(const gentity_t* other);

extern qboolean CheckItemCanBePickedUpByNPC(const gentity_t* item, const gentity_t* pickerupper);

gentity_t* NPC_SearchForWeapons(void)
{
	gentity_t* bestFound = NULL;
	float bestDist = Q3_INFINITE;

	for (int i = 0; i < level.num_entities; i++)
	{
		if (!g_entities[i].inuse)
			continue;

		gentity_t* found = &g_entities[i];

		//FIXME: Also look for ammo_racks that have weapons on them?
		if (found->s.eType != ET_ITEM)
		{
			continue;
		}
		if (found->item->giType != IT_WEAPON)
		{
			continue;
		}
		if (found->s.eFlags & EF_NODRAW)
		{
			continue;
		}
		if (CheckItemCanBePickedUpByNPC(found, NPCS.NPC))
		{
			if (trap->InPVS(found->r.currentOrigin, NPCS.NPC->r.currentOrigin))
			{
				const float dist = DistanceSquared(found->r.currentOrigin, NPCS.NPC->r.currentOrigin);
				if (dist < bestDist)
				{
					if (!trap->Nav_GetBestPathBetweenEnts(
						(sharedEntity_t*)NPCS.NPC, (sharedEntity_t*)found,
						NF_CLEAR_PATH)
						|| trap->Nav_GetBestNodeAltRoute2(
							NPCS.NPC->waypoint, found->waypoint, NODE_NONE) ==
						WAYPOINT_NONE)
					{
						//can't possibly have a route to any OR can't possibly have a route to this one OR don't have a route to this one
						if (NAV_ClearPathToPoint(NPCS.NPC, NPCS.NPC->r.mins, NPCS.NPC->r.maxs,
							found->r.currentOrigin, NPCS.NPC->clipmask,
							ENTITYNUM_NONE))
						{
							//have a clear straight path to this one
							bestDist = dist;
							bestFound = found;
						}
					}
					else
					{
						//can nav to it
						bestDist = dist;
						bestFound = found;
					}
				}
			}
		}
	}

	return bestFound;
}

static void NPC_SetPickUpGoal(gentity_t* found_weap)
{
	vec3_t org = { 0 };

	VectorCopy(found_weap->r.currentOrigin, org);
	org[2] += 24 - found_weap->r.mins[2] * -1; //adjust the origin so that I am on the ground
	NPC_SetMoveGoal(NPCS.NPC, org, found_weap->r.maxs[0] * 0.75, qfalse, -1, found_weap);
	NPCS.NPCInfo->tempGoal->waypoint = found_weap->waypoint;
	NPCS.NPCInfo->tempBehavior = BS_DEFAULT;
	NPCS.NPCInfo->squadState = SQUAD_TRANSITION;
}

extern qboolean G_CanPickUpWeapons(const gentity_t* other);

void NPC_CheckGetNewWeapon(void)
{
	if (NPCS.NPC->s.weapon == WP_NONE && NPCS.NPC->enemy)
	{
		//if running away because dropped weapon...
		if (NPCS.NPCInfo->goalEntity
			&& NPCS.NPCInfo->goalEntity == NPCS.NPCInfo->tempGoal
			&& NPCS.NPCInfo->goalEntity->enemy
			&& !NPCS.NPCInfo->goalEntity->enemy->inuse)
		{
			//maybe was running at a weapon that was picked up
			NPC_ClearGoal();
			trap->ICARUS_TaskIDComplete((sharedEntity_t*)NPCS.NPC, TID_MOVE_NAV);
		}
		if (TIMER_Done(NPCS.NPC, "panic") && NPCS.NPCInfo->goalEntity == NULL)
		{
			//need a weapon, any lying around?
			//gentity_t* foundWeap = NPC_SearchForWeapons();
			//if (foundWeap)
			//{//try to nav to it
			//	NPC_SetPickUpGoal(foundWeap);
			//}
		}
	}
}

void NPC_AimAdjust(const int change)
{
	if (!TIMER_Exists(NPCS.NPC, "aimDebounce"))
	{
		const int debounce = 500 + (3 - g_npcspskill.integer) * 100;
		TIMER_Set(NPCS.NPC, "aimDebounce", Q_irand(debounce, debounce + 1000));
		return;
	}
	if (TIMER_Done(NPCS.NPC, "aimDebounce"))
	{
		NPCS.NPCInfo->currentAim += change;
		if (NPCS.NPCInfo->currentAim > NPCS.NPCInfo->stats.aim)
		{
			//can never be better than max aim
			NPCS.NPCInfo->currentAim = NPCS.NPCInfo->stats.aim;
		}
		else if (NPCS.NPCInfo->currentAim < -30)
		{
			//can never be worse than this
			NPCS.NPCInfo->currentAim = -30;
		}

		//Com_Printf( "%s new aim = %d\n", NPC->NPC_type, NPCInfo->currentAim );

		const int debounce = 500 + (3 - g_npcspskill.integer) * 100;
		TIMER_Set(NPCS.NPC, "aimDebounce", Q_irand(debounce, debounce + 1000));
		//int debounce = 1000+(3-g_npcspskill.integer)*500;
		//TIMER_Set( NPC, "aimDebounce", Q_irand( debounce, debounce+2000 ) );
	}
}

void G_AimSet(const gentity_t* self, const int aim)
{
	if (self->NPC)
	{
		self->NPC->currentAim = aim;
		//Com_Printf( "%s new aim = %d\n", self->NPC_type, self->NPC->currentAim );

		const int debounce = 500 + (3 - g_npcspskill.integer) * 100;
		TIMER_Set(self, "aimDebounce", Q_irand(debounce, debounce + 1000));
		//	int debounce = 1000+(3-g_npcspskill.integer)*500;
		//	TIMER_Set( self, "aimDebounce", Q_irand( debounce,debounce+2000 ) );
	}
}

/*
-------------------------
NPC_CheckMultipleEnemies

SJE SP (DH 2026-11-03, NPC parity batch C): how many valid enemies of enemyTeam this NPC can see now (for NPC_CheckSubmit)
-------------------------
*/
int NPC_CheckMultipleEnemies(const gentity_t* closestTo, const int enemyTeam, const qboolean checkVis)
{
	int numChoices = 0;

	if (!NPCS.NPC || !NPCS.NPC->client)
	{
		return 0;
	}

	if (enemyTeam == NPCTEAM_NEUTRAL)
	{
		return 0;
	}

	for (int entNum = 0; entNum < level.num_entities; entNum++)
	{
		gentity_t* newenemy = &g_entities[entNum];

		if (newenemy != NPCS.NPC && newenemy->inuse && (newenemy->client || newenemy->r.svFlags & SVF_NONNPC_ENEMY)
			&& !(newenemy->flags & FL_NOTARGET) && !(newenemy->s.eFlags & EF_NODRAW))
		{
			if (newenemy->health > 0)
			{
				if (newenemy->client && NPC_ValidEnemy(newenemy)
					|| !newenemy->client && newenemy->alliedTeam == enemyTeam)
				{
					if (NPCS.NPC->client->playerTeam == NPCTEAM_PLAYER && enemyTeam == NPCTEAM_PLAYER)
					{
						//player allies turning on ourselves?  How?
						if (newenemy->s.number >= MAX_CLIENTS)
						{
							//only turn on the player, not other player allies
							continue;
						}
					}

					if (newenemy != NPCS.NPC->lastEnemy)
					{
						vec3_t diff = { 0 };
						//Make sure we're not just going back and forth here
						if (!trap->InPVS(newenemy->r.currentOrigin, NPCS.NPC->r.currentOrigin))
						{
							continue;
						}

						if (NPCS.NPCInfo->behaviorState == BS_INVESTIGATE || NPCS.NPCInfo->behaviorState == BS_PATROL)
						{
							if (!NPCS.NPC->enemy)
							{
								if (!InVisrange(newenemy))
								{
									continue;
								}
								if (NPC_CheckVisibility(newenemy, CHECK_360 | CHECK_FOV | CHECK_VISRANGE) != VIS_FOV)
								{
									continue;
								}
							}
						}

						VectorSubtract(closestTo->r.currentOrigin, newenemy->r.currentOrigin, diff);
						const float relDist = VectorLengthSquared(diff);
						if (newenemy->client && newenemy->client->hiddenDist > 0)
						{
							if (relDist > newenemy->client->hiddenDist * newenemy->client->hiddenDist)
							{
								//out of hidden range
								if (VectorLengthSquared(newenemy->client->hiddenDir))
								{
									//They're only hidden from a certain direction, check
									VectorNormalize(diff);
									if (DotProduct(newenemy->client->hiddenDir, diff) > 0.5)
									{
										//I'm not looking in the right dir toward them to see them
										continue;
									}
								}
								else
								{
									continue;
								}
							}
						}

						if (!NPC_EnemyTooFar(newenemy, 0, qfalse))
						{
							if (checkVis)
							{
								if (NPC_CheckVisibility(newenemy, CHECK_360 | CHECK_VISRANGE) >= VIS_360)
								{
									numChoices++;
								}
							}
							else
							{
								numChoices++;
							}
						}
					}
				}
			}
		}
	}

	return numChoices;
}

#endif