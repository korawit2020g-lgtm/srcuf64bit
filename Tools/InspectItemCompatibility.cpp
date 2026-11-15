// Read-only native item/string inspection. No game, database or renderer.
#include "stdafx.h"
#include "GLItem.h"
#include "GLItemMan.h"
#include "../Lib_Engine/Common/SerialFile.h"
#include "../Lib_Engine/Common/StringFile.h"
#include <cstdio>
#include <stdexcept>
#include <set>
#include <cstdarg>
namespace CDebugSet
{
    static void Diagnostic(const char* format,va_list args){vfprintf(stderr,format,args);fputc('\n',stderr);}
    void ToLogFile(const char* format,...){va_list args;va_start(args,format);Diagnostic(format,args);va_end(args);}
    void ToFile(const char*,const char* format,...){va_list args;va_start(args,format);Diagnostic(format,args);va_end(args);}
    void ToFileWithTime(const char*,const char* format,...){va_list args;va_start(args,format);Diagnostic(format,args);va_end(args);}
    void MsgBox(const char*,...){throw std::runtime_error("native message error");}
    void ErrorVersion(const char* function,DWORD version){fprintf(stderr,"unsupported %s version %lu\n",function,version);throw std::runtime_error("unsupported native version");}
    void ErrorVersion(const char* function,const char* file,DWORD version){fprintf(stderr,"unsupported %s file %s version %lu\n",function,file,version);throw std::runtime_error("unsupported native version");}
    void ErrorCode(const char* function,const char*,...){fprintf(stderr,"native error in %s\n",function);throw std::runtime_error("native data type error");}
}
static void J(const std::string& s)
{
    putchar('"');for(size_t i=0;i<s.size();++i){const unsigned char c=(unsigned char)s[i];
        if(c=='"'||c=='\\'){putchar('\\');putchar(c);}else if(c<32 || c>=127)printf("\\u%04x",unsigned(c));else putchar(c);}putchar('"');
}
#include "NativeItemLoad.inc"
class CheckedFile:public CSerialFile
{
    long size;unsigned calls;
protected:
    virtual size_t read(void* buffer,DWORD bytes)
    {if(++calls>10000000U || GetfTell()<0 || GetfTell()>Size() || bytes>DWORD(Size()-GetfTell()))throw std::runtime_error("read bounds");return CSerialFile::read(buffer,bytes);}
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
static void Assets(const ITEM::SITEMBASIC& b)
{
    std::set<std::string> values;values.insert(b.strFieldFile);values.insert(b.strInventoryFile);values.insert(b.strTargBodyEffect);
    values.insert(b.strTargetEffect);values.insert(b.strGeneralEffect);values.insert(b.strSelfBodyEffect);values.insert(b.strPetWearingFile);
    for(int i=0;i<GLCI_NUM_8CLASS;++i){values.insert(b.strWearingFileRight[i]);values.insert(b.strWearingFileLeft[i]);}
    bool comma=false;putchar('[');for(std::set<std::string>::iterator i=values.begin();i!=values.end();++i)if(!i->empty()){if(comma)putchar(',');J(*i);comma=true;}putchar(']');
}
static long ScanRecord(CheckedFile& file,DWORD index)
{
    DWORD version=0;file>>version;if(version>SITEM::VERSION)throw std::runtime_error("record version");
    std::set<DWORD> kinds;bool basic=false;
    for(unsigned j=0;j<100;++j){DWORD kind=0,v=0,size=0;file>>kind;if(kind==SITEM::FILE_END_DATA){if(!basic)throw std::runtime_error("missing basic block");return file.GetfTell();}
        if(!kinds.insert(kind).second)throw std::runtime_error("duplicate block");file>>v;file>>size;
        if(size>DWORD(file.Size()-file.GetfTell()))throw std::runtime_error("block bounds");
        printf("{\"type\":\"block\",\"index\":%lu,\"recordVersion\":%lu,\"kind\":%lu,\"version\":%lu,\"size\":%lu,\"offset\":%ld}\n",index,version,kind,v,size,file.GetfTell());
        if(kind==SITEM::FILE_SBASIC)basic=true;file.SetOffSet(file.GetfTell()+size);}
    throw std::runtime_error("block count");
}
static int Items(const char* name)
{
    CheckedFile file;if(!file.Open(name))return 3;DWORD version=0;char type[256]={0};file.GetFileType(type,256,version);
    if(strcmp(type,"GLITEM"))throw std::runtime_error("not GLITEM");
    if(version>=GLItemMan::ENCODE_VER_OLD)file.SetEncodeType(EMBYTECRYPT_OLD);
    if(version>=GLItemMan::ENCODE_VER)file.SetEncodeType(EMBYTECRYPT_ITEM);
    if(version>=GLItemMan::ENCODE_VER201)file.SetEncodeType(EMBYTECRYPT_ITEM4);
    if(version>=GLItemMan::ENCODE_VER301)file.SetEncodeType(EMBYTECRYPT_ITEM301);
    DWORD count=0;file>>count;if(!count || count>100000U)throw std::runtime_error("item count/cipher mismatch");
    printf("{\"type\":\"header\",\"version\":%lu,\"count\":%lu,\"maxMain\":%u,\"maxSub\":%u}\n",version,count,unsigned(GLItemMan::MAX_MID),unsigned(GLItemMan::MAX_SID));
    std::set<DWORD> ids;
    for(DWORD i=0;i<count;++i){const long start=file.GetfTell(),end=ScanRecord(file,i);file.SetOffSet(start);SITEM s;
        if(!s.LoadFile(file,true))throw std::runtime_error("native item load failed");
        if(file.GetfTell()!=end)throw std::runtime_error("native record size mismatch");
        const ITEM::SITEMBASIC& b=s.sBasicOp;
        if(b.sNativeID.wMainID>=GLItemMan::MAX_MID || b.sNativeID.wSubID>=GLItemMan::MAX_SID)throw std::runtime_error("item ID out of range");
        if(!ids.insert(b.sNativeID.dwID).second)throw std::runtime_error("duplicate item ID");
        printf("{\"type\":\"item\",\"index\":%lu,\"main\":%u,\"sub\":%u,\"itemType\":%d,\"itemLevel\":%d,\"class\":%lu,\"school\":%lu,\"levelMin\":%u,\"levelMax\":%u,\"buy\":%lu,\"sell\":%lu,\"flags\":%lu,\"icon\":[%u,%u],\"inventorySize\":[%u,%u],\"suit\":%d,\"attackType\":%d,\"drug\":%d,\"stack\":%u,\"nameKey\":",
            i,b.sNativeID.wMainID,b.sNativeID.wSubID,int(b.emItemType),int(b.emLevel),b.dwReqCharClass,b.dwReqSchool,b.wReqLevelDW,b.wReqLevelUP,b.dwBuyPrice,b.dwSellPrice,b.dwFlags,b.sICONID.wMainID,b.sICONID.wSubID,b.wInvenSizeX,b.wInvenSizeY,int(s.sSuitOp.emSuit),int(s.sSuitOp.emAttack),int(s.sDrugOp.emDrug),s.sDrugOp.wPileNum);
        J(b.strName);printf(",\"descKey\":");J(b.strComment);printf(",\"assets\":");Assets(b);printf("}\n");}
    printf("{\"type\":\"end\",\"parsed\":%lu,\"position\":%ld,\"size\":%ld}\n",count,file.GetfTell(),file.Size());
    return file.GetfTell()==file.Size()?0:6;
}
static int Strings(const char* name)
{
    CStringFile file;if(!file.Open(name,TRUE))return 3;CString line;DWORD count=0;
    while(file.GetNextLine(line)>0){if(++count>100000U)throw std::runtime_error("string line budget");printf("{\"type\":\"string\",\"line\":");J(line.GetString());puts("}");}return 0;
}
int main(int argc,char** argv)
{if(argc!=3)return 2;try{return !strcmp(argv[1],"strings")?Strings(argv[2]):Items(argv[2]);}
    catch(const std::exception& e){fprintf(stderr,"INSPECTION_FAILED %s\n",e.what());return 10;}}
