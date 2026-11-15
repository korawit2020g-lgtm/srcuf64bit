// Read native map-list rows only. No game, network or database startup.
#include "stdafx.h"
#include "GLMapNode.h"
#include "GLMapList.h"
#include <cstdio>
#include <memory>

// Tool-owned archive context and console-only error sink. They avoid pulling
// the game's renderer/log-file bootstrap into this read-only inspection tool.
namespace CDebugSet
{
    void ToLogFile(const char*,...) {fprintf(stderr,"native stream read error\n");}
    void MsgBox(const char*,...) {fprintf(stderr,"native stream error\n");}
    void ErrorVersion(const char* function,DWORD version)
    {fprintf(stderr,"unsupported %s version %lu\n",function,version);}
}

static void PrintUtf8(const std::string& text)
{
    if (text.empty()) return;
    const int count=MultiByteToWideChar(874,0,text.c_str(),-1,NULL,0);
    if (count<=0) return;
    std::vector<wchar_t> wide(count);
    MultiByteToWideChar(874,0,text.c_str(),-1,&wide[0],count);
    const int length=WideCharToMultiByte(CP_UTF8,0,&wide[0],-1,NULL,0,NULL,NULL);
    if (length<=0) return;
    std::vector<char> utf8(length);
    WideCharToMultiByte(CP_UTF8,0,&wide[0],-1,&utf8[0],length,NULL,NULL);
    printf("%s",&utf8[0]);
}

int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    std::auto_ptr<basestream> stream;
    CSerialFile* file=new CSerialFile;
    if (!file->OpenFile(FOT_READ,argv[1])) {delete file;return 3;}
    stream.reset(file);
    DWORD version=0;char fileType[_MAX_FNAME]={0};
    stream->GetFileType(fileType,_MAX_FNAME,version);
    if (strcmp(fileType,"GLMAPS_LIST")) return 4;
    if (version>=GLMapList::VERSION_ENCODE_OLD) stream->SetEncodeType(EMBYTECRYPT_OLD);
    if (version>=GLMapList::VERSION_ENCODE) stream->SetEncodeType(EMBYTECRYPT_MAPSLIST);
    if (version>=GLMapList::VERSION_ENCODE301) stream->SetEncodeType(EMBYTECRYPT_MAPSLIST301);
    if (version>=GLMapList::VERSION_ENCODE401) stream->SetEncodeType(EMBYTECRYPT_MAPSLIST401);
    DWORD count=0;if (!(*stream>>count) || !count || count>1000) return 5;
    printf("file_version=0x%04lx rows=%lu\n",version,count);
    for (DWORD i=0;i<count;++i)
    {
        SMAPNODE_DATA map;
        if (!map.LOAD(*stream)) return 6;
        printf("map=%u/%u field=%lu used=%u bot=%u instant=%u peace=%u pkzone=%u pkmap=%u file=",
            map.sNativeID.wMainID,map.sNativeID.wSubID,map.dwFieldSID,
            map.bUsed?1:0,map.bBotCardEnable?1:0,map.bInstantMap?1:0,
            map.bPeaceZone?1:0,map.bPKZone?1:0,map.bPKMap?1:0);
        PrintUtf8(map.strFile);printf(" name=");PrintUtf8(map.strMapName);printf("\n");
    }
    return 0;
}
