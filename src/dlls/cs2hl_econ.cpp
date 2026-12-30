// CS2HL - economy: money, buying, kill rewards, friendly fire penalties
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "weapons.h"
#include "player.h"
#include "gamerules.h"
#include "cs2hl_shared.h"
#include "cs2hl_econ.h"
#include "UserMessages.h"

static void CS2HL_SendResult(CBasePlayer* pPlayer, int code, int itemIndex)
{
	if (!pPlayer)
		return;

	MESSAGE_BEGIN(MSG_ONE, gmsgCS2HLResult, NULL, pPlayer->pev);
	WRITE_BYTE(code);
	WRITE_BYTE(itemIndex);
	MESSAGE_END();
}

static CBasePlayer* CS2HL_ResolvePlayer(entvars_t* pev)
{
	for (int i = 0; i < 4 && pev != NULL; ++i)
	{
		if ((pev->flags & FL_CLIENT) != 0 && pev->classname && FStrEq(STRING(pev->classname), "player"))
		{
			CBaseEntity* pEntity = CBaseEntity::Instance(pev);
			if (pEntity && pEntity->IsPlayer())
				return static_cast<CBasePlayer*>(pEntity);
		}

		if (FNullEnt(pev->owner))
			break;

		pev = VARS(pev->owner);
	}

	return NULL;
}

static CBasePlayerWeapon* CS2HL_FindWeapon(CBasePlayer* pPlayer, const char* classname)
{
	if (!pPlayer || !classname)
		return NULL;

	for (int i = 0; i < MAX_ITEM_TYPES; ++i)
	{
		for (CBasePlayerItem* pItem = pPlayer->m_rgpPlayerItems[i]; pItem != NULL; pItem = pItem->m_pNext)
		{
			if (pItem->pev->classname && strcmp(STRING(pItem->pev->classname), classname) == 0)
				return pItem->GetWeaponPtr();
		}
	}

	return NULL;
}

void CS2HL_SendMoney(CBasePlayer* pPlayer, int delta)
{
	if (!pPlayer)
		return;

	MESSAGE_BEGIN(MSG_ONE, gmsgCS2HLMoney, NULL, pPlayer->pev);
	WRITE_LONG(pPlayer->m_iMoney);
	WRITE_LONG(delta);
	MESSAGE_END();
}

void CS2HL_SendMode(CBasePlayer* pPlayer)
{
	if (!pPlayer)
		return;

	MESSAGE_BEGIN(MSG_ONE, gmsgCS2HLMode, NULL, pPlayer->pev);
	WRITE_BYTE(pPlayer->m_iCS2HLMode ? 1 : 0);
	MESSAGE_END();
}

void CS2HL_AddMoney(CBasePlayer* pPlayer, int delta)
{
	if (!pPlayer)
		return;

	const int before = pPlayer->m_iMoney;
	int after = before + delta;
	if (after < 0)
		after = 0;

	const int applied = after - before;
	pPlayer->m_iMoney = after;

	if (applied != 0)
		CS2HL_SendMoney(pPlayer, applied);
}

bool CS2HL_GiveWeapon(CBasePlayer* pPlayer, const char* classname)
{
	if (!pPlayer || !classname)
		return false;

	pPlayer->m_bCS2HLAllowGive = true;
	pPlayer->GiveNamedItem(classname);
	pPlayer->m_bCS2HLAllowGive = false;

	return pPlayer->HasNamedPlayerItem(classname);
}

void CS2HL_EnsureLoadout(CBasePlayer* pPlayer)
{
	if (!pPlayer)
		return;

	if (pPlayer->m_iMoney < 0)
		pPlayer->m_iMoney = 0;

	const char* startWeapon = pPlayer->m_iCS2HLMode ? "weapon_cs2_knife" : "weapon_crowbar";
	if (!pPlayer->HasNamedPlayerItem(startWeapon))
	{
		CS2HL_GiveWeapon(pPlayer, startWeapon);

		CBasePlayerWeapon* pStart = CS2HL_FindWeapon(pPlayer, startWeapon);
		if (pStart && pPlayer->m_pActiveItem == NULL)
		{
			pPlayer->SwitchWeapon(pStart);
			pStart->UpdateItemInfo();
		}
	}

	if (!pPlayer->m_iCS2HLMode && !pPlayer->HasNamedPlayerItem("weapon_9mmhandgun"))
		CS2HL_GiveWeapon(pPlayer, "weapon_9mmhandgun");

	CS2HL_SendMode(pPlayer);
	CS2HL_SendMoney(pPlayer, 0);
}

