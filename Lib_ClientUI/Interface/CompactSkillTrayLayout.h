#pragma once

#include "SkillTrayTab.h"
#include "BasicSkillTray.h"
#include "BasicQuickSkillSlotEx.h"

// Fit the vertical tray to its real tab/collapse controls. Do not modify the
// encrypted GUI pack or the legacy-encoded tray sources for this layout fix.
inline void FitVerticalSkillTrayFooter( CSkillTrayTab* tabs )
{
	if ( !tabs ) return;
	CUIControl* tab=tabs->FindControl(CSkillTrayTab::BASIC_TEXT_BUTTON_F1);
	CUIControl* collapse=tabs->FindControl(CSkillTrayTab::QUICK_SKILL_TRAY_CLOSE_BUTTON);
	if ( !tab || !collapse ) return;
	const UIRECT window=tabs->GetLocalPos(), tabPos=tab->GetLocalPos();
	const UIRECT collapsePos=collapse->GetLocalPos();
	const float footerBottom=tabPos.top+tabPos.sizeY+1.0f;
	if ( window.sizeY <= window.sizeX || tabPos.sizeY <= 0 ||
		 collapsePos.sizeY <= 0 || collapsePos.top < footerBottom ) return;

	CBasicSkillTray* trays[MAX_TAB_INDEX];
	CUIControl* footers[MAX_TAB_INDEX];
	for ( int i=0; i<MAX_TAB_INDEX; ++i )
	{
		trays[i]=static_cast<CBasicSkillTray*>(tabs->FindControl(CSkillTrayTab::BASIC_QUICK_SKILL_TRAY_F1+i));
		if ( !trays[i] || !trays[i]->m_pSlotEx[QUICK_SKILL_SLOT_MAX-1] ) return;
		// The unnumbered footer is registered immediately after the ten slots.
		// UIControlContainer assigns FORCE_ID + registration index to NO_ID.
		footers[i]=trays[i]->FindControl(FORCE_ID+QUICK_SKILL_SLOT_MAX);
		if ( !footers[i] ) return;
		const UIRECT trayPos=trays[i]->GetLocalPos(), endPos=footers[i]->GetLocalPos();
		const UIRECT lastSlot=trays[i]->m_pSlotEx[QUICK_SKILL_SLOT_MAX-1]->GetLocalPos();
		const float slotsBottom=lastSlot.top+lastSlot.sizeY;
		// Reject other layouts/registration orders instead of resizing a tooltip.
		if ( endPos.top < slotsBottom-1.0f || endPos.top > slotsBottom+1.0f ||
			 endPos.sizeX != trayPos.sizeX || endPos.sizeY <= 0 ||
			 trayPos.top+endPos.top > tabPos.top ||
			 trayPos.top+endPos.top+endPos.sizeY < footerBottom ) return;
	}

	for ( int i=0; i<MAX_TAB_INDEX; ++i )
	{
		const UIRECT trayPos=trays[i]->GetLocalPos(), endPos=footers[i]->GetLocalPos();
		footers[i]->SetLocalPos(UIRECT(endPos.left,endPos.top,endPos.sizeX,
			footerBottom-trayPos.top-endPos.top));
		trays[i]->SetLocalPos(UIRECT(trayPos.left,trayPos.top,trayPos.sizeX,footerBottom-trayPos.top));
	}
	collapse->SetLocalPos(UIRECT(collapsePos.left,footerBottom,collapsePos.sizeX,collapsePos.sizeY));
	tabs->SetLocalPos(UIRECT(window.left,window.top,window.sizeX,footerBottom+collapsePos.sizeY));
	const UIRECT global=tabs->GetGlobalPos();
	tabs->SetGlobalPos(UIRECT(global.left,global.top,window.sizeX,footerBottom+collapsePos.sizeY));
}
