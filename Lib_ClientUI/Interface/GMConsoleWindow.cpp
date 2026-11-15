#include "StdAfx.h"
#include "GMConsoleWindow.h"
#include "GMConsoleCatalog.h"
#include "InnerInterface.h"
#include "BasicChat.h"
#include "BasicTextButton.h"
#include "BasicTextBoxEx.h"
#include "BasicScrollBarEx.h"
#include "BasicScrollThumbFrame.h"
#include "UIEditBox.h"
#include "GLGaeaClient.h"
#include "dxincommand.h"
#include "DxInputDevice.h"
#include "UIKeyCheck.h"
#include "../Lib_Engine/Common/DXInputString.h"
#include "../Lib_Engine/DxCommon/DxFontMan.h"

namespace
{
    CGMConsoleWindow* s_console = NULL;
    const char* const kDefaults[6] = {"25","5","27","0","0","150"};
    const char* const kTabs[] = {"AI ล่า","ร้าน / AFK","ปาร์ตี้ / กิลด์","AI PvP","ผู้เล่น / วาร์ป","คลังคำสั่ง"};
    const char* const kHints[] = {
        "เลือกรายการล่าหรือหยุดล่า แล้วกรอกเฉพาะช่องที่แสดง",
        "จัดร้านและ AFK ในเมือง เลือกจำนวนก่อนกดรัน",
        "จัดปาร์ตี้ตามแมพ หรือระบุเลขตัวละครหัวหน้าเพื่อจัดการกิลด์",
        "เลือกสนามและบทบาท แล้วเลือกคำสั่งส่งทีมหรือเปลี่ยนแผน",
        "เลือกคำสั่ง GM แล้วกรอกชื่อผู้เล่นหรือพิกัดในช่องคำสั่ง",
        "เลือกหมวดและคำสั่ง แล้วแทนค่าที่อยู่ใน < > ก่อนกดรัน"
    };
    const char* const kActivityDefaults[9] = {"16","222","0","150","147","0","1","0","0"};
    const DWORD kPvpMaps[] = {222,191,214};
    const char* ActivityLabel(int index)
    {
        using namespace GMConsoleCatalog;
        const char* labels[9] = { GMConsoleText::CountLabel, GMConsoleText::MapMainLabel,
            GMConsoleText::MapSubLabel, Level, Skill, School, Role, Target, "หัวหน้ากิลด์" };
        return labels[index];
    }
    const char* ParameterLabel(int index)
    {
        const char* labels[6] = { GMConsoleText::CountLabel, GMConsoleText::PartySizeLabel,
            GMConsoleText::MapMainLabel, GMConsoleText::MapSubLabel,
            GMConsoleText::LeaderLabel, GMConsoleText::RadiusLabel };
        return index >= 0 && index < 6 ? labels[index] : "";
    }
    // Fixed identities for the current six configured AI guilds. The server
    // still checks master rights, event state, membership and party readiness.
    bool BuildQuickGuildCommand(int index, DWORD role, DWORD target, CString& command)
    {
        static const DWORD leaders[6] = {20051,20099,20052,20100,20050,20098};
        if (index<0 || index>=12 || role<1 || role>4 || target>3) return false;
        // Tower belongs to Tyranny; Crystal belongs to Emperium.
        if ((index<6 && target==3) || (index>=6 && target==2)) return false;
        const DWORD map=index<6 ? 222U : 191U;
        command.Format("/ranlife_event_guild 16 %u 0 %u %u %u 147 150",
            map,leaders[index%6],role,target);
        return true;
    }
    bool Allowed()
    {
        GLCharacter* character = GLGaeaClient::GetInstance().GetCharacter();
        return character && GMConsolePolicy::CanOpen(character->m_dwUserLvl);
    }
    void Position(CUIControl* control, float x, float y, float width, float height)
    {
        const UIRECT before = control->GetLocalPos();
        const UIRECT after(x, y, width, height);
        const WORD flags = control->GetAlignFlag();
        control->SetAlignFlag(UI_FLAG_XSIZE | UI_FLAG_YSIZE);
        control->AlignSubControl(before, after);
        control->SetAlignFlag(flags);
        control->SetLocalPos(after);
    }
}

namespace GMConsole
{
    bool Toggle()
    {
        if (!s_console || !Allowed())
        {
            CInnerInterface::GetInstance().PrintConsoleText(GMConsoleText::ConsolePermission);
            return false;
        }
        CInnerInterface& ui = CInnerInterface::GetInstance();
        if (s_console->IsVisible()) ui.HideGroup(GM_CONSOLE_WINDOW);
        else
        {
            ui.SetDefaultPosInterface(GM_CONSOLE_WINDOW);
            ui.ShowGroupFocus(GM_CONSOLE_WINDOW);
            s_console->Open();
        }
        return true;
    }
    void AppendConsole(const char* text)
    {
        if (s_console && Allowed()) s_console->AppendGameConsole(text);
    }
    void AppendChat(const char* sender, const char* text)
    {
        // Display only: sender text is not proof of an authenticated result.
        if (s_console && Allowed() && sender && strcmp(sender,"RanLife") == 0)
        {
            CString line;
            line.Format(GMConsoleText::FeedbackFormat, text ? text : "");
            s_console->Append(line, D3DCOLOR_XRGB(130,220,255));
        }
    }
}

CGMConsoleWindow::CGMConsoleWindow()
    : m_edit(NULL), m_logFilterButton(NULL), m_hint(NULL), m_choice(NULL),
      m_mapLabel(NULL), m_roleLabel(NULL), m_targetLabel(NULL), m_logTitle(NULL),
      m_panel(PANEL_HUNT), m_huntQuick(true), m_huntPage(0), m_activityQuick(true), m_quickRole(1), m_quickTarget(0), m_category(0), m_selectedButton(-1), m_fieldMask(0),
      m_showGameLog(false), m_runningCommand(false),
      m_requestedEdit(NULL), m_selectedKind(-1), m_selectedIndex(-1),
      m_log(NULL), m_scroll(NULL), m_character(0),
      m_lastSubmit(0), m_pendingFocus(false), m_submitted(false)
{
    s_console = this;
    for (int i=0; i<6; ++i) m_parameters[i] = NULL;
    for (int i=0; i<ACTIVITY_PARAMETER_COUNT; ++i) m_activityParameters[i] = NULL;
    for (int i=0; i<24; ++i) m_gridButtons[i] = NULL;
    for (int i=0; i<PANEL_COUNT; ++i) m_tabs[i] = NULL;
}

CGMConsoleWindow::~CGMConsoleWindow()
{
    EndEditors();
    if (s_console == this) s_console = NULL;
}

CBasicTextButton* CGMConsoleWindow::AddButton(UIGUID id, const char* label,
                                            float x, float y, float width, bool tab)
{
    CBasicTextButton* button = new CBasicTextButton;
    button->CreateSub(this, "BASIC_TEXT_BUTTON22", UI_FLAG_XSIZE, id);
    button->CreateBaseButton("COMPETITION_OBJECT_CLOSE", CBasicTextButton::SIZE22,
                            tab ? CBasicButton::RADIO_FLIP : CBasicButton::CLICK_FLIP, label);
    Position(button, x, y, width, 22.0f);
    button->SetProtectSizePoint();
    RegisterControl(button);
    return button;
}

