#pragma once
#include <windows.h>

namespace UFAccountReward
{
    // Trusted, transient marker: a complete synchronous save succeeded just
    // before the claim. Freeze/remove this actor and reload SQL on next login;
    // never write its unconfirmed inventory or retain a failed final-save job.
    const DWORD PresavedReloadOnly=0xFFFFFFFFU;
    // Field main loop only. Complete the removal before dispatching another
    // queued message, including direct global handlers and async DB replies.
    bool PendingPresavedDisconnect(DWORD& character);
    void FinishPresavedDisconnect();
}
