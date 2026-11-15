#ifndef GL_MERCHANT_CONFIG_H
#define GL_MERCHANT_CONFIG_H

#include <set>
#include <string>
#include <windows.h>
#include "../../Lib_Engine/DxCommon/DebugSet.h"
#include "../../Lib_Engine/Common/IniLoader.h"

// Server-only cosmetics. No account permissions are assigned here.
class GLMerchantConfig
{
    bool m_enabled;
    std::set<DWORD> m_accounts;
    GLMerchantConfig() : m_enabled(false) {}
public:
    static GLMerchantConfig& GetInstance()
    {
        static GLMerchantConfig instance;
        return instance;
    }
    void LoadFile()
    {
        m_enabled = false;
        m_accounts.clear();
        CIniLoader file;
        // Resolve from the running EXE, not the shortcut working directory.
        // No Glogic fallback: account lists must never be shipped to players.
        char executable[MAX_PATH] = {0};
        DWORD length = GetModuleFileNameA(NULL, executable, MAX_PATH);
        if ( length == 0 || length >= MAX_PATH )
        {
            CDebugSet::ToFileWithTime("_merchant_status.txt", "CONFIG EXE_PATH_FAILED length:%u", length);
            return;
        }
        std::string path(executable, length);
        std::string::size_type separator = path.find_last_of("\\/");
        if ( separator == std::string::npos ) return;
        path.erase(separator + 1);
        path += "merchant_config.ini";
        std::string separators(",[]\t");
        file.reg_sep(separators);
        // Decode the legacy encrypted format saved by LogicFile Editor/EditorText.
        // Standalone file, not a Glogic archive. No plain-text fallback.
        CDebugSet::ToFileWithTime("_merchant_status.txt", "CONFIG path:%s decode:1", path.c_str());
        if ( !file.open(path, true, false) )
        {
            CDebugSet::ToFileWithTime("_merchant_status.txt", "CONFIG OPEN_OR_DECODE_FAILED");
            return;
        }
        int enabled = 0;
        file.getflag("MERCHANT_APPEARANCE", "ENABLE", 0, 1, enabled);
        if ( enabled != 1 )
        {
            CDebugSet::ToFileWithTime("_merchant_status.txt", "CONFIG DISABLED_OR_MISSING_ENABLE value:%d", enabled);
            return;
        }
        DWORD count = file.GetKeySize("MERCHANT_APPEARANCE", "ACCOUNT");
        for ( DWORD i = 0; i < count; ++i )
        {
            DWORD userNum = 0;
            file.getflag(i, "MERCHANT_APPEARANCE", "ACCOUNT", 0, 1, userNum);
            if ( userNum ) m_accounts.insert(userNum);
        }
        m_enabled = true;
        CDebugSet::ToFileWithTime("_merchant_status.txt", "CONFIG READY rows:%u unique:%u", count, (DWORD)m_accounts.size());
    }
    bool IsMerchant(DWORD userNum) const
    {
        return m_enabled && m_accounts.find(userNum) != m_accounts.end();
    }
};
#endif
