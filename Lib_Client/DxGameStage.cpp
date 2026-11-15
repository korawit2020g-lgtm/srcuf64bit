#include "stdafx.h"

#include "./DxGameStage.h"
#include "./DxGlobalStage.h"
#include "./DxParamSet.h"

#include "./G-Logic/GLGaeaClient.h"
#include "./G-Logic/GLQUEST.h"
#include "./G-Logic/GLQUESTMAN.h"

#include "../Lib_ClientUI/Interface/UITextControl.h"
#include "../Lib_ClientUI/Interface/GameTextControl.h"
#include "../Lib_ClientUI/Interface/InnerInterface.h"
#include "../Lib_ClientUI/Interface/OuterInterface.h"
#include "../Lib_ClientUI/Interface/WaitServerDialogue.h"
#include "../Lib_ClientUI/Interface/ModalWindow.h"

#include "../Lib_Engine/Common/DXInputString.h"

#include "../Lib_Engine/DxCommon/DxInputDevice.h"
#include "../Lib_Engine/DxCommon/DxWeatherMan.h"
#include "../Lib_Engine/DxCommon/DxEnvironment.h"
#include "../Lib_Engine/DxCommon/DxGlowMan.h"
#include "../Lib_Engine/DxCommon/DxPostProcess.h"
#include "../Lib_Engine/DxCommon/DxCubeMap.h"
#include "../Lib_Engine/DxCommon/DxSkyMan.h"
#include "../Lib_Engine/DxCommon/DxDynamicVB.h"	// ���� �ؾ��Ѵ�.
#include "../Lib_Engine/DxCommon/DxSurfaceTex.h"

#include "../Lib_Engine/DxEffect/DxEffectMan.h"
#include "../Lib_Engine/DxEffect/EffProj/DxEffProj.h"
#include "../Lib_Engine/DxEffect/Single/DxEffGroupPlayer.h"
#include "../Lib_Engine/DxEffect/Single/DxEffExtra.h"

#include "../Lib_Engine/Meshs/DxSkinAniControl.h"

#include "../Lib_Engine/Utils/RANPARAM.h"

/*pvp tyranny, Juver, 2017/08/24 */
#include "../Lib_Client/G-Logic/GLPVPTyrannyClient.h"
#include "../Lib_Client/G-Logic/GLMonsterHuntClient.h"
#include "../FeatureWork/AbyssInvasion/GLAbyssInvasionClient.h"

/*school wars, Juver, 2018/01/19 */
#include "../Lib_Client/G-Logic/GLPVPSchoolWarsClient.h"

/*pvp capture the flag, Juver, 2018/01/26 */
#include "../Lib_Client/G-Logic/GLPVPCaptureTheFlagClient.h"

/////////////////////////////////////////////////////////////////////////////
// LG-7 FreePK
#include "_PVPFreePK/GLPVPFreePKClient.h"
/////////////////////////////////////////////////////////////////////////////

/*ufdev emperium 22-07-69*/
#include "./G-Logic/GLPVPEmperiumClient.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

void DxCharJoinData::ResetData ()
{
	m_bCharJoin = false;
	m_dwCharID = 0;

	m_dwClientID = 0;
	m_dwGaeaID = 0;
	m_sMapID = SNATIVEID(0,0);
	m_vPos = D3DXVECTOR3(0,0,0);

	m_dwPutOnItems = 0;
	m_dwNumInvenItem = 0;
	m_dwNumVNInvenItem = 0;
	m_dwNumSkill = 0;
	m_dwNumQuestProc = 0;
	m_dwNumQuestEnd = 0;
	m_dwChargeItem = 0;
	m_dwClubMember = 0;
	m_dwClubAlliance = 0;
	m_dwClubBattle = 0;
	m_dwItemCoolTime = 0;

	m_dwReceiveInvenItem = 0;
	m_dwReceiveVNInvenItem = 0;
	m_dwReceiveSkill = 0;
	m_dwReceiveQuestProc = 0;
	m_dwReceiveQuestEnd = 0;
	m_dwReceiveChargeItem = 0;
	m_dwReceiveClubMember = 0;
	m_dwReceiveClubAlliance = 0;
	m_dwReceiveClubBattle = 0;
	m_bReceiveClubInfo = false;
	m_dwReceiveItemCoolTime = 0;

	m_cCLUB.RESET();
	m_CharData2.Assign ( SCHARDATA2() );

	/*itemfood system, Juver, 2017/05/25 */
	m_bReceiveItemFood = false;

	/*activity system, Juver, 2017/10/30 */
	m_dwNumActivityProg = 0;
	m_dwNumActivityDone = 0;
	m_dwReceiveActivityProg = 0;
	m_dwReceiveActivityDone = 0;
	
	/*Codex System, Jhoniex 2/14/2024 */
	m_dwNumCodexProg = 0;
	m_dwNumCodexDone = 0;
	m_dwReceiveCodexProg = 0;
	m_dwReceiveCodexDone = 0;
}

DxGameStage::DxGameStage(void)
	: m_bUseInterface(TRUE)
{
}

DxGameStage::~DxGameStage(void)
{
}

HRESULT DxGameStage::ReSizeWindow ( WORD wWidth, WORD wHeight )
{
	//	Note : �������̽� �ʱ�ȭ.
	//
	CInnerInterface::GetInstance().SetResolution (MAKELONG(wHeight,wWidth));

	//CInnerInterface::GetInstance().InvalidateDeviceObjects ();
	//CInnerInterface::GetInstance().RestoreDeviceObjects ( m_pd3dDevice );
	
	InvalidateDeviceObjects();
	RestoreDeviceObjects();

	return S_OK;
}

void DxGameStage::OnInitLogin ()
{
	m_CharJoinData.ResetData ();
}

void DxGameStage::SetSelectChar ( SCHARINFO_LOBBY *pCharInfo )
{
	m_CharJoinData.m_dwCharID = pCharInfo->m_dwCharID;
}

void DxGameStage::ResetCharJoinData ()
{
	m_CharJoinData.ResetData();
}

HRESULT DxGameStage::OneTimeSceneInit ( HWND hWnd, WORD wWidth, WORD wHeight, const char* szAppPath )
{
	GASSERT(hWnd);

	StringCchCopy ( m_szAppPath, MAX_PATH, szAppPath );
	m_hWnd = hWnd;

	GLGaeaClient::GetInstance().OneTimeSceneInit ( m_szAppPath, hWnd );

	return S_OK;
}

