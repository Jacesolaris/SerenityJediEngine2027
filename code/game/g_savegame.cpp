/*
#============================================================================
# Copyright (C) 2013 - 2018, SerenityJediEngine2027 contributors
#
# This file is part of the SerenityJediEngine2027 source code.
#
# SerenityJediEngine2027 is free software; you can redistribute it and/or modify it
# under the terms of the GNU General Public License version 2 as
# published by the Free Software Foundation.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program; if not, see <http://www.gnu.org/licenses/>.
#============================================================================
*/

// Filename:-	g_savegame.cpp

#include "../icarus/IcarusInterface.h"
#include "../cgame/cg_local.h"
#include "Q3_Interface.h"
#include "g_local.h"
#include "fields.h"
#include "objectives.h"
#include "../cgame/cg_camera.h"
#include "qcommon/sstring.h"
#include "qcommon/ojk_saved_game_helper.h"
#include "b_public.h"

extern void G_LoadSave_WriteMiscData();
extern void G_LoadSave_ReadMiscData();
extern void G_ReloadSaberData(const gentity_t* ent);
extern void fx_read();
extern void fx_write();

static const save_field_t savefields_g_entity[] =
{
	{ strFOFS(client), F_GCLIENT },
	{ strFOFS(owner), F_GENTITY },
	{ strFOFS(classname), F_STRING },
	{ strFOFS(model), F_STRING },
	{ strFOFS(model2), F_STRING },
	{ strFOFS(nextTrain), F_GENTITY },
	{ strFOFS(prevTrain), F_GENTITY },
	{ strFOFS(message), F_STRING },
	{ strFOFS(target), F_STRING },
	{ strFOFS(target2), F_STRING },
	{ strFOFS(target3), F_STRING },
	{ strFOFS(target4), F_STRING },
	{ strFOFS(targetJump), F_STRING },
	{ strFOFS(targetname), F_STRING },
	{ strFOFS(team), F_STRING },
	{ strFOFS(roff), F_STRING },
	{ strFOFS(chain), F_GENTITY },
	{ strFOFS(enemy), F_GENTITY },
	{ strFOFS(activator), F_GENTITY },
	{ strFOFS(teamchain), F_GENTITY },
	{ strFOFS(teammaster), F_GENTITY },
	{ strFOFS(item), F_ITEM },
	{ strFOFS(NPC_type), F_STRING },
	{ strFOFS(closetarget), F_STRING },
	{ strFOFS(opentarget), F_STRING },
	{ strFOFS(paintarget), F_STRING },
	{ strFOFS(NPC_targetname), F_STRING },
	{ strFOFS(NPC_target), F_STRING },
	{ strFOFS(ownername), F_STRING },
	{ strFOFS(lastEnemy), F_GENTITY },
	{ strFOFS(behaviorSet), F_BEHAVIORSET },
	{ strFOFS(script_targetname), F_STRING },
	{ strFOFS(m_iIcarusID), F_NULL },
	{ strFOFS(NPC), F_BOOLPTR },
	{ strFOFS(soundSet), F_STRING },
	{ strFOFS(cameraGroup), F_STRING },
	{ strFOFS(parms), F_BOOLPTR },
	{ strFOFS(m_pVehicle), F_BOOLPTR },
	{ strFOFS(fullName),	F_STRING },

	{ nullptr, 0, F_IGNORE }
};

static const save_field_t savefields_g_npc[] =
{
	{ strNPCOFS(touchedByPlayer), F_GENTITY },
	{ strNPCOFS(aimingBeam), F_GENTITY },
	{ strNPCOFS(eventOwner), F_GENTITY },
	{ strNPCOFS(coverTarg), F_GENTITY },
	{ strNPCOFS(tempGoal), F_GENTITY },
	{ strNPCOFS(goalEntity), F_GENTITY },
	{ strNPCOFS(lastGoalEntity), F_GENTITY },
	{ strNPCOFS(eventualGoal), F_GENTITY },
	{ strNPCOFS(captureGoal), F_GENTITY },
	{ strNPCOFS(defendEnt), F_GENTITY },
	{ strNPCOFS(greetEnt), F_GENTITY },
	{ strNPCOFS(group), F_GROUP },
	{ strNPCOFS(blockedEntity), F_GENTITY },
	{ strNPCOFS(blockedTargetEntity), F_GENTITY },
	{ strNPCOFS(jumpTarget), F_GENTITY },
	{ strNPCOFS(watchTarget), F_GENTITY },
	{ nullptr, 0, F_IGNORE }
};

static const save_field_t savefields_level_locals[] =
{
	{ strLLOFS(locationHead), F_GENTITY },
	{ strLLOFS(alertEvents), F_ALERTEVENT },
	{ strLLOFS(groups), F_AIGROUPS },
	{ strLLOFS(knownAnimFileSets), F_ANIMFILESETS },
	{ nullptr, 0, F_IGNORE }
};

static const save_field_t savefields_gVHIC[] =
{
	{ strVHICOFS(m_pPilot), F_GENTITY },
	{ strVHICOFS(m_pOldPilot), F_GENTITY },
	{ strVHICOFS(m_pDroidUnit), F_GENTITY },
	{ strVHICOFS(m_pParentEntity), F_GENTITY },
	{ strVHICOFS(m_pVehicleInfo), F_VEHINFO }, //!another ptr! store name field instead and re-hook on load?

	{ nullptr, 0, F_IGNORE }
};

