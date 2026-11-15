#include <assert.h>
#include <float.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <utility>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

struct D3DXVECTOR3
{
    float x,y,z;
    D3DXVECTOR3(float a=0,float b=0,float c=0):x(a),y(b),z(c){}
};
// Preserve the actual legacy declarations (anonymous union and deliberate
// narrow/sentinel conversions) without changing their tokens for /W4 /WX.
#pragma warning(push)
#pragma warning(disable:4201 4244 4245)
#include "RanLifeSkillPacketUnderTest.inc"
#pragma warning(pop)
#include "RanLifeSkillGuardUnderTest.inc"

#ifdef RANLIFE_HAVE_SKILL_REQUEST
// Narrow substitutes only for values supplied by the real Field actor/skill.
// Packet declarations, serialization methods, bounded guard and request helper
// are extracted verbatim from production source by the PowerShell runner.
struct GLSKILL
{
    struct Basic { SNATIVEID sNATIVEID; DWORD dwMAXLEVEL; } m_sBASIC;
};
struct GLChar
{
    float GETSUM_TARRANGE() const {return 80.5f;}
    WORD GETBODYRADIUS() const {return 6;}
    WORD GETATTACKRANGE() const {return 12;}
    WORD GETSKILLRANGE_APPLY(const GLSKILL&,WORD level) const {return WORD(100+level);}
    WORD GETSKILLRANGE_TAR(const GLSKILL&) const {return 30;}
    float GETATTVELO() const {return 1.25f;}
    float GETATT_ITEM() const {return 1.5f;}
};
#include "RanLifeSkillRequestUnderTest.inc"
#endif

static unsigned checks=0;
static void Check(bool pass,const char* label)
{++checks;if(!pass){fprintf(stderr,"FAIL: %s\n",label);exit(1);}}

