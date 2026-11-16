// Actual inventory transaction and native RNG tests; no live world or SQL.
#include "../Lib_Client/stdafx.h"
#include "../Lib_Client/G-Logic/Global260CraftTransaction.h"
#include "../Lib_Client/G-Logic/GLItemMixMan.h"
#include "../Lib_Client/G-Logic/GLItemLMT.h"
#include "../Lib_Client/G-Logic/Global260ProductionQuests.h"
#include "../Lib_Engine/Common/SerialMemory.h"
#include "../Lib_Engine/Common/Unzipper.h"
#include "../Lib_Engine/Crypt.h"
#include "../Lib_Engine/G-Logic/GLogic.h"
#include <cstdio>
#include <map>
#include <set>
#include <vector>
#include <stdexcept>
#include <new>
#include <cstdlib>

namespace seqrandom { extern WORD n_wDetail,n_wIterate;extern std::vector<WORD> n_vecBuffer; }
static unsigned checks=0,rollCalls=0,prepareCalls=0,lastRate=0,committedPasses=0,abortedPasses=0,questCases=0;
static bool forceResult=false;
static void check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
static unsigned countArgument(const char* text)
{
    char* end=NULL;const unsigned long value=strtoul(text,&end,10);
    check(text&&text[0]&&end&&!*end&&value<=100000,"expected-count argument must be an unsigned integer <=100000");
    return unsigned(value);
}
static SNATIVEID id(unsigned m,unsigned s){SNATIVEID n;n.wMainID=WORD(m);n.wSubID=WORD(s);return n;}
static std::map<DWORD,SITEM> catalog;
static std::vector<ITEM_MIX> recipes;
static bool countedRoll(DWORD rate){++rollCalls;lastRate=rate;return forceResult;}
static bool prepare(SITEMCUSTOM& item)
{
    ++prepareCalls;item.lnGenNum=GLITEMLMT::GetInstance().RegItemGen(item.sNativeID,EMGEN_SHOP);
    return item.lnGenNum>0;
}
static bool prepareFailure(SITEMCUSTOM&){++prepareCalls;throw std::bad_alloc();}
static Global260Craft::Step failStep=Global260Craft::CLONED;
static unsigned failIndex=0;
static bool checkpoint(Global260Craft::Step step,unsigned index){return step!=failStep||index!=failIndex;}
static bool allocationFailure(Global260Craft::Step step,unsigned){if(step==Global260Craft::COMMIT_READY)throw std::bad_alloc();return true;}
static void registerItem(const SITEM& data)
{
    GLItemMan& man=GLItemMan::GetInstance();if(man.GetItem(data.sBasicOp.sNativeID))return;
    CItemNode node;node.m_sItem=data;node.m_sItem.sGenerateOp.dwSpecID=0;node.m_sItem.sGenerateOp.bGenEnable=FALSE;
    check(man.InsertItem(data.sBasicOp.sNativeID,&node,true)!=FALSE,"actual isolated native item definition registration");
}
static std::vector<unsigned char> snapshot(GLInventory& inv)
{
    std::vector<unsigned char> bytes;WORD shape[]={inv.GetSizeX(),inv.GetSizeY(),inv.GETAddLine(),WORD(inv.IsLimit())};
    bytes.insert(bytes.end(),reinterpret_cast<unsigned char*>(shape),reinterpret_cast<unsigned char*>(shape)+sizeof(shape));
    GLInventory::CELL_MAP* cells=inv.GetItemList();
    for(GLInventory::CELL_MAP::iterator i=cells->begin();i!=cells->end();++i)
    {unsigned char* p=reinterpret_cast<unsigned char*>(i->second);bytes.insert(bytes.end(),p,p+sizeof(SINVENITEM));}
    return bytes;
}
struct Case
{
    ITEM_MIX recipe;GLInventory inventory;SITEMCUSTOM output;LONGLONG gold;
    const SINVENITEM* selected[ITEMMIX_ITEMNUM];
    int equipment;SINVENITEM sentinel,gear;
    Case(const ITEM_MIX& source,bool split):recipe(source),inventory(6,10),output(source.sResultItem.sNID),gold(2000000),equipment(-1)
    {
        GLItemMan& man=GLItemMan::GetInstance();GLItemMixMan::GetInstance().SortMeterialItem(recipe);
        const SITEM& result=catalog[recipe.sResultItem.sNID.dwID];registerItem(result);inventory.SetAddLine(6,false);
        output.wTurnNum=1;output.cGenType=EMGEN_SHOP;output.cChnID=1;output.cFieldID=2;output.tBORNTIME=1234567;
        if(result.sBasicOp.bItemColor){output.wColor1=result.sBasicOp.wItemColor1;output.wColor2=result.sBasicOp.wItemColor2;}
        for(int i=0;i<ITEMMIX_ITEMNUM;++i)
        {
            selected[i]=NULL;const ITEMMIX_DATA& row=recipe.sMeterialItem[i];if(row.sNID==SNATIVEID(false))continue;
            check(catalog.count(row.sNID.dwID)!=0,"fixture definition present in actual native catalog");
            const SITEM& definition=catalog[row.sNID.dwID];registerItem(definition);SITEMCUSTOM object(row.sNID);object.wTurnNum=row.nNum;
            if(definition.sBasicOp.bItemColor){object.wColor1=definition.sBasicOp.wItemColor1;object.wColor2=definition.sBasicOp.wItemColor2;}
            if(definition.sBasicOp.emItemType==ITEM_SUIT){check(equipment<0,"one fixture armor input");equipment=i;}
            if(split&&definition.ISPILE()&&row.nNum>1)
            {
                object.wTurnNum=WORD(row.nNum-1);check(inventory.InsertItem(object)!=FALSE,"native split stack first");
                object.wTurnNum=1;check(inventory.InsertItem(object)!=FALSE,"native split stack second");
            }
            else check(inventory.InsertItem(object)!=FALSE,"native fixture input insert");
            selected[i]=inventory.FindItem(row.sNID);
        }
        check(equipment>=0,"fixture equipment input exists");
        check(catalog.count(id(950,264).dwID)!=0,"unrelated sentinel definition exists");
        registerItem(catalog[id(950,264).dwID]);SITEMCUSTOM other(id(950,264));other.wTurnNum=3;
        check(inventory.InsertItem(other,5,9,true)!=FALSE,"unrelated item in locked-row position");
        GLInventory::CELL_MAP* cells=inventory.GetItemList();
        for(GLInventory::CELL_MAP::iterator it=cells->begin();it!=cells->end();++it)
        {
            it->second->wItemStock=17;it->second->wItemPrice=31;it->second->wItemCtg=4;
            it->second->wCurrency=2;it->second->wDiscount=9;it->second->wBackX=1;it->second->wBackY=2;
            strcpy_s(it->second->szPurKey,"preserved-shop-metadata");
        }
        sentinel=*inventory.GetItem(5,9);gear=*selected[equipment];
    }
    unsigned count(SNATIVEID native) {return inventory.CountTurnItem(native);}
};
static void resetRoll(bool success){forceResult=success;rollCalls=prepareCalls=lastRate=0;}
static bool commit(Case& c,bool split,Global260Craft::Outcome& outcome,Global260Craft::Checkpoint point=NULL,
    Global260Craft::PrepareOutput factory=&prepare)
{
    return Global260Craft::Commit(c.recipe,c.inventory,c.gold,c.recipe.wLevelReq,c.output,
        split?NULL:c.selected,outcome,point,!forceResult,&countedRoll,factory);
}
static void outcomeCases(const ITEM_MIX& recipe)
{
    for(int split=0;split<2;++split)for(int success=0;success<2;++success)
    {
        Case c(recipe,split!=0);resetRoll(success!=0);Global260Craft::Outcome outcome;
        std::map<DWORD,unsigned> before;
        for(int i=0;i<ITEMMIX_ITEMNUM;++i)if(c.recipe.sMeterialItem[i].sNID!=SNATIVEID(false))before[c.recipe.sMeterialItem[i].sNID.dwID]=c.count(c.recipe.sMeterialItem[i].sNID);
        const LONGLONG gold=c.gold;
        check(commit(c,split!=0,outcome),"success or failed roll is a committed transaction");
        check(outcome.succeeded==(success!=0)&&rollCalls==1&&lastRate==recipe.dwRate,"single server roll receives exact recipe chance");
        check(c.gold==gold-recipe.dwPrice&&outcome.goldBefore==gold&&outcome.goldAfter==c.gold,"gold charged exactly once for either committed outcome");
        check(prepareCalls==unsigned(success),"output provenance prepared only after successful roll");
        for(int j=0;j<ITEMMIX_ITEMNUM;++j)
        {
            const ITEMMIX_DATA& r=c.recipe.sMeterialItem[j];if(r.sNID==SNATIVEID(false))continue;
            const unsigned used=!success&&r.bKeepOnFail?0:r.nNum;
            check(c.count(r.sNID)==before[r.sNID.dwID]-used,"success consumes all; failure consumes only non-kept inputs");
        }
        if(success)
        {
            SINVENITEM* result=c.inventory.GetItem(outcome.inserted.wPosX,outcome.inserted.wPosY);
            check(result&&result->sItemCustom.sNativeID==recipe.sResultItem.sNID&&result->sItemCustom.wTurnNum==1,"exactly one actual native result on success");
            check(result->sItemCustom.lnGenNum>0&&result->sItemCustom.cGenType==EMGEN_SHOP&&result->sItemCustom.tBORNTIME==1234567,"success result provenance retained");
            check(result->wItemStock==0&&result->wItemPrice==0&&result->szPurKey[0]==0,"new result does not inherit input shop metadata");
        }
        else
        {
            check(c.count(recipe.sResultItem.sNID)==0,"failed roll creates no result");
            if(c.recipe.sMeterialItem[c.equipment].bKeepOnFail)
            {
                SINVENITEM* kept=c.inventory.GetItem(c.gear.wPosX,c.gear.wPosY);
                check(kept&&memcmp(kept,&c.gear,sizeof(SINVENITEM))==0,"kept crafted base retains every metadata byte and position");
            }
        }
        check(memcmp(c.inventory.GetItem(5,9),&c.sentinel,sizeof(SINVENITEM))==0,"unrelated inventory metadata survives both outcomes");
        ++committedPasses;
    }
}
static void rollbackCases(const ITEM_MIX& recipe)
{
    using namespace Global260Craft;
    for(int split=0;split<2;++split)for(int success=0;success<2;++success)
    {
        const Step stages[]={CLONED,ROLLED,RESULT_INSERT,CONSUMED,COMMIT_READY};
        for(unsigned stage=0;stage<sizeof(stages)/sizeof(stages[0]);++stage)
        {
            if(!success&&stages[stage]==RESULT_INSERT)continue;
            Case c(recipe,split!=0);const std::vector<unsigned char> before=snapshot(c.inventory);const LONGLONG gold=c.gold;
            resetRoll(success!=0);Outcome outcome;failStep=stages[stage];failIndex=failStep==CONSUMED?1:0;
            check(!commit(c,split!=0,outcome,&checkpoint),"injected transaction checkpoint failure rejected");
            check(snapshot(c.inventory)==before&&c.gold==gold,"all live inventory bytes and gold unchanged after injected abort");
            check(prepareCalls==0,"aborted transaction never registers output identity");
            check(rollCalls==(failStep==CLONED?0U:1U),"abort path cannot double-roll");++abortedPasses;
        }
        {
            Case c(recipe,split!=0);const std::vector<unsigned char> before=snapshot(c.inventory);const LONGLONG gold=c.gold;
            resetRoll(success!=0);Outcome outcome;
            check(!commit(c,split!=0,outcome,&allocationFailure),"memory allocation exception rejected");
            check(snapshot(c.inventory)==before&&c.gold==gold&&prepareCalls==0,"allocation exception preserves live inventory/gold/provenance");++abortedPasses;
        }
        if(success)
        {
            Case c(recipe,split!=0);const std::vector<unsigned char> before=snapshot(c.inventory);const LONGLONG gold=c.gold;
            resetRoll(true);Outcome outcome;
            check(!commit(c,split!=0,outcome,NULL,&prepareFailure),"provenance preparation allocation exception rejected");
            check(snapshot(c.inventory)==before&&c.gold==gold&&prepareCalls==1&&rollCalls==1,"late success-only allocation failure still rolls back inventory and gold");++abortedPasses;
        }
    }
}
static void rejectCases(const ITEM_MIX& recipe)
{
    using namespace Global260Craft;
    {
        Case c(recipe,false);c.gold=recipe.dwPrice-1;const std::vector<unsigned char> before=snapshot(c.inventory);const LONGLONG gold=c.gold;
        resetRoll(true);Outcome o;check(!commit(c,false,o),"insufficient gold rejected before roll");
        check(snapshot(c.inventory)==before&&c.gold==gold&&rollCalls==0&&prepareCalls==0,"invalid-money request mutates nothing and does not roll");
    }
    {
        Case c(recipe,false);const std::vector<unsigned char> before=snapshot(c.inventory);resetRoll(true);Outcome o;
        check(!Commit(c.recipe,c.inventory,c.gold,WORD(c.recipe.wLevelReq-1),c.output,c.selected,o,NULL,true,&countedRoll,&prepare),"low level rejected before roll");
        check(snapshot(c.inventory)==before&&rollCalls==0&&prepareCalls==0,"low-level request never rolls or consumes");
    }
    {
        Case c(recipe,false);SINVENITEM* gear=c.inventory.GetItem(c.gear.wPosX,c.gear.wPosY);gear->sItemCustom.cDEFENSE=1;
        const std::vector<unsigned char> before=snapshot(c.inventory);resetRoll(false);Outcome o;
        check(!commit(c,false,o),"enhanced input rejected even if random outcome would fail");
        check(snapshot(c.inventory)==before&&rollCalls==0&&prepareCalls==0,"modified gear fully protected before random draw");
    }
    {
        Case c(recipe,false);SITEMCUSTOM filler(id(950,264));unsigned filled=0;
        while(c.inventory.InsertItem(filler)){check(++filled<100,"bounded full-bag fixture");}
        const std::vector<unsigned char> before=snapshot(c.inventory);const LONGLONG gold=c.gold;resetRoll(false);Outcome o;
        check(!commit(c,false,o),"full bag rejected before either chance outcome");
        check(snapshot(c.inventory)==before&&c.gold==gold&&rollCalls==0,"full-bag rejection cannot charge a failed roll");
    }
}
static void nativeRates()
{
    std::set<DWORD> rates;for(unsigned n=0;n<recipes.size();++n)rates.insert(recipes[n].dwRate);
    for(std::set<DWORD>::const_iterator r=rates.begin();r!=rates.end();++r)
    {
        seqrandom::n_wDetail=4;seqrandom::n_wIterate=0;seqrandom::n_vecBuffer.resize(10000);
        for(unsigned q=0;q<10000;++q)seqrandom::n_vecBuffer[q]=WORD(q);
        unsigned passed=0;for(unsigned k=0;k<10000;++k)if(*r>0&&(*r>=100||RANDOM_GEN(float(*r))))++passed;
        check(passed==(*r>=100?10000:*r*100+1),"actual server RNG uses configured chance, not hardcoded success");
        printf("NATIVE_CHANCE percent=%lu passedPer10000=%u\n",*r,passed);
    }
}
struct QuestServer
{
    unsigned messages;QuestServer():messages(0){}
    void SENDTOCLIENT(DWORD,LPVOID message)
    {
        check(static_cast<NET_MSG_GENERIC*>(message)->nType==NET_MSG_GCTRL_QUEST_PROG_MOBKILL,"actual quest progress packet type");
        ++messages;
    }
};
struct QuestCharacter
{
    WORD m_wLevel;DWORD m_dwClientID;GLQuestPlay m_cQuestPlay;
    QuestCharacter():m_wLevel(260),m_dwClientID(77){}
    bool CannotSettle(GLQUEST*){return false;} // Inspect proof only; do not emulate rewards.
    void DoQuestProgress(GLQUESTPROG*){check(false,"quest reward routing deliberately not executed in offline adapter");}
    void start(DWORD quest)
    {
        GLQUESTPROG before;before.m_sNID.dwID=Global260ProductionQuests::Prerequisite(quest);before.m_bCOMPLETE=true;
        check(m_cQuestPlay.InsertEnd(before),"native completed prerequisite insertion");
        GLQUEST* definition=GLQuestMan::GetInstance().Find(quest);check(definition!=NULL,"actual production quest definition exists");
        GLQUESTPROG active;check(active.START(definition,NULL),"actual native quest START");
        check(m_cQuestPlay.InsertProc(active),"actual native quest progress insertion");
    }
};
static void questOutcomes(const char* questFolder)
{
    GLQuestMan& manager=GLQuestMan::GetInstance();std::string path=questFolder;
    if(path.empty()||(path[path.size()-1]!='/'&&path[path.size()-1]!='\\'))path+='/';manager.SetPath(path.c_str());
    GLOGIC::strQUEST_ZIPFILE=path+"Quest.rcc";
    check(CUnzipper::LOADFILE_RCC(GLOGIC::strQUEST_ZIPFILE)!=FALSE,"actual current production quest RCC mount");
    GLOGIC::bGLOGIC_ZIPFILE=TRUE;
    for(DWORD q=9011;q<=9012;++q)
    {
        char name[64];sprintf(name,"global260-%lu.qst",q);GLQUEST* definition=new GLQUEST;
        check(definition->LOAD(name),"actual native production quest file load");GLQuestMan::SNODE node;node.pQUEST=definition;
        manager.Insert(q,node);check(Global260ProductionQuests::DefinitionSafe(*definition),"actual production quest shape remains valid");
    }
    std::set<unsigned> covered;
    for(unsigned i=0;i<recipes.size();++i)
    {
        const ITEM_MIX& r=recipes[i];if(r.sResultItem.sNID.wMainID!=2800)continue;
        const unsigned variant=r.dwKey>=526?4:(r.sResultItem.sNID.wSubID%2?3:2);
        if(!covered.insert(variant).second)continue;
        const DWORD q=r.sResultItem.sNID.wSubID%2?9012:9011;
        for(unsigned success=0;success<2;++success)
        {
            Case c(r,false);QuestCharacter character;character.start(q);QuestServer server;
            resetRoll(success!=0);Global260Craft::Outcome outcome;check(commit(c,false,outcome),"native transaction completes before quest adapter");
            // Same published outcome as the production GLChar wrapper. The
            // transaction and production quest policy themselves are actual code.
            if(outcome.succeeded)Global260ProductionQuests::OnCraft(character,server,r,&QuestCharacter::CannotSettle);
            GLQUESTPROG* active=character.m_cQuestPlay.FindProc(q);check(active!=NULL,"quest proof retained without offline reward routing");
            check(active->m_sSTEP_PROG.m_dwNUM_MOBKILL==success&&active->m_sSTEP_PROG.m_bMOBKILL_ALL==(success!=0),"failed roll gives no proof; actual successful craft marks proof once");
            check(server.messages==success,"quest progress message emitted only for successful result");
            if(success)
            {
                Global260ProductionQuests::OnCraft(character,server,r,&QuestCharacter::CannotSettle);
                check(server.messages==1,"replayed successful notification cannot double-credit quest proof");
            }
            ++questCases;
        }
    }
    check(covered.size()==3,"old tier2 tier3 and new230-to260 craft paths covered");
}
int main(int argc,char** argv)
{
    if(argc!=6)
    {
        fprintf(stderr,"usage: NativeCraftChanceTests item.isf ItemMix.ims questFolder expectedItems expectedManaged\n");
        return 2;
    }
    if(!AfxWinInit(GetModuleHandle(NULL),NULL,GetCommandLine(),0))return 2;
    try
    {
        const unsigned expectedItems=countArgument(argv[4]),expectedManaged=countArgument(argv[5]);
        check(expectedManaged>0&&expectedManaged<GLItemMixMan::ITEMMIX_MAXKEY,"managed recipe count must be explicitly specified");
        CDebugSet::SetErrorParam_File(FALSE,FALSE,FALSE,FALSE,"");CDebugSet::SetErrorParam_Version(FALSE,FALSE,"");
        CCrypt::bEngineDebug=FALSE;CCrypt::bCryptRCC=TRUE;GLOGIC::bGLOGIC_ZIPFILE=FALSE;GLOGIC::bGLOGIC_PACKFILE=FALSE;
        CSerialFile input;check(input.OpenFile(FOT_READ,argv[1])!=FALSE,"native item fixture file open");
        char type[128]={0};DWORD version=0;input.GetFileType(type,128,version);
        check(!strcmp(type,"GLITEM")&&version==0x301,"supported native fixture item header");input.SetEncodeType(EMBYTECRYPT_ITEM301);
        DWORD count=0;input>>count;check(count>0&&count<100000&&(!expectedItems||count==expectedItems),"item count matches fixture metadata or positive live data");
        for(DWORD i=0;i<count;++i)
        {
            SITEM item;check(item.LoadFile(input,false)!=FALSE,"actual native item definition parse");
            check(catalog.insert(std::make_pair(item.sBasicOp.sNativeID.dwID,item)).second,"native item fixture IDs unique");
        }
        FILE* physical=fopen(argv[1],"rb");check(physical!=NULL,"item fixture can be measured");
        fseek(physical,0,SEEK_END);const long fileBytes=ftell(physical);fclose(physical);
        check(input.GetfTell()==fileBytes-132,"actual native item parser consumes complete fixture");
        check(SUCCEEDED(GLItemMan::GetInstance().OneTimeSceneInit()),"isolated actual item-manager table allocation");
        GLItemMixMan manager;check(SUCCEEDED(manager.LoadFile(argv[2],TRUE)),"native actual chance recipe file parse");
        for(ITEMMIX_KEYMAP_ITER it=manager.m_mapKeyItemMix.begin();it!=manager.m_mapKeyItemMix.end();++it)
        {
            if(!Global260Craft::IsManaged(it->second))continue;recipes.push_back(it->second);
        }
        check(recipes.size()==expectedManaged,"all expected managed chance recipes found");
        for(unsigned n=0;n<recipes.size();++n)outcomeCases(recipes[n]);
        // Cover each rate and keep/drop policy with fault injection and late rejection.
        std::set<std::pair<DWORD,BOOL> > done;
        for(unsigned n=0;n<recipes.size();++n)
        {
            const ITEM_MIX& r=recipes[n];BOOL keep=FALSE;
            for(int m=0;m<ITEMMIX_ITEMNUM;++m)if(r.sMeterialItem[m].sNID!=SNATIVEID(false)&&catalog[r.sMeterialItem[m].sNID.dwID].sBasicOp.emItemType==ITEM_SUIT)keep=r.sMeterialItem[m].bKeepOnFail;
            if(done.insert(std::make_pair(r.dwRate,keep)).second){rollbackCases(r);rejectCases(r);}
        }
        nativeRates();
        questOutcomes(argv[3]);
        printf("PASS_ATOMIC_CRAFT_CHANCE pointerBytes=%u recipes=%u committedOutcomes=%u abortedCases=%u policyVariants=%u questProofAdapterCases=%u checks=%u sql=0 live=0 rewardRouting=0\n",unsigned(sizeof(void*)),unsigned(recipes.size()),committedPasses,abortedPasses,unsigned(done.size()),questCases,checks);
        return 0;
    }
    catch(const std::exception& e){fprintf(stderr,"FAIL_ATOMIC_CRAFT_CHANCE checks=%u reason=%s\n",checks,e.what());return 1;}
}