static const save_field_t savefields_gClient[] =
{
	// sabers are stomped over by specific code elsewhere, it seems, but the first two fields MUST be saved
	//	or it crashes on reload
	{ strCLOFS(ps.saber[0].name), F_STRING },
	{ strCLOFS(ps.saber[1].name), F_STRING },
	{ strCLOFS(leader), F_GENTITY },
	{ strCLOFS(clientInfo.customBasicSoundDir), F_STRING },
	{ strCLOFS(clientInfo.customCombatSoundDir), F_STRING },
	{ strCLOFS(clientInfo.customExtraSoundDir), F_STRING },
	{ strCLOFS(clientInfo.customJediSoundDir), F_STRING },
	{ strCLOFS(clientInfo.customCalloutSoundDir), F_STRING },

	{ nullptr, 0, F_IGNORE }
};

// std::string, not sstring_t: an sstring_t holds at most MAX_QPATH-1 chars, but GetStringNum() writes the
// full strlen()+1 as chunk length. Any entity string longer than 63 chars (e.g. an NPC fullName) was saved
// truncated and the save could never be loaded again ("SG: Not enough data").
static std::list<std::string> strList;

/////////// char * /////////////
//
//
static int GetStringNum(const char* psString)
{
	assert(reinterpret_cast<uintptr_t>(psString) != 0xcdcdcdcd);

	// NULL ptrs I'll write out as a strlen of -1...
	//
	if (!psString)
	{
		return -1;
	}

	strList.emplace_back(psString);
	return strlen(psString) + 1; // this gives us the chunk length for the reader later
}

static char* GetStringPtr(const int iStrlen, char* psOriginal/*may be NULL*/)
{
	if (iStrlen != -1)
	{
		// sized to the saved length - a fixed buffer overflows for long strings
		std::vector<char> buffer(iStrlen > 0 ? iStrlen : 1, '\0');

		ojk::SavedGameHelper saved_game(
			gi.saved_game);

		saved_game.read_chunk(
			INT_ID('S', 'T', 'R', 'G'),
			buffer.data(),
			iStrlen);

		buffer.back() = '\0';
		const char* sString = buffer.data();

		// TAG_G_ALLOC is always blown away, we can never recycle
		if (psOriginal && gi.bIsFromZone(psOriginal, TAG_G_ALLOC))
		{
			if (strcmp(psOriginal, sString) == 0)
			{
				//it's a legal ptr and they're the same so let's just reuse it instead of free/alloc
				return psOriginal;
			}
			gi.Free(psOriginal);
		}

		return G_NewString(sString);
	}

	return nullptr;
}

//
//
////////////////////////////////

/////////// gentity_t * ////////
//
//
static intptr_t get_g_entityNum(const gentity_t* ent)
{
	assert(reinterpret_cast<uintptr_t>(ent) != 0xcdcdcdcd);

	if (ent == nullptr)
	{
		return -1;
	}

	// note that I now validate the return value (to avoid triggering asserts on re-load) because of the
	//	way that the level_locals_t alertEvents struct contains a count of which ones are valid, so I'm guessing
	//	that some of them aren't (valid)...
	//
	ptrdiff_t i_return_index = ent - g_entities;

	if (i_return_index < 0 || i_return_index >= MAX_GENTITIES)
	{
		i_return_index = -1; // will get a NULL ptr on reload
	}
	return i_return_index;
}

static gentity_t* get_g_entity_ptr(const intptr_t i_ent_num)
{
	if (i_ent_num == -1)
	{
		return nullptr;
	}
	assert(i_ent_num >= 0);
	assert(i_ent_num < MAX_GENTITIES);
	return g_entities + i_ent_num;
}

//
//
////////////////////////////////

static intptr_t get_group_number(const AIGroupInfo_t* p_group)
{
	assert(reinterpret_cast<uintptr_t>(p_group) != 0xcdcdcdcd);

	if (p_group == nullptr)
	{
		return -1;
	}

	int iReturnIndex = p_group - level.groups;
	if (iReturnIndex < 0 || iReturnIndex >= static_cast<int>(std::size(level.groups)))
	{
		iReturnIndex = -1; // will get a NULL ptr on reload
	}
	return iReturnIndex;
}

static AIGroupInfo_t* get_group_ptr(const intptr_t i_group_num)
{
	if (i_group_num == -1)
	{
		return nullptr;
	}
	assert(i_group_num >= 0);
	// ReSharper disable once CppUseStdSize
	assert(i_group_num < static_cast<int>(sizeof level.groups / sizeof level.groups[0]));
	return level.groups + i_group_num;
}

/////////// gclient_t * ////////
//
//
static intptr_t get_g_client_num(const gclient_t* c, const gentity_t* ent)
{
	// unfortunately, I now need to see if this is a INT_ID('r','e','a','l') client (and therefore resolve to an enum), or
	//	whether it's one of the NPC or SP_misc_weapon_shooter
	//
	assert(reinterpret_cast<uintptr_t>(c) != 0xcdcdcdcd);

	if (c == nullptr)
	{
		return -1;
	}

	if (ent->s.number < MAX_CLIENTS)
	{
		// regular client...
		return c - level.clients;
	}
	// this must be an NPC or weapon_shooter, so mark it as special...
	return -2;
}

