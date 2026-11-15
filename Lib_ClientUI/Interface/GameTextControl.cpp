#include "StdAfx.h"
#include "./GameTextControl.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CGameTextMan& CGameTextMan::GetInstance()
{
	static CGameTextMan Instance;
	return Instance;
}

CGameTextMan::CGameTextMan ()
{
	memset( m_szPath, 0, sizeof( m_szPath ) );
}

CGameTextMan::~CGameTextMan ()
{
    Clear ( EM_GAME_WORD );
	Clear ( EM_GAME_IN_TEXT );
	Clear ( EM_GAME_EX_TEXT );
	Clear ( EM_SERVER_TEXT );
}

void CGameTextMan::Clear ( int nType )
{
	switch ( nType )
	{	
	case EM_GAME_WORD:		NS_TEXT_LOADER::ClearText ( m_GameWord.mapFlags );		return;
	case EM_GAME_IN_TEXT:	NS_TEXT_LOADER::ClearText ( m_GameInText.mapFlags );	return;
	case EM_GAME_EX_TEXT:	NS_TEXT_LOADER::ClearText ( m_GameExText.mapFlags );	return;
	case EM_SERVER_TEXT:	NS_TEXT_LOADER::ClearText ( m_ServerText.mapFlags );	return;
	}

	GASSERT ( 0 && "CGameTextMan::Clear() : ??????? ???? ???" );
}

BOOL CGameTextMan::LoadText ( const char* szFileName, int nType, BOOL bXML )
{
	CString strPath(m_szPath);
	strPath += szFileName;

	switch ( nType )
	{
	case EM_GAME_WORD:		return NS_TEXT_LOADER::LoadText( strPath.GetString(), SGAMEWORD::progVersion, m_GameWord.mapFlags, bXML );
	case EM_GAME_IN_TEXT:	return NS_TEXT_LOADER::LoadText( strPath.GetString(), SGAMEINTEXT::progVersion, m_GameInText.mapFlags, bXML );
	case EM_GAME_EX_TEXT:	return NS_TEXT_LOADER::LoadText( strPath.GetString(), SGAMEEXTEXT::progVersion, m_GameExText.mapFlags, bXML );
	case EM_SERVER_TEXT:	return NS_TEXT_LOADER::LoadText( strPath.GetString(), SSERVERTEXT::progVersion, m_ServerText.mapFlags, bXML, TRUE );
	}

	GASSERT ( 0 && "CGameTextMan::LoadText() : ??????? ???? ???" );
	return FALSE;
}

const CString & CGameTextMan::GetGameWord ( std::string strKey, int Index )
{
	return GetText ( strKey, Index, EM_GAME_WORD );
}

const CString & CGameTextMan::GetGameInText ( std::string strKey, int Index )
{
	return GetText ( strKey, Index, EM_GAME_IN_TEXT );
}

const CString & CGameTextMan::GetGameExText ( std::string strKey, int Index )
{
	return GetText ( strKey, Index, EM_GAME_EX_TEXT );
}

const CString & CGameTextMan::GetServerText ( std::string strKey, int nIndex )
{
	return GetText ( strKey, nIndex, EM_SERVER_TEXT );
}

const CString &	CGameTextMan::GetText ( std::string strKey, int Index, int nType )
{
	switch ( nType )
	{
	case EM_GAME_WORD:		return NS_TEXT_LOADER::GetText ( strKey, Index, m_GameWord.mapFlags );
	case EM_GAME_IN_TEXT:	return NS_TEXT_LOADER::GetText ( strKey, Index, m_GameInText.mapFlags );
	case EM_GAME_EX_TEXT:	return NS_TEXT_LOADER::GetText ( strKey, Index, m_GameExText.mapFlags );
	case EM_SERVER_TEXT:	return NS_TEXT_LOADER::GetText ( strKey, Index, m_ServerText.mapFlags );
	}

	GASSERT ( 0 && "CGameTextMan::GetText() : ??????? ???? ???" );

	static CString strEmpty; // MEMO : ?????? ?????? ?? ?????

	return strEmpty;
}

int	CGameTextMan::GetNumber ( std::string strKey, int Index, int nType )
{
	switch ( nType )
	{
	case EM_GAME_WORD:		return NS_TEXT_LOADER::GetNumber ( strKey, Index, m_GameWord.mapFlags );
	case EM_GAME_IN_TEXT:	return NS_TEXT_LOADER::GetNumber ( strKey, Index, m_GameInText.mapFlags );
	case EM_GAME_EX_TEXT:	return NS_TEXT_LOADER::GetNumber ( strKey, Index, m_GameExText.mapFlags );
	case EM_SERVER_TEXT:	return NS_TEXT_LOADER::GetNumber ( strKey, Index, m_ServerText.mapFlags );
	}

	GASSERT ( 0 && "CGameTextMan::GetNumber() : ??????? ???? ???" );
	return 0;
}

