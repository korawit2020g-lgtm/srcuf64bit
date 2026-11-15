#include "stdafx.h"
#include "./RANPARAM.h"

#include "Shlwapi.h"

#include "../Lib_Engine/Common/Rijndael.h"
#include "../Lib_Engine/Common/IniLoader.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace RANPARAM
{
	std::string			strOptionFile		= "";
	
	BOOL LOAD_GAMEOPTION( const TCHAR *szRootPath, bool bServer )
	{
		strOptionFile = szRootPath;
		strOptionFile += "\\option.ini";

		if ( !PathFileExists( strOptionFile.c_str() ) )
		{
			return FALSE;
		}

		CIniLoader cFILE;

		if( !cFILE.open( strOptionFile, true) )
		{
			return FALSE;
		}

		// param.ini use not error msg box
		cFILE.SetUseErrorMsgBox( FALSE );

#ifndef KR_PARAM
		{
			if( !bServer )
			{
				//#ifndef TW_PARAM
				//	cFILE.getflag( "GAME OPTION", "bSAVE_USERID", 0, 1, bSAVE_USERID );
				//	if ( bSAVE_USERID )
				//#endif
				{
					cFILE.getflag( "GAME OPTION", "strENC_USERID", 0, 1, strENC_USERID );
					if ( strIDNULL == strENC_USERID )	strENC_USERID = "";
				}
			}
			//cFILE.getflag ( "GAME OPTION", "bDISP_CONSOLE", 0, 1, bDISP_CONSOLE );
			//cFILE.getflag ( "GAME OPTION", "bDISP_FPS", 0, 1, bDISP_FPS );
		}
#endif

		cFILE.getflag( "GAME OPTION", "nChinaRegion", 0, 1, nChinaRegion );

		{
			cFILE.getflag ( "SCREEN OPTION", "bCHECKWHQL", 0, 1, bCHECKWHQL );
			cFILE.getflag ( "SCREEN OPTION", "dwScrWidth", 0, 1, dwScrWidth );
			cFILE.getflag ( "SCREEN OPTION", "dwScrHeight", 0, 1, dwScrHeight );
			int nTEMP(0);
			cFILE.getflag ( "SCREEN OPTION", "emScrFormat", 0, 1, nTEMP );
			emScrFormat = (EMSCREEN_FORMAT) nTEMP;
			cFILE.getflag ( "SCREEN OPTION", "uScrRefreshHz", 0, 1, uScrRefreshHz );
			cFILE.getflag ( "SCREEN OPTION", "bScrWindowed", 0, 1, bScrWindowed );
			cFILE.getflag ( "SCREEN OPTION", "bScrWndFullSize", 0, 1, bScrWndFullSize );
			cFILE.getflag ( "SCREEN OPTION", "bGameCursor", 0, 1, bGameCursor );
		}

		{
			cFILE.getflag ( "SOUND OPTION", "b3D_SOUND", 0, 1, b3D_SOUND );
			cFILE.getflag ( "SOUND OPTION", "nSndSfx", 0, 1, nSndSfx );
			cFILE.getflag ( "SOUND OPTION", "nSndMap", 0, 1, nSndMap );
			cFILE.getflag ( "SOUND OPTION", "nSndMusic", 0, 1, nSndMusic );
			cFILE.getflag ( "SOUND OPTION", "dw3DAlgorithm", 0, 1, dw3DAlgorithm );
			cFILE.getflag ( "SOUND OPTION", "dwSndBufferSize", 0, 1, dwSndBufferSize );
			cFILE.getflag ( "SOUND OPTION", "bSndMuteSfx", 0, 1, bSndMuteSfx );
			cFILE.getflag ( "SOUND OPTION", "bSndMuteMap", 0, 1, bSndMuteMap );
			cFILE.getflag ( "SOUND OPTION", "bSndMuteMusic", 0, 1, bSndMuteMusic );
		}

		{
			cFILE.getflag ( "GRAPHIC OPTION", "dwVideoLevel", 0, 1, dwVideoLevel );
			cFILE.getflag ( "GRAPHIC OPTION", "dwShadowChar", 0, 1, dwShadowChar );
			cFILE.getflag ( "GRAPHIC OPTION", "bBuff", 0, 1, bBuff );
			cFILE.getflag ( "GRAPHIC OPTION", "bShadowLand", 0, 1, bShadowLand );
			cFILE.getflag ( "GRAPHIC OPTION", "bRealReflect", 0, 1, bRealReflect );
			cFILE.getflag ( "GRAPHIC OPTION", "bRefract", 0, 1, bRefract );
			cFILE.getflag ( "GRAPHIC OPTION", "bGlow", 0, 1, bGlow );
			cFILE.getflag ( "GRAPHIC OPTION", "bPost", 0, 1, bPost );
			cFILE.getflag ( "GRAPHIC OPTION", "bFrameLimit", 0, 1, bFrameLimit );
			cFILE.getflag ( "GRAPHIC OPTION", "dwSkinDetail", 0, 1, dwSkinDetail );
			cFILE.getflag ( "GRAPHIC OPTION", "dwFogRange", 0, 1, dwFogRange );
			cFILE.getflag ( "GRAPHIC OPTION", "bBUFF_SFX", 0, 1, bBUFF_SFX );
			cFILE.getflag ( "GRAPHIC OPTION", "bEMOTICON", 0, 1, bEMOTICON );
			cFILE.getflag ( "GRAPHIC OPTION", "strFontType", 0, 1, strFontType );
			cFILE.getflag ( "GRAPHIC OPTION", "bClickEffect", 0, 1, bClickEffect );
			cFILE.getflag ( "GRAPHIC OPTION", "bTargetEffect", 0, 1, bTargetEffect );
			cFILE.getflag ( "GRAPHIC OPTION", "bMineEffect", 0, 1, bMineEffect );
			cFILE.getflag ( "GRAPHIC OPTION", "dwTextureFilter", 0, 1, dwTextureFilter );
			cFILE.getflag ( "GRAPHIC OPTION", "bCharacterSimple", 0, 1, bCharacterSimple );	/*character simple, Juver, 2017/10/01 */
			cFILE.getflag ( "GRAPHIC OPTION", "nCharacterSimpleMode", 0, 1, nCharacterSimpleMode );	/*ufdev simple guild*/
			if ( nCharacterSimpleMode < 0 || nCharacterSimpleMode > 2 )	nCharacterSimpleMode = 0;	/*ufdev simple guild*/
			if ( nCharacterSimpleMode == 0 && bCharacterSimple )	nCharacterSimpleMode = 1;	/*ufdev simple guild*/
			bCharacterSimple = (nCharacterSimpleMode != 0);	/*ufdev simple guild*/
			cFILE.getflag ( "GRAPHIC OPTION", "bHideSkillEffect", 0, 1, bHideSkillEffect );	/*skill effect setting, Juver, 2017/10/01 */
			cFILE.getflag ( "GRAPHIC OPTION", "bHideDeadBody", 0, 1, bHideDeadBody );		/*dmk14 hide dead body*/
			/* 8-7-23 MMR System - ufdev */
			cFILE.getflag ( "GRAPHIC OPTION", "bShowMMRBadge", 0, 1, bShowMMRBadge );		/*dmk14 hide dead body*/
			/*Hide damage For juver Xcode 2025/04/24 */
			cFILE.getflag ( "GRAPHIC OPTION", "bHideDamageDisplay", 0 ,1, bHideDamageDisplay );
		}

		if ( dwScrWidth < 1024 )
			dwScrWidth = 1024;

		if ( dwScrHeight < 768 )
			dwScrHeight = 768;

		if ( !bScrWndHalfSize )		bScrWndFullSize = TRUE;

		return TRUE;		
	}

	BOOL SAVE_GAMEOPTION ()
	{
		if ( strOptionFile.empty() )	return FALSE;

		CString strBuffer;

		strBuffer += _T("[GAME OPTION]\n");

#ifndef KR_PARAM
		{
			if ( strENC_USERID.empty() )
			{
				strBuffer.AppendFormat( "bSAVE_USERID = %d\n", FALSE );
				strBuffer.AppendFormat( "strENC_USERID = %s\n", strIDNULL );
			}
			else
			{
				strBuffer.AppendFormat( "bSAVE_USERID = %d\n", TRUE );
				strBuffer.AppendFormat( "strENC_USERID = %s\n", strENC_USERID );
			}

		}
#endif

		strBuffer.AppendFormat( "nChinaRegion = %d\n", nChinaRegion );

		{
			strBuffer += _T(";\n");
			strBuffer += _T("[SCREEN OPTION]\n");
			strBuffer.AppendFormat( "bCHECKWHQL	= %d\n", bCHECKWHQL );
			strBuffer.AppendFormat( "dwScrWidth	= %d\n", dwScrWidth );
			strBuffer.AppendFormat( "dwScrHeight = %d\n", dwScrHeight );
			strBuffer.AppendFormat( "emScrFormat = %d\n", emScrFormat );
			strBuffer.AppendFormat( "uScrRefreshHz = %d\n", uScrRefreshHz );
			strBuffer.AppendFormat( "bScrWindowed = %d\n", bScrWindowed );
			strBuffer.AppendFormat( "bScrWndFullSize = %d\n", bScrWndFullSize );
			strBuffer.AppendFormat( "bGameCursor = %d\n", bGameCursor );
		}

		{
			strBuffer += _T(";\n");
			strBuffer += _T("[SOUND OPTION]\n");
			strBuffer.AppendFormat( "b3D_SOUND = %d\n", b3D_SOUND );
			strBuffer.AppendFormat( "nSndSfx = %d\n", nSndSfx );
			strBuffer.AppendFormat( "nSndMap = %d\n", nSndMap );
			strBuffer.AppendFormat( "nSndMusic = %d\n", nSndMusic );
			strBuffer.AppendFormat( "dw3DAlgorithm = %d\n", dw3DAlgorithm );
			strBuffer.AppendFormat( "dwSndBufferSize = %d\n", dwSndBufferSize );
			strBuffer.AppendFormat( "bSndMuteSfx = %d\n", bSndMuteSfx );
			strBuffer.AppendFormat( "bSndMuteMap = %d\n", bSndMuteMap );
			strBuffer.AppendFormat( "bSndMuteMusic = %d\n", bSndMuteMusic );
		}

		{
			strBuffer += _T(";\n");
			strBuffer += _T("[GRAPHIC OPTION]\n");
			strBuffer.AppendFormat( "dwVideoLevel = %d\n", dwVideoLevel );
			strBuffer.AppendFormat( "dwShadowChar = %d\n", dwShadowChar );
			strBuffer.AppendFormat( "bBuff = %d\n", bBuff );
			strBuffer.AppendFormat( "bShadowLand = %d\n", bShadowLand );
			strBuffer.AppendFormat( "bRealReflect = %d\n", bRealReflect );
			strBuffer.AppendFormat( "bRefract = %d\n", bRefract );
			strBuffer.AppendFormat( "bGlow = %d\n", bGlow );
			strBuffer.AppendFormat( "bPost = %d\n", bPost );
			strBuffer.AppendFormat( "bFrameLimit = %d\n", bFrameLimit );
			strBuffer.AppendFormat( "dwSkinDetail = %d\n", dwSkinDetail );
			strBuffer.AppendFormat( "bBUFF_SFX = %d\n", bBUFF_SFX );
			strBuffer.AppendFormat( "bEMOTICON = %d\n", bEMOTICON );
			strBuffer.AppendFormat( "dwFogRange = %d\n", dwFogRange );
			strBuffer.AppendFormat( "strFontType = %s\n", strFontType );
			strBuffer.AppendFormat( "bClickEffect = %d\n", bClickEffect );
			strBuffer.AppendFormat( "bTargetEffect = %d\n", bTargetEffect );
			strBuffer.AppendFormat( "bMineEffect = %d\n", bMineEffect );
			strBuffer.AppendFormat( "dwTextureFilter = %d\n", dwTextureFilter );
			bCharacterSimple = (nCharacterSimpleMode != 0);	/*ufdev simple guild*/
			strBuffer.AppendFormat( "bCharacterSimple = %d\n", bCharacterSimple );	/*character simple, Juver, 2017/10/01 */
			strBuffer.AppendFormat( "nCharacterSimpleMode = %d\n", nCharacterSimpleMode );	/*ufdev simple guild*/
			strBuffer.AppendFormat( "bHideSkillEffect = %d\n", bHideSkillEffect );	/*skill effect setting, Juver, 2017/10/01 */
			strBuffer.AppendFormat( "bHideDeadBody = %d\n", bHideDeadBody );		/*dmk14 hide dead body*/
			/* 8-7-23 MMR System - ufdev */
			strBuffer.AppendFormat( "bShowMMRBadge = %d\n", bShowMMRBadge );
			/*Hide damage For juver Xcode 2025/04/24 */
			strBuffer.AppendFormat( "bHideDamageDisplay = %d\n", bHideDamageDisplay );
		}

		CRijndael oRijndael;
		oRijndael.Initialize( CRijndael::VERSION, CRijndael::sm_Version[CRijndael::VERSION-1].c_str(), CRijndael::sm_KeyLength[CRijndael::VERSION-1] );

		int nLen = oRijndael.GetEncryptStringLength( strBuffer );
		char * szBuffer = new char[nLen];
		memset( szBuffer, 0, nLen );

		oRijndael.EncryptEx( strBuffer.GetString(), szBuffer, strBuffer.GetLength() );
		int nVersion = CRijndael::VERSION;

		if ( nVersion <= 0 && strlen( szBuffer ) <= 0 )	return FALSE;

		CFile file;
		if ( ! file.Open( strOptionFile.c_str(), CFile::modeCreate|CFile::modeWrite ) )	// ���� ����
		{
			delete [] szBuffer;
			return FALSE;
		}

		file.Write( &nVersion, sizeof(int) );							// ���� ����
		file.Write( szBuffer, nLen );		// ���� ����
		file.Close();

		delete [] szBuffer;

		return TRUE;
	}

};

