#pragma once
#include <stddef.h>

// PCID is an untrusted client fingerprint, never an authentication credential.
inline bool NormalizePCID(const char* input, char output[33])
{
    if(!input || !output) return false;
    for(size_t i=0;i<32;++i) {
        char c=input[i];
        if(c>='a' && c<='f') c=char(c-'a'+'A');
        if(!((c>='0' && c<='9') || (c>='A' && c<='F'))) return false;
        output[i]=c;
    }
    output[32]=0;
    return input[32]==0;
}

// Lookup contract: 0=allowed, 1=blocked, everything else=unavailable/invalid.
inline bool PCIDMayAuthenticate(int lookupResult) { return lookupResult==0; }