void CS2HL_SetMode(CBasePlayer* pPlayer, int enabled)
{
	if (!pPlayer)
		return;

	const int mode = enabled ? 1 : 0;
	if (pPlayer->m_iCS2HLMode == mode)
	{
		CS2HL_SendMode(pPlayer);
		return;
	}

	pPlayer->m_iCS2HLMode = mode;

	if (!mode)
	{
		// Switching to classic Half-Life mode removes all CS2 weapons from the inventory.
		for (int i = 0; i < MAX_ITEM_TYPES; ++i)
		{
			CBasePlayerItem* pItem = pPlayer->m_rgpPlayerItems[i];
			while (pItem)
			{
				CBasePlayerItem* pNext = pItem->m_pNext;
				const char* cls = pItem->pev->classname ? STRING(pItem->pev->classname) : "";
				if (strncmp(cls, "weapon_cs2_", 11) == 0)
				{
					pPlayer->RemovePlayerItem(pItem);
					pItem->Kill();
				}
				pItem = pNext;
			}
		}
		if (pPlayer->m_pActiveItem == NULL)
			pPlayer->SelectItem("weapon_crowbar");
	}

	CS2HL_EnsureLoadout(pPlayer);
}

void CS2HL_OnClientBuy(CBasePlayer* pPlayer, int itemIndex)
{
	if (!pPlayer)
		return;

	if (itemIndex < 0 || itemIndex >= cs2hl::MENU_ITEM_COUNT)
	{
		CS2HL_SendResult(pPlayer, cs2hl::RESULT_BAD_ITEM, 0);
		return;
	}

	if (pPlayer->pev->deadflag != DEAD_NO || pPlayer->pev->health <= 0)
	{
		CS2HL_SendResult(pPlayer, cs2hl::RESULT_DEAD, itemIndex);
		return;
	}

	const cs2hl::MenuItemDef& def = cs2hl::g_MenuItems[itemIndex];
	if (def.category == cs2hl::CAT_CS2 && !pPlayer->m_iCS2HLMode)
	{
		CS2HL_SendResult(pPlayer, cs2hl::RESULT_MODE_DISABLED, itemIndex);
		return;
	}
	CBasePlayerWeapon* pExisting = CS2HL_FindWeapon(pPlayer, def.classname);

	if (pExisting)
	{
		const int refillPrice = cs2hl::RefillPrice(def.price);
		bool bUsesAmmo = pExisting->iMaxClip() != WEAPON_NOCLIP;
		bool bFull = true;

		if (bUsesAmmo)
		{
			const int maxClip = pExisting->iMaxClip();
			int maxAmmo = pExisting->iMaxAmmo1();
			if (maxAmmo < 0)
				maxAmmo = 0;

			const int ammoIndex = pExisting->PrimaryAmmoIndex();
			const int reserve = (ammoIndex >= 0 && ammoIndex < MAX_AMMO_SLOTS) ? pPlayer->m_rgAmmo[ammoIndex] : 0;

			bFull = (pExisting->m_iClip >= maxClip) && (reserve >= maxAmmo);
		}

		if (bFull)
		{
			CS2HL_SendResult(pPlayer, cs2hl::RESULT_ALREADY_FULL, itemIndex);
			return;
		}

		if (pPlayer->m_iMoney < refillPrice)
		{
			CS2HL_SendResult(pPlayer, cs2hl::RESULT_NO_MONEY, itemIndex);
			return;
		}

		CS2HL_AddMoney(pPlayer, -refillPrice);

		if (bUsesAmmo)
		{
			pExisting->m_iClip = pExisting->iMaxClip();

			const int ammoIndex = pExisting->PrimaryAmmoIndex();
			if (ammoIndex >= 0 && ammoIndex < MAX_AMMO_SLOTS)
			{
				const int maxAmmo = pExisting->iMaxAmmo1();
				if (maxAmmo > 0)
					pPlayer->m_rgAmmo[ammoIndex] = maxAmmo;
				pPlayer->SendSingleAmmoUpdate(ammoIndex);
			}

			pExisting->UpdateItemInfo();
			if (pPlayer->m_pActiveItem)
				pPlayer->m_pActiveItem->UpdateItemInfo();
		}

		CS2HL_SendResult(pPlayer, cs2hl::RESULT_REFILLED, itemIndex);
		return;
	}

	if (pPlayer->m_iMoney < def.price)
	{
		CS2HL_SendResult(pPlayer, cs2hl::RESULT_NO_MONEY, itemIndex);
		return;
	}

	CS2HL_AddMoney(pPlayer, -def.price);

	if (!CS2HL_GiveWeapon(pPlayer, def.classname))
	{
		CS2HL_AddMoney(pPlayer, def.price);
		CS2HL_SendResult(pPlayer, cs2hl::RESULT_BAD_ITEM, itemIndex);
		return;
	}

	CBasePlayerWeapon* pAdded = CS2HL_FindWeapon(pPlayer, def.classname);
	if (pAdded && pPlayer->m_pActiveItem != pAdded)
	{
		pPlayer->SwitchWeapon(pAdded);
		pAdded->UpdateItemInfo();
	}

	CS2HL_SendResult(pPlayer, cs2hl::RESULT_OK, itemIndex);
}

