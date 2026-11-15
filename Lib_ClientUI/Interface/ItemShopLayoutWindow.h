#pragma once

#include "ItemShopWindow.h"
#include "ItemShopItemSlot.h"
#include "BasicTextButton.h"
#include "BasicTextBox.h"
#include "InnerInterface.h"
#include "UITextControl.h"
#include "../../Lib_Engine/DxCommon/DxFontMan.h"
#include "../../Lib_Engine/Common/IniLoader.h"
#include "../../Lib_Engine/Common/ServiceWebPolicy.h"
#include <shellapi.h>

// Layout adapter only: leave the legacy shop, cart, gift, pricing, currency,
// discount and server request handlers in CItemShopWindow unchanged.
// No replacement GUI pack or new payment workflow is required.
class CItemShopLayoutWindow : public CItemShopWindow
{
private:
	enum { ITEM_SHOP_TOPUP_BUTTON = ITEM_SHOP_CART_GIFT_BUTTON + 1 };
	bool m_bLayoutApplied;
	DWORD m_lastTopupClick;

	void OpenTopupBrowser()
	{
		const DWORD now=GetTickCount();
		if ( DWORD(now-m_lastTopupClick)<2000 ) return;
		m_lastTopupClick=now;
		CString url=ServiceWebPolicy::DefaultTopupUrl();
		char path[MAX_PATH]={0};
		const DWORD length=GetModuleFileNameA(NULL,path,MAX_PATH);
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
						config.getflag("CLIENT_LINK_TOPUP","URL",0,1,url);
				}
			}
		}
		url.TrimLeft(); url.TrimRight();
		// Old param.ini links must not override the new service domain.
		if ( !ServiceWebPolicy::Allowed(url.GetString()) )
			url=ServiceWebPolicy::DefaultTopupUrl();
		if ( !ServiceWebPolicy::Allowed(url.GetString()) )
		{
			CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::RED,
				"URL \xE0\xB5\xD4\xC1\xE0\xA7\xD4\xB9\xE4\xC1\xE8\xB6\xD9\xA1\xB5\xE9\xCD\xA7");
			return;
		}
		// Open the configured HTTPS page in Windows' default browser, not ActiveX.
		if ( INT_PTR(ShellExecuteA(NULL,"open",url.GetString(),NULL,NULL,SW_SHOWNORMAL))<=32 )
			CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::RED,
				"\xE4\xC1\xE8\xCA\xD2\xC1\xD2\xC3\xB6\xE0\xBB\xD4\xB4\xBA\xC3\xD2\xC7\xE0\xAB\xCD\xC3\xEC\xE4\xB4\xE9");
	}

	struct LayoutEntry
	{
		const char* keyword;
		float x, y, width, height;
	};

	static bool SameRect( const UIRECT& a, const UIRECT& b )
	{
		return fabs(a.left-b.left)<0.5f && fabs(a.top-b.top)<0.5f &&
			fabs(a.sizeX-b.sizeX)<0.5f && fabs(a.sizeY-b.sizeY)<0.5f;
	}

	// Legacy labels/frames have NO_ID. Resolve their loaded template rectangles
	// before moving anything; do not depend on FORCE_ID registration offsets or
	// debug-only control names. An ambiguous match leaves the old layout intact.
	CUIControl* FindLegacyControl( const char* keyword )
	{
		CUIControl reference;
		reference.Create(1,keyword);
		const UIRECT expected=reference.GetLocalPos();
		if ( expected.sizeX<=0 || expected.sizeY<=0 ) return NULL;
		CUIControl* match=NULL;
		const CUIControlContainer::UICONTROL_LIST& list=m_ControlContainer.GetControl();
		CUIControlContainer::UICONTROL_LIST_CITER it=list.begin();
		for ( ; it!=list.end(); ++it )
		{
			CUIControl* control=*it;
			if ( !control || control->GetWndID()<FORCE_ID ||
				 !SameRect(control->GetLocalPos(),expected) ) continue;
			if ( match ) return NULL;
			match=control;
		}
		return match;
	}

	static void Place( CUIControl* control, const UIRECT& rect )
	{
		if ( !control ) return;
		const UIRECT old=control->GetLocalPos();
		const WORD flags=control->GetAlignFlag();
		// Align a resized group as well as its skin/text children. Plain
		// SetLocalPos alone would leave the old border and hit-area geometry.
		control->SetAlignFlag(UI_FLAG_XSIZE | UI_FLAG_YSIZE);
		control->AlignSubControl(old,rect);
		control->SetLocalPos(rect);
		control->SetAlignFlag(flags);
	}

	void AddSectionTitle( const char* text, const UIRECT& rect )
	{
		CBasicTextBox* label=new CBasicTextBox;
		label->CreateSub(this,"ITEM_SHOP_GP_TEXT_RN");
		label->SetFont(DxFontMan::GetInstance().LoadDxFont(_DEFAULT_FONT,9,_DEFAULT_FONT_SHADOW_FLAG));
		label->SetTextAlign(TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y);
		label->SetText(text,NS_UITEXTCOLOR::WHITE);
		label->SetLocalPos(rect);
		RegisterControl(label);
	}

	bool ApplyShopLayout()
	{
		// Keep the existing native windows and controls. The two checkout
		// paths still have separate buttons and use their original handlers.
		static const LayoutEntry layout[] =
		{
			{ "ITEMSHOP_WINDOW_LINE_RN",                4, 21, 790, 573 },
			{ "ITEM_SHOP_ACCOUNT_LINE_LOWER_RN",       622, 67, 168, 445 },
			{ "ITEM_SHOP_ITEM_INFO_LINE_LOWER_RN",      8,555, 782,  39 },
			{ "ITEM_SHOP_CART_INFO_LINE_LOWER_RN",    460,514, 330,  39 },
			{ "ITEM_SHOP_SLOT_LINE_RN",                 8, 67, 610, 425 },
			{ "ITEM_SHOP_PAGE_LINE_RN",                 8,494, 610,  18 },
			{ "ITEM_SHOP_CART_LINE_RN",                 8,514, 448,  39 },
			{ "ITEM_SHOP_GP_TEXT_RN",                  16, 27, 290,  22 },
			{ "ITEM_SHOP_EP_TEXT_RN",                 330, 27, 270,  22 },
			{ "ITEM_SHOP_CART_TOTAL_PRICE_EPOINT_RN", 474,517, 306,  16 },
			{ "ITEM_SHOP_CART_TOTAL_PRICE_GPOINT_RN", 474,534, 306,  16 },
			{ "ITEM_SHOP_PAGE_NUM_TEXT_RN",           299,495,  27,  16 },
			{ "ITEM_SHOP_GP_BUTTON_TEXT_RN",          330, 49,  94,  15 },
			{ "ITEM_SHOP_EP_BUTTON_TEXT_RN",          448, 49, 104,  15 },
			{ "ITEM_SHOP_CONFIRM_BUTTON_TEXT_RN",      36,567, 155,  15 },
			{ "ITEM_SHOP_ITEM_CART_RESET_BACK",        14,520,  28,  27 },
			{ "ITEM_SHOP_MESHRENDER",                 476,122, 140, 290 }
		};
		const int count=sizeof(layout)/sizeof(layout[0]);
		CUIControl* controls[sizeof(layout)/sizeof(layout[0])];
		int i;
		for ( i=0; i<count; ++i )
		{
			controls[i]=FindLegacyControl(layout[i].keyword);
			if ( !controls[i] ) return false;
		}

		static const UIGUID required[] =
		{
			ITEM_SHOP_SELECTION_TEXTBOX, ITEM_SHOP_SELECTION_SCROLLBAR,
			ITEM_SHOP_PURCHASE_BUTTON, ITEM_SHOP_GIFT_BUTTON,
			ITEM_SHOP_PREV_BUTTON, ITEM_SHOP_NEXT_BUTTON, ITEM_SHOP_CONFIRM_BUTTON,
			ITEM_SHOP_BP_BUTTON, ITEM_SHOP_EP_BUTTON,
			ITEM_SHOP_ITEM_CART_RESET_BUTTON, ITEM_SHOP_CART_PURCHASE_BUTTON,
			ITEM_SHOP_CART_GIFT_BUTTON
		};
		for ( i=0; i<sizeof(required)/sizeof(required[0]); ++i )
			if ( !FindControl(required[i]) ) return false;
		for ( i=0; i<ITEM_SHOP_MAX_ITEM; ++i )
		{
			CUIControl* slot=FindControl(ITEM_SHOP_ITEM00+i);
			if ( !slot || slot->GetLocalPos().sizeX!=190 ||
				 slot->GetLocalPos().sizeY!=58 ) return false;
		}
		for ( i=0; i<ITEMSHOP_MAX_CART; ++i )
		{
			CUIControl* slot=FindControl(ITEM_SHOP_CART00+i);
			if ( !slot || slot->GetLocalPos().sizeX!=35 ||
				 slot->GetLocalPos().sizeY!=35 ) return false;
		}

		// CreateBaseWindowLightGray clears the parent resize flags; temporarily
		// restore them so the native title, close button and body grow together.
		const UIRECT old=GetLocalPos(), resized(old.left,old.top,798,598);
		const WORD flags=GetAlignFlag();
		SetAlignFlag(UI_FLAG_XSIZE | UI_FLAG_YSIZE);
		AlignSubControl(old,resized);
		SetLocalPos(resized);
		SetAlignFlag(flags);

		for ( i=0; i<count; ++i )
			Place(controls[i],UIRECT(layout[i].x,layout[i].y,layout[i].width,layout[i].height));
		for ( i=0; i<ITEM_SHOP_MAX_ITEM; ++i )
		{
			CItemShopItemSlot* slot=static_cast<CItemShopItemSlot*>(FindControl(ITEM_SHOP_ITEM00+i));
			Place(slot,UIRECT(13.0f+float(i/7)*303.0f,72.0f+float(i%7)*60.0f,298,56));
			slot->LayoutWideCard();
		}
		for ( i=0; i<ITEMSHOP_MAX_CART; ++i )
			Place(FindControl(ITEM_SHOP_CART00+i),UIRECT(50.0f+float(i)*40.0f,516,35,35));

		Place(FindControl(ITEM_SHOP_SELECTION_TEXTBOX),UIRECT(629,75,143,429));
		Place(FindControl(ITEM_SHOP_SELECTION_SCROLLBAR),UIRECT(776,74,10,430));
		Place(FindControl(ITEM_SHOP_BP_BUTTON),UIRECT(310,49,15,15));
		Place(FindControl(ITEM_SHOP_EP_BUTTON),UIRECT(428,49,15,15));
		Place(FindControl(ITEM_SHOP_CONFIRM_BUTTON),UIRECT(16,567,15,15));
		Place(FindControl(ITEM_SHOP_PREV_BUTTON),UIRECT(275,495,19,15));
		Place(FindControl(ITEM_SHOP_NEXT_BUTTON),UIRECT(331,495,19,15));
		Place(FindControl(ITEM_SHOP_ITEM_CART_RESET_BUTTON),UIRECT(14,520,28,27));

		CUIControl* buy=FindControl(ITEM_SHOP_PURCHASE_BUTTON);
		CUIControl* buyCart=FindControl(ITEM_SHOP_CART_PURCHASE_BUTTON);
		buy->SetVisibleSingle(FALSE);
		Place(FindControl(ITEM_SHOP_GIFT_BUTTON),UIRECT(402,565,108,18));
		Place(buyCart,UIRECT(198,554,196,40));
		Place(FindControl(ITEM_SHOP_CART_GIFT_BUTTON),UIRECT(658,565,124,18));
		buyCart->SetDiffuse(D3DCOLOR_XRGB(123,213,245));

		// Thai labels use the game's Windows-874 text encoding.
		AddSectionTitle("\xC3\xD2\xC2\xA1\xD2\xC3\xCA\xD4\xB9\xA4\xE9\xD2",UIRECT(16,46,142,17));
		AddSectionTitle("\xCB\xC1\xC7\xB4\xCA\xD4\xB9\xA4\xE9\xD2",UIRECT(629,46,140,17));
		CBasicTextButton* topup=new CBasicTextButton;
		topup->CreateSub(this,"BASIC_TEXT_BUTTON18",UI_FLAG_XSIZE,ITEM_SHOP_TOPUP_BUTTON);
		topup->CreateBaseButton("ITEM_SHOP_BUTTON_GIFT_RN",CBasicTextButton::SIZE18,
			CBasicButton::CLICK_FLIP,"\xE0\xB5\xD4\xC1\xE0\xA7\xD4\xB9");
		Place(topup,UIRECT(686,30,96,18));
		RegisterControl(topup);
		const UIRECT global=GetGlobalPos();
		SetGlobalPos(UIRECT(global.left,global.top,resized.sizeX,resized.sizeY));
		return true;
	}

public:
	CItemShopLayoutWindow() : m_bLayoutApplied(false), m_lastTopupClick(GetTickCount()-2000) {}

	void CreateSubControl()
	{
		CItemShopWindow::CreateSubControl();
		m_bLayoutApplied=ApplyShopLayout();
		if ( !m_bLayoutApplied )
			CDebugSet::ToLogFile("ItemShop layout: incompatible GUI controls; kept the original layout.");
	}

	virtual void TranslateUIMessage( UIGUID controlID, DWORD message )
	{
		if ( m_bLayoutApplied && controlID==ITEM_SHOP_TOPUP_BUTTON )
		{
			if ( CHECK_MOUSEIN_LBUPLIKE(message) )
			{
				OpenTopupBrowser();
			}
			return;
		}
		CItemShopWindow::TranslateUIMessage(controlID,message);
	}
};
