// vmtimer.c -- the timer that each script has. The times are thousandths of a second

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Arden/game/scriptvm/inc/builtin.h"
#include "Arden/game/scriptvm/inc/stackobj.h"
#include "Core/game/timer/inc/timer.h"

static void VirtualMachine_UpdateProgramTimer(void);

static u32 giProgramTimer = 0;

/*
================
VirtualMachine_GetCurrentTime
================
*/
u32 VirtualMachine_GetCurrentTime(void)
{
    VirtualMachine_UpdateProgramTimer();

    return giProgramTimer;
}

/*
================
VirtualMachine_ScriptTimerStart

Script function without arguments: starts the timer
================
*/
s32 VirtualMachine_ScriptTimerStart(PtrVirtualMachine pMachine)
{
    pMachine->timer.bActive = TRUE;
    pMachine->timer.iCurrentTime = VirtualMachine_GetCurrentTime();
    pMachine->timer.iStartTime = pMachine->timer.iCurrentTime;

    return 0;
}

/*
================
VirtualMachine_ScriptTimerCheck

Script function: whether more time than the argument has passed since the start. FALSE while the timer doesn't run
================
*/
s32 VirtualMachine_ScriptTimerCheck(PtrVirtualMachine pMachine)
{
    s32 bTimerExpired;
    s32 iTime = Script_GetIntegerArg(pMachine, 1); // our name

    if (pMachine->timer.bActive) {
        bTimerExpired = pMachine->timer.iCurrentTime - pMachine->timer.iStartTime > iTime;

        Script_ReturnInteger(pMachine, bTimerExpired);
    } else {
        Script_ReturnInteger(pMachine, FALSE);
    }

    return 1;
}

/*
================
VirtualMachine_ScriptTimerEnd

Script function without arguments: stops the timer
================
*/
s32 VirtualMachine_ScriptTimerEnd(PtrVirtualMachine pMachine)
{
    pMachine->timer.bActive = FALSE;
    pMachine->timer.iCurrentTime = 0;
    pMachine->timer.iStartTime = 0;

    return 0;
}

/*
================
VirtualMachine_ScriptTimerElapsedTime

Script function without arguments: the time since the start, or 0 if the timer doesn't run
================
*/
s32 VirtualMachine_ScriptTimerElapsedTime(PtrVirtualMachine pMachine)
{
    s32 ret = 0;

    if (pMachine->timer.bActive == TRUE) {
        ret = VirtualMachine_GetCurrentTime() - pMachine->timer.iStartTime;
    }

    Script_ReturnInteger(pMachine, ret);

    return 1;
}

/*
================
VirtualMachine_UpdateProgramTimer
================
*/
static void VirtualMachine_UpdateProgramTimer(void)
{
    giProgramTimer = Timer_GetTime();
}
