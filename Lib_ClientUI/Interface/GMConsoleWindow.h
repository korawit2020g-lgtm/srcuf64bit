#pragma once

#include "UIWindowEx.h"
#include "GMConsolePolicy.h"
#include "GMConsoleHuntQuick.h"

class CUIEditBox;
class CBasicTextBox;
class CBasicTextBoxEx;
class CD3DFontPar;
class CBasicScrollBarEx;
class CBasicTextButton;

namespace GMConsole
{
    bool Toggle();
    void AppendConsole(const char* text);
    void AppendChat(const char* sender, const char* text);
}

class CGMConsoleWindow : public CUIWindowEx
{
    enum
    {
        COMMAND_EDIT = ET_CONTROL_NEXT + 1,
        OUTPUT_LOG, OUTPUT_SCROLL, RUN_BUTTON, CLEAR_BUTTON, HELP_BUTTON, LOG_FILTER_BUTTON,
        TAB_FIRST,
        TAB_LAST = TAB_FIRST + 5,
        GRID_FIRST,
        GRID_LAST = GRID_FIRST + 23,
        PARAM_FIRST,
        PARAM_LAST = PARAM_FIRST + 5,
        ACTIVITY_PARAM_FIRST,
        ACTIVITY_PARAM_LAST = ACTIVITY_PARAM_FIRST + 8
    };
public:
    CGMConsoleWindow();
    virtual ~CGMConsoleWindow();
    void CreateSubControl();
    void Open();
    void Append(const char* text, D3DCOLOR color);
    void AppendGameConsole(const char* text);
    virtual void SetVisibleSingle(BOOL visible);
    virtual void TranslateUIMessage(UIGUID id, DWORD message);
    virtual void Update(int x, int y, BYTE lb, BYTE mb, BYTE rb, int scroll,
                        float elapsed, BOOL first);
private:
    enum Panel { PANEL_HUNT, PANEL_TOWN, PANEL_GROUP, PANEL_ACTIVITY, PANEL_TRAVEL, PANEL_CATALOG, PANEL_COUNT };
    enum ButtonKind { BUTTON_PRESET, BUTTON_GROUP, BUTTON_ACTIVITY, BUTTON_MAP, BUTTON_ROLE, BUTTON_TARGET, BUTTON_QUICK_GUILD, BUTTON_QUICK_ROLE, BUTTON_QUICK_TARGET, BUTTON_ACTIVITY_MODE, BUTTON_HUNT_MAP, BUTTON_HUNT_PAGE, BUTTON_HUNT_STATUS, BUTTON_HUNT_MODE };
    struct ButtonSpec { const char* label; ButtonKind kind; int argument; unsigned fields; };
    const ButtonSpec* PageButtons(Panel panel,int& count) const;
    enum { ACTIVITY_PARAMETER_COUNT = 9 };
    CBasicTextButton* AddButton(UIGUID id, const char* label, float x, float y, float width, bool tab=false);
    void SetCommand(const CString& text);
    void Submit();
    void Help();
    bool Preset(int index);
    bool GroupCommand(int index);
    bool Parameter(int index, DWORD minimum, DWORD maximum, DWORD& value);
    bool ReadParameter(CUIEditBox* editor, const char* label, DWORD minimum, DWORD maximum, DWORD& value);
    void AddParameters(CD3DFontPar* font, bool activity);
    CBasicTextBox* AddLabel(CD3DFontPar* font,const char* text,float x,float y,float width,float height);
    void RefreshHuntMaps();
    void ShowPanel(Panel panel);
    void RenderPanel();
    void ClearSelection();
    void ShowParameters(bool activity,unsigned mask);
    void ToggleGameLog();
    void SelectGridButton(int index);
    bool ActivityCommand(int index);
    void ActivityHelp();
    void FocusEditor(CUIEditBox* editor);
    void EndEditors();
    void RefreshScroll(bool bottom);
    bool CheckSession();
    void ResetSession();
    CUIEditBox* m_edit;
    CUIEditBox* m_parameters[6];
    CUIEditBox* m_activityParameters[ACTIVITY_PARAMETER_COUNT];
    CBasicTextButton* m_gridButtons[24];
    CBasicTextButton* m_tabs[PANEL_COUNT];
    CBasicTextButton* m_logFilterButton;
    CBasicTextBox* m_hint;
    CBasicTextBox* m_choice;
    CBasicTextBox* m_mapLabel;
    CBasicTextBox* m_roleLabel;
    CBasicTextBox* m_targetLabel;
    CBasicTextBox* m_logTitle;
    std::vector<CUIControl*> m_quickFields;
    std::vector<CUIControl*> m_activityFields;
    Panel m_panel;
    bool m_huntQuick;
    size_t m_huntPage;
    std::vector<GMConsoleHuntQuick::MapEntry> m_huntMaps;
    bool m_activityQuick;
    DWORD m_quickRole;
    DWORD m_quickTarget;
    int m_category;
    std::vector<CUIEditBox*> m_visibleEditors;
    int m_selectedButton;
    unsigned m_fieldMask;
    bool m_showGameLog;
    bool m_runningCommand;
    CUIEditBox* m_requestedEdit;
    int m_selectedKind;
    int m_selectedIndex;
    CString m_generatedCommand;
    CBasicTextBoxEx* m_log;
    CBasicScrollBarEx* m_scroll;
    GMConsolePolicy::History m_history;
    DWORD m_character;
    DWORD m_lastSubmit;
    bool m_pendingFocus;
    bool m_submitted;
};
