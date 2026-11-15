#include "StdAfx.h"
#include "./PVPEmperiumHolder.h"

#include "./BasicLineBox.h"
#include "./BasicTextBox.h"
#include "./GameTextControl.h"
#include "./UITextControl.h"

#include "./InnerInterface.h"

#include "../../Lib_Engine/DxCommon/DxClubMan.h"
#include "../../Lib_Engine/DxCommon/d3dfont.h"

#include "../../Lib_Client/G-Logic/GLPVPEmperiumClient.h"
#include "../../Lib_Client/G-Logic/GLGaeaClient.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CPVPEmperiumHolder::CPVPEmperiumHolder ()
: m_bCHECK_MOUSE_STATE(FALSE)
, m_bFirstGap(FALSE)
, m_nPosX(0)
, m_nPosY(0)
, m_fUpdateTime(0.0f)
, m_pTextStatus(NULL)
, m_pTextTimer(NULL)
, m_pGuildHolder(NULL)
{
}

CPVPEmperiumHolder::~CPVPEmperiumHolder ()
{
}

void CPVPEmperiumHolder::CreateSubControl ()
{
	CD3DFontPar* pFont = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG );

	CUIControl* pControl = new CUIControl;
	pControl->CreateSub ( this, "PVP_EMPERIUM_HOLDER_BACKGROUND", UI_FLAG_DEFAULT );
	RegisterControl ( pControl );

	pControl = new CUIControl;
	pControl->CreateSub ( this, "PVP_EMPERIUM_HOLDER_CRYSTAL", UI_FLAG_DEFAULT );
	RegisterControl ( pControl );

	m_pTextStatus = new CBasicTextBox;
	m_pTextStatus->CreateSub ( this, "PVP_EMPERIUM_HOLDER_STATUS_TEXT" );
	m_pTextStatus->SetFont ( pFont );
	m_pTextStatus->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	m_pTextStatus->AddText( ID2GAMEINTEXT("EMPERIUM_STATUS_BATTLE"), NS_UITEXTCOLOR::ORANGE );
	RegisterControl ( m_pTextStatus );

	m_pTextWinner = new CBasicTextBox;
	m_pTextWinner->CreateSub ( this, "PVP_EMPERIUM_HOLDER_WINNER_TEXT" );
	m_pTextWinner->SetFont ( pFont );
	m_pTextWinner->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	RegisterControl ( m_pTextWinner );

	m_pTextTimer = new CBasicTextBox;
	m_pTextTimer->CreateSub ( this, "PVP_EMPERIUM_HOLDER_TIME_TEXT" );
	m_pTextTimer->SetFont ( pFont );
	m_pTextTimer->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	m_pTextTimer->AddText( "FF:FF", NS_UITEXTCOLOR::WHITE );
	RegisterControl ( m_pTextTimer );

	m_pGuildHolder = new CUIControl;
	m_pGuildHolder->CreateSub ( this, "PVP_EMPERIUM_HOLDER_GUILD_IMAGE", UI_FLAG_XSIZE | UI_FLAG_YSIZE, EMPERIUM_GUILD_HOLDER );
	m_pGuildHolder->SetUseRender(TRUE);
	m_pGuildHolder->SetVisibleSingle( TRUE );
	RegisterControl ( m_pGuildHolder );
}

void CPVPEmperiumHolder::CheckMouseState ()
{
	const DWORD dwMsg = GetMessageEx ();
	if ( CHECK_MOUSE_IN ( dwMsg ) )
	{
		if( UIMSG_LB_DUP & dwMsg )
		{
			AddMessageEx( UIMSG_PVPEMPERIUM_HOLDER_LBDUP );
			SetDiffuse ( D3DCOLOR_ARGB ( 0xFF, 0xFF, 0xFF, 0xFF ) );
			return ;
		}

		if ( dwMsg & UIMSG_LB_DOWN )
		{
			SetExclusiveControl();	

			if ( !m_bFirstGap )
			{
				UIRECT rcPos = GetGlobalPos ();
				m_vGap.x = m_nPosX - rcPos.left;
				m_vGap.y = m_nPosY - rcPos.top;
				m_bFirstGap = TRUE;

				SetDiffuse ( D3DCOLOR_ARGB ( 0xB4, 0xFF, 0xFF, 0xFF ) );
			}
		}
		else if ( CHECK_LB_UP_LIKE ( dwMsg ) )
		{
			ResetExclusiveControl();
			m_bFirstGap = FALSE;				

			SetDiffuse ( D3DCOLOR_ARGB ( 0xFF, 0xFF, 0xFF, 0xFF ) );
		}
	}
	else if ( CHECK_LB_UP_LIKE ( dwMsg ) )		
	{								
		ResetExclusiveControl();
		m_bFirstGap = FALSE;					

		SetDiffuse ( D3DCOLOR_ARGB ( 0xFF, 0xFF, 0xFF, 0xFF ) );
	}
}

void CPVPEmperiumHolder::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{	
	m_bCHECK_MOUSE_STATE = false;
	m_nPosX = x;
	m_nPosY = y;

	CUIGroup::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );

	if ( IsExclusiveSelfControl() ){
		SetGlobalPos ( D3DXVECTOR2 ( x - m_vGap.x, y - m_vGap.y ) );
	}

	m_fUpdateTime += fElapsedTime;
	if ( m_fUpdateTime >= 0.5f ){
		m_fUpdateTime = 0.0f;

		UpdateInfo();
	}
}

