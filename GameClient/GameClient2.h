// Copyright (c) 2025, Page Not Found
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_INSTANCELIMIT_H__4A3CFAA9_605D_44D9_9FFB_340B79A2E94F__INCLUDED_)
#define AFX_INSTANCELIMIT_H__4A3CFAA9_605D_44D9_9FFB_340B79A2E94F__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif 
#include <string>
#include <vector>
using std::string;
using std::vector;

class CInstanceLimit  
{
	int m_nInstCount;
	vector<string> m_arraySection;
	int m_iCurInstance;
	HANDLE m_h;
public:
	CInstanceLimit(int nNumber = 1, LPCTSTR lpszSection = NULL);
	virtual ~CInstanceLimit();

	enum { MAX_INSTANCES = 20 };
	BOOL Limit();
	int GetCurInstanceNumber() const { return m_iCurInstance; }
};

#endif 
