#include "StdAfx.h"
#include "./DxLobyStage.h"
#include "./DxCreatePreview.h"
#include "../Lib_Engine/DxCommon/DxViewPort.h"
#include "../Lib_Engine/DxCommon/DxInputDevice.h"

#include "DxGlobalStage.h"
#include "../Lib_ClientUI/Interface/OuterInterface.h"


#ifdef _DEBUG
#define new DEBUG_NEW
#endif


WORD DxLobyStage::ShiftCharClass ( EMSHIFT emShift, WORD wClassMax )
{
	WORD nRet(wClassMax);

	switch ( emShift )
	{
	case EM_PREV:
		{
			WORD wIndex = (WORD)m_sCharNewInfo.m_emIndex;
			if ( (WORD)m_sCharNewInfo.m_emIndex > 0 )			wIndex--;
			else												wIndex = wClassMax;
			SelCharClass ( wIndex );

			nRet = wIndex;
		}
		break;

	case EM_NEXT:
		{
			WORD wIndex = (WORD)m_sCharNewInfo.m_emIndex;
			if ( (WORD)m_sCharNewInfo.m_emIndex < wClassMax )	wIndex++;
			else												wIndex = 0;
			SelCharClass ( wIndex );

			nRet = wIndex;
		}
		break;
	};

	return nRet;
}

void DxLobyStage::ShiftCharSchool ( EMSHIFT emShift )
{
	switch ( emShift )
	{
	case EM_PREV:
		{
			WORD wIndex = m_sCharNewInfo.m_wSchool;
			if ( wIndex>0 )										wIndex--;
			else												wIndex = (GLCONST_CHAR::wSCHOOLNUM-1);
			SelCharSchool ( wIndex );
		}
		break;

	case EM_NEXT:
		{
			WORD wIndex = m_sCharNewInfo.m_wSchool;
			if ( (WORD)wIndex < (GLCONST_CHAR::wSCHOOLNUM-1) )	wIndex++;
			else												wIndex = 0;
			SelCharSchool ( wIndex );
		}
		break;
	};
}

void DxLobyStage::ShiftCharFace ( EMSHIFT emShift )
{
	const GLCONST_CHARCLASS &sCONST = GLCONST_CHAR::cCONSTCLASS[m_sCharNewInfo.m_emIndex];

	switch ( emShift )
	{
	case EM_PREV:
		{
			WORD wIndex = (WORD)m_sCharNewInfo.m_wFace;
			if ( wIndex > 0 )					wIndex--;
			else								wIndex = (WORD) (sCONST.dwHEADNUM_SELECT-1);

			SelCharFace ( wIndex );
		}
		break;

	case EM_NEXT:
		{
			WORD wIndex = (WORD)m_sCharNewInfo.m_wFace;
			if ( wIndex < WORD(sCONST.dwHEADNUM_SELECT-1) )	wIndex++;
			else											wIndex = 0;

			SelCharFace ( wIndex );
		}
		break;
	};
}

void DxLobyStage::ShiftCharHair ( EMSHIFT emShift )
{
	const GLCONST_CHARCLASS &sCONST = GLCONST_CHAR::cCONSTCLASS[m_sCharNewInfo.m_emIndex];

	switch ( emShift )
	{
	case EM_PREV:
		{
			WORD wIndex = (WORD)m_sCharNewInfo.m_wHair;
			if ( wIndex > 0 )					wIndex--;
			else								wIndex = (WORD) (sCONST.dwHAIRNUM_SELECT-1);

			WORD wHairColor = HAIRCOLOR::GetHairColor ( m_sCharNewInfo.m_emIndex, wIndex );

			SelCharHair ( wIndex );
			SelCharHairColor ( wHairColor );
		}
		break;

	case EM_NEXT:
		{
			WORD wIndex = (WORD)m_sCharNewInfo.m_wHair;
			if ( wIndex < WORD(sCONST.dwHAIRNUM_SELECT-1) )	wIndex++;
			else											wIndex = 0;

			WORD wHairColor = HAIRCOLOR::GetHairColor ( m_sCharNewInfo.m_emIndex, wIndex );

			SelCharHair ( wIndex );
			SelCharHairColor ( wHairColor );
		}
		break;
	};
}

