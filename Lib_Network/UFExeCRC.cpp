#include "stdafx.h"
#include "UFExeCRC.h"

static unsigned long s_crcTab[256];
static int           s_crcTabReady = 0;

static void Crc32InitTable()
{
	if (s_crcTabReady) return;
	for (unsigned long i = 0; i < 256; ++i)
	{
		unsigned long c = i;
		for (int k = 0; k < 8; ++k)
			c = (c & 1) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
		s_crcTab[i] = c;
	}
	s_crcTabReady = 1;
}

static unsigned long Crc32Calc(const void* data, unsigned long len)
{
	Crc32InitTable();
	const unsigned char* p = (const unsigned char*)data;
	unsigned long crc = 0xFFFFFFFFu;
	for (unsigned long i = 0; i < len; ++i)
		crc = s_crcTab[(crc ^ p[i]) & 0xFF] ^ (crc >> 8);
	return crc ^ 0xFFFFFFFFu;
}

unsigned long UF_FileCRC32(const char* path)
{
	if (!path || !path[0]) return 0;

	HANDLE hf = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
	                        0, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, 0);
	if (hf == INVALID_HANDLE_VALUE) return 0;

	unsigned long size = GetFileSize(hf, 0);
	if (size == 0xFFFFFFFF || size == 0 || size > 0x4000000)
	{
		CloseHandle(hf);
		return 0;
	}

	unsigned char* buf = (unsigned char*)HeapAlloc(GetProcessHeap(), 0, size);
	if (!buf)
	{
		CloseHandle(hf);
		return 0;
	}

	unsigned long crc = 0;
	DWORD got = 0;
	if (ReadFile(hf, buf, size, &got, 0) && got == size)
		crc = Crc32Calc(buf, size);

	HeapFree(GetProcessHeap(), 0, buf);
	CloseHandle(hf);
	return crc;
}

unsigned long UF_GetRunningExeCRC()
{
	char path[MAX_PATH];
	if (!GetModuleFileNameA(GetModuleHandleA(0), path, MAX_PATH))
		return 0;
	return UF_FileCRC32(path);
}

int UF_CheckClientExeCRC(unsigned long dwClientCRC, unsigned long dwExpected)
{
	if (dwExpected == 0) return 0;
	if (dwClientCRC == 0 || dwClientCRC != dwExpected) return -1;
	return 0;
}
