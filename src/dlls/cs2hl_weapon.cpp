// CS2HL - CS2-style weapons implemented as server-authoritative GoldSrc weapons
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "weapons.h"
#include "player.h"
#include "gamerules.h"
#include "cs2hl_shared.h"

namespace
{
	struct CS2WeaponSpec
	{
		const char* classname;
		const char* viewModel;
		const char* worldModel;
		const char* playerModel;
		const char* ammoName;
		int maxClip;
		int maxCarry;
		int defaultAmmo;
		int slot;
		int pos;
		int weight;
		int flags;
		bool automatic;
		bool melee;
		bool scoped;
		int bullets;
		int damage;
		int bulletType;
		float spread;
		float cycleTime;
		float reloadTime;
		int drawAnim;
		int idleAnim;
		int reloadAnim;
		int shootCount;
		int shootAnim[3];
		const char* fireSounds[3];
		int fireSoundCount;
		const char* drawSound;
		const char* reloadSound;
		const char* animExt;
	};

	enum CS2SpecIndex
	{
		SPEC_KNIFE = 0,
		SPEC_GLOCK,
		SPEC_USP,
		SPEC_DEAGLE,
		SPEC_MP7,
		SPEC_AK47,
		SPEC_M4A1,
		SPEC_AWP,
		SPEC_XM1014,
		SPEC_M249,
		SPEC_COUNT
	};