CBasicTextBox* CGMConsoleWindow::AddLabel(CD3DFontPar* font,const char* text,
    float x,float y,float width,float height)
{
    CBasicTextBox* label = new CBasicTextBox;
    label->CreateSub(this,"CHAT_BOX_TEXT_BOX");
    label->SetFont(font);
    label->SetTextAlign(TEXT_ALIGN_LEFT);
    Position(label,x,y,width,height);
    label->SetProtectSizePoint();
    RegisterControl(label);
    label->SetText(text);
    return label;
}

void CGMConsoleWindow::CreateSubControl()
{
    Position(this,GetLocalPos().left,GetLocalPos().top,680,560);
    CD3DFontPar* font = DxFontMan::GetInstance().LoadDxFont(
        _DEFAULT_FONT,9,_DEFAULT_FONT_SHADOW_FLAG);
    for (int i=0; i<PANEL_COUNT; ++i)
        m_tabs[i] = AddButton(TAB_FIRST+i,kTabs[i],18.0f+i*108.0f,32,102,true);
    m_hint = AddLabel(font,"",18,59,644,20);
    for (int i=0; i<24; ++i)
        m_gridButtons[i] = AddButton(GRID_FIRST+i,"",18.0f+(i%4)*162.0f,82.0f+(i/4)*24.0f,154);
    m_mapLabel = AddLabel(font,"สนาม",18,139,72,18);
    m_roleLabel = AddLabel(font,"บทบาท",18,165,72,18);
    m_targetLabel = AddLabel(font,"เป้าหมาย",18,191,72,18);
    m_choice = AddLabel(font,"",18,230,644,18);

    AddParameters(font,false);
    AddParameters(font,true);

    CUIControl* editBack = CreateControl("CHAT_EDIT_BOX_BACK");
    Position(editBack,18,337,545,25);
    m_edit = new CUIEditBox;
    m_edit->CreateSub(this,"CHAT_EDIT_BOX",UI_FLAG_DEFAULT,COMMAND_EDIT);
    m_edit->CreateCarrat("CHAT_CARRAT",TRUE,D3DCOLOR_XRGB(255,255,255));
    m_edit->SetFont(font);
    m_edit->SetLimitInput(GMConsolePolicy::MAX_COMMAND);
    m_edit->SetProtectSizePoint();
    Position(m_edit,23,341,535,18);
    RegisterControl(m_edit);
    AddButton(RUN_BUTTON,GMConsoleText::Run,575,338,85);

    m_logTitle = AddLabel(font,"ผลคำสั่ง",18,366,642,17);
    CUIControl* logBack = CreateControl("CHAT_EDIT_BOX_BACK");
    Position(logBack,18,385,642,126);
    m_log = new CBasicTextBoxEx;
    m_log->CreateSub(this,"CHAT_BOX_TEXT_BOX",UI_FLAG_DEFAULT,OUTPUT_LOG);
    m_log->SetFont(font);
    m_log->SetTextAlign(TEXT_ALIGN_LEFT);
    m_log->SetLimitLine(GMConsolePolicy::MAX_LOG_LINES);
    m_log->SetLineInterval(2.0f);
    m_log->SetPartInterval(2.0f);
    m_log->SetProtectSizePoint();
    Position(m_log,24,390,609,114);
    RegisterControl(m_log);

    m_scroll = new CBasicScrollBarEx;
    m_scroll->CreateSub(this,"BASIC_SCROLLBAR",UI_FLAG_DEFAULT,OUTPUT_SCROLL);
    m_scroll->CreateBaseScrollBar("CHAT_SCROLLBAR");
    Position(m_scroll,640,389,16,117);
    m_scroll->SetProtectSizePoint();
    RegisterControl(m_scroll);
    m_scroll->GetThumbFrame()->SetScrollParent(m_log);
    m_scroll->GetThumbFrame()->SetScrollMoveLine(3);

    AddButton(CLEAR_BUTTON,GMConsoleText::Clear,18,522,127);
    AddButton(HELP_BUTTON,GMConsoleText::Help,153,522,127);
    m_logFilterButton = AddButton(LOG_FILTER_BUTTON,"รับข้อความเกม",500,522,160);
    SetGlobalPos(GetLocalPos());
    RenderPanel();
}

void CGMConsoleWindow::AddParameters(CD3DFontPar* font, bool activity)
{
    const int count = activity ? ACTIVITY_PARAMETER_COUNT : 6;
    std::vector<CUIControl*>& fields = activity ? m_activityFields : m_quickFields;
    for (int i=0; i<count; ++i)
    {
        const float width = 118.0f;
        CBasicTextBox* label = new CBasicTextBox;
        label->CreateSub(this,"CHAT_BOX_TEXT_BOX");
        label->SetFont(font);
        label->SetTextAlign(TEXT_ALIGN_LEFT);
        Position(label,18,251,width,16);
        label->SetProtectSizePoint();
        RegisterControl(label);
        label->SetText(activity ? ActivityLabel(i) : ParameterLabel(i));

        CUIControl* back = CreateControl("CHAT_EDIT_BOX_BACK");
        Position(back,18,267,width,23);
        CUIEditBox* edit = new CUIEditBox;
        edit->CreateSub(this,"CHAT_EDIT_BOX",UI_FLAG_DEFAULT,(activity ? ACTIVITY_PARAM_FIRST : PARAM_FIRST)+i);
        edit->CreateCarrat("CHAT_CARRAT",TRUE,D3DCOLOR_XRGB(255,255,255));
        edit->SetFont(font);
        edit->SetLimitInput(10);
        edit->DoUSE_NUMBER(true);
        Position(edit,22,270,width-8,18);
        edit->SetProtectSizePoint();
        edit->SetEditString(activity ? kActivityDefaults[i] : kDefaults[i]);
        RegisterControl(edit);
        (activity ? m_activityParameters : m_parameters)[i] = edit;
        fields.push_back(label);
        fields.push_back(back);
        fields.push_back(edit);
    }
}

