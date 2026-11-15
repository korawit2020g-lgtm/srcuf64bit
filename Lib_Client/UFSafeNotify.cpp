/*ufdev safe*/
#include "stdafx.h"
#include "UFSafeNotify.h"

static UFSafeNotifyFn s_pfnGameEnter = 0;

void UFSafeNotify_SetGameEnter(UFSafeNotifyFn fn)
{
    s_pfnGameEnter = fn;
}

void UFSafeNotify_GameEnter(void)
{
    if (s_pfnGameEnter)
        s_pfnGameEnter();
}