	// All strings point to static literals. Ammo pools are unique per CS2 weapon.
	const CS2WeaponSpec g_CS2Specs[SPEC_COUNT] = {
		// Knife
		{
			"weapon_cs2_knife", "models/cs2hl/v_knife.mdl", "models/w_crowbar.mdl", "models/p_crowbar.mdl",
			nullptr, -1, -1, 0, 0, 1, 0, 0, false, true, false, 0, 40, BULLET_PLAYER_CROWBAR, 0.0f, 0.45f, 0.0f,
			3, 0, 0, 2, {1, 4, 0},
			{"cs2hl/knife_slash1.wav", "cs2hl/knife_slash2.wav", "cs2hl/knife_stab.wav"}, 3,
			"cs2hl/knife_deploy.wav", "cs2hl/knife_hit.wav", "crowbar"
		},
		// Glock-18
		{
			"weapon_cs2_glock", "models/cs2hl/v_glock18.mdl", "models/w_9mmhandgun.mdl", "models/p_9mmhandgun.mdl",
			"cs2_glock", 20, 120, 60, 1, 2, 10, 0, false, false, false, 1, 30, BULLET_PLAYER_9MM, 0.012f, 0.16f, 1.6f,
			8, 0, 7, 1, {5, 0, 0},
			{"cs2hl/glock_fire1.wav", "cs2hl/glock_fire2.wav", nullptr}, 2,
			"cs2hl/glock_draw.wav", "cs2hl/glock_reload.wav", "onehanded"
		},
		// USP-S
		{
			"weapon_cs2_usp", "models/cs2hl/v_usp.mdl", "models/w_9mmhandgun.mdl", "models/p_9mmhandgun.mdl",
			"cs2_usp", 12, 24, 24, 1, 3, 11, 0, false, false, false, 1, 35, BULLET_PLAYER_9MM, 0.010f, 0.18f, 1.8f,
			6, 0, 5, 1, {1, 0, 0},
			{"cs2hl/usp_fire1.wav", "cs2hl/usp_fire2.wav", nullptr}, 2,
			"cs2hl/usp_draw.wav", "cs2hl/usp_reload.wav", "onehanded"
		},
		// Desert Eagle
		{
			"weapon_cs2_deagle", "models/cs2hl/v_deagle.mdl", "models/w_357.mdl", "models/p_357.mdl",
			"cs2_deagle", 7, 35, 21, 1, 4, 14, 0, false, false, false, 1, 63, BULLET_PLAYER_357, 0.012f, 0.28f, 1.8f,
			5, 0, 4, 2, {1, 2, 0},
			{"cs2hl/deagle_fire1.wav", "cs2hl/deagle_fire2.wav", nullptr}, 2,
			"cs2hl/deagle_draw.wav", "cs2hl/deagle_reload.wav", "onehanded"
		},
		// MP7 (uses the ported v_mp5 model with MP7 textures)
		{
			"weapon_cs2_mp7", "models/cs2hl/v_mp5.mdl", "models/w_9mmAR.mdl", "models/p_9mmAR.mdl",
			"cs2_mp7", 30, 120, 60, 2, 3, 15, 0, true, false, false, 1, 29, BULLET_PLAYER_MP5, 0.016f, 0.075f, 2.2f,
			2, 0, 1, 3, {3, 4, 5},
			{"cs2hl/mp7_fire1.wav", "cs2hl/mp7_fire2.wav", nullptr}, 2,
			"cs2hl/mp7_draw.wav", "cs2hl/mp7_reload.wav", "mp5"
		},
		// AK-47
		{
			"weapon_cs2_ak47", "models/cs2hl/v_ak47.mdl", "models/w_9mmAR.mdl", "models/p_9mmAR.mdl",
			"cs2_ak", 30, 90, 60, 2, 4, 18, 0, true, false, false, 1, 36, BULLET_PLAYER_MP5, 0.018f, 0.095f, 2.4f,
			2, 0, 1, 3, {3, 4, 5},
			{"cs2hl/ak47_fire1.wav", "cs2hl/ak47_fire2.wav", nullptr}, 2,
			"cs2hl/ak47_draw.wav", "cs2hl/ak47_reload.wav", "mp5"
		},
		// M4A1-S
		{
			"weapon_cs2_m4a1", "models/cs2hl/v_m4a1.mdl", "models/w_9mmAR.mdl", "models/p_9mmAR.mdl",
			"cs2_m4", 20, 80, 40, 2, 5, 18, 0, true, false, false, 1, 33, BULLET_PLAYER_MP5, 0.014f, 0.085f, 2.4f,
			5, 0, 4, 3, {1, 2, 3},
			{"cs2hl/m4a1_fire1.wav", nullptr, nullptr}, 1,
			"cs2hl/m4a1_draw.wav", "cs2hl/m4a1_reload.wav", "mp5"
		},
		// AWP
		{
			"weapon_cs2_awp", "models/cs2hl/v_awp.mdl", "models/w_crossbow.mdl", "models/p_crossbow.mdl",
			"cs2_awp", 10, 30, 20, 3, 4, 20, 0, false, false, true, 1, 115, BULLET_PLAYER_357, 0.0015f, 1.35f, 2.8f,
			5, 0, 4, 3, {1, 2, 3},
			{"cs2hl/awp_fire1.wav", nullptr, nullptr}, 1,
			"cs2hl/awp_draw.wav", "cs2hl/awp_reload.wav", "crossbow"
		},
		// XM1014
		{
			"weapon_cs2_xm1014", "models/cs2hl/v_xm1014.mdl", "models/w_shotgun.mdl", "models/p_shotgun.mdl",
			"cs2_xm1014", 7, 32, 14, 3, 5, 16, 0, false, false, false, 6, 20, BULLET_PLAYER_BUCKSHOT, 0.055f, 0.30f, 2.4f,
			6, 0, 5, 2, {1, 2, 0},
			{"cs2hl/xm1014_fire1.wav", nullptr, nullptr}, 1,
			"cs2hl/xm1014_draw.wav", "cs2hl/xm1014_reload.wav", "shotgun"
		},
		// M249
		{
			"weapon_cs2_m249", "models/cs2hl/v_m249.mdl", "models/w_9mmAR.mdl", "models/p_9mmAR.mdl",
			"cs2_m249", 100, 200, 150, 4, 4, 21, 0, true, false, false, 1, 35, BULLET_PLAYER_MP5, 0.045f, 0.075f, 3.8f,
			4, 0, 3, 2, {1, 2, 0},
			{"cs2hl/m249_fire1.wav", "cs2hl/m249_fire2.wav", nullptr}, 2,
			"cs2hl/m249_draw.wav", "cs2hl/m249_reload.wav", "mp5"
		}
	};

	const CS2WeaponSpec& GetSpec(int index)
	{
		return g_CS2Specs[index];
	}
}

class CWeaponCS2 : public CBasePlayerWeapon
{
public:
	virtual const CS2WeaponSpec& Spec() const = 0;