const CGMConsoleWindow::ButtonSpec* CGMConsoleWindow::PageButtons(Panel panel,int& count) const
{
    using namespace GMConsoleCatalog;
    using namespace GMConsoleText;
    enum { Q_COUNT=1, Q_SIZE=2, Q_MAP=12, Q_LEADER=16, Q_RADIUS=32 };
    enum { P_COUNT=1, P_MAP=6, P_LEVEL=8, P_SKILL=16, P_SCHOOL=32,
        P_ROLE=64, P_TARGET=128, P_LEADER=256, P_TACTICS=P_SKILL|P_ROLE|P_TARGET };
    static const ButtonSpec quickHunt[] = {
        {"",BUTTON_HUNT_MAP,0,0},
        {"",BUTTON_HUNT_MAP,1,0},
        {"",BUTTON_HUNT_MAP,2,0},
        {"",BUTTON_HUNT_MAP,3,0},
        {"",BUTTON_HUNT_MAP,4,0},
        {"",BUTTON_HUNT_MAP,5,0},
        {"",BUTTON_HUNT_MAP,6,0},
        {"",BUTTON_HUNT_MAP,7,0},
        {"",BUTTON_HUNT_MAP,8,0},
        {"",BUTTON_HUNT_MAP,9,0},
        {"",BUTTON_HUNT_MAP,10,0},
        {"",BUTTON_HUNT_MAP,11,0},
        {"",BUTTON_HUNT_MAP,12,0},
        {"",BUTTON_HUNT_MAP,13,0},
        {"",BUTTON_HUNT_MAP,14,0},
        {"",BUTTON_HUNT_MAP,15,0},
        {"\xA1\xE8\xCD\xB9\xCB\xB9\xE9\xD2",BUTTON_HUNT_PAGE,-1,0}, {"\xB6\xD1\xB4\xE4\xBB",BUTTON_HUNT_PAGE,1,0},
        {Preset01,BUTTON_HUNT_STATUS,0,0}, {"\xB5\xD1\xE9\xA7\xA4\xE8\xD2\xA2\xD1\xE9\xB9\xCA\xD9\xA7",BUTTON_HUNT_MODE,0,0}
    };
    static const ButtonSpec hunt[] = {
        {Preset03,BUTTON_PRESET,2,Q_COUNT|Q_RADIUS}, {Preset04,BUTTON_PRESET,3,Q_COUNT|Q_RADIUS},
        {Preset05,BUTTON_PRESET,4,Q_COUNT|Q_RADIUS}, {Preset08,BUTTON_PRESET,7,Q_MAP},
        {Preset01,BUTTON_PRESET,0,0}, {Preset02,BUTTON_PRESET,1,0}, {Preset11,BUTTON_PRESET,10,0},
        {"\xA1\xC5\xD1\xBA\xE4\xBB\xBB\xD8\xE8\xC1\xC5\xD1\xB4",BUTTON_HUNT_MODE,0,0}
    };
    static const ButtonSpec town[] = {
        {Preset06,BUTTON_PRESET,5,Q_COUNT}, {Preset07,BUTTON_PRESET,6,Q_COUNT},
        {Preset09,BUTTON_PRESET,8,0}, {Preset10,BUTTON_PRESET,9,0}
    };
    static const ButtonSpec group[] = {
        {PartyButton,BUTTON_GROUP,0,Q_COUNT|Q_SIZE|Q_MAP}, {GuildButton,BUTTON_GROUP,1,Q_LEADER},
        {GuildStatusButton,BUTTON_GROUP,2,Q_LEADER}
    };
    static const ButtonSpec quickPvp[] = {
        {"\x53\x47\x20\xA1\xD4\xC5\xB4\xEC\x20\x31",BUTTON_QUICK_GUILD,0,0},
        {"\x53\x47\x20\xA1\xD4\xC5\xB4\xEC\x20\x32",BUTTON_QUICK_GUILD,1,0},
        {"\x4D\x50\x20\xA1\xD4\xC5\xB4\xEC\x20\x31",BUTTON_QUICK_GUILD,2,0},
        {"\x4D\x50\x20\xA1\xD4\xC5\xB4\xEC\x20\x32",BUTTON_QUICK_GUILD,3,0},
        {"\x50\x48\x58\x20\xA1\xD4\xC5\xB4\xEC\x20\x31",BUTTON_QUICK_GUILD,4,0},
        {"\x50\x48\x58\x20\xA1\xD4\xC5\xB4\xEC\x20\x32",BUTTON_QUICK_GUILD,5,0},
        {"\x53\x47\x20\xA1\xD4\xC5\xB4\xEC\x20\x31",BUTTON_QUICK_GUILD,6,0},
        {"\x53\x47\x20\xA1\xD4\xC5\xB4\xEC\x20\x32",BUTTON_QUICK_GUILD,7,0},
        {"\x4D\x50\x20\xA1\xD4\xC5\xB4\xEC\x20\x31",BUTTON_QUICK_GUILD,8,0},
        {"\x4D\x50\x20\xA1\xD4\xC5\xB4\xEC\x20\x32",BUTTON_QUICK_GUILD,9,0},
        {"\x50\x48\x58\x20\xA1\xD4\xC5\xB4\xEC\x20\x31",BUTTON_QUICK_GUILD,10,0},
        {"\x50\x48\x58\x20\xA1\xD4\xC5\xB4\xEC\x20\x32",BUTTON_QUICK_GUILD,11,0},
        {Offense,BUTTON_QUICK_ROLE,1,0}, {Defense,BUTTON_QUICK_ROLE,2,0},
        {Disrupt,BUTTON_QUICK_ROLE,3,0}, {Hold,BUTTON_QUICK_ROLE,4,0},
        {"\xCD\xD1\xB5\xE2\xB9\xC1\xD1\xB5\xD4",BUTTON_QUICK_TARGET,0,0},
        {"\xBD\xE8\xD2\xC2\xC8\xD1\xB5\xC3\xD9",BUTTON_QUICK_TARGET,1,0},
        {"Tower",BUTTON_QUICK_TARGET,2,0}, {"Crystal",BUTTON_QUICK_TARGET,3,0},
        {"\xB5\xD1\xE9\xA7\xA4\xE8\xD2\xA2\xD1\xE9\xB9\xCA\xD9\xA7",BUTTON_ACTIVITY_MODE,0,0}
    };
    static const ButtonSpec pvp[] = {
        {"ส่งกิลด์ AI",BUTTON_ACTIVITY,14,P_COUNT|P_MAP|P_LEVEL|P_TACTICS|P_LEADER},
        {"สั่งกิลด์ AI",BUTTON_ACTIVITY,15,P_MAP|P_TACTICS|P_LEADER},
        {"ส่งทีมตามสถาบัน",BUTTON_ACTIVITY,0,P_COUNT|P_MAP|P_LEVEL|P_SCHOOL|P_TACTICS},
        {"สั่งทีมตามสถาบัน",BUTTON_ACTIVITY,1,P_MAP|P_SCHOOL|P_TACTICS},
        {EventStopButton,BUTTON_ACTIVITY,2,P_MAP}, {ControlStatusButton,BUTTON_ACTIVITY,3,P_MAP},
        {"Tyranny 222/0",BUTTON_MAP,0,0}, {"Emperium 191/0",BUTTON_MAP,1,0},
        {"Club War (รอเปิด)",BUTTON_MAP,2,0},
        {Offense,BUTTON_ROLE,1,0}, {Defense,BUTTON_ROLE,2,0},
        {Disrupt,BUTTON_ROLE,3,0}, {Hold,BUTTON_ROLE,4,0},
        {"อัตโนมัติ",BUTTON_TARGET,0,0}, {"ฝ่ายศัตรู",BUTTON_TARGET,1,0},
        {"Tower",BUTTON_TARGET,2,0}, {"Crystal",BUTTON_TARGET,3,0},
        {"\xA1\xC5\xD1\xBA\xE4\xBB\xBB\xD8\xE8\xC1\xC5\xD1\xB4",BUTTON_ACTIVITY_MODE,0,0}
    };
    static const ButtonSpec travel[] = {
        {Preset12,BUTTON_PRESET,11,0}, {Preset13,BUTTON_PRESET,12,0},
        {Preset14,BUTTON_PRESET,13,0}, {Preset15,BUTTON_PRESET,14,0}, {Preset16,BUTTON_PRESET,15,0}
    };
    switch (panel)
    {
    case PANEL_HUNT: if (m_huntQuick) { count=sizeof(quickHunt)/sizeof(quickHunt[0]); return quickHunt; } count=sizeof(hunt)/sizeof(hunt[0]); return hunt;
    case PANEL_TOWN: count=sizeof(town)/sizeof(town[0]); return town;
    case PANEL_GROUP: count=sizeof(group)/sizeof(group[0]); return group;
    case PANEL_ACTIVITY: if (m_activityQuick) { count=sizeof(quickPvp)/sizeof(quickPvp[0]); return quickPvp; } count=sizeof(pvp)/sizeof(pvp[0]); return pvp;
    case PANEL_TRAVEL: count=sizeof(travel)/sizeof(travel[0]); return travel;
    default: count=0; return NULL;
    }
}