void DxLobyStage::SelCharClass ( WORD wIndex )
{
	if ( wIndex > GLCI_NUM_8CLASS ) return;
	//	GASSERT(wIndex<(nClassMax+1));

	//	케릭터 선택.
	m_sCharNewInfo.m_emIndex = (EMCHARINDEX) wIndex;

	m_sCharNewInfo.m_wHair = 0;
	m_sCharNewInfo.m_wFace = 0;
	m_sCharNewInfo.m_wHairColor = (wIndex < GLCI_NUM_8CLASS)
		? HAIRCOLOR::GetHairColor ( m_sCharNewInfo.m_emIndex, 0 ) : 0;

	// 성별 설정
	if ( m_sCharNewInfo.m_emIndex != GLCI_NUM_8CLASS ){
		m_sCharNewInfo.m_wSex = (WORD)CharIndexToGender( m_sCharNewInfo.m_emIndex );
	}

	m_sCharNewInfo.m_fScaleRange = 1.0f;
}

void DxLobyStage::SelCharSchool ( WORD wIndex )
{
	//	학교 선택.
	GASSERT(wIndex<GLCONST_CHAR::wSCHOOLNUM);
	if ( wIndex >= 3 || wIndex >= GLCONST_CHAR::wSCHOOLNUM ) return;
	m_sCharNewInfo.m_wSchool = (WORD)wIndex;

	//	선택된 케릭터 클레스 리셋.
	SelCharClass( GLCI_NUM_8CLASS );

	m_sCharNewInfo.m_wHair = 0;
	m_sCharNewInfo.m_wFace = 0;
	m_sCharNewInfo.m_fScaleRange = 1.0f;
}

void  DxLobyStage::SetStyleStep( bool bStyle )
{
	m_CreatePointer.Cancel();
	// Do not index class/school defaults for an incomplete UI selection.
	m_bStyle = bStyle && m_sCharNewInfo.CHECKVALID() &&
		(m_sCharNewInfo.m_wSchool < 3) && (m_sCharNewInfo.m_wSchool < GLCONST_CHAR::wSCHOOLNUM);

	if ( m_bStyle )
	{
		SCHARINFO_LOBBY sCharInfo;
		sCharInfo.m_emClass = CharIndexToClass( m_sCharNewInfo.m_emIndex ); // 직업
		sCharInfo.m_wSchool = m_sCharNewInfo.m_wSchool; // 학원.
		sCharInfo.m_wHair = m_sCharNewInfo.m_wHair; // 헤어스타일
		sCharInfo.m_wFace = m_sCharNewInfo.m_wFace;
		sCharInfo.m_wHairColor = m_sCharNewInfo.m_wHairColor;
		sCharInfo.m_fScaleRange = m_sCharNewInfo.m_fScaleRange;

		SCHARDATA2& sCharData = GLCONST_CHAR::GET_CHAR_DATA2(m_sCharNewInfo.m_wSchool,m_sCharNewInfo.m_emIndex);

		sCharInfo.m_PutOnItems[SLOT_UPPER].Assign( sCharData.m_PutOnItems[SLOT_UPPER] );
		sCharInfo.m_PutOnItems[SLOT_LOWER].Assign( sCharData.m_PutOnItems[SLOT_LOWER] );
		sCharInfo.m_PutOnItems[SLOT_FOOT].Assign( sCharData.m_PutOnItems[SLOT_FOOT] );	
		sCharInfo.m_PutOnItems[SLOT_HAND].Assign( sCharData.m_PutOnItems[SLOT_HAND] );	
		sCharInfo.m_PutOnItems[SLOT_RHAND].Assign( sCharData.m_PutOnItems[SLOT_RHAND] );	
		sCharInfo.m_PutOnItems[SLOT_LHAND].Assign( sCharData.m_PutOnItems[SLOT_LHAND] );	
		sCharInfo.m_PutOnItems[SLOT_RHAND_S].Assign( sCharData.m_PutOnItems[SLOT_RHAND_S] );	
		sCharInfo.m_PutOnItems[SLOT_LHAND_S].Assign( sCharData.m_PutOnItems[SLOT_LHAND_S] );	

		if ( FAILED(m_NewCharSham.SetCharInfo( sCharInfo, FALSE )) )
        {
            // Never leave the previous class/gender visible after an asset-load failure.
            m_NewCharSham.ResetCharInfo();
            m_bStyle = false;
            CDebugSet::ToListView( "Cannot load creation preview: school=%u class=%u",
                m_sCharNewInfo.m_wSchool, (WORD)m_sCharNewInfo.m_emIndex );
            return;
        }

        UpdateCreatePreviewPlacement( true );

		InitRenderSkip();
	}
	else
	{
		m_NewCharSham.ResetCharInfo();
	}
}