	void Spawn() override
	{
		Precache();
		pev->classname = MAKE_STRING(Spec().classname);
		m_iId = SpecId(Spec());
		SET_MODEL(ENT(pev), Spec().worldModel);
		m_iDefaultAmmo = Spec().defaultAmmo;
		m_iClip = (Spec().maxClip == WEAPON_NOCLIP) ? -1 : 0;
		m_ForceSendAnimations = true;
		FallInit();
	}

	void Precache() override
	{
		const CS2WeaponSpec& s = Spec();
		PRECACHE_MODEL((char*)s.viewModel);
		PRECACHE_MODEL((char*)s.worldModel);
		PRECACHE_MODEL((char*)s.playerModel);
		PRECACHE_SOUND("weapons/357_cock1.wav");
		for (int i = 0; i < s.fireSoundCount; ++i)
		{
			if (s.fireSounds[i])
				PRECACHE_SOUND((char*)s.fireSounds[i]);
		}
		if (s.drawSound)
			PRECACHE_SOUND((char*)s.drawSound);
		if (s.reloadSound)
			PRECACHE_SOUND((char*)s.reloadSound);
		if (s.scoped)
			PRECACHE_SOUND("weapons/zoom.wav");
	}

	bool GetItemInfo(ItemInfo* p) override
	{
		const CS2WeaponSpec& s = Spec();
		p->pszName = s.classname;
		p->pszAmmo1 = s.ammoName;
		p->iMaxAmmo1 = s.ammoName ? s.maxCarry : -1;
		p->pszAmmo2 = nullptr;
		p->iMaxAmmo2 = -1;
		p->iMaxClip = s.maxClip;
		p->iSlot = s.slot;
		p->iPosition = s.pos;
		p->iFlags = s.flags;
		p->iId = m_iId = SpecId(s);
		p->iWeight = s.weight;
		return true;
	}

	int iItemSlot() override { return Spec().slot; }
	bool UseDecrement() override { return true; }

	void SendWeaponAnim(int iAnim, int body = 0) override
	{
		const bool old = m_ForceSendAnimations;
		m_ForceSendAnimations = true;
		CBasePlayerWeapon::SendWeaponAnim(iAnim, body);
		m_ForceSendAnimations = old;
	}

	bool Deploy() override
	{
		const CS2WeaponSpec& s = Spec();
		m_ForceSendAnimations = true;
		if (!DefaultDeploy(s.viewModel, s.playerModel, s.drawAnim, s.animExt))
			return false;

		if (s.drawSound)
			EMIT_SOUND_DYN(ENT(m_pPlayer->pev), CHAN_WEAPON, s.drawSound, 1.0f, ATTN_NORM, 0, PITCH_NORM);

		if (s.scoped)
			m_pPlayer->m_iFOV = 0;
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 1.0f;
		ResetEmptySound();
		return true;
	}

	void Holster() override
	{
		if (Spec().scoped && m_pPlayer->m_iFOV != 0)
			m_pPlayer->m_iFOV = 0;
		m_ForceSendAnimations = true;
		CBasePlayerWeapon::Holster();
	}

	void PrimaryAttack() override
	{
		const CS2WeaponSpec& s = Spec();
		if (s.melee)
		{
			if ((m_pPlayer->m_afButtonPressed & IN_ATTACK) == 0)
				return;
			KnifeAttack(false);
			return;
		}

		if (!s.automatic && (m_pPlayer->m_afButtonPressed & IN_ATTACK) == 0)
			return;

		if (m_pPlayer->pev->waterlevel == 3)
		{
			PlayEmptySound();
			m_flNextPrimaryAttack = UTIL_WeaponTimeBase() + 0.25f;
			return;
		}

		if (m_iClip <= 0)
		{
			PlayEmptySound();
			m_flNextPrimaryAttack = UTIL_WeaponTimeBase() + 0.25f;
			if (m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0)
			{
				if (m_iClip == 0)
					m_pPlayer->SetSuitUpdate("!HEV_AMO0", false, 0);
			}
			return;
		}

		--m_iClip;

		m_pPlayer->pev->effects = (int)(m_pPlayer->pev->effects) | EF_MUZZLEFLASH;
		m_pPlayer->SetAnimation(PLAYER_ATTACK1);
		m_pPlayer->m_iWeaponVolume = LOUD_GUN_VOLUME;
		m_pPlayer->m_iWeaponFlash = BRIGHT_GUN_FLASH;

		UTIL_MakeVectors(m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle);
		const Vector vecSrc = m_pPlayer->GetGunPosition();
		const Vector vecAiming = gpGlobals->v_forward;
		const Vector vecSpread(s.spread, s.spread, s.spread);

		m_pPlayer->FireBulletsPlayer(s.bullets, vecSrc, vecAiming, vecSpread, 8192.0f,
			s.bulletType, 4, s.damage, m_pPlayer->pev, m_pPlayer->random_seed);

		if (s.fireSoundCount > 0)
		{
			const int idx = s.fireSoundCount > 1 ? RANDOM_LONG(0, s.fireSoundCount - 1) : 0;
			EMIT_SOUND_DYN(ENT(m_pPlayer->pev), CHAN_WEAPON, s.fireSounds[idx], 1.0f, ATTN_NORM, 0,
				PITCH_NORM + RANDOM_LONG(-3, 3));
		}

		if (s.scoped)
			m_pPlayer->m_iFOV = 0;

		m_flNextPrimaryAttack = GetNextAttackDelay(s.cycleTime);
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 5.0f;

		if (m_iClip == 0 && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0)
			m_pPlayer->SetSuitUpdate("!HEV_AMO0", false, 0);
	}

