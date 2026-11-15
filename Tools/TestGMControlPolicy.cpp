#include "../Lib_Client/G-Logic/RanLife/RanLifeGMControlPolicy.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeGMEventPolicy.h"
#include "../Lib_ClientUI/Interface/GMConsolePolicy.h"
#include <stdio.h>
#include <stdlib.h>
static unsigned checks=0;
static void Check(bool ok,const char* text)
{ ++checks; if (!ok) { printf("FAIL: %s\n",text); exit(1); } }
int main()
{
    using namespace RanLifeGm;
    using RanLifeGmEvent::SchoolExitGate;
    const unsigned long tyranny[3][2]={{2,18},{0,1},{6,24}};
    for(unsigned school=0;school<3;++school)
    {
        for(unsigned index=0;index<2;++index)
            Check(SchoolExitGate(RanLifeGmEvent::TYRANNY,222,school,index)==tyranny[school][index],
                "Tyranny uses its own school's two native outbound gates");
        Check(SchoolExitGate(RanLifeGmEvent::EMPERIUM,191,school,0)==7+school,
            "Emperium uses its own school's native outbound gate");
        Check(SchoolExitGate(RanLifeGmEvent::EMPERIUM,191,school,1)==0xffffffffUL,
            "Emperium has one outbound gate per school");
    }
    Check(SchoolExitGate(RanLifeGmEvent::TYRANNY,222,3,0)==0xffffffffUL &&
        SchoolExitGate(RanLifeGmEvent::TYRANNY,222,2,2)==0xffffffffUL &&
        SchoolExitGate(RanLifeGmEvent::TYRANNY,(1UL<<16)|222,2,0)==0xffffffffUL &&
        SchoolExitGate(RanLifeGmEvent::TYRANNY,191,2,0)==0xffffffffUL &&
        SchoolExitGate(RanLifeGmEvent::EMPERIUM,222,2,0)==0xffffffffUL &&
        SchoolExitGate(RanLifeGmEvent::SCHOOL_WARS,222,2,0)==0xffffffffUL,
        "exit routing excludes wrong schools, slots, submaps, and events");
    const unsigned long map=27, maxMap=(65534UL<<16)|65534UL;
    Check(ValidMap(0) && ValidMap(maxMap),"all native map boundaries retained");
    Check(!ValidMap(65535) && !ValidMap(65535UL<<16) && !ValidMap(0xffffffffUL),"sentinel maps rejected");
    for (unsigned long size=2;size<=8;++size)
    {
        Check(Valid(ACTION_PARTY,map,size,size),"one complete party accepted");
        Check(Valid(ACTION_PARTY,map,450,size),"large requested cohort accepted");
        Check(!Valid(ACTION_PARTY,map,size-1,size),"cannot form a party below requested size");
        Check(!Valid(ACTION_PARTY,map,451,size),"AI roster cap enforced");
    }
    Check(!Valid(ACTION_PARTY,map,25,1) && !Valid(ACTION_PARTY,map,25,9),"native party size cap");
    for (unsigned long action=ACTION_GUILD_CREATE;action<=ACTION_GUILD_STATUS;action+=5)
    {
        Check(Valid(action,20050,0,0) && Valid(action,20499,0,0),"guild accepts only hunters in reserved pool");
        Check(!Valid(action,1,0,0) && !Valid(action,20000,0,0),"real users and town AI excluded");
        Check(!Valid(action,20500,0,0) && !Valid(action,20049,0,0),"guild identity boundaries");
        Check(!Valid(action,20050,1,0),"client cannot supply a generated club ID");
        Check(!Valid(action,20050,0,0x47464348UL),"client cannot request the trusted server fee phase");
    }
    Check(Valid(ACTION_EVENT_PVP,map,1,0) && Valid(ACTION_EVENT_PVP,maxMap,450,0),"PVP request numeric limits");
    Check(!Valid(ACTION_EVENT_PVP,map,0,0) && !Valid(ACTION_EVENT_PVP,map,451,0),"PVP roster bounds");
    Check(!Valid(ACTION_EVENT_PVP,map,1,1),"PVP carries no unauthenticated option flags");
    for (unsigned long kind=0;kind<=2;++kind)
        Check(Valid(ACTION_EVENT_OBJECTIVE,map,25,kind),"known objective kind accepted");
    Check(!Valid(ACTION_EVENT_OBJECTIVE,map,25,3),"unknown objective kind rejected");
    for (unsigned long action=ACTION_EVENT_STOP;action<=ACTION_EVENT_STATUS;++action)
    {
        Check(Valid(action,map,0,0),"stop/status numeric shape");
        Check(!Valid(action,map,1,0) && !Valid(action,map,0,1),"stop/status reject hidden arguments");
    }
    Check(!Valid(0,map,25,5) && !Valid(1000,map,25,5) && !Valid(1008,map,25,5),"unknown actions rejected");
    const unsigned long guildBase=EventProfile(150,147,0,1,0);
    const unsigned long guild=guildBase | EventGuildOption(20050);
    Check(EventGuildLeader(guild)==20050 && EventGuildLeader(guildBase | EventGuildOption(20499))==20499,
        "both reserved guild leader bounds round-trip");
    Check(EventLevel(guild)==150 && EventSkillTier(guild)==147 && EventRole(guild)==1 &&
        EventSchool(guild)==0 && EventTarget(guild)==0,"guild selector preserves packed profile fields");
    Check(Valid(ACTION_EVENT_PLAN,222,8,guild) && Valid(ACTION_EVENT_PLAN,191,16,guild),
        "guild minimum and default accepted on native event maps");
    Check(!Valid(ACTION_EVENT_PLAN,222,7,guild) && !Valid(ACTION_EVENT_PLAN,222,17,guild),
        "guild roster stays in range 8-16");
    Check(!Valid(ACTION_EVENT_PLAN,222,16,guildBase | (451UL<<23)),
        "invalid packed guild ordinal rejected");
    Check(!Valid(ACTION_EVENT_PLAN,222,16,EventProfile(150,148,0,1,0) | EventGuildOption(20050)),
        "guild skill cap 147 enforced");
    Check(Valid(ACTION_EVENT_ORDER,222,0,EventProfile(0,147,0,4,1) | EventGuildOption(20499)) &&
        !Valid(ACTION_EVENT_ORDER,222,0,guild),"only guild planning sets roster level");
    Check(Valid(ACTION_EVENT_PLAN,222,450,EventProfile(135,127,0,1,0)),
        "legacy generic roster count and profile remain valid");
    unsigned long value=99;
    Check(GMConsolePolicy::Number("0",0,65534,value) && value==0,"zero map component accepted");
    Check(GMConsolePolicy::Number("65534",0,65534,value) && value==65534,"max map component accepted");
    const char* bad[]={"","-1","+1","1.0","1e2"," 25","25 ","25\n","1/2","4294967296","999999999999999999999999"};
    for (unsigned i=0;i<sizeof(bad)/sizeof(bad[0]);++i)
    {
        value=99; Check(!GMConsolePolicy::Number(bad[i],0,65534,value) && value==99,
            "invalid field input rejected without overwriting a prior value");
    }
    Check(!GMConsolePolicy::Number("65535",0,65534,value),"sentinel cannot be typed as a map field");
    Check(!GMConsolePolicy::Number("1",2,8,value),"party field min size");
    Check(!GMConsolePolicy::Number("9",2,8,value),"party field max size");
    Check(MessageChunk(NULL,100,100)==0 && MessageChunk("",0,100)==0,"empty feedback does not loop");
    const std::string word(101,'A');
    Check(MessageChunk(word.c_str(),100,100)==100,"exact chat limit retained");
    Check(MessageChunk(word.c_str(),101,100)==100,"long token bounded to chat limit");
    const std::string words=std::string(95,'A')+" "+std::string(20,'B');
    Check(MessageChunk(words.c_str(),static_cast<unsigned long>(words.size()),100)==95,"feedback splits at a word boundary");
    std::string restored; const std::string report="Guild control report: "+words+" club=42 leader=20050 pending=no";
    unsigned long offset=0;
    while (offset<report.size())
    {
        while (offset<report.size() && report[offset]==' ') ++offset;
        const unsigned long n=MessageChunk(report.c_str()+offset,static_cast<unsigned long>(report.size())-offset,100);
        if (!n) break;
        Check(n<=100,"all feedback packets meet the actual 100-byte chat cap");
        if (!restored.empty()) restored+=' ';
        restored.append(report,offset,n); offset+=n;
    }
    Check(restored==report,"long feedback retains every status and ID across packets");
    printf("PASS: %u GM control request/parameter boundary checks\n",checks);
    return 0;
}