HRESULT DxGameStage::InitDeviceObjects ( LPDIRECT3DDEVICEQ pd3dDevice )
{
	GASSERT(pd3dDevice);

	HRESULT hr=S_OK;
	m_pd3dDevice = pd3dDevice;

	hr = m_pd3dDevice->GetDeviceCaps ( &m_d3dCaps );
	if ( FAILED(hr) )	return hr;

	WORD wWidth = 800;
	WORD wHeight = 600;

	//	Note : �����ػ� �޾ƿ���.
	//
	LPDIRECT3DSURFACEQ pBackBuffer=NULL;
	m_pd3dDevice->GetBackBuffer ( 0, 0, D3DBACKBUFFER_TYPE_MONO, &pBackBuffer );

	if ( pBackBuffer )
	{
		pBackBuffer->GetDesc( &m_d3dsdBackBuffer );
		pBackBuffer->Release();

		wWidth = static_cast<WORD> ( m_d3dsdBackBuffer.Width );
		wHeight = static_cast<WORD> ( m_d3dsdBackBuffer.Height );
	}

	RANPARAM::SETCHARID(m_CharJoinData.m_CharData2.m_szName);
	RANPARAM::LOAD_PLAYERPROFILE ();
	DXPARAMSET::LOADDATA();

	//	Note : �������̽� �ʱ�ȭ.
	//
	CInnerInterface::GetInstance().SetResolution(MAKELONG(wHeight,wWidth));
	CInnerInterface::GetInstance().OneTimeSceneInit();

	//	Note : ����Ʈ.
	//

	
	DxViewPort::GetInstance().SetGameCamera ();
	D3DXVECTOR3 vFromPt		= D3DXVECTOR3( 0.0f, 70.0f, -70.0f );
	D3DXVECTOR3 vLookatPt	= D3DXVECTOR3( 0.0f, 0.0f, 0.0f );
	D3DXVECTOR3 vUpVec		= D3DXVECTOR3( 0.0f, 1.0f, 0.0f );
	DxViewPort::GetInstance().SetViewTrans ( vFromPt, vLookatPt, vUpVec );
	DxViewPort::GetInstance().SetActiveMap ( &GLGaeaClient::GetInstance() );

	hr = CInnerInterface::GetInstance().InitDeviceObjects ( m_pd3dDevice );
	GASSERT(!FAILED(hr)&&"CInnerInterface::GetInstance().InitDeviceObjects");
	if ( FAILED(hr) )	return hr;


	//	Note : ���̾�Ŭ���̾�Ʈ �ʱ�ȭ.
	//
	hr = GLGaeaClient::GetInstance().InitDeviceObjects ( m_pd3dDevice );
	GASSERT(!FAILED(hr)&&"GLGaeaClient::GetInstance().InitDeviceObjects");
	if ( FAILED(hr) )	return hr;

	//	Note : ĳ���Ͱ� ������ �� ����.
	//
	SNATIVEID sMapID = m_CharJoinData.m_sMapID;
	hr = GLGaeaClient::GetInstance().SetActiveMap ( sMapID, m_CharJoinData.m_vPos );
	GASSERT(!FAILED(hr)&&"GLGaeaClient::GetInstance().SetActiveMap");
	if ( FAILED(hr) )	return hr;

	//	Note : ĳ���͸� �ʻ� ��ġ��Ŵ.
	//
	NavigationMesh* pNavi = GLGaeaClient::GetInstance().GetActiveMap()->GetNaviMesh();
	GLCharacter* pCharacter = GLGaeaClient::GetInstance().GetCharacter();
	
	pCharacter->Create ( pNavi, &m_CharJoinData.m_CharData2, &m_CharJoinData.m_vPos, m_CharJoinData.m_dwGaeaID, m_pd3dDevice );
	pCharacter->m_sCLUB = m_CharJoinData.m_cCLUB;

	if( UserPrivilegeRank(pCharacter->m_dwUserLvl) >= USER_GM3 )
	{
		pCharacter->ReqVisibleOff();
		RANPARAM::SETZOOMOUTVALUE(450.0f);
	}
	else
		RANPARAM::SETZOOMOUTVALUE(350.0f);
	DxViewPort::GetInstance().SetGameCamera();

	CInnerInterface::GetInstance().REFRESH_QUEST_WINDOW ();

#if defined( TH_PARAM ) 
	CInnerInterface::GetInstance().SetThaiCCafeClass( pCharacter->m_dwThaiCCafeClass );
#endif
	
	// �����̽þ� PC�� �̺�Ʈ
#if defined( MYE_PARAM ) || defined(MY_PARAM)
	CInnerInterface::GetInstance().SetThaiCCafeClass( pCharacter->m_nMyCCafeClass );
#endif

	//	Note : ĳ���� ��ġ�� ī�޶� ����.
	D3DXVECTOR3 vCamera = GLGaeaClient::GetInstance().GetCharacter()->GetPosition();
	vCamera.y += 10.0f;
	DxViewPort::GetInstance().CameraJump ( vCamera );

	CString strMiniMap;
	PLANDMANCLIENT pLandClient = GLGaeaClient::GetInstance().GetActiveMap();
	if ( pLandClient )
	{
		CString strText = GLGaeaClient::GetInstance().GetMapName ( pLandClient->GetMapID() );
		CInnerInterface::GetInstance().SetMiniMapInfo ( pLandClient->GetMapAxisInfo(), strText );
	}

	DxEffSinglePropGMan::GetInstance().LoadEffectGProp ( "Q.egp" );

	//	Note : InputString Off.
	//
	DXInputString::GetInstance().OffInput();

	//CInnerInterface::GetInstance().ShowGroupFocus ( HELP_WINDOW );

	return S_OK;
}

HRESULT DxGameStage::RestoreDeviceObjects ()
{
	HRESULT hr;
	LPDIRECT3DSURFACEQ pBackBuffer;
	m_pd3dDevice->GetBackBuffer ( 0, 0, D3DBACKBUFFER_TYPE_MONO, &pBackBuffer );

    pBackBuffer->GetDesc( &m_d3dsdBackBuffer );
    pBackBuffer->Release();

	//	Note : ����Ʈ
	//
	DxViewPort::GetInstance().SetProjection ( D3DX_PI/4, (float)m_d3dsdBackBuffer.Width, 
		(float)m_d3dsdBackBuffer.Height, 5.0f, 1100.0f );
	
	hr = DxViewPort::GetInstance().SetViewPort ();
	if ( FAILED(hr) )	return hr;


	hr = GLGaeaClient::GetInstance().RestoreDeviceObjects ();
	if ( FAILED(hr) )	return hr;

	hr = CInnerInterface::GetInstance().RestoreDeviceObjects(m_pd3dDevice);
	if ( FAILED(hr) )	return hr;

	return S_OK;
}

