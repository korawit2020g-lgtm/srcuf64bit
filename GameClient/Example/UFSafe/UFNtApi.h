/*ufdev safe*/
//==============================================================================
//  UF Safe - dynamic ntdll/native declarations.
//  We resolve native APIs at runtime (GetProcAddress) instead of linking, so
//  the import table stays clean and the build has no extra .lib dependency.
//==============================================================================
#ifndef UFSAFE_NTAPI_H
#define UFSAFE_NTAPI_H

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0500
#endif
#ifndef WINVER
#define WINVER 0x0500
#endif

#include <windows.h>

// NtQueryInformationProcess information classes we use.
#ifndef ProcessDebugPort
#define ProcessDebugPort            7
#endif
#define UF_ProcessDebugObjectHandle 0x1E   // 30
#define UF_ProcessDebugFlags        0x1F   // 31

// Native typedefs (kept minimal and 32-bit / VS2003 friendly).
typedef LONG  UF_NTSTATUS;

typedef UF_NTSTATUS (WINAPI *PFN_NtQueryInformationProcess)(
    HANDLE  ProcessHandle,
    ULONG   ProcessInformationClass,
    PVOID   ProcessInformation,
    ULONG   ProcessInformationLength,
    PULONG  ReturnLength);

typedef BOOL (WINAPI *PFN_CheckRemoteDebuggerPresent)(
    HANDLE  hProcess,
    PBOOL   pbDebuggerPresent);

namespace UFSafe
{
    // Resolves the native pointers once. Returns silently if unavailable
    // (e.g. very old OS) - missing pointers simply skip that check.
    void NtApiInit();

    PFN_NtQueryInformationProcess   Nt_QueryInformationProcess();
    PFN_CheckRemoteDebuggerPresent  Nt_CheckRemoteDebuggerPresent();
}

#endif // UFSAFE_NTAPI_H
