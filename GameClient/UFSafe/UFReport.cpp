/*ufdev safe*/
//==============================================================================
//  UF Safe - reporting + response.
//  On a detection we (1) fire a short, non-blocking HTTP report to the server
//  with the reason code and machine id, then (2) silently terminate the
//  process after a small random delay so the cheater cannot easily correlate
//  the cause. No message box, no UI - normal players never see anything.
//==============================================================================
#include "UFSafeInternal.h"
#include <wininet.h>
#include <stdio.h>
#include <string.h>
#include <process.h>

#pragma comment(lib, "wininet.lib")

namespace UFSafe
{
    static volatile LONG s_fired = 0; // ensures the kill sequence runs once

    struct ReportArg
    {
        int  code;
        char detail[64];
    };

    static void BuildUrl(char* out, int outSize, int code, const char* detail)
    {
        char host[64];
        DWORD n = sizeof(host);
        if (!GetComputerNameA(host, &n)) lstrcpynA(host, "unknown", sizeof(host));

        // keep it tiny; server just logs code + machine + detail tag
        _snprintf(out, outSize,
                  "http://%s:%d%s?c=%d&m=%s&d=%s",
                  UFCFG_REPORT_HOST, UFCFG_REPORT_PORT, UFCFG_REPORT_PATH,
                  code, host, detail);
        out[outSize - 1] = 0;
    }

    static void WriteLocalLog(int code, const char* detail)
    {
#if UFCFG_LOCAL_LOG
        char path[MAX_PATH];
        if (!GetModuleFileNameA(0, path, MAX_PATH))
            return;
        char* slash = strrchr(path, '\\');
        if (slash) slash[1] = 0;
        else path[0] = 0;
        lstrcatA(path, "UFSafe.log");

        FILE* f = fopen(path, "a");
        if (f)
        {
            SYSTEMTIME st;
            GetLocalTime(&st);
            fprintf(f, "[%04u-%02u-%02u %02u:%02u:%02u] code=%d detail=%s\n",
                    st.wYear, st.wMonth, st.wDay,
                    st.wHour, st.wMinute, st.wSecond,
                    code, detail ? detail : "-");
            fclose(f);
        }
#endif
    }

    static void SendReport(int code, const char* detail)
    {
#if UFCFG_REPORT_TO_SERVER
        char url[512];
        BuildUrl(url, sizeof(url), code, detail);

        HINTERNET hNet = InternetOpenA("ufs", INTERNET_OPEN_TYPE_PRECONFIG,
                                       0, 0, 0);
        if (hNet)
        {
            // short timeouts so a dead/blocked server never stalls the exit
            DWORD to = 2500;
            InternetSetOptionA(hNet, INTERNET_OPTION_CONNECT_TIMEOUT, &to, sizeof(to));
            InternetSetOptionA(hNet, INTERNET_OPTION_RECEIVE_TIMEOUT, &to, sizeof(to));
            InternetSetOptionA(hNet, INTERNET_OPTION_SEND_TIMEOUT,    &to, sizeof(to));

            HINTERNET hUrl = InternetOpenUrlA(hNet, url, 0, 0,
                                              INTERNET_FLAG_NO_CACHE_WRITE |
                                              INTERNET_FLAG_NO_UI |
                                              INTERNET_FLAG_RELOAD, 0);
            if (hUrl)
            {
                char buf[64];
                DWORD got = 0;
                InternetReadFile(hUrl, buf, sizeof(buf), &got); // drain, ignore
                InternetCloseHandle(hUrl);
            }
            InternetCloseHandle(hNet);
        }
#endif
    }

    static unsigned __stdcall ReportThread(void* p)
    {
        // best-effort, fire-and-forget server report; does NOT terminate here so
        // the close path stays immediate (see Report()).
        ReportArg* a = (ReportArg*)p;
        SendReport(a->code, a->detail);
        HeapFree(GetProcessHeap(), 0, a);
        return 0;
    }

    void Report(int code, const char* detail)
    {
#if !UFCFG_ENABLE
        (void)code; (void)detail;
        return;
#else
        // first detection wins; later ones are ignored to avoid log spam / races
        if (InterlockedExchange(&s_fired, 1) != 0)
            return;

        // log synchronously next to MiniA.exe (async thread may not finish before kill)
        WriteLocalLog(code, detail);

        // kick off the server report on its own thread (best effort)
        ReportArg* a = (ReportArg*)HeapAlloc(GetProcessHeap(), 0, sizeof(ReportArg));
        if (a)
        {
            a->code = code;
            lstrcpynA(a->detail, detail ? detail : "-", sizeof(a->detail));
            unsigned tid = 0;
            unsigned long h = (unsigned long)_beginthreadex(0, 0, ReportThread, a, 0, &tid);
            if (h) CloseHandle((HANDLE)h);
            else   HeapFree(GetProcessHeap(), 0, a);
        }

#if UFCFG_RESPONSE_KILL
        // Close (almost) immediately. The short grace lets the report thread
        // start its request; set UFCFG_KILL_GRACE_MS = 0 for instant close.
        Sleep(UFCFG_KILL_GRACE_MS);
        TerminateProcess(GetCurrentProcess(), (UINT)0xE0000000 | (UINT)code);
#endif
#endif // UFCFG_ENABLE
    }
}
