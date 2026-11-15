#pragma once
#include <windows.h>
#include <map>
#include <string>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "../../Lib_Engine/DxCommon/DiagnosticLogOnce.h"
#include "../../Lib_Engine/DxCommon/DebugSet.h"

// Only data-loader diagnostics. Never use this for financial/item audit events.
namespace LoadWarningLog
{
    struct Entry
    {
        unsigned long count, reported;
        DWORD last;
        Entry() : count(0), reported(0), last(0) {}
    };
    struct Store
    {
        std::map<std::string,Entry> entries;
        CRITICAL_SECTION lock;
        HANDLE writer;
        char path[MAX_PATH], previous[MAX_PATH];
        unsigned long overflow;
        Store() : writer(NULL), overflow(0)
        {
            InitializeCriticalSection(&lock);
            path[0]=previous[0]=0;
            char root[MAX_PATH]={0};
            DWORD n=GetModuleFileNameA(NULL,root,MAX_PATH);
            if(!n || n>=MAX_PATH) return;
            char* slash=strrchr(root,'\\');
            if(!slash) return;
            slash[1]=0;
            if(strlen(root)>MAX_PATH-70) return;
            char directory[MAX_PATH];
            const char* configured=CDebugSet::GetPath();
            if(configured && configured[0] && strlen(configured)<MAX_PATH-40)
                strcpy(directory,configured);
            else sprintf(directory,"%sErrorLog",root);
            if(!CreateDirectoryA(directory,NULL) && GetLastError()!=ERROR_ALREADY_EXISTS) return;
            sprintf(path,"%s\\load_warnings.log",directory);
            sprintf(previous,"%s\\load_warnings.previous.log",directory);
            writer=CreateMutexA(NULL,FALSE,"Local\\RANJELLY_LoadWarningWriter_v1");
        }
        bool Append(const char* message)
        {
            if(!path[0] || !writer) return false;
            DWORD wait=WaitForSingleObject(writer,100);
            if(wait!=WAIT_OBJECT_0 && wait!=WAIT_ABANDONED) return false;
            HANDLE file=CreateFileA(path,GENERIC_READ|FILE_APPEND_DATA,FILE_SHARE_READ,NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
            if(file==INVALID_HANDLE_VALUE) { ReleaseMutex(writer); return false; }
            DWORD high=0, size=GetFileSize(file,&high);
            if(high || size>=1024*1024)
            {
                CloseHandle(file);
                if(!MoveFileExA(path,previous,MOVEFILE_REPLACE_EXISTING)) { ReleaseMutex(writer); return false; }
                file=CreateFileA(path,FILE_APPEND_DATA,FILE_SHARE_READ,NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
                if(file==INVALID_HANDLE_VALUE) { ReleaseMutex(writer); return false; }
            }
            SYSTEMTIME t; GetLocalTime(&t);
            char line[1600]={0};
            _snprintf(line,sizeof(line)-1,"[%04u-%02u-%02u %02u:%02u:%02u] pid=%lu %s\r\n",
                t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,GetCurrentProcessId(),message);
            DWORD written=0, bytes=(DWORD)strlen(line);
            bool ok=WriteFile(file,line,bytes,&written,NULL)!=FALSE && written==bytes;
            CloseHandle(file); ReleaseMutex(writer); return ok;
        }
        void Summary(const std::string& key,Entry& e)
        {
            if(e.count<=e.reported) return;
            char line[1400]={0};
            _snprintf(line,sizeof(line)-1,"SUMMARY %s | total=%lu | additional=%lu",key.c_str(),e.count,e.count-e.reported);
            if(Append(line)) e.reported=e.count;
            e.last=GetTickCount();
        }
        ~Store()
        {
            // Once per key per process; no shutdown summaries or repeat writes.
            if(writer) CloseHandle(writer);
            DeleteCriticalSection(&lock);
        }
    };
    inline Store& GetStore() { static Store s; return s; }
    inline void Write(const char* key,const char* format,...)
    {
        // User-disabled diagnostics only; callers still validate/load normally.
        if(!strncmp(key,"genitem:",8) || !strncmp(key,"applynum:",9) || !strncmp(key,"crowsale:",9)) return;
        Store& s=GetStore();
        EnterCriticalSection(&s.lock);
        if(s.entries.find(key)==s.entries.end() && s.entries.size()>=4096)
        {
            if(!s.overflow) s.Append("WARNING unique-key-limit=4096; further new keys counted only");
            ++s.overflow; LeaveCriticalSection(&s.lock); return;
        }
        Entry& e=s.entries[key]; ++e.count;
        if(e.count==1 && !DiagnosticLogOnce::First((std::string("loader:")+key).c_str()))
            e.reported=1; // Already recorded in an earlier run of this installation.
        if(e.reported==0)
        {
            char message[1200]={0};
            va_list args; va_start(args,format);
            _vsnprintf(message,sizeof(message)-1,format,args); va_end(args);
            if(s.Append(message)) e.reported=e.count;
            e.last=GetTickCount();
        }
        // Repeats are counted in memory only; do not write periodic summaries.
        LeaveCriticalSection(&s.lock);
    }
}
