#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include <fstream>
#include <iterator>
#include <assert.h>
#include "FreshExportCharacterEnums.h"

enum {GLSCHOOL_NUM=3,RANLIFE_AUTO_PROFILE_COUNT=8};
static const DWORD RANLIFE_VIRTUAL_USER_BASE=20000,RANLIFE_VIRTUAL_USER_LIMIT=20499;
static const EMCHARINDEX g_RanLifeAutoProfiles[RANLIFE_AUTO_PROFILE_COUNT]={
    GLCI_BRAWLER_M,GLCI_BRAWLER_W,GLCI_SWORDSMAN_M,GLCI_SWORDSMAN_W,
    GLCI_ARCHER_M,GLCI_ARCHER_W,GLCI_SHAMAN_M,GLCI_SHAMAN_W};
struct SNATIVEID {DWORD dwID;explicit SNATIVEID(DWORD id=0):dwID(id){}};
namespace GLCONST_CHAR
{
    static bool valid[GLSCHOOL_NUM][GLCI_NUM_8CLASS];
    static SNATIVEID nidSTARTMAP[GLSCHOOL_NUM]={SNATIVEID(2),SNATIVEID(5),SNATIVEID(8)};
    static DWORD dwSTARTGATE[GLSCHOOL_NUM]={1,2,3};
    static bool VAID_CHAR_DATA2(WORD school,EMCHARINDEX job){return valid[school][job];}
}
struct CCfg
{
    DWORD serverGroup;
    CCfg():serverGroup(0){}
    static CCfg* GetInstance(){static CCfg cfg;return &cfg;}
    DWORD GetServerGroup()const{return serverGroup;}
};
static DWORD buildCalls=0,failBuild=0,badLevel=0,badSchool=0,badJob=0;
static int failSerializer=-1,emptySerializer=-1,oversizedSerializer=-1;
static unsigned serializerCalls[9];
class CByteStream
{
public:
    std::vector<BYTE> bytes;
    void GetBuffer(LPBYTE& buffer,DWORD& size)
    {size=DWORD(bytes.size());buffer=bytes.empty()?NULL:&bytes[0];}
};
struct SCHARDATA2
{
    DWORD user,m_dwServerID,m_dwSkillPoint,m_dwStartGate;
    int m_emTribe,m_emClass,m_nLiving,m_nBright;
    WORD m_wSchool,m_wHair,m_wFace,m_wLevel,m_wStatsPoint,m_wAP,m_wDP,m_wPA,m_wSA,
        m_wPK,m_wHairColor,m_wSex,m_wColorName,m_wFeedStyle;
    LONGLONG m_lnMoney,m_lnReExp;
    struct Stats {WORD wDex,wInt,wStr,wPow,wSpi,wSta;} m_sStats;
    struct Experience {LONGLONG lnNow;} m_sExperience;
#pragma warning(push)
#pragma warning(disable:4201) // Match the legacy GLPADATA anonymous union layout.
    struct Resource
    {
        union {DWORD dwData;struct{WORD wNow,wMax;};};
        Resource(){wNow=wMax=100;}
    } m_sHP,m_sMP,m_sSP,m_sCombatPoint;
#pragma warning(pop)
    struct Point{float x,y,z;} m_vStartPos;
    SNATIVEID m_sStartMapID;
    float m_fScaleRange;
    char m_szBadge[33];
    BOOL m_bEnableEquipmentLock,m_bEquipmentLockStatus;
    SCHARDATA2():user(0),m_dwServerID(0),m_dwSkillPoint(0),m_dwStartGate(0),m_emTribe(0),m_emClass(0),
        m_nLiving(0),m_nBright(0),m_wSchool(0),m_wHair(0),m_wFace(0),m_wLevel(1),m_wStatsPoint(0),
        m_wAP(1),m_wDP(1),m_wPA(1),m_wSA(1),m_wPK(0),m_wHairColor(0),m_wSex(0),m_wColorName(0),
        m_wFeedStyle(0),m_lnMoney(0),m_lnReExp(0),m_fScaleRange(1.25f),
        m_bEnableEquipmentLock(FALSE),m_bEquipmentLockStatus(FALSE)
    {
        m_sStats.wDex=m_sStats.wInt=m_sStats.wStr=m_sStats.wPow=m_sStats.wSpi=m_sStats.wSta=10;
        m_sExperience.lnNow=0;m_vStartPos.x=1.125f;m_vStartPos.y=2.25f;m_vStartPos.z=3.5f;
        strcpy_s(m_szBadge,sizeof(m_szBadge),"a'b");
    }
    DWORD GetUserID(){return user;}
    EMCHARINDEX GETCHARINDEX()const{return CharClassToIndex(EMCHARCLASS(m_emClass));}
    BOOL Serialize(CByteStream& stream,int index)const
    {
        ++serializerCalls[index];
        if(index==failSerializer)return FALSE;
        if(index==emptySerializer){stream.bytes.clear();return TRUE;}
        const size_t size=index==oversizedSerializer?1024*1024+1:(index==4?9001:13);
        stream.bytes.assign(size,BYTE(index+1));return TRUE;
    }
    BOOL GETEXPSKILLS_BYBUF(CByteStream& s)const{return Serialize(s,0);}
    BOOL GETSKILL_QUICKSLOT(CByteStream& s)const{return Serialize(s,1);}
    BOOL GETACTION_QUICKSLOT(CByteStream& s)const{return Serialize(s,2);}
    BOOL GETPUTONITEMS_BYBUF(CByteStream& s)const{return Serialize(s,3);}
    BOOL GETINVENTORYE_BYBUF(CByteStream& s)const{return Serialize(s,4);}
    BOOL GETQUESTPLAY(CByteStream& s)const{return Serialize(s,5);}
    BOOL GETITEMFOOD_BYBUF(CByteStream& s)const{return Serialize(s,6);}
    BOOL GETACTIVITY_BYBUF(CByteStream& s)const{return Serialize(s,7);}
    BOOL GETCODEX_BYBUF(CByteStream& s)const{return Serialize(s,8);}
};
static bool RanLifeBuildAutoProfile(DWORD user,const char* name,SCHARDATA2& profile)
{
    ++buildCalls;if(user==failBuild)return false;
    char expected[32]={0};sprintf_s(expected,sizeof(expected),"RL%u",user);
    if(strcmp(name,expected))return false;
    profile.user=user;profile.m_dwServerID=CCfg::GetInstance()->serverGroup;
    const DWORD ordinal=user-RANLIFE_VIRTUAL_USER_BASE;
    profile.m_wSchool=WORD(ordinal%GLSCHOOL_NUM);
    const EMCHARINDEX job=g_RanLifeAutoProfiles[(ordinal/GLSCHOOL_NUM)%RANLIFE_AUTO_PROFILE_COUNT];
    profile.m_emClass=CharIndexToClass(job);
    profile.m_wSex=WORD(CharIndexToGender(job));
    profile.m_sStartMapID=GLCONST_CHAR::nidSTARTMAP[profile.m_wSchool];
    profile.m_dwStartGate=GLCONST_CHAR::dwSTARTGATE[profile.m_wSchool];
    if(user==badLevel)profile.m_wLevel=2;
    if(user==badSchool)profile.m_wSchool=WORD((profile.m_wSchool+1)%3);
    if(user==badJob)profile.m_emClass=GLCC_BRAWLER_W;
    return true;
}

