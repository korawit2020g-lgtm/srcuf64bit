#include "../Lib_Engine/DxCommon/DiagnosticLogOnce.h"
#include <strsafe.h>
#include <stdarg.h>
#include <cassert>
#include <string>
#include <stdio.h>

// Compile the exact production ToLogFile body with small stand-ins for the
// MFC strings and the clock. DiagnosticLogOnce is the real implementation.
struct LogTestString
{
    std::string text;
    bool IsEmpty() const { return text.empty(); }
    const char* GetString() const { return text.c_str(); }
};

namespace CDebugSet
{
    enum { MAX_STRLENGTH = 256 };
    LogTestString m_strLogFile, m_strSTARTTIME;
    bool m_bLogWrite = false;
    BOOL m_bSubjectName_ERROR = FALSE;
    std::string GetCurTime() { return "test-time"; }
    #define GASSERT assert
    #include "ErrorLoggingProduction.inl"
    #undef GASSERT
}

static std::string ReadLog(const char* path)
{
    FILE* file = fopen(path, "rb");
    assert(file);
    std::string result;
    char buffer[512];
    size_t size;
    while ((size = fread(buffer, 1, sizeof(buffer), file)) != 0)
        result.append(buffer, size);
    fclose(file);
    return result;
}

static unsigned int Count(const std::string& text, const char* needle)
{
    unsigned int count = 0;
    size_t offset = 0;
    while ((offset = text.find(needle, offset)) != std::string::npos)
    {
        ++count;
        offset += strlen(needle);
    }
    return count;
}

int main(int argc, char** argv)
{
    assert(argc == 2);
    assert(CreateDirectoryA(argv[1], NULL) || GetLastError() == ERROR_ALREADY_EXISTS);
    std::string path = std::string(argv[1]) + "\\log.txt";
    FILE* previous = fopen(path.c_str(), "wt");
    assert(previous);
    fputs("prior-session-error\n", previous);
    fclose(previous);
    assert(DiagnosticLogOnce::Initialize(argv[1]));
    CDebugSet::m_strLogFile.text = path;
    CDebugSet::m_strSTARTTIME.text = "test-start";
    const char* messages[] = {
        "[INTERFACE] TEST_CONTROL not found",
        "ERROR : SGENITEM::LOADFILE() test-drop-file",
        "apply num test-skill",
        "ERROR : SaleInvenLoadFile() test-shop",
        "ERROR : CIniLoader::open(), File Open GenerateSetBonus.ini",
        "DxSkinMesh9::RenderDefault() -- pmcMesh->SetMaterial() -- Fail",
        "TextureManager::LoadTexture() test-texture",
        "QUEST load fail : test-quest"
    };
    for (unsigned int i = 0; i < sizeof(messages) / sizeof(messages[0]); ++i)
    {
        CDebugSet::ToLogFile("%s", messages[i]);
        CDebugSet::ToLogFile("%s", messages[i]);
    }
    CDebugSet::ToLogFile("ordinary-event");
    CDebugSet::ToLogFile("ordinary-event");
    const std::string log = ReadLog(path.c_str());
    assert(Count(log, "prior-session-error") == 1);
    for (unsigned int j = 0; j < sizeof(messages) / sizeof(messages[0]); ++j)
        assert(Count(log, messages[j]) == 1);
    assert(Count(log, "ordinary-event") == 2);
    assert(Count(log, "[test-time]") == 10);
    puts("PASS: eight diagnostic categories logged once; ordinary events, timestamps and prior-session errors retained.");
    return 0;
}
