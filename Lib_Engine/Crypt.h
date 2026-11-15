#ifndef NEOEASYCRYPTION_TEST_
#define NEOEASYCRYPTION_TEST_

#pragma once

namespace CCrypt
{
	enum
	{
		#if defined( RELEASE_A )
		EN	= 0x19,
		EN2 = 0x22,
#elif defined( RELEASE_B )
		EN	= 0x31,
		EN2 = 0x72,
#elif defined( RELEASE_C )
		EN	= 0x85,
		EN2 = 0x37,
#elif defined( RELEASE_D )
		EN	= 0x23,
		EN2 = 0x56,
#else
		/*EN	= 0x02,
		EN2 = 0x90,	*/

		EN = 4561237, 
		EN2 = 12656634, 
#endif
		END = 832,
	};
	enum
	{
		ENTYPE_ALL,
	};
	enum
	{
		ENCRY_VER = 0x102,
		ENCRY_HEADER_SIZE = 12,
	};

	enum 
	{
		TEXTURE_DDS,
		TEXTURE_TGA,

		TEXTURE_TYPE,
	};

	enum 
	{
		TEX_HEADER_SIZE = 12,
		TEX_VERSION		= 0x100,
#if defined( RELEASE_A )
		TEX_XOR_DATA	= 0x02,
		TEX_DIFF_DATA	= 0x49,
#elif defined( RELEASE_B )
		TEX_XOR_DATA	= 0x52,
		TEX_DIFF_DATA	= 0x56,
#elif defined( RELEASE_C )
		TEX_XOR_DATA	= 0x83,
		TEX_DIFF_DATA	= 0x87,
#elif defined( RELEASE_D )
		TEX_XOR_DATA	= 0x96,
		TEX_DIFF_DATA	= 0x80,
#else
		/*TEX_XOR_DATA	= 0x63,
		TEX_DIFF_DATA	= 0x62,*/

		TEX_XOR_DATA	= 0x23, //RELEASE
		TEX_DIFF_DATA	= 0x03, //RELEASE
#endif
	};

	extern BOOL	bCryptRCC;
	extern BOOL	bEngineDebug;

	void Encryption(BYTE* B,int dwSize);
	void Decryption(BYTE* B,int dwSize);
	void LoadSetting( const TCHAR *szRootPath );

};

#endif
