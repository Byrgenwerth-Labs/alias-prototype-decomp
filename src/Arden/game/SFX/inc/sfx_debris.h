// sfx_debris.h -- starts flying debris

#ifndef SFX_DEBRIS_H
#define SFX_DEBRIS_H

#include "Core/game/timer/inc/timer.h"

/*
================
Sfx_DebrisStart
================
*/
static inline void Sfx_DebrisStart(sSfxDebris *pDebris, s32 lifeTime) // our name
{
    u32 time = Timer_GetTime();

    pDebris->lifeTime = lifeTime;
    pDebris->prevCreateTime = time;
    pDebris->prevUpdateTime = time;
    pDebris->partsCreatePause = 0;
}

#endif
