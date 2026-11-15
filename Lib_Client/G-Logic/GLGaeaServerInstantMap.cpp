#include "stdafx.h"
#include "Psapi.h"
#pragma comment( lib, "Psapi.lib" )
#include "tbb/task_scheduler_init.h"
#include "tbb/blocked_range.h"
#include "tbb/parallel_for.h"
#include "./GLGaeaServer.h"
#include "s_CSystemInfo.h"

#include "StringFormat.h"

const HRESULT _CheckPhysicalMemory ( void )
{
	SERVER_UTIL::CSystemInfo SysInfo;

	const unsigned int nAvailablePhysicalMemory =
		static_cast< unsigned int >( SysInfo.GetMemoryPhysicalTotal() / 1048576 ); // 1048576 = 1024 * 1024;
	const unsigned int nMemoryUsagePercent =
		static_cast< unsigned int >( SysInfo.GetMemoryUsagePercent() );
	const unsigned int nMemoryWorkingSet =
		static_cast< unsigned int >( SysInfo.getMemoryWorkingSet() );

	if ( MAX_ALLOW_MEMORY_CREATE_INSTANTMAP < nMemoryWorkingSet )
	{
		//sc::writeLogWarn( sc::string::format(
		//	"[ Instance Log ] [ Cannot create an instantMap: WorkingSet size(%1% MB) is too big !! ]",
		//	nMemoryWorkingSet ) );

		CONSOLEMSG_WRITE( sc::string::format(
			"[ Instance Log ] [ Cannot create an instantMap: WorkingSet size(%1% MB) is too big !! ]",
			nMemoryWorkingSet ).c_str() );

		return E_OUTOFMEMORY;
	}
	else
	{
		// 여유 물리 메모리가 100 MB 이하일 경우 인던 생성에 실패한다;
		if ( nAvailablePhysicalMemory <= 100 )
		{
			//sc::writeLogWarn( sc::string::format(
			//	"[ Instance Log ] [ Cannot create an instantMap: More memory is required: only %1% (MB) is available !! ]",
			//	nAvailablePhysicalMemory ) );

			CONSOLEMSG_WRITE( sc::string::format(
				"[ Instance Log ] [ Cannot create an instantMap: More memory is required: only %1% (MB) is available !! ]",
				nAvailablePhysicalMemory ).c_str() );

			return E_FAIL;
		}

		// 물리 메모리 사용량이 95% 이상일 경우 인던 생성에 실패한다;
		if ( 95 <= nMemoryUsagePercent )
		{
			//sc::writeLogWarn( sc::string::format(
			//	"[ Instance Log ] [ Cannot create an instantMap: More memory is required: %1%%% of physical memory is in use !! ]",
			//	nMemoryUsagePercent ) );
			CONSOLEMSG_WRITE( sc::string::format(
				"[ Instance Log ] [ Cannot create an instantMap: More memory is required: %1%%% of physical memory is in use !! ]",
				nMemoryUsagePercent ).c_str() );

			return E_FAIL;
		}
	}

	return S_OK;
}

