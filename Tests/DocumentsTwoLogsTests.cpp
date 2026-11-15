#include "../Lib_Engine/DxCommon/DiagnosticLogOnce.h"
#include <strsafe.h>
#include <stdarg.h>
#include <cassert>
#include <string>
#include <vector>
#include <stdio.h>
struct TestString
{
    std::string text;
    bool IsEmpty() const { return text.empty(); }
    const char* GetString() const { return text.c_str(); }
};
namespace CDebugSet
{
    enum {MAX_STRLENGTH=256};
    char m_szFullDir[MAX_PATH]={0};
    TestString m_strLogFile,m_strSTARTTIME;
    bool m_bLogWrite=false;
    BOOL m_bSubjectName_ERROR=FALSE;
    std::string GetCurTime() { return "test-time"; }
    #define GASSERT assert
    #include "TwoLogToFile.inl"
    #include "TwoLogToFileWithTime.inl"
    #include "TwoLogGeneral.inl"
    #include "TwoLogClear.inl"
    #include "TwoLogErrors.inl"
    #undef GASSERT
}
static std::string Read(const std::string& path)
{
    FILE* f=fopen(path.c_str(),"rb"); assert(f);
    std::string text; char buffer[512]; size_t size;
    while((size=fread(buffer,1,sizeof(buffer),f))!=0) text.append(buffer,size);
    fclose(f); return text;
}
static unsigned int Count(const std::string& value,const char* needle)
{
    unsigned int total=0; size_t offset=0;
    while((offset=value.find(needle,offset))!=std::string::npos) {++total;offset+=strlen(needle);}
    return total;
}
int main(int argc,char** argv)
{
    assert(argc==2);
    assert(!ClientTwoLogPolicy::Limited());
    ClientTwoLogPolicy::EnableClient();
    assert(ClientTwoLogPolicy::Limited());
    assert(CreateDirectoryA(argv[1],NULL) || GetLastError()==ERROR_ALREADY_EXISTS);
    std::string root=std::string(argv[1])+"\\";
    std::string code=root+"ErrorCode.txt", file=root+"ErrorFile.txt";
    FILE* old=fopen(code.c_str(),"wt"); assert(old); fputs("prior-code-entry\n",old); fclose(old);
    old=fopen(file.c_str(),"wt"); assert(old); fputs("prior-file-entry\n",old); fclose(old);
    assert(DiagnosticLogOnce::Initialize(argv[1]));
    StringCchCopyA(CDebugSet::m_szFullDir,MAX_PATH,root.c_str());
    CDebugSet::m_strLogFile.text=code;
    CDebugSet::m_strSTARTTIME.text="test-start";
    // User-configured alternate names/false flags must not silently defeat the requested mode.
    CDebugSet::SetErrorParam_File(FALSE,FALSE,TRUE,FALSE,"ignored-file.log");
    CDebugSet::SetErrorParam_Code(FALSE,FALSE,"ignored-code.log");
    CDebugSet::SetErrorParam_Version(FALSE,FALSE,"ignored-version.log");
    CDebugSet::ErrorFile("test-load","missing-model.x");
    CDebugSet::ErrorFile("test-load","missing-model.x");
    CDebugSet::ErrorCode("test-code","code-problem");
    CDebugSet::ErrorCode("test-code","code-problem");
    CDebugSet::ErrorVersion("test-version","old-data.cps",0x123);
    CDebugSet::ErrorVersion("test-version",0x124);
    CDebugSet::ToFile("DebugSetErrorFile.txt","legacy-file-alias");
    CDebugSet::ToFile("DebugSetErrorCode.txt","legacy-code-alias");
    CDebugSet::ToFile("ErrorVersion.txt","version-alias");
    CDebugSet::ToFileWithTime("DebugSetErrorFile.txt","timestamped-file");
    CDebugSet::ToFile("other.txt","must-not-create");
    CDebugSet::ToFileWithTime("other-time.txt","must-not-create");
    CDebugSet::ToLogFile("[INTERFACE] TEST_CONTROL not found");
    CDebugSet::ToLogFile("[INTERFACE] TEST_CONTROL not found");
    CDebugSet::ToLogFile("ordinary-event");
    CDebugSet::ToLogFile("ordinary-event");
    CDebugSet::ClearFile("ErrorCode.txt");
    CDebugSet::ClearFile("ErrorFile.txt");
    std::string codes=Read(code),files=Read(file);
    assert(Count(codes,"prior-code-entry")==1 && Count(files,"prior-file-entry")==1);
    assert(Count(codes,"code-problem")==1 && Count(files,"missing-model.x")==1);
    assert(Count(codes,"Version Error!")==2);
    assert(Count(codes,"legacy-code-alias")==1 && Count(codes,"version-alias")==1);
    assert(Count(files,"legacy-file-alias")==1 && Count(files,"timestamped-file")==1);
    assert(Count(codes,"[INTERFACE] TEST_CONTROL not found")==1);
    assert(Count(codes,"ordinary-event")==2);
    WIN32_FIND_DATAA entry; unsigned int entries=0;
    HANDLE search=FindFirstFileA((root+"*").c_str(),&entry); assert(search!=INVALID_HANDLE_VALUE);
    do {
        if(entry.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) continue;
        assert(!strcmp(entry.cFileName,"ErrorCode.txt") || !strcmp(entry.cFileName,"ErrorFile.txt"));
        ++entries;
    } while(FindNextFileA(search,&entry));
    FindClose(search); assert(entries==2);
    puts("PASS: exactly two files; error/version/general routing; canonical names; dedupe; timestamps; prior data retained; no destructive clear.");
    return 0;
}
