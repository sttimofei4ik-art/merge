// CS2HL - server side economy/mode helpers
#pragma once

#include "extdll.h"

class CBasePlayer;

// Initializes/updates the player's loadout after Spawn or Restore and syncs money/mode to the client.
void CS2HL_EnsureLoadout(CBasePlayer* pPlayer);
bool CS2HL_GiveWeapon(CBasePlayer* pPlayer, const char* classname);
void CS2HL_SendMoney(CBasePlayer* pPlayer, int delta);
void CS2HL_SendMode(CBasePlayer* pPlayer);
void CS2HL_AddMoney(CBasePlayer* pPlayer, int delta);
void CS2HL_SetMode(CBasePlayer* pPlayer, int enabled);
void CS2HL_OnClientBuy(CBasePlayer* pPlayer, int itemIndex);
void CS2HL_OnMonsterKilled(entvars_t* pevVictim, entvars_t* pevAttacker);
void CS2HL_OnDamageToVictim(entvars_t* pevVictim, entvars_t* pevAttacker, float flDamage);
int CS2HL_RewardForClassname(const char* classname);
