#pragma once
#include <windows.h>
#include <set>
#include <string>
#include <stdio.h>
#include <string.h>
#include "ClientTwoLogPolicy.h"
namespace DiagnosticLogOnce
{
    enum { CAPACITY=4*1024*1024 };
    struct Shared { DWORD magic,used; char keys[CAPACITY]; };
    struct Cache
    {
        CRITICAL_SECTION lock;
        HANDLE mutex,mapping; Shared* shared;
        std::set<std::string> keys;
        Cache():mutex(NULL),mapping(NULL),shared(NULL) { InitializeCriticalSection(&lock); }
        ~Cache() { if(shared) UnmapViewOfFile(shared); if(mapping) CloseHandle(mapping); if(mutex) CloseHandle(mutex); DeleteCriticalSection(&lock); }
    };
    inline Cache& Get() { static Cache c; return c; }
    inline bool Lock(HANDLE h) { if(!h) return false; DWORD r=WaitForSingleObject(h,1000); return r==WAIT_OBJECT_0 || r==WAIT_ABANDONED; }
    // Kernel mapping disappears after the last process exits, including crashes.
    inline bool Initialize(const char* directory)
    {
        Cache& c=Get(); EnterCriticalSection(&c.lock);
        if(c.shared) { LeaveCriticalSection(&c.lock); return false; }
        char dir[MAX_PATH]={0};
        DWORD n=directory ? GetFullPathNameA(directory,MAX_PATH,dir,NULL) : 0;
        if(!n || n>=MAX_PATH) { LeaveCriticalSection(&c.lock); return false; }
        CharLowerBuffA(dir,(DWORD)strlen(dir));
        size_t len=strlen(dir); while(len && (dir[len-1]=='\\' || dir[len-1]=='/')) dir[--len]=0;
        DWORD a=2166136261U,b=5381;
        for(const unsigned char* p=(const unsigned char*)dir;*p;++p) { a=(a^*p)*16777619U; b=b*33U+*p; }
        char name[100]; sprintf(name,ClientTwoLogPolicy::Limited() ? "Local\\RANREFRESH_TwoLogs4_%08lx_%08lx_lock" : "Local\\RANJELLY_LogRound3_%08lx_%08lx_lock",a,b);
        c.mutex=CreateMutexA(NULL,FALSE,name);
        if(!Lock(c.mutex)) { if(c.mutex) CloseHandle(c.mutex); c.mutex=NULL; LeaveCriticalSection(&c.lock); return false; }
        sprintf(name,ClientTwoLogPolicy::Limited() ? "Local\\RANREFRESH_TwoLogs4_%08lx_%08lx_map" : "Local\\RANJELLY_LogRound3_%08lx_%08lx_map",a,b);
        c.mapping=CreateFileMappingA(INVALID_HANDLE_VALUE,NULL,PAGE_READWRITE,0,sizeof(Shared),name);
        if(c.mapping) c.shared=(Shared*)MapViewOfFile(c.mapping,FILE_MAP_ALL_ACCESS,0,0,sizeof(Shared));
        bool first=c.shared && c.shared->magic!=0x524c4733;
        if(first)
        {
            c.shared->used=0;
            const char* names[]={"log.txt","ErrorFile.txt","ErrorVersion.txt","ErrorCode.txt","DebugSetErrorFile.txt","DebugSetErrorVersion.txt","DebugSetErrorCode.txt","load_warnings.log"};
            for(unsigned int i=0;i<sizeof(names)/sizeof(names[0]);++i)
            {
                if(ClientTwoLogPolicy::Limited() && !ClientTwoLogPolicy::TargetFile(names[i])) continue;
                char path[MAX_PATH]; if(strlen(dir)+strlen(names[i])+2>=MAX_PATH) continue;
                // Preserve previous sessions; opening a client must not erase errors.
                sprintf(path,"%s\\%s",dir,names[i]); FILE* f=fopen(path,"at"); if(f) fclose(f);
            }
            c.shared->magic=0x524c4733;
        }
        ReleaseMutex(c.mutex); LeaveCriticalSection(&c.lock); return first;
    }
    inline bool First(const char* message)
    {
        Cache& c=Get(); EnterCriticalSection(&c.lock);
        if(c.keys.find(message)!=c.keys.end()) { LeaveCriticalSection(&c.lock); return false; }
        bool first=true,checked=false;
        if(c.shared && Lock(c.mutex))
        {
            DWORD used=c.shared->used;
            if(used>CAPACITY) first=false;
            else
            {
                DWORD offset=0;
                while(offset<used)
                {
                    const char* entry=c.shared->keys+offset;
                    const char* end=(const char*)memchr(entry,0,used-offset);
                    if(!end || !strcmp(entry,message)) { first=false; break; }
                    offset+=(DWORD)(end-entry)+1;
                }
                size_t bytes=strlen(message)+1;
                if(first && bytes<=CAPACITY-used) { memcpy(c.shared->keys+used,message,bytes); c.shared->used=used+(DWORD)bytes; }
                else if(first) first=false;
            }
            checked=true; ReleaseMutex(c.mutex);
        }
        else if(c.shared) first=false;
        else checked=true;
        if(checked && c.keys.size()<8192) c.keys.insert(message);
        LeaveCriticalSection(&c.lock); return first;
    }
    struct OutputLock
    {
        HANDLE mutex; bool acquired;
        OutputLock(bool active=true):mutex(active?Get().mutex:NULL),acquired(mutex?Lock(mutex):false) {}
        bool Ready() const { return !mutex || acquired; }
        ~OutputLock() { if(acquired) ReleaseMutex(mutex); }
    };
}