static gclient_t* get_g_client_ptr(const intptr_t c)
{
	if (c == -1)
	{
		return nullptr;
	}
	if (c == -2)
	{
		return reinterpret_cast<gclient_t*>(-2);
		// preserve this value so that I know to load in one of Mike's private NPC clients later
	}

	assert(c >= 0);
	assert(c < level.maxclients);
	return level.clients + c;
}

//
//
////////////////////////////////

/////////// gitem_t * //////////
//
//
static int get_g_item_num(const gitem_t* p_item)
{
	assert(reinterpret_cast<uintptr_t>(p_item) != static_cast<uintptr_t>(0xcdcdcdcd));

	if (p_item == nullptr)
	{
		return -1;
	}

	return p_item - bg_itemlist;
}

static gitem_t* get_g_item_ptr(const int i_item)
{
	if (i_item == -1)
	{
		return nullptr;
	}

	assert(i_item >= 0);
	assert(i_item < bg_numItems);
	return &bg_itemlist[i_item];
}

//
//
////////////////////////////////

/////////// vehicleInfo_t * //////////
//
//
static int get_vehicle_info_num(const vehicleInfo_t* p_vehicle_info)
{
	assert(reinterpret_cast<uintptr_t>(p_vehicle_info) != 0xcdcdcdcd);

	if (p_vehicle_info == nullptr)
	{
		return -1;
	}

	return p_vehicle_info - g_vehicleInfo;
}

static vehicleInfo_t* get_vehicle_info_ptr(const int i_vehicle_index)
{
	if (i_vehicle_index == -1)
	{
		return nullptr;
	}

	assert(i_vehicle_index > 0);
	assert(i_vehicle_index < numVehicles);
	return &g_vehicleInfo[i_vehicle_index];
}

//
//
////////////////////////////////

static void enumerate_field(const save_field_t* p_field, const byte* pb_base)
{
	// ReSharper disable once CppCStyleCast
	auto pv = (void*)(pb_base + p_field->iOffset);

	switch (p_field->eFieldType)
	{
	case F_STRING:
		*static_cast<int*>(pv) = GetStringNum(*static_cast<char**>(pv));
		break;

	case F_GENTITY:
		*static_cast<intptr_t*>(pv) = get_g_entityNum(*static_cast<gentity_t**>(pv));
		break;

	case F_GROUP:
		*static_cast<int*>(pv) = get_group_number(*static_cast<AIGroupInfo_t**>(pv));
		break;

	case F_GCLIENT:
		// ReSharper disable once CppCStyleCast
		*static_cast<intptr_t*>(pv) = get_g_client_num(*static_cast<gclient_t**>(pv), (gentity_t*)pb_base);
		break;

	case F_ITEM:
		*static_cast<int*>(pv) = get_g_item_num(*static_cast<gitem_t**>(pv));
		break;

	case F_VEHINFO:
		*static_cast<int*>(pv) = get_vehicle_info_num(*static_cast<vehicleInfo_t**>(pv));
		break;

	case F_BEHAVIORSET:
	{
		const auto p = static_cast<const char**>(pv);
		for (int i = 0; i < NUM_BSETS; i++)
		{
			pv = &p[i]; // since you can't ++ a void ptr
			*static_cast<int*>(pv) = GetStringNum(*static_cast<char**>(pv));
		}
	}
	break;

	case F_ALERTEVENT: // convert all gentity_t ptrs in an alert_event array into indexes...
	{
		const auto p = static_cast<alertEvent_t*>(pv);

		for (int i = 0; i < MAX_ALERT_EVENTS; i++)
		{
			p[i].owner = reinterpret_cast<gentity_t*>(get_g_entityNum(p[i].owner));
		}
	}
	break;

	case F_AIGROUPS: // convert to ptrs within this into indexes...
	{
		const auto p = static_cast<AIGroupInfo_t*>(pv);

		for (int i = 0; i < MAX_FRAME_GROUPS; i++)
		{
			p[i].enemy = reinterpret_cast<gentity_t*>(get_g_entityNum(p[i].enemy));
			p[i].commander = reinterpret_cast<gentity_t*>(get_g_entityNum(p[i].commander));
		}
	}
	break;

	case F_ANIMFILESETS:
	{
		const auto p = static_cast<animFileSet_t*>(pv);

		for (int i = 0; i < MAX_ANIM_FILES; i++)
		{
			for (int j = 0; j < MAX_ANIM_EVENTS; j++)
			{
				auto* ba_torso = reinterpret_cast<byteAlias_t*>(&p[i].torsoAnimEvents[j].stringData),
					* ba_legs = reinterpret_cast<byteAlias_t*>(&p[i].legsAnimEvents[j].stringData);
				const char* ptAnimEventStringData = p[i].torsoAnimEvents[j].stringData;
				ba_torso->i = GetStringNum(ptAnimEventStringData);
				const char* plAnimEventStringData = p[i].legsAnimEvents[j].stringData;
				ba_legs->i = GetStringNum(plAnimEventStringData);
			}
		}
	}
	break;

	case F_BOOLPTR:
		*static_cast<qboolean*>(pv) = static_cast<qboolean>(*static_cast<int*>(pv) != 0);
		break;

		// These are pointers that are always recreated
	case F_NULL:
		*static_cast<void**>(pv) = nullptr;
		break;

	case F_IGNORE:
		break;

	default:
		G_Error("EnumerateField: unknown field type");
	}
}