	void SecondaryAttack() override
	{
		const CS2WeaponSpec& s = Spec();
		if (s.melee)
		{
			if ((m_pPlayer->m_afButtonPressed & IN_ATTACK2) == 0)
				return;
			KnifeAttack(true);
			return;
		}

		if (s.scoped)
		{
			if ((m_pPlayer->m_afButtonPressed & IN_ATTACK2) == 0)
				return;
			if (m_pPlayer->m_iFOV == 0)
				m_pPlayer->m_iFOV = 40;
			else if (m_pPlayer->m_iFOV == 40)
				m_pPlayer->m_iFOV = 20;
			else
				m_pPlayer->m_iFOV = 0;
			EMIT_SOUND_DYN(ENT(m_pPlayer->pev), CHAN_WEAPON, "weapons/zoom.wav", 0.8f, ATTN_NORM, 0, 100);
			m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.2f;
		}
	}

	void Reload() override
	{
		const CS2WeaponSpec& s = Spec();
		if (s.melee || m_iPrimaryAmmoType < 0)
			return;
		if (m_iClip >= iMaxClip())
			return;
		if (m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0)
			return;

		if (DefaultReload(iMaxClip(), s.reloadAnim, s.reloadTime))
		{
			if (s.reloadSound)
				EMIT_SOUND_DYN(ENT(m_pPlayer->pev), CHAN_ITEM, s.reloadSound, 1.0f, ATTN_NORM, 0, PITCH_NORM);
			m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + s.reloadTime + 0.2f;
		}
	}

	void WeaponIdle() override
	{
		ResetEmptySound();
		const CS2WeaponSpec& s = Spec();
		if (m_flTimeWeaponIdle > UTIL_WeaponTimeBase())
			return;
		if (!s.melee && m_iClip == 0 && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] > 0)
		{
			Reload();
			return;
		}
		SendWeaponAnim(s.idleAnim);
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + UTIL_SharedRandomFloat(m_pPlayer->random_seed, 4.0f, 8.0f);
	}

