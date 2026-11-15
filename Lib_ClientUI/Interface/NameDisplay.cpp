#include "StdAfx.h"
#include "NameDisplay.h"
#include "BasicLineBoxEx.h"
#include "./BasicTextBox.h"
#include "../Lib_Engine/DxCommon/DxFontMan.h"
#include "UITextControl.h"
#include "InnerInterface.h"
#include "DxClubMan.h"
#include "GLGaeaClient.h"
#include "RANPARAM.h"
#include <math.h>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CNameDisplay::CNameDisplay ()
	: m_bUsedMemPool( false )
	, m_bDISP( true )
	, m_pNameLineBox(NULL)
	, m_pNameLineBoxCD(NULL)
	, m_bClub( false )
	, m_bIsGM( false )
{
	memset( m_pSchoolMark, 0, sizeof ( CUIControl* ) * nSCHOOLMARK );
	memset( m_pPartyMark, 0, sizeof ( CUIControl* ) * nPARTYMARK );
	memset( m_pMMRBadge, 0, sizeof ( CUIControl* ) * nMMRBadge );

	/*pvp capture the flag, Juver, 2018/01/30 */
	memset( m_pCaptureTheFlagTeamMark, 0, sizeof ( CUIControl* ) * CAPTURE_THE_FLAG_TEAM_SIZE );
}

CNameDisplay::~CNameDisplay ()
{
}

void CNameDisplay::INITIALIZE()
{
	m_bDISP = true;
	m_bClub = false;

	m_pNameBox->ClearText();
	m_pNameBox->SetLocalPos( m_rcNameBox );

	for ( int i = 0; i < nSCHOOLMARK; ++i )
	{
		m_pSchoolMark[i]->SetVisibleSingle( FALSE );
		m_pSchoolMark[i]->SetLocalPos( m_rcSchoolMark[i] );
	}

	for ( int i = 0; i < nPARTYMARK; ++i )
	{
		m_pPartyMark[i]->SetVisibleSingle( FALSE );
		m_pPartyMark[i]->SetLocalPos( m_rcPartyMark[i] );
	}

	for ( int i = 0; i < nMMRBadge; ++i )
	{
		m_pMMRBadge[i]->SetVisibleSingle( FALSE );
		m_pMMRBadge[i]->SetLocalPos( m_rcMMRBadge[i] );
	}

	m_pClubMark->SetVisibleSingle( FALSE );

	m_pNameLineBox->SetVisibleSingle( TRUE );
	m_pNameLineBoxCD->SetVisibleSingle( FALSE );

	/*pvp capture the flag, Juver, 2018/01/30 */
	for ( int i = 0; i < CAPTURE_THE_FLAG_TEAM_SIZE; ++i )
	{
		m_pCaptureTheFlagTeamMark[i]->SetVisibleSingle( FALSE );
		m_pCaptureTheFlagTeamMark[i]->SetLocalPos( m_rcCaptureTheFlagTeamMark[i] );
	}
}

