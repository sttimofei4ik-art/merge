// CS2HL - shared definitions between server and client dll
#pragma once

namespace cs2hl
{
	constexpr int START_MONEY = 800;
	constexpr int FF_PENALTY = 10;		  // per friendly-fire damage event
	constexpr int ALLY_KILL_PENALTY = 10; // extra for killing an ally
	constexpr int REFILL_PERCENT = 50;	  // refill costs % of item price
	constexpr int ITEMS_PER_CATEGORY = 9;
	constexpr int MENU_CS2_BASE = 0;
	constexpr int MENU_HL_BASE = 9;
	constexpr int MENU_ITEM_COUNT = 18;

	enum MenuCategory
	{
		CAT_CS2 = 0,
		CAT_HL = 1,
		CAT_COUNT = 2
	};

	// Weapon ids used by CS2 weapons (must stay below MAX_WEAPONS = 64)
	enum CS2WeaponId
	{
		WPN_CS2_KNIFE = 16,
		WPN_CS2_GLOCK = 17,
		WPN_CS2_USP = 18,
		WPN_CS2_DEAGLE = 19,
		WPN_CS2_MP7 = 20,
		WPN_CS2_AK47 = 21,
		WPN_CS2_M4A1 = 22,
		WPN_CS2_AWP = 23,
		WPN_CS2_XM1014 = 24,
		WPN_CS2_M249 = 25
	};

	// Order matters: 0..8 = CS2 category, 9..17 = Half-Life category
	struct MenuItemDef
	{
		const char* displayName;
		const char* classname;
		const char* icon;
		int price;
		int category;
		// id reported by the client weapon bits (used only for the OWNED marker)
		int hudWeaponId;
	};

	inline constexpr MenuItemDef g_MenuItems[MENU_ITEM_COUNT] = {
		// --- CS2 (0..8) ---
		{"Glock-18", "weapon_cs2_glock", "glock", 200, CAT_CS2, WPN_CS2_GLOCK},
		{"USP-S", "weapon_cs2_usp", "usp", 200, CAT_CS2, WPN_CS2_USP},
		{"Desert Eagle", "weapon_cs2_deagle", "deagle", 700, CAT_CS2, WPN_CS2_DEAGLE},
		{"MP7", "weapon_cs2_mp7", "mp7", 1500, CAT_CS2, WPN_CS2_MP7},
		{"AK-47", "weapon_cs2_ak47", "ak47", 2700, CAT_CS2, WPN_CS2_AK47},
		{"M4A1-S", "weapon_cs2_m4a1", "m4a1", 2900, CAT_CS2, WPN_CS2_M4A1},
		{"AWP", "weapon_cs2_awp", "awp", 4750, CAT_CS2, WPN_CS2_AWP},
		{"XM1014", "weapon_cs2_xm1014", "xm1014", 2000, CAT_CS2, WPN_CS2_XM1014},
		{"M249", "weapon_cs2_m249", "m249", 5200, CAT_CS2, WPN_CS2_M249},

		// --- Half-Life (9..17) ---
		{"Crowbar", "weapon_crowbar", "crowbar", 150, CAT_HL, 1},
		{"9mm Pistol", "weapon_9mmhandgun", "9mm", 250, CAT_HL, 2},
		{".357 Magnum", "weapon_357", "357", 600, CAT_HL, 3},
		{"MP5", "weapon_9mmAR", "mp5", 1250, CAT_HL, 4},
		{"Shotgun", "weapon_shotgun", "shotgun", 1400, CAT_HL, 7},
		{"Crossbow", "weapon_crossbow", "crossbow", 1700, CAT_HL, 6},
		{"RPG", "weapon_rpg", "rpg", 2400, CAT_HL, 8},
		{"Gauss Gun", "weapon_gauss", "gauss", 2800, CAT_HL, 9},
		{"Gluon Gun", "weapon_egon", "egon", 3200, CAT_HL, 10},
	};

	enum ResultCode
	{
		RESULT_OK = 0,
		RESULT_NO_MONEY = 1,
		RESULT_REFILLED = 2,
		RESULT_ALREADY_FULL = 3,
		RESULT_DEAD = 4,
		RESULT_BAD_ITEM = 5,
		RESULT_MODE_DISABLED = 6
	};

	inline int RefillPrice(int price)
	{
		return (price * REFILL_PERCENT) / 100;
	}
}
