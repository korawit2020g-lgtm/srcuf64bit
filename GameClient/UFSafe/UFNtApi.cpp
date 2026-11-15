/*ufdev safe*/
#include "UFNtApi.h"

namespace UFSafe
{
    static PFN_NtQueryInformationProcess  s_pNtQIP  = 0;
    static PFN_CheckRemoteDebuggerPresent s_pCRDP   = 0;
    static int                            s_inited  = 0;

    void NtApiInit()
    {
        if (s_inited) return;
        s_inited = 1;

        HMODULE hNt = GetModuleHandleA("ntdll.dll");
        if (hNt)
        {
            s_pNtQIP = (PFN_NtQueryInformationProcess)
                GetProcAddress(hNt, "NtQueryInformationProcess");
        }

        HMODULE hK32 = GetModuleHandleA("kernel32.dll");
        if (hK32)
        {
            s_pCRDP = (PFN_CheckRemoteDebuggerPresent)
                GetProcAddress(hK32, "CheckRemoteDebuggerPresent");
        }
    }

    PFN_NtQueryInformationProcess  Nt_QueryInformationProcess()  { return s_pNtQIP; }
    PFN_CheckRemoteDebuggerPresent Nt_CheckRemoteDebuggerPresent(){ return s_pCRDP; }
}