const char * ID2GAMEWORD( const char* szKeyword, int nIndex )
{
	return CGameTextMan::GetInstance().GetText( szKeyword, nIndex, CGameTextMan::EM_GAME_WORD );	
}

const char * ID2GAMEINTEXT( const char* szKeyword, int nIndex )
{
	return CGameTextMan::GetInstance().GetText( szKeyword, nIndex, CGameTextMan::EM_GAME_IN_TEXT );	
}

const char * ID2GAMEEXTEXT( const char* szKeyword, int nIndex )
{
	return CGameTextMan::GetInstance().GetText( szKeyword, nIndex, CGameTextMan::EM_GAME_EX_TEXT );	
}

const char * ID2SERVERTEXT( const char* szKeyword, int nIndex )
{
	return CGameTextMan::GetInstance().GetText( szKeyword, nIndex, CGameTextMan::EM_SERVER_TEXT );
}

static int SplitTabParams ( const char* pszParams, CString* pOut, int nMax )
{
	if ( !pszParams || !pOut || nMax <= 0 )	return 0;

	int nCount = 0;
	const char* pStart = pszParams;

	while ( *pStart && nCount < nMax )
	{
		const char* pTab = strchr( pStart, '\t' );
		if ( pTab )
		{
			pOut[nCount] = CString( pStart, (int)( pTab - pStart ) );
			pStart = pTab + 1;
			nCount++;
		}
		else
		{
			pOut[nCount] = pStart;
			nCount++;
			break;
		}
	}

	return nCount;
}

CString ResolveServerGeneralChatText ( const char* szTEXT )
{
	if ( !szTEXT || !szTEXT[0] )	return _T("");

	static const char PREFIX[] = "#INTEXT:";
	if ( strncmp( szTEXT, PREFIX, 8 ) != 0 )
		return CString( szTEXT );

	const char* pKeyStart = szTEXT + 8;
	const char* pHash = strchr( pKeyStart, '#' );
	if ( !pHash )	return CString( szTEXT );

	CString strKey( pKeyStart, (int)( pHash - pKeyStart ) );
	const CString& strFormat = CGameTextMan::GetInstance().GetGameInText(
		std::string( (LPCTSTR)strKey ), 0 );
	if ( strFormat.IsEmpty() )	return CString( szTEXT );

	CString arrParams[4];
	const int nParamCount = SplitTabParams( pHash + 1, arrParams, 4 );
	if ( nParamCount <= 0 )	return CString( szTEXT );

	CString strResult;

	if ( strKey == _T("GRINDING_UPGRADE_ANNOUNCE") && nParamCount >= 4 )
	{
		strResult.Format( strFormat, arrParams[0], arrParams[1], _ttoi( arrParams[2] ), arrParams[3] );
	}
	else if ( ( strKey == _T("ITEM_MIX_GLOBAL_FAIL") || strKey == _T("ITEM_MIX_GLOBAL_OK") ) && nParamCount >= 4 )
	{
		strResult.Format( strFormat, arrParams[0], arrParams[1], _ttoi( arrParams[2] ), (unsigned)_ttoi( arrParams[3] ) );
	}
	else if ( ( strKey == _T("NEW_CHAR_WELCOME") || strKey == _T("CHAR_MAX_LEVEL_ANNOUNCE") ) && nParamCount >= 3 )
	{
		strResult.Format( strFormat, arrParams[0], arrParams[1], arrParams[2] );
	}
	else if ( strKey == _T("GRINDING_ANTI_RESET_ANNOUNCE") && nParamCount >= 3 )
	{
		strResult.Format( strFormat, arrParams[0], arrParams[1], arrParams[2] );
	}

	if ( strResult.IsEmpty() )
		return CString( szTEXT );

	return strResult;
}

// Optional UI labels must not invoke the modal missing-key error path.
const char* CGameTextMan::FindGameInText(const char* key, const char* fallback)
{
    NS_TEXT_LOADER::STRFLAG_IT found=m_GameInText.mapFlags.find(key);
    if (found==m_GameInText.mapFlags.end() || !found->second || found->second->GetCount()==0)
        return fallback;
    const CString& value=found->second->GetAt(0);
    return value.IsEmpty() ? fallback : (const char*)value;
}