template <typename T>
static void enumerate_fields(const save_field_t* p_fields, const T* src_instance, const unsigned int ul_chid)
{
	strList.clear();

	const auto pb_data = reinterpret_cast<const byte*>(src_instance);

	// enumerate all the fields...
	//
	if (p_fields)
	{
		for (auto p_field = p_fields; p_field->psName; ++p_field)
		{
			assert(p_field->iOffset < sizeof(T));
			enumerate_field(p_field, pb_data);
		}
	}

	ojk::SavedGameHelper saved_game(
		gi.saved_game);

	// save out raw data...
	//
	saved_game.reset_buffer();

	src_instance->sg_export(
		saved_game);

	saved_game.write_chunk(
		ul_chid);

	// save out any associated strings..
	//
	for (const auto& it : strList)
	{
		saved_game.write_chunk(
			INT_ID('S', 'T', 'R', 'G'),
			it.c_str(),
			it.length() + 1);
	}
}

static void evaluate_field(const save_field_t* p_field, byte* pb_base, byte* pb_original_ref_data)
{
	void* pv = pb_base + p_field->iOffset;
	void* pv_original = pb_original_ref_data + p_field->iOffset;

	switch (p_field->eFieldType)
	{
	case F_STRING:
		*static_cast<char**>(pv) = GetStringPtr(*static_cast<int*>(pv),
			pb_original_ref_data ? *static_cast<char**>(pv_original) : nullptr);
		break;

	case F_GENTITY:
		*static_cast<gentity_t**>(pv) = get_g_entity_ptr(*static_cast<intptr_t*>(pv));
		break;

	case F_GROUP:
		*static_cast<AIGroupInfo_t**>(pv) = get_group_ptr(*static_cast<int*>(pv));
		break;

	case F_GCLIENT:
		*static_cast<gclient_t**>(pv) = get_g_client_ptr(*static_cast<intptr_t*>(pv));
		break;

	case F_ITEM:
		*static_cast<gitem_t**>(pv) = get_g_item_ptr(*static_cast<int*>(pv));
		break;

	case F_VEHINFO:
		*static_cast<vehicleInfo_t**>(pv) = get_vehicle_info_ptr(*static_cast<int*>(pv));
		break;

	case F_BEHAVIORSET:
	{
		auto p = static_cast<char**>(pv);
		auto pO = static_cast<char**>(pv_original);
		for (int i = 0; i < NUM_BSETS; i++, p++, pO++)
		{
			*p = GetStringPtr(*reinterpret_cast<int*>(p), pb_original_ref_data ? *pO : nullptr);
		}
	}
	break;

	case F_ALERTEVENT:
	{
		const auto p = static_cast<alertEvent_t*>(pv);

		for (int i = 0; i < MAX_ALERT_EVENTS; i++)
		{
			p[i].owner = get_g_entity_ptr(reinterpret_cast<intptr_t>(p[i].owner));
		}
	}
	break;

	case F_AIGROUPS: // convert to ptrs within this into indexes...
	{
		const auto p = static_cast<AIGroupInfo_t*>(pv);

		for (int i = 0; i < MAX_FRAME_GROUPS; i++)
		{
			p[i].enemy = get_g_entity_ptr(reinterpret_cast<intptr_t>(p[i].enemy));
			p[i].commander = get_g_entity_ptr(reinterpret_cast<intptr_t>(p[i].commander));
		}
	}
	break;

	case F_ANIMFILESETS:
	{
		const auto p = static_cast<animFileSet_t*>(pv);
		for (int i = 0; i < MAX_ANIM_FILES; i++)
		{
			for (int j = 0; j < MAX_ANIM_EVENTS; j++)
			{
				char* p_o = pb_original_ref_data
					? level.knownAnimFileSets[i].torsoAnimEvents[j].stringData
					: nullptr;
				p[i].torsoAnimEvents[j].stringData = GetStringPtr(
					reinterpret_cast<intptr_t>(p[i].torsoAnimEvents[j].stringData), p_o);
				p_o = pb_original_ref_data ? level.knownAnimFileSets[i].legsAnimEvents[j].stringData : nullptr;
				p[i].legsAnimEvents[j].stringData = GetStringPtr(
					reinterpret_cast<intptr_t>(p[i].legsAnimEvents[j].stringData), p_o);
			}
		}
	}
	break;
	case F_BOOLPTR:
	case F_NULL:
		break;

	case F_IGNORE:
		break;

	default:
		G_Error("EvaluateField: unknown field type");
	}
}

// copy of function in sv_savegame
static const char* sg_get_chid_text(const unsigned int chid)
{
	static char chidtext[5];

	auto* ba = reinterpret_cast<byteAlias_t*>(&chidtext);
	ba->ui = BigLong(chid);
	chidtext[4] = '\0';

	return chidtext;
}

extern void wp_saber_set_defaults(saberInfo_t* saber, qboolean set_colors);