#include "RanLifeFreshProfileSqlExport.inl"

static unsigned checks=0;
static void Check(bool result,const char* label)
{++checks;if(!result){fprintf(stderr,"FAIL: %s\n",label);exit(1);}}
static bool Exists(const std::string& path){return GetFileAttributesA(path.c_str())!=INVALID_FILE_ATTRIBUTES;}
static std::string Read(const std::string& path)
{std::ifstream file(path.c_str(),std::ios::binary);return std::string(std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>());}
static size_t Count(const std::string& text,const std::string& needle)
{size_t count=0,at=0;while((at=text.find(needle,at))!=std::string::npos){++count;at+=needle.size();}return count;}
static void Reset()
{
    buildCalls=failBuild=badLevel=badSchool=badJob=0;
    failSerializer=emptySerializer=oversizedSerializer=-1;ZeroMemory(serializerCalls,sizeof(serializerCalls));
    CCfg::GetInstance()->serverGroup=0;
    for(WORD school=0;school<3;++school)for(int job=0;job<GLCI_NUM_8CLASS;++job)GLCONST_CHAR::valid[school][job]=true;
    GLCONST_CHAR::nidSTARTMAP[0].dwID=2;GLCONST_CHAR::nidSTARTMAP[1].dwID=5;GLCONST_CHAR::nidSTARTMAP[2].dwID=8;
}
static void Rejected(const std::string& path,const char* label)
{
    Check(!RanLifeExportFreshProfilesSql(path.c_str()),label);
    Check(!Exists(path) && !Exists(path+".partial"),"failure publishes no export and removes only owned partial");
}
int main(int argc,char** argv)
{
    if(argc!=2){fprintf(stderr,"Expected an empty output directory\n");return 2;}
    const std::string directory=argv[1];const std::string success=directory+"\\fresh-success.sql";
    Check(GLGENDER_M==1 && GLGENDER_W==0,"actual production gender enum is male1 female0");
    for(int job=0;job<8;++job)
    {
        Check(CharIndexToGender(g_RanLifeAutoProfiles[job])==(job%2==0?GLGENDER_M:GLGENDER_W),
            "actual gender mapper matches four male/female profession pairs");
        Check(CharClassToIndex(CharIndexToClass(g_RanLifeAutoProfiles[job]))==g_RanLifeAutoProfiles[job],
            "actual native class-bitmask mapper round-trips each intended profession");
    }
    Reset();Check(RanLifeExportFreshProfilesSql(success.c_str()),"actual exporter publishes complete fresh batch");
    const std::string sql=Read(success);
    Check(buildCalls==500,"exactly 500 canonical initializer calls");
    Check(Count(sql,"INSERT #RLRepairFresh VALUES (")==500,"exactly500 staged profile rows");
    Check(sql.find("VALUES (20000,")!=std::string::npos && sql.find("VALUES (20499,")!=std::string::npos,
        "reserved range endpoints exported");
    for(int i=0;i<9;++i)Check(serializerCalls[i]==500,"each of nine canonical serializer entrypoints used for every profile");
    Check(Count(sql,"CONVERT(varbinary(max),0x")==5500,"9001byte inventory spans three MAX-safe chunks while other eight blobs stay complete");
    Check(sql.find("CONVERT(varchar(51),0x612762)")!=std::string::npos,"badge quote safely encoded as ASCII hex");
    Check(sql.find(",1.125,2.25,3.5,")!=std::string::npos && sql.find(",1.25,")!=std::string::npos,
        "float output uses decimal points and sufficient precision");
    Check(sql.find("ChaName")==std::string::npos && sql.find("AIName")==std::string::npos,
        "staging payload carries no SQL identity names");
    bool ascii=true;for(size_t i=0;i<sql.size();++i)if(static_cast<unsigned char>(sql[i])>127){ascii=false;break;}
    Check(ascii && !Exists(success+".partial"),"output ASCII-only and partial renamed away");
    Check(!RanLifeExportFreshProfilesSql(success.c_str()) && Read(success)==sql,"existing final output never overwritten");
    Reset();GLCONST_CHAR::valid[2][GLCI_SHAMAN_W]=false;Rejected(directory+"\\missing-profile.sql","missing intended school/job stops entire export");
    Check(!buildCalls,"missing profile fails before initializer or file creation");
    Reset();CCfg::GetInstance()->serverGroup=1;Rejected(directory+"\\wrong-group.sql","unexpected server group rejected");
    Check(!buildCalls,"group mismatch fails before initializer");
    Reset();failBuild=20250;Rejected(directory+"\\builder-fail.sql","canonical builder failure rejects incomplete 500batch");
    Reset();badLevel=20017;Rejected(directory+"\\wrong-level.sql","nonfresh level rejected");
    Reset();badSchool=20000;Rejected(directory+"\\wrong-school.sql","wrong school never silently exported");
    Reset();badJob=20000;Rejected(directory+"\\wrong-job.sql","wrong profession never silently exported");
    Reset();GLCONST_CHAR::nidSTARTMAP[2].dwID=2;Rejected(directory+"\\wrong-start.sql","wrong school start map rejected");
    Reset();failSerializer=2;Rejected(directory+"\\serializer-fail.sql","failed native serializer cannot emit partial payload");
    Reset();emptySerializer=3;Rejected(directory+"\\empty-blob.sql","empty native serialized blob rejected");
    Reset();oversizedSerializer=4;Rejected(directory+"\\oversized-blob.sql","unexpectedly large blob rejected");
    Reset();const std::string blocked=directory+"\\existing-partial.sql";
    {std::ofstream prior((blocked+".partial").c_str(),std::ios::binary);prior<<"owned by another attempt";}
    Check(!RanLifeExportFreshProfilesSql(blocked.c_str()) && Read(blocked+".partial")=="owned by another attempt",
        "existing partial belongs to another attempt and is preserved");
    Check(!Exists(blocked),"existing partial never creates final output");
    printf("Actual fresh profile exporter: PASS %u checks; fake native initializer/serialization only, no live DB/engine\n",checks);
    return 0;
}