void CGMConsoleWindow::ShowParameters(bool activity,unsigned mask)
{
    m_fieldMask=mask;
    m_visibleEditors.clear();
    for (size_t i=0; i<m_quickFields.size(); ++i) m_quickFields[i]->SetVisibleSingle(FALSE);
    for (size_t i=0; i<m_activityFields.size(); ++i) m_activityFields[i]->SetVisibleSingle(FALSE);
    const std::vector<CUIControl*>& widgets = activity ? m_activityFields : m_quickFields;
    CUIEditBox** editors = activity ? m_activityParameters : m_parameters;
    for (size_t i=0; i<widgets.size()/3; ++i)
    {
        if (!(mask & (1U << i))) continue;
        const int n=int(m_visibleEditors.size());
        const float x=18.0f+(n%5)*129.0f, y=249.0f+(n/5)*39.0f;
        Position(widgets[i*3],x,y,123,15);
        Position(widgets[i*3+1],x,y+15,123,23);
        Position(widgets[i*3+2],x+4,y+18,115,18);
        for (int part=0; part<3; ++part) widgets[i*3+part]->SetVisibleSingle(TRUE);
        m_visibleEditors.push_back(editors[i]);
    }
}

void CGMConsoleWindow::ClearSelection()
{
    m_selectedButton=-1;
    m_selectedKind=-1;
    m_selectedIndex=-1;
    m_generatedCommand.Empty();
    ShowParameters(false,0);
}

void CGMConsoleWindow::RefreshHuntMaps()
{
    GMConsoleHuntQuick::Snapshot(GLGaeaClient::GetInstance().GetMapList(),m_huntMaps);
    m_huntPage=GMConsoleHuntQuick::ClampPage(m_huntPage,m_huntMaps.size());
}
void CGMConsoleWindow::ShowPanel(Panel panel)
{
    if (panel!=m_panel)
    {
        EndEditors();
        const CString current=m_edit->GetEditString();
        if (m_selectedKind>=0 && (current==m_generatedCommand ||
            (m_selectedKind==3 && current.Find('<')>=0 && current.Find('>')>=0)))
            m_edit->SetEditString("");
        ClearSelection();
        m_panel=panel;
        if (m_panel==PANEL_HUNT) RefreshHuntMaps();
        FocusEditor(m_edit);
    }
    RenderPanel();
}

void CGMConsoleWindow::RenderPanel()
{
    using namespace GMConsoleCatalog;
    const D3DCOLOR normal=D3DCOLOR_XRGB(245,245,245), selected=D3DCOLOR_XRGB(125,230,255);
    const D3DCOLOR shortcut=D3DCOLOR_XRGB(245,210,135);
    for (int i=0; i<PANEL_COUNT; ++i)
    {
        m_tabs[i]->SetFlip(i==m_panel);
        m_tabs[i]->SetOneLineText(kTabs[i],i==m_panel ? selected : normal);
    }
    const bool quickHunt=m_panel==PANEL_HUNT && m_huntQuick;
    m_hint->SetText(quickHunt ? "\xE0\xC5\xD7\xCD\xA1\xA8\xD3\xB9\xC7\xB9\x20\xE1\xC5\xE9\xC7\xA1\xB4\xE1\xC1\xBE\xE0\xBE\xD7\xE8\xCD\xC5\xE8\xD2\x20\xC3\xD0\xBA\xBA\xA8\xD0\xB5\xC3\xC7\xA8\xE1\xC1\xBE\xCD\xD5\xA1\xA4\xC3\xD1\xE9\xA7" :
        (m_panel==PANEL_ACTIVITY && m_activityQuick ? "\xE0\xC5\xD7\xCD\xA1\xBA\xB7\xBA\xD2\xB7\xE1\xC5\xD0\xE0\xBB\xE9\xD2\xCB\xC1\xD2\xC2\x20\xE1\xC5\xE9\xC7\xA1\xB4\xA1\xD4\xC5\xB4\xEC" : kHints[m_panel]));
    const bool advancedActivity=m_panel==PANEL_ACTIVITY && !m_activityQuick;
    const bool quickActivity=m_panel==PANEL_ACTIVITY && m_activityQuick;
    m_mapLabel->SetVisibleSingle(advancedActivity || quickActivity);
    m_roleLabel->SetVisibleSingle(advancedActivity || quickActivity);
    m_targetLabel->SetVisibleSingle(advancedActivity || quickActivity);
    if (quickActivity)
    {
        Position(m_mapLabel,18,82,316,18); m_mapLabel->SetText("Tyranny 222/0");
        Position(m_roleLabel,342,82,316,18); m_roleLabel->SetText("Emperium 191/0");
        Position(m_targetLabel,18,180,644,15);
        m_targetLabel->SetText("\xE0\xC5\xD7\xCD\xA1\xBA\xB7\xBA\xD2\xB7");
    }
    else if (advancedActivity)
    {
        Position(m_mapLabel,18,139,72,18); m_mapLabel->SetText("\xCA\xB9\xD2\xC1");
        Position(m_roleLabel,18,165,72,18); m_roleLabel->SetText("\xBA\xB7\xBA\xD2\xB7");
        Position(m_targetLabel,18,191,72,18); m_targetLabel->SetText("\xE0\xBB\xE9\xD2\xCB\xC1\xD2\xC2");
    }
    if (quickHunt)
    {
        if (m_fieldMask!=1) ShowParameters(false,1);
        Position(m_quickFields[0],18,183,123,15);
        Position(m_quickFields[1],18,198,123,23);
        Position(m_quickFields[2],22,201,115,18);
    }
    Position(m_choice,quickHunt ? 160.0f : 18.0f,
        quickHunt ? 201.0f : (quickActivity ? 225.0f : (advancedActivity ? 235.0f : 230.0f)),
        quickHunt ? 498.0f : (advancedActivity ? 480.0f : 644.0f),15);

    int count=0;
    const ButtonSpec* page=PageButtons(m_panel,count);
    const Category* categories=Categories();
    const Category& category=categories[m_category];
    const char* choice=NULL;
    for (int i=0; i<24; ++i)
    {
        CString dynamicLabel;
        const char* text=NULL;
        D3DCOLOR color=normal;
        float x=18.0f+(i%4)*162.0f, y=82.0f+(i/4)*24.0f, width=154;
        if (m_panel==PANEL_CATALOG)
        {
            if (i<CATEGORY_COUNT)
            {
                text=categories[i].label;
                if (i==m_category) color=selected;
            }
            else if (i-CATEGORY_COUNT<category.count)
            {
                text=category.entries[i-CATEGORY_COUNT].label;
                y+=5;
            }
        }
        else if (i<count)
        {
            text=page[i].label;
            if (page[i].kind==BUTTON_HUNT_MAP)
            {
                GMConsoleHuntQuick::MapEntry map;
                if (GMConsoleHuntQuick::Pick(m_huntMaps,m_huntPage,size_t(page[i].argument),map))
                {
                    dynamicLabel.Format("%u/%u %s",map.mainId,map.subId,map.name.c_str());
                    text=dynamicLabel.GetString();
                }
                else text=NULL;
            }
            else if (page[i].kind==BUTTON_HUNT_PAGE)
            {
                x=page[i].argument<0 ? 18.0f : 180.0f; y=229.0f;
            }
            else if (page[i].kind==BUTTON_HUNT_STATUS)
            {
                x=342.0f; y=229.0f;
            }
            else if (page[i].kind==BUTTON_HUNT_MODE && quickHunt)
            {
                x=504.0f; y=229.0f;
            }
            else if (page[i].kind==BUTTON_QUICK_GUILD)
            {
                const int side=page[i].argument/6, item=page[i].argument%6;
                x=18.0f+side*324.0f+(item%2)*162.0f; y=104.0f+(item/2)*24.0f;
            }
            else if (page[i].kind==BUTTON_QUICK_ROLE)
            {
                x=18.0f+(page[i].argument-1)*162.0f; y=198.0f;
                color=DWORD(page[i].argument)==m_quickRole ? selected : shortcut;
            }
            else if (page[i].kind==BUTTON_QUICK_TARGET)
            {
                x=18.0f+page[i].argument*162.0f; y=242.0f;
                color=DWORD(page[i].argument)==m_quickTarget ? selected : shortcut;
            }
            else if (page[i].kind==BUTTON_ACTIVITY_MODE)
            { if (m_activityQuick) { x=18.0f; y=270.0f; } else { x=505.0f; y=210.0f; } }
            else if (page[i].kind==BUTTON_MAP)
            {
                x=89.0f+page[i].argument*150.0f; y=135; width=143;
                CString value; value.Format("%u",kPvpMaps[page[i].argument]);
                if (page[i].argument==2) color=D3DCOLOR_XRGB(155,155,155);
                else color=(m_activityParameters[1]->GetEditString()==value &&
                    m_activityParameters[2]->GetEditString()=="0") ? selected : shortcut;
            }
            else if (page[i].kind==BUTTON_ROLE)
            {
                x=89.0f+(page[i].argument-1)*140.0f; y=161; width=132;
                CString value; value.Format("%d",page[i].argument);
                color=m_activityParameters[6]->GetEditString()==value ? selected : shortcut;
            }
            else if (page[i].kind==BUTTON_TARGET)
            {
                x=89.0f+page[i].argument*140.0f; y=187; width=132;
                CString value; value.Format("%d",page[i].argument);
                color=m_activityParameters[7]->GetEditString()==value ? selected : shortcut;
            }
        }
        if (i==m_selectedButton && text)
        {
            choice=text;
            color=selected;
        }
        m_gridButtons[i]->SetVisibleSingle(text!=NULL);
        if (text)
        {
            Position(m_gridButtons[i],x,y,width,22);
            m_gridButtons[i]->SetOneLineText(text,color);
        }
    }
    CString caption;
    if (quickHunt)
    {
        const unsigned pages=unsigned(GMConsoleHuntQuick::PageCount(m_huntMaps.size()));
        caption.Format("\xCB\xB9\xE9\xD2\x20\x25\x75\x2F\x25\x75\x20\x2D\x20\xE0\xC5\xD7\xCD\xA1\xE1\xC1\xBE\xE0\xBE\xD7\xE8\xCD\xCA\xE8\xA7\x20\x41\x49\x20\xC5\xE8\xD2",pages ? unsigned(m_huntPage+1) : 0U,pages);
    }
    else if (choice) caption.Format("คำสั่งที่เลือก  %s",choice);
    else if (quickActivity) caption="\xE0\xC5\xD7\xCD\xA1\xE0\xBB\xE9\xD2\xCB\xC1\xD2\xC2";
    else if (m_panel==PANEL_ACTIVITY) caption="เลือกคำสั่งด้านบนเพื่อแสดงช่องที่ต้องกรอก";
    else caption="เลือกคำสั่งด้านบน หรือพิมพ์คำสั่งโดยตรง";
    m_choice->SetText(caption);
    const UIRECT position=GetGlobalPos();
    SetGlobalPos(position);
}