void CNameDisplay::CreateSubControl ()
{
	CD3DFontPar* pFont8 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG );

	CBasicLineBoxEx* pLineBox = new CBasicLineBoxEx;
	pLineBox->CreateSub ( this, "BASIC_LINE_BOX_EX_NAME", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pLineBox->CreateBaseBoxName ( "BASIC_NAME_LINE_BOX" );
	RegisterControl ( pLineBox );
	m_pNameLineBox = pLineBox;

	CBasicLineBoxEx* pLineBoxCD = new CBasicLineBoxEx;
	pLineBoxCD->CreateSub ( this, "BASIC_LINE_BOX_EX_NAME", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	//disable box in HP Name Crow
	pLineBoxCD->CreateBaseBoxNameCD ( "BASIC_NAME_LINE_BOX_CD" );
	pLineBoxCD->SetVisibleSingle( FALSE );
	RegisterControl ( pLineBoxCD );
	m_pNameLineBoxCD = pLineBoxCD;

	CBasicTextBox* pNameBox = new CBasicTextBox;
	pNameBox->CreateSub ( this, "NAME_DISPLAY_NAMEBOX", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
    pNameBox->SetFont ( pFont8 );
	pNameBox->SetPartInterval ( 1.0f );
	pNameBox->SetLineInterval ( 0.0f );
	RegisterControl ( pNameBox );
	m_pNameBox = pNameBox;

	m_rcNameBox = m_pNameBox->GetLocalPos(); // MEMO : �⺻ ���������� ����

	{
		CString strSchoolMark[] = 
		{
			"NAME_DISPLAY_SCHOOL1",
			"NAME_DISPLAY_SCHOOL2",
			"NAME_DISPLAY_SCHOOL3",
			"NAME_DISPLAY_GM" /*GM Logo*/
		};

		for ( int i = 0; i < nSCHOOLMARK; ++i )
		{
			m_pSchoolMark[i] = CreateControl ( strSchoolMark[i].GetString(), UI_FLAG_LEFT );
			if ( i == 3 )
			{
				// Keep the GM mark usable even when the GUI template is missing.
				m_pSchoolMark[i]->SetTextureName( "gmlogo.png" );
				m_pSchoolMark[i]->SetTexturePos( UIRECT(182.0f / 512.0f, 474.0f / 512.0f,
					16.0f / 512.0f, 11.0f / 512.0f) );
				m_pSchoolMark[i]->SetLocalPos( UIRECT(2.0f, 2.0f, 16.0f, 11.0f) );
				m_pSchoolMark[i]->SetUseRender( TRUE );
			}
			m_pSchoolMark[i]->SetVisibleSingle ( FALSE );

			m_rcSchoolMark[i] = m_pSchoolMark[i]->GetLocalPos();
		}
	}

	{
		CString strPartyMark[] = 
		{
			"NAME_DISPLAY_PARTY_MEMBER",
			"NAME_DISPLAY_PARTY_MASTER",
			"NAME_DISPLAY_PARTY_MEMBER_TARGET",
			"NAME_DISPLAY_PARTY_MASTER_TARGET",
			"NAME_DISPLAY_PARTY_MASTER_GENERAL"
		};

		for ( int i = 0; i < nPARTYMARK; ++i )
		{
			m_pPartyMark[i] = CreateControl ( strPartyMark[i].GetString(), UI_FLAG_RIGHT );
			m_pPartyMark[i]->SetVisibleSingle ( FALSE );

			m_rcPartyMark[i] = m_pPartyMark[i]->GetLocalPos();
		}
	}

	{
		CString strMMRBadge[] = 
		{
			"MMR_BADGE_DISPLAY_1",
			"MMR_BADGE_DISPLAY_2",
			"MMR_BADGE_DISPLAY_3",
			"MMR_BADGE_DISPLAY_4",
			"MMR_BADGE_DISPLAY_5",
			"MMR_BADGE_DISPLAY_6",
			"MMR_BADGE_DISPLAY_7",
			"MMR_BADGE_DISPLAY_8",
		};

		for ( int i = 0; i < nMMRBadge; ++i )
		{
			m_pMMRBadge[i] = CreateControl ( strMMRBadge[i].GetString(), UI_FLAG_RIGHT );
			m_pMMRBadge[i]->SetVisibleSingle ( FALSE );

			m_rcMMRBadge[i] = m_pMMRBadge[i]->GetLocalPos();
		}
	}

	m_pClubMark = CreateControl ( "NAME_DISPLAY_CLUB_MARK", UI_FLAG_DEFAULT );
	m_pClubMark->SetVisibleSingle ( FALSE );

	/*pvp capture the flag, Juver, 2018/01/30 */
	{
		CString strCaptureTheFlagMark[CAPTURE_THE_FLAG_TEAM_SIZE] = 
		{
			"CAPTURE_THE_FLAG_ICON_1",
			"CAPTURE_THE_FLAG_ICON_2",
		};

		for ( int i = 0; i < CAPTURE_THE_FLAG_TEAM_SIZE; ++i )
		{
			m_pCaptureTheFlagTeamMark[i] = CreateControl ( strCaptureTheFlagMark[i].GetString(), UI_FLAG_LEFT );
			m_pCaptureTheFlagTeamMark[i]->SetVisibleSingle ( FALSE );
			m_rcCaptureTheFlagTeamMark[i] = m_pCaptureTheFlagTeamMark[i]->GetLocalPos();
		}
	}
}

CUIControl*	CNameDisplay::CreateControl ( const char* szControl, WORD wAlignFlag )
{
	CUIControl* pControl = new CUIControl;
	pControl->CreateSub ( this, szControl, wAlignFlag );
	RegisterControl ( pControl );
	return pControl;
}

/*pvp capture the flag, Juver, 2018/01/30 */
void CNameDisplay::SetName ( const CString& strName, const CString& strBadge, const D3DCOLOR& dwColor, WORD wSchoolMark, DISP_PARTY emnPartyMark,
							WORD wCaptureTheFlagTeam, bool bGM/*GM Logo*/)
{
	m_bIsGM = bGM;
	if ( bGM )
	{
		// Visibility and positioning must use the same mark, not the school mark.
		const bool bHideGM = RANPARAM::bFeatureHideGMInfo && m_sDISP_INFO.m_bHideGMInfo;
		wSchoolMark = bHideGM ? NODATA : 3;
	}

	if ( wSchoolMark == NODATA && emnPartyMark == NODATA )
	{
		m_pNameBox->SetTextAlign ( TEXT_ALIGN_CENTER_X );
	}

	const float fGapMarkName		= 20.0f;
	const float fGapMarkNameOrig	= 2.0f;
	const float fGapMarkNameBadge	= 3.0f;

	float fSchoolMarkEdit = 0;
	fSchoolMarkEdit = m_pSchoolMark[0]->GetLocalPos ().sizeX + fGapMarkNameOrig;
	/*hide gm info, Juver, 2017/11/26 */
	if( RANPARAM::bFeatureHideGMInfo && m_sDISP_INFO.m_bHideGMInfo )
	{
		//wSchoolMark = NODATA;
		//m_bClub = FALSE;
		//m_pClubMark->SetVisibleSingle ( FALSE );
	}
	const float fSchoolMark =  fSchoolMarkEdit;
	const float fMMRBadge = m_pMMRBadge[0]->GetLocalPos ().sizeX + fGapMarkName;
	const float fPartyMark = m_pPartyMark[0]->GetLocalPos ().sizeX;

	/*pvp capture the flag, Juver, 2018/01/31 */
	const float fCaptureTheFlagMark = m_pCaptureTheFlagTeamMark[0]->GetLocalPos ().sizeX + fGapMarkName;

	/*activity system, Juver, 2017/11/05 */
	if ( RANPARAM::bFeatureActivity && strBadge.GetLength() )
	{
		CBasicTextBox::STEXTMULTIWORDVEC vectext;
		CString strTitle;
		strTitle.Format( "<%s>", strBadge.GetString() );
		/*GM Logo*/
		DWORD dwTitleColor;
		//NS_UITEXTCOLOR::DODGERBLUE;

		if (bGM) 
			dwTitleColor = NS_UITEXTCOLOR::DODGERBLUE;
		else
			dwTitleColor = NS_UITEXTCOLOR::GREENYELLOW;

		CBasicTextBox::STEXTMULTIWORD word_title;
		word_title.strWord = strTitle.GetString();
		word_title.dwColor = NS_UITEXTCOLOR::DODGERBLUE;
		vectext.push_back( word_title );

		CBasicTextBox::STEXTMULTIWORD word_name;
		word_name.strWord = strName.GetString();
		word_name.dwColor = dwColor;
		vectext.push_back( word_name );

		// Bot card functionality - UF bot card #2025
		if ( m_sDISP_INFO.m_bNameAFK || IsCharacterUsingBot() )
		{
			CBasicTextBox::STEXTMULTIWORD word_bot;
			word_bot.strWord = m_sDISP_INFO.m_bNameAFK ? " (AFK)" : " (AUTO)";
			word_bot.dwColor = m_sDISP_INFO.m_bNameAFK ? NS_UITEXTCOLOR::GREEN : NS_UITEXTCOLOR::VIOLET;
			vectext.push_back( word_bot );
		}

		m_pNameBox->AddMultiTextNoSplit( vectext );
	}
	else
{
	/* 21-12-66 Color Name Card Expiration - by PKW */
	D3DCOLOR dwNameColor = dwColor;

	if ( !m_sDISP_INFO.m_bMerchant && !m_sDISP_INFO.m_bHideGMInfo && !(m_sDISP_INFO.m_dwTYPE & TYPE_TARGET) )
	{
		switch ( m_sDISP_INFO.m_wColorName )
		{
		case 1: dwNameColor = NS_UITEXTCOLOR::wColorName1; break;
		case 2: dwNameColor = NS_UITEXTCOLOR::wColorName2; break;
		case 3: dwNameColor = NS_UITEXTCOLOR::wColorName3; break;
		case 4: dwNameColor = NS_UITEXTCOLOR::wColorName4; break;
		case 5: dwNameColor = NS_UITEXTCOLOR::wColorName5; break;
		case 6: dwNameColor = NS_UITEXTCOLOR::wColorName6; break;
		}
	}

	// Bot card functionality - UF bot card #2025
	if ( m_sDISP_INFO.m_bNameAFK || IsCharacterUsingBot() )
	{
		CBasicTextBox::STEXTMULTIWORDVEC vectext;

		CBasicTextBox::STEXTMULTIWORD word_name;
		word_name.strWord = strName.GetString();
		word_name.dwColor = dwNameColor;
		vectext.push_back( word_name );

		CBasicTextBox::STEXTMULTIWORD word_bot;
		word_bot.strWord = m_sDISP_INFO.m_bNameAFK ? " (AFK)" : " (AUTO)";
		word_bot.dwColor = m_sDISP_INFO.m_bNameAFK ? NS_UITEXTCOLOR::GREEN : NS_UITEXTCOLOR::VIOLET;
		vectext.push_back( word_bot );

		m_pNameBox->AddMultiTextNoSplit( vectext );
	}
	else
	{
		m_pNameBox->AddTextNoSplit( strName, dwNameColor );
	}
	/* 21-12-66 Color Name Card Expiration - by PKW */
}

	const UIRECT& GetControlVec = m_pNameBox->GetLocalPos ();
	const float& fLineInterval = m_pNameBox->GetPartInterval ();

	long lLineSize = m_pNameBox->GetLongestLine ();

	if ( (NODATA != wSchoolMark) && (wSchoolMark < nSCHOOLMARK) )
	{
		m_pSchoolMark[wSchoolMark]->SetVisibleSingle ( TRUE );

		if ( m_bClub )
		{
			const UIRECT& rcClubMark = m_pClubMark->GetLocalPos();
			const UIRECT& rcMark = m_pSchoolMark[wSchoolMark]->GetLocalPos();
			m_pSchoolMark[wSchoolMark]->SetLocalPos ( D3DXVECTOR2(rcMark.left, rcMark.top + rcClubMark.sizeY + fLineInterval + 1.0f) );
		}

		lLineSize += long ( fSchoolMark );
		m_pNameBox->SetLocalPos ( D3DXVECTOR2( GetControlVec.left + fSchoolMark, GetControlVec.top ) );
		m_pNameBox->SetTextAlign ( TEXT_ALIGN_LEFT );

		/*pvp capture the flag, Juver, 2018/01/30 */
		if ( wCaptureTheFlagTeam < CAPTURE_THE_FLAG_TEAM_SIZE )
		{
			m_pCaptureTheFlagTeamMark[wCaptureTheFlagTeam]->SetVisibleSingle ( TRUE );
			const UIRECT& rcMark = m_pSchoolMark[wSchoolMark]->GetLocalPos();
			m_pCaptureTheFlagTeamMark[wCaptureTheFlagTeam]->SetLocalPos ( rcMark );
		}
	}
	else
	{
		/*pvp capture the flag, Juver, 2018/01/30 */
		if ( wCaptureTheFlagTeam < CAPTURE_THE_FLAG_TEAM_SIZE )
		{
			m_pCaptureTheFlagTeamMark[wCaptureTheFlagTeam]->SetVisibleSingle ( TRUE );

			if ( m_bClub )
			{
				const UIRECT& rcClubMark = m_pClubMark->GetLocalPos();
				const UIRECT& rcMark = m_pCaptureTheFlagTeamMark[wCaptureTheFlagTeam]->GetLocalPos();
				m_pCaptureTheFlagTeamMark[wCaptureTheFlagTeam]->SetLocalPos ( D3DXVECTOR2(rcMark.left, rcMark.top + rcClubMark.sizeY + fLineInterval + 1.0f) );
			}

			lLineSize += long ( fCaptureTheFlagMark );
			m_pNameBox->SetLocalPos ( D3DXVECTOR2( GetControlVec.left + fCaptureTheFlagMark, GetControlVec.top ) );
			m_pNameBox->SetTextAlign ( TEXT_ALIGN_LEFT );
		}
	}

	if ( PARTY_MASTER == emnPartyMark || PARTY_MASTER_TARGET == emnPartyMark || PARTY_MASTER_GENERAL == emnPartyMark )
	{
		m_pPartyMark[emnPartyMark]->SetVisibleSingle ( TRUE );

		if ( m_bClub )
		{
			const CBasicTextBox::STEXTPART& sPART1 = m_pNameBox->GetTextPart ( 0 );
			const CBasicTextBox::STEXTPART& sPART2 = m_pNameBox->GetTextPart ( 1 );

			long Line1Size = sPART1.dequeLine[0].strSize.cx;
			long Line2Size = long(sPART2.dequeLine[0].strSize.cx + fPartyMark);

			if ( Line2Size > Line1Size )
			{
				lLineSize += long ( fPartyMark );
			}
		}
		else
		{
			lLineSize += long ( fPartyMark );
		}	
	}

	float fGapX = GetControlVec.sizeX - float(lLineSize);
	float fCLUBSIZE = 0.0f;
	if ( m_bClub )
	{
		fCLUBSIZE = m_pNameBox->CalcMaxHEIGHT(0,0) + 2.0f;
	}

	const UIRECT& rcLocalPosOld = GetLocalPos ();
	UIRECT rcLocalPosNew( rcLocalPosOld.left, rcLocalPosOld.top,
					rcLocalPosOld.sizeX - fGapX + 2.0f, rcLocalPosOld.sizeY + fCLUBSIZE );

	AlignSubControl ( rcLocalPosOld, rcLocalPosNew );
	SetLocalPos ( rcLocalPosNew );

	if( (NODATA != wSchoolMark) && (wSchoolMark < nSCHOOLMARK) )
	{
		const UIRECT& rcLocalPos = m_pNameBox->GetLocalPos ();
		m_pNameBox->SetLocalPos ( UIRECT(rcLocalPos.left, rcLocalPos.top, rcLocalPos.sizeX - fSchoolMark, rcLocalPos.sizeY) );
	}
	else
	{
		/*pvp capture the flag, Juver, 2018/01/30 */
		if ( wCaptureTheFlagTeam < CAPTURE_THE_FLAG_TEAM_SIZE )
		{
			const UIRECT& rcLocalPos = m_pNameBox->GetLocalPos ();
			m_pNameBox->SetLocalPos ( UIRECT(rcLocalPos.left, rcLocalPos.top, rcLocalPos.sizeX - fCaptureTheFlagMark, rcLocalPos.sizeY) );
		}
	}

	if ( m_sDISP_INFO.m_bMMRBadge )
	{
		m_pMMRBadge[RankCalculation(m_sDISP_INFO.m_dwMMR)]->SetVisibleSingle ( TRUE );
		const UIRECT& rcNewMark2 = m_pNameBox->GetLocalPos ();

		if( m_sDISP_INFO.m_bHideGMInfo )
		{
			m_pMMRBadge[RankCalculation(m_sDISP_INFO.m_dwMMR)]->SetLocalPos ( D3DXVECTOR2(rcNewMark2.left - 25, rcNewMark2.top - 6 ) );
		}
		else
		{
			if ( m_bClub )
			{
				m_pMMRBadge[RankCalculation(m_sDISP_INFO.m_dwMMR)]->SetLocalPos ( D3DXVECTOR2(rcNewMark2.left - fMMRBadge, rcNewMark2.top + 2 ) );
			}
			else
			{
				m_pMMRBadge[RankCalculation(m_sDISP_INFO.m_dwMMR)]->SetLocalPos ( D3DXVECTOR2(rcNewMark2.left - fMMRBadge, rcNewMark2.top - 8 ) );
			}
		}
	}

	if ( m_bClub )
	{
		if ( (NODATA != emnPartyMark) && (emnPartyMark < nPARTYMARK) )
		{
			float fRIGHT = 0.0f;

			const UIRECT& rcLocalPos = m_pNameBox->GetLocalPos ();
			const float fHEIGHT = m_pNameBox->CalcMaxHEIGHT ( 0, 2 );

			m_pNameBox->SetGlobalPos ( UIRECT ( rcLocalPos.left, rcLocalPos.top, rcLocalPos.sizeX, fHEIGHT ) );
			m_pNameBox->SetLocalPos ( UIRECT ( rcLocalPos.left, rcLocalPos.top, rcLocalPos.sizeX, fHEIGHT ) );

			if ( m_pNameBox->GetCount () > 1 )
			{
				UIRECT rcPart;
				m_pNameBox->GetPartInfo ( 1, rcPart );
				fRIGHT = rcPart.right;
			}
			else if ( m_pNameBox->GetCount () == 1 )
			{
				UIRECT rcPart;
				m_pNameBox->GetPartInfo ( 0, rcPart );
				fRIGHT = rcPart.right;
			}
			else
			{
				GASSERT ( 0 && "CNameDisplay::SetName(), m_pNameBox->GetCount <= 0" );
				return ;
			}

			const UIRECT& rcClubMark = m_pClubMark->GetLocalPos();
			const UIRECT& rcMark = m_pPartyMark[emnPartyMark]->GetLocalPos();
			m_pPartyMark[emnPartyMark]->SetLocalPos ( D3DXVECTOR2(fRIGHT, rcMark.top + rcClubMark.sizeY + fLineInterval + 1.0f) );
		}
	}

	SetGlobalPos ( rcLocalPosNew );
}

void CNameDisplay::SetClubName ( const CString& strName, const D3DCOLOR& dwColor )
{
	if ( m_pNameBox->GetCount () )
	{
		GASSERT ( 0 && "Ŭ�� �̸� ���� ������ �������� �ʽ��ϴ�." );
		return ;
	}
	
	/*hide gm info, Juver, 2017/11/26 */
	if( RANPARAM::bFeatureHideGMInfo && m_sDISP_INFO.m_bHideGMInfo )
	{
		m_pClubMark->SetVisibleSingle ( FALSE );
		m_bClub = FALSE;
		return;
	}
	
	m_pNameBox->AddTextNoSplit( strName, dwColor );
	m_pClubMark->SetVisibleSingle ( TRUE );
	m_bClub = true; // MEMO : Ŭ������ ����
}

void CNameDisplay::SetPetOwnerName( const CString& strName, const D3DCOLOR& dwColor )
{
	if ( m_pNameBox->GetCount () )
	{
		GASSERT ( 0 && "�� �̸� ���� ������ �������� �ʽ��ϴ�." );
		return ;
	}

	m_pNameBox->AddTextNoSplit( strName, dwColor );
	m_bClub = true; // MEMO : Ŭ������ ����
}

HRESULT CNameDisplay::Render ( LPDIRECT3DDEVICEQ pd3dDevice )
{
	GASSERT( pd3dDevice );

	if( !m_sDISP_INFO.IsCLUB() ) return CUIGroup::Render ( pd3dDevice );

	/*hide gm info, Juver, 2017/11/26 */
	if( RANPARAM::bFeatureHideGMInfo && m_sDISP_INFO.m_bHideGMInfo )
		return CUIGroup::Render ( pd3dDevice );
	
	HRESULT hr = S_OK;

	// MEMO : �Ʒ� �ڵ�� �׽�Ʈ ���Դϴ�.
	// ���߿� �޼����� ���� ���� ����ǵ��� �����ؾ� �մϴ�.
	m_pNameLineBox->SetVisibleSingle( FALSE);
	m_pNameLineBoxCD->SetVisibleSingle( FALSE );
	if( IsCDCERTIFY() ) m_pNameLineBoxCD->SetVisibleSingle( TRUE );
	else				m_pNameLineBox->SetVisibleSingle( TRUE );

	m_pClubMark->SetVisibleSingle ( FALSE );
	{
		hr = CUIGroup::Render ( pd3dDevice );
		if ( FAILED ( hr ) ) return hr;
	}
	m_pClubMark->SetVisibleSingle ( TRUE );

	const int nSERVER = GLGaeaClient::GetInstance().GetCharacter()->m_dwServerID;
	const DxClubMan::DXDATA& sMarkData = DxClubMan::GetInstance().GetClubData ( pd3dDevice, nSERVER, m_sDISP_INFO.m_dwCLUB, m_sDISP_INFO.m_dwCLUB_MARK_VER );

	m_pClubMark->SetTexturePos ( 0, sMarkData.vTex_1_LU );
	m_pClubMark->SetTexturePos ( 1, sMarkData.vTex_2_RU );
	m_pClubMark->SetTexturePos ( 3, sMarkData.vTex_3_LD );
	m_pClubMark->SetTexturePos ( 2, sMarkData.vTex_4_RD );

	const UIRECT& rcGlobalPos = m_pClubMark->GetGlobalPos ();
	m_pClubMark->SetGlobalPos( UIRECT( ceil(rcGlobalPos.left), ceil(rcGlobalPos.top),
										ceil(rcGlobalPos.sizeX), ceil(rcGlobalPos.sizeY) ) );

	//	��������
	m_pClubMark->SetTexture ( sMarkData.pddsTexture );
	hr = m_pClubMark->Render ( pd3dDevice );

	return hr;
}

// Bot card functionality - UF bot card #2025
bool CNameDisplay::IsCharacterUsingBot() const
{
	// Check if this is a player character
	if ( m_sDISP_INFO.m_emCROW != CROW_PC )
		return false;

	// Check bot status from the character data
	return m_sDISP_INFO.m_bUsingBot;
}
//void	CNameDisplay::SetNameColor ( const D3DCOLOR& dwColor )
//{
//	if ( m_pNameBox->GetCount () > 1 )
//	{
//		m_pNameBox->SetUseTextColor ( 1, TRUE );
//		m_pNameBox->SetTextColor ( 1, dwColor );
//	}
//}
//
//void	CNameDisplay::SetClubNameColor ( const D3DCOLOR& dwColor )
//{
//	if ( m_pNameBox->GetCount () > 1 )
//	{
//		m_pNameBox->SetUseTextColor ( 0, TRUE );
//		m_pNameBox->SetTextColor ( 0, dwColor );
//	}
//}

bool CNameDisplay::DIFFERENT ( const CROWREN &sINFO )
{
	return m_sDISP_INFO.DIFFERENT(sINFO);
}

void CNameDisplay::UPDATE ( DWORD _dwCOUNT, D3DXVECTOR3 vPOS )
{
	m_sDISP_INFO.m_dwCOUNT	= _dwCOUNT;
	m_sDISP_INFO.m_vPOS		= vPOS;
}

/* 8-7-23 MMR System - ufdev */
int CNameDisplay::RankCalculation ( WORD wMMR )
{
	if  ( wMMR >= GLCONST_CHAR::wMMRRankCalculation[8] ) return 8;
	else if  ( wMMR >= GLCONST_CHAR::wMMRRankCalculation[7] ) return 7;
	else if  ( wMMR >= GLCONST_CHAR::wMMRRankCalculation[6] ) return 6;
	else if  ( wMMR >= GLCONST_CHAR::wMMRRankCalculation[5] ) return 5;
	else if  ( wMMR >= GLCONST_CHAR::wMMRRankCalculation[4] ) return 4;
	else if  ( wMMR >= GLCONST_CHAR::wMMRRankCalculation[3] ) return 3;
	else if  ( wMMR >= GLCONST_CHAR::wMMRRankCalculation[2] ) return 2;
	else if  ( wMMR >= GLCONST_CHAR::wMMRRankCalculation[1] ) return 1;
	else if  ( wMMR >= GLCONST_CHAR::wMMRRankCalculation[0] ) return 0;
	else return 0;
}


//  �ҧ FrameMove �ç������ (��ѧ�ա�һԴ RankCalculation)
HRESULT CNameDisplay::FrameMove ( LPDIRECT3DDEVICEQ pd3dDevice, float fTime, float fElapsedTime )
{
    HRESULT hr = S_OK;

// Final name-color override: GM is red, never the legacy Aurora cycle.
if ( m_pNameBox && m_bIsGM )
{
    int idx = ( m_pNameBox->GetCount() > 1 ) ? 1 : 0;
    m_pNameBox->SetUseTextColor( idx, TRUE );
    m_pNameBox->SetTextColor( idx, D3DCOLOR_XRGB(255, 0, 0) );
}

    CUIGroup::FrameMove( pd3dDevice, fTime, fElapsedTime );
    return hr;
}
