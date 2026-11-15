//////////////////////////////////////////////////////////////////////
#include "stdafx.h"
#include "GameClient2.h"
#include <assert.h>


CInstanceLimit::CInstanceLimit(int nNumber /*= 1*/, LPCTSTR lpszSection /*= NULL*/)
{
	assert(nNumber <= MAX_INSTANCES);
	m_nInstCount = nNumber;
	string str = _T("CInstanceLimit");
	if (lpszSection)
		str = lpszSection;
	for (int j = 0; j < m_nInstCount; j ++)
	{
		str += _T("_");
		char buf[20];
		_itoa(j, buf, 10);
		str += buf;
		m_arraySection.push_back(str);
	}
	m_h = NULL;
	m_iCurInstance = 0;
}

CInstanceLimit::~CInstanceLimit()
{
	::CloseHandle(m_h);
}

BOOL CInstanceLimit::Limit()
{
	BOOL bLimit = TRUE;
	HANDLE h = NULL;
	for (int j = 0; j < m_nInstCount; j ++)
	{
		h = ::CreateMutex(NULL, FALSE, m_arraySection[j].c_str());
		assert(h);
		if(GetLastError() == ERROR_ALREADY_EXISTS)
		{
			::CloseHandle(h);
		}
		else
		{
			m_iCurInstance = j + 1;
			m_h = h;
			bLimit = FALSE;
			break;
		}
	}
		 
	return bLimit;
}
