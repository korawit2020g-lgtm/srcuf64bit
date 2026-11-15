#pragma once

#include "GLGaeaClient.h"
#include "GLQuestMan.h"
#include "GLQuest.h"

// Display names only. Routing/requirements and diagnostic logs retain native IDs.
namespace AutoQuestDisplayNames
{
inline CString Map( const SNATIVEID& id )
{
	SMAPNODE* map=GLGaeaClient::GetInstance().FindMapNode(id);
	if ( map && !map->strMapName.empty() ) return CString(map->strMapName.c_str());
	return CString("\xE4\xC1\xE8\xB7\xC3\xD2\xBA\xAA\xD7\xE8\xCD\xE1\xBC\xB9\xB7\xD5\xE8");
}
inline CString Quest( DWORD id )
{
	GLQUEST* quest=GLQuestMan::GetInstance().Find(id);
	if ( quest && quest->GetTITLE() && quest->GetTITLE()[0] ) return CString(quest->GetTITLE());
	return CString("\xE4\xC1\xE8\xB7\xC3\xD2\xBA\xAA\xD7\xE8\xCD\xE0\xA4\xC7\xCA");
}
}
