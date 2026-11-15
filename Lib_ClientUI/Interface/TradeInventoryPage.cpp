#include "StdAfx.h"
#include "ClientTradeTrace.h"
#include "TradeViewport.h"
#include "TradeInventoryPage.h"
#include "ItemSlotEx.h"
#include "BasicScrollBarEx.h"
#include "./BasicScrollThumbFrame.h"
#include "GLGaeaClient.h"
#include "GLInventory.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

const int CTradeInventoryPage::nSTARTLINE = 0;
const int CTradeInventoryPage::nOUTOFRANGE = -1;

CTradeInventoryPage::CTradeInventoryPage () :
	m_pScrollBar ( NULL ),
	m_nONE_VIEW_SLOT ( nONE_VIEW_SLOT_DEFAULT ),
	m_nCurPos ( -1 )
{
	SecureZeroMemory ( m_pItemSlotArray, sizeof( m_pItemSlotArray ) );
	SecureZeroMemory ( m_pItemSlotArrayDummy, sizeof( m_pItemSlotArrayDummy ) );
}

CTradeInventoryPage::~CTradeInventoryPage ()
{
}

CUIControl*	CTradeInventoryPage::CreateControl ( const char* szControl )
{
	CUIControl* pControl = new CUIControl;
	pControl->CreateSub ( this, szControl );
	RegisterControl ( pControl );

	return pControl;
}

void CTradeInventoryPage::CreateSubControl ()
{
	CString strSlotKeyword[nMAX_ONE_VIEW_SLOT] =
	{
		"TRADEINVENTORYSLOT_ITEM_SLOT0",
		"TRADEINVENTORYSLOT_ITEM_SLOT1",
		"TRADEINVENTORYSLOT_ITEM_SLOT2",
		"TRADEINVENTORYSLOT_ITEM_SLOT3",
		"TRADEINVENTORYSLOT_ITEM_SLOT4",
		"TRADEINVENTORYSLOT_ITEM_SLOT5",
		"TRADEINVENTORYSLOT_ITEM_SLOT6",
		"TRADEINVENTORYSLOT_ITEM_SLOT7",
		"TRADEINVENTORYSLOT_ITEM_SLOT8",
		"TRADEINVENTORYSLOT_ITEM_SLOT9"
	};

	//	???? ????
	for ( int i = 0; i < nMAX_ONE_VIEW_SLOT; i++ )
	{
		m_pItemSlotArrayDummy[i] = CreateControl ( strSlotKeyword[i].GetString () );
	}
	
	//	???? ??????
	for ( int i = 0; i < EM_INVEN_TOTAL_SIZE_Y; i++ )
	{
		m_pItemSlotArray[i] = CreateItemSlot ( strSlotKeyword[0], ITEM_SLOT0 + i );
	}
	
	{	//	????????
		m_pScrollBar = new CBasicScrollBarEx;
		m_pScrollBar->CreateSub ( this, "BASIC_SCROLLBAR", UI_FLAG_RIGHT | UI_FLAG_YSIZE );
		m_pScrollBar->CreateBaseScrollBar ( "TRADEINVENTORY_PAGE_SCROLL" );
		m_pScrollBar->GetThumbFrame()->SetState ( EM_INVEN_TOTAL_SIZE_Y, m_nONE_VIEW_SLOT );
		RegisterControl ( m_pScrollBar );
	}

	SetItemSlotRender ( nSTARTLINE, m_nONE_VIEW_SLOT );
}

