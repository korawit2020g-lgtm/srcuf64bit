#include "stdafx.h"
#include "s_CMsgCount.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CMsgCount& CMsgCount::GetInstance()
{
	static CMsgCount s_instance;
	return s_instance;
}

void CMsgCount::Add(int nType, DWORD dwSize)
{
	// Optional: collect message type/size statistics
	(void)nType;
	(void)dwSize;
}
