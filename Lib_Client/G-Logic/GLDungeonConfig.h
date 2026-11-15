#pragma once

#include <cstdio>
#include <string>

// Loose files take priority so the dungeon INIs remain editable even when the
// rest of Server/Glogic comes from an encrypted archive. Keep this exception
// local to dungeon config; do not change the shared client data loader.
inline bool GLDungeonOpenConfig( CIniLoader& file, const std::string& path )
{
	FILE* source=fopen(path.c_str(),"rb");
	if ( source )
	{
		unsigned char prefix[4]={0,0,0,0};
		size_t count=fread(prefix,1,sizeof(prefix),source);
		fclose(source);
		bool encoded=count==4 && prefix[0]!=0 && prefix[1]==0 && prefix[2]==0 && prefix[3]==0;
		return file.open(path,encoded);
	}
	if ( GLOGIC::bGLOGIC_ZIPFILE )
	{
		file.SetZipFile(GLOGIC::strGLOGIC_SERVER_ZIPFILE);
		return file.open(path,true);
	}
	return false;
}