void DxLobyStage::UpdateCreatePreviewPlacement( bool bResetDirection )
{
    if ( !m_bStyle || m_sCharNewInfo.m_wSchool >= 3 ) return;
    int nStation = CREATE_PREVIEW::Station( m_sCharNewInfo.m_emIndex );
    // Already-enabled additional classes may reuse the first display station.
    if ( !nStation ) nStation = 1;
    PLANDSKINOBJ actor = CREATE_PREVIEW::FindActor(
        m_LandCreate[m_sCharNewInfo.m_wSchool], m_sCharNewInfo.m_wSchool, nStation );
    if ( actor )
    {
        const D3DXMATRIX& world = actor->m_matWorld;
        m_NewCharSham.SetPosition( D3DXVECTOR3(world._41, world._42, world._43) );
        if ( bResetDirection )
        {
            // DxCharSham's unrotated forward is -Z, not +Z.
            const D3DXVECTOR3 forward(0.0f, 0.0f, -1.0f);
            D3DXVec3TransformNormal( &m_vDir, &forward, &world );
            m_vDir.y = 0.0f;
            if ( D3DXVec3LengthSq(&m_vDir) > 0.0001f ) D3DXVec3Normalize( &m_vDir, &m_vDir );
            else m_vDir = forward;
        }
    }
    else
    {
        // Original cha_select.wld fallback, which has no school display actors.
        m_NewCharSham.SetPosition( D3DXVECTOR3(-7.36f, 3.56f, -417.77f) );
        if ( bResetDirection ) m_vDir = D3DXVECTOR3(0.1f, 0.0f, 2.0f);
    }
}

void DxLobyStage::RotateChar( bool bLeft )
{
    RotateCreatePreviewYaw(bLeft ? -0.15f : 0.15f);
}

void DxLobyStage::RotateCreatePreviewYaw( float radians )
{
    if ( !m_bStyle ) return;
    // A yaw rotation works for every authored station, including a -Z facing actor.
    D3DXMATRIX rotation;
    D3DXMatrixRotationY( &rotation, radians );
    D3DXVECTOR3 direction;
    D3DXVec3TransformNormal( &direction, &m_vDir, &rotation );
    direction.y = 0.0f;
    if ( D3DXVec3LengthSq(&direction) > 0.0001f ) D3DXVec3Normalize( &m_vDir, &direction );
}

void DxLobyStage::ResetCreatePreviewView()
{
    if ( !m_bStyle || !m_NewCharSham.IsValidData() ) return;
    m_CreatePointer.Cancel();
    m_CreateCamera.ResetZoom();
    UpdateCreatePreviewPlacement(true);
    m_NewCharSham.SetDirection(m_vDir);
}

namespace
{
    bool ActivatePreviewCamera(DxCamAniMan* manager, char* name)
    {
        if (!manager) return false;
        DxCameraAni* camera=manager->FindCameraAni(name);
        if (!camera || !camera->m_pFromCamera) return false;
        if (camera->m_emCamera!=CAMERA_TFREE && camera->m_emCamera!=CAMERA_TTARGET) return false;
        if (camera->m_emCamera==CAMERA_TTARGET && !camera->m_pTargetCamera) return false;
        return SUCCEEDED(manager->ActiveCameraPos(name));
    }
}

