// CS2HL - client HUD: money, buy menu (CS2/HL categories), result toast, settings (Mode tab)
#include "hud.h"
#include "cl_util.h"
#include "parsemsg.h"
#include "keydefs.h"
#include <stdio.h>
#include <string.h>

DECLARE_MESSAGE(m_CS2HL, CS2HLMoney);
DECLARE_MESSAGE(m_CS2HL, CS2HLResult);
DECLARE_MESSAGE(m_CS2HL, CS2HLMode);

namespace
{
	const int COL_AMBER_R = 255, COL_AMBER_G = 180, COL_AMBER_B = 50;
	const int COL_TEXT_R = 235, COL_TEXT_G = 238, COL_TEXT_B = 242;
	const int COL_DIM_R = 150, COL_DIM_G = 155, COL_DIM_B = 165;

	int ClampInt(int v, int lo, int hi)
	{
		return v < lo ? lo : (v > hi ? hi : v);
	}

	int DrawText(int x, int y, const char* text, int r, int g, int b)
	{
		return gEngfuncs.pfnDrawString(x, y, text, r, g, b);
	}

	int DrawTextRight(int xRight, int y, const char* text, int r, int g, int b)
	{
		const int w = gEngfuncs.pfnDrawStringReverse(xRight, y, text, r, g, b);
		return xRight - w;
	}

	void FormatMoney(char* out, int size, int money)
	{
		snprintf(out, size, "$%d", money);
	}
}

bool CHudCS2HL::Init()
{
	gHUD.AddHudElem(this);
	HOOK_MESSAGE(CS2HLMoney);
	HOOK_MESSAGE(CS2HLResult);
	HOOK_MESSAGE(CS2HLMode);
	m_iFlags |= HUD_ACTIVE;
	m_bMenuOpen = false;
	m_bSettingsOpen = false;
	m_iCategory = cs2hl::CAT_CS2;
	m_iSelected = 0;
	return true;
}

bool CHudCS2HL::VidInit()
{
	for (int i = 0; i < cs2hl::MENU_ITEM_COUNT; ++i)
	{
		char path[128];
		snprintf(path, sizeof(path), "sprites/cs2hl/menu_%s.spr", cs2hl::g_MenuItems[i].icon);
		m_hIcons[i] = SPR_Load(path);
	}
	return true;
}

void CHudCS2HL::Reset()
{
	m_bMenuOpen = false;
	m_bSettingsOpen = false;
}

int CHudCS2HL::MsgFunc_CS2HLMoney(const char* pszName, int iSize, void* pbuf)
{
	BEGIN_READ(pbuf, iSize);
	const int money = READ_LONG();
	const int delta = READ_LONG();
	m_iMoney = money;
	if (delta != 0)
	{
		m_iDelta = delta;
		m_flDeltaUntil = gHUD.m_flTime + 2.6f;
	}
	return 1;
}

int CHudCS2HL::MsgFunc_CS2HLResult(const char* pszName, int iSize, void* pbuf)
{
	BEGIN_READ(pbuf, iSize);
	m_iResultCode = READ_BYTE();
	m_iResultItem = READ_BYTE();
	m_flResultUntil = gHUD.m_flTime + 2.6f;
	return 1;
}

int CHudCS2HL::MsgFunc_CS2HLMode(const char* pszName, int iSize, void* pbuf)
{
	BEGIN_READ(pbuf, iSize);
	m_iMode = READ_BYTE() ? 1 : 0;
	return 1;
}

void CHudCS2HL::SwitchCategory()
{
	m_iCategory = (m_iCategory == cs2hl::CAT_CS2) ? cs2hl::CAT_HL : cs2hl::CAT_CS2;
	m_iSelected = 0;
}

void CHudCS2HL::MoveSelection(int dir)
{
	m_iSelected = (m_iSelected + dir + cs2hl::ITEMS_PER_CATEGORY) % cs2hl::ITEMS_PER_CATEGORY;
}