void CGMConsoleWindow::ActivityHelp()
{
    using namespace GMConsoleCatalog;
    const D3DCOLOR color = D3DCOLOR_XRGB(130,220,255);
    Append(ActivityLevel,color);
    Append(ActivitySchool,color);
    Append(ActivityRole,color);
    Append(ActivityTarget,color);
    Append("ส่งกิลด์ AI ใช้เลขตัวละครหัวหน้าและจำนวน 8-16 ตัว",color);
    Append("Club War 214/0 ยังไม่เปิดรับทีม AI ในชุดนี้",color);
}

void CGMConsoleWindow::SelectGridButton(int index)
{
    using namespace GMConsoleCatalog;
    const unsigned long role=GLGaeaClient::GetInstance().GetCharacter()->m_dwUserLvl;
    const bool master=GMConsolePolicy::IsMaster(role);
    if (m_panel==PANEL_CATALOG)
    {
        if (index<CATEGORY_COUNT)
        {
            EndEditors();
            const CString current=m_edit->GetEditString();
            if (m_selectedKind==3 && (current==m_generatedCommand ||
                (current.Find('<')>=0 && current.Find('>')>=0))) m_edit->SetEditString("");
            ClearSelection();
            m_category=index;
            RenderPanel();
            return;
        }
        const Category& category=Categories()[m_category];
        const int command=index-CATEGORY_COUNT;
        if (command>=category.count) return;
        const Entry& entry=category.entries[command];
        if (UserPrivilegeRank(role)<entry.minimumRank)
        {
            Append(entry.minimumRank==30 ? GMConsoleText::PresetMaster : GMConsoleText::Permission,
                D3DCOLOR_XRGB(255,130,100));
            return;
        }
        SetCommand(entry.syntax);
        m_selectedKind=3;
        m_selectedButton=index;
        m_generatedCommand=entry.syntax;
        RenderPanel();
        return;
    }

    int count=0;
    const ButtonSpec* page=PageButtons(m_panel,count);
    if (index<0 || index>=count) return;
    const ButtonSpec& button=page[index];
    if (!master && (button.kind!=BUTTON_PRESET || GMConsolePolicy::Presets()[button.argument].master))
    {
        Append(GMConsoleText::PresetMaster,D3DCOLOR_XRGB(255,130,100));
        return;
    }
    if (button.kind==BUTTON_HUNT_MODE)
    {
        EndEditors();
        SetCommand("");
        ClearSelection();
        m_huntQuick=!m_huntQuick;
        if (m_huntQuick) RefreshHuntMaps();
        RenderPanel();
        return;
    }
    if (button.kind==BUTTON_HUNT_PAGE)
    {
        EndEditors();
        const size_t pages=GMConsoleHuntQuick::PageCount(m_huntMaps.size());
        if (button.argument<0 && m_huntPage>0) --m_huntPage;
        else if (button.argument>0 && m_huntPage+1<pages) ++m_huntPage;
        RenderPanel();
        return;
    }
    if (button.kind==BUTTON_HUNT_STATUS)
    {
        EndEditors();
        SetCommand(GMConsolePolicy::Presets()[0].command);
        Submit();
        return;
    }
    if (button.kind==BUTTON_HUNT_MAP)
    {
        EndEditors();
        DWORD huntCount=0;
        if (!ReadParameter(m_parameters[0],ParameterLabel(0),1,450,huntCount)) return;
        GMConsoleHuntQuick::MapEntry map;
        if (!GMConsoleHuntQuick::Pick(m_huntMaps,m_huntPage,size_t(button.argument),map)) return;
        CString command;
        if (!GMConsoleHuntQuick::BuildCommand(unsigned(huntCount),map,command)) return;
        SetCommand(command);
        Submit();
        return;
    }
    if (button.kind==BUTTON_ACTIVITY_MODE)
    {
        EndEditors();
        SetCommand("");
        ClearSelection();
        m_activityQuick=!m_activityQuick;
        RenderPanel();
        return;
    }
    if (button.kind==BUTTON_QUICK_ROLE || button.kind==BUTTON_QUICK_TARGET)
    {
        EndEditors();
        if (button.kind==BUTTON_QUICK_ROLE) m_quickRole=DWORD(button.argument);
        else m_quickTarget=DWORD(button.argument);
        RenderPanel();
        return;
    }
    if (button.kind==BUTTON_QUICK_GUILD)
    {
        CString command;
        if (!BuildQuickGuildCommand(button.argument,m_quickRole,m_quickTarget,command))
        {
            const char* problem=button.argument<6 ?
                "\x54\x79\x72\x61\x6E\x6E\x79\x20\xE3\xAA\xE9\xE0\xBB\xE9\xD2\x20\x43\x72\x79\x73\x74\x61\x6C\x20\xE4\xC1\xE8\xE4\xB4\xE9\x20\xE0\xC5\xD7\xCD\xA1\x20\x54\x6F\x77\x65\x72\x20\xCB\xC3\xD7\xCD\xC8\xD1\xB5\xC3\xD9" :
                "\x45\x6D\x70\x65\x72\x69\x75\x6D\x20\xE3\xAA\xE9\xE0\xBB\xE9\xD2\x20\x54\x6F\x77\x65\x72\x20\xE4\xC1\xE8\xE4\xB4\xE9\x20\xE0\xC5\xD7\xCD\xA1\x20\x43\x72\x79\x73\x74\x61\x6C\x20\xCB\xC3\xD7\xCD\xC8\xD1\xB5\xC3\xD9";
            Append(problem,D3DCOLOR_XRGB(255,130,100));
            return;
        }
        ClearSelection();
        SetCommand(command);
        Submit();
        return;
    }
    if (button.kind==BUTTON_MAP || button.kind==BUTTON_ROLE || button.kind==BUTTON_TARGET)
    {
        EndEditors();
        CString value;
        if (button.kind==BUTTON_MAP)
        {
            if (button.argument==2)
            {
                Append("Club War 214/0 ยังไม่เปิดรับทีม AI ในชุดนี้",D3DCOLOR_XRGB(255,180,80));
                return;
            }
            value.Format("%u",kPvpMaps[button.argument]);
            m_activityParameters[1]->SetEditString(value);
            m_activityParameters[2]->SetEditString("0");
            m_activityParameters[7]->SetEditString("0");
        }
        else
        {
            value.Format("%d",button.argument);
            m_activityParameters[button.kind==BUTTON_ROLE ? 6 : 7]->SetEditString(value);
        }
        if (m_selectedKind==2 && m_edit->GetEditString()==m_generatedCommand)
            ActivityCommand(m_selectedIndex);
        RenderPanel();
        return;
    }

    SetCommand("");
    m_selectedButton=index;
    ShowParameters(button.kind==BUTTON_ACTIVITY,button.fields);
    m_selectedKind=button.kind==BUTTON_PRESET ? 0 : (button.kind==BUTTON_GROUP ? 1 : 2);
    m_selectedIndex=button.argument;
    if (m_selectedKind==0) Preset(m_selectedIndex);
    else if (m_selectedKind==1) GroupCommand(m_selectedIndex);
    else ActivityCommand(m_selectedIndex);
    RenderPanel();
}

