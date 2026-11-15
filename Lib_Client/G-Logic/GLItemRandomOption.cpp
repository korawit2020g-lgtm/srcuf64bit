#include "stdafx.h"
#include "GLItemRandomOption.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace ITEM
{
	BOOL SRANDOM_OPT::LOAD ( basestream &SFile )
	{
		DWORD dwVer(0), dwSize(0);
		SFile >> dwVer;
		SFile >> dwSize;

		switch( dwVer )
		{
		case SRANDOM_OPT::VERSION:
			LOAD_CURRENT( SFile );
			break;
		default:
			// ERROR
			 CDebugSet::ErrorVersion( "SRANDOM_OPT::LOAD", SFile.GetFileName(), dwVer );
			break;
		}
		return TRUE;
	}

	BOOL SRANDOM_OPT::LOAD_CURRENT( basestream &SFile )
	{
		SFile >> bUnableRemodelCard;
		SFile.ReadBuffer ( szNAME, SRANDOM_DATA::NAME_LEN );
		return TRUE;
	}

	BOOL SRANDOM_OPT::LOAD_NO_VERSION( basestream &SFile )
	{
		bUnableRemodelCard = false;
		SFile.ReadBuffer ( szNAME, SRANDOM_DATA::NAME_LEN );
		return TRUE;
	}	

	BOOL SRANDOM_OPT::SAVE ( CSerialFile &SFile )
	{
		SFile << (DWORD)SRANDOM_OPT::VERSION;		
		SFile.BeginBlock();
		{
			SFile << bUnableRemodelCard;
			SFile.WriteBuffer ( szNAME, SRANDOM_DATA::NAME_LEN );
		}
		SFile.EndBlock();

		return TRUE;
	}

	VOID SRANDOM_OPT::SaveCsvHead ( std::fstream &SFile )
	{
		SFile << "szNAME" << ",";
		SFile << "UnableRandomCard" << ",";
	}

	VOID SRANDOM_OPT::SaveCsv ( std::fstream &SFile )
	{
		if( strlen( szNAME ) < 1 )
			SFile << " " << ",";
		else
			SFile << szNAME << ",";

		SFile << bUnableRemodelCard << ",";
	}

	VOID SRANDOM_OPT::LoadCsv ( CStringArray &StrArray, int &iCsvCur )
	{
		DWORD dwSize = sizeof(char)*SRANDOM_DATA::NAME_LEN;
		memset( szNAME, 0, dwSize );

		if( strlen( StrArray[ iCsvCur ] ) > 1 && StrArray[ iCsvCur ].GetAt( 0 ) != ' ' )
			StringCchCopy( szNAME, dwSize, StrArray[ iCsvCur ] );

		++iCsvCur;

		bUnableRemodelCard = (BOOL)atoi( StrArray[ iCsvCur++ ] );
	}
};