void CHudCS2HL::BuySelected()
{
	const int base = (m_iCategory == cs2hl::CAT_CS2) ? cs2hl::MENU_CS2_BASE : cs2hl::MENU_HL_BASE;
	const int index = base + m_iSelected;
	char cmd[32];
	snprintf(cmd, sizeof(cmd), "buy %d\n", index);
	gEngfuncs.pfnClientCmd(cmd);
}

void CHudCS2HL::ToggleMode()
{
	m_iMode = m_iMode ? 0 : 1;
	char cmd[32];
	snprintf(cmd, sizeof(cmd), "cs2hl_mode %d\n", m_iMode);
	gEngfuncs.pfnClientCmd(cmd);
}

bool CHudCS2HL::KeyInput(bool down, int keynum, const char* pszCurrentBinding)
{
	if (!down)
		return false;

	if (gEngfuncs.Con_IsVisible && gEngfuncs.Con_IsVisible())
		return false;

	// Settings panel (F2)
	if (keynum == K_F2)
	{
		m_bSettingsOpen = !m_bSettingsOpen;
		if (m_bSettingsOpen)
			m_bMenuOpen = false;
		return true;
	}

	if (!m_bSettingsOpen && (keynum == 'b' || keynum == 'B'))
	{
		m_bMenuOpen = !m_bMenuOpen;
		return true;
	}

	if (m_bSettingsOpen)
	{
		// swallow mouse clicks while the settings panel is open
		if (keynum == K_MOUSE1 || keynum == K_MOUSE2)
			return true;

		if (keynum == K_ESCAPE)
		{
			m_bSettingsOpen = false;
			return true;
		}
		if (keynum == K_ENTER || keynum == K_KP_ENTER || keynum == K_SPACE)
		{
			ToggleMode();
			return true;
		}
		if (keynum == K_UPARROW || keynum == K_DOWNARROW || keynum == K_TAB || keynum == K_LEFTARROW || keynum == K_RIGHTARROW || keynum == 'w' || keynum == 's')
			return true;
		return false;
	}

	if (!m_bMenuOpen)
		return false;

	if (keynum == K_MOUSE1 || keynum == K_MOUSE2)
		return true;

	switch (keynum)
	{
	case K_ESCAPE:
		m_bMenuOpen = false;
		return true;
	case K_TAB:
	case K_LEFTARROW:
	case K_RIGHTARROW:
	case 'q':
	case 'Q':
	case 'e':
	case 'E':
		SwitchCategory();
		return true;
	case K_UPARROW:
	case 'w':
	case 'W':
		MoveSelection(-1);
		return true;
	case K_DOWNARROW:
	case 's':
	case 'S':
		MoveSelection(1);
		return true;
	case K_ENTER:
	case K_KP_ENTER:
	case K_SPACE:
		BuySelected();
		return true;
	default:
		return false;
	}
}

bool CHudCS2HL::Draw(float flTime)
{
	const bool bDead = gHUD.m_fPlayerDead;

	if (!bDead)
	{
		if (m_bMenuOpen)
			DrawMenu(flTime);
		if (m_bSettingsOpen)
			DrawSettings(flTime);
	}
	else
	{
		m_bMenuOpen = false;
		m_bSettingsOpen = false;
	}

	DrawMoney(flTime);
	DrawToast(flTime);
	return true;
}