void saberInfoRetail_t::sg_export(
	saberInfo_t& dst) const
{
	wp_saber_set_defaults(
		&dst,
		qfalse);

	if (!activeBlocking)
	{
		dst.saberFlags |= SFL_NOT_ACTIVE_BLOCKING;
	}

	memcpy(
		dst.blade,
		blade,
		sizeof blade);

	dst.breakParryBonus = breakParryBonus;
	dst.brokenSaber1 = brokenSaber1;
	dst.brokenSaber2 = brokenSaber2;

	if (!disarmable)
	{
		dst.saberFlags |= SFL_NOT_DISARMABLE;
	}

	dst.disarmBonus = disarmBonus;
	dst.forceRestrictions = forceRestrictions;
	dst.fullName = fullName;

	if (!lockable)
	{
		dst.saberFlags |= SFL_NOT_LOCKABLE;
	}

	dst.lockBonus = lockBonus;
	dst.maxChain = maxChain;
	dst.model = model;
	dst.name = name;
	dst.numBlades = numBlades;
	dst.parryBonus = parryBonus;

	if (returnDamage)
	{
		dst.saberFlags |= SFL_RETURN_DAMAGE;
	}

	dst.singleBladeStyle = singleBladeStyle;

	if (singleBladeThrowable)
	{
		dst.saberFlags |= SFL_SINGLE_BLADE_THROWABLE;
	}

	dst.skin = skin;
	dst.soundLoop = soundLoop;
	dst.soundOff = soundOff;
	dst.soundOn = soundOn;

	if (style != SS_NONE && style < SS_NUM_SABER_STYLES)
	{
		//OLD WAY: only allowed ONE style
		//learn only this style
		dst.stylesLearned = 1 << style;

		//forbid all other styles
		dst.stylesForbidden = 0;
		for (int styleNum = SS_NONE + 1; styleNum < SS_NUM_SABER_STYLES; ++styleNum)
		{
			if (styleNum != style)
			{
				dst.stylesForbidden |= 1 << styleNum;
			}
		}
	}

	if (!throwable)
	{
		dst.saberFlags |= SFL_NOT_THROWABLE;
	}

	if (twoHanded)
	{
		dst.saberFlags |= SFL_TWO_HANDED;
	}

	dst.type = type;
}

static void copy_retail_gclient_to_current(
	const RetailGClient& src,
	gclient_t& dst)
{
	const size_t src_pre_size = offsetof(RetailGClient, ps.saber[0]);
	const size_t src_post_offset = offsetof(RetailGClient, ps.dualSabers);
	const size_t src_post_size = sizeof(RetailGClient) - src_post_offset;
	const size_t dst_post_offset = offsetof(gclient_t, ps.dualSabers);

	memcpy(
		&dst,
		&src,
		src_pre_size);

	for (int i = 0; i < MAX_SABERS; ++i)
	{
		src.ps.saber[i].sg_export(
			dst.ps.saber[i]);
	}

	memcpy(
		reinterpret_cast<char*>(&dst) + src_post_offset,
		reinterpret_cast<const char*>(&src) + dst_post_offset,
		src_post_size);
}

template <typename T>
static void EvaluateFields(
	const save_field_t* pFields,
	T* pbData,
	byte* pbOriginalRefData,
	unsigned int ulChid)
{
	T& instance = *pbData;

	ojk::SavedGameHelper saved_game(
		gi.saved_game);

	if (ulChid != INT_ID('G', 'C', 'L', 'I'))
	{
		saved_game.read_chunk(
			ulChid,
			instance);
	}
	else
	{
		if (!saved_game.try_read_chunk(
			ulChid,
			instance))
		{
			RetailGClient retail_client = {};

			saved_game.reset_buffer_offset();

			if (saved_game.try_read(
				retail_client))
			{
				copy_retail_gclient_to_current(
					retail_client,
					*reinterpret_cast<gclient_t*>(pbData));
			}
			else
			{
				G_Error(
					va("EvaluateFields(): variable-sized chunk '%s' without handler!",
						sg_get_chid_text(ulChid)));
			}
		}
	}

	if (pFields)
	{
		for (const save_field_t* pField = pFields; pField->psName; ++pField)
		{
			evaluate_field(
				pField,
				reinterpret_cast<byte*>(pbData),
				pbOriginalRefData);
		}
	}
}

/*
==============
WriteLevelLocals

All pointer variables (except function pointers) must be handled specially.
==============
*/
static void WriteLevelLocals()
{
	const auto temp = static_cast<level_locals_t*>(gi.Malloc(sizeof(level_locals_t), TAG_TEMP_WORKSPACE, qfalse));
	*temp = level; // copy out all data into a temp space

	enumerate_fields(savefields_level_locals, temp, INT_ID('L', 'V', 'L', 'C'));
	gi.Free(temp);
}

/*
==============
ReadLevelLocals

All pointer variables (except function pointers) must be handled specially.
==============
*/
static void ReadLevelLocals()
{
	// preserve client ptr either side of the load, because clients are already saved/loaded through Read/Writegame...
	//
	gclient_t* p_clients = level.clients; // save clients

	const auto temp = static_cast<level_locals_t*>(gi.Malloc(sizeof(level_locals_t), TAG_TEMP_WORKSPACE, qfalse));
	*temp = level; // struct copy
	EvaluateFields(savefields_level_locals, temp, reinterpret_cast<byte*>(&level), INT_ID('L', 'V', 'L', 'C'));
	level = *temp; // struct copy

	level.clients = p_clients; // restore clients
	gi.Free(temp);
}