static void ActualPacketRegression()
{
    using namespace GLMSG;
    Check(sizeof(DWORD)==4&&sizeof(WORD)==2,"Windows scalar widths x86/x64");
    Check(sizeof(NET_MSG_GENERIC)==8,"actual generic header eight bytes");
    Check(sizeof(SNATIVEID)==4&&sizeof(STARID)==4,"actual native/target IDs four bytes");
    Check(sizeof(EMCROW)==4&&sizeof(EMANI_MAINTYPE)==4&&sizeof(EMANI_SUBTYPE)==4,"actual enum widths");
    Check(EMTARGET_NET==24,"actual target capacity");
    Check(sizeof(SNETPC_REQ_SKILL)==159,"actual packed skill request 159 bytes");
    Check(offsetof(SNETPC_REQ_SKILL,sTARGET_IDS)==63,"target array offset 63");
    Check(ActualSkillSizeGuard(NULL)==E_FAIL,"canonical guard rejects null");
    SNETPC_REQ_SKILL request;
    Check(request.nmg.dwSize==sizeof(request),"constructor full-size header");
    Check(request.nmg.nType==NET_MSG_GCTRL_REQ_SKILL,"constructor actual message ID");
    Check(request.skill_id==NATIVEID_NULL()&&!request.wTARGET_NUM,"constructor empty skill and targets");
    Check(ActualSkillSizeGuard(&request.nmg)==S_OK,"canonical guard accepts full-size declaration");
    Check(request.ADDTARGET(CROW_MOB,1600)!=FALSE,"old AI single-target append succeeds");
    Check(request.wTARGET_NUM==1&&request.nmg.dwSize==67,"ADDTARGET shrinks direct request to 67 bytes");
    Check(request.sTARGET_IDS[0].GETCROW()==CROW_MOB&&request.sTARGET_IDS[0].GETID()==1600,"append retains exact target");
    Check(ActualSkillSizeGuard(&request.nmg)==S_OK,"canonical guard accepts actual compact single-target wire");
    Check(LegacySkillSizeGuard(&request.nmg)==E_FAIL,"negative control: prior production guard rejects valid player wire");
    request.nmg.dwSize=sizeof(request);
    Check(ActualSkillSizeGuard(&request.nmg)==S_OK,"local full object header remains accepted");
    request.CALCSIZE();
    Check(request.nmg.dwSize==67,"network CALCSIZE behavior remains unchanged");
    for(WORD index=1;index<EMTARGET_NET;++index)
    {
        const EMCROW crow=(index%2)?CROW_PC:CROW_MOB;
        Check(request.ADDTARGET(crow,DWORD(index)+20000)!=FALSE,"actual append within capacity");
        Check(request.wTARGET_NUM==WORD(index+1),"target count increments exactly");
        Check(request.nmg.dwSize==63+4*DWORD(index+1),"actual variable network size for each count");
        Check(request.sTARGET_IDS[index].GETCROW()==crow&&request.sTARGET_IDS[index].GETID()==DWORD(index)+20000,"all targets roundtrip");
        Check(ActualSkillSizeGuard(&request.nmg)==S_OK,"bounded guard accepts every exact compact target array");
        Check((LegacySkillSizeGuard(&request.nmg)==S_OK)==(index+1==EMTARGET_NET),"prior guard rejects every compact count below capacity");
    }
    const DWORD fullSize=request.nmg.dwSize;
    Check(request.ADDTARGET(CROW_PC,42)==FALSE,"target overflow rejected");
    Check(request.wTARGET_NUM==EMTARGET_NET&&request.nmg.dwSize==fullSize,"overflow preserves packet state");
    SNETPC_REQ_SKILL decoded;
    memcpy(&decoded,&request,sizeof(request));
    Check(decoded.nmg.dwSize==159&&decoded.wTARGET_NUM==24,"packed object byte roundtrip");
    for(WORD index=0;index<EMTARGET_NET;++index)
        Check(decoded.sTARGET_IDS[index].GETID()==request.sTARGET_IDS[index].GETID(),"packed target byte roundtrip");
    SNETPC_REQ_SKILL overload;
    Check(overload.ADDTARGET(STARID(CROW_PC,DWORD(20499)))!=FALSE,"actual STARID overload");
    Check(overload.wTARGET_NUM==1&&overload.nmg.dwSize==67&&overload.sTARGET_IDS[0].GETID()==20499,"STARID overload uses same shrinking network contract");
    overload.nmg.dwSize=sizeof(overload)+1;
    Check(ActualSkillSizeGuard(&overload.nmg)==E_FAIL,"oversized packet remains rejected");
    overload.nmg.dwSize=sizeof(overload)-1;
    Check(ActualSkillSizeGuard(&overload.nmg)==E_FAIL,"truncated packet remains rejected");
}

static void CheckPacketGuard(NET_MSG_GENERIC* packet,bool expected)
{
    const DWORD beforeSize=packet?packet->dwSize:0;
    const unsigned beforeMutations=actualActorMutations;
    Check(IsValidSkillRequestPacket(packet)==expected,"actual production validator matches bounded wire contract");
    Check((ActualSkillSizeGuard(packet)==S_OK)==expected,"actual first handler guard accepts only valid layout");
    Check(actualActorMutations==beforeMutations+(expected?1U:0U),"malformed request returns before simulated actor mutation");
    Check(!packet||packet->dwSize==beforeSize,"validator does not normalize or change the wire header");
}