void CTradeInventoryPage::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	ClientTradeTrace::DetailScope childTrace(ClientTradeTrace::InDetail(),"CTradeInventoryPage::Update", (DWORD)this, (DWORD)m_pScrollBar, m_nONE_VIEW_SLOT, m_nCurPos);
	SetItemIndex ( nOUTOFRANGE, nOUTOFRANGE );
	{ ClientTradeTrace::DetailScope groupTrace(ClientTradeTrace::InDetail(),"TradeInventoryPage::group-update"); CUIGroup::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl ); }

	//	NOTE
	//		????/???? ????
	UpdateBLOCK ();

	if ( m_pScrollBar )
	{
		CBasicScrollThumbFrame* pThumbFrame = m_pScrollBar->GetThumbFrame ();
		ClientTradeTrace::DetailScope scrollTrace(ClientTradeTrace::InDetail(),"TradeInventoryPage::scroll-state",(DWORD)pThumbFrame);
		if ( !pThumbFrame ) return;
		const int nTotal = EM_INVEN_TOTAL_SIZE_Y;
		const int nViewPerPage = TradeViewport::Rows(m_nONE_VIEW_SLOT,nMAX_ONE_VIEW_SLOT);
		m_nONE_VIEW_SLOT = nViewPerPage;
		const bool changed = pThumbFrame->GetTotal()!=nTotal || pThumbFrame->GetViewPerPage()!=nViewPerPage;
		if ( changed ) pThumbFrame->SetState(nTotal,nViewPerPage);
		const int nCurPos = TradeViewport::Start(pThumbFrame->GetPercent(),nTotal,nViewPerPage);
		if ( !changed && m_nCurPos == nCurPos ) return;
		m_nCurPos = nCurPos;
		ResetAllItemSlotRender(nTotal);
		SetItemSlotRender(nCurPos,nCurPos+nViewPerPage);
	}
}

void CTradeInventoryPage::ResetAllItemSlotRender ( int nTotal )
{
	ClientTradeTrace::DetailScope childTrace(ClientTradeTrace::InDetail(),"CTradeInventoryPage::ResetAllItemSlotRender", nTotal);
	if ( nTotal < 0 ) return ;
	if ( nTotal > EM_INVEN_TOTAL_SIZE_Y ) nTotal=EM_INVEN_TOTAL_SIZE_Y;

	for ( int i = 0; i < nTotal; i++ )
	{
		CItemSlot* pItemSlot = m_pItemSlotArray[i];
		if ( pItemSlot )
		{
			pItemSlot->SetVisibleSingle ( FALSE );
		}
	}
}

void CTradeInventoryPage::SetItemSlotRender ( int nStartIndex, int nTotal )
{
	ClientTradeTrace::DetailScope childTrace(ClientTradeTrace::InDetail(),"CTradeInventoryPage::SetItemSlotRender", nStartIndex, nTotal);
	if ( nTotal < 0 ) return ;
	if ( nStartIndex<0 || nStartIndex>=EM_INVEN_TOTAL_SIZE_Y ) return;
	nTotal=TradeViewport::End(nStartIndex,nTotal,EM_INVEN_TOTAL_SIZE_Y,nMAX_ONE_VIEW_SLOT);

	const UIRECT& rcParentPos = GetGlobalPos ();

	for ( int i = nStartIndex; i < nTotal; i++ )
	{
		ClientTradeTrace::DetailScope renderTrace(ClientTradeTrace::InDetail(),"TradeInventoryPage::render-row",i,nStartIndex,nTotal);
		CItemSlotEx* pItemSlot = m_pItemSlotArray[i];
		if ( pItemSlot )
		{
			int nAbsoluteIndex = i - nStartIndex;

			CUIControl* pDummyControl = m_pItemSlotArrayDummy[nAbsoluteIndex];			
			ClientTradeTrace::DetailScope dummyTrace(ClientTradeTrace::InDetail(),"TradeInventoryPage::dummy-control",nAbsoluteIndex,(DWORD)pDummyControl,(DWORD)pItemSlot);
			if ( !pDummyControl ) { pItemSlot->SetVisibleSingle(FALSE); continue; }
			const UIRECT& rcSlotPos = pDummyControl->GetGlobalPos ();
			const UIRECT& rcSlotLocalPos = pDummyControl->GetLocalPos ();

			pItemSlot->SetLocalPos ( rcSlotLocalPos );
			pItemSlot->SetGlobalPos ( rcSlotPos );

			pItemSlot->SetVisibleSingle ( TRUE );
		}
	}
}