static void WriteGEntities(const qboolean qbAutosave)
{
	int i_count = 0;
	int i = 0;

	for (i = 0; i < (qbAutosave ? 1 : globals.num_entities); i++)
	{
		const gentity_t* ent = &g_entities[i];

		if (ent->inuse)
		{
			i_count++;
		}
	}

	ojk::SavedGameHelper saved_game(gi.saved_game);

	saved_game.write_chunk<int32_t>(
		INT_ID('N', 'M', 'E', 'D'),
		i_count);

	for (i = 0; i < (qbAutosave ? 1 : globals.num_entities); i++)
	{
		gentity_t* ent = &g_entities[i];

		if (ent->inuse)
		{
			saved_game.write_chunk<int32_t>(
				INT_ID('E', 'D', 'N', 'M'),
				i);

			const qboolean qbLinked = ent->linked;
			gi.unlinkentity(ent);

			// Move tempEnt off the stack
			gentity_t* tempEnt = new gentity_t;
			*tempEnt = *ent;     // struct copy
			tempEnt->linked = qbLinked;

			if (qbLinked)
			{
				gi.linkentity(ent);
			}

			enumerate_fields(savefields_g_entity, tempEnt, INT_ID('G', 'E', 'N', 'T'));

			// NPC block
			if (tempEnt->NPC)
			{
				gNPC_t* npc = new gNPC_t;
				*npc = *ent->NPC;     // NOT *tempEnt->NPC

				enumerate_fields(savefields_g_npc, npc, INT_ID('G', 'N', 'P', 'C'));

				delete npc;
			}

			// Client block
			if (tempEnt->client == reinterpret_cast<gclient_t*>(-2))
			{
				gclient_t* client = new gclient_t;
				*client = *ent->client;

				enumerate_fields(savefields_gClient, client, INT_ID('G', 'C', 'L', 'I'));

				delete client;
			}

			// parms block
			if (tempEnt->parms)
			{
				saved_game.write_chunk(
					INT_ID('P', 'A', 'R', 'M'),
					*ent->parms);
			}

			// Vehicle block
			if (tempEnt->m_pVehicle)
			{
				Vehicle_t* vehicle = new Vehicle_t;
				*vehicle = *ent->m_pVehicle;

				enumerate_fields(savefields_gVHIC, vehicle, INT_ID('V', 'H', 'I', 'C'));

				delete vehicle;
			}

			// Ghoul2 saver
			gi.G2API_SaveGhoul2Models(tempEnt->ghoul2);
			tempEnt->ghoul2.kill();

			delete tempEnt;
		}
	}

	// Write entity timers
	TIMER_Save();

	if (!qbAutosave)
	{
		IIcarusInterface::GetIcarus()->Save();

		static int iBlah = 1234;

		saved_game.write_chunk<int32_t>(
			INT_ID('I', 'C', 'O', 'K'),
			iBlah);
	}

	if (!qbAutosave)
	{
		WriteInUseBits();
	}
}

// MP map powerups in SP (2026-12-03, g_items.cpp): game-only, not saved
extern void G_MPPowerupsRestoreAll();
extern void G_MPPowerupsClear(gclient_t* cl);

// Only saber[].name is restored as a string (savefields_gClient). The other char*
// fields were written as 32-bit placeholders, so after loading they hold truncated,
// invalid pointers. G_ReloadSaberData() rebuilds them - but only for sabers that have
// a name. Clear them first, otherwise e.g. G_FreeEntity() later calls
// gi.bIsFromZone()/gi.Free() on a garbage saber model pointer and crashes (seen when
// a dead NPC's body is removed after loading a save), or G_ChangePlayerModel() reads
// the garbage holster model while a non-"player" character (e.g. boba_fett) is loaded.
static void ClearSaberStringPointers(gclient_t* client)
{
	for (saberInfo_t& saber : client->ps.saber)
	{
		saber.fullName = nullptr;
		saber.model = nullptr;
		saber.skin = nullptr;
		saber.brokenSaber1 = nullptr;
		saber.brokenSaber2 = nullptr;
	}
}

// Grapple hooks and stun projectiles are not safe to restore: their "parent" (the
// shooter) is not saved, and gclient_t::hook/stun were written as 32-bit placeholders.
// After a load the projectile has parent == NULL and G_MissileImpact_MD(),
// Weapon_HookThink() or Weapon_HookFree() crash dereferencing it. Remove them and
// reset the shooter state, as if the hook/stun had just been released.
static void ClearGrappleAndStunAfterLoad()
{
	for (int i = 0; i < globals.num_entities; i++)
	{
		gentity_t* ent = &g_entities[i];

		if (!ent->inuse)
		{
			continue;
		}

		if (ent->client)
		{
			ent->client->hook = nullptr;
			ent->client->stun = nullptr;
			ent->client->hookhasbeenfired = qfalse;
			ent->client->stunhasbeenfired = qfalse;
			ent->client->fireHeld = qfalse;
			ent->client->stunHeld = qfalse;
			ent->client->ps.pm_flags &= ~PMF_GRAPPLE_PULL;
		}
		else if (ent->classname
			&& (!Q_stricmp(ent->classname, "hook") || !Q_stricmp(ent->classname, "stun")))
		{
			G_FreeEntity(ent);
		}
	}
}