// The exact advertised packet ends at a NOACCESS page, not in a padded struct.
// A read of wTARGET_NUM before the prefix check (or of an unused target tail)
// faults on both Windows architectures rather than silently reading a fixture.
class GuardedPacket
{
    BYTE* m_allocation;
    SIZE_T m_pageSize;
    GuardedPacket(const GuardedPacket&);
    GuardedPacket& operator=(const GuardedPacket&);
public:
    BYTE* bytes;
    SIZE_T length;
    explicit GuardedPacket(SIZE_T requested):m_allocation(NULL),m_pageSize(0),bytes(NULL),length(requested)
    {
        SYSTEM_INFO info;
        GetSystemInfo(&info);
        m_pageSize=info.dwPageSize;
        Check(requested>=sizeof(NET_MSG_GENERIC)&&requested<=m_pageSize,"guard-page fixture capacity is bounded");
        m_allocation=static_cast<BYTE*>(VirtualAlloc(NULL,m_pageSize*2,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));
        Check(m_allocation!=NULL,"guard-page fixture allocation");
        DWORD prior=0;
        Check(VirtualProtect(m_allocation+m_pageSize,m_pageSize,PAGE_NOACCESS,&prior)!=FALSE,"trailing page is inaccessible");
        bytes=m_allocation+m_pageSize-requested;
        memset(bytes,0,requested);
    }
    ~GuardedPacket(){if(m_allocation)VirtualFree(m_allocation,0,MEM_RELEASE);}
    NET_MSG_GENERIC* Header(){return reinterpret_cast<NET_MSG_GENERIC*>(bytes);}
};

static void ActualWireBoundaryRegression()
{
    using namespace GLMSG;
    const DWORD prefix=static_cast<DWORD>(offsetof(SNETPC_REQ_SKILL,sTARGET_IDS));
    const DWORD full=sizeof(SNETPC_REQ_SKILL);
    CheckPacketGuard(NULL,false);
    Check(LegacySkillSizeGuard(NULL)==E_FAIL,"prior strict guard also rejected null");

    // All supported counts survive actual byte serialization, including the
    // prefix-only zero count; gameplay later decides whether zero is useful.
    for(WORD count=0;count<=EMTARGET_NET;++count)
    {
        SNETPC_REQ_SKILL source;
        memset(source.sTARGET_IDS,0xA5,sizeof(source.sTARGET_IDS));
        source.skill_id=SNATIVEID(WORD(4),WORD(7));
        source.vTARPOS=D3DXVECTOR3(15.5f,-2.0f,42.25f);
        for(WORD index=0;index<count;++index)
            Check(source.ADDTARGET(CROW_MOB,1000+index)!=FALSE,"serialized fixture appends every declared target");
        source.CALCSIZE();
        const DWORD compact=prefix+sizeof(STARID)*count;
        Check(source.nmg.dwSize==compact,"actual CALCSIZE produces count-exact compact header");
        for(unsigned layout=0;layout<2;++layout)
        {
            source.nmg.dwSize=layout?full:compact;
            GuardedPacket wire(source.nmg.dwSize);
            memcpy(wire.bytes,&source,wire.length);
            CheckPacketGuard(wire.Header(),true);
            Check((LegacySkillSizeGuard(wire.Header())==S_OK)==(source.nmg.dwSize==full),"baseline negative control follows real serialized length");
            Check(wire.Header()->nType==NET_MSG_GCTRL_REQ_SKILL,"actual message ID survives byte serialization");
            Check(memcmp(wire.bytes,&source,wire.length)==0,"byte-exact compact/full payload is not mutated");
            SNETPC_REQ_SKILL decoded;
            memset(&decoded,0,sizeof(decoded));
            memcpy(&decoded,wire.bytes,wire.length);
            Check(decoded.wTARGET_NUM==count&&decoded.skill_id==source.skill_id,"count and skill survive compact/full byte roundtrip");
            for(WORD index=0;index<count;++index)
                Check(decoded.sTARGET_IDS[index].GETCROW()==CROW_MOB&&decoded.sTARGET_IDS[index].GETID()==DWORD(1000)+index,"only declared target entries survive compact/full roundtrip");
        }
    }

    // Every short prefix is backed by exactly that many readable bytes.
    // Header-only fixtures also cover overlarge declarations without enough
    // readable memory for the count: they must fail on size before any read.
    for(DWORD size=0;size<prefix;++size)
    {
        GuardedPacket wire(size<sizeof(NET_MSG_GENERIC)?sizeof(NET_MSG_GENERIC):size);
        wire.Header()->dwSize=size;
        wire.Header()->nType=NET_MSG_GCTRL_REQ_SKILL;
        CheckPacketGuard(wire.Header(),false);
    }
    const DWORD oversized[]={full+1,full+4,0x7FFFFFFFUL,0xFFFFFFFFUL};
    for(unsigned index=0;index<sizeof(oversized)/sizeof(oversized[0]);++index)
    {
        GuardedPacket wire(sizeof(NET_MSG_GENERIC));
        wire.Header()->dwSize=oversized[index];
        wire.Header()->nType=NET_MSG_GCTRL_REQ_SKILL;
        CheckPacketGuard(wire.Header(),false);
    }

    // Cross every bounded count with every possible small advertised size,
    // plus both over-capacity WORD boundary values. The count is readable
    // here, but no count/length mismatch may gain admission through full size.
    for(unsigned index=0;index<EMTARGET_NET+3;++index)
    {
        const WORD count=index<=EMTARGET_NET?WORD(index):(index==EMTARGET_NET+1?WORD(25):WORD(65535));
        SNETPC_REQ_SKILL packet;
        packet.wTARGET_NUM=count;
        for(DWORD size=0;size<=full+8;++size)
        {
            packet.nmg.dwSize=size;
            const bool expected=count<=EMTARGET_NET&&
                (size==full||size==prefix+DWORD(count)*sizeof(STARID));
            CheckPacketGuard(&packet.nmg,expected);
        }
        // Also put each count exactly at the page boundary. No target read is
        // needed by layout validation, even if the declared count is forged.
        GuardedPacket wire(prefix);
        memcpy(wire.bytes,&packet,prefix);
        wire.Header()->dwSize=prefix;
        CheckPacketGuard(wire.Header(),count==0);
    }
}

