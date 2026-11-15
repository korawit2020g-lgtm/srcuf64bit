#pragma once
#include <windows.h>
#include <stdio.h>
#include <string.h>

// Temporary, opt-in diagnostics. No protocol or gameplay changes.
// Put client_trade_debug.on beside the executable; restart to enable/disable.
namespace ClientTradeTrace
{
    struct State
    {
        bool enabled;
        char path[MAX_PATH], previous[MAX_PATH];
        CRITICAL_SECTION lock;
        DWORD second, lines, suppressed, lastTrade;
        bool seenTrade;
        LONG sequence;
        DWORD detailEpoch, detailBudget, detailDepth, detailThread;
        struct Visit { const void* object; int stage; DWORD epoch; } visits[32];
        State() : enabled(false), second(0), lines(0), suppressed(0), lastTrade(0), seenTrade(false), sequence(0)
        {
            detailEpoch=0; detailBudget=0; detailDepth=0; detailThread=0;
            memset(visits,0,sizeof(visits));
            InitializeCriticalSection(&lock);
            path[0] = previous[0] = 0;
            char root[MAX_PATH] = {0};
            DWORD n = GetModuleFileNameA(NULL, root, MAX_PATH);
            if (!n || n >= MAX_PATH) return;
            char* slash = strrchr(root, '\\');
            if (!slash) return;
            slash[1] = 0;
            if (strlen(root) > MAX_PATH - 90) return;
            char flag[MAX_PATH];
            sprintf(flag, "%sclient_trade_debug.on", root);
            DWORD attrs = GetFileAttributesA(flag);
            if (attrs == INVALID_FILE_ATTRIBUTES || (attrs & FILE_ATTRIBUTE_DIRECTORY)) return;
            char dir[MAX_PATH];
            sprintf(dir, "%sErrorLog", root);
            if (!CreateDirectoryA(dir,NULL) && GetLastError()!=ERROR_ALREADY_EXISTS) return;
            sprintf(path, "%s\\client_trade_%lu.log", dir, GetCurrentProcessId());
            sprintf(previous, "%s\\client_trade_%lu.previous.log", dir, GetCurrentProcessId());
            enabled = true;
        }
    };
    inline State& GetState() { static State s; return s; }
    inline bool InDetail()
    {
        State& s=GetState();
        return s.enabled && s.detailDepth && s.detailThread==GetCurrentThreadId();
    }
    inline void ArmDetail()
    {
        State& s=GetState();
        if(!s.enabled) return;
        ++s.detailEpoch; s.detailBudget=4096;
        memset(s.visits,0,sizeof(s.visits));
    }
    inline bool FirstPass(const void* object,int stage)
    {
        State& s=GetState();
        if(!s.enabled || !s.detailEpoch || !s.detailBudget) return false;
        for(int i=0;i<32;++i)
        {
            if(s.visits[i].object==object && s.visits[i].stage==stage) return false;
            if(!s.visits[i].object)
            {
                s.visits[i].object=object; s.visits[i].stage=stage;
                s.visits[i].epoch=s.detailEpoch; return true;
            }
        }
        return false;
    }
    inline bool CaptureTraffic(bool trading)
    {
        State& s=GetState();
        if(!s.enabled) return false;
        DWORD now=GetTickCount();
        if(trading) { s.lastTrade=now; s.seenTrade=true; }
        return trading || (s.seenTrade && (DWORD)(now-s.lastTrade)<10000);
    }
    inline LONG Write(const char* phase, const char* stage, DWORD a=0, DWORD b=0,
                      DWORD c=0, DWORD d=0, LONG scope=0)
    {
        State& s = GetState();
        if (!s.enabled) return 0;
        EnterCriticalSection(&s.lock);
        DWORD now = GetTickCount();
        // Bound diagnostic I/O during packet floods. Surface dropped record count.
        if (now/1000 != s.second) { s.second=now/1000; s.lines=0; }
        if (!strcmp(phase,"DBEGIN") || !strcmp(phase,"DEND"))
        {
            if(!s.detailBudget) { LeaveCriticalSection(&s.lock); return 0; }
            --s.detailBudget;
        }
        else if (++s.lines > 200) { ++s.suppressed; LeaveCriticalSection(&s.lock); return 0; }
        HANDLE file = CreateFileA(s.path, FILE_APPEND_DATA | GENERIC_READ,
            FILE_SHARE_READ, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (file == INVALID_HANDLE_VALUE) { LeaveCriticalSection(&s.lock); return 0; }
        DWORD high=0, size=GetFileSize(file,&high);
        if (high || size >= 2*1024*1024)
        {
            CloseHandle(file);
            if (!MoveFileExA(s.path,s.previous,MOVEFILE_REPLACE_EXISTING))
            { LeaveCriticalSection(&s.lock); return 0; }
            file=CreateFileA(s.path,FILE_APPEND_DATA,FILE_SHARE_READ,NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
            if (file==INVALID_HANDLE_VALUE) { LeaveCriticalSection(&s.lock); return 0; }
        }
        SYSTEMTIME t; GetLocalTime(&t);
        LONG seq=++s.sequence;
        char line[768];
        int length=_snprintf(line,sizeof(line)-1,
            "%04u-%02u-%02u %02u:%02u:%02u.%03u tick=%lu tid=%lu seq=%ld scope=%ld %s %s a=%lu b=%lu c=%lu d=%lu suppressed=%lu build=%s %s\r\n",
            t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,t.wMilliseconds,
            now,GetCurrentThreadId(),seq,scope,phase,stage,a,b,c,d,s.suppressed,__DATE__,__TIME__);
        if(length<0) length=sizeof(line)-1;
        DWORD written=0;
        if (WriteFile(file,line,length,&written,NULL) && written==(DWORD)length) s.suppressed=0;
        CloseHandle(file); // No CRT-buffered tail left behind on client crash.
        LeaveCriticalSection(&s.lock);
        return seq;
    }
    struct Scope
    {
        const char* stage;
        LONG id;
        Scope(const char* name,DWORD a=0,DWORD b=0,DWORD c=0,DWORD d=0,bool active=true)
            : stage(name), id(active ? Write("BEGIN",name,a,b,c,d) : 0) {}
        ~Scope() { if(id) Write("END",stage,0,0,0,0,id); }
    private:
        Scope(const Scope&);
        Scope& operator=(const Scope&);
    };
    struct DetailScope
    {
        const char* stage; LONG id;
        DetailScope(bool active,const char* name,DWORD a=0,DWORD b=0,DWORD c=0,DWORD d=0)
            : stage(name), id(active ? Write("DBEGIN",name,a,b,c,d) : 0)
        {
            if(id) { State& s=GetState(); ++s.detailDepth; s.detailThread=GetCurrentThreadId(); }
        }
        ~DetailScope()
        {
            if(id) { Write("DEND",stage,0,0,0,0,id); --GetState().detailDepth; }
        }
    private:
        DetailScope(const DetailScope&);
        DetailScope& operator=(const DetailScope&);
    };
}
