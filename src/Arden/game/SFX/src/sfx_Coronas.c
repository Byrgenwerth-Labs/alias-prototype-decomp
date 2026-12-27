// sfx_Coronas.c -- makes and removes coronas, the glow around a light

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/timer/inc/timer.h"

sSfxCoronaTx gSfxCoronaTx[1] = { { "corona_ps2.tex", NULL } };
sSfxCoronaCreateParams gSfxCoronaCP[1] = { { 450.0f, 0.9994f, 360.0f, 0.01f, 0 } };
sSfxCorona *gpCoronaPool;
sSfxCorona *gpCoronaList;

/*
================
Sfx_CoronaNew

Takes a corona from the unused ones, or makes one if none is left
================
*/
static inline sSfxCorona *Sfx_CoronaNew(void) // our name
{
    if (!gpCoronaPool->pNext) {
        LLGetNewLinkedNode(gpCoronaPool, sizeof(sSfxCorona));
    }

    return LLLinkNode(gpCoronaList, LLUnlinkNode(gpCoronaPool->pNext));
}

/*
================
Sfx_CoronaFree

Puts a corona back to the unused ones
================
*/
static inline void Sfx_CoronaFree(sSfxCorona *pCorona) // our name
{
    LLLinkNode(gpCoronaPool, LLUnlinkNode(pCorona));
}

/*
================
Sfx_CoronaCreate

A glow around the point pPos. visTestIndex: guess, which of the tests finds out whether something stands in front of it
================
*/
sSfxCorona *Sfx_CoronaCreate(u32 type, sVec3 *pPos, u32 visTestIndex)
{
    sSfxCorona *pCorona = Sfx_CoronaNew(); // our name

    pCorona->cp = gSfxCoronaCP[type];
    pCorona->pos = *pPos;

    pCorona->prevUpdateTime = Timer_GetTime();
    pCorona->fadeFac = 0.0f;
    pCorona->intensity = 0.0f;

    pCorona->visTestIndex = visTestIndex;
    pCorona->visTestInProgress = FALSE;

    return pCorona;
}

/*
================
Sfx_CoronaDelete
================
*/
void Sfx_CoronaDelete(sSfxCorona *pCorona)
{
    Sfx_CoronaFree(pCorona);
}
