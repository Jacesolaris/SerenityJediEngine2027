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
#include "g_local.h"
#include <qcommon\q_shared.h>

#ifdef XCVAR_PROTO
#define XCVAR_DEF( name, defVal, update, flags, announce ) extern vmCvar_t name;
#endif

#ifdef XCVAR_DECL
#define XCVAR_DEF( name, defVal, update, flags, announce ) vmCvar_t name;
#endif

#ifdef XCVAR_LIST
#define XCVAR_DEF( name, defVal, update, flags, announce ) { & name , #name , defVal , update , flags , announce },
#endif

XCVAR_DEF(bg_fighterAltControl, "0", NULL, CVAR_SYSTEMINFO, qtrue)
XCVAR_DEF(g_fighterArcade, "1", NULL, CVAR_ARCHIVE | CVAR_SYSTEMINFO, qtrue) // (2026-10-13) fighters: 1 = responsive flight (rate steering, quick throttle, stick roll), 0 = the old flight exactly; sent to the clients for the prediction
XCVAR_DEF(g_fighterTurnScale, "1.6", NULL, CVAR_ARCHIVE | CVAR_SYSTEMINFO, qtrue) // (2026-10-13) fighters with g_fighterArcade 1: top turn rate = turningSpeed x this x 12 deg/s (the old flight's hard-coded factor is 0.8)
XCVAR_DEF(g_vehicleModernControls, "1", NULL, CVAR_ARCHIVE | CVAR_SYSTEMINFO, qtrue) // (2026-12-12) swoops / speeders: 1 = modern handling (the bike steers toward the view at a speed-dependent rate, A/D strafe, boost ramps, banks into turns, chase camera with speed FOV), 0 = the old handling exactly; sent to the clients for the prediction (SpeederNPC.c)
XCVAR_DEF(g_speederTurnScale, "1", NULL, CVAR_ARCHIVE | CVAR_SYSTEMINFO, qtrue) // (2026-12-12) swoops / speeders with g_vehicleModernControls 1: x the turn rate (higher = tighter turns)
XCVAR_DEF(capturelimit, "3", NULL, CVAR_SERVERINFO | CVAR_ARCHIVE | CVAR_NORESTART, qtrue)
XCVAR_DEF(com_optvehtrace, "0", NULL, CVAR_NONE, qtrue)
XCVAR_DEF(d_altRoutes, "0", NULL, CVAR_CHEAT, qfalse)
XCVAR_DEF(d_asynchronousGroupAI, "1", NULL, CVAR_CHEAT, qfalse)
XCVAR_DEF(d_break, "0", NULL, CVAR_CHEAT, qfalse)
XCVAR_DEF(d_slowmodeath, "0", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(d_slowmoaction, "0", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(d_JediAI, "0", NULL, CVAR_CHEAT, qfalse)
XCVAR_DEF(d_noGroupAI, "0", NULL, CVAR_CHEAT, qfalse)
XCVAR_DEF(d_noroam, "0", NULL, CVAR_CHEAT, qfalse)
XCVAR_DEF(d_npcai, "0", NULL, CVAR_CHEAT, qfalse)
XCVAR_DEF(d_npcaiming, "0", NULL, CVAR_CHEAT, qfalse)
XCVAR_DEF(d_npcfreeze, "0", NULL, CVAR_CHEAT, qfalse)
XCVAR_DEF(d_noIntermissionWait, "0", NULL, CVAR_NONE, qfalse)
XCVAR_DEF(d_patched, "0", NULL, CVAR_CHEAT, qfalse)
XCVAR_DEF(d_perPlayerGhoul2, "0", NULL, CVAR_CHEAT, qtrue)
XCVAR_DEF(d_powerDuelPrint, "0", NULL, CVAR_NONE, qtrue)
XCVAR_DEF(d_projectileGhoul2Collision, "1", NULL, CVAR_CHEAT, qtrue)
XCVAR_DEF(d_saberAlwaysBoxTrace, "0", NULL, CVAR_CHEAT, qtrue)
XCVAR_DEF(d_saberBoxTraceSize, "0", NULL, CVAR_CHEAT, qtrue)
XCVAR_DEF(d_saberCombat, "0", NULL, CVAR_CHEAT, qfalse)
XCVAR_DEF(d_saberGhoul2Collision, "1", NULL, CVAR_CHEAT, qtrue)
XCVAR_DEF(d_saberInterpolate, "2", NULL, CVAR_NONE, qtrue)
XCVAR_DEF(d_saberKickTweak, "1", NULL, CVAR_NONE, qtrue)
XCVAR_DEF(d_saberStanceDebug, "0", NULL, CVAR_NONE, qfalse)
XCVAR_DEF(d_siegeSeekerNPC, "0", NULL, CVAR_CHEAT, qtrue)
XCVAR_DEF(dedicated, "0", NULL, CVAR_NONE, qfalse)
XCVAR_DEF(developer, "0", NULL, CVAR_NONE, qfalse)
XCVAR_DEF(dmflags, "0", NULL, CVAR_SERVERINFO | CVAR_ARCHIVE, qtrue)
XCVAR_DEF(duel_fraglimit, "20", NULL, CVAR_SERVERINFO | CVAR_ARCHIVE | CVAR_NORESTART, qtrue)
XCVAR_DEF(fraglimit, "30", NULL, CVAR_SERVERINFO | CVAR_ARCHIVE | CVAR_NORESTART, qtrue)
XCVAR_DEF(g_acidRainDamage, "1", NULL, CVAR_ARCHIVE, qtrue) // acid rain hurts players / NPCs standing outside (SP)
XCVAR_DEF(g_adaptRespawn, "1", NULL, CVAR_NONE, qtrue)
XCVAR_DEF(g_allowDuelSuicide, "1", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_allowHighPingDuelist, "1", NULL, CVAR_NONE, qtrue)
XCVAR_DEF(g_AIsurrender, "1", NULL, CVAR_CHEAT, qfalse) // non-jawa / ugnaught NPCs surrender (SP)
XCVAR_DEF(g_allowNPC, "1", NULL, CVAR_ARCHIVE | CVAR_SERVERINFO, qtrue) // (serverinfo: the admin menu shows it, 2026-12-12)
XCVAR_DEF(g_missionCutscenes, "1", NULL, CVAR_ARCHIVE, qfalse) // Missions, a SOLO game: 1 = the cutscenes play as in SP, 0 = each jumps to its end, as if skipped; any other mission game always skips them (Jace 2026-12-22)
XCVAR_DEF(g_missionSceneFast, "8", NULL, CVAR_ARCHIVE, qfalse) // Missions in co-op: a cutscene that plays out unseen goes through its pauses this many times as fast after its first 10 s (1 = in its own time)
XCVAR_DEF(g_missionGather, "1", NULL, CVAR_ARCHIVE, qfalse) // Missions: when a script puts the lead somewhere else, the players far from him are put next to him (0 = never)
XCVAR_DEF(g_missionSkipIntro, "0", NULL, CVAR_ARCHIVE, qfalse) // Missions, a SOLO game: 0 = the intros (videos too) play as in SP, 1 = they jump to their end, as if skipped (ext_data/mission_intros.dat); any other mission game always skips them
XCVAR_DEF(g_missionSpawnAtTeam, "1", NULL, CVAR_ARCHIVE, qfalse) // Missions: who comes into a mission under way (late join, slower load, back after his death) starts next to the lead / a living team mate (0 = at the map's start, as before)
XCVAR_DEF(g_missionMaxPlayers, "4", NULL, CVAR_ARCHIVE | CVAR_SERVERINFO, qtrue) // Missions (2026-11-25): players in a mission at most (1-4); more wait in a queue as spectators
XCVAR_DEF(g_missionBots, "0", NULL, CVAR_ARCHIVE, qtrue) // Missions (2026-11-25): 1 = bots may fill the squad (a waiting human takes a bot's place), 0 = no bots in missions
XCVAR_DEF(g_allowTeamVote, "1", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_allowVote, "1", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_antiFakePlayer, "1", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_armBreakage, "0", NULL, CVAR_NONE, qtrue)
XCVAR_DEF(g_austrian, "0", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_autoMapCycle, "1", NULL, CVAR_ARCHIVE | CVAR_NORESTART, qtrue)
XCVAR_DEF(g_banIPs, "", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_charRestrictRGB, "1", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_duelWeaponDisable, "1", NULL, CVAR_SERVERINFO | CVAR_ARCHIVE | CVAR_LATCH, qtrue)
XCVAR_DEF(g_debugAlloc, "0", NULL, CVAR_NONE, qfalse)
XCVAR_DEF(g_debugDamage, "0", NULL, CVAR_NONE, qfalse)
XCVAR_DEF(g_debugMove, "0", NULL, CVAR_NONE, qfalse)
XCVAR_DEF(g_debugSaberLocks, "0", NULL, CVAR_CHEAT, qfalse)
XCVAR_DEF(g_debugServerSkel, "0", NULL, CVAR_CHEAT, qfalse)
#ifdef _DEBUG
XCVAR_DEF(g_disableServerG2, "0", NULL, CVAR_NONE, qtrue)
#endif
XCVAR_DEF(g_dismember, "100", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_gundismemberment, "1", NULL, CVAR_ARCHIVE, qtrue) // every gun dismemberment (head and body shots, gun cuts); 0 = off
XCVAR_DEF(g_saberSliceGone, "1", NULL, CVAR_ARCHIVE, qtrue) // DH 2026-12-03: a part an earlier saber cut took away is not cut again (0 = as before)
XCVAR_DEF(g_saberSliceOwned, "1", NULL, CVAR_ARCHIVE, qtrue) // a saber cut's owners: who goes with the cut-away side is decided at the cut and sent with it (0 = each client decides as before)
XCVAR_DEF(g_saberSlice, "1", NULL, CVAR_ARCHIVE, qtrue) // saber kills cut at the blade's contact point (Jedi Survivor style); 0 = old limb dismemberment
XCVAR_DEF(g_limbPhysics, "1", NULL, CVAR_ARCHIVE, qtrue) // cut-off body parts land, slide and lie like things, Force push / pull moves them; 0 = the old ExPhys hop
XCVAR_DEF(g_limbEffects, "1", NULL, CVAR_ARCHIVE, qtrue) // a cut-off body part that lands hard thuds and leaves a blood mark; 0 = silent, no marks
XCVAR_DEF(g_limbBody, "1", NULL, CVAR_ARCHIVE, qtrue) // DH 2026-12-04: a cut-off part moves as a body with its real shape (g_limbbody.c, as single player); 0 = as one point, laid flat (needs g_limbPhysics)
XCVAR_DEF(g_gripCutBodies, "1", NULL, CVAR_ARCHIVE, qtrue) // DH 2026-12-15, as single player: that search finds a part wherever on it he aims, a dead body of the physics at its pelvis, legs, chest and head as they lie; 0 = a part at its cut end, a body round its middle, as before
XCVAR_DEF(g_gripParts, "1", NULL, CVAR_ARCHIVE, qtrue) // Force Grip / Grasp take a cut-off body part or a dead body near the aim; 0 = parts not, a body only straight ahead
XCVAR_DEF(g_gripKeepsTop, "1", NULL, CVAR_ARCHIVE, qtrue) // a held body cut through the trunk: the upper half stays in the grip, the legs fall; 0 = the legs stay
XCVAR_DEF(g_ragGripHang, "1", NULL, CVAR_ARCHIVE, qtrue) // a dead body held by Force Grip / Grasp is held up by its head (it hangs and swings on the clients); 0 = its origin at the view's spot, as before
XCVAR_DEF(g_saberThrowGripAim, "1", NULL, CVAR_ARCHIVE, qfalse) // holding an enemy with grip / grasp: the thrown saber flies into him (DH 2026-11-01); 0 = where the crosshair is
XCVAR_DEF(g_doWarmup, "0", NULL, CVAR_NONE, qtrue)
XCVAR_DEF(g_corpseRemovalTime, "10", NULL, CVAR_NONE, qtrue)
XCVAR_DEF(g_ff_objectives, "0", NULL, CVAR_CHEAT | CVAR_NORESTART, qtrue)
XCVAR_DEF(g_filterBan, "1", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_forceBasedTeams, "0", NULL, CVAR_SERVERINFO | CVAR_ARCHIVE | CVAR_LATCH, qfalse)
XCVAR_DEF(g_forceClientUpdateRate, "250", NULL, CVAR_NONE, qfalse)
XCVAR_DEF(g_forceDodge, "1", NULL, CVAR_NONE, qtrue)
XCVAR_DEF(g_forcePowerDisable, "0", NULL, CVAR_SERVERINFO | CVAR_ARCHIVE | CVAR_LATCH, qtrue)
XCVAR_DEF(g_forceRegenTime, "400", NULL, CVAR_SERVERINFO | CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_repulseHoverHeight, "90", NULL, CVAR_ARCHIVE | CVAR_SYSTEMINFO, qtrue)	// Force Repulse: hover height while charging (24 - 128); sent to the clients for bg_pmove
XCVAR_DEF(g_npcQuickGetUp, "1", NULL, CVAR_ARCHIVE, qtrue)	// item 319: non-Force NPCs get up 1-2 s sooner after a knockdown (0 = full knockdown)
XCVAR_DEF(g_repulseMaxCharge, "2.0", NULL, CVAR_ARCHIVE, qtrue)	// Force Repulse: the longest charge in seconds (1.5 - 4); then it goes off even with the key held
XCVAR_DEF(g_gonkBactaCooldown, "30", NULL, CVAR_ARCHIVE, qtrue)	// seconds before a gonk gives the next bacta canister (TryUse)
XCVAR_DEF(g_forceRespawn, "60", NULL, CVAR_NONE, qtrue)
XCVAR_DEF(g_fraglimitVoteCorrection, "1", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_friendlyFire, "1", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_friendlySaber, "1", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_g2TraceLod, "3", NULL, CVAR_NONE, qtrue)
XCVAR_DEF(g_gametype, "0", NULL, CVAR_SERVERINFO | CVAR_LATCH, qfalse)
XCVAR_DEF(g_gravity, "800", NULL, CVAR_NONE, qtrue)
XCVAR_DEF(g_inactivity, "0", NULL, CVAR_NONE, qtrue)
XCVAR_DEF(g_jediVmerc, "0", NULL, CVAR_SERVERINFO | CVAR_LATCH | CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_knockback, "1000", NULL, CVAR_NONE, qtrue)
XCVAR_DEF(g_deathImpulse, "1", NULL, CVAR_ARCHIVE, qtrue) // impact-driven deaths: scale of the killing blow's throw, 0 = off (2026-11-04)
XCVAR_DEF(g_lavaWeatherDamage, "1", NULL, CVAR_ARCHIVE, qtrue) // lava weather burns players / NPCs standing outside a little
XCVAR_DEF(g_windAnim, "1", NULL, CVAR_ARCHIVE | CVAR_SYSTEMINFO, qtrue) // BOTH_WIND: a client standing outside in a strong gust braces against it (bg_pmove.c; 0 = off). Systeminfo: the clients predict it with the server's value (MD9 2026-12-07)
XCVAR_DEF(g_spLocationDamage, "0", NULL, CVAR_ARCHIVE, qtrue) // 2026-11-10: 1 = SP hit location damage (head x2.8 ...) on top of g_locationBasedDamage
XCVAR_DEF(g_locationBasedDamage, "1", NULL, CVAR_NONE, qtrue)
XCVAR_DEF(g_log, "SJE.log", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_logClientInfo, "1", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_logSync, "0", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_maxConnPerIP, "3", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_maxForceRank, "7", NULL, CVAR_SERVERINFO | CVAR_ARCHIVE | CVAR_LATCH, qfalse)
XCVAR_DEF(g_maxGameClients, "0", NULL, CVAR_SERVERINFO | CVAR_LATCH | CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_maxHolocronCarry, "3", NULL, CVAR_LATCH, qfalse)
XCVAR_DEF(g_motd, "Genuine SerenityJediEngine2027", NULL, CVAR_NONE, qfalse)
XCVAR_DEF(g_needpass, "0", NULL, CVAR_SERVERINFO | CVAR_ROM, qfalse)
XCVAR_DEF(g_noSpecMove, "0", NULL, CVAR_SERVERINFO, qtrue)
XCVAR_DEF(g_saberAIAdaptTypes, "1", NULL, CVAR_ARCHIVE, qfalse) // the adaptive read also counts lunges, DFAs and back attacks (w_saberblocking.c)
XCVAR_DEF(g_saberAITurtleBreak, "1", NULL, CVAR_ARCHIVE, qfalse) // saber NPCs / bots work harder to open a player who holds block (w_saberblocking.c)
XCVAR_DEF(g_saberAISpamPunish, "1", NULL, CVAR_ARCHIVE, qfalse) // 4+ swings in 3 s: saber NPCs / bots keep their guard
XCVAR_DEF(g_saberAIFinisher, "1", NULL, CVAR_ARCHIVE, qfalse) // saber NPCs attack out of a parry when the enemy is worn down
XCVAR_DEF(g_dynamicDifficulty, "1", NULL, CVAR_ARCHIVE, qfalse) // Missions: NPC skill +-1 step by how the human players do (w_saberblocking.c G_DynSkill)
XCVAR_DEF(g_dynamicDifficultyDebug, "0", NULL, 0, qfalse)
XCVAR_DEF(g_npcEvasionFix, "1", NULL, CVAR_ARCHIVE, qfalse)
// 2026-11-23: registered at game start too (the code reads them through its own Cvar_Register getters), so they exist
// with their defaults and the setup menu shows them
XCVAR_DEF(g_squadCasualtyReact, "1", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_npcReactionDelay, "0", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_npcLastKnownSearch, "1", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_npcDangerAvoid, "1", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_saberAIRhythm, "1", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_allyTactics, "1", NULL, CVAR_ARCHIVE, qfalse) // gunner NPCs dodge now and then instead of fleeing every frame they are aimed at (NPC_AI_Jedi.c NPC_GunnerEvasion)
XCVAR_DEF(g_spSkill, "5", NULL, CVAR_ARCHIVE | CVAR_INTERNAL, qfalse) // bot skill 1-5 (also the UI's; here so that a dedicated server has it)
XCVAR_DEF(g_npcspskill, "3", CVU_NPCSkill, CVAR_ARCHIVE | CVAR_INTERNAL, qfalse) // NPC difficulty 0-3 (g_cvar.c CVU_NPCSkill); bots use g_spSkill
XCVAR_DEF(g_password, "", NULL, CVAR_NONE, qfalse)
XCVAR_DEF(g_powerDuelEndHealth, "90", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_powerDuelStartHealth, "150", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_privateDuel, "1", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_randFix, "1", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_restarted, "0", NULL, CVAR_ROM, qfalse)
XCVAR_DEF(g_saberDamageScale, "1", NULL, CVAR_SERVERINFO | CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_saberBreaking, "2", NULL, CVAR_ARCHIVE, qtrue)
#ifndef FINAL_BUILD
XCVAR_DEF(g_saberDebugPrint, "0", NULL, CVAR_CHEAT, qfalse)
#endif
#ifdef _DEBUG
XCVAR_DEF(d_animLog, "0", NULL, CVAR_CHEAT, qfalse) // Debug builds: print the player's (and d_animLogEnt's) anim starts, as SP (bg_panimate.c BG_AnimLog, 2026-11-03)
XCVAR_DEF(d_animLogEnt, "-1", NULL, CVAR_CHEAT, qfalse)
#endif
XCVAR_DEF(g_saberDmgDelay_Idle, "350", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_saberDmgDelay_Wound, "100", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_saberDmgVelocityScale, "0", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_saberLockFactor, "2", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_saberLockRandomNess, "0", NULL, CVAR_ARCHIVE, qtrue) // 2026-11-10: how often saber locks happen: 0 rarely, 1 sometimes, 2 often (SJE SP rule)
XCVAR_DEF(g_noAutoFollow, "0", NULL, CVAR_ARCHIVE, qfalse) // (2026-12-15) SP: 1 = a spawned ally follows nobody, stands guard (NPC_spawn.c)
XCVAR_DEF(g_saberLocking, "1", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_saberBlasterAimArc, "30", NULL, CVAR_ARCHIVE, qtrue) // SS_BLASTER (2026-10-14): pistol auto aim half angle (degrees)
XCVAR_DEF(g_saberBlasterAimRange, "4096", NULL, CVAR_ARCHIVE, qtrue) // SS_BLASTER (2026-10-14): pistol auto aim range
XCVAR_DEF(g_saberBlasterAIFire, "2000", NULL, CVAR_ARCHIVE, qtrue) // SS_BLASTER (2026-10-24): bots / NPCs fire the pistol out of saber reach: average ms between bursts (0 = off)
XCVAR_DEF(g_saberRealisticCombat, "2", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_saberRestrictForce, "0", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_saberTraceSaberFirst, "0", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_saberWallDamageScale, "0.4", NULL, CVAR_NONE, qfalse)
XCVAR_DEF(g_securityLog, "1", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_showDuelHealths, "1", NULL, CVAR_SERVERINFO, qfalse)
XCVAR_DEF(g_siegeMissions, "1", NULL, CVAR_ARCHIVE | CVAR_SERVERINFO | CVAR_LATCH, qfalse) // SJE (2026-10-16): a siege map in Team FFA runs its mission
XCVAR_DEF(g_siegeRespawn, "20", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_siegeTeam1, "none", NULL, CVAR_ARCHIVE | CVAR_SERVERINFO, qfalse)
XCVAR_DEF(g_siegeTeam2, "none", NULL, CVAR_ARCHIVE | CVAR_SERVERINFO, qfalse)
XCVAR_DEF(g_siegeTeamSwitch, "1", NULL, CVAR_SERVERINFO | CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_slowmoDuelEnd, "0", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_smoothClients, "1", NULL, CVAR_NONE, qfalse)
XCVAR_DEF(g_spawnInvulnerability, "3000", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_speed, "250", NULL, CVAR_NONE, qtrue)
XCVAR_DEF(g_statLog, "1", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_statLogFile, "SJEstats.log", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_stepSlideFix, "1", NULL, CVAR_SERVERINFO, qtrue)
XCVAR_DEF(g_synchronousClients, "0", NULL, CVAR_SYSTEMINFO, qfalse)
XCVAR_DEF(g_teamAutoJoin, "0", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_teamForceBalance, "0", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_thingMapModels, "1", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_thingMaxSize, "96", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_thingPhysics, "2", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_thingProps, "1", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_thingRagFall, "1", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_joltRag, "1", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_joltRagDying, "0.4", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_joltRagKnock, "0.35", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_joltRagKnockRest, "0.12", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_ragKnockdown, "0", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_timeouttospec, "70", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_userinfoValidate, "25165823", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_useWhileThrowing, "1", NULL, CVAR_NONE, qtrue)
XCVAR_DEF(g_voteDelay, "3000", NULL, CVAR_NONE, qfalse)
XCVAR_DEF(g_warmup, "20", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_weaponDisable, "0", NULL, CVAR_SERVERINFO | CVAR_ARCHIVE | CVAR_LATCH, qtrue)
XCVAR_DEF(g_weaponRespawn, "5", NULL, CVAR_NONE, qtrue)
XCVAR_DEF(gamedate, SOURCE_DATE, NULL, CVAR_ROM, qfalse)
XCVAR_DEF(gamename, GAMEVERSION, NULL, CVAR_SERVERINFO | CVAR_ROM, qfalse)
XCVAR_DEF(pmove_fixed, "0", NULL, CVAR_SYSTEMINFO | CVAR_ARCHIVE, qtrue)
XCVAR_DEF(pmove_float, "0", NULL, CVAR_SYSTEMINFO | CVAR_ARCHIVE, qtrue)
XCVAR_DEF(pmove_msec, "8", NULL, CVAR_SYSTEMINFO | CVAR_ARCHIVE, qtrue)
XCVAR_DEF(RMG, "0", NULL, CVAR_NONE, qtrue)
XCVAR_DEF(sv_cheats, "1", NULL, CVAR_NONE, qfalse)
XCVAR_DEF(sv_fps, "50", NULL, CVAR_ARCHIVE | CVAR_SERVERINFO, qtrue)
XCVAR_DEF(sv_maxclients, "8", NULL, CVAR_SERVERINFO | CVAR_LATCH | CVAR_ARCHIVE, qfalse)
XCVAR_DEF(timelimit, "0", NULL, CVAR_SERVERINFO | CVAR_ARCHIVE | CVAR_NORESTART, qtrue)
XCVAR_DEF(g_dodgeRegenTime, "1000", NULL, CVAR_SERVERINFO | CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_mishapRegenTime, "3000", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_debugviewlock, "0", NULL, CVAR_NONE, qfalse)
XCVAR_DEF(g_saberAnimSpeed, "1.0", NULL, CVAR_ARCHIVE | CVAR_SYSTEMINFO, qtrue)// saber swing speed of the medium (and default) style; sent to the clients, which play and predict the swings with it (bg_panimate.c PM_SaberStartTransAnim)
XCVAR_DEF(g_RealisticBlockingMode, "0", NULL, CVAR_ARCHIVE | CVAR_LATCH, qtrue) // as SP: the player's menu choice (used when hosting a local game)
// Animation style (SP g_ActivateAnimationStyle, g_main.c G_LatchAnimationStyle). The host's setting: 0 = Classic (every
// model its own dedicated animation set), 1 = Master (the master _humanoid set; each player's own style from his
// userinfo md_animstyle). Used in every game, solo or online (DH 2026-11-02); Update 9 clients only with Master.
XCVAR_DEF(g_ActivateAnimationStyle, "0", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_PlayerAnimationStyle, "default", NULL, CVAR_ARCHIVE, qfalse) // the host's console style ("animationstyle" command) when his userinfo md_animstyle is "default"
XCVAR_DEF(g_animationStyleActive, "0", NULL, CVAR_SYSTEMINFO | CVAR_ROM, qfalse) // the style in force for this map (set at map load), sent to every client: renderer, cgame and ui follow it
XCVAR_DEF(md_soloGame, "0", NULL, CVAR_SYSTEMINFO | CVAR_ROM, qfalse) // 1 while the game is solo (the menus show the animation style options only then)
XCVAR_DEF(md_soloMasterStyle, "0", NULL, CVAR_SYSTEMINFO | CVAR_ROM, qfalse) // 1 while the Master style is in force (online too since 2026-11-02; the name is kept for the menus)
XCVAR_DEF(g_animStyleRemoteHumans, "0", NULL, CVAR_ROM, qfalse) // other humans connected (kept over map loads: decides the style of the next map)
XCVAR_DEF(bg_realisticBlocking, "1", NULL, CVAR_SYSTEMINFO, qfalse) // the value in force, set by the server at map start (G_InitGame) and sent to every client

XCVAR_DEF(bg_gunStance, "2", NULL, CVAR_ARCHIVE | CVAR_SYSTEMINFO, qtrue) // standing with a gun plays the weapon set's whole-body stance / shot / reload clips (bg_pmove.c; 0 = Raven's split poses, 1 = players, 2 = bots and NPCs in a fight too; SP g_gunStance)
XCVAR_DEF(bg_footIK, "1", NULL, CVAR_ARCHIVE | CVAR_SYSTEMINFO, qtrue) // the clients put the feet on the ground under them (cgame cg_footIK) and Raven's five slope poses are off (bg_pmove.c PM_AdjustStandAnimForSlope; 0 = the slope poses as before, the foot IK off; SP: cg_footIK alone)
XCVAR_DEF(bot_thinklevel, "3", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(m_nerf, "0", NULL, CVAR_INTERNAL | CVAR_SERVERINFO, qtrue)
XCVAR_DEF(g_vehAutoAimLead, "0", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_hookChangeProtectTime, "0", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_grapple_shoot_speed, "900", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_allowROQ, "1", NULL, CVAR_NONE, qtrue)

XCVAR_DEF(storyhead, "", NULL, CVAR_NONE, qfalse)
XCVAR_DEF(tier_storyinfo, "0", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(tiers_complete, "", NULL, CVAR_ARCHIVE, qfalse)

XCVAR_DEF(g_skipcutscenes, "1", NULL, CVAR_SERVERINFO | CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_spmodel, "jedi_hm", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_spmodelrgb, "255 255 255", NULL, CVAR_ARCHIVE, qtrue)

XCVAR_DEF(g_lms, "0", NULL, CVAR_LATCH, qfalse)
XCVAR_DEF(g_lmslives, "1", NULL, CVAR_LATCH, qfalse)
XCVAR_DEF(g_liveExp, "5", NULL, CVAR_LATCH, qfalse)
XCVAR_DEF(g_dodgemulti, "10.0", NULL, CVAR_LATCH, qfalse)

XCVAR_DEF(g_ffaRespawnTimer, "1", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_deathfx, "1", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_droidBodyVanish, "1", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_droidCutStays, "1", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_muzzleFromWeapon, "1", NULL, CVAR_ARCHIVE, qtrue) // shots come from the gun's "*flash" tag, not the eyes (0 = old)
XCVAR_DEF(g_aimConverge, "1", NULL, CVAR_ARCHIVE | CVAR_SYSTEMINFO, qtrue) // (2026-12-21) as SP: a player's gun shoots at what is in the middle of his screen, from his camera (third person too), and his crosshair stays there (g_weapon.c G_PlayerAimRay); 0 = along the line from his eyes as before; sent to the clients for the crosshair
XCVAR_DEF(g_monsterGrab, "1", NULL, CVAR_ARCHIVE, qtrue) // wampa / rancor players and bots grab, hold and eat like SP (0 = off)
XCVAR_DEF(g_rancorPit, "1", NULL, CVAR_ARCHIVE, qtrue) // a rancor always lives on g_rancorPitMap and respawns after it dies (0 = off)
XCVAR_DEF(g_rancorPitMap, "mp/duel7", NULL, CVAR_ARCHIVE, qfalse) // only when ext_data/sje_ambient.dat is missing (2026-11-26)
XCVAR_DEF(g_rancorPitRespawn, "30", NULL, CVAR_ARCHIVE, qfalse) // seconds after the rancor dies
XCVAR_DEF(g_wampaPitMaps, "mp/ctf2 mp/duel9", NULL, CVAR_ARCHIVE, qfalse) // the snow maps: a wampa lives there the same way (list split by spaces); only when ext_data/sje_ambient.dat is missing

XCVAR_DEF(g_Enhanced_saberTweaks, "0", NULL, CVAR_NONE, qtrue)

XCVAR_DEF(SJE_clientMOTD, "Authentic Version SerenityJediEngine2027", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(SJE_MOTD, "", NULL, CVAR_ARCHIVE, qfalse)

XCVAR_DEF(g_remove_duel_radius, "1", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_AllowKnockDownPull, "1", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_spectate_keep_score, "1", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_pushitems, "1", NULL, CVAR_ARCHIVE, qtrue)

XCVAR_DEF(g_forcekickflip, "1", NULL, CVAR_ARCHIVE, qtrue)

XCVAR_DEF(g_AllowBotBuyItem, "1", NULL, CVAR_NONE, qtrue)
XCVAR_DEF(g_allowturret, "0", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(d_combatinfo, "0", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(d_blockinfo, "0", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(d_saberInfo, "0", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(d_attackinfo, "0", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_DebugSaberCombat, "0", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(d_attackinfo, "0", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_WeaponRemovalTime, "10", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_remove_unused_weapons, "1", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(com_outcast, "0", NULL, CVAR_ARCHIVE | CVAR_SYSTEMINFO, qtrue) // (systeminfo, 2026-12-12: set by the map, G_InitGame - every client draws its HUD by the server's)
XCVAR_DEF(g_AllowLedgeGrab, "1", NULL, CVAR_ARCHIVE | CVAR_SYSTEMINFO, qtrue)
XCVAR_DEF(g_ledgeGrabMinAir, "16", NULL, CVAR_ARCHIVE | CVAR_SYSTEMINFO, qtrue) // a ledge is grabbed only with the feet this high off the floor (DH 2026-10-26; 0 = old)
XCVAR_DEF(g_ledgeGrabModern, "1", NULL, CVAR_ARCHIVE | CVAR_SYSTEMINFO, qtrue) // 1 = the modern ledge grab (smooth, lands on the top, shimmy stops at the end; DH 2026-12-12) with the mantle (low tops are climbed straight onto, 2026-12-13), 2 = without the mantle, 0 = the old one
XCVAR_DEF(g_ledgeGrabBigSpeed, "200", NULL, CVAR_ARCHIVE | CVAR_SYSTEMINFO, qtrue) // modern ledge grab: he meets the ledge this fast or faster (speed into the wall + fall) -> the big grab clip, slower -> the small one; 0 = never the big one
XCVAR_DEF(g_attackskill, "3", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_saberLockCinematicCamera, "1", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_saberdebug, "0", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_cheatoverride, "0", NULL, CVAR_NONE, qfalse)
XCVAR_DEF(g_noPadawanNames, "1", NULL, CVAR_ARCHIVE, qfalse)
XCVAR_DEF(g_ffaRespawn, "10", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_adminpassword, "", NULL, CVAR_INTERNAL, qfalse) // no admin login until the server sets one (was "admin", 2026-11-18)
XCVAR_DEF(g_adminlogin_saying, "has logged in as admin", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_adminlogout_saying, "has logged out as admin", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_chat_protection, "1", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_adminpunishment_saying, "is being punished", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_adminLockFails, "5", NULL, CVAR_ARCHIVE, qfalse) // wrong admin passwords within 10 minutes that lock an IP out of admin login (2026-11-18)
XCVAR_DEF(g_adminLockTime, "120", NULL, CVAR_ARCHIVE, qfalse) // minutes the admin login then stays locked
XCVAR_DEF(g_adminListFile, "adminbans.txt", NULL, CVAR_ARCHIVE, qfalse) // the admin bans, mutes and login locks (g_svcmds.c)
XCVAR_DEF(g_missionSPNPCs, "1", NULL, CVAR_ARCHIVE | CVAR_LATCH, qfalse) // NPCs as SP defines them (health, weapons, the real mouse droid ...): 1 in missions, 2 in any game, 0 never (NPC_stats.c)
XCVAR_DEF(g_missionStartOnJoin, "1", NULL, CVAR_ARCHIVE, qfalse) // a mission map that ran without anybody starts again when its first player comes into the game, so he is in it from its first frame as in SP (g_target.c G_MissionLateStart); 0 = it runs on
XCVAR_DEF(g_missionCheckpointState, "1", NULL, CVAR_ARCHIVE, qfalse) // Missions (DH 2026-12-12): 1 = a map that goes back to a checkpoint (mission failed, team down restart, continue) keeps the checkpoints reached before it done, so walking over one of them does not move the save back (g_target.c G_MissionCheckpointLevelStart); 0 = as before
XCVAR_DEF(g_missionSPFall, "2", NULL, CVAR_ARCHIVE, qfalse) // a player's fall hurts as in SP (a quarter of what SP counts, nothing under 50): 1 in missions, 2 in any game, 0 never - MP's own, much harder rule (bg_pmove.c PM_SPFallDamage)
XCVAR_DEF(g_missionSPShield, "1", NULL, CVAR_ARCHIVE, qfalse) // shields stop damage as in SP (at half shield or less 40 % of a hit, MP's own rule half of it; above half both stop all of it): 1 in missions, 2 in any game, 0 never (g_combat.c CheckArmor)
XCVAR_DEF(g_missionReviveMax, "3", NULL, CVAR_ARCHIVE, qfalse) // Missions: revives allowed in one life (0 = unlimited)
XCVAR_DEF(g_missionStoryGearAuto, "0", NULL, CVAR_ARCHIVE, qfalse) // Missions, the menus' "Story Gear" (Jace 2026-12-17: the one switch, g_missionStoryGear is gone): 1 = Jedi Outcast's maps and t2_dpred go as SP's story for every player (the scripts give and take weapons and items; the force powers too with g_missionPlayerForce 0; a saber picked up is every player's), 0 = no map does - each keeps his own picks (g_ICARUScb.c G_MissionStoryGear)
XCVAR_DEF(g_missionPlayerWeapons, "1", NULL, CVAR_ARCHIVE, qfalse) // Missions: 1 = keep the player's/class's weapon loadout and ignore script weapon changes; 0 = follow the map's story gear setting
XCVAR_DEF(g_missionPlayerForce, "1", NULL, CVAR_ARCHIVE, qfalse) // Missions: 1 = keep the player's menu-selected force powers and ignore script/character force overrides; 0 = the map's story force powers on the maps that go as SP's story (g_missionStoryGear / g_missionStoryGearAuto), the force powers of the character he plays (g_client.c G_MissionCharacterForce) on every other mission map (Jace 2026-12-17: this replaces g_missionCharForce)
XCVAR_DEF(g_missionSPWeapons, "1", NULL, CVAR_ARCHIVE | CVAR_SERVERINFO | CVAR_LATCH, qfalse) // Missions (DH 2026-12-13): 1 = a player's weapons deal SP's damage and splash, fly at SP's speed and fire at SP's pace and ammo cost, and no missile has MP's close range bonus (g_weapon.c WP_MissionPlayerShot, bg_weapons.c BG_MissionWeaponData, g_missile.c); 0 = MP's own numbers. Latched: the players' games read it from the server info, both sides change with the next map
XCVAR_DEF(g_emplacedChair, "1", NULL, CVAR_ARCHIVE, qfalse) // emplaced_gun is SP's chair: 1 on SP maps (no "mp/" in the name) and missions, 2 everywhere, 0 never (2026-11-18)
XCVAR_DEF(g_AllowWeather, "1", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(com_rend2, "1", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(r_Turn_Off_dynamiclight, "0", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_VaderBreath, "1", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_holocronDuration, "30", NULL, CVAR_LATCH, qtrue)
XCVAR_DEF(g_holocronCooldown, "60", NULL, CVAR_LATCH, qtrue)
XCVAR_DEF(g_maxHolocronGift, "1", NULL, CVAR_LATCH, qtrue)
XCVAR_DEF(g_debugHolocron, "0", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_sabermustreturn, "0", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_SaberBounceOnWalls, "0", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_saberPerfectParry, "1", NULL, CVAR_ARCHIVE, qtrue) // perfect parry: heavy swing cost, guard break, riposte (SJE SP item 287, 2026-11-09)
XCVAR_DEF(g_SaberPerfectBlockingTimerEasy, "500", NULL, CVAR_ARCHIVE, qtrue) // perfect block window ms per g_npcspskill (2026-11-10, the same in SJE + MD 9, SP + MP)
XCVAR_DEF(g_SaberPerfectBlockingTimerNormal, "200", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_SaberPerfectBlockingTimerHard, "80", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_saberHitConfirm, "0", NULL, CVAR_ARCHIVE, qtrue) // hit-confirm chain boost + wind-up armour bypass, off by default (2026-11-09)
XCVAR_DEF(g_saberAIAdapt, "1", NULL, CVAR_ARCHIVE, qtrue) // saber NPCs / bots read a player's favourite swings (2026-11-09)
XCVAR_DEF(g_saberAIRecover, "1", NULL, CVAR_ARCHIVE, qtrue) // saber NPCs back off to meditate / heal when low (2026-11-09)
XCVAR_DEF(g_saberAITactics, "1", NULL, CVAR_ARCHIVE, qtrue) // saber NPCs kick/slap at the right moments, feint and taunt now and then (2026-11-09)
XCVAR_DEF(g_saberNPCBlockBox, "1", NULL, CVAR_ARCHIVE, qtrue) // NPCs / bots block a swing only when they can show a parry (2026-11-09)
XCVAR_DEF(g_saberAIDefend, "1", NULL, CVAR_ARCHIVE, qtrue) // saber NPCs defend first: quick parry re-think, no attack into a swing (2026-11-09)
XCVAR_DEF(g_saberClashParry, "1", NULL, CVAR_ARCHIVE, qtrue) // w_saberblocking.c: a run of saber clashes makes NPCs / bots guard for the next swing (2026-12-12)
XCVAR_DEF(g_saberClashParryStep, "5", NULL, CVAR_ARCHIVE, qtrue) // % parry chance per clash in the run
XCVAR_DEF(g_saberClashParryMax, "75", NULL, CVAR_ARCHIVE, qtrue) // % cap
XCVAR_DEF(g_saberAIStabDown, "1", NULL, CVAR_ARCHIVE, qtrue) // saber NPCs go in for the ground stab on a knocked-down enemy (2026-11-15, item 367)
XCVAR_DEF(g_saberAIDFA, "1", NULL, CVAR_ARCHIVE, qtrue) // saber NPCs and bots use the DFA jump attacks at good moments, not at random (2026-11-15, item 369)
XCVAR_DEF(g_saberAIBlaster, "1", NULL, CVAR_ARCHIVE, qtrue) // Kyle bots / NPCs fight in SS_BLASTER: pistol out of saber reach, saber close up (2026-11-15, item 371)
XCVAR_DEF(g_noIgniteTwirl, "0", NULL, CVAR_ARCHIVE | CVAR_SYSTEMINFO, qtrue)
XCVAR_DEF(g_HitTracking, "0", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(r_cubeMapping, "1", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(r_cubeMappingBounces, "2", NULL, CVAR_ARCHIVE, qtrue)
// AI pilots for the space maps' empty ships (ai_fighter.c)
XCVAR_DEF(g_spaceBattle, "1", NULL, CVAR_ARCHIVE, qtrue)
XCVAR_DEF(g_spaceWingmen, "3", NULL, CVAR_ARCHIVE, qtrue) // team 1 (red: the Rebels) AI ships at most
XCVAR_DEF(g_spaceEnemies, "5", NULL, CVAR_ARCHIVE, qtrue) // team 2 (blue: the Empire) AI ships at most
XCVAR_DEF(g_spaceAISkill, "-1", NULL, CVAR_ARCHIVE, qtrue) // 0-3, -1: medium
XCVAR_DEF(in_joystick, "1", NULL, CVAR_ARCHIVE, qtrue)

XCVAR_DEF(g_npc_is_smart, "1", NULL, CVAR_ARCHIVE, qfalse) // NPCs use the smarter SP combat AI (SP g_npc_is_smart) (DH 2026-10-24 SP NPC port)
XCVAR_DEF(g_npc_is_smart_range, "3500", NULL, CVAR_ARCHIVE, qfalse) // range for the smarter NPC AI (SP g_npc_is_smart_range) (DH 2026-10-24 SP NPC port)
XCVAR_DEF(g_AllowMawKick, "0", NULL, CVAR_ARCHIVE, qfalse) // Maw (no legs) may kick (SP g_allowmawkick) (DH 2026-10-24 SP NPC port)
XCVAR_DEF(g_saberNewControlScheme, "0", NULL, CVAR_ARCHIVE, qfalse) // SP g_saberNewControlScheme (DH 2026-10-24 SP NPC port)
XCVAR_DEF(g_npcSpecialAttackFreq, "1.0", NULL, CVAR_ARCHIVE, qfalse) // how often NPCs use special saber attacks (SP g_npcSpecialAttackFreq) (DH 2026-10-24 SP NPC port)

XCVAR_DEF(g_allowgunnerbash, "1", NULL, CVAR_ARCHIVE, qfalse) // gunner NPCs bash/kick enemies who get close (SP g_allowgunnerbash) (DH 2026-10-24 SP NPC port)
XCVAR_DEF(g_tuskenWeapons, "1", NULL, CVAR_ARCHIVE, qfalse) // tusken raiders get the tusken staff (no saber), tusken snipers the tusken rifle (SP weapons ported 2026-10-25); 0: the old saber / disruptor loadouts
XCVAR_DEF(g_awardStreaks, "1", NULL, CVAR_ARCHIVE, qfalse) // award sounds for kill / death / saber-3 kill streaks of 4 (0: the old awards) (DH 2026-10-25)
XCVAR_DEF(g_duelWinSound, "1", NULL, CVAR_ARCHIVE, qfalse) // play sound/player/Quin.mp3 to the winner of a private duel (DH 2026-10-25)
XCVAR_DEF(g_Advancedaitalk, "1", NULL, CVAR_ARCHIVE, qfalse) // NPCs taunt/talk in combat (SP g_Advancedaitalk) (DH 2026-10-24 SP NPC port)
XCVAR_DEF(g_allowattackorder, "1", NULL, CVAR_ARCHIVE, qfalse) // the use button orders a nearby ally to attack the enemy under the crosshair

XCVAR_DEF(g_weaponVariants, "1", NULL, CVAR_ARCHIVE, qtrue) // gunner bots and NPCs each get their own gun: a weapon variant (SJE guns, ext_data/sje_weaponvariants.dat) of their weapon, the least used one; saber users never (0: the stock guns) (DH 2026-10-31)
XCVAR_DEF(g_aiReload, "1", NULL, CVAR_ARCHIVE, qtrue) // gunner bots and NPCs count their shots and stop to reload when the clip is empty: reload anim + sound, NPCs duck or run to cover and call out (clip sizes from the weapon variants / the gun data) (DH 2026-10-31); 0 = the old endless fire
XCVAR_DEF(g_aiClipScale, "1", NULL, CVAR_ARCHIVE, qtrue) // x every bot / NPC clip size (g_aiReload)
XCVAR_DEF(g_grenadeCook, "1", NULL, CVAR_ARCHIVE | CVAR_SERVERINFO, qtrue) // grenades (2026-10-31): players can cook a grenade (hold past a full throw), 0 = old
XCVAR_DEF(g_personalShields, "1", NULL, CVAR_ARCHIVE, qtrue) // personal shields (2026-11-16): players may wear one (shield), 0 = off for everyone
XCVAR_DEF(g_npcShields, "0", NULL, CVAR_ARCHIVE, qtrue) // personal shields: % of gunner bots / NPCs that wear one
XCVAR_DEF(g_grenadeAreas, "1", NULL, CVAR_ARCHIVE, qtrue) // grenades (2026-11-16): poison / fire / cryo grenades leave a lingering area (after JKG), 0 = blast only

XCVAR_DEF(g_lightningDrainRate, "25", NULL, CVAR_ARCHIVE, qtrue) // force points a second while force lightning is held (DH 2026-11-02); 0 = the old cost (2 / 5 / 8 points every 50 ms)
XCVAR_DEF(g_civilians, "0", NULL, CVAR_ARCHIVE, qfalse) // wandering civilians (2026-11-16, NPC_spawn.c): how many to keep about, 0 = off
XCVAR_DEF(g_civilianTypes, "rodian rodian2 gran gran2 trandoshan weequay jawa ugnaught prisoner protocol r2d2 r5d2", NULL, CVAR_ARCHIVE, qfalse) // their NPC types
XCVAR_DEF(g_botChatter, "1", NULL, CVAR_ARCHIVE, qfalse) // bots talk to each other and taunt enemy bots (2026-11-16, ai_main.c), 0 = off, 2 = prints
XCVAR_DEF(g_npcChatter, "1", NULL, CVAR_ARCHIVE, qfalse) // NPC chatter (2026-11-16, NPC.c): idle NPCs talk to each other, 0 = off
XCVAR_DEF(g_obstacleClimb, "1", NULL, CVAR_ARCHIVE, qfalse) // NPCs and bots stuck against something on their way climb / jump onto it or go round it (DH 2026-11-12); 0 = off
#undef XCVAR_DEF
