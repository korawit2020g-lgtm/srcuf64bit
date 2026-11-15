// Included by BasicChat.cpp. Configuration is local, beside the game executable.
#include "../../Lib_Engine/Common/IniLoader.h"
#include "../../Lib_Engine/Common/ServiceWebPolicy.h"
class CClientLinkIcon : public CBasicButton
{
    CString m_label;
public:
    CClientLinkIcon(const char* label) : m_label(label) { m_wFlipMode=CLICK_FLIP; }
    virtual void Update(int x,int y,BYTE LB,BYTE MB,BYTE RB,int scroll,float elapsed,BOOL first)
    {
        CBasicButton::Update(x,y,LB,MB,RB,scroll,elapsed,first);
        BOOL over=CHECK_MOUSE_IN(GetMessageEx());
        SetDiffuse(over ? (IsFlip()?D3DCOLOR_XRGB(160,160,160):D3DCOLOR_XRGB(255,255,255)) : D3DCOLOR_XRGB(215,215,215));
        if(over) CInnerInterface::GetInstance().SHOW_COMMON_LINEINFO(m_label,NS_UITEXTCOLOR::WHITE);
    }
};
void CBasicChat::CreateWebLinks()
{
    char config[MAX_PATH]={0};
    DWORD count=GetModuleFileNameA(NULL,config,MAX_PATH);
    if(!count || count>=MAX_PATH) return;
    char* slash=strrchr(config,'\\');
    if(!slash) return;
    slash[1]=0;
    if(FAILED(StringCchCatA(config,MAX_PATH,"param.ini"))) return;
    CIniLoader linkConfig;
    linkConfig.SetUseErrorMsgBox(FALSE);
    if(!linkConfig.open(config,true)) return;
    const char* sections[1]={"CLIENT_LINK_TOPUP"};
    const char* defaults[1]={ServiceWebPolicy::DefaultTopupUrl()};
    const char* labels[2]={"\xE0\xB5\xD4\xC1\xE0\xA7\xD4\xB9","\xA4\xD0\xE1\xB9\xB9"};
    for(int i=0;i<1;++i) {
        m_webURL[i]=defaults[i];
        linkConfig.getflag(sections[i],"URL",0,1,m_webURL[i]);
        m_webX[i]=8+i*44;
        m_webBottom[i]=10;
        linkConfig.getflag(sections[i],"X",0,1,m_webX[i]);
        linkConfig.getflag(sections[i],"BOTTOM",0,1,m_webBottom[i]);
        // Bound offsets to avoid corrupted config placing controls far outside the UI.
        if(m_webX[i]<-500 || m_webX[i]>2000) m_webX[i]=8+i*44;
        if(m_webBottom[i]<0 || m_webBottom[i]>1000) m_webBottom[i]=10;
        CClientLinkIcon* button=new CClientLinkIcon(labels[i]);
        button->CreateSub(this,"BASIC_TEXT_BUTTON22",UI_FLAG_DEFAULT,WEB_TOPUP+i);
        button->SetLocalPos(UIRECT(0,0,40.0f,40.0f));
        button->SetTextureName("topup.png");
        // Original PNGs include transparent padding. Crop UVs, not the source files.
        button->SetTexturePos(UIRECT(0.07f,0.075f,0.86f,0.85f));
        // Keep the topup shortcut hidden; do not recreate the removed rank link.
        button->SetUseRender(FALSE);
        button->SetUseGlobalAction(FALSE);
        button->SetVisibleSingle(FALSE);
        RegisterControl(button);
        m_webButtons[i]=button;
    }
}

void CBasicChat::PositionWebLinks()
{
    const UIRECT& chat=GetGlobalPos();
    for(int i=0;i<2;++i) if(m_webButtons[i])
        m_webButtons[i]->SetGlobalPos(UIRECT(chat.right+m_webX[i],chat.bottom-m_webBottom[i]-40.0f,40.0f,40.0f));
}

void CBasicChat::OpenWebLink(int index)
{
    if(index!=0) return; // Ranking URL/shortcut is no longer supported.
    DWORD now=GetTickCount();
    if((DWORD)(now-m_lastWebClick)<2000) return;
    m_lastWebClick=now;
    CString url=m_webURL[index];
    url.TrimLeft(); url.TrimRight();
    if(!ServiceWebPolicy::Allowed(url.GetString()))
        url=ServiceWebPolicy::DefaultTopupUrl();
    if(url.IsEmpty()) {
        CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::DISABLE,
            "\xC2\xD1\xA7\xE4\xC1\xE8\xE4\xB4\xE9\xA1\xD3\xCB\xB9\xB4 URL");
        return;
    }
    if(!ServiceWebPolicy::Allowed(url.GetString())) {
        CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::RED,"URL blocked: only https://ran-refresh.com is allowed");
        return;
    }
    CInnerInterface::GetInstance().OpenServiceWindow(index,url.GetString());
}