void CHudCS2HL::DrawMoney(float flTime)
{
	const int ch = 12;
	const int sw = ScreenWidth;
	const int sh = ScreenHeight;

	char buf[32];
	FormatMoney(buf, sizeof(buf), m_iMoney);
	const int moneyX = sw / 2 - 24;
	const int moneyY = sh - ch - 10;

	if (m_iMoney > 0)
		DrawText(moneyX, moneyY, buf, COL_AMBER_R, COL_AMBER_G, COL_AMBER_B);
	else
		DrawText(moneyX, moneyY, buf, COL_DIM_R, COL_DIM_G, COL_DIM_B);

	if (m_flDeltaUntil > flTime && m_iDelta != 0)
	{
		char d[32];
		if (m_iDelta > 0)
		{
			snprintf(d, sizeof(d), "+$%d", m_iDelta);
			DrawText(moneyX, moneyY - ch - 4, d, 120, 235, 130);
		}
		else
		{
			snprintf(d, sizeof(d), "-$%d", -m_iDelta);
			DrawText(moneyX, moneyY - ch - 4, d, 245, 90, 80);
		}
	}

	// bottom-right hint + category badge
	const char* modeText = m_iMode ? "MODE: CS2" : "MODE: HALF-LIFE";
	DrawTextRight(sw - 10, sh - ch - 10, "B Buy  F2 Settings", COL_DIM_R, COL_DIM_G, COL_DIM_B);
	DrawTextRight(sw - 10, sh - ch * 2 - 14, modeText, m_iMode ? COL_AMBER_R : COL_DIM_R,
		m_iMode ? COL_AMBER_G : COL_DIM_G, m_iMode ? COL_AMBER_B : COL_DIM_B);

	if (m_bMenuOpen)
	{
		const char* catText = (m_iCategory == cs2hl::CAT_CS2) ? "[ CS2 ]" : "[ HALF-LIFE ]";
		DrawTextRight(sw - 10, sh - ch * 3 - 18, catText, COL_AMBER_R, COL_AMBER_G, COL_AMBER_B);
	}
}