int CS2HL_RewardForClassname(const char* classname)
{
	if (!classname)
		return 0;

	struct RewardEntry
	{
		const char* classname;
		int reward;
	};

	static const RewardEntry kRewards[] = {
		{"monster_human_grunt", 450},
		{"monster_hgrunt_dead", 0},
		{"monster_grunt_repel", 450},
		{"monster_human_assassin", 600},
		{"monster_alien_slave", 350},
		{"monster_vortigaunt", 350},
		{"monster_alien_grunt", 650},
		{"monster_alien_controller", 600},
		{"monster_ichthyosaur", 500},
		{"monster_tentacle", 500},
		{"monster_barnacle", 250},
		{"monster_sentry", 500},
		{"monster_turret", 500},
		{"monster_miniturret", 500},
		{"monster_apache", 700},
		{"monster_osprey", 800},
		{"monster_gargantua", 1000},
		{"monster_bigmomma", 1000},
		{"monster_nihilanth", 2000},
		{"monster_leech", 200},
		{"monster_flyer_flock", 100},
		{"monster_roach", 0},
		{"monster_cockroach", 0},
		{"monster_gman", 0},
		{"monster_generic", 0},
		{"monster_barney", 0},
		{"monster_barney_dead", 0},
		{"monster_scientist", 0},
		{"monster_scientist_dead", 0},
		{"monster_sitting_scientist", 0},
		{"monster_cine_barney", 0},
		{"monster_cine_scientist", 0},
		{"monster_cine_panther", 0},
		{"monster_cine2_scientist", 0},
		{"monster_cine2_hvyweapons", 0},
		{"monster_cine2_slave", 0},
		{"monster_cine3_barney", 0},
		{"monster_cine3_scientist", 0},
		{"monster_hevsuit_dead", 0},
		{"monster_furniture", 0},
		{"monster_satchel", 0},
		{"monster_snark", 0},
		{"monster_tripmine", 0},
		{"monster_mortar", 0},
		{"monster_player", 0},
	};

	for (const RewardEntry& entry : kRewards)
	{
		if (strcmp(classname, entry.classname) == 0)
			return entry.reward;
	}

	if (strncmp(classname, "monster_", 8) == 0)
		return 300;

	return 0;
}

static bool CS2HL_IsAlly(CBaseEntity* pEntity)
{
	if (!pEntity)
		return false;

	const int classify = pEntity->Classify();
	return classify == CLASS_PLAYER_ALLY || classify == CLASS_HUMAN_PASSIVE;
}

void CS2HL_OnDamageToVictim(entvars_t* pevVictim, entvars_t* pevAttacker, float flDamage)
{
	if (!pevVictim || !pevAttacker || flDamage <= 0.0f)
		return;

	if (pevVictim == pevAttacker)
		return;

	// Do not penalize damage to an already dead victim.
	if (pevVictim->health <= 0.0f || pevVictim->deadflag != DEAD_NO)
		return;

	CBaseEntity* pVictim = CBaseEntity::Instance(pevVictim);
	if (!CS2HL_IsAlly(pVictim))
		return;

	CBasePlayer* pAttacker = CS2HL_ResolvePlayer(pevAttacker);
	if (!pAttacker)
		return;

	CS2HL_AddMoney(pAttacker, -cs2hl::FF_PENALTY);
}

void CS2HL_OnMonsterKilled(entvars_t* pevVictim, entvars_t* pevAttacker)
{
	if (!pevVictim || !pevAttacker)
		return;

	if (pevVictim == pevAttacker)
		return;

	CBasePlayer* pAttacker = CS2HL_ResolvePlayer(pevAttacker);
	if (!pAttacker)
		return;

	CBaseEntity* pVictim = CBaseEntity::Instance(pevVictim);
	const char* classname = STRING(pevVictim->classname);

	if (CS2HL_IsAlly(pVictim))
	{
		// Extra penalty for actually killing an ally (the damage event itself was already penalized).
		CS2HL_AddMoney(pAttacker, -cs2hl::ALLY_KILL_PENALTY);
		return;
	}

	const int reward = CS2HL_RewardForClassname(classname);
	if (reward > 0)
		CS2HL_AddMoney(pAttacker, reward);
}
