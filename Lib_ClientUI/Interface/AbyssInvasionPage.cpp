#include "StdAfx.h"
#include "AbyssInvasionPage.h"
#include "BasicTextBox.h"
#include "BasicTextButton.h"
#include "BasicLineBox.h"
#include "BasicLineBoxEx.h"
#include "d3dfont.h"
#include "GameTextControl.h"
#include "UITextControl.h"
#include "../Lib_Engine/DxCommon/DxFontMan.h"
#include "../../FeatureWork/AbyssInvasion/GLAbyssInvasionClient.h"
#include "RANPARAM.h"

namespace { const char* AT(const char* k,const char* f){const char* s=ID2GAMEINTEXT(k);return(s&&s[0])?s:f;} }
CAbyssInvasionPage::CAbyssInvasionPage():m_pTitle(NULL),m_pObjective(NULL),m_pState(NULL),m_pDaily(NULL),m_pRemain(NULL),m_pLevel(NULL),m_pWave(NULL),m_pEnter(NULL),m_pRejoin(NULL),m_fUpdate(0){}
CBasicTextBox* CAbyssInvasionPage::CreateText(const char* id,CD3DFontPar* f,int a){CBasicTextBox* p=new CBasicTextBox;p->CreateSub(this,id);p->SetFont(f);p->SetTextAlign(a);RegisterControl(p);return p;}
void CAbyssInvasionPage::CreateSubControl()
{
	CD3DFontPar* f=DxFontMan::GetInstance().LoadDxFont(_DEFAULT_FONT,9,_DEFAULT_FONT_SHADOW_FLAG);
	const char* panels[]={"ABYSS_INVASION_PAGE_LINEBOX_HEAD","ABYSS_INVASION_PAGE_LINEBOX_BODY","ABYSS_INVASION_PAGE_LINEBOX_BOTTOM"};
	for(int i=0;i<3;++i){CBasicLineBox* p=new CBasicLineBox;p->CreateSub(this,"BASIC_LINE_BOX_QUEST_LIST",UI_FLAG_XSIZE|UI_FLAG_YSIZE);p->CreateBaseBoxQuestList(const_cast<char*>(panels[i]));RegisterControl(p);CBasicLineBox* b=new CBasicLineBox;b->CreateSub(this,"BASIC_LINE_BOX_WHITE",UI_FLAG_XSIZE|UI_FLAG_YSIZE);b->CreateBaseBoxWhiteBlankBody(const_cast<char*>(panels[i]));RegisterControl(b);}
	m_pTitle=CreateText("ABYSS_INVASION_PAGE_TITLE",f,TEXT_ALIGN_LEFT|TEXT_ALIGN_CENTER_Y);
	m_pObjective=CreateText("ABYSS_INVASION_PAGE_OBJECTIVE",f,TEXT_ALIGN_LEFT);
	m_pState=CreateText("ABYSS_INVASION_PAGE_STATE",f,TEXT_ALIGN_LEFT);
	m_pDaily=CreateText("ABYSS_INVASION_PAGE_DAILY",f,TEXT_ALIGN_LEFT);
	m_pRemain=CreateText("ABYSS_INVASION_PAGE_REMAIN",f,TEXT_ALIGN_LEFT);
	m_pLevel=CreateText("ABYSS_INVASION_PAGE_LEVEL",f,TEXT_ALIGN_LEFT);
	m_pTitle->AddText(AT("ABYSS_INVASION_TITLE","Abyss Invasion"),NS_UITEXTCOLOR::ORANGE);
	m_pObjective->AddText(AT("ABYSS_INVASION_OBJECTIVE","Defeat all monster waves and the final boss."),NS_UITEXTCOLOR::WHITE);
	CBasicLineBox* ib=new CBasicLineBox;ib->CreateSub(this,"BASIC_LINE_BOX_WHITE",UI_FLAG_XSIZE|UI_FLAG_YSIZE);ib->CreateBaseBoxWhiteBlankBody("ABYSS_INVASION_PAGE_IMAGE_BOX");RegisterControl(ib);
	CUIControl* image=new CUIControl;image->CreateSub(this,"ABYSS_INVASION_PAGE_EVENT_IMAGE",UI_FLAG_XSIZE|UI_FLAG_YSIZE);RegisterControl(image);
	CBasicLineBox* db=new CBasicLineBox;db->CreateSub(this,"BASIC_LINE_BOX_QUEST_LIST",UI_FLAG_XSIZE|UI_FLAG_YSIZE);db->CreateBaseBoxQuestList("ABYSS_INVASION_PAGE_DETAIL_BOX");RegisterControl(db);
	CBasicTextBox* dt=CreateText("ABYSS_INVASION_PAGE_DETAIL_TITLE",f,TEXT_ALIGN_LEFT);dt->AddText(AT("ABYSS_INVASION_DETAIL_TITLE","Event Details"),NS_UITEXTCOLOR::ORANGE);
	CBasicTextBox* d1=CreateText("ABYSS_INVASION_PAGE_DETAIL_1",f,TEXT_ALIGN_LEFT);d1->AddText(AT("ABYSS_INVASION_DETAIL_1","Monsters appear in three timed waves."),NS_UITEXTCOLOR::WHITE);
	CBasicTextBox* d2=CreateText("ABYSS_INVASION_PAGE_DETAIL_2",f,TEXT_ALIGN_LEFT);d2->AddText(AT("ABYSS_INVASION_DETAIL_2","PvE only; party and solo entry are supported."),NS_UITEXTCOLOR::WHITE);
	CBasicTextBox* d3=CreateText("ABYSS_INVASION_PAGE_DETAIL_3",f,TEXT_ALIGN_LEFT);d3->AddText(AT("ABYSS_INVASION_DETAIL_3","Clear the last wave before the time expires."),NS_UITEXTCOLOR::WHITE);
	m_pEnter=new CBasicTextButton;m_pEnter->CreateSub(this,"BASIC_TEXT_BUTTON22",UI_FLAG_XSIZE,ABYSS_BUTTON_ENTER);m_pEnter->CreateBaseButton("ABYSS_INVASION_PAGE_ENTER_BUTTON",CBasicTextButton::SIZE22,CBasicButton::CLICK_FLIP,AT("ABYSS_INVASION_ENTER_BUTTON","Enter"));RegisterControl(m_pEnter);
	m_pRejoin=new CBasicTextButton;m_pRejoin->CreateSub(this,"BASIC_TEXT_BUTTON22",UI_FLAG_XSIZE,ABYSS_BUTTON_REJOIN);m_pRejoin->CreateBaseButton("ABYSS_INVASION_PAGE_REJOIN_BUTTON",CBasicTextButton::SIZE22,CBasicButton::CLICK_FLIP,AT("ABYSS_INVASION_REJOIN_BUTTON","Rejoin"));RegisterControl(m_pRejoin);
}
void CAbyssInvasionPage::TranslateUIMessage(UIGUID id,DWORD m){CUIGroup::TranslateUIMessage(id,m);if(!RANPARAM::bFeatureDungeon||!RANPARAM::bFeatureAbyssInvasion)return;if(!CHECK_MOUSEIN_LBUPLIKE(m))return;if(id==ABYSS_BUTTON_ENTER)GLAbyssInvasionClient::GetInstance().RequestEnter();else if(id==ABYSS_BUTTON_REJOIN)GLAbyssInvasionClient::GetInstance().RequestRejoin();}
void CAbyssInvasionPage::Update(int x,int y,BYTE l,BYTE m,BYTE r,int s,float e,BOOL f){CUIGroup::Update(x,y,l,m,r,s,e,f);m_fUpdate+=e;if(m_fUpdate>=0.5f){UpdateInfo();m_fUpdate=0;}}
void CAbyssInvasionPage::UpdateInfo()
{
	GLAbyssInvasionClient& a=GLAbyssInvasionClient::GetInstance();CString t;
	if(m_pState){m_pState->ClearText();m_pState->AddText(AT(a.m_bRoomActive?"ABYSS_INVASION_STATE_BATTLE":"ABYSS_INVASION_STATE_OPEN",a.m_bRoomActive?"In Progress":"Open"),NS_UITEXTCOLOR::WHITE);}
	if(a.m_bResetUnlimited)
		t.Format(AT("ABYSS_INVASION_DAILY_STATUS_UNLIMITED","Entries: %d/%d  Reset cards: unlimited"),a.m_byEntryRemain,a.m_byEntryLimit);
	else
		t.Format(AT("ABYSS_INVASION_DAILY_STATUS","Entries: %d/%d  Reset: %d/%d"),a.m_byEntryRemain,a.m_byEntryLimit,a.m_byResetRemain,a.m_byResetLimit);
	m_pDaily->ClearText();m_pDaily->AddText(t,NS_UITEXTCOLOR::WHITE);
	t.Format(AT("ABYSS_INVASION_TIME_REMAIN","Time remaining: %02d:%02d"),a.m_dwRemain/60,a.m_dwRemain%60);m_pRemain->ClearText();m_pRemain->AddText(t,NS_UITEXTCOLOR::YELLOW);
	t.Format(AT("ABYSS_INVASION_LEVEL_REQ","Required level: %d"),a.m_wLevelReq);m_pLevel->ClearText();m_pLevel->AddText(t,NS_UITEXTCOLOR::WHITE);
	m_pEnter->SetVisibleSingle(!a.m_bInRoom);m_pRejoin->SetVisibleSingle(a.m_bInRoom);
}