static void ReadGEntities(const qboolean qbAutosave)
{
	int i_count = 0;
	int i = 0;

	ojk::SavedGameHelper saved_game(gi.saved_game);

	saved_game.read_chunk<int32_t>(
		INT_ID('N', 'M', 'E', 'D'),
		i_count);

	int iPreviousEntRead = -1;
	for (i = 0; i < i_count; i++)
	{
		int i_ent_index = 0;

		saved_game.read_chunk<int32_t>(
			INT_ID('E', 'D', 'N', 'M'),
			i_ent_index);

		if (i_ent_index >= globals.num_entities)
		{
			globals.num_entities = i_ent_index + 1;
		}

		if (iPreviousEntRead != i_ent_index - 1)
		{
			for (int j = iPreviousEntRead + 1; j != i_ent_index; j++)
			{
				if (g_entities[j].inuse)
				{
					G_FreeEntity(&g_entities[j]);
				}
			}
		}
		iPreviousEntRead = i_ent_index;

		// Use a heap-allocated temp entity instead of a large stack object
		gentity_t* pEntOriginal = new gentity_t;
		gentity_t* pEnt = &g_entities[i_ent_index];
		*pEntOriginal = *pEnt; // struct copy, so we can refer to original

		pEntOriginal->ghoul2.kill();
		gi.unlinkentity(pEnt);
		Quake3Game()->FreeEntity(pEnt);

		gi.G2API_LoadSaveCodeDestructGhoul2Info(pEnt->ghoul2);
		pEnt->ghoul2.kill();
		EvaluateFields(savefields_g_entity, pEnt, reinterpret_cast<byte*>(pEntOriginal),
			INT_ID('G', 'E', 'N', 'T'));
		pEnt->ghoul2.kill();

		if (pEnt->NPC)
		{
			gNPC_t* tempNPC = new gNPC_t;

			EvaluateFields(savefields_g_npc, tempNPC,
				reinterpret_cast<byte*>(pEntOriginal->NPC),
				INT_ID('G', 'N', 'P', 'C'));

			if (pEntOriginal->NPC)
			{
				pEnt->NPC = pEntOriginal->NPC;
			}
			else
			{
				pEnt->NPC = static_cast<gNPC_t*>(G_Alloc(sizeof * pEnt->NPC));
			}

			*pEnt->NPC = *tempNPC; // struct copy
			delete tempNPC;
		}

		if (pEnt->client == reinterpret_cast<gclient_t*>(-2))
		{
			gclient_t* tempGClient = new gclient_t;

			EvaluateFields(savefields_gClient, tempGClient,
				reinterpret_cast<byte*>(pEntOriginal->client),
				INT_ID('G', 'C', 'L', 'I'));

			if (pEntOriginal->client)
			{
				pEnt->client = pEntOriginal->client;
			}
			else
			{
				pEnt->client = static_cast<gclient_t*>(G_Alloc(sizeof * pEnt->client));
			}

			*pEnt->client = *tempGClient; // struct copy
			delete tempGClient;

			ClearSaberStringPointers(pEnt->client);
			G_MPPowerupsClear(pEnt->client); // game-only, not in the save (g_items.cpp)

			if (pEnt->s.number)
			{
				G_ReloadSaberData(pEnt);
			}
		}

		if (pEnt->parms)
		{
			parms_t* temp_parms = new parms_t;

			saved_game.read_chunk(
				INT_ID('P', 'A', 'R', 'M'),
				*temp_parms);

			if (pEntOriginal->parms)
			{
				pEnt->parms = pEntOriginal->parms;
			}
			else
			{
				pEnt->parms = static_cast<parms_t*>(G_Alloc(sizeof * pEnt->parms));
			}

			*pEnt->parms = *temp_parms; // struct copy
			delete temp_parms;
		}

		// Vehicle block
		if (pEnt->m_pVehicle)
		{
			Vehicle_t* tempVehicle = new Vehicle_t;

			// (re)register the vehicle type by name - the index may differ from the one
			// that was saved, because g_vehicleInfo is rebuilt in spawn order after a load
			const int vehicleIndex = BG_VehicleGetIndex(pEnt->NPC_type);

			EvaluateFields(savefields_gVHIC, tempVehicle,
				reinterpret_cast<byte*>(pEntOriginal->m_pVehicle),
				INT_ID('V', 'H', 'I', 'C'));

			if (pEntOriginal->m_pVehicle)
			{
				pEnt->m_pVehicle = pEntOriginal->m_pVehicle;
			}
			else
			{
				pEnt->m_pVehicle = static_cast<Vehicle_t*>(
					gi.Malloc(sizeof(Vehicle_t), TAG_G_ALLOC, qfalse));
			}

			*pEnt->m_pVehicle = *tempVehicle;
			delete tempVehicle;

			// The save only stores the g_vehicleInfo index. If another vehicle type was
			// registered before it (e.g. a swoop that no longer exists), that index now
			// points to an empty entry whose function pointers are NULL, and
			// ClientThink_real crashes calling m_pVehicleInfo->Inhabited(). Re-hook by name.
			if (vehicleIndex != VEHICLE_NONE)
			{
				pEnt->m_pVehicle->m_pVehicleInfo = &g_vehicleInfo[vehicleIndex];
			}
		}

		{
			saved_game.read_chunk(
				INT_ID('G', 'H', 'L', '2'));

			gi.G2API_LoadGhoul2Models(pEnt->ghoul2, nullptr);
		}

		if (pEnt->s.eType == ET_MOVER && pEnt->s.loopSound > 0)
		{
			if (VALIDSTRING(pEnt->soundSet))
			{
				extern int BMS_MID;
				pEnt->s.loopSound = CAS_GetBModelSound(pEnt->soundSet, BMS_MID);
				if (pEnt->s.loopSound == -1)
				{
					pEnt->s.loopSound = 0;
				}
			}
		}

		pEnt->waypoint = 0;

		const qboolean qb_linked = pEnt->linked;
		pEnt->linked = qfalse;
		if (qb_linked)
		{
			gi.linkentity(pEnt);
		}

		delete pEntOriginal;
	}

	TIMER_Load();

	if (!qbAutosave)
	{
		for (i = iPreviousEntRead + 1; i < globals.num_entities; i++)
		{
			if (g_entities[i].inuse)
			{
				G_FreeEntity(&g_entities[i]);
			}
		}

		Quake3Game()->ClearEntityList();
		IIcarusInterface::GetIcarus()->Load();

		static int i_blah = 1234;

		saved_game.read_chunk<int32_t>(
			INT_ID('I', 'C', 'O', 'K'),
			i_blah);
	}

	if (!qbAutosave)
	{
		ReadInUseBits();
	}

	ClearGrappleAndStunAfterLoad();
}

