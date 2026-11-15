#pragma once
#include "AutoBotWindow.h"
#include "BotVisuals.h"
#include "../../../Lib_Client/G-Logic/GLGaeaClient.h"
#include "../../../Lib_Client/G-Logic/GLCharacter.h"

// Render inside the native bottom UI list, AFTER CUIMan sets/restores its
// blend/depth states. This overlay has no input/update/hit-test ownership.
class CBotRadarControl : public CUIControl
{
	CAutoBotWindow* m_window;
public:
	CBotRadarControl( CAutoBotWindow* window ) : m_window(window) {}
	virtual HRESULT Render( LPDIRECT3DDEVICEQ device )
	{
		GLCharacter* character=GLGaeaClient::GetInstance().GetCharacter();
		if ( !IsVisible() || !character || !m_window || !m_window->ShowRadar() ) return S_OK;
		const BOOL running=character->IsBotAutomationActive() && character->GetBotSystem().m_Skill.m_bActive && !character->IsAutoQuestSkillOwned();
		if ( running || m_window->IsVisible() )
			BotVisuals::Radar(device,running ? character->GetBotAreaCenter() : character->GetPosition(),
				running ? character->GetBotSystem().m_Skill.m_nRange : m_window->GetRadarRange());
		return S_OK;
	}
};
