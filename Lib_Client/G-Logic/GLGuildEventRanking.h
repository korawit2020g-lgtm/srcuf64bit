#ifndef GLGUILDEVENTRANKING_H_
#define GLGUILDEVENTRANKING_H_
#if _MSC_VER > 1000
#pragma once
#endif
enum EMGUILD_EVENT_SCORE_TYPE { GUILD_EVENT_SCORE_CLUB_WAR=1, GUILD_EVENT_SCORE_TYRANNY=2, GUILD_EVENT_SCORE_EMPERIUM=3 };
enum { GUILD_EVENT_MIN_KILLS = 100 };
inline int GuildEventRankPointHalf(int nRank){ return (nRank>=1 && nRank<=10) ? 11-nRank : 0; }
#endif
