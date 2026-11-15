#pragma once
#include <vector>
#include "IniLoader.h"
struct SGUILD_EVENT_SCORE_TIME { int nHour; int nMinute; SGUILD_EVENT_SCORE_TIME():nHour(0),nMinute(0){} };
class GLGuildEventScoreSchedule
{
public:
	BOOL m_bEnable; DWORD m_dwMinKills; int m_nOccupyPointHalf; int m_nStartYear,m_nStartMonth,m_nStartDay,m_nEndYear,m_nEndMonth,m_nEndDay; BOOL m_bDay[7]; std::vector<SGUILD_EVENT_SCORE_TIME> m_vecTime;
	GLGuildEventScoreSchedule(){Reset();}
	void Reset(){m_bEnable=FALSE;m_dwMinKills=100;m_nOccupyPointHalf=1;m_nStartYear=m_nStartMonth=m_nStartDay=m_nEndYear=m_nEndMonth=m_nEndDay=0;for(int i=0;i<7;++i)m_bDay[i]=FALSE;m_vecTime.clear();}
	bool Load(CIniLoader& f,const char* s){Reset();if(f.GetKeySize(s,"ENABLE")==0)return false;f.getflag(s,"ENABLE",0,1,m_bEnable);if(f.GetKeySize(s,"MIN_KILLS")>0)f.getflag(s,"MIN_KILLS",0,1,m_dwMinKills);if(f.GetKeySize(s,"OCCUPY_POINT_HALF")>0)f.getflag(s,"OCCUPY_POINT_HALF",0,1,m_nOccupyPointHalf);if(m_dwMinKills>100000)m_dwMinKills=100000;if(m_nOccupyPointHalf<0)m_nOccupyPointHalf=0;if(m_nOccupyPointHalf>100)m_nOccupyPointHalf=100;f.getflag(s,"START_DATE",0,3,m_nStartYear);f.getflag(s,"START_DATE",1,3,m_nStartMonth);f.getflag(s,"START_DATE",2,3,m_nStartDay);f.getflag(s,"END_DATE",0,3,m_nEndYear);f.getflag(s,"END_DATE",1,3,m_nEndMonth);f.getflag(s,"END_DATE",2,3,m_nEndDay);UINT nd=f.GetKeyDataSize(s,"SCORE_DAYS");for(UINT i=0;i<nd;++i){int d=0;f.getflag(s,"SCORE_DAYS",i,nd,d);if(d>=1&&d<=7)m_bDay[d-1]=TRUE;}DWORD nt=f.GetKeySize(s,"SCORE_TIME");for(DWORD j=0;j<nt;++j){SGUILD_EVENT_SCORE_TIME t;f.getflag(j,s,"SCORE_TIME",0,2,t.nHour);f.getflag(j,s,"SCORE_TIME",1,2,t.nMinute);if(t.nHour>=0&&t.nHour<=23&&t.nMinute>=0&&t.nMinute<=59)m_vecTime.push_back(t);}return m_bEnable&&IsDateValid()&&!m_vecTime.empty();}
	bool IsScoreRound(const CTime& c)const{if(!m_bEnable||!IsDateValid()||m_vecTime.empty())return false;int date=MakeDate(c.GetYear(),c.GetMonth(),c.GetDay());if(date<MakeDate(m_nStartYear,m_nStartMonth,m_nStartDay)||date>MakeDate(m_nEndYear,m_nEndMonth,m_nEndDay))return false;int day=c.GetDayOfWeek();if(day<1||day>7||!m_bDay[day-1])return false;for(size_t i=0;i<m_vecTime.size();++i)if(m_vecTime[i].nHour==c.GetHour()&&m_vecTime[i].nMinute==c.GetMinute())return true;return false;}
	unsigned __int64 MakeEventKey(const CTime& c,DWORD id)const{unsigned __int64 k=(unsigned __int64)c.GetYear();k=k*100+c.GetMonth();k=k*100+c.GetDay();k=k*100+c.GetHour();k=k*100+c.GetMinute();return k*100000+(id%100000);}
private:
	static int MakeDate(int y,int m,int d){return y*10000+m*100+d;}
	bool IsDateValid()const{return m_nStartYear>=2000&&m_nEndYear>=2000&&m_nStartMonth>=1&&m_nStartMonth<=12&&m_nEndMonth>=1&&m_nEndMonth<=12&&m_nStartDay>=1&&m_nStartDay<=31&&m_nEndDay>=1&&m_nEndDay<=31&&MakeDate(m_nStartYear,m_nStartMonth,m_nStartDay)<=MakeDate(m_nEndYear,m_nEndMonth,m_nEndDay);}
};
