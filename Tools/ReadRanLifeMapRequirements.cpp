// Read-only: native archive/crypt + native SLEVEL_REQUIRE loader. No world/DB.
#include "stdafx.h"
#include "GLLevelRequire.h"
#include "../Lib_Engine/Common/SerialMemory.h"
#include "../Lib_Engine/Common/Unzipper.h"
#include "../Lib_Engine/Crypt.h"
#include <cstdio>

// Extracted unchanged from GLLevelRequire.cpp by the runner. The standalone
// tool needs only the native LOAD methods, not live-character ISCOMPLETE.
#include "NativeLevelRequireLoad.inc"
class RequirementStream:public CSerialMemory
{
public:
    bool Header(DWORD& version)
    {
        if(!m_pBuffer || m_nBufSize<FILETYPESIZE+sizeof(DWORD) ||
            !memchr(m_pBuffer,0,FILETYPESIZE) || strcmp((const char*)m_pBuffer,"glmap"))return false;
        memcpy(&version,m_pBuffer+FILETYPESIZE,sizeof(version));return true;
    }
    bool Remaining(DWORD bytes)const
    {return m_dwOffSet<=m_nBufSize && bytes<=m_nBufSize-m_dwOffSet;}
};
static bool Read(const char* archive,const char* file,unsigned map)
{
    RequirementStream stream;
    if(!stream.OpenFile(archive,file,EMBYTECRYPT_NONE,FALSE))
    {printf("FAIL_OPEN map=%u file=%s\n",map,file);return false;}
    DWORD version=0;
    if(!stream.Header(version) || version!=0x0401)
    {printf("FAIL_HEADER map=%u version=%08lX\n",map,version);return false;}
    stream.SetEncodeType(EMBYTECRYPT_LEVEL401);
    DWORD headVersion=0,headSize=0;
    if(!(stream>>headVersion) || !(stream>>headSize) ||
        (headVersion!=0x0101 && headVersion!=0x0102) || headSize>65536 || !stream.Remaining(headSize))
    {printf("FAIL_HEAD_BOUND map=%u version=%08lX size=%lu\n",map,headVersion,headSize);return false;}
    stream.SetOffSet(stream.GetfTell()+headSize);
    const long requireOffset=stream.GetfTell();DWORD requireVersion=0,requireSize=0;
    if(!(stream>>requireVersion) || !(stream>>requireSize) || requireVersion!=SLEVEL_REQUIRE::VERSION ||
        requireSize!=57 || !stream.Remaining(requireSize))
    {printf("FAIL_REQUIRE_BOUND map=%u version=%08lX size=%lu\n",map,requireVersion,requireSize);return false;}
    stream.SetOffSet(requireOffset);SLEVEL_REQUIRE requirement;
    if(!requirement.LOAD(stream))return false;
    printf("map=%u/0 file=%s level-sign=%u level=%u level2=%u item=%u/%u skill=%u/%u completed-quest=%u/%u active-quest=%u/%u bright-sign=%u bright=%d living-sign=%u living=%d party=%u activity-sign=%u activity=%lu contribution-sign=%u contribution=%lu\n",
        map,file,unsigned(requirement.m_signLevel),unsigned(requirement.m_wLevel),unsigned(requirement.m_wLevel2),
        requirement.m_sItemID.wMainID,requirement.m_sItemID.wSubID,
        requirement.m_sSkillID.wMainID,requirement.m_sSkillID.wSubID,
        requirement.m_sComQuestID.wMainID,requirement.m_sComQuestID.wSubID,
        requirement.m_sActQuestID.wMainID,requirement.m_sActQuestID.wSubID,
        unsigned(requirement.m_signBright),requirement.m_nBright,unsigned(requirement.m_signLiving),requirement.m_nLiving,
        requirement.m_bPartyMbr?1:0,unsigned(requirement.m_signActivityPoint),requirement.m_dwActivityPoint,
        unsigned(requirement.m_signContributionPoint),requirement.m_dwContributionPoint);
    return true;
}
int main(int argc,char** argv)
{
    if(argc!=2)return 2;
    if(!AfxWinInit(GetModuleHandle(NULL),NULL,GetCommandLine(),0))return 3;
    if(!CCrypt::bCryptRCC || !CUnzipper::LOADFILE_RCC(argv[1]))return 4;
    bool ok=true;
    ok=Read(argv[1],"w_Prison_01.Lev",27)&&ok;
    ok=Read(argv[1],"w_school_04_in_b3.Lev",30)&&ok;
    ok=Read(argv[1],"w_Prison_02.Lev",227)&&ok;
    printf("%s_NATIVE_LEVEL_REQUIRE_READ_ONLY\n",ok?"PASS":"FAIL");return ok?0:5;
}
