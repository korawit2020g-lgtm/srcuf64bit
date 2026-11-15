#include "StdAfx.h"
#include "GLGaeaClient.h"
#include "GLSkill.h"

#include "PlayerKillDisplay.h"
#include "PlayerKillSlot.h"


#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CPlayerKillDisplay::CPlayerKillDisplay () 
{
	memset ( m_pKillSlot, 0, sizeof ( CPlayerKillSlot* ) * PLAYERKILL_FEED_SIZE );
}

CPlayerKillDisplay::~CPlayerKillDisplay ()
{
}

void CPlayerKillDisplay::CreateSubControl ()
{	
	CString strTemp;
	for( int i=0;i<PLAYERKILL_FEED_SIZE;i++)
	{
		strTemp.Format ( "PLAYERKILL_SLOT_%d",i); 
		m_pKillSlot[i] = CreateKillSlot ( strTemp );
	}
	//m_pKillSlot->Init( 5,0,"Killer",1,2,"0123456789ABCDE",6.0f);
}

CPlayerKillSlot* CPlayerKillDisplay::CreateKillSlot ( CString strKeyword )
{
	CPlayerKillSlot* pKillSlot = new CPlayerKillSlot;
	pKillSlot->CreateSub ( this, strKeyword.GetString () );
	pKillSlot->CreateSubControl ();
	RegisterControl ( pKillSlot );
	return pKillSlot;
}

void CPlayerKillDisplay::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	if ( !IsVisible () ) return ;

	GLCharacter* const pCharacter = GLGaeaClient::GetInstance().GetCharacter();
	if ( !pCharacter ) return;

	for ( int i = 0; i < PLAYERKILL_FEED_SIZE; i++ )
	{
		m_pKillSlot[i]->SetVisibleSingle( FALSE );

		const SPLAYER_KILL_FEED& sKILLFEED = pCharacter->m_sPLAYER_KILL[i];
		if( sKILLFEED.m_dwID == -1 )		
		{
			continue;
		}

		if( m_pKillSlot[i] )	
		{
			m_pKillSlot[i]->Init( sKILLFEED );
			m_pKillSlot[i]->SetVisibleSingle( TRUE );
		}
	}


	CUIGroup::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );	
}