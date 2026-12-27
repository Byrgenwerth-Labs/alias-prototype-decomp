// sfx_fire.h -- starts, moves and stops a fire

#ifndef SFX_FIRE_H
#define SFX_FIRE_H

#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/timer/inc/timer.h"

/*
================
Sfx_FireSetDir

A direction from two angles in degrees: how steep, and which way
================
*/
static inline void Sfx_FireSetDir(sVec3 *pDir, s32 theta0, s32 theta1) // our name
{
    pDir->x = gSfxFireCosTab[theta0] * gSfxFireCosTab[theta1];
    pDir->y = gSfxFireSinTab[theta0];
    pDir->z = -gSfxFireCosTab[theta0] * gSfxFireSinTab[theta1];
}

/*
================
Sfx_FireSetFlatDir

A direction along the ground
================
*/
static inline void Sfx_FireSetFlatDir(sVec3 *pDir, s32 theta) // our name
{
    pDir->x = gSfxFireCosTab[theta];
    pDir->y = 0.0f;
    pDir->z = gSfxFireSinTab[theta];
}

/*
================
Sfx_FireSetPos

Moves a fire. bInit says that it is put there and doesn't come from where it was, so that no particles are spread along the way
================
*/
static inline void Sfx_FireSetPos(sSfxFire *pFire, sVec3 *pPos, BOOL bInit) // our name
{
    if (bInit) {
        pFire->prevPos = *pPos;
    }
    pFire->pos = *pPos;
}

/*
================
Sfx_FireStart
================
*/
static inline void Sfx_FireStart(sSfxFire *pFire, s32 lifeTime) // our name
{
    u32 time = Timer_GetTime();

    pFire->lifeTime = lifeTime;
    pFire->prevCreateTime = time;
    pFire->prevUpdateTime = time;
}

/*
================
Sfx_FireStop

Makes no more particles. Those that are there burn out
================
*/
static inline void Sfx_FireStop(sSfxFire *pFire) // our name
{
    pFire->lifeTime = 0;
}

/*
================
Sfx_FireTerminate

Lets a fire burn out. Sfx_FireUpdate removes it as soon as its last particle is gone
================
*/
static inline void Sfx_FireTerminate(sSfxFire *pFire) // our name
{
    Sfx_FireStop(pFire);
    pFire->bFireTerminate = TRUE;
}

#endif