void CHudCS2HL::DrawMenu(float flTime)
{
	const int ch = 12;
	const int sw = ScreenWidth;
	const int sh = ScreenHeight;
	const int iconW = 64;
	const int iconH = 32;

	int rowH = 38;
	int headerH = 34;
	int footerH = 24;
	int panelW = 440;
	if (panelW > sw - 16)
		panelW = sw - 16;
	int panelH = headerH + cs2hl::ITEMS_PER_CATEGORY * rowH + footerH;
	if (panelH > sh - 12)
	{
		rowH = (sh - 12 - headerH - footerH) / cs2hl::ITEMS_PER_CATEGORY;
		if (rowH < 20)
			rowH = 20;
		panelH = headerH + cs2hl::ITEMS_PER_CATEGORY * rowH + footerH;
	}

	const int px = (sw - panelW) / 2;
	const int py = (sh - panelH) / 2;

	// panel background + amber top line
	FillRGBA(px, py, panelW, panelH, 10, 12, 16, 220);
	FillRGBA(px, py, panelW, 2, COL_AMBER_R, COL_AMBER_G, COL_AMBER_B, 255);
	FillRGBA(px, py + panelH - 1, panelW, 1, 60, 65, 74, 255);

	// header: title + category tabs
	DrawText(px + 12, py + (headerH - ch) / 2, "BUY MENU", COL_AMBER_R, COL_AMBER_G, COL_AMBER_B);

	char tabCs2[32], tabHl[32];
	snprintf(tabCs2, sizeof(tabCs2), "%sCS2%s", m_iCategory == cs2hl::CAT_CS2 ? "> " : "  ", m_iCategory == cs2hl::CAT_CS2 ? " <" : "  ");
	snprintf(tabHl, sizeof(tabHl), "%sHALF-LIFE%s", m_iCategory == cs2hl::CAT_HL ? "> " : "  ", m_iCategory == cs2hl::CAT_HL ? " <" : "  ");
	const int tabY = py + (headerH - ch) / 2;
	int tx = px + panelW - 12;
	tx = DrawTextRight(tx, tabY, tabHl, m_iCategory == cs2hl::CAT_HL ? COL_AMBER_R : COL_DIM_R,
		m_iCategory == cs2hl::CAT_HL ? COL_AMBER_G : COL_DIM_G, m_iCategory == cs2hl::CAT_HL ? COL_AMBER_B : COL_DIM_B);
	tx -= 16;
	tx = DrawTextRight(tx, tabY, tabCs2, m_iCategory == cs2hl::CAT_CS2 ? COL_AMBER_R : COL_DIM_R,
		m_iCategory == cs2hl::CAT_CS2 ? COL_AMBER_G : COL_DIM_G, m_iCategory == cs2hl::CAT_CS2 ? COL_AMBER_B : COL_DIM_B);

	const int base = (m_iCategory == cs2hl::CAT_CS2) ? cs2hl::MENU_CS2_BASE : cs2hl::MENU_HL_BASE;
	const bool cs2Disabled = (m_iCategory == cs2hl::CAT_CS2 && !m_iMode);

	for (int i = 0; i < cs2hl::ITEMS_PER_CATEGORY; ++i)
	{
		const int idx = base + i;
		const cs2hl::MenuItemDef& def = cs2hl::g_MenuItems[idx];
		const int y = py + headerH + i * rowH;
		const bool selected = (i == m_iSelected);

		if (selected)
		{
			FillRGBA(px + 6, y + 1, panelW - 12, rowH - 2, COL_AMBER_R, COL_AMBER_G, COL_AMBER_B, 48);
			FillRGBA(px + 6, y + 1, 3, rowH - 2, COL_AMBER_R, COL_AMBER_G, COL_AMBER_B, 255);
		}

		const int iconX = px + 16;
		const int iconY = y + (rowH - iconH) / 2;
		if (m_hIcons[idx])
		{
			const int shade = selected ? 255 : 205;
			SPR_Set(m_hIcons[idx], shade, shade, shade);
			Rect rc = {0, 0, iconW, iconH};
			SPR_DrawAdditive(0, iconX, iconY, &rc);
		}
		else
		{
			FillRGBA(iconX, iconY, iconW, iconH, 50, 54, 62, 180);
		}

		const int textY = y + (rowH - ch) / 2;
		const int textR = cs2Disabled ? COL_DIM_R : (selected ? 255 : COL_TEXT_R);
		const int textG = cs2Disabled ? COL_DIM_G : (selected ? 255 : COL_TEXT_G);
		const int textB = cs2Disabled ? COL_DIM_B : (selected ? 255 : COL_TEXT_B);
		DrawText(px + 92, textY, def.displayName, textR, textG, textB);

		char priceBuf[32];
		snprintf(priceBuf, sizeof(priceBuf), "$%d", def.price);
		const bool owned = (gHUD.m_iWeaponBits & (1ULL << def.hudWeaponId)) != 0;
		const int priceColorR = cs2Disabled ? COL_DIM_R : (m_iMoney >= def.price ? 140 : 235);
		const int priceColorG = cs2Disabled ? COL_DIM_G : (m_iMoney >= def.price ? 235 : 100);
		const int priceColorB = cs2Disabled ? COL_DIM_B : (m_iMoney >= def.price ? 150 : 90);
		int rightX = px + panelW - 14;
		rightX = DrawTextRight(rightX, textY, priceBuf, priceColorR, priceColorG, priceColorB);
		if (owned)
		{
			rightX -= 12;
			DrawTextRight(rightX, textY, "OWNED", COL_AMBER_R, COL_AMBER_G, COL_AMBER_B);
		}
	}

	// footer hints
	const char* footer = "Up/Down Select  Enter Buy  Tab Category  B/Esc Close";
	DrawText(px + 12, py + panelH - footerH + 4, footer, COL_DIM_R, COL_DIM_G, COL_DIM_B);
}