void CPVPEmperiumHolder::TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg )
{
	if ( !m_bCHECK_MOUSE_STATE )
	{
		CheckMouseState ();
		m_bCHECK_MOUSE_STATE = true;
	}

	switch( ControlID )
	{
	case EMPERIUM_GUILD_HOLDER:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				CInnerInterface::GetInstance().SHOW_COMMON_LINEINFO( GLPVPEmperiumClient::GetInstance().m_strEmperiumGuiIDName.c_str(), NS_UITEXTCOLOR::WHITE  );		
			}
		}
		break;
	}
}

void CPVPEmperiumHolder::UpdateInfo()
{
	EMPERIUM_STATE emstate = GLPVPEmperiumClient::GetInstance().m_emState;
	float fbattle_remain_time = GLPVPEmperiumClient::GetInstance().m_fRemain;

	if ( m_pTextStatus )
		m_pTextStatus->ClearText();

	if ( m_pTextTimer )
		m_pTextTimer->ClearText();

	if ( m_pTextWinner )
		m_pTextWinner->ClearText();

	if ( m_pTextStatus )
	{
		if ( emstate == EMPERIUM_STATE_BATTLE )
			m_pTextStatus->AddText( ID2GAMEINTEXT("EMPERIUM_STATUS_BATTLE" ), NS_UITEXTCOLOR::ORANGE );
		else
			m_pTextStatus->AddText( ID2GAMEINTEXT("EMPERIUM_STATUS_COMPLETE" ), NS_UITEXTCOLOR::ORANGE );
	}

	if ( m_pTextWinner )
	{
		if ( emstate == EMPERIUM_STATE_BATTLE )
		{
			m_pTextWinner->SetVisibleSingle(FALSE);
		}
		else
		{
			if ( GLPVPEmperiumClient::GetInstance().m_dwGuiIDLastWinner != CLUB_NULL )
			{
				CBasicTextBox::STEXTMULTIWORDVEC vectext;
				CString strHolder;
				strHolder.Format("  %s", GLPVPEmperiumClient::GetInstance().m_strGuiIDNameLastWinner.c_str());

				CBasicTextBox::STEXTMULTIWORD wordholder;
				wordholder.strWord = ID2GAMEINTEXT("EMPERIUM_STATUS_WINNER");
				wordholder.dwColor = NS_UITEXTCOLOR::ORANGE;
				vectext.push_back( wordholder );

				CBasicTextBox::STEXTMULTIWORD wordholdername;
				wordholdername.strWord = strHolder.GetString();
				wordholdername.dwColor = NS_UITEXTCOLOR::WHITE;
				vectext.push_back( wordholdername );

				m_pTextWinner->AddMultiTextNoSplit( vectext );
			}
			else
			{
				m_pTextWinner->AddText( ID2GAMEINTEXT("EMPERIUM_STATUS_NO_WINNER" ), NS_UITEXTCOLOR::ORANGE );
			}
			m_pTextWinner->SetVisibleSingle(TRUE);
		}

	}

	if ( emstate == EMPERIUM_STATE_BATTLE )
	{
		if ( m_pTextTimer )
		{
			if ( fbattle_remain_time > 0.0f )
			{
				DWORD dwTextColor = NS_UITEXTCOLOR::ORANGE;
				if ( fbattle_remain_time < 300.0f ){
					dwTextColor = NS_UITEXTCOLOR::RED;
				}
				CString strCombine;
				strCombine.Format ( "%02d:%02d", (DWORD)fbattle_remain_time/60, (DWORD)fbattle_remain_time%60 );
				m_pTextTimer->AddText( strCombine.GetString(), dwTextColor );
			}
		}
	}
}

HRESULT CPVPEmperiumHolder::Render ( LPDIRECT3DDEVICEQ pd3dDevice )
{
	GASSERT( pd3dDevice );

	if ( !IsVisible () )											return S_OK;
	HRESULT hr = S_OK;

	m_pGuildHolder->SetVisibleSingle ( FALSE );
	{
		hr = CUIGroup::Render ( pd3dDevice );
		if( FAILED ( hr ) ) return hr;
	}

	int nID = static_cast<int>( GLPVPEmperiumClient::GetInstance().m_dwEmperiumGuiID );
	int nServer = static_cast<int>(GLGaeaClient::GetInstance().GetCharacter()->m_dwServerID);
	DWORD dwVer = GLPVPEmperiumClient::GetInstance().m_dwEmperiumGuiIDMarkVer;

	const DxClubMan::DXDATA& sMarkData = DxClubMan::GetInstance().GetClubData ( pd3dDevice, nServer, nID, dwVer );

	m_pGuildHolder->SetTexturePos ( 0, sMarkData.vTex_1_LU );
	m_pGuildHolder->SetTexturePos ( 1, sMarkData.vTex_2_RU );
	m_pGuildHolder->SetTexturePos ( 3, sMarkData.vTex_3_LD );
	m_pGuildHolder->SetTexturePos ( 2, sMarkData.vTex_4_RD );

	m_pGuildHolder->SetVisibleSingle ( TRUE );

	//	만들어야함
	m_pGuildHolder->SetTexture ( sMarkData.pddsTexture );
	{
		hr = m_pGuildHolder->Render ( pd3dDevice );
		if( FAILED ( hr ) ) return hr;
	}

	return S_OK;
}