CItemSlotEx* CTradeInventoryPage::CreateItemSlot ( CString strKeyword, UIGUID ControlID )
{
	CItemSlotEx* pItemSlot = new CItemSlotEx;
	pItemSlot->CreateSub ( this, strKeyword.GetString (), UI_FLAG_DEFAULT, ControlID );
	pItemSlot->CreateSubTradeInventory ( EM_INVENSIZE_X );
	RegisterControl ( pItemSlot );

	return pItemSlot;
}



void CTradeInventoryPage::SetItemIndex ( int nPosX, int nPosY )
{
	m_nPosX = nPosX;
	m_nPosY = nPosY;
}

void CTradeInventoryPage::GetItemIndex ( int* pnPosX, int* pnPosY )
{
	*pnPosX = m_nPosX;
	*pnPosY = m_nPosY;
}

void CTradeInventoryPage::TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg )
{
	ClientTradeTrace::DetailScope childTrace(ClientTradeTrace::InDetail(),"CTradeInventoryPage::TranslateUIMessage", ControlID, dwMsg);
	if ( ITEM_SLOT0 <= ControlID && ControlID < ITEM_SLOT_END )
	{
		if ( CHECK_MOUSE_IN ( dwMsg ) )
		{
			const int nPosY = ControlID - ITEM_SLOT0;
			CItemSlot* pSlot = m_pItemSlotArray[nPosY];
			const int nPosX = pSlot->GetItemIndex ();

			if ( nPosY < 0 || nPosX < 0 ) return ;

			SetItemIndex ( nPosX, nPosY );
		}
	}
}

void CTradeInventoryPage::LoadItem ( SINVENITEM& ref_InvenItem )
{	
	int nPosX = ref_InvenItem.wPosX;
	int nPosY = ref_InvenItem.wPosY;
	m_pItemSlotArray[nPosY]->SetItemImage ( nPosX, ref_InvenItem );
}

void CTradeInventoryPage::UnLoadItemPage ()
{
	for ( int y = 0; y < EM_INVEN_TOTAL_SIZE_Y; y++ )
	{		
		for ( int x = 0; x < EM_INVENSIZE_X; x++ )
		{
			UnLoadItem ( x, y );
		}
	}
}

SINVENITEM& CTradeInventoryPage::GetItem ( int nPosX, int nPosY )
{
	ClientTradeTrace::DetailScope childTrace(ClientTradeTrace::InDetail(),"CTradeInventoryPage::GetItem", nPosX, nPosY);
	return m_pItemSlotArray[nPosY]->GetItemImage ( nPosX );
}

void CTradeInventoryPage::UnLoadItem ( int nPosX, int nPosY )
{
	m_pItemSlotArray[nPosY]->ResetItemImage ( nPosX );
}

void CTradeInventoryPage::LoadItemPage ( GLInventory &ItemData )
{
	const bool detail=ClientTradeTrace::FirstPass(this,1);
	ClientTradeTrace::DetailScope pageTrace(detail,"CTradeInventoryPage::LoadItemPage",(DWORD)this);
	GLInventory::CELL_MAP *pItemList = ItemData.GetItemList();

	if ( pItemList->size () > (EM_INVENSIZE_X * EM_INVEN_TOTAL_SIZE_Y) )
	{
		GASSERT ( 0 && "?????????? ??????????, ???????????? ??????." );
		return ;
	}


	{	//	????

		GLInventory::CELL_MAP_ITER iter = pItemList->begin();
		GLInventory::CELL_MAP_ITER iter_end = pItemList->end();

		for ( WORD y = 0; y < EM_INVEN_TOTAL_SIZE_Y; y++ )
		{
			for ( WORD x = 0; x < EM_INVENSIZE_X; x++ )
			{
				ClientTradeTrace::DetailScope cellTrace(detail,"CTradeInventoryPage::clear-cell",x,y,(DWORD)m_pItemSlotArray[y]);
				SINVENITEM& ref_InvenItem = GetItem ( x, y );
				if ( ref_InvenItem.sItemCustom.sNativeID != NATIVEID_NULL() )
				{
					GLInventory::CELL_KEY foundkey ( x, y );
					GLInventory::CELL_MAP_ITER found = pItemList->find ( foundkey );
					if ( found == iter_end )
					{
						UnLoadItem ( x, y );
					}
				}
			}
		}
	}

	{	//	????
		GLInventory::CELL_MAP_ITER iter = pItemList->begin();
		GLInventory::CELL_MAP_ITER iter_end = pItemList->end();

		for ( ; iter!=iter_end; ++iter )
		{
			SINVENITEM* pInvenItem = (*iter).second;
			ClientTradeTrace::DetailScope pointerTrace(detail,"CTradeInventoryPage::read-item-pointer",(DWORD)pInvenItem);
			ClientTradeTrace::DetailScope itemTrace(detail,"CTradeInventoryPage::item-id-count-x-y",pInvenItem->sItemCustom.sNativeID.dwID,pInvenItem->sItemCustom.wTurnNum,pInvenItem->wPosX,pInvenItem->wPosY);
			SINVENITEM& ref_InvenItemOld = GetItem ( pInvenItem->wPosX, pInvenItem->wPosY );
			if ( *pInvenItem != ref_InvenItemOld )
			{
				ClientTradeTrace::DetailScope imageTrace(detail,"CTradeInventoryPage::SetItemImage",pInvenItem->sItemCustom.sNativeID.dwID,pInvenItem->wPosX,pInvenItem->wPosY);
				LoadItem ( *pInvenItem );
			}	
		}
	}
}

