#include "StdAfx.h"
#include "DungeonWindow.h"
#include "MonsterHuntPage.h"
#include "AbyssInvasionPage.h"
#include "BasicButton.h"
#include "BasicTextButton.h"
#include "BasicTextBox.h"
#include "BasicLineBox.h"
#include "MultiModeButton.h"
#include "GameTextControl.h"
#include "InnerInterface.h"
#include "UITextControl.h"
#include "RANPARAM.h"
#include "../Lib_Engine/DxCommon/DxFontMan.h"

namespace
{
    bool DungeonEnabled()
    {
        return RANPARAM::bFeatureDungeon &&
            (RANPARAM::bFeatureMonsterHunt || RANPARAM::bFeatureAbyssInvasion);
    }
}

CDungeonWindow::CDungeonWindow()
    : m_pClose(NULL), m_pMonsterHuntTab(NULL), m_pAbyssTab(NULL)
    , m_pMonsterHuntPage(NULL), m_pAbyssPage(NULL), m_nPage(-1)
{
}

const char* CDungeonWindow::Title()
{
    // Thai CP874: dungeon. Keep this launcher independent of optional text keys.
    return "\xB4\xD1\xB9\xE0\xA8\xD5\xE9\xC2\xB9";
}

CMultiModeButton* CDungeonWindow::CreateTab(const char* control, const char* text, UIGUID id)
{
    CMultiModeButton* tab = new CMultiModeButton;
    tab->CreateSub(this, "TAB_BUTTON_WHITE", UI_FLAG_XSIZE, id);
    tab->CreateImageBaseMulti("TAB_BUTTON_WHITE_IMAGE", "TAB_BUTTON_WHITE_IMAGE_LEFT", "TAB_BUTTON_WHITE_IMAGE_CENTER", "TAB_BUTTON_WHITE_IMAGE_RIGHT");
    tab->CreateImageFlipMulti("TAB_BUTTON_WHITE_IMAGE", "TAB_BUTTON_WHITE_IMAGE_LEFT_F", "TAB_BUTTON_WHITE_IMAGE_CENTER_F", "TAB_BUTTON_WHITE_IMAGE_RIGHT_F");
    tab->CreateTextBox("TAB_BUTTON_WHITE_IMAGE_TEXTBOX", 9, TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y, _DEFAULT_FONT_FLAG);
    tab->AlignToControl(control);
    tab->SetOneLineText(text, NS_UITEXTCOLOR::WHITE);
    tab->SetTextColor(NS_UITEXTCOLOR::BLACK, NS_UITEXTCOLOR::WHITE, NS_UITEXTCOLOR::WHITE);
    RegisterControl(tab);
    return tab;
}

void CDungeonWindow::CreateSubControl()
{
    CBasicLineBox* line = new CBasicLineBox;
    line->CreateSub(this, "BASIC_LINE_BOX_WHITE", UI_FLAG_XSIZE | UI_FLAG_YSIZE);
    line->CreateBaseBoxWhite("DUNGEON_WINDOW_LINE");
    RegisterControl(line);

    if (RANPARAM::bFeatureMonsterHunt)
    {
        m_pMonsterHuntTab = CreateTab("DUNGEON_WINDOW_TAB_SNOW",
            CGameTextMan::GetInstance().FindGameInText("MONSTER_HUNT_TITLE", "Monster Hunt"), BUTTON_MONSTER_HUNT);
        m_pMonsterHuntPage = new CMonsterHuntPage;
        m_pMonsterHuntPage->CreateSub(this, "DUNGEON_WINDOW_PAGE", UI_FLAG_XSIZE | UI_FLAG_YSIZE, PAGE_MONSTER_HUNT);
        m_pMonsterHuntPage->CreateSubControl();
        m_pMonsterHuntPage->SetVisibleSingle(FALSE);
        RegisterControl(m_pMonsterHuntPage);
    }
    if (RANPARAM::bFeatureAbyssInvasion)
    {
        m_pAbyssTab = CreateTab("DUNGEON_WINDOW_TAB_WAVE",
            CGameTextMan::GetInstance().FindGameInText("ABYSS_INVASION_TITLE", "Abyss Invasion"), BUTTON_ABYSS);
        m_pAbyssPage = new CAbyssInvasionPage;
        m_pAbyssPage->CreateSub(this, "DUNGEON_WINDOW_PAGE", UI_FLAG_XSIZE | UI_FLAG_YSIZE, PAGE_ABYSS);
        m_pAbyssPage->CreateSubControl();
        m_pAbyssPage->SetVisibleSingle(FALSE);
        RegisterControl(m_pAbyssPage);
    }

    m_pClose = new CBasicTextButton;
    m_pClose->CreateSub(this, "BASIC_TEXT_BUTTON22", UI_FLAG_XSIZE, BUTTON_CLOSE);
    m_pClose->CreateBaseButton("DUNGEON_WINDOW_CLOSE", CBasicTextButton::SIZE22,
        CBasicButton::CLICK_FLIP, ID2GAMEWORD("COMPETITION_WINDOW", 1));
    m_pClose->SetFlip(TRUE);
    RegisterControl(m_pClose);
}