void CHudCS2HL::DrawSettings(float flTime)
{
	const int ch = 12;
	const int sw = ScreenWidth;
	const int sh = ScreenHeight;
	const int panelW = 420 > sw - 16 ? sw - 16 : 420;
	const int panelH = 168;
	const int px = (sw - panelW) / 2;
	const int py = (sh - panelH) / 2;

	FillRGBA(px, py, panelW, panelH, 10, 12, 16, 225);
	FillRGBA(px, py, panelW, 2, COL_AMBER_R, COL_AMBER_G, COL_AMBER_B, 255);
	FillRGBA(px, py + panelH - 1, panelW, 1, 60, 65, 74, 255);

	DrawText(px + 12, py + 10, "SETTINGS", COL_AMBER_R, COL_AMBER_G, COL_AMBER_B);

	// tab strip
	const int tabY = py + 32;
	FillRGBA(px + 10, tabY + ch + 4, panelW - 20, 1, 70, 75, 84, 255);
	const int tabW = DrawText(px + 14, tabY, " Mode ", 20, 20, 22);
	FillRGBA(px + 14, tabY, tabW, ch + 2, COL_AMBER_R, COL_AMBER_G, COL_AMBER_B, 230);
	DrawText(px + 14, tabY, " Mode ", 15, 16, 20);
	DrawText(px + 20 + tabW, tabY, "CS2 Guns & Economy", COL_DIM_R, COL_DIM_G, COL_DIM_B);

	// checkbox row
	const int rowY = py + 70;
	FillRGBA(px + 10, rowY - 6, panelW - 20, 42, COL_AMBER_R, COL_AMBER_G, COL_AMBER_B, 32);
	FillRGBA(px + 10, rowY - 6, 3, 42, COL_AMBER_R, COL_AMBER_G, COL_AMBER_B, 255);
	DrawText(px + 26, rowY, "Mode", COL_DIM_R, COL_DIM_G, COL_DIM_B);

	char check[64];
	snprintf(check, sizeof(check), "[%c] CS2 Guns", m_iMode ? 'X' : ' ');
	DrawText(px + 110, rowY, check,
		m_iMode ? COL_AMBER_R : COL_TEXT_R,
		m_iMode ? COL_AMBER_G : COL_TEXT_G,
		m_iMode ? COL_AMBER_B : COL_TEXT_B);

	const char* desc = m_iMode
		? "Enabled: CS2 weapons and CS2 buy category are available."
		: "Disabled: CS2 category locked, classic Half-Life starting kit.";
	DrawText(px + 26, rowY + 24, desc, COL_DIM_R, COL_DIM_G, COL_DIM_B);

	DrawText(px + 12, py + panelH - 22, "Enter/Space Toggle   F2/Esc Close", COL_DIM_R, COL_DIM_G, COL_DIM_B);
}

void CHudCS2HL::DrawToast(float flTime)
{
	if (m_flResultUntil <= flTime || m_iResultCode < 0)
		return;

	const int ch = 12;
	const int sw = ScreenWidth;
	const int sh = ScreenHeight;

	char msg[128] = "OK";
	int r = 140, g = 235, b = 150;
	const int idx = (m_iResultItem >= 0 && m_iResultItem < cs2hl::MENU_ITEM_COUNT) ? m_iResultItem : 0;
	const char* name = cs2hl::g_MenuItems[idx].displayName;

	switch (m_iResultCode)
	{
	case cs2hl::RESULT_OK:
		snprintf(msg, sizeof(msg), "Bought %s", name);
		break;
	case cs2hl::RESULT_NO_MONEY:
		snprintf(msg, sizeof(msg), "Not enough money for %s", name);
		r = 245; g = 100; b = 90;
		break;
	case cs2hl::RESULT_REFILLED:
		snprintf(msg, sizeof(msg), "Refilled %s", name);
		r = COL_AMBER_R; g = COL_AMBER_G; b = COL_AMBER_B;
		break;
	case cs2hl::RESULT_ALREADY_FULL:
		snprintf(msg, sizeof(msg), "%s is already full", name);
		r = COL_DIM_R; g = COL_DIM_G; b = COL_DIM_B;
		break;
	case cs2hl::RESULT_DEAD:
		snprintf(msg, sizeof(msg), "Cannot buy while dead");
		r = 245; g = 100; b = 90;
		break;
	case cs2hl::RESULT_BAD_ITEM:
		snprintf(msg, sizeof(msg), "Item unavailable");
		r = 245; g = 100; b = 90;
		break;
	case cs2hl::RESULT_MODE_DISABLED:
		snprintf(msg, sizeof(msg), "CS2 Guns disabled in Mode settings");
		r = 245; g = 100; b = 90;
		break;
	default:
		break;
	}

	const int y = sh - ch * 4 - 24;
	const int w = gEngfuncs.pfnDrawStringReverse(0, y, msg, r, g, b);
	DrawText(sw / 2 - w / 2, y, msg, r, g, b);
}