void DxLobyStage::UpdateCreatePreviewCamera( float fElapsedTime )
{
    const WORD school=m_sCharNewInfo.m_wSchool;
    if (school>=3) { m_CreateCamera.Invalidate(); m_CreatePointer.Cancel(); return; }
    const bool preview=m_bStyle && m_NewCharSham.IsValidData();
    const int key=preview ? (int)m_sCharNewInfo.m_emIndex : -1;
    DxViewPort& viewport=DxViewPort::GetInstance();

    if (!m_CreateCamera.Matches(school,key))
    {
        m_CreatePointer.Cancel();
        int station=CREATE_PREVIEW::Station(m_sCharNewInfo.m_emIndex);
        if (!station) station=1;
        PLANDSKINOBJ actor=preview ? CREATE_PREVIEW::FindActor(m_LandCreate[school],school,station) : NULL;
        char* cameraName=preview ? (actor ? CREATE_PREVIEW::Camera(m_sCharNewInfo.m_emIndex) : "create_camera") : "main";
        DxCamAniMan* manager=m_LandCreate[school].GetCamAniMan();
        if (!ActivatePreviewCamera(manager,cameraName) &&
            !ActivatePreviewCamera(manager,"create_camera") && !ActivatePreviewCamera(manager,"main"))
        {
            m_CreateCamera.Invalidate();
            return;
        }

        D3DXVECTOR3 from,look,up;
        viewport.GetViewTrans(from,look,up);
        CREATE_PREVIEW::ViewPose pose;
        pose.from=CREATE_PREVIEW::ViewVector(from.x,from.y,from.z);
        pose.look=CREATE_PREVIEW::ViewVector(look.x,look.y,look.z);
        pose.up=CREATE_PREVIEW::ViewVector(up.x,up.y,up.z);
        // Authored bounds, not the player's height slider, define the fixed zoom anchor.
        D3DXVECTOR3 anchor=look;
        if (actor) anchor=(actor->m_vMin+actor->m_vMax)*0.5f;
        else if (preview) anchor=D3DXVECTOR3(-7.36f,12.56f,-417.77f);
        if (!m_CreateCamera.Select(school,key,pose,CREATE_PREVIEW::ViewVector(anchor.x,anchor.y,anchor.z)))
        {
            m_CreateCamera.Invalidate();
            return;
        }
    }

    COuterInterface& ui=COuterInterface::GetInstance();
    DxInputDevice& input=DxInputDevice::GetInstance();
    const HWND foreground=::GetForegroundWindow();
    const bool focused=foreground && m_hWnd &&
        (::GetAncestor(foreground,GA_ROOT)==::GetAncestor(m_hWnd,GA_ROOT));
    const bool allowed=preview && m_bUseInterface && !m_bRenderSkip && focused &&
        !::IsIconic(m_hWnd) && input.IsMouseInGameScreen(TRUE) && !ui.IsOnTheInterface() &&
        !ui.IsVisibleGroup(MODAL_WINDOW_OUTER) && !ui.IsVisibleGroup(WAIT_DISPLAY) &&
        !ui.IsExclusiveControl();
    const bool held=(::GetAsyncKeyState(VK_LBUTTON)&0x8000)!=0;
    int wheel=0;
    const float yaw=m_CreatePointer.Update(allowed,input.IsUpdatMouseState()!=FALSE,
        (input.GetMouseState(DXMOUSE_LEFT)&DXKEY_DOWN)!=0,held,
        input.GetMouseLocateX(),(int)m_d3dsdBackBuffer.Width,input.GetMouseMoveZ(),wheel);
    if (yaw!=0) RotateCreatePreviewYaw(yaw);
    if (wheel!=0) m_CreateCamera.Wheel(wheel);
    m_CreateCamera.Advance(fElapsedTime);

    const CREATE_PREVIEW::ViewPose& view=m_CreateCamera.Pose();
    D3DXVECTOR3 from(view.from.x,view.from.y,view.from.z);
    D3DXVECTOR3 look(view.look.x,view.look.y,view.look.z);
    D3DXVECTOR3 up(view.up.x,view.up.y,view.up.z);
    viewport.SetViewTrans(from,look,up);
}