#pragma once

#include "UIWindowEx.h"

class CBasicTextButton;
class CMultiModeButton;
class CMonsterHuntPage;
class CAbyssInvasionPage;

class CDungeonWindow : public CUIWindowEx
{
    enum
    {
        BUTTON_CLOSE = ET_CONTROL_NEXT,
        BUTTON_MONSTER_HUNT,
        BUTTON_ABYSS,
        PAGE_MONSTER_HUNT,
        PAGE_ABYSS
    };

    CBasicTextButton* m_pClose;
    CMultiModeButton* m_pMonsterHuntTab;
    CMultiModeButton* m_pAbyssTab;
    CMonsterHuntPage* m_pMonsterHuntPage;
    CAbyssInvasionPage* m_pAbyssPage;
    int m_nPage;

    CMultiModeButton* CreateTab(const char* control, const char* text, UIGUID id);
    void OpenPage(int page);

public:
    CDungeonWindow();
    static const char* Title();
    void CreateSubControl();
    virtual void SetVisibleSingle(BOOL visible);
    virtual void TranslateUIMessage(UIGUID id, DWORD message);
};

class CDungeonLauncherButton : public CUIGroup
{
    enum { BUTTON_IMAGE = NO_ID + 1, AUTOBOT_IMAGE };

public:
    void CreateSubControl();
    virtual void TranslateUIMessage(UIGUID id, DWORD message);
};