HRESULT GLGaeaServer::CreateInstantMap( SNATIVEID sDestMapID, SNATIVEID sInstantMapID, DWORD dwGaeaID, DWORD dwPartyID )
{
	HRESULT hr = _CheckPhysicalMemory();
	if ( FAILED( hr ) )
	{
		if ( E_OUTOFMEMORY == hr )
		{
		}
		return hr;
	}

	const SNATIVEID& _mapID( sDestMapID );  
    SMAPNODE* pMapNode(FindMapNode(_mapID));
    if ( pMapNode == NULL )
		return E_FAIL;

	GLLandMan* const pBaseLandMan( GetInstantMapByMapID(_mapID) );
    if ( pBaseLandMan == NULL )
        return E_FAIL;

	GLLandMan *pSrcLandMan = /*new GLLandMan;*/NEW_GLLANDMAN();

	SMAPNODE smap_node;
	smap_node = *pMapNode;
	smap_node.sLEVEL_REQUIRE  = pMapNode->sLEVEL_REQUIRE;
	smap_node.sLEVEL_ETC_FUNC = pMapNode->sLEVEL_ETC_FUNC;
	smap_node.sNativeID = sInstantMapID;
	BOOL bInsert = InsertMapList( smap_node );
	if ( bInsert )
	{
		m_vecInstantMapId.push_back( sInstantMapID.dwID );


		pSrcLandMan->SetMapID ( sInstantMapID, pMapNode->bPeaceZone!=FALSE, pMapNode->bPKZone==TRUE );
		pSrcLandMan->SetInstantMap( TRUE, dwGaeaID, dwPartyID );
		if( !pSrcLandMan->LoadFileForInstantMap( pSrcLandMan, pBaseLandMan ) ) return E_FAIL;

		InsertMap ( pSrcLandMan );
		CDebugSet::ToFileWithTime( "instancemap.txt", "[INFO FIELD]InstanceMap insert mapslist[%d~%d]", 
			sInstantMapID.wMainID, sInstantMapID.wSubID );

		CONSOLEMSG_WRITE( "[INFO FIELD]InstanceMap insert mapslist[%d~%d]", 
			sInstantMapID.wMainID, sInstantMapID.wSubID );

		SERVER_UTIL::CSystemInfo SysInfo;
		DWORD dwPhysicalMemAvailMB		= static_cast<DWORD> (SysInfo.GetMemoryPhysicalAvail() / 1048576); // 1048576 = 1024 * 1024
		DWORD dwPhysicalMemUsePercent	= SysInfo.GetMemoryUsagePercent();

		CONSOLEMSG_WRITE ( "------------------ Crow Pool Log ------------------" );
		CONSOLEMSG_WRITE ( sc::string::format( "Crow Data Size : %1%", sizeof( GLCrow ) ).c_str() );
		//CONSOLEMSG_WRITE ( sc::string::format( "Crow Count : %1%", GetCrowPool_MaxSize() ).c_str() );
		CONSOLEMSG_WRITE ( sc::string::format( "Available Physical Memory is: %1% (MB), %2%%%", dwPhysicalMemAvailMB, ( 100 - dwPhysicalMemUsePercent ) ).c_str() );
		CONSOLEMSG_WRITE ( "---------------------------------------------------" );
	}
	else
	{
		CDebugSet::ToFileWithTime( "instancemap.txt", "[INFO FIELD]InstanceMap insert to mapslist failed[%d~%d]", 
			sInstantMapID.wMainID, sInstantMapID.wSubID );

		CONSOLEMSG_WRITE( "[INFO FIELD]InstanceMap insert to mapslist failed[%d~%d]", 
			sInstantMapID.wMainID, sInstantMapID.wSubID );

		RELEASE_GLLANDMAN( pSrcLandMan );

		return E_FAIL;
	}
	
	return S_OK;

}


void GLGaeaServer::DeleteInstantMap( const DWORD i )
{
	GLMSG::SNETREQ_CREATE_INSTANT_MAP_DEL NetMsg;

	GLLandMan* pLanMan = m_vecLandMan[i];
	if ( NULL == pLanMan ) return;

	SNATIVEID sMapID = pLanMan->GetMapID();
	VEC_LANDMAN_ITER	   iter		  = std::find( m_vecLandMan.begin(), m_vecLandMan.end(), pLanMan );
	VEC_INSTANT_MAPID_ITER MapID_iter = std::find( m_vecInstantMapId.begin(), m_vecInstantMapId.end(), sMapID.dwID );
	if( iter == m_vecLandMan.end() ) return;
	if( MapID_iter != m_vecInstantMapId.end()  ) m_vecInstantMapId.erase(MapID_iter);

	m_vecLandMan.erase(iter);
	m_pLandMan[sMapID.wMainID][sMapID.wSubID] = NULL;

	RELEASE_GLLANDMAN( pLanMan );

	NetMsg.sInstantMapID = sMapID;

	CDebugSet::ToFileWithTime( "instancemap.txt", "[INFO FIELD]Delete Instant Map! Instant Map ID [%d][%d]", 
		NetMsg.sInstantMapID.wMainID,  NetMsg.sInstantMapID.wSubID );

	CONSOLEMSG_WRITE( "[INFO FIELD]Delete Instant Map! Instant Map ID [%d][%d]", 
		NetMsg.sInstantMapID.wMainID,  NetMsg.sInstantMapID.wSubID );

	BOOL bErase = EraseMapList( sMapID );
	if ( !bErase )
	{
		CDebugSet::ToFileWithTime( "instancemap.txt", "[INFO FIELD]InstanceMap erase to mapslist failed[%d~%d]", 
		sMapID.wMainID, sMapID.wSubID );

		CONSOLEMSG_WRITE( "[INFO FIELD]InstanceMap erase to mapslist failed[%d~%d]", 
		sMapID.wMainID, sMapID.wSubID );
	}
	else
	{
		CDebugSet::ToFileWithTime( "instancemap.txt", "[INFO FIELD]InstanceMap erase to mapslist[%d~%d]", 
		sMapID.wMainID, sMapID.wSubID );

		CONSOLEMSG_WRITE( "[INFO FIELD]InstanceMap erase to mapslist[%d~%d]", 
		sMapID.wMainID, sMapID.wSubID );
	}

	// Acknowledge only after both the physical room and map-list entry are gone.
	SENDTOAGENT ( (LPVOID) &NetMsg );
}