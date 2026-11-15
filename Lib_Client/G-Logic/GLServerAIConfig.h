#pragma once

#define SERVER_AI_MAX_COUNT 500
#define RANLIFE_VIRTUAL_USER_BASE 20000UL
#define RANLIFE_VIRTUAL_USER_LIMIT (RANLIFE_VIRTUAL_USER_BASE + SERVER_AI_MAX_COUNT - 1)

inline bool IsRanLifeReservedIdentity ( DWORD dwIdentity )
{
	return dwIdentity >= RANLIFE_VIRTUAL_USER_BASE &&
		dwIdentity <= RANLIFE_VIRTUAL_USER_LIMIT;
}

inline DWORD GetServerAIReserveCount ( DWORD dwMaxClient )
{
	if ( dwMaxClient <= 1 ) return 0;
	// Keep an equal-sized human region while allowing the requested 500
	// RanLife actors on the normal 1,000-slot Field configuration.
	DWORD dwReserve = dwMaxClient / 2;
	if ( dwReserve == 0 ) dwReserve = 1;
	if ( dwReserve > SERVER_AI_MAX_COUNT ) dwReserve = SERVER_AI_MAX_COUNT;
	if ( dwReserve >= dwMaxClient ) dwReserve = dwMaxClient - 1;
	return dwReserve;
}

inline bool GetRanLifeReservedGaeaID ( DWORD dwMaxClient, DWORD dwUserNum,
	DWORD& dwGaeaID )
{
	dwGaeaID = (DWORD)-1;
	const DWORD dwReserve = GetServerAIReserveCount ( dwMaxClient );
	if ( !dwReserve || dwUserNum < RANLIFE_VIRTUAL_USER_BASE ) return false;
	const DWORD dwOrdinal = dwUserNum - RANLIFE_VIRTUAL_USER_BASE;
	if ( dwOrdinal >= dwReserve ) return false;
	dwGaeaID = dwMaxClient - dwReserve + dwOrdinal;
	return dwGaeaID < dwMaxClient;
}

inline bool IsServerAIReservedGaeaID ( DWORD dwMaxClient, DWORD dwGaeaID )
{
	const DWORD dwReserve = GetServerAIReserveCount ( dwMaxClient );
	return dwReserve && dwGaeaID >= dwMaxClient - dwReserve &&
		dwGaeaID < dwMaxClient;
}
