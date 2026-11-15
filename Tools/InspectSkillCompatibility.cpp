// Read-only native skill/string inspection. No game, database or renderer.
#include "stdafx.h"
#include "GLSkill.h"
#include "../Lib_Engine/Common/SerialFile.h"
#include "../Lib_Engine/Common/StringFile.h"
#include <cstdio>
#include <stdexcept>
#include <set>
namespace CDebugSet
{
    void ToLogFile(const char*,...){fprintf(stderr,"native stream diagnostic\n");}
    void ToFile(const char*,const char*,...){fprintf(stderr,"native validation diagnostic\n");}
    void ToFileWithTime(const char*,const char*,...){fprintf(stderr,"native range adjustment diagnostic\n");}
    void MsgBox(const char*,...){throw std::runtime_error("native message error");}
    void ErrorVersion(const char* function,DWORD version){fprintf(stderr,"unsupported %s version %lu\n",function,version);throw std::runtime_error("unsupported native version");}
}
static void J(const std::string& s)
{
    putchar('"');for(size_t i=0;i<s.size();++i){const unsigned char c=(unsigned char)s[i];
        if(c=='"'||c=='\\'){putchar('\\');putchar(c);}else if(c<32 || c>=127)printf("\\u%04x",unsigned(c));else putchar(c);}putchar('"');
}
static void AuditBlock(DWORD kind,DWORD version,DWORD size,long at)
{printf("{\"type\":\"block\",\"kind\":%lu,\"version\":%lu,\"size\":%lu,\"offset\":%ld}\n",kind,version,size,at);}
#include "NativeSkillLoad.inc"
class CheckedFile:public CSerialFile
{
    long size;unsigned calls;
protected:
    virtual size_t read(void* buffer,DWORD bytes)
    {if(++calls>2000000U || GetfTell()<0 || GetfTell()>Size() || bytes>DWORD(Size()-GetfTell()))throw std::runtime_error("read bounds");return CSerialFile::read(buffer,bytes);}
public:
    CheckedFile():size(0),calls(0){}
    using CSerialFile::operator>>;
    bool Open(const char* name)
    {FILE* f=fopen(name,"rb");if(!f)return false;fseek(f,0,SEEK_END);size=ftell(f);fclose(f);return OpenFile(FOT_READ,name)!=FALSE;}
    virtual BOOL operator>>(std::string& value)
    {DWORD bytes=0;CSerialFile::operator>>(bytes);if(!bytes || bytes>65536U)throw std::runtime_error("string length");
        std::vector<char> v(bytes);ReadBuffer(&v[0],bytes);if(v[bytes-1]!=0)throw std::runtime_error("string termination");value=&v[0];return TRUE;}
    virtual BOOL SetOffSet(long offset)
    {if(offset<0 || offset>Size())throw std::runtime_error("seek bounds");return CSerialFile::SetOffSet(offset);}
    long Size()const{return size-long(m_DefaultOffSet);}
};
static void Assets(const SKILL::SEXT_DATA& e)
{
    std::set<std::string> values;values.insert(e.strICONFILE);values.insert(e.strHOLDOUT);
    for(int i=0;i<EMELEMENT_MAXNUM;++i){values.insert(e.strTARG[i]);values.insert(e.strSELFZONE01[i]);values.insert(e.strSELFZONE02[i]);values.insert(e.strSELFZONE03[i]);
        values.insert(e.strTARGZONE01[i]);values.insert(e.strTARGZONE02[i]);values.insert(e.strTARGZONE03[i]);values.insert(e.strTARGBODY01[i]);values.insert(e.strTARGBODY02[i]);values.insert(e.strSELFBODY[i]);}
    bool comma=false;putchar('[');for(std::set<std::string>::iterator i=values.begin();i!=values.end();++i)if(!i->empty()){if(comma)putchar(',');J(*i);comma=true;}putchar(']');
}
template<class T>static void H(unsigned __int64& h,const T& value)
{const unsigned char* p=(const unsigned char*)&value;for(size_t i=0;i<sizeof(T);++i){h^=p[i];h*=1099511628211ULL;}}
static unsigned __int64 ApplyHash(const SKILL::SAPPLY& a)
{
    unsigned __int64 h=14695981039346656037ULL;H(h,a.emBASIC_TYPE);H(h,a.emELEMENT);H(h,a.dwCUREFLAG);H(h,a.emSTATE_BLOW);H(h,a.dwUnknownData);
    for(int i=0;i<SKILL::MAX_LEVEL;++i){const SKILL::CDATA_LVL& d=a.sDATA_LVL[i];
        H(h,d.fDELAYTIME);H(h,d.fLIFE);H(h,d.wAPPLYRANGE);H(h,d.wAPPLYNUM);H(h,d.wAPPLYANGLE);H(h,d.wPIERCENUM);H(h,d.wTARNUM);H(h,d.fBASIC_VAR);
        H(h,d.wUSE_ARROWNUM);H(h,d.wUSE_CHARMNUM);H(h,d.wUSE_BULLETNUM);H(h,d.wUSE_EXP);H(h,d.wUSE_HP);H(h,d.wUSE_MP);H(h,d.wUSE_SP);H(h,d.wUSE_CP);H(h,d.dwDATA);H(h,d.wUSE_HP_PTY);H(h,d.wUSE_MP_PTY);H(h,d.wUSE_SP_PTY);
        H(h,a.sSTATE_BLOW[i].fRATE);H(h,a.sSTATE_BLOW[i].fVAR1);H(h,a.sSTATE_BLOW[i].fVAR2);}
    for(int j=0;j<SKILL::MAX_IMPACT;++j){H(h,a.sImpacts[j].emADDON);for(int i=0;i<SKILL::MAX_LEVEL;++i){H(h,a.sImpacts[j].fADDON_VAR[i]);H(h,a.sImpacts[j].fADDON_VAR2[i]);}}
    for(int j=0;j<SKILL::MAX_SPEC;++j){H(h,a.sSpecs[j].emSPEC);for(int i=0;i<SKILL::MAX_LEVEL;++i){const SKILL::SSPEC& s=a.sSpecs[j].sSPEC[i];H(h,s.fVAR1);H(h,s.fVAR2);H(h,s.fVAR3);H(h,s.fVAR4);H(h,s.dwFLAG);H(h,s.dwNativeID.dwID);}}
    return h;
}
static unsigned __int64 LearnHash(const SKILL::SLEARN& a)
{
    typedef char StatsAreSixWords[sizeof(SCHARSTATS)==12?1:-1];
    unsigned __int64 h=14695981039346656037ULL;H(h,a.dwCLASS);H(h,a.emBRIGHT);H(h,a.sSKILL.dwID);
    for(int i=0;i<SKILL::MAX_LEVEL;++i){H(h,a.sLVL_STEP[i].dwLEVEL);H(h,a.sLVL_STEP[i].sSTATS);H(h,a.sLVL_STEP[i].dwSKP);H(h,a.sLVL_STEP[i].dwSKILL_LVL);}return h;
}
static int Skills(const char* name)
{
    CheckedFile file;if(!file.Open(name))return 3;DWORD version=0;char type[256]={0};file.GetFileType(type,256,version);
    if(strcmp(type,"GLSKILL"))throw std::runtime_error("not GLSKILL");
    if(version>=GLSkillMan::ENCODE_VER_OLD)file.SetEncodeType(EMBYTECRYPT_OLD);
    if(version>=GLSkillMan::ENCODE_VER)file.SetEncodeType(EMBYTECRYPT_SKILL3);
    DWORD count=0;file>>count;if(!count || count>10000U)throw std::runtime_error("skill count/cipher mismatch");
    printf("{\"type\":\"header\",\"version\":%lu,\"count\":%lu,\"maxMain\":%u,\"maxSub\":%u,\"ranks\":%u}\n",version,count,unsigned(EMSKILLCLASS_NSIZE),unsigned(GLSkillMan::MAX_CLASSSKILL),unsigned(SKILL::MAX_LEVEL));
    std::set<DWORD> ids;
    for(DWORD i=0;i<count;++i){GLSKILL s;if(!s.LoadFile(file,true))throw std::runtime_error("native skill load failed");
        if(!ids.insert(s.m_sBASIC.sNATIVEID.dwID).second)throw std::runtime_error("duplicate skill ID");
        const SKILL::SSKILLBASIC& b=s.m_sBASIC;const SKILL::SLEARN_LVL& l=s.m_sLEARN.sLVL_STEP[0];
        printf("{\"type\":\"skill\",\"main\":%u,\"sub\":%u,\"class\":%lu,\"level\":%lu,\"maxRank\":%lu,\"grade\":%lu,\"role\":%d,\"action\":%d,\"apply\":%d,\"side\":%d,\"target\":%d,\"realm\":%d,\"left\":%d,\"right\":%d,\"pow\":%u,\"dex\":%u,\"spi\":%u,\"prerequisite\":%lu,\"extraSkill\":%lu,\"nameKey\":",
            b.sNATIVEID.wMainID,b.sNATIVEID.wSubID,s.m_sLEARN.dwCLASS,l.dwLEVEL,b.dwMAXLEVEL,b.dwGRADE,int(b.emROLE),int(b.emACTION),int(b.emAPPLY),int(b.emIMPACT_SIDE),int(b.emIMPACT_TAR),int(b.emIMPACT_REALM),int(b.emUSE_LITEM),int(b.emUSE_RITEM),l.sSTATS.wPow,l.sSTATS.wDex,l.sSTATS.wSpi,s.m_sLEARN.sSKILL.dwID,s.m_sEXT_DATA.sADDSKILL.dwID);
        J(b.szNAME);printf(",\"descKey\":");J(s.m_sEXT_DATA.strCOMMENTS);printf(",\"animation\":[%d,%d],\"basicEffect\":%d,\"element\":%d,\"special\":%d,\"costLast\":[%u,%u,%u,%u,%u,%u],\"assets\":",
            int(s.m_sEXT_DATA.emANIMTYPE),int(s.m_sEXT_DATA.emANISTYPE),int(s.m_sAPPLY.emBASIC_TYPE),int(s.m_sAPPLY.emELEMENT),int(s.m_sSPECIAL_SKILL.emSSTYPE),
            s.m_sAPPLY.sDATA_LVL[8].wUSE_MP,s.m_sAPPLY.sDATA_LVL[8].wUSE_SP,s.m_sAPPLY.sDATA_LVL[8].wUSE_ARROWNUM,s.m_sAPPLY.sDATA_LVL[8].wUSE_CHARMNUM,s.m_sAPPLY.sDATA_LVL[8].wTARNUM,s.m_sAPPLY.sDATA_LVL[8].wAPPLYNUM);
        Assets(s.m_sEXT_DATA);printf(",\"allRanksApplyHash\":\"%016I64x\",\"allRanksLearnHash\":\"%016I64x\"}\n",ApplyHash(s.m_sAPPLY),LearnHash(s.m_sLEARN));}
    printf("{\"type\":\"end\",\"parsed\":%lu,\"position\":%ld,\"size\":%ld}\n",count,file.GetfTell(),file.Size());
    return file.GetfTell()==file.Size()?0:6;
}
static int Strings(const char* name)
{
    CStringFile file;if(!file.Open(name,TRUE))return 3;CString line;DWORD count=0;
    while(file.GetNextLine(line)>0){if(++count>30000U)throw std::runtime_error("string line budget");
        printf("{\"type\":\"string\",\"line\":");J(line.GetString());puts("}");}
    return 0;
}
int main(int argc,char** argv)
{if(argc!=3)return 2;try{return !strcmp(argv[1],"strings")?Strings(argv[2]):Skills(argv[2]);}
    catch(const std::exception& e){fprintf(stderr,"INSPECTION_FAILED %s\n",e.what());return 10;}}
