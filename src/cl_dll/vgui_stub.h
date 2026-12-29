// Minimal VGUI stubs for the VGUI-less client build (NO_VGUI).
// The original VGUI 1.x library is MSVC-only, so we drop VGUI entirely:
// gViewPort stays NULL and every VGUI call becomes an inline no-op.
#pragma once

namespace vgui { class Panel {}; }

class TeamFortressViewport;

#ifndef MENU_SPECHELP
#define MENU_SPECHELP 9
#endif

class CStubScoreBoard
{
public:
	bool isVisible() { return false; }
};

class CStubBanner
{
public:
	void LoadImage(const char*) {}
};

class CStubSpectatorPanel
{
public:
	bool m_menuVisible = false;
	CStubBanner* m_TopBanner = nullptr;
	void ShowMenu(bool) {}
	bool isVisible() { return false; }
	void EnableInsetView(bool) {}
};

class TeamFortressViewport
{
public:
	void* m_StandardMenu = nullptr;
	CStubScoreBoard* m_pScoreBoard = nullptr;
	CStubSpectatorPanel* m_pSpectatorPanel = nullptr;

	int SlotInput(int) { return 0; }
	bool AllowedToPrintText() { return true; }
	void DeathMsg(int, int) {}
	void GetAllPlayersInfo() {}
	void UpdateCursorState() {}
	void ShowCommandMenu(void*) {}
	void InputPlayerSpecial() {}
	void InputSignalHideCommandMenu() {}
	void HideCommandMenu() {}
	void UpdateSpectatorPanel() {}
	void HideScoreBoard() {}
	void ShowScoreBoard() {}
	void HideVGUIMenu() {}
	void ShowVGUIMenu(int) {}
	bool IsScoreBoardVisible() { return false; }
	int KeyInput(bool, int, const char*) { return 0; }
	int MsgFunc_ValClass(const char*, int, void*) { return 1; }
	int MsgFunc_TeamNames(const char*, int, void*) { return 1; }
	int MsgFunc_Feign(const char*, int, void*) { return 1; }
	int MsgFunc_Detpack(const char*, int, void*) { return 1; }
	int MsgFunc_VGUIMenu(const char*, int, void*) { return 1; }
	int MsgFunc_MOTD(const char*, int, void*) { return 1; }
	int MsgFunc_BuildSt(const char*, int, void*) { return 1; }
	int MsgFunc_RandomPC(const char*, int, void*) { return 1; }
	int MsgFunc_ServerName(const char*, int, void*) { return 1; }
	int MsgFunc_ScoreInfo(const char*, int, void*) { return 1; }
	int MsgFunc_TeamScore(const char*, int, void*) { return 1; }
	int MsgFunc_TeamInfo(const char*, int, void*) { return 1; }
	int MsgFunc_Spectator(const char*, int, void*) { return 1; }
	int MsgFunc_SpecFade(const char*, int, void*) { return 1; }
	int MsgFunc_ResetFade(const char*, int, void*) { return 1; }
	int MsgFunc_AllowSpec(const char*, int, void*) { return 1; }
};

inline void VGui_Startup() {}
inline void VGui_Shutdown() {}
inline void VGui_ViewportPaintBackground(int[4]) {}
inline void Scheme_Init() {}

extern TeamFortressViewport* gViewPort;

inline int iNumberOfTeamColors = 1;
inline int iTeamColors[5][3] = {{255, 255, 255}, {255, 255, 255}, {255, 255, 255}, {255, 255, 255}, {255, 255, 255}};
inline int g_iUser1 = 0;
inline int g_iUser2 = 0;
inline int g_iUser3 = 0;
inline int g_iPlayerClass = 0;
inline int g_iTeamNumber = 0;
