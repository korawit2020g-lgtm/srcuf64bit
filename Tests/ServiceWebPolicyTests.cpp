#include <cstdio>
#include <cstring>
#include "../Lib_Engine/Common/ServiceWebPolicy.h"
int main()
{
    const char* allowed[]={
        "https://ran-refresh.com/ppay/index.php",
        "https://ran-refresh.com",
        "https://RAN-REFRESH.COM/ppay/index.php?x=1#pay"
    };
    const char* blocked[]={
        NULL,"","https://ran-jelly.com/ppay/index.php",
        "https://ran-jelly.com/rank/","http://ran-refresh.com/ppay/index.php",
        "https://ran-refresh.com.evil.example/ppay/index.php",
        "https://ran-refresh.com@evil.example/",
        "https://evil.example/https://ran-refresh.com/",
        "https://ran-refresh.com:443/ppay/index.php",
        "javascript:alert(1)","file:///C:/test.html",
        "https://ran-refresh.com\\@evil.example/",
        "https://ran-refresh.com/with space",
        "https://ran-refresh.com/\nheader",
        "https://ran-refresh.com/\"quoted"
    };
    unsigned checks=0;
    if(std::strcmp(ServiceWebPolicy::DefaultTopupUrl(),allowed[0])!=0) return 1;
    ++checks;
    for(unsigned i=0;i<sizeof(allowed)/sizeof(allowed[0]);++i) {
        if(!ServiceWebPolicy::Allowed(allowed[i])) return 2;
        ++checks;
    }
    for(unsigned i=0;i<sizeof(blocked)/sizeof(blocked[0]);++i) {
        if(ServiceWebPolicy::Allowed(blocked[i])) return 3;
        ++checks;
    }
    std::printf("PASS %u URL policy checks; new payment URL allowed, old origin and unsafe URLs blocked\n",checks);
    return 0;
}
