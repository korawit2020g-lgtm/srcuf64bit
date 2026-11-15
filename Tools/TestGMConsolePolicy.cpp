#include "../Lib_ClientUI/Interface/GMConsolePolicy.h"
#include <stdio.h>
#include <stdlib.h>

static int checks = 0;
static void Require(bool value, const char* description)
{
    ++checks;
    if (!value) { printf("FAIL: %s\n", description); exit(1); }
}
int main()
{
    using namespace GMConsolePolicy;
    const unsigned long denied[] = {0,1,2,10,19,23,29,31,255,65535,0xffffffffUL};
    for (size_t i=0;i<sizeof(denied)/sizeof(denied[0]);++i)
    {
        Require(!CanOpen(denied[i]), "normal, merchant, and unknown roles cannot open");
        Require(Validate(denied[i], "/ranlife_stop") != 0, "normal roles cannot execute AI");
    }
    const unsigned long gm[] = {20,21,22};
    for (size_t i=0;i<sizeof(gm)/sizeof(gm[0]);++i)
    {
        Require(CanOpen(gm[i]), "known GM can open");
        Require(Validate(gm[i], "/move2gate 100") == 0, "GM existing route accepted");
        Require(Validate(gm[i], "/ranlife_status") != 0, "AI requires MASTER");
    }
    Require(Validate(30, "/ranlife_status") == 0, "MASTER AI accepted");
    Require(Validate(30, "hello") != 0, "ordinary chat not forwarded");
    Require(Validate(30, "") != 0, "empty rejected");
    Require(Validate(30, "/ranlife_stop\n/ranlife_hunt 450 27 0") != 0, "multi-line paste rejected");
    Require(Validate(30, "/ranlife_stop\r") != 0, "CR rejected");
    Require(Validate(30, "/ranlife\tstatus") != 0, "tab rejected");
    Require(Validate(30, std::string("/x") + char(0) + "hidden") != 0, "embedded NUL rejected");
    Require(Validate(30, std::string("/")+std::string(254,'x')) == 0, "255-byte boundary accepted");
    Require(Validate(30, std::string("/")+std::string(255,'x')) != 0, "oversize rejected");
    Require(Validate(30, "&GM announcement") == 0, "existing announcement prefix retained");
    Require(Trim("   /ranlife_status   ") == "/ranlife_status", "surrounding spaces trimmed");
    Require(Trim("    ").empty(), "all spaces empty");
    Require(Trim("/x\n") == "/x\n", "trim does not conceal pasted line controls");
    for (int i=0;i<PRESET_COUNT;++i)
    {
        const Preset& p=Presets()[i];
        Require(p.label && *p.label, "preset label present");
        Require(Validate(30,p.command)==0, "MASTER preset command valid");
        Require(!p.master || Validate(20,p.command)!=0 || std::string(p.command).find("/ranlife_")!=0,
                "AI presets cannot bypass MASTER");
        Require(std::string(p.command).find("/ranlife_start")==std::string::npos,
                "no retired start command");
    }
    History h;
    Require(h.Previous("draft")=="draft", "empty previous retains draft");
    Require(h.Next()=="draft", "empty next retains draft");
    h.Add("/ranlife_status"); h.Add("/ranlife_status");
    Require(h.Size()==1, "consecutive duplicate collapsed");
    h.Add("/ranlife_list 2");
    Require(h.Previous("unsent")=="/ranlife_list 2", "last command first");
    Require(h.Previous("ignored")=="/ranlife_status", "older command");
    Require(h.Previous("ignored")=="/ranlife_status", "oldest boundary stable");
    Require(h.Next()=="/ranlife_list 2", "history forward");
    Require(h.Next()=="unsent", "unsent draft restored");
    Require(h.Next()=="unsent", "newest boundary stable");
    for (int i=0;i<100;++i) { char b[50]; sprintf(b,"/ranlife_list %d",i); h.Add(b); }
    Require(h.Size()==MAX_HISTORY, "history bounded across many requests");
    for (int i=0;i<100;++i) h.Previous("new draft");
    Require(h.Previous("ignored")=="/ranlife_list 50", "oldest retained after eviction");
    h.Clear();
    Require(h.Size()==0 && h.Next().empty(), "logout clears history and draft");
    printf("PASS: %d GM console policy/history checks\n", checks);
    return 0;
}