HRESULT DxGameStage::InvalidateDeviceObjects ()
{
	HRESULT hr;
	hr = GLGaeaClient::GetInstance().InvalidateDeviceObjects ();
	if ( FAILED(hr) )	return hr;

	hr = CInnerInterface::GetInstance().InvalidateDeviceObjects();
	if ( FAILED(hr) )	return hr;

	return S_OK;
}

HRESULT DxGameStage::DeleteDeviceObjects ()
{
	HRESULT hr;
	RANPARAM::SAVE_PLAYERPROFILE ();
	RANPARAM::SAVE_GAMEOPTION ();
	
	hr = GLGaeaClient::GetInstance().DeleteDeviceObjects ();
	if ( FAILED(hr) )	return hr;

	hr = CInnerInterface::GetInstance().DeleteDeviceObjects();
	if ( FAILED(hr) )	return hr;

	return S_OK;
}

HRESULT DxGameStage::FinalCleanup ()
{
	HRESULT hr;

	hr = CInnerInterface::GetInstance().FinalCleanup();
	if ( FAILED(hr) )	return hr;

	return S_OK;
}

HRESULT DxGameStage::FrameMove ( float m_fTime, float m_fElapsedTime )
{
	HRESULT hr;

	//if ( DxGlobalStage::GetInstance().GetBlockDetectState() )
	//{
	//	CInnerInterface::GetInstance().SetBlockProgramFound(true);

	//	static bool bCONSOLE_TEXT(false);
	//	if ( !bCONSOLE_TEXT )
	//	{
	//		bCONSOLE_TEXT = true;
	//		CInnerInterface::GetInstance().PrintConsoleText ( ID2GAMEINTEXT("BLOCK_PROGRAM_FOUND_CONSOLE") );
	//	}
	//}

	////	Note : ���� ��ȭ ���� �׽�Ʈ.
	////
	//if ( DxInputDevice::GetInstance().GetKeyState(DIK_F6)&DXKEY_UP )
	//	DxWeatherMan::GetInstance()->SetCheckAuto	( !DxWeatherMan::GetInstance()->GetCheckAuto() );

	////	Note : �׸��� ��ȭ ���� �׽�Ʈ.
	////
	//if ( DxInputDevice::GetInstance().GetKeyState(DIK_F5)&DXKEY_UP )
	//	DxShadowMap::GetInstance().SetShadowDetail	( (EMSHADOWDETAIL) ((DxShadowMap::GetInstance().GetShadowDetail()+1)%5) );

	// float ��Ȯ�� üũ
	CheckControlfp();

	if ( DxInputDevice::GetInstance().GetKeyState(DIK_F12)&DXKEY_DOWN )
	{
		m_bUseInterface = !m_bUseInterface;
	}

	/*ufdev new bot system2026 - F5 auto skill removed, use BOT CARD only*/
/*ufdev gm camera*/
	if ( DxInputDevice::GetInstance().GetKeyState(DIK_PGUP)&DXKEY_UP &&
		GLGaeaClient::GetInstance().GetCharacter() &&
		UserPrivilegeRank(GLGaeaClient::GetInstance().GetCharacter()->m_dwUserLvl) >= USER_GM4 )
	{
		if ( DxViewPort::GetInstance().IsDefault() )
		{
			DxViewPort::GetInstance().SetGameCamera();
			DxFogMan::GetInstance().ManualRangeSet( FALSE, 0.0f, 0.0f );
		}
		else
		{
			DxViewPort::GetInstance().SetDefaultCamera();
			/*ufdev gm camera*/
			GLGaeaClient::GetInstance().GetCharacter()->SetGMCameraSavePos( GLGaeaClient::GetInstance().GetCharacter()->GetPosition() );
			DxFogMan::GetInstance().ManualRangeSet( TRUE, 0.0f, 50000.0f );
		}

		GLMSG::SNETPC_GM_CAMERA_ONOFF NetMsg;
		NETSENDTOFIELD ( &NetMsg );
	}

	// F8 cycles the same three sight/fog levels as the video settings.
    if ((DxInputDevice::GetInstance().GetKeyState(DIK_F8)&DXKEY_DOWN) &&
        GLGaeaClient::GetInstance().GetCharacter() &&
        !CInnerInterface::GetInstance().IsVisibleGroup(OPTION_HW_WINDOW))
    {
        // GM Page Up manually overrides fog; leave that mode untouched.
        if (!DxViewPort::GetInstance().IsDefault())
        {
            DWORD current=DXPARAMSET::GetInstance().m_dwFogRange;
            DWORD next=current<EMFR_NSIZE ? (current+1)%EMFR_NSIZE : EMFR_LOW;
            DXPARAMSET::GetInstance().m_dwFogRange=next;
            RANPARAM::dwFogRange=next;
            DxFogMan::GetInstance().SetFogRange((FOGRANGE)next);
            RANPARAM::SAVE_GAMEOPTION();
            CString message;
            const char* fogLabels[3]={"\xE3\xA1\xC5\xE9","\xA1\xC5\xD2\xA7","\xE4\xA1\xC5"};
            message = fogLabels[next];
            CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::GREENYELLOW,message.GetString());
        }
    }

	//	Note : �������̽� ������Ʈ.
	//
	PROFILE_BEGIN("CInnerInterface::FrameMove");
	if( m_bUseInterface )
	{
		CInnerInterface::GetInstance().FrameMove(m_pd3dDevice, m_fTime, m_fElapsedTime);
	}
	PROFILE_END("CInnerInterface::FrameMove");

	hr = GLGaeaClient::GetInstance().FrameMove ( m_fTime, m_fElapsedTime );
	if ( FAILED(hr) )	return hr;

	/*pvp tyranny, Juver, 2017/08/24 */
	PROFILE_BEGIN("GLPVPTyrannyClient::FrameMove");
	GLPVPTyrannyClient::GetInstance().FrameMove( m_fTime, m_fElapsedTime );
	GLMonsterHuntClient::GetInstance().FrameMove( m_fElapsedTime );
	GLAbyssInvasionClient::GetInstance().FrameMove( m_fElapsedTime );
	PROFILE_END("GLPVPTyrannyClient::FrameMove");

	/*school wars, Juver, 2018/01/19 */
	PROFILE_BEGIN("GLPVPSchoolWarsClient::FrameMove");
	GLPVPSchoolWarsClient::GetInstance().FrameMove( m_fTime, m_fElapsedTime );
	PROFILE_END("GLPVPSchoolWarsClient::FrameMove");

	/*pvp capture the flag, Juver, 2018/01/26 */
	PROFILE_BEGIN("GLPVPCaptureTheFlagClient::FrameMove");
	GLPVPCaptureTheFlagClient::GetInstance().FrameMove( m_fTime, m_fElapsedTime );
	PROFILE_END("GLPVPCaptureTheFlagClient::FrameMove");

	/////////////////////////////////////////////////////////////////////////////
	// LG-7 FreePK
	PROFILE_BEGIN("GLPVPFreePK::FrameMove");
	GLPVPFreePKClient::GetInstance().FrameMove(m_fTime, m_fElapsedTime);
	PROFILE_END("GLPVPFreePK::FrameMove");
	/////////////////////////////////////////////////////////////////////////////

	/*ufdev emperium 22-07-69*/
	PROFILE_BEGIN("GLPVPEmperiumClient::FrameMove");
	GLPVPEmperiumClient::GetInstance().FrameMove( m_fTime, m_fElapsedTime );
	PROFILE_END("GLPVPEmperiumClient::FrameMove");

	//	Note : �ɸ��� �̵��� ���� ī�޶� ����.
	//
	D3DXVECTOR3 vCamera = GLGaeaClient::GetInstance().GetCharacter()->GetPosition();
	vCamera.y += 10.0f;
	DxViewPort::GetInstance().CameraJump ( vCamera );

	// Note : ȭ�� ȿ��
	DxEffProjMan::GetInstance().FrameMove( m_fElapsedTime );

	//CDebugSet::ToView ( 0, 11, "ime composition : %d", DXInputString::GetInstance().CheckComposition() );

	return S_OK;
}