void  CTradeInventoryPage::UpdateFlipItem ( GLInventory& ref_TradeInventory )
{
	GLInventory::CELL_MAP_ITER iter = ref_TradeInventory.GetItemList()->begin();
	GLInventory::CELL_MAP_ITER iter_end = ref_TradeInventory.GetItemList()->end();

	ResetAllFlipItem ();
	for ( ; iter != iter_end; iter++ )
	{
		SINVENITEM* pInvenItem = (*iter).second;
		if ( pInvenItem )
		{
			int nPosX = pInvenItem->wBackX;
			int nPosY = pInvenItem->wBackY;
			m_pItemSlotArray[nPosY]->SetFlipItem ( nPosX, TRUE );
		}
	}
}

void CTradeInventoryPage::ResetAllFlipItem ()
{
	for ( WORD y = 0; y < EM_INVEN_TOTAL_SIZE_Y; y++ )
	{
		for ( WORD x = 0; x < EM_INVENSIZE_X; x++ )
		{
			m_pItemSlotArray[y]->SetFlipItem ( x, FALSE );
		}
	}
}

void CTradeInventoryPage::UpdateBLOCK ()
{
	ClientTradeTrace::DetailScope childTrace(ClientTradeTrace::InDetail(),"CTradeInventoryPage::UpdateBLOCK", (DWORD)this);
	const WORD& wAddINVENLINE = GLGaeaClient::GetInstance().GetCharacter()->GetOnINVENLINE();
	int nUSABLE_INVENLINE = EM_INVEN_DEF_SIZE_Y + wAddINVENLINE;

	if ( EM_INVEN_TOTAL_SIZE_Y < nUSABLE_INVENLINE )
	{		
		GASSERT ( 0 && "?????? ??????????." );

		nUSABLE_INVENLINE = EM_INVEN_TOTAL_SIZE_Y;
	}
	
	//	???? ????
	for ( int i = 0; i < nUSABLE_INVENLINE; i++ )
		m_pItemSlotArray[i]->ResetBLOCK ();

	//	???? ??????
	for ( int i = nUSABLE_INVENLINE; i < EM_INVEN_TOTAL_SIZE_Y; i++ )
		m_pItemSlotArray[i]->SetBLOCK ();
}

void CTradeInventoryPage::SetOneViewSlot ( const int& nMAX_ONE_VIEW )
{
	m_nONE_VIEW_SLOT = TradeViewport::Rows(nMAX_ONE_VIEW,nMAX_ONE_VIEW_SLOT);
	m_nCurPos = -1;
	if ( m_pScrollBar && m_pScrollBar->GetThumbFrame() )
		 m_pScrollBar->GetThumbFrame()->SetState ( EM_INVEN_TOTAL_SIZE_Y, m_nONE_VIEW_SLOT );
}