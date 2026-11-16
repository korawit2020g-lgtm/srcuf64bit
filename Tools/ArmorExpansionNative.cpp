// Native, offline armor import/inspection. Never opens a game or a database.
#include "F:/srcuf64bit/Lib_Client/stdafx.h"
#include "F:/srcuf64bit/Lib_Client/G-Logic/GLItemMan.h"
#include "F:/srcuf64bit/Lib_Engine/Common/SerialMemory.h"
#include "F:/srcuf64bit/Lib_Engine/Common/Unzipper.h"
#include "F:/srcuf64bit/Lib_Engine/Common/StringFile.h"
#include "F:/srcuf64bit/Lib_Engine/Common/StringMemory.h"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <set>
#include <map>
#include <vector>
#include <stdexcept>

static void Check(bool value,const char* message){if(!value)throw std::runtime_error(message);}
class PackedProbe:public CSerialMemory{
public:
    bool Equal(const std::vector<char>& bytes)const{return bytes.size()==m_nBufSize&&!bytes.empty()&&!memcmp(m_pBuffer,&bytes[0],bytes.size());}
    unsigned Size()const{return m_nBufSize;}
};
static void Json(std::ostream& o,const std::string& value){
    static const char* hex="0123456789abcdef";o<<'"';
    for(size_t i=0;i<value.size();++i){unsigned char c=(unsigned char)value[i];
        if(c=='"'||c=='\\'){o<<'\\'<<char(c);}else if(c<32||c>=127){o<<"\\u00"<<hex[c>>4]<<hex[c&15];}else o<<char(c);
    }o<<'"';
}
static void Hex(std::ostream& o,const void* value,size_t length){
    static const char* hex="0123456789abcdef";const unsigned char* p=(const unsigned char*)value;o<<'"';
    for(size_t i=0;i<length;++i)o<<hex[p[i]>>4]<<hex[p[i]&15];o<<'"';
}
static void Dump(std::ostream& o,SITEM& x,unsigned index){
    const ITEM::SITEMBASIC& b=x.sBasicOp;const ITEM::SSUIT& s=x.sSuitOp;
    o<<"{\"type\":\"item\",\"index\":"<<index<<",\"main\":"<<b.sNativeID.wMainID<<",\"sub\":"<<b.sNativeID.wSubID
     <<",\"itemType\":"<<int(b.emItemType)<<",\"grade\":"<<int(b.emLevel)<<",\"classMask\":"<<b.dwReqCharClass<<",\"schoolMask\":"<<b.dwReqSchool
     <<",\"levelMin\":"<<b.wReqLevelDW<<",\"levelMax\":"<<b.wReqLevelUP<<",\"requiredPA\":"<<b.wReqPA<<",\"requiredSA\":"<<b.wReqSA
     <<",\"requiredBright\":"<<int(b.emReqBright)<<",\"requiredStats\":["<<b.sReqStats.wPow<<','<<b.sReqStats.wStr<<','<<b.sReqStats.wSpi<<','<<b.sReqStats.wDex<<','<<b.sReqStats.wInt<<','<<b.sReqStats.wSta
     <<"],\"requiredActivityPoint\":"<<b.dwReqActivityPoint<<",\"requiredContributionPoint\":"<<b.dwReqContributionPoint<<",\"requiredUserNum\":"<<b.dwReqUserNum
     <<",\"flags\":"<<b.dwFlags<<",\"buyPrice\":"<<b.dwBuyPrice<<",\"sellPrice\":"<<b.dwSellPrice<<",\"enabled\":"<<(b.bEnable?"true":"false")
     <<",\"experienceMultiplier\":"<<b.fExpMultiple<<",\"gradeAttack\":"<<b.wGradeAttack<<",\"gradeDefense\":"<<b.wGradeDefense
     <<",\"reservedWords\":["<<b.wReserved1<<','<<b.wReserved2<<','<<b.wReserved3<<','<<b.wReserved4<<','<<b.wReserved5
     <<"],\"coolTime\":"<<b.dwCoolTime<<",\"coolType\":"<<int(b.emCoolType)<<",\"savedPosXY\":["<<b.wPosX<<','<<b.wPosY
     <<"],\"itemColor\":"<<(b.bItemColor?"true":"false")<<",\"itemColors\":["<<b.wItemColor1<<','<<b.wItemColor2
     <<"],\"wrapperBoxID\":["<<b.sidWrapperBox.wMainID<<','<<b.sidWrapperBox.wSubID<<"],\"itemTransfer\":"<<(b.bItemTransfer?"true":"false")
     <<",\"inventorySize\":["<<b.wInvenSizeX<<','<<b.wInvenSizeY<<"],\"iconXY\":["<<b.sICONID.wMainID<<','<<b.sICONID.wSubID<<"],\"iconTexture\":";
    Json(o,b.strInventoryFile);o<<",\"nameKey\":";Json(o,b.strName);o<<",\"commentKey\":";Json(o,b.strComment);
    o<<",\"groupID\":["<<b.sGroupID.wMainID<<','<<b.sGroupID.wSubID<<"],\"subID\":["<<b.sSubID.wMainID<<','<<b.sSubID.wSubID<<"],\"fieldModel\":";Json(o,b.strFieldFile);
    o<<",\"petWearing\":";Json(o,b.strPetWearingFile);o<<",\"effects\":[";Json(o,b.strTargBodyEffect);o<<',';Json(o,b.strTargetEffect);o<<',';Json(o,b.strGeneralEffect);o<<',';Json(o,b.strSelfBodyEffect);o<<']';
    o<<",\"wearingRight\":[";for(int i=0;i<GLCI_NUM_8CLASS;++i){if(i)o<<',';Json(o,b.strWearingFileRight[i]);}o<<']';
    o<<",\"wearingLeft\":[";for(int i=0;i<GLCI_NUM_8CLASS;++i){if(i)o<<',';Json(o,b.strWearingFileLeft[i]);}o<<']';
    o<<",\"slot\":"<<int(s.emSuit)<<",\"defense\":"<<s.nDefense<<",\"attackLow\":"<<s.gdDamage.wLow<<",\"attackHigh\":"<<s.gdDamage.wHigh
     <<",\"hit\":"<<s.nHitRate<<",\"avoid\":"<<s.nAvoidRate<<",\"addons\":[";
    for(int i=0;i<4;++i){if(i)o<<',';o<<'['<<int(s.sADDON[i].emTYPE)<<','<<s.sADDON[i].nVALUE<<']';}o<<']';
    o<<",\"suit112Hex\":";Hex(o,&s,sizeof(s));o<<",\"drug102Hex\":";Hex(o,&x.sDrugOp,sizeof(x.sDrugOp));
    o<<",\"generateID\":"<<x.sGenerateOp.dwSpecID<<",\"generateEnabled\":"<<(x.sGenerateOp.bGenEnable?"true":"false");
    o<<",\"timeLimitSeconds\":"<<x.sDrugOp.tTIME_LMT<<",\"isTimed\":"<<(x.IsTIMELMT()?"true":"false")<<"}\n";
}
static unsigned Read(const char* path,bool past,std::vector<SITEM>* items,std::set<DWORD>* ids,std::ostream* dump){
    CSerialFile f;Check(f.OpenFile(FOT_READ,path)!=FALSE,"cannot open native input");char type[128]={0};DWORD version=0;f.GetFileType(type,128,version);
    Check(!strcmp(type,"GLITEM")&&version==0x301,"unsupported native table header");f.SetEncodeType(EMBYTECRYPT_ITEM301);
    DWORD count=0;f>>count;Check(count>0&&count<100000,"invalid native item count");
    if(dump)*dump<<"{\"type\":\"header\",\"count\":"<<count<<",\"basicVersion\":"<<ITEM::SITEMBASIC::VERSION<<",\"suitBytes\":"<<sizeof(ITEM::SSUIT)<<",\"drugBytes\":"<<sizeof(ITEM::SDRUG)<<",\"wearingIndices\":"<<GLCI_NUM_8CLASS<<"}\n";
    for(DWORD i=0;i<count;++i){SITEM x;Check(x.LoadFile(f,past)!=FALSE,"native item load failed");
        if(ids)Check(ids->insert(x.sBasicOp.sNativeID.dwID).second,"duplicate existing native ID");
        if(items)items->push_back(x);if(dump)Dump(*dump,x,i);
    }
    FILE* physical=fopen(path,"rb");Check(physical!=NULL,"cannot measure input");fseek(physical,0,SEEK_END);long size=ftell(physical);fclose(physical);
    Check(f.GetfTell()==size-132,"native parser did not consume the entire input");
    if(dump)*dump<<"{\"type\":\"end\",\"parsed\":"<<count<<",\"position\":"<<f.GetfTell()<<"}\n";
    return unsigned(count);
}
static unsigned ReadPacked(const char* archive,const char* member,std::ostream& out){
    Check(CUnzipper::LOADFILE_RCC(archive)!=FALSE,"packed item index registration failed");PackedProbe f;
    Check(f.OpenFile(archive,member)!=FALSE,"packed item stream unavailable");char type[128]={0};DWORD version=0;f.GetFileType(type,128,version);
    Check(!strcmp(type,"GLITEM")&&version==0x301,"packed native item header mismatch");f.SetEncodeType(EMBYTECRYPT_ITEM301);DWORD count=0;f>>count;Check(count&&count<100000,"packed native item count invalid");
    out<<"{\"type\":\"header\",\"count\":"<<count<<",\"basicVersion\":"<<ITEM::SITEMBASIC::VERSION<<",\"suitBytes\":"<<sizeof(ITEM::SSUIT)<<",\"drugBytes\":"<<sizeof(ITEM::SDRUG)<<",\"wearingIndices\":"<<GLCI_NUM_8CLASS<<"}\n";
    std::set<DWORD> ids;for(DWORD i=0;i<count;++i){SITEM x;Check(x.LoadFile(f,false)!=FALSE,"packed native SITEM failed");Check(ids.insert(x.sBasicOp.sNativeID.dwID).second,"duplicate packed native item");Dump(out,x,i);}
    Check(f.GetfTell()==long(f.Size()-f.GetDefaltOffSet()),"packed native item trailing data");out<<"{\"type\":\"end\",\"parsed\":"<<count<<",\"position\":"<<f.GetfTell()<<"}\n";return count;
}
static std::map<std::string,std::string> Labels(CBaseString& file){
    std::map<std::string,std::string> result;CString line;unsigned count=0;
    while(file.GetNextLine(line)>0){Check(++count<200000,"native label line budget");std::string value=line.GetString();size_t split=value.find_first_of("\t ");if(split==std::string::npos)continue;
        std::string key=value.substr(0,split);if(key.find("IN_")!=0&&key.find("ID_")!=0)continue;size_t first=value.find_first_not_of("\t ",split);
        Check(result.insert(std::make_pair(key,first==std::string::npos?std::string():value.substr(first))).second,"duplicate native item label");
    }return result;
}
static std::vector<std::string> Split(const std::string& line){
    std::vector<std::string> fields;size_t start=0;
    for(;;){size_t next=line.find('\t',start);fields.push_back(line.substr(start,next==std::string::npos?next:next-start));if(next==std::string::npos)break;start=next+1;}return fields;
}
static unsigned Number(const std::string& s){char* end=NULL;unsigned long n=strtoul(s.c_str(),&end,10);Check(!s.empty()&&end&&!*end&&n<=0xffffffffUL,"invalid plan integer");return unsigned(n);}
static std::string Lower(std::string s){for(size_t i=0;i<s.size();++i){if(s[i]=='\\')s[i]='/';else s[i]=char(tolower((unsigned char)s[i]));}return s;}
typedef std::map<std::pair<unsigned,std::string>,std::string> PathMap;
static void Remap(std::string& s,unsigned index,const PathMap& mappings){PathMap::const_iterator found=mappings.find(std::make_pair(index,Lower(s)));if(found!=mappings.end())s=found->second;}
static int Author(const char* existing,const char* bridge,const char* planPath,const char* mapPath,const char* output){
    Check(GetFileAttributesA(output)==INVALID_FILE_ATTRIBUTES,"refuse to overwrite native output");
    std::set<DWORD> ids;Read(existing,false,NULL,&ids,NULL);std::vector<SITEM> sources;Read(bridge,true,&sources,NULL,NULL);
    std::ifstream mapFile(mapPath);Check(bool(mapFile),"cannot open path map");PathMap mappings;std::string line;
    while(std::getline(mapFile,line)){if(!line.empty()&&line[line.size()-1]=='\r')line.resize(line.size()-1);if(line.empty()||line[0]=='#')continue;std::vector<std::string> v=Split(line);Check(v.size()==3,"path map needs index, old path, new path");Check(!v[1].empty()&&!v[2].empty(),"empty remapped path");mappings[std::make_pair(Number(v[0]),Lower(v[1]))]=v[2];}
    struct Plan {unsigned index,main,sub;int level;std::string icon;unsigned iconX,iconY;};std::vector<Plan> plans;
    std::ifstream pf(planPath);Check(bool(pf),"cannot open authoring plan");
    while(std::getline(pf,line)){if(!line.empty()&&line[line.size()-1]=='\r')line.resize(line.size()-1);if(line.empty()||line[0]=='#')continue;std::vector<std::string> v=Split(line);Check(v.size()==8,"plan needs index, main, sub, level, icon, x, y, source marker");
        Plan p;p.index=Number(v[0]);p.main=Number(v[1]);p.sub=Number(v[2]);p.level=v[3]=="-1"?-1:int(Number(v[3]));p.icon=v[4];p.iconX=Number(v[5]);p.iconY=Number(v[6]);
        Check(p.index<sources.size()&&p.main<GLItemMan::MAX_MID&&p.sub<GLItemMan::MAX_SID,"plan ID/index out of range");Check(p.level>=-1&&p.level<=65535,"plan level out of range");Check(p.iconX<14&&p.iconY<7,"icon outside native 35px grid");
        SNATIVEID id;id.wMainID=WORD(p.main);id.wSubID=WORD(p.sub);Check(ids.insert(id.dwID).second,"new native ID collides");plans.push_back(p);
    }
    Check(!plans.empty(),"empty native authoring plan");CSerialFile target;target.SetFileType("GLITEM",0x301);Check(target.OpenFile(FOT_WRITE,output)!=FALSE,"cannot open new native table");target.SetEncodeType(EMBYTECRYPT_ITEM301);target<<DWORD(plans.size());
    for(size_t i=0;i<plans.size();++i){const Plan& p=plans[i];SITEM x=sources[p.index];const ITEM::SSUIT originalSuit=x.sSuitOp;const ITEM::SDRUG originalDrug=x.sDrugOp;
        Check(x.sBasicOp.emItemType==ITEM_SUIT&&int(x.sSuitOp.emSuit)>=0&&int(x.sSuitOp.emSuit)<=4,"only armor/head slots may be imported");
        x.sBasicOp.sNativeID.wMainID=WORD(p.main);x.sBasicOp.sNativeID.wSubID=WORD(p.sub);
        char key[64];sprintf(key,"IN_%03u_%03u",p.main,p.sub);x.sBasicOp.strName=key;sprintf(key,"ID_%03u_%03u",p.main,p.sub);x.sBasicOp.strComment=key;
        if(p.level>=0)x.sBasicOp.wReqLevelDW=WORD(p.level);
        if(p.icon!="-")x.sBasicOp.strInventoryFile=p.icon;x.sBasicOp.sICONID.wMainID=WORD(p.iconX);x.sBasicOp.sICONID.wSubID=WORD(p.iconY);
        Remap(x.sBasicOp.strFieldFile,p.index,mappings);Remap(x.sBasicOp.strPetWearingFile,p.index,mappings);Remap(x.sBasicOp.strTargBodyEffect,p.index,mappings);Remap(x.sBasicOp.strTargetEffect,p.index,mappings);Remap(x.sBasicOp.strGeneralEffect,p.index,mappings);Remap(x.sBasicOp.strSelfBodyEffect,p.index,mappings);
        for(int j=0;j<GLCI_NUM_8CLASS;++j){Remap(x.sBasicOp.strWearingFileRight[j],p.index,mappings);Remap(x.sBasicOp.strWearingFileLeft[j],p.index,mappings);}
        x.sGenerateOp.dwSpecID=0;x.sGenerateOp.bGenEnable=FALSE;
        Check(!memcmp(&x.sSuitOp,&originalSuit,sizeof(originalSuit)),"combat stats changed during conversion");Check(!memcmp(&x.sDrugOp,&originalDrug,sizeof(originalDrug)),"duration/drug fields changed during conversion");
        Check(x.SaveFile(target)!=FALSE,"native save failed");
    }
    printf("PASS_NATIVE_ARMOR_AUTHOR records=%u originalCombatStatsPreserved=1 originalDurationPreserved=1\n",unsigned(plans.size()));return 0;
}
int main(int argc,char** argv){
    if(!AfxWinInit(GetModuleHandle(NULL),NULL,GetCommandLine(),0))return 2;
    try{Check(sizeof(ITEM::SSUIT)==124&&sizeof(ITEM::SDRUG)==32&&GLCI_NUM_8CLASS==16,"unexpected native item ABI");
        if(argc==5&&!strcmp(argv[1],"inspect-packed")){
            Check(GetFileAttributesA(argv[4])==INVALID_FILE_ATTRIBUTES,"refuse to overwrite packed report");std::ofstream out(argv[4],std::ios::binary);Check(bool(out),"packed report unavailable");unsigned count=ReadPacked(argv[2],argv[3],out);printf("PASS_NATIVE_PACKED_ITEMS records=%u\n",count);return 0;
        }
        if(argc==4&&!strcmp(argv[1],"verify-labels")){
            std::string root=argv[2],archive=root+"/glogic.rcc";Check(CUnzipper::LOADFILE_RCC(archive)!=FALSE,"label archive index registration failed");
            CStringFile loose;CStringMemory packed;Check(loose.Open((root+"/ItemStrTable.txt").c_str(),TRUE)!=FALSE,"native loose labels failed");Check(packed.Open(archive.c_str(),"ItemStrTable.txt",TRUE,FALSE)!=FALSE,"native packed labels failed");
            std::map<std::string,std::string> a=Labels(loose),b=Labels(packed);Check(a==b,"loose/packed label values differ");
            std::ifstream required(argv[3]);Check(bool(required),"required label list unavailable");std::string key;unsigned count=0;while(std::getline(required,key)){if(!key.empty()&&key[key.size()-1]=='\r')key.resize(key.size()-1);if(key.empty())continue;Check(a.count(key)!=0&&!a[key].empty(),"required new native label missing");++count;}
            printf("PASS_NATIVE_LABELS allLabels=%u requiredLabels=%u loosePackedValuesIdentical=1\n",unsigned(a.size()),count);return 0;
        }
        if(argc==5&&!strcmp(argv[1],"verify-packed")){
            std::ifstream source(argv[4],std::ios::binary);Check(bool(source),"canonical packed reference unavailable");
            std::vector<char> bytes((std::istreambuf_iterator<char>(source)),std::istreambuf_iterator<char>());
            Check(CUnzipper::LOADFILE_RCC(argv[2])!=FALSE,"native archive index registration failed");
            PackedProbe packed;Check(packed.OpenFile(argv[2],argv[3])!=FALSE,"native packed member unavailable");Check(packed.Equal(bytes),"native packed canonical bytes differ");
            printf("PASS_NATIVE_PACKED_MEMBER bytes=%u\n",packed.Size());return 0;
        }
        if(argc==5&&!strcmp(argv[1],"inspect")){Check(GetFileAttributesA(argv[3])==INVALID_FILE_ATTRIBUTES,"refuse to overwrite inspection");std::ofstream out(argv[3],std::ios::binary);Check(bool(out),"inspection output unavailable");unsigned count=Read(argv[2],!strcmp(argv[4],"past"),NULL,NULL,&out);printf("PASS_NATIVE_ARMOR_INSPECT records=%u\n",count);return 0;}
        if(argc==7&&!strcmp(argv[1],"author"))return Author(argv[2],argv[3],argv[4],argv[5],argv[6]);
        fprintf(stderr,"inspect input.isf output.jsonl current|past OR author existing.isf bridge.isf plan.tsv map.tsv new.isf\n");return 2;
    }catch(const std::exception& e){fprintf(stderr,"FAIL_NATIVE_ARMOR %s\n",e.what());return 1;}
}
