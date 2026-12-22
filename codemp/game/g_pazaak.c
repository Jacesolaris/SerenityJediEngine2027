/*
===========================================================================
Pazaak - multiplayer host

Runs the Pazaak matches (pazaak_core) on the server, like the Jedi Knight Galaxies pazaak.lua did.
The Play Pazaak key ("pazaak") does one of three things, depending on what is in the crosshair:
1. nobody: a match against the AI.
2. a bot: the bot accepts, sits down with you and is the opponent on the board. Really the AI plays
   with his name, the bot only sits there (the bot AI does nothing meanwhile, ai_main.c).
3. another player: he is challenged. He accepts with his own Play Pazaak key ("pazaak", or
   "pazaak accept"), or "pazaak decline"; a challenge runs out after PZK_CHALLENGE_TIME.
A NPC in the crosshair lends his name to the AI, like a bot, but does not sit down.
Whoever is challenged must be within PZK_CHALLENGE_RANGE ("too far away" otherwise), and a player who
accepts still within PZK_ACCEPT_RANGE.
- "~pzk ...": the board's answers (card selection, use card, stand, end turn, dialogs, forfeit)
The boards get "pzk ..." server commands. Everyone at a match first sits down to meditate (BOTH_MEDITATE),
facing the opponent, and is invulnerable until it ends, then stands up again. Nobody can challenge
him meanwhile, he can't move or fight (g_active.c), and bots leave him alone (ai_main.c).
No match while it would not fit (Pzk_BusyReason): a cutscene of a coop mission (which also calls off
running matches), a duel, a vehicle, a fight, in the air or water, enemies near. "Pazaak is unavailable".
===========================================================================
*/

#include "g_local.h"
#include "pazaak_core.h"
#include "g_pazaak.h"

#define PZK_CHALLENGE_TIME	20000
#define PZK_LOOK_RANGE		2048	// who is in the crosshair (further away: nobody, the AI)
#define PZK_CHALLENGE_RANGE	256		// a player, bot or NPC must be this close to be challenged
#define PZK_ACCEPT_RANGE	384		// and still this close when the challenge is accepted
#define PZK_SIT_TIME		1500	// time to sit down before the board opens, if the anim does not tell
#define PZK_ENEMY_RANGE		1024	// no match while an NPC who is after the player is this close (and in his PVS)
#define PZK_BOT_FIGHT_RANGE	1024	// a bot fighting someone else this close turns a challenge down

extern void NPC_SetAnim(gentity_t* ent, int setAnimParts, int anim, int setAnimFlags);
extern qboolean PM_InKnockDown(const playerState_t* ps);
extern int Bot_CurrentEnemy(int client);
extern qboolean in_camera;
extern qboolean player_locked;
extern qboolean inGameCinematic;

static pzkGame_t pzkGames[MAX_CLIENTS];
static int pzkClientGame[MAX_CLIENTS];      // game index + 1, 0 = not playing
static int pzkClientPid[MAX_CLIENTS];       // 1 or 2
static int pzkClientHadGod[MAX_CLIENTS];    // had FL_GODMODE before the match
static int pzkChallenger[MAX_CLIENTS];      // client number + 1 of who challenged this client
static int pzkChallengeTime[MAX_CLIENTS];
static int pzkStartAt[MAX_CLIENTS];         // per game: time its board opens (0 = started)
static int pzkGameBot[MAX_CLIENTS];         // per game: client number + 1 of the bot who sits in for the AI
static int pzkBotGame[MAX_CLIENTS];         // per client: game index + 1 of the match he sits in for the AI
static int pzkBotSitAt[MAX_CLIENTS];        // per game: the bot accepted in the air (bots hop about), he sits once he lands (0 = sits)
static const char pzkNoGround[] = "You need solid ground to sit down.";

// the shop (2026-10-31, at the end of the file)
static void G_Shop_Init(void);
static void Shop_ClientGone(int clientNum);
static qboolean Shop_ClientCommand(gentity_t* ent, const char* cmd);

// the bar patrons' question (2026-12-22, at the end of the file)
static void Pzk_AskInit(void);
static void Pzk_AskClientGone(int clientNum);
static void Pzk_AskFrame(void);

void G_Pazaak_Init(void)
{
	memset(pzkGames, 0, sizeof(pzkGames));
	memset(pzkClientGame, 0, sizeof(pzkClientGame));
	memset(pzkClientPid, 0, sizeof(pzkClientPid));
	memset(pzkClientHadGod, 0, sizeof(pzkClientHadGod));
	memset(pzkChallenger, 0, sizeof(pzkChallenger));
	memset(pzkChallengeTime, 0, sizeof(pzkChallengeTime));
	memset(pzkStartAt, 0, sizeof(pzkStartAt));
	memset(pzkGameBot, 0, sizeof(pzkGameBot));
	memset(pzkBotGame, 0, sizeof(pzkBotGame));
	memset(pzkBotSitAt, 0, sizeof(pzkBotSitAt));
	G_Shop_Init();
	Pzk_AskInit();
}

// Sits at a Pazaak match: a player at his board, or a bot who sits in for the AI
qboolean G_Pazaak_IsPlaying(const int clientNum)
{
	return clientNum >= 0 && clientNum < MAX_CLIENTS && (pzkClientGame[clientNum] || pzkBotGame[clientNum]) ? qtrue : qfalse;
}

static void Pzk_Print(const int clientNum, const char* text)
{
	trap->SendServerCommand(clientNum, va("print \"%s\n\"", text));
}

// Turns to face the other one (yaw only), before sitting down: the meditate pose then holds the view
static void Pzk_Face(gentity_t* ent, const gentity_t* other)
{
	vec3_t dir = { 0 }, angles = { 0 };

	if (!other)
	{
		return;
	}
	VectorSubtract(other->r.currentOrigin, ent->r.currentOrigin, dir);
	dir[2] = 0;
	if (VectorLength(dir) < 1.0f)
	{
		return;
	}
	vectoangles(dir, angles);
	angles[PITCH] = 0;
	angles[ROLL] = 0;
	SetClientViewAngle(ent, angles);
}

