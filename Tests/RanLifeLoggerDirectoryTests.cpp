#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <tchar.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <vector>
#include <strsafe.h>
#include "../Lib_Network/s_CLogSystem.h"
static std::string fixturePath;
class CString
{
    std::string value;
public:
    CString() {}
    explicit CString(const char* text):value(text){}
    const char* GetString()const{return value.c_str();}
};
namespace SERVER_UTIL
{
    class CSystemInfo
    {
    public:
        CString GetAppPath(){return CString(fixturePath.c_str());}
    };
}
static time_t FixtureTime(time_t* output)
{
    const time_t value=1792900800;
    if(output)*output=value;
    return value;
}
#define time FixtureTime
#include "RanLifeLoggerUnderTest.inc"
#undef time
static unsigned checks=0;
#define CHECK(x) do{++checks;if(!(x)){printf("FAIL line=%d %s error=%lu\n",__LINE__,#x,GetLastError());exit(1);}}while(0)
static std::string ReadLogs(const std::string& parent)
{
    WIN32_FIND_DATAA entry;
    HANDLE search=FindFirstFileA((parent+"\\log\\NETWORK_*.log").c_str(),&entry);
    CHECK(search!=INVALID_HANDLE_VALUE);
    std::string text;
    do
    {
        FILE* file=fopen((parent+"\\log\\"+entry.cFileName).c_str(),"rb");CHECK(file!=NULL);
        char buffer[1024];size_t count=0;
        while((count=fread(buffer,1,sizeof(buffer),file))!=0)text.append(buffer,count);
        CHECK(!ferror(file));fclose(file);
    }while(FindNextFileA(search,&entry));
    FindClose(search);return text;
}
int main(int argc,char** argv)
{
    if(argc!=2)return 2;
    const std::string base=argv[1];
    fixturePath=base+"\\fresh";
    CHECK(CreateDirectoryA(fixturePath.c_str(),NULL)!=FALSE);
    CHECK(GetFileAttributesA((fixturePath+"\\log").c_str())==INVALID_FILE_ATTRIBUTES);
    {
        SERVER_UTIL::CLogSystem first(_T("NETWORK"));
        CHECK((GetFileAttributesA((fixturePath+"\\log").c_str())&FILE_ATTRIBUTE_DIRECTORY)!=0);
        first.Write(_T("FIRST_MARKER"));
        SERVER_UTIL::CLogSystem second(_T("NETWORK"));
        second.Write(_T("SECOND_MARKER"));
        const std::string data=ReadLogs(fixturePath);
        CHECK(data.find("FIRST_MARKER")!=std::string::npos);
        CHECK(data.find("SECOND_MARKER")!=std::string::npos);
    }
    fixturePath=base+"\\retry";
    CHECK(GetFileAttributesA(fixturePath.c_str())==INVALID_FILE_ATTRIBUTES);
    {
        SERVER_UTIL::CLogSystem retry(_T("NETWORK"));
        retry.Write(_T("BEFORE_PARENT_EXISTS"));
        CHECK(CreateDirectoryA(fixturePath.c_str(),NULL)!=FALSE);
        retry.Write(_T("AFTER_PARENT_EXISTS"));
        const std::string data=ReadLogs(fixturePath);
        CHECK(data.find("BEFORE_PARENT_EXISTS")!=std::string::npos);
        CHECK(data.find("AFTER_PARENT_EXISTS")!=std::string::npos);
    }
    printf("PASS actual logger checks=%u pointer-bytes=%u; native directory/create/append/retry, stub app path and clock; no server/SQL\n",checks,unsigned(sizeof(void*)));
    return 0;
}