HRESULT DxGameStage::Render ()
{
	HRESULT hr;
	CLIPVOLUME &CV = DxViewPort::GetInstance().GetClipVolume ();

	//	Note : ���� �޴���
	//
	PROFILE_BEGIN2("Weather Render_Prev");
	DxWeatherMan::GetInstance()->Render_Prev ( m_pd3dDevice );
	PROFILE_END2("Weather Render_Prev");

	PROFILE_BEGIN2("Environment Render");
	DxEnvironment::GetInstance().Render ( m_pd3dDevice, NULL, GLGaeaClient::GetInstance().GetActiveMap()->GetLandMan() );
	PROFILE_END2("Environment Render");

	//	Note : ���� ����.
	//
	if ( m_d3dCaps.RasterCaps & D3DPRASTERCAPS_FOGVERTEX )		m_pd3dDevice->SetRenderState ( D3DRS_FOGENABLE, TRUE );

	//	Note : ����, ĳ����, ĳ���� �׸���, ĳ���� �ݻ�.
	PROFILE_BEGIN2("GLGaeaClient::Render");
	hr = GLGaeaClient::GetInstance().Render ( CV );
	PROFILE_END2("GLGaeaClient::Render");
	if ( FAILED(hr) )	return hr;

	//	Note : ������ ���õ� ȿ�� ����, �ϴ� ����.
	PROFILE_BEGIN2("GLGaeaClient::RenderEff");
	GLGaeaClient::GetInstance().RenderEff ( CV );
	PROFILE_END2("GLGaeaClient::RenderEff");

	//	Note : ȿ��
	PROFILE_BEGIN2("DxEffGroupPlayer::Render");
	DxEffGroupPlayer::GetInstance().Render ( m_pd3dDevice );
	PROFILE_END2("DxEffGroupPlayer::Render");

	PROFILE_BEGIN2("DxEffExtra::Render");
	DxEffExtra::GetInstance().Render ( m_pd3dDevice );
	PROFILE_END2("DxEffExtra::Render");

	// Note : ����ȭ�� Eff
	OPTMManager::GetInstance().Render( m_pd3dDevice );

	PROFILE_BEGIN2("GLGaeaClient::RenderPickAlpha");
	GLGaeaClient::GetInstance().RenderPickAlpha();
	PROFILE_END2("GLGaeaClient::RenderPickAlpha");

	if ( m_d3dCaps.RasterCaps & D3DPRASTERCAPS_FOGVERTEX )		m_pd3dDevice->SetRenderState ( D3DRS_FOGENABLE, FALSE );

	//	Note : ���� �޴���
	//
	PROFILE_BEGIN2("Weather Render");
	DxWeatherMan::GetInstance()->Render ( m_pd3dDevice );
	PROFILE_END2("Weather Render");

	//	Note : ť�� �ؽ��� ������..!!
	//
	DxCubeMap::GetInstance().Render ( m_pd3dDevice );

	//	Note : �۷ο� ó���� �ϱ����� ��� �Ѵ�.
	//
	
	//	Note : Glow 
	DxGlowMan::GetInstance().RenderTex ( m_pd3dDevice );
	DxGlowMan::GetInstance().Render ( m_pd3dDevice );
	DxGlowMan::GetInstance().RenderBURN( m_pd3dDevice );

	//	Note : Wave �Ǿ� �ϴ°��� ������ ���������� �Ѹ���.
	//
	PROFILE_BEGIN2("DxEnvironment::UserToRefraction()");
	DxEnvironment::GetInstance().UserToRefraction ( m_pd3dDevice );
	PROFILE_END2("DxEnvironment::UserToRefraction()");
	
	PROFILE_BEGIN2("DxEnvironment::RenderWave()");
	DxEnvironment::GetInstance().RenderWave ( m_pd3dDevice, DxEffectMan::GetInstance().GetBumpTexture() );
	PROFILE_END2("DxEnvironment::RenderWave()");

	// Note : ��ó��
	DxPostProcess::GetInstance().Render( m_pd3dDevice );

	// Note : ȭ�� ȿ��
	DxEffProjMan::GetInstance().Render( m_pd3dDevice );

	PROFILE_BEGIN2("CInnerInterface Render");
	if( m_bUseInterface )
	{
		CInnerInterface::GetInstance().Render ( m_pd3dDevice );
	}
	PROFILE_END2("CInnerInterface Render");

	return S_OK;
}

