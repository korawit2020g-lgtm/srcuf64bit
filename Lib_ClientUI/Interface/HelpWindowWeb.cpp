#include "StdAfx.h"
#include "HelpWindowWeb.h"

#include "./UIWindowBody.h"
#include "SubPath.h"
#include "RanParam.h"
#include "InnerInterface.h"

#include "CommonWeb.h"
#include "BasicTextButton.h"
#include "BasicTextBox.h"
#include "AutoBotWindow/BotVisuals.h"
#include "../../Lib_Engine/Common/IniLoader.h"
#include "../../Lib_Engine/Common/ServiceWebPolicy.h"
#include "../../Lib_Engine/DxCommon/DxFontMan.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

//--------------------------------------------------------------------
// HelpWindowWeb
//--------------------------------------------------------------------
VOID CHelpWindowWeb::CreateWeb()
{
	char path[MAX_PATH]={0};
	DWORD length=GetModuleFileNameA(NULL,path,MAX_PATH);
	if ( length && length<MAX_PATH )
	{
		char* slash=strrchr(path,'\\');
		if ( slash )
		{
			slash[1]=0;
			if ( SUCCEEDED(StringCchCatA(path,MAX_PATH,"param.ini")) )
			{
				CIniLoader config;
				config.SetUseErrorMsgBox(FALSE);
				if ( config.open(path,true) )
				{
					config.getflag("CLIENT_LINK_TOPUP","URL",0,1,m_pages[0]);
				}
			}
		}
	}
	const char* labels[3]={"\xE0\xB5\xD4\xC1\xE0\xA7\xD4\xB9","\xA4\xD0\xE1\xB9\xB9\xA1\xD4\xA8\xA1\xC3\xC3\xC1","\xE2\xCB\xC5\xB4\xE3\xCB\xC1\xE8"};
	for ( int i=0; i<3; ++i )
	{
		if ( i==1 ) continue; // Web ranking link/tab has been removed.
		CBasicTextButton* button=new CBotAuraTextButton;
		button->CreateSub(this,"BASIC_TEXT_BUTTON191",UI_FLAG_XSIZE,ET_CONTROL_NEXT+i);
		button->CreateBaseButton("AUTOBOT_WINDOW_BUTTON_SKILL_TOGGLE",CBasicTextButton::SIZE19_RECT,
			i<2?CBasicButton::RADIO_FLIP:CBasicButton::CLICK_FLIP,labels[i]);
		const UIRECT old=button->GetLocalPos(), rect(14+i*126,28,118,22);
		button->AlignSubControl(old,rect);
		button->SetLocalPos(rect);
		button->SetFlip(i==0);
		RegisterControl(button);
	}
	if ( !CCommonWeb::Get()->GetCreate(CCommonWeb::HELP_ID) )
	{
		CBasicTextBox* note=new CBasicTextBox;
		note->CreateSub(this,"AUTOBOT_WINDOW_SKILL_TEXT");
		note->SetLocalPos(UIRECT(20,65,380,50));
		note->SetFont(DxFontMan::GetInstance().LoadDxFont(_DEFAULT_FONT,9,_DEFAULT_FONT_SHADOW_FLAG));
		note->SetText("\xE0\xBB\xD4\xB4\xCB\xB9\xE9\xD2\xBA\xC3\xD4\xA1\xD2\xC3\xE3\xB9\xE0\xA1\xC1\xE4\xC1\xE8\xE4\xB4\xE9 \xA1\xC3\xD8\xB3\xD2\xE0\xBB\xD4\xB4\xC3\xD0\xBA\xBA Web GUI \xA1\xE8\xCD\xB9");
		RegisterControl(note);
	}
}

