#pragma once
#include <string.h>

// Exact HTTPS origin, shared by entry links and embedded-browser event guards.
// Never accept javascript:, file:, shell protocols, userinfo or suffix domains.
namespace ServiceWebPolicy
{
inline const char* DefaultTopupUrl()
{
	return "https://ran-refresh.com/ppay/index.php";
}

inline bool Allowed( const char* url )
{
	if ( !url ) return false;
	const char* origin="https://ran-refresh.com";
	const size_t length=strlen(origin);
	if ( strlen(url)<length || _strnicmp(url,origin,length)!=0 ) return false;
	if ( url[length] && url[length]!='/' && url[length]!='?' && url[length]!='#' ) return false;
	for ( const unsigned char* p=(const unsigned char*)url; *p; ++p )
		if ( *p<=32 || *p>=127 || *p=='"' || *p=='\\' ) return false;
	return true;
}
}
