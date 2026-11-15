#include "../Lib_Engine/DxCommon/GameErrorLogPath.h"
#include "../Lib_Engine/DxCommon/ClientTwoLogPolicy.h"
#include <cassert>
#include <string>
#include <stdio.h>

enum { BTA_SAVEREPORT=4, BTF_DETAILEDMODE=1, BTF_EDITMAIL=2, BTF_ATTACHREPORT=4, BTF_SCREENCAPTURE=8 };
static std::string reportPath;
static int activity = 0;
static void BT_InstallSehFilter() {}
static void BT_SetAppName(const char*) {}
static void BT_SetReportFilePath(const char* p) { reportPath=p; }
static void BT_SetActivityType(int value) { activity=value; }
static void BT_SetSupportEMail(const char*) {}
static void BT_SetFlags(int) {}
static void BT_SetSupportURL(const char*) {}
static void BT_SetSupportServer(const char*,int) {}
namespace BUG_TRAP
{
    const char* szCountry="TEST";
    const char* szEMail="test.invalid";
    const char* szSupportURL="test.invalid";
    const char* szServerAddr="test.invalid";
    int nPort=0;
    void BugTrapInstall(std::string&, bool, bool);
}
// Exact production wrapper body, with non-networking API stand-ins above.
#include "GameDataBugTrapProduction.inl"

namespace SUBPATH { const char* DEBUGINFO_ROOT="\\Logs\\ErrorLog\\"; }
static char m_szFullDir[MAX_PATH]={0};
static void SetDiagnosticDirectory(const char* szAppPath, const char* szLogDirectory)
{
    // Compile the exact production routing block, including escape literals.
    #include "GameDataDebugPathProduction.inl"
}

int main(int argc, char** argv)
{
    assert(argc==2);
    assert(GameErrorLogPath::EnsureDirectory(argv[1]));
    std::string app=std::string(argv[1])+"\\Game With Spaces";
    assert(GameErrorLogPath::EnsureDirectory(app.c_str()));
    char directory[MAX_PATH]={0};
    assert(GameErrorLogPath::Prepare(app.c_str(),directory,MAX_PATH));
    assert(std::string(directory)==app+"\\Data\\ErrorLog\\");
    SetDiagnosticDirectory(app.c_str(),directory);
    assert(std::string(m_szFullDir)==std::string(directory));
    std::string withoutSlash(directory,strlen(directory)-1);
    SetDiagnosticDirectory(app.c_str(),withoutSlash.c_str());
    assert(std::string(m_szFullDir)==std::string(directory));
    SetDiagnosticDirectory(app.c_str(),NULL);
    assert(std::string(m_szFullDir)==app+"\\Logs\\ErrorLog\\");
    std::string sentinel=std::string(directory)+"existing.txt";
    FILE* f=fopen(sentinel.c_str(),"wt"); assert(f); fputs("preserve",f); fclose(f);
    std::string alternate=app+"\\";
    for(size_t i=0;i<alternate.size();++i) if(alternate[i]=='\\') alternate[i]='/';
    assert(GameErrorLogPath::Prepare(alternate.c_str(),directory,MAX_PATH));
    assert(std::string(directory)==app+"\\Data\\ErrorLog\\");
    char retained[16]={0}; f=fopen(sentinel.c_str(),"rt"); assert(f); assert(fgets(retained,16,f)); fclose(f);
    assert(!strcmp(retained,"preserve"));
    assert(!GameErrorLogPath::Prepare(NULL,directory,MAX_PATH));
    assert(!GameErrorLogPath::Prepare("",directory,MAX_PATH));
    assert(!GameErrorLogPath::Prepare(std::string(300,'a').c_str(),directory,MAX_PATH));
    assert(!GameErrorLogPath::Prepare(app.c_str(),directory,5));
    std::string blocked=std::string(argv[1])+"\\Blocked";
    assert(GameErrorLogPath::EnsureDirectory(blocked.c_str()));
    f=fopen((blocked+"\\Data").c_str(),"wt"); assert(f); fclose(f);
    assert(!GameErrorLogPath::Prepare(blocked.c_str(),directory,MAX_PATH));
    assert(GetLastError()==ERROR_DIRECTORY);
    std::string other="ServerField";
    BUG_TRAP::BugTrapInstall(other,false,false);
    assert(reportPath.empty() && activity==0);
    std::string client="MiniA";
    BUG_TRAP::BugTrapInstall(client,false,false);
    assert(activity==0 && reportPath.empty());
    assert(ClientTwoLogPolicy::Limited());
    puts("PASS: legacy path helper edge cases; exact routing block; MiniA two-file policy; no automatic crash archive; other apps unchanged.");
    return 0;
}
