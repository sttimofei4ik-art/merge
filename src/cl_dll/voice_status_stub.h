// Stub voice-status interface for the VGUI-less client build (NO_VGUI).
#pragma once

class IVoiceStatusHelper
{
public:
	virtual ~IVoiceStatusHelper() {}
	virtual void GetPlayerTextColor(int entindex, int color[3]) = 0;
	virtual void UpdateCursorState() = 0;
	virtual int GetAckIconHeight() = 0;
	virtual bool CanShowSpeakerLabels() = 0;
};

class CVoiceStatus
{
public:
	void Init(void*, void**) {}
	void Frame(double) {}
	void VidInit() {}
	void CreateEntities() {}
	void UpdateSpeakerStatus(int, bool) {}
	void UpdateSpeakerImage(void*, int) {}
	bool IsInSquelchMode() { return false; }
	bool IsPlayerBlocked(int) { return false; }
	void SetPlayerBlockedState(int, bool) {}
	void StartSquelchMode() {}
	void StopSquelchMode() {}
};

inline CVoiceStatus* GetClientVoiceMgr()
{
	static CVoiceStatus mgr;
	return &mgr;
}
