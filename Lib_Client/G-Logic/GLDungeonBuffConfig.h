#pragma once

#include "GLDefine.h"
#include "GLSkillDefine.h"
#include "IniLoader.h"

// Optional, transient system buffs for one dungeon configuration.  Skill ranks
// use the native zero-based representation (0 is the first rank).
struct GLDUNGEON_BUFF_CONFIG
{
    enum { MAX_BUFFS=2 };

    struct ENTRY
    {
        SNATIVEID sidSkill;
        WORD wLevel;
        BOOL bEnabled;

        ENTRY() { Reset(); }
        void Reset()
        {
            sidSkill=NATIVEID_NULL();
            wLevel=0;
            bEnabled=FALSE;
        }
    };

    BOOL bEnabled;
    ENTRY sBuff[MAX_BUFFS];

    GLDUNGEON_BUFF_CONFIG() { Reset(); }

    void Reset()
    {
        bEnabled=FALSE;
        for (int i=0; i<MAX_BUFFS; ++i) sBuff[i].Reset();
    }

    bool Load(CIniLoader& file)
    {
        Reset();
        // Missing optional keys must never open a modal dialog at startup.
        file.SetUseErrorMsgBox(FALSE);
        std::string enabled;
        unsigned int requested=0;
        if (file.GetKeySize("BUFFS","Enabled")!=1 ||
            !file.getflag("BUFFS","Enabled",0,1,enabled) ||
            !ParseUnsigned(enabled,1,requested) || requested!=1) return false;

        bool any=false;
        for (int i=0; i<MAX_BUFFS; ++i)
        {
            const char* key=i==0?"Buff1":"Buff2";
            if (file.GetKeySize("BUFFS",key)!=1) continue;
            std::string values[3];
            unsigned int numbers[3]={0,0,0};
            bool valid=true;
            for (int field=0; field<3; ++field)
            {
                const unsigned int limit=field==2?SKILL::MAX_LEVEL-1:SNATIVEID::ID_NULL-1;
                if (!file.getflag("BUFFS",key,field,3,values[field]) ||
                    !ParseUnsigned(values[field],limit,numbers[field]))
                {
                    valid=false;
                    break;
                }
            }
            if (!valid) continue;
            const SNATIVEID skill((WORD)numbers[0],(WORD)numbers[1]);
            // A repeated skill cannot own two native system-buff slots.
            if (i>0 && sBuff[0].bEnabled && sBuff[0].sidSkill==skill) continue;
            sBuff[i].sidSkill=skill;
            sBuff[i].wLevel=(WORD)numbers[2];
            sBuff[i].bEnabled=TRUE;
            any=true;
        }
        bEnabled=any?TRUE:FALSE;
        return any;
    }

private:
    static bool IsSpace(char c)
    {
        return c==' ' || c=='\t' || c=='\r' || c=='\n';
    }

    // CIniLoader's integer overload uses atoi; read strings instead so invalid
    // text, negative values, overflow and out-of-range ranks fail closed.
    static bool ParseUnsigned(const std::string& text, unsigned int limit, unsigned int& result)
    {
        size_t first=0, last=text.size();
        while (first<last && IsSpace(text[first])) ++first;
        while (last>first && IsSpace(text[last-1])) --last;
        if (first==last) return false;
        unsigned int value=0;
        for (size_t at=first; at<last; ++at)
        {
            if (text[at]<'0' || text[at]>'9') return false;
            const unsigned int digit=(unsigned int)(text[at]-'0');
            if (value>limit/10 || (value==limit/10 && digit>limit%10)) return false;
            value=value*10+digit;
        }
        result=value;
        return true;
    }
};