extern void CG_WriteTheEvilCGHackStuff();
extern void G_NPCDownSave(); // (g_combat.cpp: the mission NPCs that are down)
extern void G_NPCDownLoad();

void WriteLevel(const qboolean qbAutosave)
{
	// the MP map powerups are not saved: write the real force levels (2026-12-03, g_items.cpp)
	G_MPPowerupsRestoreAll();

	if (!qbAutosave) //-always save the client
	{
		// write out one client - us!
		//
		assert(level.maxclients == 1);
		// I'll need to know if this changes, otherwise I'll need to change the way ReadGame works
		const gclient_t client = level.clients[0];
		enumerate_fields(savefields_gClient, &client, INT_ID('G', 'C', 'L', 'I'));
		WriteLevelLocals(); // level_locals_t level
	}

	OBJ_SaveObjectiveData();
	fx_write();

	/////////////
	G_NPCDownSave();
	WriteGEntities(qbAutosave);
	Quake3Game()->VariableSave();
	G_LoadSave_WriteMiscData();
	CG_WriteTheEvilCGHackStuff();

	// (Do NOT put any write-code below this line)
	//
	// put out an end-marker so that the load code can check everything was read in...
	//
	static int iDONE = 1234;

	ojk::SavedGameHelper saved_game(
		gi.saved_game);

	saved_game.write_chunk<int32_t>(
		INT_ID('D', 'O', 'N', 'E'),
		iDONE);
}

extern void CG_ReadTheEvilCGHackStuff();

extern void G_ThingsAfterLoad();

void ReadLevel(const qboolean qbAutosave, const qboolean qbLoadTransition)
{
	ojk::SavedGameHelper saved_game(gi.saved_game);

	if (qbLoadTransition)
	{
		assert(0);

		// Read & throw away gclient info
		gclient_t* junkClient = new gclient_t;
		EvaluateFields(savefields_gClient, junkClient,
			reinterpret_cast<byte*>(&level.clients[0]),
			INT_ID('G', 'C', 'L', 'I'));
		delete junkClient;

		ReadLevelLocals();

		saved_game.read_chunk(INT_ID('O', 'B', 'J', 'T'));
	}
	else
	{
		if (!qbAutosave)
		{
			assert(level.maxclients == 1);

			gclient_t* GClient = new gclient_t;
			EvaluateFields(savefields_gClient, GClient,
				reinterpret_cast<byte*>(&level.clients[0]),
				INT_ID('G', 'C', 'L', 'I'));

			level.clients[0] = *GClient; // struct copy
			delete GClient;

			// the player is not a "-2" client, so ReadGEntities() does not clear these
			ClearSaberStringPointers(&level.clients[0]);
			G_MPPowerupsClear(&level.clients[0]); // game-only, not in the save (g_items.cpp)

			ReadLevelLocals();
		}

		OBJ_LoadObjectiveData();
	}

	fx_read();
	ReadGEntities(qbAutosave);
	G_NPCDownLoad();
	Quake3Game()->VariableLoad();
	G_LoadSave_ReadMiscData();
	CG_ReadTheEvilCGHackStuff();

	// Restore static crate collision after the map state is loaded.
	G_ThingsAfterLoad();

	static int iDONE = 1234;
	saved_game.read_chunk<int32_t>(INT_ID('D', 'O', 'N', 'E'), iDONE);
}

extern int killPlayerTimer;

qboolean game_allowed_to_save_here()
{
	return static_cast<qboolean>(!in_camera && !killPlayerTimer);
}

//////////////////// eof /////////////////////