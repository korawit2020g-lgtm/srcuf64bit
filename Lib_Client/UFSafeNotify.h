/*ufdev safe*/
//==============================================================================
//  Client-only hook: Lib_Client calls UFSafeNotify_GameEnter() when the player
//  enters the game world.  MiniA.exe registers the real handler from UFSafe at
//  startup.  Server builds link this stub and never register a handler.
//==============================================================================
#ifndef UFSAFE_NOTIFY_H
#define UFSAFE_NOTIFY_H

typedef void (*UFSafeNotifyFn)(void);

void UFSafeNotify_SetGameEnter(UFSafeNotifyFn fn);
void UFSafeNotify_GameEnter(void);

#endif // UFSAFE_NOTIFY_H