void CHelpWindowWeb::OpenPage( int page, const char* url )
{
	if ( page!=0 ) return; // Ignore old calls to the removed ranking page.
	CString target=url ? url : m_pages[page];
	target.TrimLeft(); target.TrimRight();
	if ( !url && !ServiceWebPolicy::Allowed(target.GetString()) )
		target=ServiceWebPolicy::DefaultTopupUrl();
	if ( !ServiceWebPolicy::Allowed(target.GetString()) )
	{
		CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::RED,"URL \xBA\xC3\xD4\xA1\xD2\xC3\xE4\xC1\xE8\xCD\xC2\xD9\xE8\xE3\xB9\xC3\xD2\xC2\xA1\xD2\xC3\xB7\xD5\xE8\xCD\xB9\xD8\xAD\xD2\xB5");
		return;
	}
	m_pages[page]=target;
	if ( !CCommonWeb::Get()->GetCreate(CCommonWeb::HELP_ID) )
	{
		CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::RED,"\xE4\xC1\xE8\xCA\xD2\xC1\xD2\xC3\xB6\xCA\xC3\xE9\xD2\xA7\xCB\xB9\xE9\xD2\xB5\xE8\xD2\xA7\xE0\xC7\xE7\xBA\xE3\xB9\xE0\xA1\xC1\xE4\xB4\xE9");
		m_bLoaded=FALSE;
		return;
	}
	if ( !m_bLoaded || page!=m_nPage || url )
	{
		CCommonWeb::Get()->Navigate(CCommonWeb::HELP_ID,target.GetString(),FALSE);
		m_bLoaded=TRUE;
	}
	m_nPage=page;
	for ( int i=0; i<2; ++i )
	{
		CBasicTextButton* button=static_cast<CBasicTextButton*>(FindControl(ET_CONTROL_NEXT+i));
		if ( button ) button->SetFlip(i==page);
	}
}

VOID CHelpWindowWeb::AlignWeb()
{
	if( CCommonWeb::Get()->GetVisible( CCommonWeb::HELP_ID ) )
	{
		const UIRECT& rcBody = GetBody()->GetGlobalPos();
		CCommonWeb::Get()->Move( CCommonWeb::HELP_ID,
								 (INT)rcBody.left + ALIGN_LEFT,
								 (INT)rcBody.top + 34,
                                 (INT)rcBody.sizeX - ALIGN_RIGHT,
								 (INT)rcBody.sizeY - 36 );
	}
	else
	{
		CCommonWeb::Get()->Move( CCommonWeb::HELP_ID, 0, 0, 0, 0, FALSE, FALSE );
	}
}

VOID CHelpWindowWeb::SetVisibleSingle( BOOL bVisible )
{
	CUIWindowEx::SetVisibleSingle( bVisible );

	CCommonWeb::Get()->SetVisible( CCommonWeb::HELP_ID, bVisible );

	AlignWeb();
}

VOID CHelpWindowWeb::Update( INT x, INT y, BYTE LB, BYTE MB, BYTE RB, INT nScroll, FLOAT fElapsedTime, BOOL bFirstControl )
{
	CUIWindowEx::Update( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );

	AlignWeb();
}

void CHelpWindowWeb::TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg )
{
	CUIWindowEx::TranslateUIMessage ( ControlID, dwMsg );

	switch ( ControlID )
	{
	case ET_CONTROL_NEXT:
		if ( CHECK_MOUSEIN_LBUPLIKE(dwMsg) ) OpenPage(ControlID-ET_CONTROL_NEXT);
		break;
	case ET_CONTROL_NEXT+2:
		if ( CHECK_MOUSEIN_LBUPLIKE(dwMsg) ) CCommonWeb::Get()->Refresh(CCommonWeb::HELP_ID);
		break;
	case ET_CONTROL_TITLE:
	case ET_CONTROL_TITLE_F:
		{
			if ( (dwMsg & UIMSG_LB_DUP) && CHECK_MOUSE_IN ( dwMsg ) )
			{
				CInnerInterface::GetInstance().SetDefaultPosInterface( HELP_WINDOW );
			}
		}
		break;	
	}
}
