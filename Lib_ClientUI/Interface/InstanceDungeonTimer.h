#pragma once

#include "../Lib_Engine/GUInterface/UIGroup.h"

class CBasicTextBox;

class CInstanceDungeonTimer : public CUIGroup
{
public:
	enum INSTANCE_TIMER_TYPE
	{
		INSTANCE_TIMER_NONE = 0,
		INSTANCE_TIMER_MONSTER_HUNT,
		INSTANCE_TIMER_ABYSS_INVASION,
	};

public:
	CInstanceDungeonTimer();
	virtual ~CInstanceDungeonTimer();

	void CreateSubControl();
	virtual void Update( int x, int y, BYTE LB, BYTE MB, BYTE RB,
		int nScroll, float fElapsedTime, BOOL bFirstControl );

private:
	void SetTimerVisible( BOOL bVisible );
	void RefreshTimer();

private:
	CUIControl* m_pBackground;
    CUIControl* m_pFrame[5];
	CBasicTextBox* m_pTitle;
	CBasicTextBox* m_pWave;
	CBasicTextBox* m_pTime;
	INSTANCE_TIMER_TYPE m_emType;
	DWORD m_dwLastRemain;
	WORD m_wLastWave;
	WORD m_wLastWaveCount;
	float m_fRefresh;
	BOOL m_bTimerVisible;
};
