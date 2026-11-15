///////////////////////////////////////////////////////////////////////////////
// s_CMsgCount.h
// Message count statistics (singleton)
///////////////////////////////////////////////////////////////////////////////

#ifndef S_CMSGCOUNT_H_
#define S_CMSGCOUNT_H_

#if _MSC_VER > 1000
#pragma once
#endif

class CMsgCount
{
public:
	static CMsgCount& GetInstance();

	void Add(int nType, DWORD dwSize);

private:
	CMsgCount() {}
	CMsgCount(const CMsgCount&);
	CMsgCount& operator=(const CMsgCount&);
};

#endif // S_CMSGCOUNT_H_