bool CGMConsoleWindow::ActivityCommand(int index)
{
    DWORD v[ACTIVITY_PARAMETER_COUNT] = {0};
    const bool guild = index==14 || index==15;
    const DWORD minimum[] = {guild ? 8U : 1U,0,0,guild ? 1U : 0U,guild ? 1U : 0U,0,1,0,20050};
    const DWORD maximum[] = {guild ? 16U : 450U,65534,65534,150,guild ? 147U : 150U,3,4,3,20499};
    CString command;
    for (int i=0; i<ACTIVITY_PARAMETER_COUNT; ++i)
    {
        if (!(m_fieldMask & (1U << i))) continue;
        if (!ReadParameter(m_activityParameters[i],ActivityLabel(i),minimum[i],maximum[i],v[i]))
            return false;
    }
    if (index==14)
        command.Format("/ranlife_event_guild %u %u %u %u %u %u %u %u",v[0],v[1],v[2],v[8],v[6],v[7],v[4],v[3]);
    else if (index==15)
        command.Format("/ranlife_event_guild_order %u %u %u %u %u %u",v[1],v[2],v[8],v[6],v[7],v[4]);
    else if (index==0)
        command.Format("/ranlife_event_plan %u %u %u %u %u %u %u %u",v[0],v[1],v[2],v[3],v[4],v[5],v[6],v[7]);
    else if (index==1)
        command.Format("/ranlife_event_order %u %u %u %u %u %u",v[1],v[2],v[5],v[6],v[7],v[4]);
    else
        command.Format(index==2 ? "/ranlife_event_stop %u %u" : "/ranlife_control_status %u %u",v[1],v[2]);
    SetCommand(command);
    m_selectedKind = 2;
    m_selectedIndex = index;
    m_generatedCommand = command;
    return true;
}

void CGMConsoleWindow::ResetSession()
{
    // Clear cached text without flushing another window's shared input buffer.
    EndEditors();
    if (m_edit) m_edit->SetEditString("");
    for (int i=0; i<6; ++i) if (m_parameters[i]) m_parameters[i]->SetEditString(kDefaults[i]);
    for (int i=0; i<ACTIVITY_PARAMETER_COUNT; ++i)
        if (m_activityParameters[i]) m_activityParameters[i]->SetEditString(kActivityDefaults[i]);
    m_panel = PANEL_HUNT;
    m_huntQuick = true;
    m_huntPage = 0;
    m_huntMaps.clear();
    m_activityQuick = true;
    m_quickRole = 1;
    m_quickTarget = 0;
    m_category = 0;
    m_showGameLog = false;
    m_runningCommand = false;
    ClearSelection();
    if (m_logFilterButton)
    {
        m_logFilterButton->SetOneLineText("รับข้อความเกม");
        m_logTitle->SetText("ผลคำสั่ง");
        RenderPanel();
    }
    if (m_log) m_log->ClearText();
    m_history.Clear();
    m_character = 0;
    m_pendingFocus = false;
    m_requestedEdit = NULL;
    m_selectedKind = -1; m_selectedIndex = -1; m_generatedCommand.Empty();
    m_submitted = false;
}

bool CGMConsoleWindow::CheckSession()
{
    GLCharacter* character = GLGaeaClient::GetInstance().GetCharacter();
    if (!character || !GMConsolePolicy::CanOpen(character->m_dwUserLvl))
    {
        if (m_character || m_pendingFocus || (m_edit && m_edit->IsBegin())) ResetSession();
        return false;
    }
    const DWORD id = character->GetCharID();
    if (m_character != id) { ResetSession(); m_character = id; }
    return true;
}