void DxGameStage::MsgProcess ( NET_MSG_GENERIC* nmg )
{
	switch ( nmg->nType )
	{
	case NET_MSG_LOBBY_CHAR_JOIN:
		{
			GLMSG::SNETLOBBY_CHARJOIN *pCharJoin = (GLMSG::SNETLOBBY_CHARJOIN *) nmg;
			if ( m_CharJoinData.m_dwCharID != pCharJoin->Data.m_dwCharID )	return;

			m_CharJoinData.m_bCharJoin = true;
			m_CharJoinData.m_dwClientID = pCharJoin->dwClientID;
			m_CharJoinData.m_dwGaeaID = pCharJoin->dwGaeaID;
			m_CharJoinData.m_sMapID = pCharJoin->sMapID;
			m_CharJoinData.m_vPos = pCharJoin->vPos;

			m_CharJoinData.m_CharData2.GETCHARDATA() = pCharJoin->Data;

			StringCchCopy ( m_CharJoinData.m_CharData2.m_szUID , USR_ID_LENGTH+1, pCharJoin->szUserID );

			m_CharJoinData.m_CharData2.m_wSKILLQUICK_ACT = pCharJoin->wSKILLQUICK_ACT;
			memcpy ( m_CharJoinData.m_CharData2.m_sSKILLQUICK, pCharJoin->sSKILLQUICK, sizeof(SNATIVEID)*EMSKILLQUICK_SIZE );
			memcpy ( m_CharJoinData.m_CharData2.m_sACTIONQUICK, pCharJoin->sACTIONQUICK, sizeof(SACTION_SLOT)*EMACTIONQUICK_SIZE );

			m_CharJoinData.m_dwNumInvenItem = pCharJoin->dwNumInvenItems;
#if defined(VN_PARAM) //vietnamtest%%%
			m_CharJoinData.m_dwNumVNInvenItem = pCharJoin->dwNumVNInvenItems;
#endif

			m_CharJoinData.m_dwNumSkill = pCharJoin->dwNumSkill;
			m_CharJoinData.m_dwNumQuestProc = pCharJoin->dwNumQuestProc;
			m_CharJoinData.m_dwNumQuestEnd = pCharJoin->dwNumQuestEnd;
			m_CharJoinData.m_dwChargeItem = pCharJoin->dwChargeItem;
			m_CharJoinData.m_dwItemCoolTime = pCharJoin->dwItemCoolTime;
			
			/*activity system, Juver, 2017/10/30 */
			m_CharJoinData.m_dwNumActivityProg = pCharJoin->dwNumActivityProg;
			m_CharJoinData.m_dwNumActivityDone = pCharJoin->dwNumActivityDone;


			m_CharJoinData.m_CharData2.m_sStartMapID = pCharJoin->sStartMapID;
			m_CharJoinData.m_CharData2.m_dwStartGate = pCharJoin->dwStartGate;
			m_CharJoinData.m_CharData2.m_sLastCallMapID = pCharJoin->sLastCallMapID;
			m_CharJoinData.m_CharData2.m_vLastCallPos = pCharJoin->vLastCallPos;
			m_CharJoinData.m_CharData2.m_dwThaiCCafeClass = pCharJoin->dwThaiCCafeClass;
			m_CharJoinData.m_CharData2.m_nMyCCafeClass	  = pCharJoin->nMyCCafeClass;	// �����̽þ� PC�� �̺�Ʈ
			
			/*Codex System, Jhoniex 2/14/2024 */
			m_CharJoinData.m_dwNumCodexProg = pCharJoin->dwNumCodexProg;
			m_CharJoinData.m_dwNumCodexDone = pCharJoin->dwNumCodexDone;

#if defined(_RELEASED) || defined(TW_PARAM) || defined(TH_PARAM) || defined(HK_PARAM) // ***Tracing Log print
			m_CharJoinData.m_CharData2.m_bTracingUser  = pCharJoin->bTracingChar;
#endif

			CDebugSet::ToListView ( "NET_MSG_LOBBY_CHAR_JOIN" );

			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}

			DxSkinAniControl::m_bBIGHEAD = pCharJoin->bBIGHEAD;			
		}
		break;

	case NET_MSG_LOBBY_CHAR_PUTON:
		{
			GLMSG::SNETLOBBY_CHARPUTON *pCharJoin = (GLMSG::SNETLOBBY_CHARPUTON *) nmg;

			m_CharJoinData.m_dwPutOnItems = SLOT_TSIZE;
			memcpy ( m_CharJoinData.m_CharData2.m_PutOnItems, pCharJoin->PutOnItems, sizeof(SITEMCUSTOM)*SLOT_TSIZE );
		}
		break;
	case NET_MSG_LOBBY_CHAR_PUTON_EX:
		{
			GLMSG::SNETLOBBY_CHARPUTON_EX *pCharJoin = (GLMSG::SNETLOBBY_CHARPUTON_EX *) nmg;

			/*packet attack crash fix - ufdev*/
			if (!pCharJoin) break;
			if (pCharJoin->nSlot >= SLOT_TSIZE)
			{
				CDebugSet::ToFileWithTime("_cfieldservermsg.txt", "NET_MSG_LOBBY_CHAR_PUTON_EX: Invalid slot: %d", pCharJoin->nSlot);
				break;
			}

			m_CharJoinData.m_dwPutOnItems++;
			m_CharJoinData.m_CharData2.m_PutOnItems[pCharJoin->nSlot] = pCharJoin->PutOnItem;
		}	
		break;

	case NET_MSG_LOBBY_CHAR_ITEM:
		{
			GLMSG::SNETLOBBY_INVENITEM *pNetInvenItem = (GLMSG::SNETLOBBY_INVENITEM *) nmg;
			
			/*packet attack crash fix - ufdev*/
			if (!pNetInvenItem) break;
			SINVENITEM &InvenItem = pNetInvenItem->Data;
			const WORD MAX_INVEN_X = 255;
			const WORD MAX_INVEN_Y = 255;
			if (InvenItem.wPosX >= MAX_INVEN_X || InvenItem.wPosY >= MAX_INVEN_Y)
			{
				CDebugSet::ToFileWithTime("_cfieldservermsg.txt", "NET_MSG_LOBBY_CHAR_ITEM: Invalid position PosX: %u, PosY: %u", InvenItem.wPosX, InvenItem.wPosY);
				break;
			}

			++m_CharJoinData.m_dwReceiveInvenItem;
			GLInventory &cInventory = m_CharJoinData.m_CharData2.m_cInventory;
			BOOL bOk = cInventory.InsertItem ( InvenItem.sItemCustom, InvenItem.wPosX, InvenItem.wPosY, true );

			CDebugSet::ToListView ( "NET_MSG_LOBBY_CHAR_ITEM" );
			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}
		break;

#if defined(VN_PARAM) //vietnamtest%%%
	case NET_MSG_LOBBY_CHAR_VIETNAM_ITEM:
		{
			GLMSG::SNETLOBBY_VIETNAM_INVENITEM *pNetInvenItem = (GLMSG::SNETLOBBY_VIETNAM_INVENITEM *) nmg;
			
			/*packet attack crash fix - ufDev*/
			if (!pNetInvenItem) break;
			SINVENITEM &InvenItem = pNetInvenItem->Data;
			const WORD MAX_INVEN_X = 255;
			const WORD MAX_INVEN_Y = 255;
			if (InvenItem.wPosX >= MAX_INVEN_X || InvenItem.wPosY >= MAX_INVEN_Y)
			{
				CDebugSet::ToFileWithTime("_cfieldservermsg.txt", "NET_MSG_LOBBY_CHAR_VIETNAM_ITEM: Invalid position PosX: %u, PosY: %u", InvenItem.wPosX, InvenItem.wPosY);
				break;
			}

			++m_CharJoinData.m_dwReceiveVNInvenItem;
			GLInventory &cInventory = m_CharJoinData.m_CharData2.m_cVietnamInventory;
			BOOL bOk = cInventory.InsertItem ( InvenItem.sItemCustom, InvenItem.wPosX, InvenItem.wPosY, true );

			CDebugSet::ToListView ( "NET_MSG_LOBBY_CHAR_VIETNAM_ITEM" );
			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}
		break;
#endif

	case NET_MSG_LOBBY_CHAR_SKILL:
		{
			GLMSG::SNETLOBBY_CHARSKILL *pNetMsg = (GLMSG::SNETLOBBY_CHARSKILL *) nmg;
			
			/*packet attack crash fix - ufdev*/
			if (!pNetMsg) break;
			WORD wMaxNum = min(pNetMsg->wNum, EMGLMSG_SKILLMAX);
			m_CharJoinData.m_dwReceiveSkill += wMaxNum;
			for ( WORD i=0; i<wMaxNum; ++i )
			{
				m_CharJoinData.m_CharData2.m_ExpSkills.insert ( std::make_pair ( pNetMsg->sSKILL[i].sNativeID.dwID, pNetMsg->sSKILL[i] ) );
			}

			CDebugSet::ToListView ( "NET_MSG_LOBBY_CHAR_SKILL" );
			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}
		break;

	case NET_MSG_LOBBY_QUEST_END:
		{
			GLMSG::SNETLOBBY_QUEST_END *pNetMsg = (GLMSG::SNETLOBBY_QUEST_END *) nmg;

			/*packet attack crash fix - ufdev*/
			if (!pNetMsg) break;
			const DWORD MAX_STREAM_SIZE = 1024 * 1024; // 1MB max
			if (pNetMsg->dwLengthStream > MAX_STREAM_SIZE)
			{
				CDebugSet::ToFileWithTime("_cfieldservermsg.txt", "NET_MSG_LOBBY_QUEST_END: Invalid stream size: %u", pNetMsg->dwLengthStream);
				break;
			}

			//	Note : ???? ????.
			//
			CByteStream sByteStream;
			sByteStream.WriteBuffer ( pNetMsg->arraySTREAM, pNetMsg->dwLengthStream );
			
			//	Note : ����Ʈ ����.
			//
			GLQUESTPROG sQUEST_PROG_END;
			sQUEST_PROG_END.GET_BYBUFFER ( sByteStream );

			//	Note : ����Ʈ�� ���.
			//
			
			GLQuestPlay::MAPQUEST& mapQUEST = m_CharJoinData.m_CharData2.m_cQuestPlay.GetQuestEnd();
			if ( m_CharJoinData.m_CharData2.m_cQuestPlay.InsertEnd ( sQUEST_PROG_END ) )
			{
				// ���� �Ҷ� ����
				++m_CharJoinData.m_dwReceiveQuestEnd;
			}

			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}
		break;

	case NET_MSG_LOBBY_QUEST_PROG:
		{
			GLMSG::SNETLOBBY_QUEST_PROG *pNetMsg = (GLMSG::SNETLOBBY_QUEST_PROG *) nmg;
		
			/*packet attack crash fix - ufdev*/
			if (!pNetMsg) break;
			const DWORD MAX_STREAM_SIZE = 1024 * 1024; // 1MB max
			if (pNetMsg->dwLengthStream > MAX_STREAM_SIZE)
			{
				CDebugSet::ToFileWithTime("_cfieldservermsg.txt", "NET_MSG_LOBBY_QUEST_PROG: Invalid stream size: %u", pNetMsg->dwLengthStream);
				break;
			}

			CByteStream sByteStream;
			sByteStream.WriteBuffer ( pNetMsg->arraySTREAM, pNetMsg->dwLengthStream );
			
			//	Note : ����Ʈ ����.
			//
			GLQUESTPROG sQUEST_PROG_NEW;
			sQUEST_PROG_NEW.GET_BYBUFFER ( sByteStream );

			//	Note : ����Ʈ�� ���.
			//
			
			GLQuestPlay::MAPQUEST& mapQUEST = m_CharJoinData.m_CharData2.m_cQuestPlay.GetQuestProc();
			if ( m_CharJoinData.m_CharData2.m_cQuestPlay.InsertProc ( sQUEST_PROG_NEW ) )
			{
				++m_CharJoinData.m_dwReceiveQuestProc;
			}

			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}
		break;

	case NET_MSG_LOBBY_CHARGE_ITEM:
		{
			GLMSG::SNETLOBBY_CHARGE_ITEM *pNetMsg = (GLMSG::SNETLOBBY_CHARGE_ITEM *) nmg;

			++m_CharJoinData.m_dwReceiveChargeItem;
			m_CharJoinData.m_CharData2.ADDSHOPPURCHASE ( pNetMsg->szPurKey, pNetMsg->nidITEM );

			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}
		break;

	case NET_MSG_LOBBY_ITEM_COOLTIME:
		{
			GLMSG::SNETLOBBY_ITEM_COOLTIME *pNetMsg = (GLMSG::SNETLOBBY_ITEM_COOLTIME *) nmg;
			
			/*packet attack crash fix - ufdev*/
			if (!pNetMsg) break;
			WORD wMaxNum = min(pNetMsg->dwNum, EMGLMSG_COOLTIMEMAX);
			m_CharJoinData.m_dwReceiveItemCoolTime += wMaxNum;
			for ( WORD i=0; i<wMaxNum; ++i )
			{
				ITEM_COOLTIME& sCoolTime = pNetMsg->sItemCoolTime[i];
				if ( pNetMsg->emCoolType == EMCOOL_ITEMID )
				{
					m_CharJoinData.m_CharData2.m_mapCoolTimeID[sCoolTime.dwCoolID] = sCoolTime;
				}
				else if ( pNetMsg->emCoolType == EMCOOL_ITEMTYPE )
				{
					m_CharJoinData.m_CharData2.m_mapCoolTimeType[sCoolTime.dwCoolID] = sCoolTime;
				}
			}

			CDebugSet::ToListView ( "NET_MSG_LOBBY_ITEM_COOLTIME" );
			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}
		break;

	case NET_MSG_LOBBY_CLUB_INFO:
		{
			GLMSG::SNETLOBBY_CLUB_INFO *pNetMsg = (GLMSG::SNETLOBBY_CLUB_INFO *) nmg;
			m_CharJoinData.m_cCLUB.m_dwID = pNetMsg->dwClubID;
			StringCchCopy ( m_CharJoinData.m_cCLUB.m_szName, CHAR_SZNAME, pNetMsg->szClubName );

			m_CharJoinData.m_cCLUB.m_dwMasterID = pNetMsg->dwMasterID;
			StringCchCopy ( m_CharJoinData.m_cCLUB.m_szMasterName, CHAR_SZNAME, pNetMsg->szMasterName );
			m_CharJoinData.m_cCLUB.m_dwCDCertifior = pNetMsg->dwCDCertifior;

			m_CharJoinData.m_cCLUB.m_dwRank = pNetMsg->dwRank;
			m_CharJoinData.m_cCLUB.m_dwMarkVER = pNetMsg->dwMarkVER;

			m_CharJoinData.m_cCLUB.m_tOrganize = pNetMsg->tOrganize;
			m_CharJoinData.m_cCLUB.m_tDissolution = pNetMsg->tDissolution;

			StringCchCopy ( m_CharJoinData.m_cCLUB.m_szNotice, EMCLUB_NOTICE_LEN+1, pNetMsg->szNotice );

			m_CharJoinData.m_cCLUB.m_dwBattleWin = pNetMsg->dwBattleWin;
			m_CharJoinData.m_cCLUB.m_dwBattleLose = pNetMsg->dwBattleLose;
			m_CharJoinData.m_cCLUB.m_dwBattleDraw = pNetMsg->dwBattleDraw;

			m_CharJoinData.m_cCLUB.m_dwAllianceBattleWin = pNetMsg->dwAllianceBattleWin;
			m_CharJoinData.m_cCLUB.m_dwAllianceBattleLose = pNetMsg->dwAllianceBattleLose;
			m_CharJoinData.m_cCLUB.m_dwAllianceBattleDraw = pNetMsg->dwAllianceBattleDraw;

			//	Note : Ŭ�� ����� ����.
			m_CharJoinData.m_bReceiveClubInfo = true;
			m_CharJoinData.m_dwClubMember = pNetMsg->dwMEMBER_NUM;
			m_CharJoinData.m_dwClubAlliance = pNetMsg->dwALLIANCE_NUM;
			m_CharJoinData.m_dwClubBattle = pNetMsg->dwBATTLE_NUM;

			m_CharJoinData.m_cCLUB.m_dwAlliance = pNetMsg->dwAlliance;

			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}
		break;

	case NET_MSG_LOBBY_CLUB_MEMBER:
		{
			GLMSG::SNETLOBBY_CLUB_MEMBER *pNetMsg = (GLMSG::SNETLOBBY_CLUB_MEMBER *) nmg;

			/*packet attack crash fix - ufdev*/
			if (!pNetMsg) break;
			const DWORD EMMAXMEMBER = 10; // From SNETLOBBY_CLUB_MEMBER::EMMAXMEMBER
			DWORD dwMaxMemberNum = min(pNetMsg->dwMemberNum, EMMAXMEMBER);
			m_CharJoinData.m_dwReceiveClubMember += dwMaxMemberNum;
			for ( DWORD i=0; i<dwMaxMemberNum; ++i )
			{
				m_CharJoinData.m_cCLUB.AddMember ( pNetMsg->sMEMBER[i].dwID, pNetMsg->sMEMBER[i].szMember, pNetMsg->sMEMBER[i].dwFlag ); 
			}

			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}
		break;

	case NET_MSG_LOBBY_CLUB_ALLIANCE:
		{
			GLMSG::SNETLOBY_CLUB_ANCE_2CLT *pNetMsg = (GLMSG::SNETLOBY_CLUB_ANCE_2CLT *) nmg;

			/*packet attack crash fix - ufdev*/
			if (!pNetMsg) break;
			const DWORD EMMAX_ALLIANCE = 20; // From SNETLOBY_CLUB_ANCE_2CLT::EMMAX
			DWORD dwMaxAllianceNum = min(pNetMsg->dwAllianceNum, EMMAX_ALLIANCE);
			m_CharJoinData.m_dwReceiveClubAlliance += dwMaxAllianceNum;
			for ( DWORD i=0; i<dwMaxAllianceNum; ++i )
			{
				m_CharJoinData.m_cCLUB.AddAlliance ( pNetMsg->sALLIANCE[i].m_dwID, pNetMsg->sALLIANCE[i].m_szName ); 
			}

			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}
		break;

	case NET_MSG_LOBBY_CLUB_BATTLE:
		{
			GLMSG::SNETLOBBY_CLUB_BATTLE *pNetMsg = (GLMSG::SNETLOBBY_CLUB_BATTLE *) nmg;

			/*packet attack crash fix - ufdev*/
			if (!pNetMsg) break;
			const DWORD EMMAXBATTLE = 10; // From SNETLOBBY_CLUB_BATTLE::EMMAXBATTLE
			DWORD dwMaxBattleNum = min(pNetMsg->dwBattleNum, EMMAXBATTLE);
			m_CharJoinData.m_dwReceiveClubBattle += dwMaxBattleNum;
			GLCLUBBATTLE sBattle;

			for ( DWORD i=0; i<dwMaxBattleNum; ++i )
			{
				sBattle = pNetMsg->sBATTLE[i];
				m_CharJoinData.m_cCLUB.ADDBATTLECLUB ( sBattle ); 
			}

			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}
		break;

		/*itemfood system, Juver, 2017/05/25 */
	case NET_MSG_LOBBY_CHAR_ITEMFOOD:
		{
			GLMSG::SNETLOBBY_ITEMFOOD *pNetMsg = (GLMSG::SNETLOBBY_ITEMFOOD *) nmg;

			for( int i=0; i<FITEMFACT_SIZE; ++i )
			{
				m_CharJoinData.m_CharData2.m_sFITEMFACT[i] = pNetMsg->sFITEMFACT[i];
			}

			m_CharJoinData.m_bReceiveItemFood = true;

			CDebugSet::ToListView ( "NET_MSG_LOBBY_CHAR_ITEMFOOD" );
			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}break;

		/*activity system, Juver, 2017/10/30 */
	case NET_MSG_LOBBY_CHAR_ACTIVITY_PROG:
		{
			GLMSG::SNETLOBBY_ACTIVITY_PROG *pNetMsg = (GLMSG::SNETLOBBY_ACTIVITY_PROG *) nmg;

			/*packet attack crash fix - ufdev*/
			if (!pNetMsg) break;
			DWORD dwMaxNum = min(pNetMsg->dwNum, (DWORD)EMGLMSG_ACTIVITY_MAX);
			m_CharJoinData.m_dwReceiveActivityProg += dwMaxNum;
			for ( DWORD i=0; i<dwMaxNum; ++i )
			{
				m_CharJoinData.m_CharData2.m_mapActivityProg.insert ( std::make_pair ( pNetMsg->sActivity[i].dwActivityID, pNetMsg->sActivity[i] ) );
			}

			CDebugSet::ToListView ( "NET_MSG_LOBBY_CHAR_ACTIVITY_PROG" );
			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}break;

		/*activity system, Juver, 2017/10/30 */
	case NET_MSG_LOBBY_CHAR_ACTIVITY_DONE:
		{
			GLMSG::SNETLOBBY_ACTIVITY_DONE *pNetMsg = (GLMSG::SNETLOBBY_ACTIVITY_DONE *) nmg;

			/*packet attack crash fix - ufdev*/
			if (!pNetMsg) break;
			DWORD dwMaxNum = min(pNetMsg->dwNum, (DWORD)EMGLMSG_ACTIVITY_MAX);
			m_CharJoinData.m_dwReceiveActivityDone += dwMaxNum;
			for ( DWORD i=0; i<dwMaxNum; ++i )
			{
				m_CharJoinData.m_CharData2.m_mapActivityDone.insert ( std::make_pair ( pNetMsg->sActivity[i].dwActivityID, pNetMsg->sActivity[i] ) );
			}

			CDebugSet::ToListView ( "NET_MSG_LOBBY_CHAR_ACTIVITY_DONE" );
			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}break;
		
	/*Codex System, Jhoniex 2/14/2024 */
	case NET_MSG_LOBBY_CHAR_CODEX_PROG:
		{
			GLMSG::SNETLOBBY_CODEX_PROG *pNetMsg = (GLMSG::SNETLOBBY_CODEX_PROG *) nmg;

			/*packet attack crash fix - ufdev*/
			if (!pNetMsg) break;
			DWORD dwMaxNum = min(pNetMsg->dwNum, (DWORD)EMGLMSG_CODEX_MAX);
			m_CharJoinData.m_dwReceiveCodexProg += dwMaxNum;
			for ( DWORD i=0; i<dwMaxNum; ++i )
			{
				m_CharJoinData.m_CharData2.m_mapCodexProg.insert ( std::make_pair ( pNetMsg->sCodex[i].dwCodexID, pNetMsg->sCodex[i] ) );
			}

			CDebugSet::ToListView ( "NET_MSG_LOBBY_CHAR_CODEX_PROG" );
			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}break;

	/*Codex System, Jhoniex 2/14/2024 */
	case NET_MSG_LOBBY_CHAR_CODEX_DONE:
		{
			GLMSG::SNETLOBBY_CODEX_DONE *pNetMsg = (GLMSG::SNETLOBBY_CODEX_DONE *) nmg;

			/*packet attack crash fix - ufdev*/
			if (!pNetMsg) break;
			DWORD dwMaxNum = min(pNetMsg->dwNum, (DWORD)EMGLMSG_CODEX_MAX);
			m_CharJoinData.m_dwReceiveCodexDone += dwMaxNum;
			for ( DWORD i=0; i<dwMaxNum; ++i )
			{
				m_CharJoinData.m_CharData2.m_mapCodexDone.insert ( std::make_pair ( pNetMsg->sCodex[i].dwCodexID, pNetMsg->sCodex[i] ) );
			}

			CDebugSet::ToListView ( "NET_MSG_LOBBY_CHAR_CODEX_DONE" );
			if ( m_CharJoinData.CheckReceive() )
			{
				NET_MSG_GENERIC nmg = { sizeof(NET_MSG_GENERIC), NET_MSG_LOBBY_GAME_COMPLETE };
				COuterInterface::GetInstance().MsgProcess ( &nmg );
			}
		}break;


	case NET_MSG_CHAT_FB:				// ä�ø޽���
	case NET_MSG_CHAT_CTRL_FB:			// �����ڿ� ä�ø޽���
	case NET_MSG_SERVER_GENERALCHAT:
	case NET_MSG_ALLIANCE_BATTLE_BEGIN:
	case NET_MSG_ALLIANCE_BATTLE_BEGIN_REFUSE:
	case NET_MSG_ALLIANCE_BATTLE_OVER_ARMISTICE:
	case NET_MSG_ALLIANCE_BATTLE_OVER_ARMISTICE_RESULT:
	case NET_MSG_ALLIANCE_BATTLE_OVER_DRAW:
	case NET_MSG_ALLIANCE_BATTLE_OVER_SUBMISSION:
	case NET_MSG_ALLIANCE_BATTLE_OVER_WIN:
	case NET_MSG_ALLIANCE_BATTLE_RESULT:
	case NET_MSG_CLUB_BATTLE_BEGIN:
	case NET_MSG_CLUB_BATTLE_BEGIN_REFUSE:
	case NET_MSG_CLUB_BATTLE_OVER_ARMISTICE:
	case NET_MSG_CLUB_BATTLE_OVER_ARMISTICE_RESULT:
	case NET_MSG_CLUB_BATTLE_OVER_DRAW:
	case NET_MSG_CLUB_BATTLE_OVER_SUBMISSION:
	case NET_MSG_CLUB_BATTLE_OVER_WIN:
	case NET_MSG_CLUB_BATTLE_RESULT:
	case NET_MSG_CLUB_DEATHMATCH_END_RANKING:
	case NET_MSG_EMCONFRONT_END_CDRAWN:
	case NET_MSG_EMCONFRONT_END_CWIN:
	case NET_MSG_EMCONFRONT_END_PDRAWN:
	case NET_MSG_EMCONFRONT_END_PWIN:
	case NET_MSG_EMCONFRONT_START_PARTY:
	case NET_MSG_EMCROWACT_KNOCK:
	case NET_MSG_EMCROWACT_REPULSE:
	case NET_MSG_EMGUIDCLUB_CERTIFIED:
	case NET_MSG_BRIGHT_EVENT_MSG:
	case NET_MSG_CHAT_PRIVATE_FAIL:
	case NET_MSG_CHAT_BLOCK:
	case NET_MSG_APEX_ANSWER:			// APEX �޼���
	case NET_MSG_GCTRL_REQ_TAKE_FB:
	case NET_MSG_GCTRL_DROP_OUT_FORCED:
	case NET_MSG_GCTRL_PARTY_LURE_TAR:	//	��Ƽ ���� ��û ���� ���� �ʿ�.
	case NET_MSG_GCTRL_TRADE_TAR:
	case NET_MSG_GCTRL_CONFRONT_TAR:
	case NET_MSG_EVENT_LOTTERY_FB:		//	����
	case NET_MSG_GCTRL_PASSENGER_TAR:
		if ( DxGlobalStage::GetInstance().GetActiveStage() == DxGlobalStage::GetInstance().GetGameStage() )
		{
			CInnerInterface::GetInstance().MsgProcess ( nmg );
		}
		break;

	default:
		CDebugSet::ToListView ( "DxGameStage::MsgProcess() �з����� ���� �޽��� ����. TYPE[%d]", nmg->nType );
		break;
	};
}