// Saber off, sit down to meditate (the meditate code of bg_pmove.c holds the pose while there is no input,
// which g_active.c makes sure of), invulnerable while playing
static void Pzk_SitDown(gentity_t* ent, const gentity_t* opponent)
{
	Pzk_Face(ent, opponent);
	if (ent->client->ps.weapon == WP_SABER && ent->client->ps.saberHolstered != 2)
	{
		G_Sound(ent, CHAN_WEAPON, ent->client->saber[0].soundOff);
		ent->client->ps.saberHolstered = 2;
	}
	VectorClear(ent->client->ps.velocity);
	NPC_SetAnim(ent, SETANIM_BOTH, BOTH_MEDITATE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	pzkClientHadGod[ent->s.number] = ent->flags & FL_GODMODE ? 1 : 0;
	ent->flags |= FL_GODMODE;
}

// Stand up again, no longer invulnerable
static void Pzk_StandUp(gentity_t* ent)
{
	if (!pzkClientHadGod[ent->s.number])
	{
		ent->flags &= ~FL_GODMODE;
	}
	pzkClientHadGod[ent->s.number] = 0;
	if (ent->client->ps.legsAnim == BOTH_MEDITATE && ent->health > 0)
	{
		NPC_SetAnim(ent, SETANIM_BOTH, BOTH_MEDITATE_END, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	}
}

// The bot of a match gets up and goes back to his business (the AI may go on with his name)
static void Pzk_ReleaseBot(const int index)
{
	const int bot = pzkGameBot[index] - 1;
	gentity_t* ent = NULL;

	pzkGameBot[index] = 0;
	pzkBotSitAt[index] = 0;
	if (bot < 0 || bot >= MAX_CLIENTS)
	{
		return;
	}
	pzkBotGame[bot] = 0;
	ent = &g_entities[bot];
	if (ent->inuse && ent->client)
	{
		Pzk_StandUp(ent);
	}
	pzkClientHadGod[bot] = 0;
}

static void Pzk_HostSend(pzkGame_t* g, const int pid, const char* text)
{
	const int clientNum = g->hostData[pid - 1];
	if (clientNum >= 0 && clientNum < MAX_CLIENTS)
	{
		trap->SendServerCommand(clientNum, va("pzk %s", text));
	}
}

static void Pzk_HostFinish(pzkGame_t* g, const int winnerPid)
{
	char winnerName[64] = { 0 };
	int pid = 0;

	winnerName[0] = 0;
	if (winnerPid)
	{
		Q_strncpyz(winnerName, g->players[winnerPid - 1].name, sizeof(winnerName));
	}

	for (pid = 1; pid <= 2; pid++)
	{
		const int clientNum = g->hostData[pid - 1];
		gentity_t* ent = NULL;
		if (clientNum < 0 || clientNum >= MAX_CLIENTS)
		{
			continue;
		}
		pzkClientGame[clientNum] = 0;
		pzkClientPid[clientNum] = 0;
		ent = &g_entities[clientNum];
		if (ent->inuse && ent->client)
		{
			Pzk_StandUp(ent);
			if (winnerPid)
			{
				Pzk_Print(clientNum, va("^5Pazaak:^7 %s^7 wins the match.", winnerName));
			}
			else
			{
				Pzk_Print(clientNum, "^5Pazaak:^7 the match was called off.");
			}
		}
		pzkClientHadGod[clientNum] = 0;
	}
	Pzk_ReleaseBot(g - pzkGames);
	pzkStartAt[g - pzkGames] = 0;
	g->hostData[0] = g->hostData[1] = -1;
}

static int Pzk_FreeGame(void)
{
	int i = 0;
	for (i = 0; i < MAX_CLIENTS; i++)
	{
		if (!pzkGames[i].inUse)
		{
			return i;
		}
	}
	return -1;
}

// The entity in the player's crosshair (up to PZK_LOOK_RANGE away)
static gentity_t* Pzk_LookTarget(gentity_t* ent)
{
	vec3_t start = { 0 }, end = { 0 }, fwd = { 0 };
	trace_t tr = { 0 };

	VectorCopy(ent->client->ps.origin, start);
	start[2] += ent->client->ps.viewheight;
	AngleVectors(ent->client->ps.viewangles, fwd, NULL, NULL);
	VectorMA(start, PZK_LOOK_RANGE, fwd, end);
	trap->Trace(&tr, start, NULL, NULL, end, ent->s.number, MASK_SHOT, qfalse, 0, 0);
	if (tr.entityNum >= ENTITYNUM_MAX_NORMAL || tr.entityNum == ent->s.number)
	{
		return NULL;
	}
	return &g_entities[tr.entityNum];
}

// A cutscene of a singleplayer mission runs (coop): camera, a script holding the players, or a video
static qboolean Pzk_InCutscene(void)
{
	return in_camera || player_locked || inGameCinematic ? qtrue : qfalse;
}

// An NPC who is after the player is close by (the match would make him a sitting, invulnerable target)
static qboolean Pzk_EnemyNear(const gentity_t* ent)
{
	// static: too big for the stack (C6262); filled by EntitiesInBox before it is read
	static int list[MAX_GENTITIES];
	vec3_t mins = { 0 }, maxs = { 0 };
	int i = 0, num = 0;

	for (i = 0; i < 3; i++)
	{
		mins[i] = ent->r.currentOrigin[i] - PZK_ENEMY_RANGE;
		maxs[i] = ent->r.currentOrigin[i] + PZK_ENEMY_RANGE;
	}
	num = trap->EntitiesInBox(mins, maxs, list, MAX_GENTITIES);
	for (i = 0; i < num; i++)
	{
		const gentity_t* other = &g_entities[list[i]];
		if (other != ent && other->inuse && other->client && other->NPC && other->health > 0 && other->enemy == ent
			&& trap->InPVS(other->r.currentOrigin, ent->r.currentOrigin))
		{
			return qtrue;
		}
	}
	return qfalse;
}

// Why the player can't start a match now (NULL: he can)
static const char* Pzk_BusyReason(const gentity_t* ent)
{
	const playerState_t* ps = &ent->client->ps;

	if (Pzk_InCutscene())
	{
		return "A cutscene is playing.";
	}
	if (level.intermissiontime)
	{
		return "The round is over.";
	}
	if (ps->duelInProgress)
	{
		return "Not during a duel.";
	}
	if (ps->m_iVehicleNum)
	{
		return "Not while riding a vehicle.";
	}
	if (ps->emplacedIndex || ps->viewEntity > 0 && ps->viewEntity < ENTITYNUM_WORLD)
	{
		return "Not while controlling something else.";
	}
	if (ps->eFlags2 & EF2_HELD_BY_MONSTER || ps->fd.forceGripBeingGripped > level.time
		|| ps->saberLockTime > level.time || PM_InKnockDown(ps))
	{
		return "Not in the middle of a fight.";
	}
	if (ps->groundEntityNum == ENTITYNUM_NONE || ent->waterlevel >= 2)
	{
		return pzkNoGround;
	}
	if (Pzk_EnemyNear(ent))
	{
		return "Enemies are nearby.";
	}
	return NULL;
}

// Why a bot can't sit in for the AI now (NULL: he can). Bots hop about a lot: one in the air still
// accepts, he sits down once he lands.
static const char* Pzk_BotBusy(const gentity_t* bot)
{
	const char* busy = Pzk_BusyReason(bot);
	return busy == pzkNoGround && bot->waterlevel < 2 ? NULL : busy;
}

// A bot who is fighting someone other than the challenger turns the challenge down
static qboolean Pzk_BotFighting(const gentity_t* bot, const gentity_t* challenger)
{
	const int enemy = Bot_CurrentEnemy(bot->s.number);
	const gentity_t* e = NULL;

	if (enemy < 0 || enemy >= ENTITYNUM_MAX_NORMAL || enemy == challenger->s.number)
	{
		return qfalse;
	}
	e = &g_entities[enemy];
	return e->inuse && e->health > 0 && Distance(e->r.currentOrigin, bot->r.currentOrigin) < PZK_BOT_FIGHT_RANGE
		? qtrue : qfalse;
}

static void Pzk_Unavailable(const int clientNum, const char* reason)
{
	trap->SendServerCommand(clientNum, va("cp \"Pazaak is unavailable at this time.\n%s\"", reason ? reason : ""));
}

static qboolean Pzk_CanPlay(gentity_t* ent, const qboolean tell)
{
	if (!ent || !ent->inuse || !ent->client || ent->client->pers.connected != CON_CONNECTED)
	{
		return qfalse;
	}
	if (ent->client->sess.sessionTeam == TEAM_SPECTATOR || ent->health <= 0
		|| ent->client->ps.stats[STAT_HEALTH] <= 0 || ent->client->ps.pm_type == PM_DEAD
		|| ent->client->ps.pm_type == PM_SPECTATOR || ent->client->tempSpectate >= level.time) // waiting to respawn
	{
		if (tell)
		{
			Pzk_Unavailable(ent->s.number, "");
		}
		return qfalse;
	}
	return qtrue;
}

// How long the sitting down takes (the length of BOTH_MEDITATE, which then holds its last frame)
static int Pzk_SitTime(const gentity_t* ent)
{
	const int t = ent->client->ps.legsAnim == BOTH_MEDITATE ? ent->client->ps.legsTimer : 0;
	return t >= 300 && t <= 4000 ? t : PZK_SIT_TIME;
}

// p2: the other player, or NULL for the AI (with aiName; bot: the bot who sits in for it)
static void Pzk_StartMatch(gentity_t* p1, gentity_t* p2, const char* aiName, gentity_t* bot)
{
	int cards[PZK_NUM_SIDECARDS] = { 0 };
	int aiDeck[PZK_SIDEDECK_SIZE] = { 0 };
	const int index = Pzk_FreeGame();
	pzkGame_t* g = NULL;
	int sit = 0;

	if (index < 0)
	{
		Pzk_Print(p1->s.number, "^5Pazaak:^7 too many matches at once, try again later.");
		return;
	}
	g = &pzkGames[index];
	Pzk_Init(g, Pzk_HostSend, Pzk_HostFinish, (unsigned int)(level.time * 2654435761u) ^ (unsigned int)rand());
	g->hostData[0] = p1->s.number;
	g->hostData[1] = p2 ? p2->s.number : -1;

	Pzk_DefaultCards(cards);
	Pzk_SetPlayer(g, 1, p1->client->pers.netname, 0);
	Pzk_SetCards(g, 1, cards);
	if (p2)
	{
		Pzk_SetPlayer(g, 2, p2->client->pers.netname, 0);
		Pzk_SetCards(g, 2, cards);
	}
	else
	{
		Pzk_SetPlayer(g, 2, aiName && aiName[0] ? aiName : "AI", 1);
		Pzk_SetCards(g, 2, cards);
		Pzk_DefaultAISideDeck(aiDeck);
		Pzk_SetSideDeck(g, 2, aiDeck);
	}
	Pzk_ShowCardSelection(g, 1);

	pzkClientGame[p1->s.number] = index + 1;
	pzkClientPid[p1->s.number] = 1;
	Pzk_SitDown(p1, p2 ? p2 : bot);
	sit = Pzk_SitTime(p1);
	if (p2)
	{
		pzkClientGame[p2->s.number] = index + 1;
		pzkClientPid[p2->s.number] = 2;
		Pzk_SitDown(p2, p1);
		if (Pzk_SitTime(p2) > sit)
		{
			sit = Pzk_SitTime(p2);
		}
	}
	else if (bot)
	{
		pzkGameBot[index] = bot->s.number + 1;
		pzkBotGame[bot->s.number] = index + 1;
		if (bot->client->ps.groundEntityNum == ENTITYNUM_NONE)
		{
			// in the air: his AI stops now, he sits once he lands (G_Pazaak_RunFrame)
			pzkBotSitAt[index] = level.time;
		}
		else
		{
			Pzk_SitDown(bot, p1);
			if (Pzk_SitTime(bot) > sit)
			{
				sit = Pzk_SitTime(bot);
			}
		}
	}

	// The boards open once they sit (G_Pazaak_RunFrame): BOTH_MEDITATE is the sitting down, then it holds
	pzkStartAt[index] = level.time + sit;
}

// Whether a challenge to this client is still open
static qboolean Pzk_HasChallenge(const int clientNum)
{
	return pzkChallenger[clientNum] && level.time - pzkChallengeTime[clientNum] < PZK_CHALLENGE_TIME ? qtrue : qfalse;
}

static void Pzk_Answer(gentity_t* ent, const qboolean accept);

static void Pzk_Challenge(gentity_t* ent)
{
	gentity_t* target = NULL;
	const char* busy = NULL;
	const char* aiName = "AI";

	if (!Pzk_CanPlay(ent, qtrue))
	{
		return;
	}
	if (G_Pazaak_IsPlaying(ent->s.number))
	{
		Pzk_Print(ent->s.number, "^5Pazaak:^7 you are already playing.");
		return;
	}
	if (Pzk_HasChallenge(ent->s.number))
	{
		// Somebody challenged him: his Play Pazaak key accepts
		Pzk_Answer(ent, qtrue);
		return;
	}
	busy = Pzk_BusyReason(ent);
	if (busy)
	{
		Pzk_Unavailable(ent->s.number, busy);
		return;
	}

	target = Pzk_LookTarget(ent);
	if (target && target->client && Distance(ent->r.currentOrigin, target->r.currentOrigin) > PZK_CHALLENGE_RANGE)
	{
		// Somebody in the crosshair, but too far away to sit down with
		const char* name = target->s.number < MAX_CLIENTS ? target->client->pers.netname
			: target->fullName && target->fullName[0] ? target->fullName : "He";
		trap->SendServerCommand(ent->s.number, va("cp \"%s^7 is too far away.\nYou must be closer to challenge someone to Pazaak.\"", name));
		return;
	}
	if (target && target->client && target->s.number < MAX_CLIENTS && !(target->r.svFlags & SVF_BOT))
	{
		// 3. Another player: challenge him, he answers with his own Play Pazaak key
		if (!Pzk_CanPlay(target, qfalse) || G_Pazaak_IsPlaying(target->s.number) || Pzk_BusyReason(target))
		{
			Pzk_Print(ent->s.number, va("^5Pazaak:^7 %s^7 is busy and cannot respond. Try later.", target->client->pers.netname));
			return;
		}
		if (Pzk_HasChallenge(target->s.number) && pzkChallenger[target->s.number] != ent->s.number + 1)
		{
			Pzk_Print(ent->s.number, va("^5Pazaak:^7 %s^7 has already been challenged, ask again later.", target->client->pers.netname));
			return;
		}
		pzkChallenger[target->s.number] = ent->s.number + 1;
		pzkChallengeTime[target->s.number] = level.time;
		Pzk_Print(ent->s.number, va("^5Pazaak:^7 You have challenged %s^7 to a Pazaak game.", target->client->pers.netname));
		trap->SendServerCommand(ent->s.number, va("cp \"You have challenged %s^7 to a Pazaak game.\nWaiting for an answer...\"", target->client->pers.netname));
		trap->SendServerCommand(target->s.number, va("cp \"You have been challenged to a Pazaak game by %s^7\nPress your Play Pazaak key to accept.\"", ent->client->pers.netname));
		Pzk_Print(target->s.number, va("^5Pazaak:^7 You have been challenged to a Pazaak game by %s^7. Press your Play Pazaak key to accept, or type ^3/pazaak decline^7.", ent->client->pers.netname));
		return;
	}
	if (target && target->client && target->s.number < MAX_CLIENTS)
	{
		// 2. A bot: he accepts and sits down with you, the AI plays with his name
		if (!Pzk_CanPlay(target, qfalse) || G_Pazaak_IsPlaying(target->s.number) || Pzk_BotBusy(target)
			|| Pzk_BotFighting(target, ent))
		{
			Pzk_Print(ent->s.number, va("^5Pazaak:^7 %s^7 is busy and cannot respond. Try later.", target->client->pers.netname));
			return;
		}
		Pzk_Print(ent->s.number, va("^5Pazaak:^7 You have challenged %s^7 to a Pazaak game. %s^7 accepts.", target->client->pers.netname, target->client->pers.netname));
		trap->SendServerCommand(ent->s.number, va("cp \"You have challenged %s^7 to a Pazaak game.\n%s^7 accepts.\"", target->client->pers.netname, target->client->pers.netname));
		Pzk_StartMatch(ent, NULL, target->client->pers.netname, target);
		return;
	}
	if (target && target->client)
	{
		// An NPC lends his name to the AI
		if (target->fullName && target->fullName[0])
		{
			aiName = target->fullName;
		}
		else if (target->NPC_type && target->NPC_type[0])
		{
			aiName = target->NPC_type;
		}
	}
	// 1. Nobody (or an NPC): the AI
	Pzk_StartMatch(ent, NULL, aiName, NULL);
}

static void Pzk_Answer(gentity_t* ent, const qboolean accept)
{
	const int challenger = pzkChallenger[ent->s.number] - 1;
	gentity_t* other = NULL;
	const char* busy = NULL;

	if (!Pzk_HasChallenge(ent->s.number) || challenger < 0)
	{
		pzkChallenger[ent->s.number] = 0;
		Pzk_Print(ent->s.number, "^5Pazaak:^7 nobody challenged you.");
		return;
	}
	pzkChallenger[ent->s.number] = 0;
	other = &g_entities[challenger];

	if (!accept)
	{
		Pzk_Print(ent->s.number, "^5Pazaak:^7 challenge declined.");
		if (other->inuse && other->client)
		{
			Pzk_Print(challenger, va("^5Pazaak:^7 %s^7 declined your challenge.", ent->client->pers.netname));
			trap->SendServerCommand(challenger, va("cp \"%s^7 declined your Pazaak challenge.\"", ent->client->pers.netname));
		}
		return;
	}
	if (!Pzk_CanPlay(ent, qtrue) || G_Pazaak_IsPlaying(ent->s.number))
	{
		return;
	}
	busy = Pzk_BusyReason(ent);
	if (busy)
	{
		Pzk_Unavailable(ent->s.number, busy);
		return;
	}
	if (!Pzk_CanPlay(other, qfalse) || G_Pazaak_IsPlaying(challenger) || Pzk_BusyReason(other))
	{
		Pzk_Print(ent->s.number, "^5Pazaak:^7 your challenger can't play now.");
		return;
	}
	if (Distance(ent->r.currentOrigin, other->r.currentOrigin) > PZK_ACCEPT_RANGE)
	{
		// They moved apart since the challenge
		trap->SendServerCommand(ent->s.number, va("cp \"%s^7 is too far away.\nYou must be closer to play Pazaak.\"", other->client->pers.netname));
		trap->SendServerCommand(challenger, va("cp \"%s^7 is too far away.\nYou must be closer to play Pazaak.\"", ent->client->pers.netname));
		return;
	}
	Pzk_Print(challenger, va("^5Pazaak:^7 %s^7 accepts your challenge.", ent->client->pers.netname));
	Pzk_StartMatch(other, ent, NULL, NULL);
}

// Returns qtrue if the command was ours
qboolean G_Pazaak_ClientCommand(gentity_t* ent, const char* cmd)
{
	if (Shop_ClientCommand(ent, cmd))
	{
		return qtrue; // shop, shopbuy, shoptalk, shopcredits
	}
	if (!Q_stricmp(cmd, "pazaak"))
	{
		char arg[MAX_TOKEN_CHARS] = { 0 };
		trap->Argv(1, arg, sizeof(arg));
		if (!Q_stricmp(arg, "accept"))
		{
			Pzk_Answer(ent, qtrue);
		}
		else if (!Q_stricmp(arg, "decline"))
		{
			Pzk_Answer(ent, qfalse);
		}
		else
		{
			Pzk_Challenge(ent);
		}
		return qtrue;
	}
	if (!Q_stricmp(cmd, "~pzk"))
	{
		static char args[16][64];
		const char* argv[16] = { 0 };
		const int clientNum = ent->s.number;
		int argc = 0, i = 0;

		if (!pzkClientGame[clientNum])
		{
			return qtrue;
		}
		argc = trap->Argc() - 1;
		if (argc > 16)
		{
			argc = 16;
		}
		for (i = 0; i < argc; i++)
		{
			trap->Argv(i + 1, args[i], sizeof(args[i]));
			argv[i] = args[i];
		}
		Pzk_Command(&pzkGames[pzkClientGame[clientNum] - 1], pzkClientPid[clientNum], argc, argv, level.time);
		return qtrue;
	}
	return qfalse;
}

void G_Pazaak_ClientDisconnect(const int clientNum)
{
	int i = 0;
	if (clientNum < 0 || clientNum >= MAX_CLIENTS)
	{
		return;
	}
	Shop_ClientGone(clientNum); // the shop: his gun looks are forgotten (a bot may get this slot)
	Pzk_AskClientGone(clientNum);
	pzkChallenger[clientNum] = 0;
	for (i = 0; i < MAX_CLIENTS; i++)
	{
		if (pzkChallenger[i] == clientNum + 1)
		{
			pzkChallenger[i] = 0;
		}
	}
	if (pzkBotGame[clientNum])
	{
		// The bot of a match left: the AI goes on without him
		pzkGameBot[pzkBotGame[clientNum] - 1] = 0;
		pzkBotGame[clientNum] = 0;
		pzkClientHadGod[clientNum] = 0;
	}
	if (pzkClientGame[clientNum])
	{
		pzkGame_t* g = &pzkGames[pzkClientGame[clientNum] - 1];
		const int pid = pzkClientPid[clientNum];
		g->hostData[pid - 1] = -1; // nothing more to send to him
		pzkClientGame[clientNum] = 0;
		pzkClientPid[clientNum] = 0;
		pzkClientHadGod[clientNum] = 0;
		if (pzkStartAt[g - pzkGames])
		{
			Pzk_Abort(g); // not started yet
			return;
		}
		Pzk_PlayerGone(g, pid, level.time);
	}
}

// Challenges nobody answered in time
static void Pzk_ExpireChallenges(void)
{
	int i = 0;
	for (i = 0; i < MAX_CLIENTS; i++)
	{
		const int challenger = pzkChallenger[i] - 1;
		if (challenger < 0 || Pzk_HasChallenge(i))
		{
			continue;
		}
		pzkChallenger[i] = 0;
		if (g_entities[challenger].inuse && g_entities[challenger].client && g_entities[i].inuse && g_entities[i].client)
		{
			Pzk_Print(challenger, va("^5Pazaak:^7 %s^7 did not answer your challenge.", g_entities[i].client->pers.netname));
		}
	}
}

void G_Pazaak_RunFrame(void)
{
	const qboolean cutscene = Pzk_InCutscene();
	int i = 0;

	Pzk_ExpireChallenges();
	Pzk_AskFrame();

	for (i = 0; i < MAX_CLIENTS; i++)
	{
		pzkGame_t* g = &pzkGames[i];
		int pid = 0;
		if (!g->inUse)
		{
			continue;
		}
		if (cutscene)
		{
			// A cutscene started (coop): the match is called off, the players stand up and watch it
			for (pid = 1; pid <= 2; pid++)
			{
				const int clientNum = g->hostData[pid - 1];
				if (clientNum >= 0 && clientNum < MAX_CLIENTS)
				{
					Pzk_Unavailable(clientNum, "A cutscene is playing.");
				}
			}
			Pzk_Abort(g);
			continue;
		}
		if (pzkGameBot[i] && !Pzk_CanPlay(&g_entities[pzkGameBot[i] - 1], qfalse))
		{
			// The bot of the match went to spectator (he can't die meanwhile): the AI goes on without him
			Pzk_ReleaseBot(i);
		}
		if (pzkGameBot[i] && pzkBotSitAt[i])
		{
			// The bot accepted in the air: he sits down once he lands (or after a while anyway)
			gentity_t* bot = &g_entities[pzkGameBot[i] - 1];
			if (bot->client->ps.groundEntityNum != ENTITYNUM_NONE || level.time - pzkBotSitAt[i] > 3000)
			{
				pzkBotSitAt[i] = 0;
				Pzk_SitDown(bot, g->hostData[0] >= 0 ? &g_entities[g->hostData[0]] : NULL);
				if (pzkStartAt[i] && pzkStartAt[i] < level.time + Pzk_SitTime(bot))
				{
					pzkStartAt[i] = level.time + Pzk_SitTime(bot);
				}
			}
		}
		if (pzkStartAt[i])
		{
			// A player who died or left for spectator while sitting down: no match
			for (pid = 1; pid <= 2; pid++)
			{
				const int clientNum = g->hostData[pid - 1];
				if (clientNum >= 0 && clientNum < MAX_CLIENTS && !Pzk_CanPlay(&g_entities[clientNum], qfalse))
				{
					break;
				}
			}
			if (pid <= 2)
			{
				Pzk_Abort(g);
				continue;
			}
			// Sitting down: the match starts (and the boards open) when the time is up
			if (level.time >= pzkStartAt[i])
			{
				const char* err = NULL;
				pzkStartAt[i] = 0;
				err = Pzk_StartGame(g, level.time);
				if (err)
				{
					Pzk_Print(g->hostData[0], va("^5Pazaak:^7 could not start (%s).", err));
					g->inUse = 0;
					Pzk_HostFinish(g, 0);
				}
			}
			continue;
		}
		// A player who died or went to spectator leaves the match
		for (pid = 1; pid <= 2 && g->inUse; pid++)
		{
			const int clientNum = g->hostData[pid - 1];
			if (clientNum >= 0 && clientNum < MAX_CLIENTS && g->players[pid - 1].present && !Pzk_CanPlay(&g_entities[clientNum], qfalse))
			{
				trap->SendServerCommand(clientNum, "pzk stop"); // close his board, the core sends him nothing more
				Pzk_PlayerGone(g, pid, level.time);
			}
		}
		if (g->inUse)
		{
			Pzk_Frame(g, level.time);
		}
	}
}

void G_Pazaak_Shutdown(void)
{
	int i = 0;
	for (i = 0; i < MAX_CLIENTS; i++)
	{
		if (pzkGames[i].inUse)
		{
			Pzk_Abort(&pzkGames[i]);
		}
	}
}

/*
===========================================================================
The shop (2026-10-31, DH: buy the SJE guns like pazaak is played; SJE SP + MP, SP twin in code/game/g_pazaak.cpp)

Per player and per map (pers, ClientConnect clears it): credits (start g_shopStartCredits), the owned gun looks
(weapon variants) and grenade types, the look used per weapon. Kills of enemies (players, bots, NPCs; not team mates
or allied NPCs) give g_shopKillCredits times the kills in a row (each within g_shopStreakTime ms, up to
g_shopStreakMax), double for a saber user; dying costs g_shopDeathLoss percent. Bots don't shop.

The menu runs in the UI (ui_pazaak.c shop code). The server talks to it through the "pzk" server command that the
cgame passes on as "uipzk": "pzk shop <open|state> <credits> <owned bits> <equipped bits> "<message>"" and
"pzk talk "<question>" <pazaak allowed>". The UI answers with the client commands shopbuy / shoptalk. Not paused.
Talking: using a friendly NPC asks "Challenge to pazaak" / "Buy items" / "Leave" (g_npcTalk 0 = the old use).
===========================================================================
*/

#define SHOP_MAX_CREDITS	9999999
#define SHOP_PACK			3		// thermals in a grenade pack

static vmCvar_t g_shop, g_shopStartCredits, g_shopKillCredits, g_shopStreakTime, g_shopStreakMax, g_shopDeathLoss,
g_shopAmmoPrice, g_shopBactaPrice, g_npcTalk;
static int shopTalkNPC[MAX_CLIENTS]; // entity number + 1 of the NPC of the open talk question
static int shopIsOpen[MAX_CLIENTS];     // the shop menu is open (it closes when he is attacked)
static int shopOpenDamage[MAX_CLIENTS]; // ps.damageEvent when the shop opened (health was used, but MP health above max ticks down every second)
static int shopNextCheck[MAX_CLIENTS];
static int shopTalkTime[MAX_CLIENTS];   // level.time the talk question opened
static int shopPartner[MAX_CLIENTS];    // client number + 1 of the bot who shows the goods in the open shop
// "wvlooks <client> <hex>" (2026-10-31): the gun look each human player uses per weapon (2 hex digits per weapon number),
// as last sent to everyone; the cgame draws his holstered guns with them (cg_weapons.c CG_WeaponVariantG2)
static char shopLooksSent[MAX_CLIENTS][WP_NUM_WEAPONS * 2 + 1];

// ---------------------------------------------------------------------------------------------------------------
// Holdable items in the shop (2026-11-02, DH): the "Items" tab. A holdable is one item (have it or not), bought like a
// pickup. id = SHOP_ITEM_HOLD + index; one price cvar each. The UI gets "price:count:max,..." in this table's order
// (ui_pazaak.c shopHoldNames). The medpac stays on the Supplies tab.
// ---------------------------------------------------------------------------------------------------------------
#define SHOP_ITEM_HOLD		1100

typedef struct
{
	const char* cvarName;
	const char* defPrice;
	int holdable; // HI_*
	const char* name;
	vmCvar_t price;
} shopHoldable_t;

static shopHoldable_t shopHoldables[] = {
	{ "g_shopPriceSeeker", "400", HI_SEEKER, "seeker drone" },
	{ "g_shopPriceShield", "300", HI_SHIELD, "portable shield" },
	{ "g_shopPriceBigBacta", "350", HI_MEDPAC_BIG, "big bacta" },
	{ "g_shopPriceBinoculars", "100", HI_BINOCULARS, "binoculars" },
	{ "g_shopPriceSentry", "500", HI_SENTRY_GUN, "sentry gun" },
	{ "g_shopPriceJetpack", "800", HI_JETPACK, "jetpack" },
	{ "g_shopPriceHealthDisp", "400", HI_HEALTHDISP, "health dispenser" },
	{ "g_shopPriceAmmoDisp", "400", HI_AMMODISP, "ammo dispenser" },
	{ "g_shopPriceEweb", "700", HI_EWEB, "E-Web" },
	{ "g_shopPriceCloak", "600", HI_CLOAK, "cloak" },
};
#define SHOP_NUM_HOLDABLES	((int)(sizeof(shopHoldables) / sizeof(shopHoldables[0])))

static void G_Shop_Init(void)
{
	trap->Cvar_Register(&g_shop, "g_shop", "1", CVAR_ARCHIVE);
	trap->Cvar_Register(&g_shopStartCredits, "g_shopStartCredits", "1000", CVAR_ARCHIVE);
	trap->Cvar_Register(&g_shopKillCredits, "g_shopKillCredits", "25", CVAR_ARCHIVE);
	trap->Cvar_Register(&g_shopStreakTime, "g_shopStreakTime", "5000", CVAR_ARCHIVE);
	trap->Cvar_Register(&g_shopStreakMax, "g_shopStreakMax", "5", CVAR_ARCHIVE);
	trap->Cvar_Register(&g_shopDeathLoss, "g_shopDeathLoss", "10", CVAR_ARCHIVE);
	trap->Cvar_Register(&g_shopAmmoPrice, "g_shopAmmoPrice", "150", CVAR_ARCHIVE);
	trap->Cvar_Register(&g_shopBactaPrice, "g_shopBactaPrice", "200", CVAR_ARCHIVE);
	{
		int i = 0;
		for (i = 0; i < SHOP_NUM_HOLDABLES; i++)
		{
			trap->Cvar_Register(&shopHoldables[i].price, shopHoldables[i].cvarName, shopHoldables[i].defPrice, CVAR_ARCHIVE);
		}
	}
	trap->Cvar_Register(&g_npcTalk, "g_npcTalk", "1", CVAR_ARCHIVE);
	memset(shopLooksSent, 0, sizeof(shopLooksSent));
	memset(shopTalkTime, 0, sizeof(shopTalkTime));
	memset(shopPartner, 0, sizeof(shopPartner));
}

// The looks a player uses, per weapon number, as "wvlooks" sends them
static void Shop_Looks(const gentity_t* ent, char* out)
{
	int w = 0;
	for (w = 0; w < WP_NUM_WEAPONS; w++)
	{
		int look = w < SHOP_MAX_WEAPONS ? ent->client->pers.shopEquip[w] : 0;
		if (!g_weaponVariants.integer || w == WP_THERMAL || !BG_GetWeaponVariant(look, w))
		{
			look = 0;
		}
		Com_sprintf(out + w * 2, 3, "%02x", look & 0xff);
	}
	out[WP_NUM_WEAPONS * 2] = 0;
}

// A client left: everyone forgets his looks
static void Shop_ClientGone(const int clientNum)
{
	if (clientNum < 0 || clientNum >= MAX_CLIENTS)
	{
		return;
	}
	shopPartner[clientNum] = 0;
	if (!shopLooksSent[clientNum][0])
	{
		return;
	}
	shopLooksSent[clientNum][0] = 0;
	trap->SendServerCommand(-1, va("wvlooks %i", clientNum));
}

// Everyone's looks to everyone: a player who just came in gets the others' (his own goes out from G_Shop_PlayerThink)
static void Shop_SendLooksTo(const gentity_t* ent)
{
	int i = 0;
	for (i = 0; i < MAX_CLIENTS; i++)
	{
		const gentity_t* other = &g_entities[i];
		if (i == ent->s.number || !shopLooksSent[i][0] || !other->inuse || !other->client
			|| other->client->pers.connected != CON_CONNECTED || other->r.svFlags & SVF_BOT)
		{
			continue;
		}
		trap->SendServerCommand(ent->s.number, va("wvlooks %i %s", i, shopLooksSent[i]));
	}
}

static int Shop_Cvar(vmCvar_t* cv)
{
	trap->Cvar_Update(cv);
	return cv->integer;
}

static int Shop_HoldPrice(const int i)
{
	const int p = Shop_Cvar(&shopHoldables[i].price);
	return p > 0 ? p : 0;
}

// "price:count:max,..." for the UI's Items tab
static const char* Shop_HoldList(const gentity_t* ent)
{
	static char list[256];
	int i = 0;

	list[0] = 0;
	for (i = 0; i < SHOP_NUM_HOLDABLES; i++)
	{
		char one[32] = { 0 };
		Com_sprintf(one, sizeof(one), "%s%i:%i:1", i ? "," : "", Shop_HoldPrice(i),
			ent->client->ps.stats[STAT_HOLDABLE_ITEMS] & 1 << shopHoldables[i].holdable ? 1 : 0);
		Q_strcat(list, sizeof(list), one);
	}
	return list;
}

static qboolean Shop_IsHuman(const gentity_t* ent)
{
	return ent && ent->client && ent->s.number < MAX_CLIENTS && !(ent->r.svFlags & SVF_BOT) ? qtrue : qfalse;
}

static qboolean Shop_Owns(const gclient_t* cl, const int v)
{
	return v > 0 && v < MAX_WEAPON_VARIANTS && cl->pers.shopOwned[v >> 5] & 1u << (v & 31) ? qtrue : qfalse;
}

// g_cmds.c (grenade): the player owns this variant (any, with g_shop 0)
qboolean G_Shop_Owns(const gentity_t* ent, const int variant)
{
	if (!ent || !ent->client)
	{
		return qfalse;
	}
	return !Shop_Cvar(&g_shop) || Shop_Owns(ent->client, variant) ? qtrue : qfalse;
}

// Owns it and uses it on its weapon (grenades: the type he throws). Also the weaponvariant cheat (g_cmds.c).
void G_Shop_GiveVariant(gentity_t* ent, const int v)
{
	int weapon = 0;

	if (!ent || !ent->client || v <= 0 || v >= bgNumWeaponVariants)
	{
		return;
	}
	weapon = bgWeaponVariants[v].baseWeapon;
	ent->client->pers.shopOwned[v >> 5] |= 1u << (v & 31);
	if (weapon == WP_THERMAL)
	{
		ent->grenadeKind = v;
	}
	else if (weapon > WP_NONE && weapon < SHOP_MAX_WEAPONS)
	{
		ent->client->pers.shopEquip[weapon] = v;
	}
}

// The weaponvariant cheat with 0: the stock look on this weapon
void G_Shop_EquipStock(gentity_t* ent, const int weapon)
{
	if (!ent || !ent->client)
	{
		return;
	}
	if (weapon == WP_THERMAL)
	{
		ent->grenadeKind = 0;
	}
	else
	{
		const int family = BG_WeaponVariantFamily(weapon);
		if (family > WP_NONE && family < SHOP_MAX_WEAPONS)
		{
			ent->client->pers.shopEquip[family] = 0;
		}
	}
}

static void Shop_AddCredits(gentity_t* ent, const int n)
{
	int* c = &ent->client->pers.shopCredits;
	*c += n;
	if (*c < 0)
	{
		*c = 0;
	}
	else if (*c > SHOP_MAX_CREDITS)
	{
		*c = SHOP_MAX_CREDITS;
	}
}

static const char* Shop_BusyReason(gentity_t* ent);
static void Shop_TalkHint(gentity_t* ent);

// g_weapon.c G_WeaponVariantThink, every frame of a human player: the starting credits, the owned look on the gun in hand,
// the use icon for someone to talk to
void G_Shop_PlayerThink(gentity_t* ent)
{
	gclient_t* cl = ent->client;
	int weapon = 0, want = 0;

	if (!cl)
	{
		return;
	}
	if (!cl->pers.shopInit)
	{
		cl->pers.shopInit = 1;
		cl->pers.shopCredits = Shop_Cvar(&g_shopStartCredits) > 0 ? g_shopStartCredits.integer : 0;
		shopLooksSent[ent->s.number][0] = 0; // a new player in this slot: his looks go out below
		Shop_SendLooksTo(ent);
	}
	{
		// his looks per weapon to everyone when they change (his holstered guns show them)
		char looks[WP_NUM_WEAPONS * 2 + 1] = { 0 };
		Shop_Looks(ent, looks);
		if (strcmp(looks, shopLooksSent[ent->s.number]))
		{
			Q_strncpyz(shopLooksSent[ent->s.number], looks, sizeof(shopLooksSent[0]));
			trap->SendServerCommand(-1, va("wvlooks %i %s", ent->s.number, looks));
		}
	}
	weapon = cl->ps.weapon;
	if (g_weaponVariants.integer && bgNumWeaponVariants > 1 && weapon > WP_NONE && weapon != WP_SABER)
	{
		if (weapon == WP_THERMAL)
		{
			want = ent->grenadeKind;
			if (!BG_GetWeaponVariant(want, WP_THERMAL) || !G_Shop_Owns(ent, want))
			{
				want = 0;
			}
		}
		else
		{
			const int family = BG_WeaponVariantFamily(weapon);
			want = family > WP_NONE && family < SHOP_MAX_WEAPONS ? cl->pers.shopEquip[family] : 0;
			if (!BG_GetWeaponVariant(want, weapon))
			{
				want = 0;
			}
		}
	}
	cl->ps.weaponVariant = want;

	// the shop menu is open: it closes when he gets hurt, or as soon as the pazaak rules would not let it open (an enemy
	// NPC comes for him, a fight, a duel...; a jump doesn't count)
	if (shopIsOpen[ent->s.number] && level.time >= shopNextCheck[ent->s.number])
	{
		const qboolean hurt = ent->health <= 0 || ent->client->ps.damageEvent != shopOpenDamage[ent->s.number] ? qtrue : qfalse;
		const char* busy = Shop_BusyReason(ent);

		if (busy == pzkNoGround)
		{
			busy = NULL;
		}
		shopNextCheck[ent->s.number] = level.time + 500;
		if (hurt || busy)
		{
			shopIsOpen[ent->s.number] = 0;
			trap->SendServerCommand(ent->s.number, "pzk shop close");
			trap->SendServerCommand(ent->s.number, !hurt && busy[0] ? va("cp \"The shop closed.\n%s\"", busy) : "cp \"The shop closed: you are under attack.\"");
		}
		shopOpenDamage[ent->s.number] = ent->client->ps.damageEvent;
	}
	Shop_TalkHint(ent);
}

// g_combat.c player_die: credits for a player's kills, the loss when a player dies
void G_Shop_Died(gentity_t* victim, gentity_t* attacker)
{
	gclient_t* cl = NULL;
	int max = 0, streak = 0, reward = 0;

	if (!Shop_Cvar(&g_shop) || !victim || !victim->client)
	{
		return;
	}
	if (Shop_IsHuman(victim))
	{
		const int loss = victim->client->pers.shopCredits * (Shop_Cvar(&g_shopDeathLoss) > 0 ? g_shopDeathLoss.integer : 0) / 100;
		victim->client->pers.shopStreak = 0;
		if (loss > 0)
		{
			Shop_AddCredits(victim, -loss);
			Pzk_Print(victim->s.number, va("^1-%i credits^7 (killed)", loss));
		}
	}
	if (!Shop_IsHuman(attacker) || attacker == victim || victim->s.NPC_class == CLASS_VEHICLE
		|| Shop_Cvar(&g_shopKillCredits) <= 0)
	{
		return;
	}
	if (OnSameTeam(attacker, victim))
	{
		return; // team mates earn nothing
	}
	if (victim->s.eType == ET_NPC && (victim->client->playerTeam == attacker->client->playerTeam
		|| victim->client->playerTeam == NPCTEAM_NEUTRAL) && victim->enemy != attacker)
	{
		return; // allied NPCs and bystanders neither
	}

	cl = attacker->client;
	max = Shop_Cvar(&g_shopStreakMax) > 1 ? g_shopStreakMax.integer : 1;
	if (cl->pers.shopStreak > 0 && level.time - cl->pers.shopStreakTime <= Shop_Cvar(&g_shopStreakTime)
		&& level.time >= cl->pers.shopStreakTime)
	{
		cl->pers.shopStreak++;
	}
	else
	{
		cl->pers.shopStreak = 1;
	}
	cl->pers.shopStreakTime = level.time;

	streak = cl->pers.shopStreak < max ? cl->pers.shopStreak : max;
	reward = g_shopKillCredits.integer * streak;
	if (BG_HasWeapon(victim->client->ps.stats, WP_SABER))
	{
		reward *= 2; // a saber user
	}
	Shop_AddCredits(attacker, reward);
	if (cl->pers.shopStreak > 1)
	{
		Pzk_Print(attacker->s.number, va("^3+%i credits^7 (%i kills in a row)", reward, cl->pers.shopStreak));
	}
	else
	{
		Pzk_Print(attacker->s.number, va("^3+%i credits", reward));
	}
}

// Why this player can't shop now (NULL: he can)
static const char* Shop_BusyReason(gentity_t* ent)
{
	const char* busy = NULL;

	if (!Pzk_CanPlay(ent, qfalse))
	{
		return "";
	}
	if (G_Pazaak_IsPlaying(ent->s.number))
	{
		return "You are playing pazaak.";
	}
	busy = Pzk_BusyReason(ent);
	return busy; // the pazaak rules (DH 2026-11-02: the shop's are the same, solid ground too)
}

// What the UI shows: "pzk shop <what> <credits> <owned bits> <equipped bits> "<message>"" (64 hex digits each)
static void Shop_Send(const gentity_t* ent, const char* what, const char* message)
{
	const gclient_t* cl = ent->client;
	unsigned int equipped[SHOP_OWNED_WORDS] = { 0 };
	char owned[SHOP_OWNED_WORDS * 8 + 1] = { 0 }, equip[SHOP_OWNED_WORDS * 8 + 1] = { 0 };
	char msg[128] = { 0 };
	char* q = NULL;
	int i = 0;

	// first: the caller's message is often a va() string, and the va() calls below write over it
	Q_strncpyz(msg, message ? message : "", sizeof(msg));
	memset(equipped, 0, sizeof(equipped));
	for (i = 0; i < SHOP_MAX_WEAPONS; i++)
	{
		const int v = cl->pers.shopEquip[i];
		if (v > 0 && v < MAX_WEAPON_VARIANTS)
		{
			equipped[v >> 5] |= 1u << (v & 31);
		}
	}
	if (ent->grenadeKind > 0 && ent->grenadeKind < MAX_WEAPON_VARIANTS)
	{
		equipped[ent->grenadeKind >> 5] |= 1u << (ent->grenadeKind & 31);
	}
	owned[0] = equip[0] = 0;
	for (i = 0; i < SHOP_OWNED_WORDS; i++)
	{
		Q_strcat(owned, sizeof(owned), va("%08x", (unsigned int)cl->pers.shopOwned[i]));
		Q_strcat(equip, sizeof(equip), va("%08x", equipped[i]));
	}
	for (q = msg; *q; q++)
	{
		if (*q == '"')
		{
			*q = '\'';
		}
	}
	trap->SendServerCommand(ent->s.number, va("pzk shop %s %i %s %s %i %i \"%s\" \"%s\"", what, cl->pers.shopCredits, owned, equip,
		Shop_Cvar(&g_shopAmmoPrice) > 0 ? g_shopAmmoPrice.integer : 0, Shop_Cvar(&g_shopBactaPrice) > 0 ? g_shopBactaPrice.integer : 0, msg, Shop_HoldList(ent)));
}

static void Shop_Open(gentity_t* ent, const char* message)
{
	const char* busy = NULL;

	shopPartner[ent->s.number] = 0; // Shop_TalkAnswer sets the bot after
	if (!Shop_Cvar(&g_shop))
	{
		Pzk_Print(ent->s.number, "The shop is switched off (g_shop 0).");
		return;
	}
	busy = Shop_BusyReason(ent);
	if (busy)
	{
		trap->SendServerCommand(ent->s.number, va("cp \"The shop is unavailable at this time.\n%s\"", busy));
		return;
	}
	Shop_Send(ent, "open", message);
	shopIsOpen[ent->s.number] = 1;
	shopOpenDamage[ent->s.number] = ent->client->ps.damageEvent;
	shopNextCheck[ent->s.number] = level.time + 500;
}

// The ammo of every gun he carries, to the full (qfalse: nothing to fill)
static qboolean Shop_FillAmmo(gentity_t* ent)
{
	qboolean filled = qfalse;
	playerState_t* ps = &ent->client->ps;
	int w = 0;

	for (w = WP_NONE + 1; w < WP_NUM_WEAPONS; w++)
	{
		int a = 0;
		if (w == WP_SABER || w == WP_MELEE || w == WP_STUN_BATON || !BG_HasWeapon(ps->stats, w))
		{
			continue;
		}
		a = weaponData[w].ammoIndex;
		if (a <= AMMO_NONE || a >= AMMO_MAX || a == AMMO_FORCE)
		{
			continue;
		}
		if (ps->ammo[a] < ammoData[a].max)
		{
			ps->ammo[a] = ammoData[a].max;
			filled = qtrue;
		}
	}
	return filled;
}

// A holdable item from the Items tab (index into shopHoldables)
static void Shop_BuyHoldable(gentity_t* ent, const int i)
{
	gclient_t* cl = ent->client;
	const shopHoldable_t* h = &shopHoldables[i];
	const int price = Shop_HoldPrice(i);

	if (cl->pers.shopCredits < price)
	{
		Shop_Send(ent, "state", va("You need %i credits for the %s.", price, h->name));
		return;
	}
	if (cl->ps.stats[STAT_HOLDABLE_ITEMS] & 1 << h->holdable)
	{
		Shop_Send(ent, "state", va("You already carry the %s.", h->name));
		return;
	}
	cl->ps.stats[STAT_HOLDABLE_ITEMS] |= 1 << h->holdable;
	if (!cl->ps.stats[STAT_HOLDABLE_ITEM])
	{
		cl->ps.stats[STAT_HOLDABLE_ITEM] = BG_GetItemIndexByTag(h->holdable, IT_HOLDABLE);
	}
	Shop_AddCredits(ent, -price);
	Shop_Send(ent, "state", va("Bought the %s.", h->name));
}

static void Shop_Buy(gentity_t* ent, const int item)
{
	gclient_t* cl = ent->client;
	const weaponVariant_t* wv = NULL;
	int weapon = 0, price = 0;

	if (!Shop_Cvar(&g_shop) || Shop_BusyReason(ent))
	{
		return;
	}
	if (item >= SHOP_ITEM_HOLD && item < SHOP_ITEM_HOLD + SHOP_NUM_HOLDABLES)
	{
		Shop_BuyHoldable(ent, item - SHOP_ITEM_HOLD);
		return;
	}
	if (item == SHOP_ITEM_AMMO)
	{
		price = Shop_Cvar(&g_shopAmmoPrice) > 0 ? g_shopAmmoPrice.integer : 0;
		if (cl->pers.shopCredits < price)
		{
			Shop_Send(ent, "state", va("You need %i credits for an ammo refill.", price));
			return;
		}
		if (!Shop_FillAmmo(ent))
		{
			Shop_Send(ent, "state", "Your ammo is full.");
			return;
		}
		Shop_AddCredits(ent, -price);
		Shop_Send(ent, "state", "Ammo refilled.");
		return;
	}
	if (item == SHOP_ITEM_BACTA)
	{
		price = Shop_Cvar(&g_shopBactaPrice) > 0 ? g_shopBactaPrice.integer : 0;
		if (cl->pers.shopCredits < price)
		{
			Shop_Send(ent, "state", va("You need %i credits for a medpac.", price));
			return;
		}
		if (cl->ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_MEDPAC)
		{
			Shop_Send(ent, "state", "You already carry a medpac.");
			return;
		}
		cl->ps.stats[STAT_HOLDABLE_ITEMS] |= 1 << HI_MEDPAC;
		if (!cl->ps.stats[STAT_HOLDABLE_ITEM])
		{
			cl->ps.stats[STAT_HOLDABLE_ITEM] = BG_GetItemIndexByTag(HI_MEDPAC, IT_HOLDABLE);
		}
		Shop_AddCredits(ent, -price);
		Shop_Send(ent, "state", "Bought a medpac.");
		return;
	}
	if (item <= 0 || item >= bgNumWeaponVariants)
	{
		return;
	}

	wv = &bgWeaponVariants[item];
	weapon = wv->baseWeapon;
	price = BG_WeaponVariantPrice(item);
	if (weapon <= WP_NONE || weapon >= SHOP_MAX_WEAPONS || weapon >= WP_NUM_WEAPONS || weapon == WP_SABER)
	{
		return;
	}
	if (weapon == WP_THERMAL)
	{
		// a pack of grenades of that type
		const int a = weaponData[WP_THERMAL].ammoIndex;
		if (cl->pers.shopCredits < price)
		{
			Shop_Send(ent, "state", va("You need %i credits for %s.", price, wv->displayName));
			return;
		}
		if (BG_HasWeapon(cl->ps.stats, WP_THERMAL) && cl->ps.ammo[a] >= ammoData[a].max && Shop_Owns(cl, item))
		{
			Shop_Send(ent, "state", "You can't carry more grenades.");
			return;
		}
		Shop_AddCredits(ent, -price);
		G_Shop_GiveVariant(ent, item);
		BG_GiveWeapon(cl->ps.stats, WP_THERMAL);
		G_AddEvent(ent, EV_WEAPINVCHANGE, cl->ps.stats[STAT_WEAPONS]);
		Add_Ammo(ent, a, SHOP_PACK);
		Shop_Send(ent, "state", va("Bought %i x %s.", SHOP_PACK, wv->displayName));
		return;
	}
	if (Shop_Owns(cl, item) && BG_HasWeapon(cl->ps.stats, weapon))
	{
		// owned, and he has the gun: put the look on again, free
		G_Shop_GiveVariant(ent, item);
		Shop_Send(ent, "state", va("Using the %s.", wv->displayName));
		return;
	}
	if (cl->pers.shopCredits < price)
	{
		Shop_Send(ent, "state", va("You need %i credits for the %s.", price, wv->displayName));
		return;
	}
	Shop_AddCredits(ent, -price);
	G_Shop_GiveVariant(ent, item);
	BG_GiveWeapon(cl->ps.stats, weapon);
	G_AddEvent(ent, EV_WEAPINVCHANGE, cl->ps.stats[STAT_WEAPONS]);
	{
		const int a = weapon > WP_NONE && weapon < WP_NUM_WEAPONS ? weaponData[weapon].ammoIndex : AMMO_NONE;
		if (a > AMMO_NONE && a < AMMO_MAX && cl->ps.ammo[a] < ammoData[a].max / 2)
		{
			cl->ps.ammo[a] = ammoData[a].max / 2;
		}
	}
	Shop_Send(ent, "state", va("Bought the %s.", wv->displayName));
}

// g_items.c Pickup_Weapon: a gun dropped by someone carries his look (s.weaponVariant): the player owns it now
void G_Shop_PickupWeapon(gentity_t* player, const gentity_t* item)
{
	int v = 0, weapon = 0;
	qboolean had = qfalse;

	if (!Shop_IsHuman(player) || !item || !item->item || !Shop_Cvar(&g_shop))
	{
		return;
	}
	v = item->s.weaponVariant;
	weapon = item->item->giTag;
	if (weapon == WP_THERMAL || !BG_GetWeaponVariant(v, weapon))
	{
		return;
	}
	had = Shop_Owns(player->client, v);
	G_Shop_GiveVariant(player, v);
	if (!had)
	{
		Pzk_Print(player->s.number, va("^3You picked up the %s.", bgWeaponVariants[v].displayName));
	}
}

// Classes that don't talk (droids, animals, monsters, vehicles)
static qboolean Shop_SilentClass(const int c)
{
	switch (c)
	{
	case CLASS_VEHICLE:
	case CLASS_GONK:
	case CLASS_MOUSE:
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_PROBE:
	case CLASS_SEEKER:
	case CLASS_REMOTE:
	case CLASS_SENTRY:
	case CLASS_INTERROGATOR:
	case CLASS_MARK1:
	case CLASS_MARK2:
	case CLASS_ATST:
	case CLASS_RANCOR:
	case CLASS_WAMPA:
	case CLASS_SAND_CREATURE:
	case CLASS_HOWLER:
	case CLASS_MINEMONSTER:
	case CLASS_SWAMP:
		return qtrue;
	default:
		return qfalse;
	}
}

// The talk question with this NPC or bot would open now. The one check for the use icon (Shop_TalkHint) and the use key
// (G_Shop_TryTalk), so the icon only shows when the talk opens (DH 2026-11-02): the player's pazaak rules (no fight, no
// enemy close, solid ground...: Shop_BusyReason) and the other one's pazaak challenge rules: an NPC on the player's team
// (or neutral) who is alive, not fighting and not busy (SP Pzk_NPCBusy); a bot on the player's team, or in a game
// without teams any bot the pazaak challenge takes (not playing, not busy, not fighting someone else, not after him).
static qboolean Shop_CanTalk(gentity_t* player, gentity_t* other)
{
	if (!Shop_Cvar(&g_npcTalk) || !Shop_IsHuman(player) || !other || other == player || !other->inuse || !other->client
		|| other->health <= 0 || other->client->ps.pm_type == PM_DEAD || Shop_BusyReason(player))
	{
		return qfalse;
	}
	// (2026-12-21) Missions: not with someone who is down, nor next to one, nor while USE is still held after a revive -
	// USE revives then (held; the talk menu took the key: next to t2_rancor's downed prisoners "buy / pazaak" came up)
	if (G_MissionIsDowned(other->s.number) || G_MissionUseIsRevive(player))
	{
		return qfalse;
	}
	if (other->s.eType == ET_NPC)
	{
		if (!other->NPC || other->client->playerTeam != player->client->playerTeam && other->client->playerTeam != NPCTEAM_NEUTRAL)
		{
			return qfalse;
		}
		if (other->NPC->scriptFlags & SCF_NO_RESPONSE || other->r.svFlags & SVF_ICARUS_FREEZE || other->enemy && other->enemy->health > 0
			|| Shop_SilentClass(other->client->NPC_class))
		{
			return qfalse;
		}
		if (other->client->ps.groundEntityNum == ENTITYNUM_NONE || other->waterlevel >= 2 || other->client->ps.m_iVehicleNum)
		{
			return qfalse; // busy and cannot respond
		}
		return qtrue;
	}
	if (other->s.number < MAX_CLIENTS && other->r.svFlags & SVF_BOT)
	{
		if (level.gametype >= GT_TEAM && !OnSameTeam(player, other))
		{
			return qfalse;
		}
		if (!Pzk_CanPlay(other, qfalse) || G_Pazaak_IsPlaying(other->s.number) || Pzk_BotBusy(other) || Pzk_BotFighting(other, player)
			|| Bot_CurrentEnemy(other->s.number) == player->s.number)
		{
			return qfalse;
		}
		return qtrue;
	}
	return qfalse;
}

// Who the player would use: TryUse's trace (g_utils.c, USE_DISTANCE 64 from the eyes)
static gentity_t* Shop_UseTarget(const gentity_t* ent)
{
	trace_t tr = { 0 };
	vec3_t src = { 0 }, dest = { 0 }, fwd = { 0 };

	VectorCopy(ent->client->ps.origin, src);
	src[2] += ent->client->ps.viewheight;
	AngleVectors(ent->client->ps.viewangles, fwd, NULL, NULL);
	VectorMA(src, 64.0f, fwd, dest);
	trap->Trace(&tr, src, vec3_origin, vec3_origin, dest, ent->s.number,
		MASK_OPAQUE | CONTENTS_SOLID | CONTENTS_BODY | CONTENTS_ITEM | CONTENTS_CORPSE, qfalse, 0, 0);
	if (tr.fraction == 1.0f || tr.entityNum >= ENTITYNUM_MAX_NORMAL)
	{
		return NULL;
	}
	return &g_entities[tr.entityNum];
}

// The use icon (cgame CG_DrawTalkHint): FLAG_TALKHINT in ps.userInt3 while the one he faces can be talked to
static void Shop_TalkHint(gentity_t* ent)
{
	if (Shop_Cvar(&g_npcTalk) && !shopTalkNPC[ent->s.number] && !shopIsOpen[ent->s.number]
		&& Shop_CanTalk(ent, Shop_UseTarget(ent)))
	{
		ent->client->ps.userInt3 |= 1 << FLAG_TALKHINT;
	}
	else
	{
		ent->client->ps.userInt3 &= ~(1 << FLAG_TALKHINT);
	}
}

// what an NPC or bot is called in the menus: the Jedi Outcast types without their ending ("RodianJK2")
static const char* Shop_TalkName(const gentity_t* other)
{
	static char name[64];
	size_t len = 0;

	if (other->s.number < MAX_CLIENTS)
	{
		return other->client->pers.netname;
	}
	if (other->fullName && other->fullName[0])
	{
		return other->fullName;
	}
	Q_strncpyz(name, other->NPC_type && other->NPC_type[0] ? other->NPC_type : "this character", sizeof(name));
	len = strlen(name);
	if (len > 3 && !Q_stricmp(name + len - 3, "jk2"))
	{
		name[len - 3] = 0;
	}
	return name;
}

// opens the talk question for the player ("challenge to pazaak / buy items / leave")
static void Shop_SendTalk(const gentity_t* player, const gentity_t* other)
{
	char who[64] = { 0 };
	char* q = NULL;

	Q_strncpyz(who, Shop_TalkName(other), sizeof(who));
	for (q = who; *q; q++)
	{
		if (*q == '"')
		{
			*q = '\'';
		}
	}
	shopTalkNPC[player->s.number] = other->s.number + 1;
	shopTalkTime[player->s.number] = level.time;
	trap->SendServerCommand(player->s.number, va("pzk talk \"You are talking to %s^7. What do you want to do?\" 1", who));
}

// g_utils.c TryUse: a friendly NPC or bot asks "challenge to pazaak / buy items / leave" (qtrue: asked)
qboolean G_Shop_TryTalk(gentity_t* player, const gentity_t* npc)
{
	gentity_t* other = npc ? &g_entities[npc->s.number] : NULL;

	if (!npc || !other || !Shop_CanTalk(player, other))
	{
		return qfalse;
	}
	if (other->s.number < MAX_CLIENTS)
	{
		Pzk_Face(other, player); // a bot turns to him and stands still while they talk (G_Shop_BotTalkingTo)
	}
	Shop_SendTalk(player, other);
	return qtrue;
}

// ai_main.c / g_active.c: the player a bot talks to now (the talk question, or the shop he shows) or -1. The bot stands
// still facing him with the talk balloon (2026-11-02, DH) while the player's menu is open (his talk balloon: the UI
// sends BUTTON_TALK; 1.5 s for the menu to open), he stays within 300 units, and no enemy NPC comes for either.
int G_Shop_BotTalkingTo(const int botNum)
{
	const gentity_t* bot = NULL;
	int i = 0;

	if (botNum < 0 || botNum >= MAX_CLIENTS)
	{
		return -1;
	}
	bot = &g_entities[botNum];
	if (!bot->inuse || !bot->client || !(bot->r.svFlags & SVF_BOT))
	{
		return -1;
	}
	for (i = 0; i < MAX_CLIENTS; i++)
	{
		const gentity_t* pl = &g_entities[i];
		const qboolean talk = shopTalkNPC[i] == botNum + 1 && level.time - shopTalkTime[i] < 60000 ? qtrue : qfalse;

		if (!talk && !(shopIsOpen[i] && shopPartner[i] == botNum + 1))
		{
			continue;
		}
		if (!pl->inuse || !pl->client || pl->health <= 0 || pl->client->pers.connected != CON_CONNECTED
			|| talk && level.time - shopTalkTime[i] >= 1500 && !(pl->client->ps.eFlags & EF_TALK)
			|| !talk && !(pl->client->ps.eFlags & EF_TALK)
			|| DistanceSquared(pl->r.currentOrigin, bot->r.currentOrigin) > 300.0f * 300.0f
			|| bot->health <= 0 || Pzk_BotBusy(bot) || Pzk_EnemyNear(pl))
		{
			continue;
		}
		return i;
	}
	return -1;
}

// "shoptalk <1 = pazaak, 2 = shop, 0 = leave>"
static void Shop_TalkAnswer(gentity_t* ent, const int answer)
{
	const int n = shopTalkNPC[ent->s.number] - 1;
	gentity_t* npc = NULL;
	const char* busy = NULL;
	const char* name = NULL;

	shopTalkNPC[ent->s.number] = 0;
	if (n < 0 || n >= ENTITYNUM_MAX_NORMAL)
	{
		return;
	}
	npc = &g_entities[n];
	if (!npc->inuse || !npc->client || npc->health <= 0)
	{
		return;
	}
	if (n < MAX_CLIENTS)
	{
		// a bot (2026-11-02): the shop, or he sits in for the AI, as the Play Pazaak key on him (Pzk_Challenge)
		if (!(npc->r.svFlags & SVF_BOT))
		{
			return;
		}
		if (answer == 2)
		{
			Shop_Open(ent, va("%s^7 shows you the goods.", npc->client->pers.netname));
			shopPartner[ent->s.number] = shopIsOpen[ent->s.number] ? n + 1 : 0;
			return;
		}
		if (answer != 1 || !Pzk_CanPlay(ent, qtrue) || G_Pazaak_IsPlaying(ent->s.number))
		{
			return;
		}
		busy = Pzk_BusyReason(ent);
		if (busy)
		{
			Pzk_Unavailable(ent->s.number, busy);
			return;
		}
		if (!Pzk_CanPlay(npc, qfalse) || G_Pazaak_IsPlaying(npc->s.number) || Pzk_BotBusy(npc) || Pzk_BotFighting(npc, ent))
		{
			Pzk_Print(ent->s.number, va("^5Pazaak:^7 %s^7 is busy and cannot respond. Try later.", npc->client->pers.netname));
			return;
		}
		Pzk_Print(ent->s.number, va("^5Pazaak:^7 You have challenged %s^7 to a Pazaak game. %s^7 accepts.", npc->client->pers.netname, npc->client->pers.netname));
		Pzk_StartMatch(ent, NULL, npc->client->pers.netname, npc);
		return;
	}
	name = Shop_TalkName(npc);
	if (answer == 2)
	{
		Shop_Open(ent, va("%s^7 shows you the goods.", name));
		return;
	}
	if (answer != 1 || !Pzk_CanPlay(ent, qtrue))
	{
		return;
	}
	// challenge him: an NPC lends his name to the AI (Pzk_Challenge)
	if (G_Pazaak_IsPlaying(ent->s.number))
	{
		Pzk_Print(ent->s.number, "^5Pazaak:^7 you are already playing.");
		return;
	}
	busy = Pzk_BusyReason(ent);
	if (busy)
	{
		Pzk_Unavailable(ent->s.number, busy);
		return;
	}
	Pzk_StartMatch(ent, NULL, name, NULL);
}

// The shop's commands (G_Pazaak_ClientCommand passes them on): shop, shopbuy, shoptalk, shopcredits (cheat)
static qboolean Shop_ClientCommand(gentity_t* ent, const char* cmd)
{
	char arg[MAX_TOKEN_CHARS] = { 0 };

	if (!Shop_IsHuman(ent))
	{
		return qfalse;
	}
	trap->Argv(1, arg, sizeof(arg));
	if (!Q_stricmp(cmd, "shop"))
	{
		Shop_Open(ent, "");
		return qtrue;
	}
	if (!Q_stricmp(cmd, "shopbuy"))
	{
		Shop_Buy(ent, atoi(arg));
		return qtrue;
	}
	if (!Q_stricmp(cmd, "shoptalk"))
	{
		Shop_TalkAnswer(ent, atoi(arg));
		return qtrue;
	}	if (!Q_stricmp(cmd, "shopclosed"))
	{
		shopIsOpen[ent->s.number] = 0; // the player closed the menu
		return qtrue;
	}
	if (!Q_stricmp(cmd, "shopcredits"))
	{
		// shopcredits [amount] (cheat): shows, or sets, the credits
		if (arg[0])
		{
			if (!trap->Cvar_VariableIntegerValue("sv_cheats"))
			{
				Pzk_Print(ent->s.number, "Cheats are not enabled on this server.");
				return qtrue;
			}
			ent->client->pers.shopCredits = 0;
			Shop_AddCredits(ent, atoi(arg));
		}
		Pzk_Print(ent->s.number, va("Credits: %i", ent->client->pers.shopCredits));
		return qtrue;
	}
	return qfalse;
}

// ---------------------------------------------------------------------------------------------------------------
// The bar patrons' question (2026-12-22, Jace: "add the pazaak / shop open feature when talking to patrons of the bar"),
// as SP's challenge before a map's own scripts (code/game/g_pazaak.cpp G_Pazaak_InterceptScript; ns_streets' three tables).
// SP's list: PZK_ASK_FILE, "<map> <script> [opponent targetname] [wager]"; without the file the same three tables.
// SP holds the listed script until the answer. A server can't: the talk goes on, and the talk menu opens for the player
// who came to the table, a moment later (Kyle's line comes first). Each player is asked once per table and map.
// The listed scripts are run( ) by a trigger's script (bar_conv1 runs bar_conv1b), and the game only sees the trigger's:
// it belongs to a line if it is the listed one or has its name in it. Missions only, bots are not asked.
// ---------------------------------------------------------------------------------------------------------------
#define PZK_ASK_FILE	"ext_data/sje_pazaak_challenges.dat"
#define PZK_ASK_MAX		32		// lines for one map (a bit each in pzkAsked)
#define PZK_ASK_DELAY	2500	// after the trigger: Kyle's line
#define PZK_ASK_TIME	8000	// and no longer than this (he jumps about, another menu is open)
#define PZK_ASK_RANGE	384		// still this close to the opponent

typedef struct
{
	char script[MAX_QPATH];
	char opponent[64];
} pzkAsk_t;

static pzkAsk_t pzkAsks[PZK_ASK_MAX];
static int pzkNumAsks = -1;                  // -1 = the list was not read yet
static signed char pzkAskOfEnt[MAX_GENTITIES]; // per trigger: line + 1, 0 = not looked up yet, -1 = none
static unsigned int pzkAsked[MAX_CLIENTS];   // per client: the lines he was asked
static int pzkAskPending[MAX_CLIENTS];       // per client: line + 1 of the question to open
static int pzkAskAt[MAX_CLIENTS];            // ... and when

static void Pzk_AskInit(void)
{
	pzkNumAsks = -1;
	memset(pzkAskOfEnt, 0, sizeof(pzkAskOfEnt));
	memset(pzkAsked, 0, sizeof(pzkAsked));
	memset(pzkAskPending, 0, sizeof(pzkAskPending));
	memset(pzkAskAt, 0, sizeof(pzkAskAt));
}

static void Pzk_AskClientGone(const int clientNum)
{
	if (clientNum >= 0 && clientNum < MAX_CLIENTS)
	{
		pzkAsked[clientNum] = 0;
		pzkAskPending[clientNum] = 0;
	}
}

// a script name as the list has it: lower case, no script folder, no extension, forward slashes
static void Pzk_AskScriptName(const char* in, char* out, const int size)
{
	static const char* const folders[] = { "scriptsmp/", "scriptsjk2/", "scripts/" };
	char tmp[MAX_QPATH] = { 0 };
	const char* s = tmp;
	char* c = NULL;
	int i = 0;

	Q_strncpyz(tmp, in, sizeof(tmp));
	for (c = tmp; *c; c++)
	{
		*c = *c == '\\' ? '/' : (char)tolower((unsigned char)*c);
	}
	for (i = 0; i < (int)ARRAY_LEN(folders); i++)
	{
		if (!Q_strncmp(tmp, folders[i], strlen(folders[i])))
		{
			s = tmp + strlen(folders[i]);
			break;
		}
	}
	Q_strncpyz(out, s, size);
	c = strrchr(out, '.');
	if (c && !strchr(c, '/'))
	{
		*c = 0;
	}
}

// reads a small file as text (its zero bytes, a script has them, become spaces); its length, 0 = none
static int Pzk_AskReadFile(const char* name, char* buf, const int size)
{
	fileHandle_t f = 0;
	int len = trap->FS_Open(name, &f, FS_READ);
	int i = 0;

	if (!f)
	{
		return 0;
	}
	if (len <= 0)
	{
		trap->FS_Close(f);
		return 0;
	}
	if (len > size - 1)
	{
		len = size - 1;
	}
	trap->FS_Read(buf, len, f);
	trap->FS_Close(f);
	for (i = 0; i < len; i++)
	{
		if (!buf[i])
		{
			buf[i] = ' ';
		}
	}
	buf[len] = 0;
	return len;
}

static void Pzk_AskLoad(void)
{
	static const char* const tables =
		"ns_streets ns_streets/bar_conv1b cinematic15_patron3\n"
		"ns_streets ns_streets/bar_conv3b table2_thug\n"
		"ns_streets ns_streets/bar_conv4b table3_thug\n";
	static char buf[16384];
	char map[MAX_QPATH] = { 0 };
	const char* p = buf;

	if (pzkNumAsks >= 0)
	{
		return;
	}
	pzkNumAsks = 0;
	if (!Pzk_AskReadFile(PZK_ASK_FILE, buf, sizeof(buf)))
	{
		Q_strncpyz(buf, tables, sizeof(buf));
	}
	trap->Cvar_VariableStringBuffer("mapname", map, sizeof(map));
	while (*p && pzkNumAsks < PZK_ASK_MAX)
	{
		char line[256] = { 0 }, lmap[MAX_QPATH] = { 0 }, script[MAX_QPATH] = { 0 }, opponent[64] = { 0 };
		char* comment = NULL;
		int n = 0;

		while (*p && *p != '\n')
		{
			if (n < (int)sizeof(line) - 1)
			{
				line[n++] = *p;
			}
			p++;
		}
		if (*p)
		{
			p++;
		}
		comment = strstr(line, "//");
		if (comment)
		{
			*comment = 0;
		}
		if (sscanf(line, "%63s %63s %63s", lmap, script, opponent) < 2 || Q_stricmp(lmap, map))
		{
			continue;
		}
		Pzk_AskScriptName(script, pzkAsks[pzkNumAsks].script, sizeof(pzkAsks[0].script));
		Q_strncpyz(pzkAsks[pzkNumAsks].opponent, opponent[0] ? opponent : "*", sizeof(pzkAsks[0].opponent));
		pzkNumAsks++;
	}
}

// the line a trigger belongs to: its script is the listed one, or runs it (line + 1, -1 = none)
static int Pzk_AskFind(const char* script)
{
	static const char* const folders[] = { "scriptsmp", "scriptsjk2", "scripts" };
	static char buf[16384];
	char name[MAX_QPATH] = { 0 };
	int i = 0, k = 0;

	Pzk_AskScriptName(script, name, sizeof(name));
	for (i = 0; i < pzkNumAsks; i++)
	{
		if (!Q_stricmp(name, pzkAsks[i].script))
		{
			return i + 1;
		}
	}
	for (k = 0; k < (int)ARRAY_LEN(folders); k++)
	{
		if (!Pzk_AskReadFile(va("%s/%s.IBI", folders[k], name), buf, sizeof(buf)))
		{
			continue;
		}
		for (i = 0; i < pzkNumAsks; i++)
		{
			if (Q_stristr(buf, pzkAsks[i].script))
			{
				return i + 1;
			}
		}
		return -1;
	}
	return -1;
}

// g_trigger.c multi_trigger_run: a trigger is about to run its script. The players in it are asked (not its activator
// alone: the trigger then waits for all, and the first one in it would be its activator each time).
void G_Pazaak_TriggerRan(const gentity_t* trigger)
{
	int i = 0, ask = 0;

	if (!G_IsMission() || !trigger || !trigger->behaviorSet[BSET_USE] || !trigger->behaviorSet[BSET_USE][0])
	{
		return;
	}
	Pzk_AskLoad();
	if (pzkNumAsks <= 0)
	{
		return;
	}
	if (!pzkAskOfEnt[trigger->s.number])
	{
		pzkAskOfEnt[trigger->s.number] = (signed char)Pzk_AskFind(trigger->behaviorSet[BSET_USE]);
	}
	ask = pzkAskOfEnt[trigger->s.number];
	if (ask <= 0)
	{
		return;
	}
	for (i = 0; i < MAX_CLIENTS; i++)
	{
		gentity_t* ent = &g_entities[i];

		if (!ent->inuse || !Shop_IsHuman(ent) || pzkAskPending[i] || pzkAsked[i] & 1u << (ask - 1) || !Pzk_CanPlay(ent, qfalse)
			|| ent != trigger->activator && !G_BoundsOverlap(ent->r.absmin, ent->r.absmax, trigger->r.absmin, trigger->r.absmax))
		{
			continue;
		}
		pzkAskPending[i] = ask;
		pzkAskAt[i] = level.time + PZK_ASK_DELAY;
	}
}

// may this one be asked for a match, or for his goods, now? (the map makes the patrons enemies who do nothing, and not solid)
static qboolean Pzk_AskOpponentOK(const gentity_t* npc, const gentity_t* player)
{
	return npc && npc->inuse && npc->client && npc->NPC && npc->health > 0 && !(npc->s.eFlags & EF_NODRAW)
		&& !(npc->r.svFlags & SVF_NOCLIENT) && !(npc->enemy && npc->enemy->health > 0) && !Shop_SilentClass(npc->client->NPC_class)
		&& Distance(npc->r.currentOrigin, player->r.currentOrigin) <= PZK_ASK_RANGE ? qtrue : qfalse;
}

// the opponent of a line: the named NPC, or ("*") the nearest one
static gentity_t* Pzk_AskOpponent(const pzkAsk_t* ask, const gentity_t* player)
{
	const qboolean any = !Q_stricmp(ask->opponent, "*") ? qtrue : qfalse;
	gentity_t* best = NULL;
	float best_dist = PZK_ASK_RANGE + 1.0f;
	int i = 0;

	for (i = MAX_CLIENTS; i < level.num_entities; i++)
	{
		gentity_t* npc = &g_entities[i];
		float dist = 0.0f;

		if (!Pzk_AskOpponentOK(npc, player)
			|| !any && Q_stricmp(npc->targetname, ask->opponent) && Q_stricmp(npc->script_targetname, ask->opponent))
		{
			continue;
		}
		dist = Distance(npc->r.currentOrigin, player->r.currentOrigin);
		if (dist < best_dist)
		{
			best_dist = dist;
			best = npc;
		}
	}
	return best;
}

// every frame: opens the questions that are due
static void Pzk_AskFrame(void)
{
	int i = 0;

	for (i = 0; i < MAX_CLIENTS; i++)
	{
		gentity_t* ent = &g_entities[i];
		const int ask = pzkAskPending[i];
		gentity_t* npc = NULL;

		if (!ask || level.time < pzkAskAt[i])
		{
			continue;
		}
		if (!Shop_IsHuman(ent) || !Pzk_CanPlay(ent, qfalse) || !Shop_Cvar(&g_npcTalk) || level.time > pzkAskAt[i] + PZK_ASK_TIME)
		{
			pzkAskPending[i] = 0; // not now: he is asked when he comes to the table again
			continue;
		}
		if (shopIsOpen[i] || Shop_BusyReason(ent))
		{
			continue; // in a moment
		}
		pzkAskPending[i] = 0;
		npc = Pzk_AskOpponent(&pzkAsks[ask - 1], ent);
		if (!npc)
		{
			continue; // he went away, or the patron did
		}
		pzkAsked[i] |= 1u << (ask - 1);
		Shop_SendTalk(ent, npc);
	}
}