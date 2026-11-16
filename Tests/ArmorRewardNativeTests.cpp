// Read-only native data checks. No live server, persistence, SQL or asset rendering.
#include "../Lib_Client/stdafx.h"
#include "../Lib_Client/G-Logic/GLCrowData.h"
#include "../Lib_Client/G-Logic/GLItemMan.h"
#include "../Lib_Client/G-Logic/GLItemMixMan.h"
#include "../Lib_Client/G-Logic/Global260CraftPolicy.h"
#include "../Lib_Client/G-Logic/GLogicData.h"
#include "../Lib_Engine/G-Logic/GLogic.h"
#include "../Lib_Engine/Common/Unzipper.h"
#include "../Lib_Engine/Crypt.h"
#include <cstdio>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <vector>
#include <stdexcept>
#include <cmath>
#include <cstdlib>

namespace seqrandom { extern WORD n_wDetail,n_wIterate;extern std::vector<WORD> n_vecBuffer; }
static unsigned checks=0;
static unsigned expectedItems=0,expectedCrows=0,expectedRecipes=0,expectedManaged=0,legacyAliases=0;
static void check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
static bool same(float a,float b){return fabs(a-b)<0.0001f;}
static unsigned countArgument(const char* text)
{
    char* end=NULL;const unsigned long value=strtoul(text,&end,10);
    check(text&&text[0]&&end&&!*end&&value<=100000,"expected-count argument must be an unsigned integer <=100000");
    return unsigned(value);
}
static void expectedCount(unsigned actual,unsigned expected,const char* why)
{check(actual>0&&(!expected||actual==expected),why);}
static std::string folder(const std::string& p)
{return p+(!p.empty()&&p[p.size()-1]!='/'&&p[p.size()-1]!='\\'?"/":"");}
static SNATIVEID native(unsigned m,unsigned s){SNATIVEID n;n.wMainID=WORD(m);n.wSubID=WORD(s);return n;}
static void grid(){seqrandom::n_wDetail=4;seqrandom::n_wIterate=0;seqrandom::n_vecBuffer.resize(10000);for(unsigned n=0;n<10000;++n)seqrandom::n_vecBuffer[n]=WORD(n);}
struct Choice { bool spec;unsigned main,sub;float weight; };
struct Pool { float rate;unsigned objects;std::vector<Choice> choices;Pool():rate(0),objects(0){} };
struct Binding { unsigned main,sub;std::string files; };
static std::map<std::string,Pool> expectedPools;
static std::vector<Binding> expectedBindings;
static void contracts(const std::string& path)
{
    std::ifstream pools((path+"GenPools.tsv").c_str()),bindings((path+"CrowBindings.tsv").c_str());
    check(bool(pools)&&bool(bindings),"both independent native contracts exist");
    std::string file,kind;float rate,weight;unsigned objects,m,s;
    while(pools>>file>>rate>>objects>>kind>>m>>s>>weight)
    {
        check(kind=="spec"||kind=="item","known generation choice type");
        Pool& p=expectedPools[file];if(!p.choices.empty())check(same(p.rate,rate)&&p.objects==objects,"same pool contract metadata");
        p.rate=rate;p.objects=objects;Choice c;c.spec=kind=="spec";c.main=m;c.sub=s;c.weight=weight;p.choices.push_back(c);
    }
    Binding b;while(bindings>>b.main>>b.sub>>b.files)expectedBindings.push_back(b);
    check(!expectedPools.empty()&&!expectedBindings.empty(),"nonempty reviewed native contracts");
}
static void setup(const std::string& root,bool packed)
{
    const std::string data=folder(root)+"Data/Glogic/",server=folder(root)+"Data/glogicserver/";
    GLOGIC::SetPath(data.c_str());GLOGIC::SetServerPath(server.c_str());
    GLOGIC::bGLOGIC_ZIPFILE=packed;GLOGIC::bGLOGIC_PACKFILE=FALSE;
    GLOGIC::strGLOGIC_ZIPFILE=data+"glogic.rcc";
    GLOGIC::strGLOGIC_SERVER_ZIPFILE=server+"glogicserver.rcc";
    if(packed)
    {
        check(CUnzipper::LOADFILE_RCC(GLOGIC::strGLOGIC_ZIPFILE)!=FALSE,"native Glogic archive mount");
        check(CUnzipper::LOADFILE_RCC(GLOGIC::strGLOGIC_SERVER_ZIPFILE)!=FALSE,"native server archive mount");
    }
}
static std::set<std::string> crowData()
{
    check(!GLItemMan::GetInstance().ValidTable(),"Crow inspection starts before item table; no NPC asset loads");
    GLCrowDataMan& c=GLCrowDataMan::GetInstance();
    check(SUCCEEDED(c.LoadFile("crow.mnsf",FALSE,true)),"actual native entire Crow table load");
    unsigned total=0;
    for(WORD m=0;m<GLCrowDataMan::MAX_CROW_MID;++m)for(WORD s=0;s<GLCrowDataMan::MAX_CROW_SID;++s)if(c.GetCrowData(m,s))++total;
    expectedCount(total,expectedCrows,"native Crow count matches fixture metadata or positive live data");
    std::set<std::string> referenced;
    for(unsigned n=0;n<expectedBindings.size();++n)
    {
        const Binding& e=expectedBindings[n];PCROWDATA row=c.GetCrowData(WORD(e.main),WORD(e.sub));
        check(row!=NULL,"contract Crow exists");
        check(row->m_sGenerate.m_strGenItem==e.files,"native exact Crow generation binding");
        check(!e.files.empty()&&e.files[e.files.size()-1]==';',"final binding token cannot be skipped by native loader");
        std::string rest=e.files;unsigned count=0;size_t split;
        while((split=rest.find(';'))!=std::string::npos)
        {
            std::string token=rest.substr(0,split);check(!token.empty(),"no empty generation filename");
            check(++count<=SCROWDATA::EMMAXGENITEM,"per-Crow native ten-file bound");
            referenced.insert(token);rest.erase(0,split+1);
        }
        check(rest.empty(),"all bound filenames consumed");
        printf("CROW %u/%u files=%u level=%u hp=%lu binding=%s\n",e.main,e.sub,count,row->m_wLevel,row->m_dwHP,e.files.c_str());
    }
    printf("CROW_TABLE records=%u bindings=%u\n",total,unsigned(expectedBindings.size()));
    return referenced;
}
static void items()
{
    GLItemMan& man=GLItemMan::GetInstance();
    check(SUCCEEDED(man.LoadFile("item.isf",FALSE,true)),"actual native entire item table load");
    unsigned total=0;
    for(WORD m=0;m<GLItemMan::MAX_MID;++m)for(WORD s=0;s<GLItemMan::MAX_SID;++s)if(man.GetItem(m,s))++total;
    expectedCount(total,expectedItems,"native item count matches fixture metadata or positive live data");
    printf("ITEM_TABLE records=%u\n",total);
}
static void mixes()
{
    GLItemMixMan server,client;GLItemMan& items=GLItemMan::GetInstance();
    check(SUCCEEDED(server.LoadFile("ItemMix.ims",TRUE)),"actual native server ItemMix load");
    check(SUCCEEDED(client.LoadFile("ItemMix.ims",FALSE)),"actual native client ItemMix load");
    expectedCount(unsigned(server.m_mapKeyItemMix.size()),expectedRecipes,"native recipe count matches fixture metadata or positive live data");
    printf("MIX_NATIVE_MAPS server=%u clientIngredientKeys=%u clientProductKeys=%u\n",unsigned(server.m_mapKeyItemMix.size()),unsigned(client.m_mapStrItemMix.size()),unsigned(client.m_mapKeyProduct.size()));
    // Preserve the explicitly reported preexisting legacy ingredient aliases;
    // require every managed/new row to resolve uniquely on the actual client.
    check(server.m_mapKeyItemMix.size()==client.m_mapKeyProduct.size(),"all native production recipe keys loaded");
    check(server.m_mapKeyItemMix.size()==client.m_mapStrItemMix.size()+legacyAliases,"only the metadata-declared legacy signature aliases exist");
    unsigned managed=0,generic=0;
    for(ITEMMIX_KEYMAP_ITER it=server.m_mapKeyItemMix.begin();it!=server.m_mapKeyItemMix.end();++it)
    {
        ITEM_MIX r=it->second;check(r.dwKey<GLItemMixMan::ITEMMIX_MAXKEY,"recipe key inside editor/runtime native limit");
        check(r.sResultItem.nNum>0&&r.dwRate>0&&r.dwRate<=100,"result count and native percent valid");
        const SITEM* output=items.GetItem(r.sResultItem.sNID);check(output!=NULL,"native recipe output exists");
        server.SortMeterialItem(r);const ITEM_MIX* resolved=client.GetItemMix(r);
        if(Global260Craft::IsManaged(r)||r.dwKey>7)
            check(resolved&&resolved->dwKey==r.dwKey&&resolved->sResultItem.sNID==r.sResultItem.sNID,"native client ingredients select same managed recipe/result as server");
        else check(resolved&&resolved->dwKey==0,"preexisting legacy rows0..7 retain first-recipe ingredient lookup");
        const SITEM* definitions[ITEMMIX_ITEMNUM]={0};
        for(int i=0;i<ITEMMIX_ITEMNUM;++i)
        {
            const ITEMMIX_DATA& material=r.sMeterialItem[i];
            if(material.sNID==SNATIVEID(false)){check(material.nNum==0,"empty native recipe slot count zero");continue;}
            definitions[i]=items.GetItem(material.sNID);
            check(definitions[i]!=NULL&&material.nNum>0,"native recipe input exists with positive quantity");
        }
        if(Global260Craft::IsManaged(r)){++managed;check(Global260Craft::DefinitionValid(r,output,definitions),"managed recipe meets actual compiled server policy");}
        else ++generic;
        printf("MIX key=%lu result=%u/%u rate=%lu gold=%lu level=%u managed=%u",r.dwKey,r.sResultItem.sNID.wMainID,r.sResultItem.sNID.wSubID,r.dwRate,r.dwPrice,r.wLevelReq,Global260Craft::IsManaged(r)?1:0);
        for(int j=0;j<ITEMMIX_ITEMNUM;++j)printf(" input%d=%u/%u:%u:keep%u",j,r.sMeterialItem[j].sNID.wMainID,r.sMeterialItem[j].sNID.wSubID,r.sMeterialItem[j].nNum,r.sMeterialItem[j].bKeepOnFail?1:0);
        printf("\n");
    }
    expectedCount(managed,expectedManaged,"managed recipe count matches the strict source/fixture contract");
    // Actual client manager, not a mirrored signature implementation.
    {
        GLItemMixMan collision;ITEM_MIX a,b;a.dwKey=900;b.dwKey=901;a.dwRate=b.dwRate=100;
        a.sMeterialItem[0].sNID=b.sMeterialItem[0].sNID=native(950,260);
        a.sMeterialItem[0].nNum=b.sMeterialItem[0].nNum=1;
        a.sResultItem.sNID=native(950,261);b.sResultItem.sNID=native(950,262);a.sResultItem.nNum=b.sResultItem.nNum=1;
        collision.insert(a);collision.insert(b);collision.SortMeterialItem(a);
        const ITEM_MIX* result=collision.GetItemMix(a);
        check(collision.m_mapStrItemMix.size()==1&&result&&result->dwKey==900,"actual native duplicate ingredients keep first recipe, proving ambiguity rejection needed");
    }
    printf("MIX_TABLE recipes=%u managed=%u generic=%u duplicateIngredientCase=passed\n",unsigned(server.m_mapKeyItemMix.size()),managed,generic);
}
static void pools(const std::set<std::string>& referenced)
{
    GLCONST_CHAR::fITEM_DROP_SCALE=1.0f;GLCONST_CHAR::fITEM_DROP_LOWER_SCALE=1.0f;
    GLItemMan& items=GLItemMan::GetInstance();
    for(std::set<std::string>::const_iterator it=referenced.begin();it!=referenced.end();++it)
    {
        SGENITEM row;check(row.LOADFILE(it->c_str())!=FALSE,"every bound native generation file loads");
        std::map<std::string,Pool>::const_iterator expected=expectedPools.find(*it);
        if(expected==expectedPools.end()){printf("GEN_LEGACY file=%s loaded=1\n",it->c_str());continue;}
        const Pool& e=expected->second;
        check(e.choices.size()<=SGENITEM::EMGSPEC,"contract native thirty-choice maximum");
        check(same(row.m_fGenRate,e.rate),"native generation percent matches independent contract");
        check(row.m_sGenNum[0].wNum==e.objects&&same(row.m_sGenNum[0].fRateL,0)&&same(row.m_sGenNum[0].fRateH,100)&&row.m_sGenNum[1].wNum==0,"native fixed generation object count");
        std::map<std::pair<bool,DWORD>,float> wanted,actual;
        float total=0;
        for(unsigned i=0;i<e.choices.size();++i)
        {
            const Choice& c=e.choices[i];DWORD identity=c.spec?c.main:native(c.main,c.sub).dwID;
            check(c.weight>0&&wanted.insert(std::make_pair(std::make_pair(c.spec,identity),c.weight)).second,"unique positive contract item choice");total+=c.weight;
        }
        check(same(total,100),"pool contract weights sum to100");
        for(unsigned j=0;j<SGENITEM::EMGSPEC&&row.m_sItemSpec[j].dwSPECID!=SGENITEM::EMSPEC_NULL;++j)
        {
            const SGENITEM::SGITEMSPEC& c=row.m_sItemSpec[j];
            const std::pair<bool,DWORD> key(c.bSPECID,c.dwSPECID);
            check(actual.insert(std::make_pair(key,c.fRateH-c.fRateL)).second,"unique loaded native item choice");
            if(c.bSPECID)
            {
                ITEMDBDROP_RANGE range=items.m_mapItemDBDropKey.equal_range(c.dwSPECID);unsigned enabled=0;
                for(ITEMDBDROP_KEYMAP_ITER k=range.first;k!=range.second;++k){SITEM* d=items.GetItem(k->second.sItemID);if(d&&d->sGenerateOp.bGenEnable)++enabled;}
                check(enabled>0,"native generation group resolves enabled item definitions");
            }
            else check(items.GetItem(SNATIVEID(c.dwSPECID))!=NULL,"native direct item ID resolves");
        }
        check(actual.size()==wanted.size(),"native pool choice count matches contract");
        for(std::map<std::pair<bool,DWORD>,float>::const_iterator w=wanted.begin();w!=wanted.end();++w)
            check(actual.count(w->first)&&same(actual[w->first],w->second),"native pool item/type/weight matches contract");
        grid();unsigned hits=0;
        for(unsigned n=0;n<10000;++n)if(row.ISGEN(1.0f))++hits;
        const unsigned target=e.rate<=0?0:(e.rate>=100?10000:unsigned(floorf(e.rate*100.0f))+1);
        check(hits==target,"actual native inclusive probability grid");
        grid();for(unsigned q=0;q<10000;++q)
        {
            check(row.SELECTNUM()==e.objects,"actual native count selection fixed");bool spec=false;DWORD selected=row.SELECTSPECID(1.0f,spec);
            check(wanted.count(std::make_pair(spec,selected))!=0,"actual native item selection remains within reviewed pool");
        }
        printf("GEN file=%s percent=%.4f objects=%u choices=%u hitsPer10000=%u\n",it->c_str(),e.rate,e.objects,unsigned(wanted.size()),hits);
    }
    for(std::map<std::string,Pool>::const_iterator p=expectedPools.begin();p!=expectedPools.end();++p)
        check(referenced.count(p->first)!=0,"every reviewed new pool is actually bound to a target Crow");
}
int main(int argc,char** argv)
{
    if(argc!=10||strcmp(argv[1],"verify"))
    {
        fprintf(stderr,"usage: ArmorRewardNativeTests verify loose|rcc dataRoot contractsRoot expectedItems expectedCrows expectedRecipes expectedManaged legacyIngredientAliases\n");
        return 2;
    }
    if(!AfxWinInit(GetModuleHandle(NULL),NULL,GetCommandLine(),0))return 2;
    try
    {
        expectedItems=countArgument(argv[5]);expectedCrows=countArgument(argv[6]);expectedRecipes=countArgument(argv[7]);
        expectedManaged=countArgument(argv[8]);legacyAliases=countArgument(argv[9]);
        check(expectedManaged>0&&expectedManaged<GLItemMixMan::ITEMMIX_MAXKEY,"managed recipe count must be explicitly specified");
        check(legacyAliases<GLItemMixMan::ITEMMIX_MAXKEY,"legacy ingredient alias count inside native recipe capacity");
        const bool packed=!strcmp(argv[2],"rcc");check(packed||!strcmp(argv[2],"loose"),"known native input mode");
        CDebugSet::SetErrorParam_File(FALSE,FALSE,FALSE,FALSE,"");CDebugSet::SetErrorParam_Version(FALSE,FALSE,"");
        CCrypt::bEngineDebug=FALSE;CCrypt::bCryptRCC=TRUE;
        contracts(folder(argv[4]));setup(argv[3],packed);
        const std::set<std::string> referenced=crowData();items();mixes();pools(referenced);
        printf("PASS_ARMOR_REWARD_NATIVE pointerBytes=%u mode=%s checks=%u poolFiles=%u CrowBindings=%u sql=0 live=0\n",unsigned(sizeof(void*)),argv[2],checks,unsigned(expectedPools.size()),unsigned(expectedBindings.size()));
        return 0;
    }
    catch(const std::exception& e){fprintf(stderr,"FAIL_ARMOR_REWARD_NATIVE checks=%u reason=%s\n",checks,e.what());return 1;}
}