void CGMConsoleWindow::Open()
{
    if (!CheckSession()) return;
    RefreshHuntMaps();
    RenderPanel();
    if (m_log && !m_log->GetTotalLine()) Help();
    // Chat calls the command parser before releasing its shared input owner.
    DXInputString::GetInstance().OffInput();
    m_requestedEdit = m_edit;
    m_pendingFocus = true;
}

void CGMConsoleWindow::SetVisibleSingle(BOOL visible)
{
    if (!visible)
    {
        m_pendingFocus = false;
        m_requestedEdit = NULL;
        EndEditors();
    }
    CUIWindowEx::SetVisibleSingle(visible);
}

void CGMConsoleWindow::RefreshScroll(bool bottom)
{
    if (!m_log || !m_scroll) return;
    const int total = m_log->GetTotalLine();
    const int visible = m_log->GetVisibleLine();
    CBasicScrollThumbFrame* thumb = m_scroll->GetThumbFrame();
    thumb->SetState(total, visible);
    if (bottom) thumb->SetPercent(CBasicScrollThumbFrame::fHUNDRED_PERCENT);
    const int extra = total > visible ? total-visible : 0;
    m_log->SetCurLine(int(extra * thumb->GetPercent() + 0.5f));
    m_scroll->SetVisibleSingle(TRUE);
}

void CGMConsoleWindow::Append(const char* text, D3DCOLOR color)
{
    if (!m_log || !text || !*text || !CheckSession()) return;
    SYSTEMTIME time; GetLocalTime(&time);
    CString line;
    line.Format("[%02u:%02u:%02u] %s", time.wHour, time.wMinute, time.wSecond, text);
    CBasicScrollThumbFrame* thumb=m_scroll->GetThumbFrame();
    const int before=m_log->GetTotalLine();
    const int visible=m_log->GetVisibleLine();
    const bool follow=before<=visible || thumb->GetPercent()>=0.999f;
    const int lineBefore=m_log->GetCurLine();
    m_log->AddText(line,color);
    const int extra=m_log->GetTotalLine()-visible;
    if (!follow && extra>0)
    {
        thumb->SetState(m_log->GetTotalLine(),visible);
        thumb->SetPercent(float(lineBefore)/extra);
    }
    RefreshScroll(follow);
}

void CGMConsoleWindow::AppendGameConsole(const char* text)
{
    if (m_runningCommand || (m_showGameLog && IsVisible()))
        Append(text,D3DCOLOR_XRGB(220,220,220));
}

void CGMConsoleWindow::ToggleGameLog()
{
    m_showGameLog=!m_showGameLog;
    m_logFilterButton->SetOneLineText(m_showGameLog ? "หยุดรับข้อความเกม" : "รับข้อความเกม");
    m_logTitle->SetText(m_showGameLog ? "ผลคำสั่งและข้อความเกม" : "ผลคำสั่ง");
}

void CGMConsoleWindow::SetCommand(const CString& text)
{
    if (!m_edit) return;
    EndEditors();
    m_edit->SetEditString(text);
    m_selectedKind = -1; m_selectedIndex = -1; m_generatedCommand.Empty();
    // Also hand off a chat editor that was reopened while this window is up.
    DXInputString::GetInstance().OffInput();
    m_requestedEdit = m_edit;
    m_pendingFocus = true;
}

void CGMConsoleWindow::EndEditors()
{
    for (int i=0; i<7+ACTIVITY_PARAMETER_COUNT; ++i)
    {
        CUIEditBox* editor = i==0 ? m_edit : (i<7 ? m_parameters[i-1] : m_activityParameters[i-7]);
        if (!editor || !editor->IsBegin()) continue;
        // Buttons are visited before some editors. Keep the latest native
        // input even if the user types and clicks in the same update frame.
        if (IsFocusControl() && DXInputString::GetInstance().IsOn())
        {
            const CString current(DXInputString::GetInstance().GetString());
            editor->SetEditString(current);
        }
        editor->EndEdit();
    }
}

void CGMConsoleWindow::FocusEditor(CUIEditBox* editor)
{
    EndEditors();
    DXInputString::GetInstance().OffInput();
    m_requestedEdit = editor;
    m_pendingFocus = editor != NULL;
}

bool CGMConsoleWindow::Parameter(int index, DWORD minimum, DWORD maximum, DWORD& value)
{
    return index>=0 && index<6 &&
        ReadParameter(m_parameters[index],ParameterLabel(index),minimum,maximum,value);
}

bool CGMConsoleWindow::ReadParameter(CUIEditBox* editor, const char* label,
                                    DWORD minimum, DWORD maximum, DWORD& value)
{
    if (!editor) return false;
    if (editor->IsBegin() && DXInputString::GetInstance().IsOn() && IsFocusControl())
    {
        const CString current(DXInputString::GetInstance().GetString());
        editor->SetEditString(current);
    }
    unsigned long parsed = 0;
    if (!GMConsolePolicy::Number(editor->GetEditString().GetString(),minimum,maximum,parsed))
    {
        CString line;
        line.Format(GMConsoleText::ParameterError,label,minimum,maximum);
        Append(line,D3DCOLOR_XRGB(255,130,100));
        FocusEditor(editor);
        return false;
    }
    value = DWORD(parsed);
    return true;
}

bool CGMConsoleWindow::Preset(int index)
{
    DWORD count=0, main=0, sub=0, radius=0;
    CString command;
    if (index >= 2 && index <= 4)
    {
        if (!Parameter(0,1,450,count) || !Parameter(5,50,300,radius)) return false;
        main = index == 2 ? 27 : (index == 3 ? 30 : 227);
        CString map; map.Format("%u",main); m_parameters[2]->SetEditString(map);
        m_parameters[3]->SetEditString("0");
        command.Format("/ranlife_hunt %u %u 0 %u",count,main,radius);
    }
    else if (index == 5 || index == 6)
    {
        if (!Parameter(0,1,25,count)) return false;
        command.Format(index == 5 ? "/ranlife_shop %u" : "/ranlife_afk %u",count);
    }
    else if (index == 7)
    {
        if (!Parameter(2,0,65534,main) || !Parameter(3,0,65534,sub)) return false;
        command.Format("/ranlife_hunt_stop %u %u",main,sub);
    }
    else if (index>=11 && index<=14)
    {
        static const char* const travel[]={
            "/move2char_cn <name>", "/genchar_cn <name>", "/move2gate <gate>",
            "/move2pos <mapMid> <mapSid> <x> <y>"
        };
        SetCommand(travel[index-11]);
        m_selectedKind=3;
        m_generatedCommand=travel[index-11];
        return true;
    }
    else command = GMConsolePolicy::Presets()[index].command;
    SetCommand(command);
    m_selectedKind = 0; m_selectedIndex = index; m_generatedCommand = command;
    return true;
}

bool CGMConsoleWindow::GroupCommand(int index)
{
    CString command;
    if (index==0)
    {
        DWORD count=0,size=0,main=0,sub=0;
        if (!Parameter(0,2,450,count) || !Parameter(1,2,8,size) ||
            !Parameter(2,0,65534,main) || !Parameter(3,0,65534,sub)) return false;
        command.Format("/ranlife_party %u %u %u %u",count,size,main,sub);
    }
    else
    {
        DWORD leader=0;
        if (!Parameter(4,20050,20499,leader)) return false;
        command.Format(index==1 ? "/ranlife_guild %u" : "/ranlife_guild_status %u",leader);
    }
    SetCommand(command);
    m_selectedKind=1; m_selectedIndex=index; m_generatedCommand=command;
    return true;
}

