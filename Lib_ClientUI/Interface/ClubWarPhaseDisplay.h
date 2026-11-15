
#pragma once

#include "../Lib_Engine/GUInterface/UIGroup.h"

class CBasicTextBox;
class CBasicLineBoxEx;

class CClubWarPhaseDisplay : public CUIGroup
{
public:
    CClubWarPhaseDisplay();
    virtual ~CClubWarPhaseDisplay();

public:
    void CreateSubControl();

public:
    void ResetData();
    void SetBattleTime( float fRemainTime );
    void SetPhaseOwner( WORD wPhase, const char* szClubName );

private:
    void UpdateText();

private:
    CBasicLineBoxEx* m_pBG;
    CBasicTextBox*   m_pText;
    CBasicTextBox*   m_pOwnerText[4];

    float   m_fRemainTime;
    CString m_strOwner[4];
};
