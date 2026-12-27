// Sfx_Fire.c -- fires, explosions and their smoke: where they burn, and the particles that they are made of

#include "common.h"
#include "Core/game/timer/inc/timer.h"
#include "Arden/game/SFX/inc/sfx_fire.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/maths/inc/maths.h"
#include "Core/game/maths/inc/mathtrig.h"
#include "Core/game/maths/inc/ps2_qtn.h"

u32 gFireTxCoodIndexes[4][4] = {
    { 0, 1, 2, 3 },
    { 3, 0, 1, 2 },
    { 2, 3, 0, 1 },
    { 1, 2, 3 }
};
sSfxFireTxSet gFireTxSet[3] = {
    { 1, { { "fire.tex", 4, 0.25f, 0.25f, 16, NULL } } },
    { 1, { { "xplo_smoke.tex", 4, 0.25f, 0.25f, 16, NULL } } },
    { 1, { { "xplo.tex", 4, 0.25f, 0.25f, 16, NULL } } }
};
sSfxFireCreateParams gSfxFireCP[5] = {
    {
        10, 1000, 500, 0.0035f, 0.03f, 9.0f, 1.0f, 2.0f, 1.0f, 0.0f, 0.0f, 55.0f, 125.0f, 5.0f, 5.0f, 0, 0, 1, 1,
        { 0.0f, 0.0f, 0.0f }
    },
    {
        50, 200, 300, 0.0f, 0.0f, 10.0f, 5.0f, 1.0f, 0.25f, 0.001f, 0.001f, 70.0f, 110.0f, 5.0f, 5.0f, 1, 0, 2, 4,
        { 0.0f, 0.0f, 0.0f }
    },
    {
        4, 500, 400, 0.08f, 0.02f, 30.0f, 20.0f, 0.5f, 1.0f, 0.005f, 0.005f, 80.0f, 100.0f, 0.0f, 1.0f, 2, 1, 1, 4,
        { 0.0f, 0.0f, 0.0f }
    },
    {
        3, 3500, 500, 0.02f, 0.03f, 25.0f, 10.0f, 2.0f, 1.0f, 0.001f, 0.005f, 80.0f, 100.0f, 0.0f, 2.0f, 1, 1, 1,
        4, { 0.0f, 0.0f, 0.0f }
    },
    {
        300, 125, 1, 0.0f, 0.0f, 2.0f, 0.0f, 0.0f, 0.0f, 0.001f, 0.005f, 80.0f, 100.0f, 0.0f, 0.0f, 2, 0, 1, 4,
        { 0.0f, 0.0f, 0.0f }
    }
};
f32 gSfxFireSinTab[360];
f32 gSfxFireCosTab[360];
sSfxFire *gpFirePool;
sSfxFire *gpFireList;
sSfxFireParticle *gpFirePartPool;

/*
================
Sfx_FireDirVecInit

Fills the tables with the sine and cosine of each whole degree
================
*/
void Sfx_FireDirVecInit(void)
{
    f32 deg;
    u32 i;

    for (i = 0, deg = 0.0f; i < 360; i++, deg += 1.0f) {
        gSfxFireSinTab[i] = sin(DEG2RAD(deg));
        gSfxFireCosTab[i] = cos(DEG2RAD(deg));
    }
}

/*
================
Sfx_FireNew

Takes a fire from the unused ones, or makes one if none is left
================
*/
static inline sSfxFire *Sfx_FireNew(void) // our name
{
    if (!gpFirePool->pNext) {
        u32 i;

        LLGetNewLinkedNode(gpFirePool, sizeof(sSfxFire));

        for (i = 0; i < 2; i++) {
            gpFirePool->pNext->pPartList[i] = LLCreateList();
        }
    }

    return LLLinkNode(gpFireList, LLUnlinkNode(gpFirePool->pNext));
}

/*
================
Sfx_FireFree

Puts a fire back to the unused ones. It keeps its lists
================
*/
static inline void Sfx_FireFree(sSfxFire *pFire) // our name
{
    LLLinkNode(gpFirePool, LLUnlinkNode(pFire));
}

/*
================
Sfx_FirePartNew

Takes a particle from the unused ones, or makes one if none is left, and puts it into pPartList
================
*/
static inline sSfxFireParticle *Sfx_FirePartNew(sSfxFireParticle *pPartList) // our name
{
    if (!gpFirePartPool->pNext) {
        LLGetNewLinkedNode(gpFirePartPool, sizeof(sSfxFireParticle));
    }

    return LLLinkNode(pPartList, LLUnlinkNode(gpFirePartPool->pNext));
}

/*
================
Sfx_FirePartFree

Puts a particle back to the unused ones
================
*/
static inline void Sfx_FirePartFree(sSfxFireParticle *pPart) // our name
{
    LLLinkNode(gpFirePartPool, LLUnlinkNode(pPart));
}

/*
================
Sfx_FireInit

numParticles is how many particles all fires have together
================
*/
void Sfx_FireInit(u32 numParticles)
{
    u32 i;

    Sfx_FireDirVecInit();

    gpFirePool = LLCreateList();
    gpFireList = LLCreateList();
    gpFirePartPool = LLCreateList();

    for (i = 0; i < numParticles; i++) {
        LLGetNewLinkedNode(gpFirePartPool, sizeof(sSfxFireParticle));
    }

    Sfx_FireInitPlatform();
}

/*
================
Sfx_FireCleanup
================
*/
void Sfx_FireCleanup(void)
{
    u32 i;

    Sfx_FireCleanupPlatform();

    if (gpFireList) {
        while (gpFireList->pNext) {
            sSfxFire *pFire = gpFireList->pNext;

            Sfx_FireDelete(pFire);
            for (i = 0; i < 2; i++) {
                LLFreeList(pFire->pPartList[i]);
            }
        }
    }

    LLFreeList(gpFirePartPool);
    LLFreeList(gpFireList);
    LLFreeList(gpFirePool);
}

/*
================
Sfx_FireCreate

A place that burns. Nothing is seen there until Sfx_FireStart says for how long
================
*/
sSfxFire *Sfx_FireCreate(u32 type, sVec3 *pPos, sCell *pCell)
{
    sSfxFire *pFire = Sfx_FireNew();

    pFire->cp = gSfxFireCP[type];

    pFire->bFireTerminate = FALSE;
    pFire->lifeTime = 0;

    memset(pFire->numParts, 0, sizeof(pFire->numParts));

    pFire->prevCreateTime = pFire->prevUpdateTime = Timer_GetTime();
    Sfx_FireSetPos(pFire, pPos, TRUE);
    pFire->pCell = pCell;

    return pFire;
}

/*
================
Sfx_FireDelete

Puts a fire out at once, with all of its particles
================
*/
void Sfx_FireDelete(sSfxFire *pFire)
{
    u32 i;

    for (i = 0; i < 2; i++) {
        while (pFire->pPartList[i]->pNext) {
            Sfx_FirePartFree(pFire->pPartList[i]->pNext);
        }
    }

    Sfx_FireFree(pFire);
}