void CGMConsoleWindow::Submit()
{
    if (!CheckSession() || !m_edit) return;
    EndEditors();
    if (m_selectedKind >= 0 && m_selectedKind < 3 && m_edit->GetEditString() == m_generatedCommand)
    {
        const int kind = m_selectedKind, index = m_selectedIndex;
        if (!(kind == 0 ? Preset(index) : (kind == 1 ? GroupCommand(index) : ActivityCommand(index)))) return;
        EndEditors();
    }
    const std::string command = GMConsolePolicy::Trim(m_edit->GetEditString().GetString());
    if (m_selectedKind == 3 && command.find('<') != std::string::npos && command.find('>') != std::string::npos)
    {
        Append(GMConsoleCatalog::FillTemplate,D3DCOLOR_XRGB(255,130,100));
        FocusEditor(m_edit);
        return;
    }
    const unsigned long role = GLGaeaClient::GetInstance().GetCharacter()->m_dwUserLvl;
    const char* error = GMConsolePolicy::Validate(role, command);
    if (error) { Append(error, D3DCOLOR_XRGB(255,130,100)); FocusEditor(m_edit); return; }
    const DWORD now = GetTickCount();
    if (m_submitted && DWORD(now-m_lastSubmit) < 1000)
    { Append(GMConsoleText::Throttle, D3DCOLOR_XRGB(255,180,80)); FocusEditor(m_edit); return; }
    m_lastSubmit = now; m_submitted = true;
    const bool itemPassword = command == "/km" || command.compare(0,4,"/km ") == 0 ||
        command.compare(0,4,"/km,") == 0;
    if (!itemPassword) m_history.Add(command);
    CString echo;
    echo.Format("> %s", itemPassword ? "/km ..." : command.c_str());
    Append(echo, D3DCOLOR_XRGB(255,235,130));
    if (command == "/gmconsole" || command == "/gmc")
    { CInnerInterface::GetInstance().HideGroup(GM_CONSOLE_WINDOW); return; }
    m_runningCommand=true;
    const bool handled=dxincommand::command(command.c_str(),NULL);
    m_runningCommand=false;
    Append(handled ? GMConsoleText::Handled : GMConsoleText::Unknown,D3DCOLOR_XRGB(190,190,190));
    if (IsVisible())
    {
        SetCommand("");
        ClearSelection();
        RenderPanel();
    }
}

void CGMConsoleWindow::Help()
{
    if (m_panel==PANEL_ACTIVITY) { ActivityHelp(); return; }
    Append(kHints[m_panel],D3DCOLOR_XRGB(130,220,255));
    const char* help=NULL;
    switch (m_panel)
    {
    case PANEL_HUNT: help=GMConsoleText::HelpHunt; break;
    case PANEL_TOWN: help=GMConsoleText::HelpTown; break;
    case PANEL_GROUP:
        Append(GMConsoleText::HelpParty,D3DCOLOR_XRGB(220,220,220));
        help=GMConsoleText::HelpGuild; break;
    case PANEL_TRAVEL: help=GMConsoleText::HelpWarp; break;
    default: break;
    }
    if (help) Append(help,D3DCOLOR_XRGB(220,220,220));
}

void CGMConsoleWindow::TranslateUIMessage(UIGUID id,DWORD message)
{
    CUIWindowEx::TranslateUIMessage(id,message);
    if (!IsVisible() || !CheckSession()) return;
    if (CHECK_MOUSE_IN_LBDOWNLIKE(message))
    {
        if (id==COMMAND_EDIT) FocusEditor(m_edit);
        else if (id>=PARAM_FIRST && id<=PARAM_LAST && m_parameters[id-PARAM_FIRST]->IsVisible())
            FocusEditor(m_parameters[id-PARAM_FIRST]);
        else if (id>=ACTIVITY_PARAM_FIRST && id<=ACTIVITY_PARAM_LAST &&
            m_activityParameters[id-ACTIVITY_PARAM_FIRST]->IsVisible())
            FocusEditor(m_activityParameters[id-ACTIVITY_PARAM_FIRST]);
    }
    if (!CHECK_MOUSEIN_LBUPLIKE(message)) return;
    if (id==RUN_BUTTON) Submit();
    else if (id==CLEAR_BUTTON) { m_log->ClearText(); RefreshScroll(true); }
    else if (id==HELP_BUTTON) Help();
    else if (id==LOG_FILTER_BUTTON) ToggleGameLog();
    else if (id>=TAB_FIRST && id<=TAB_LAST) ShowPanel(Panel(id-TAB_FIRST));
    else if (id>=GRID_FIRST && id<=GRID_LAST) SelectGridButton(id-GRID_FIRST);
}

void CGMConsoleWindow::Update(int x, int y, BYTE lb, BYTE mb, BYTE rb,
                              int scroll, float elapsed, BOOL first)
{
    if (!CheckSession())
    {
        if (IsVisible()) CInnerInterface::GetInstance().HideGroup(GM_CONSOLE_WINDOW);
        return;
    }
    CUIWindowEx::Update(x,y,lb,mb,rb,scroll,elapsed,first);
    if (!IsVisible()) return;
    if (!IsFocusControl())
    {
        EndEditors();
        return;
    }
    CBasicChat* chat = CInnerInterface::GetInstance().GetChat();
    if (m_pendingFocus && (!chat || !chat->IsCHAT_BEGIN()) && !DXInputString::GetInstance().IsOn())
    {
        m_pendingFocus = !m_requestedEdit || !m_requestedEdit->BeginEdit();
        // Do not reuse the Enter key that opened the console from chat.
        return;
    }
    if (first && m_edit->IsBegin())
    {
        UIKeyCheck* input = UIKeyCheck::GetInstance();
        if (input->Check(DIK_RETURN, DXKEY_DOWN) || input->Check(DIK_NUMPADENTER, DXKEY_DOWN))
        {
            if (DXInputString::GetInstance().CheckEnterKeyDown()) Submit();
        }
        else
        {
            const bool previous=input->Check(DIK_UP,DXKEY_DOWN);
            if (previous || input->Check(DIK_DOWN,DXKEY_DOWN))
            {
                const std::string command=previous ?
                    m_history.Previous(m_edit->GetEditString().GetString()) : m_history.Next();
                SetCommand(command.c_str());
                ClearSelection();
                RenderPanel();
            }
            else if (input->Check(DIK_TAB,DXKEY_DOWN) && !m_visibleEditors.empty())
                FocusEditor(m_visibleEditors.front());
        }
    }
    else if (first)
    {
        for (size_t i=0; i<m_visibleEditors.size(); ++i) if (m_visibleEditors[i]->IsBegin())
        {
            UIKeyCheck* input=UIKeyCheck::GetInstance();
            if (input->Check(DIK_RETURN,DXKEY_DOWN) || input->Check(DIK_NUMPADENTER,DXKEY_DOWN))
            {
                if (DXInputString::GetInstance().CheckEnterKeyDown()) FocusEditor(m_edit);
            }
            else if (input->Check(DIK_TAB,DXKEY_DOWN))
                FocusEditor(i+1==m_visibleEditors.size() ? m_edit : m_visibleEditors[i+1]);
            break;
        }
    }
    RefreshScroll(false);
}