void CDungeonWindow::SetVisibleSingle(BOOL visible)
{
    CUIWindowEx::SetVisibleSingle(visible && DungeonEnabled());
    if (visible && DungeonEnabled())
    {
        const int page = m_nPage >= 0 ? m_nPage : (m_pMonsterHuntPage ? 0 : 1);
        OpenPage(page);
    }
}

void CDungeonWindow::OpenPage(int page)
{
    if (!DungeonEnabled()) return;
    if ((page == 0 && !m_pMonsterHuntPage) || (page == 1 && !m_pAbyssPage)) return;
    if (m_pMonsterHuntTab) m_pMonsterHuntTab->DoImageFlip(page == 0);
    if (m_pAbyssTab) m_pAbyssTab->DoImageFlip(page == 1);
    if (m_pMonsterHuntPage) m_pMonsterHuntPage->SetVisibleSingle(page == 0);
    if (m_pAbyssPage) m_pAbyssPage->SetVisibleSingle(page == 1);
    m_nPage = page;
}

void CDungeonWindow::TranslateUIMessage(UIGUID id, DWORD message)
{
    CUIWindowEx::TranslateUIMessage(id, message);
    if ((id == ET_CONTROL_TITLE || id == ET_CONTROL_TITLE_F) &&
        (message & UIMSG_LB_DUP) && CHECK_MOUSE_IN(message))
        CInnerInterface::GetInstance().SetDefaultPosInterface(GetWndID());
    if (!CHECK_MOUSEIN_LBUPLIKE(message)) return;
    if (id == BUTTON_CLOSE) CInnerInterface::GetInstance().HideGroup(GetWndID());
    else if (id == BUTTON_MONSTER_HUNT) OpenPage(0);
    else if (id == BUTTON_ABYSS) OpenPage(1);
}

void CDungeonLauncherButton::CreateSubControl()
{
    const bool dungeon = DungeonEnabled();
    const bool bot = RANPARAM::bUseAutoPilot != FALSE;
    if (dungeon)
    {
        CBasicButton* button = new CBasicButton;
        button->CreateSub(this, "DUNGEON_LAUNCHER_IMAGE", UI_FLAG_DEFAULT, BUTTON_IMAGE);
        button->CreateFlip("DUNGEON_LAUNCHER_IMAGE_F", CBasicButton::MOUSEIN_FLIP);
        button->SetUseGlobalAction(TRUE);
        RegisterControl(button);
        if (!bot)
        {
            const UIRECT old = button->GetLocalPos(), pos(24, 0, 40, 40);
            button->AlignSubControl(old, pos);button->SetLocalPos(pos);
        }
    }
    if (bot)
    {
        CBasicButton* button = new CBasicButton;
        button->CreateSub(this, "AUTOBOT_LAUNCHER_IMAGE", UI_FLAG_DEFAULT, AUTOBOT_IMAGE);
        button->CreateFlip("AUTOBOT_LAUNCHER_IMAGE_F", CBasicButton::MOUSEIN_FLIP);
        button->SetUseGlobalAction(TRUE);
        RegisterControl(button);
        if (!dungeon)
        {
            const UIRECT old = button->GetLocalPos(), pos(24, 0, 40, 40);
            button->AlignSubControl(old, pos);button->SetLocalPos(pos);
        }
    }
}

void CDungeonLauncherButton::TranslateUIMessage(UIGUID id, DWORD message)
{
    CUIGroup::TranslateUIMessage(id, message);
    if (id == AUTOBOT_IMAGE)
    {
        if (!RANPARAM::bUseAutoPilot) return;
        CInnerInterface& ui = CInnerInterface::GetInstance();
        if (CHECK_MOUSE_IN(message))
            ui.SHOW_COMMON_LINEINFO("\xC3\xD0\xBA\xBA\xBA\xCD\xB7\xCD\xD1\xB5\xE2\xB9\xC1\xD1\xB5\xD4 (F5)", NS_UITEXTCOLOR::WHITE);
        if (CHECK_MOUSEIN_LBUPLIKE(message))
        {
            if (ui.IsVisibleGroup(AUTOBOT_WINDOW)) ui.HideGroup(AUTOBOT_WINDOW);
            else ui.ShowGroupFocus(AUTOBOT_WINDOW);
        }
        return;
    }
    if (id != BUTTON_IMAGE || !DungeonEnabled()) return;
    CInnerInterface& ui = CInnerInterface::GetInstance();
    if (CHECK_MOUSE_IN(message)) ui.SHOW_COMMON_LINEINFO(CDungeonWindow::Title(), NS_UITEXTCOLOR::WHITE);
    if (CHECK_MOUSEIN_LBUPLIKE(message))
    {
        if (ui.IsVisibleGroup(DUNGEON_WINDOW)) ui.HideGroup(DUNGEON_WINDOW);
        else ui.ShowGroupFocus(DUNGEON_WINDOW);
    }
}
