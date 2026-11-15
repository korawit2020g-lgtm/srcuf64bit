#pragma once
#include <limits.h>

// GLNEEDEXP indexes by level itself, including the cap (not level - 1).
// Keep this policy independent of MFC so both runtime and data QA use it.
namespace GLExperienceTable
{
    inline bool Parse(const char* text, __int64& value)
    {
        if (!text) return false;
        const unsigned char* p=reinterpret_cast<const unsigned char*>(text);
        while (*p==' ' || *p=='\t') ++p;
        if (*p<'0' || *p>'9') return false;
        __int64 result=0;
        do
        {
            const int digit=*p-'0';
            // LLONG_MAX is the runtime's uninitialised-table sentinel.
            if (result>((_I64_MAX-1)-digit)/10) return false;
            result=result*10+digit;
            ++p;
        } while (*p>='0' && *p<='9');
        while (*p==' ' || *p=='\t' || *p=='\r') ++p;
        if (*p) return false;
        value=result;
        return true;
    }

    inline bool Complete(const __int64* rows, unsigned count, unsigned capacity, unsigned cap)
    {
        if (!rows || cap==0 || cap>=capacity || count<=cap || count>capacity) return false;
        for (unsigned i=1;i<=cap;++i)
            if (rows[i]<=0 || rows[i]==_I64_MAX || rows[i]<rows[i-1]) return false;
        return rows[0]>=0 && rows[0]!=_I64_MAX;
    }
}