#ifdef RANLIFE_HAVE_SKILL_REQUEST
static void ActualRequestHelperRegression()
{
    GLChar actor;
    GLSKILL skill;
    skill.m_sBASIC.sNATIVEID=SNATIVEID(WORD(7),WORD(42));
    skill.m_sBASIC.dwMAXLEVEL=9;
    const D3DXVECTOR3 position(12.5f,3.5f,-42.5f);
    const EMCROW crows[]={CROW_MOB,CROW_PC};
    const DWORD ids[]={0,1600,20000,20499,65534};
    for(unsigned crowIndex=0;crowIndex<2;++crowIndex)
        for(unsigned idIndex=0;idIndex<5;++idIndex)
            for(WORD level=0;level<SKILL::MAX_LEVEL;++level)
            {
                GLMSG::SNETPC_REQ_SKILL request;
                Check(RanLife::PrepareSkillRequest(actor,skill,level,crows[crowIndex],ids[idIndex],position,request),"actual helper accepts valid single target");
                Check(request.skill_id==skill.m_sBASIC.sNATIVEID,"actual helper selects skill native ID");
                Check(request.vTARPOS.x==position.x&&request.vTARPOS.y==position.y&&request.vTARPOS.z==position.z,"actual helper uses authoritative target position");
                Check(request.fSum_TarRange==80.5f&&request.wBodyRadius==6&&request.wAttRange==12,"actual helper fills actor range evidence");
                Check(request.wSkillRangeApply==100+level&&request.wSkillRangeTar==30,"actual helper fills learned-level skill range");
                Check(request.fAttVelo==1.25f&&request.fAttVeloItem==1.5f,"actual helper fills actor attack speed evidence");
                Check(request.wTARGET_NUM==1&&request.sTARGET_IDS[0].GETCROW()==crows[crowIndex]&&request.sTARGET_IDS[0].GETID()==ids[idIndex],"actual helper retains self/mob/PvP target and IDs");
                Check(request.nmg.nType==NET_MSG_GCTRL_REQ_SKILL&&request.nmg.dwSize==sizeof(request),"actual helper keeps direct-call full object header");
                Check(ActualSkillSizeGuard(&request.nmg)==S_OK,"actual AI helper passes bounded canonical guard without protocol change");
            }
    GLMSG::SNETPC_REQ_SKILL invalidLevel;
    Check(!RanLife::PrepareSkillRequest(actor,skill,WORD(SKILL::MAX_LEVEL),CROW_MOB,1600,position,invalidLevel),"actual helper rejects global max rank overflow");
    Check(!invalidLevel.wTARGET_NUM&&invalidLevel.nmg.dwSize==sizeof(invalidLevel),"rejected level leaves packet untouched");
    skill.m_sBASIC.dwMAXLEVEL=3;
    GLMSG::SNETPC_REQ_SKILL invalidLearned;
    Check(!RanLife::PrepareSkillRequest(actor,skill,3,CROW_MOB,1600,position,invalidLearned),"actual helper rejects per-skill max rank overflow");
    skill.m_sBASIC.dwMAXLEVEL=9;
    GLMSG::SNETPC_REQ_SKILL invalidCrow;
    Check(!RanLife::PrepareSkillRequest(actor,skill,0,CROW_NPC,1600,position,invalidCrow),"actual helper rejects non-PC non-mob target");
    GLMSG::SNETPC_REQ_SKILL invalidID;
    Check(!RanLife::PrepareSkillRequest(actor,skill,0,CROW_MOB,65536,position,invalidID),"actual helper rejects target ID truncation");
    GLMSG::SNETPC_REQ_SKILL sentinelID;
    Check(!RanLife::PrepareSkillRequest(actor,skill,0,CROW_MOB,65535,position,sentinelID),"actual helper rejects null target sentinel");
    GLMSG::SNETPC_REQ_SKILL reused;
    Check(reused.ADDTARGET(CROW_MOB,1600)!=FALSE,"negative reused request fixture appends initial target");
    Check(!RanLife::PrepareSkillRequest(actor,skill,0,CROW_MOB,1601,position,reused),"actual helper rejects reused multi-target request");
    Check(reused.wTARGET_NUM==1&&reused.nmg.dwSize==67,"reused request rejection does not append or normalize");
    const unsigned long bits[]={0x7FC00000UL,0x7F800000UL,0xFF800000UL};
    for(unsigned bad=0;bad<3;++bad)
    {
        float value=0;memcpy(&value,&bits[bad],sizeof(value));
        for(unsigned axis=0;axis<3;++axis)
        {
            D3DXVECTOR3 invalidPosition=position;
            if(axis==0)invalidPosition.x=value;
            if(axis==1)invalidPosition.y=value;
            if(axis==2)invalidPosition.z=value;
            GLMSG::SNETPC_REQ_SKILL badPosition;
            Check(!RanLife::PrepareSkillRequest(actor,skill,0,CROW_MOB,1600,invalidPosition,badPosition),"actual helper rejects nonfinite coordinates on every axis");
        }
    }
}
#endif

int main()
{
    ActualPacketRegression();
    ActualWireBoundaryRegression();
#ifdef RANLIFE_HAVE_SKILL_REQUEST
    ActualRequestHelperRegression();
#endif
    printf("RanLife actual skill packet: PASS (%u checks) pointer=%lu header=%lu packet=%lu target=%lu; actual compact/full guard, prior strict negative control, NOACCESS boundary; no live client/server\n",
        checks,static_cast<unsigned long>(sizeof(void*)),static_cast<unsigned long>(sizeof(NET_MSG_GENERIC)),
        static_cast<unsigned long>(sizeof(GLMSG::SNETPC_REQ_SKILL)),static_cast<unsigned long>(sizeof(STARID)));
    return 0;
}