private:
	static int SpecId(const CS2WeaponSpec& s)
	{
		if (strcmp(s.classname, "weapon_cs2_knife") == 0) return cs2hl::WPN_CS2_KNIFE;
		if (strcmp(s.classname, "weapon_cs2_glock") == 0) return cs2hl::WPN_CS2_GLOCK;
		if (strcmp(s.classname, "weapon_cs2_usp") == 0) return cs2hl::WPN_CS2_USP;
		if (strcmp(s.classname, "weapon_cs2_deagle") == 0) return cs2hl::WPN_CS2_DEAGLE;
		if (strcmp(s.classname, "weapon_cs2_mp7") == 0) return cs2hl::WPN_CS2_MP7;
		if (strcmp(s.classname, "weapon_cs2_ak47") == 0) return cs2hl::WPN_CS2_AK47;
		if (strcmp(s.classname, "weapon_cs2_m4a1") == 0) return cs2hl::WPN_CS2_M4A1;
		if (strcmp(s.classname, "weapon_cs2_awp") == 0) return cs2hl::WPN_CS2_AWP;
		if (strcmp(s.classname, "weapon_cs2_xm1014") == 0) return cs2hl::WPN_CS2_XM1014;
		if (strcmp(s.classname, "weapon_cs2_m249") == 0) return cs2hl::WPN_CS2_M249;
		return cs2hl::WPN_CS2_KNIFE;
	}

	void KnifeAttack(bool stab)
	{
		const CS2WeaponSpec& s = Spec();

		UTIL_MakeVectors(m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle);
		const Vector vecSrc = m_pPlayer->GetGunPosition();
		const Vector vecEnd = vecSrc + gpGlobals->v_forward * (stab ? 56.0f : 48.0f);
		TraceResult tr;
		UTIL_TraceLine(vecSrc, vecEnd, dont_ignore_monsters, ENT(m_pPlayer->pev), &tr);
		if (tr.flFraction >= 1.0f)
			UTIL_TraceHull(vecSrc, vecEnd, dont_ignore_monsters, head_hull, ENT(m_pPlayer->pev), &tr);

		bool hitEntity = false;
		if (tr.flFraction < 1.0f)
		{
			CBaseEntity* pEntity = CBaseEntity::Instance(tr.pHit);
			if (pEntity)
			{
				hitEntity = true;
				ClearMultiDamage();
				pEntity->TraceAttack(m_pPlayer->pev, stab ? 65.0f : (float)s.damage,
					gpGlobals->v_forward, &tr, DMG_CLUB | DMG_SLASH);
				ApplyMultiDamage(m_pPlayer->pev, m_pPlayer->pev);

				if (pEntity->Classify() != CLASS_NONE && pEntity->Classify() != CLASS_MACHINE)
					EMIT_SOUND_DYN(ENT(m_pPlayer->pev), CHAN_ITEM, s.reloadSound, 1.0f, ATTN_NORM, 0, PITCH_NORM);
				else
					DecalGunshot(&tr, BULLET_PLAYER_CROWBAR);
			}
		}

		SendWeaponAnim(s.shootAnim[stab ? 1 : 0]);
		if (!hitEntity)
		{
			const int idx = stab ? 2 : RANDOM_LONG(0, 1);
			EMIT_SOUND_DYN(ENT(m_pPlayer->pev), CHAN_WEAPON, s.fireSounds[idx], 1.0f, ATTN_NORM, 0, PITCH_NORM);
		}
		m_pPlayer->SetAnimation(PLAYER_ATTACK1);
		m_pPlayer->m_iWeaponVolume = NORMAL_GUN_VOLUME;
		m_flNextPrimaryAttack = GetNextAttackDelay(stab ? 0.9f : s.cycleTime);
		m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.3f;
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 2.0f;
	}
};

#define DEFINE_CS2_WEAPON(className, entityName, specIndex) \
	class className : public CWeaponCS2 \
	{ \
	public: \
		const CS2WeaponSpec& Spec() const override { return GetSpec(specIndex); } \
	}; \
	LINK_ENTITY_TO_CLASS(entityName, className)

DEFINE_CS2_WEAPON(CCS2Knife, weapon_cs2_knife, SPEC_KNIFE);
DEFINE_CS2_WEAPON(CCS2Glock, weapon_cs2_glock, SPEC_GLOCK);
DEFINE_CS2_WEAPON(CCS2USP, weapon_cs2_usp, SPEC_USP);
DEFINE_CS2_WEAPON(CCS2Deagle, weapon_cs2_deagle, SPEC_DEAGLE);
DEFINE_CS2_WEAPON(CCS2MP7, weapon_cs2_mp7, SPEC_MP7);
DEFINE_CS2_WEAPON(CCS2AK47, weapon_cs2_ak47, SPEC_AK47);
DEFINE_CS2_WEAPON(CCS2M4A1, weapon_cs2_m4a1, SPEC_M4A1);
DEFINE_CS2_WEAPON(CCS2AWP, weapon_cs2_awp, SPEC_AWP);
DEFINE_CS2_WEAPON(CCS2XM1014, weapon_cs2_xm1014, SPEC_XM1014);
DEFINE_CS2_WEAPON(CCS2M249, weapon_cs2_m249, SPEC_M249);

void CS2HL_PrecacheWeapons()
{
	for (int i = 0; i < SPEC_COUNT; ++i)
		UTIL_PrecacheOther(g_CS2Specs[i].classname);
}
