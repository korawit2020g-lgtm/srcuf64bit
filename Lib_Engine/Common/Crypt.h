#ifndef NEOEASYCRYPTION_TEST_
#define NEOEASYCRYPTION_TEST_

#pragma once

namespace CCrypt
{
	enum
	{
		EN = 548848,
		EN2 = 659865,
		END = 181,

	};
	enum
	{
		ENTYPE_ALL,
	};
	enum
	{
		ENCRY_VER = 0x201,
		ENCRY_HEADER_SIZE = 12,
	};

	extern BOOL	bCryptRCC;
	extern BOOL	bEngineDebug;

	void Encryption(BYTE* B,int dwSize);
	void Decryption(BYTE* B,int dwSize);
	void LoadSetting( const TCHAR *szRootPath );

};

#endif
