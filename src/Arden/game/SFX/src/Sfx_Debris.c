// Sfx_Debris.c -- debris that flies off, burns and falls down

#include "common.h"
#include "Core/game/timer/inc/timer.h"
#include "Arden/game/SFX/inc/sfx_fire.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/maths/inc/mathtrig.h"
#include "Core/game/maths/inc/ps2_qtn.h"

sSfxDebrisShapeSet gDebrisShapeSet[1] = {
    {
        4,
        {
            { "debris01", NULL },
            { "debris02", NULL },
            { "debris03", NULL },
            { "debris04", NULL }
        }
    }
};
sSfxDebrisCreateParams gSfxDebrisCP[1] = {
    { 250, 50, 15, 5, 0, 50, 0.7f, 0.1f, 0.05f, 0.25f, 0.0f, 360.0f, 3.0f, 4.0f, 0, 1, { 0.0f, -0.05f, 0.0f } }
};
sSfxDebris *gpDebrisPool;
sSfxDebris *gpDebrisList;
sSfxDebrisParticle *gpDebrisPartPool;

/*
================
Sfx_DebrisNew

Takes a source of debris from the unused ones, or makes one if none is left
================
*/
static inline sSfxDebris *Sfx_DebrisNew(void) // our name
{
    if (!gpDebrisPool->pNext) {
        LLGetNewLinkedNode(gpDebrisPool, sizeof(sSfxDebris));
    }

    return LLLinkNode(gpDebrisList, LLUnlinkNode(gpDebrisPool->pNext));
}

/*
================
Sfx_DebrisFree

Puts a source of debris back to the unused ones
================
*/
static inline void Sfx_DebrisFree(sSfxDebris *pDebris) // our name
{
    LLLinkNode(gpDebrisPool, LLUnlinkNode(pDebris));
}

/*
================
Sfx_DebrisPartNew

Takes a piece from the unused ones, or makes one if none is left, and puts it into pPartList
================
*/
static inline sSfxDebrisParticle *Sfx_DebrisPartNew(sSfxDebrisParticle *pPartList) // our name
{
    if (!gpDebrisPartPool->pNext) {
        LLGetNewLinkedNode(gpDebrisPartPool, sizeof(sSfxDebrisParticle));
    }

    return LLLinkNode(pPartList, LLUnlinkNode(gpDebrisPartPool->pNext));
}

/*
================
Sfx_DebrisPartFree

Puts a piece back to the unused ones
================
*/
static inline void Sfx_DebrisPartFree(sSfxDebrisParticle *pPart) // our name
{
    LLLinkNode(gpDebrisPartPool, LLUnlinkNode(pPart));
}

/*
================
Sfx_DebrisInit
================
*/
void Sfx_DebrisInit(void)
{
    gpDebrisPool = LLCreateList();
    gpDebrisList = LLCreateList();
    gpDebrisPartPool = LLCreateList();
}

/*
================
Sfx_DebrisCleanup
================
*/
void Sfx_DebrisCleanup(void)
{
    if (gpDebrisList) {
        while (gpDebrisList->pNext) {
            Sfx_DebrisDelete(gpDebrisList->pNext);
        }
    }

    LLFreeList(gpDebrisPartPool);
    LLFreeList(gpDebrisList);
    LLFreeList(gpDebrisPool);
}

/*
================
Sfx_DebrisCreate

A place that debris flies from. Nothing happens there until Sfx_DebrisStart says for how long
================
*/
sSfxDebris *Sfx_DebrisCreate(u32 type, sVec3 *pPos, sCell *pCell)
{
    sSfxDebris *pDebris = Sfx_DebrisNew();

    memset(&pDebris->cp, 0, sizeof(sSfxDebris) - 8);

    pDebris->cp = gSfxDebrisCP[type];
    pDebris->prevCreateTime = pDebris->prevUpdateTime = Timer_GetTime();
    pDebris->pPartList = LLCreateList();
    pDebris->pos = *pPos;
    pDebris->pCell = pCell;

    return pDebris;
}

/*
================
Sfx_DebrisDelete

Takes the place away, with all pieces that are still in the air
================
*/
void Sfx_DebrisDelete(sSfxDebris *pDebris)
{
    while (pDebris->pPartList->pNext) {
        Sfx_DebrisPartFree(pDebris->pPartList->pNext);
    }
    LLFreeList(pDebris->pPartList);
    Sfx_DebrisFree(pDebris);
}

/*
================
Sfx_DebrisUpdate

Moves all debris and lets new pieces fly off. Each piece turns, falls and has a small fire of its own, which goes out with it
================
*/
void Sfx_DebrisUpdate(void)
{
    sSfxDebris *pDebris;
    u32 time = Timer_GetTime();

    for (pDebris = gpDebrisList->pNext; pDebris; pDebris = pDebris->pNext) {
        sSfxDebrisParticle *pPart;
        sSfxDebrisParticle *pTemp;
        u32 dt;
        u32 dtClamp;
        u32 i;

        // nothing gets further than a second at once
        dt = MIN(time - pDebris->prevUpdateTime, 1000);
        dtClamp = MIN(dt, 1000);
        pDebris->prevUpdateTime = time;

        if (pDebris->lifeTime != -1369) {
            pDebris->lifeTime -= dt;
            pDebris->lifeTime = MAX(pDebris->lifeTime, 0);
        }

        pPart = pDebris->pPartList->pNext;
        while (pPart) {
            sMat33 mat;

            if (pPart->bDead) {
                pTemp = pPart->pNext;

                Sfx_FireTerminate(pPart->pFire);
                Sfx_DebrisPartFree(pPart);

                pPart = pTemp;

                pDebris->numParts--;
                continue;
            }

            pPart->lifeTime += dt;

            if (pPart->lifeTime >= pPart->totalLifeTime) {
                pPart->lifeTime = pPart->totalLifeTime;
                pPart->bDead = TRUE;
            }

            pPart->pos.x += pPart->v.x * dtClamp;
            pPart->pos.y += pPart->v.y * dtClamp;
            pPart->pos.z += pPart->v.z * dtClamp;

            Mat33_Mul(&mat, &pPart->mat, &pPart->rot);
            pPart->mat = mat;

            Vec3_AddEq(&pPart->v, &pDebris->cp.extAcc);

            Sfx_FireSetPos(pPart->pFire, &pPart->pos, FALSE);

            pPart = pPart->pNext;
        }

        if (pDebris->lifeTime > 0 || pDebris->lifeTime == -1369) {
            u32 partsPerSec = pDebris->cp.partsPerSecMin + rand() % pDebris->cp.partsPerSec;

            dt = MIN(time - pDebris->prevCreateTime, 1000);

            if (dt >= pDebris->partsCreatePause) {
                pDebris->partsCreatePause = pDebris->cp.partsCreatePauseMin + rand() % pDebris->cp.partsCreatePause;
            } else {
                dt = 0;
            }

            partsPerSec = partsPerSec * dt / 1000;

            if (partsPerSec) {
                pDebris->prevCreateTime = time;
                pDebris->numParts += partsPerSec;

                for (i = 0; i < partsPerSec; i++) {
                    s32 angleDelta;
                    s32 theta0;
                    sVec3 dir;
                    f32 speed;
                    f32 rot;
                    f32 scatterFac;
                    sQtn qtn;
                    tAngle ang; // our name

                    angleDelta = pDebris->cp.endAngle - pDebris->cp.startAngle;
                    theta0 = pDebris->cp.startAngle + rand() % angleDelta;

                    speed = rand() % 100 / 100.0f * pDebris->cp.speed + pDebris->cp.minSpeed;
                    rot = rand() % 100 / 100.0f * pDebris->cp.rot + pDebris->cp.minRot;
                    scatterFac = pDebris->cp.minScatter + rand() % 100 / 100.0f * pDebris->cp.maxScatter;

                    pPart = Sfx_DebrisPartNew(pDebris->pPartList);

                    pPart->lifeTime = 0;
                    pPart->totalLifeTime = pDebris->cp.partLifeTimeMin + rand() % pDebris->cp.partLifeTime;
                    pPart->bDead = FALSE;

                    // where it starts: on a circle on the ground, or on a sphere
                    if (!pDebris->cp.bScatterAlongY) {
                        Sfx_FireSetFlatDir(&dir, rand() % 360);
                    } else {
                        Sfx_FireSetDir(&dir, rand() % 360, rand() % 360);
                    }

                    pPart->pos.x = dir.x * scatterFac + pDebris->pos.x;
                    pPart->pos.y = dir.y * scatterFac + pDebris->pos.y;
                    pPart->pos.z = dir.z * scatterFac + pDebris->pos.z;

                    // where it flies to
                    Sfx_FireSetDir(&dir, theta0, rand() % 360);

                    pPart->v.x = dir.x * speed;
                    pPart->v.y = dir.y * speed;
                    pPart->v.z = dir.z * speed;

                    // and how far it turns in each picture
                    ang = rot * 0.5f * (65536.0 / (2.0 * M_PI));
                    Sfx_FireSetDir(&dir, rand() % 360, rand() % 360);
                    Vec3_Scale(&dir, Math_Sin(ang));
                    Qtn_Set(&qtn, Math_Cos(ang), dir.x, dir.y, dir.z);
                    Qtn_ToMat(&pPart->rot, &qtn);

                    Mat33_SetIdentity(&pPart->mat);

                    pPart->pShape = &gDebrisShapeSet[pDebris->cp.shapeSetIndex]
                            .aShapes[rand() % gDebrisShapeSet[pDebris->cp.shapeSetIndex].numShapes];

                    pPart->pFire = Sfx_FireCreate(4, &pPart->pos, pDebris->pCell);
                    Sfx_FireStart(pPart->pFire, -1369);
                }
            }
        }
    }
}

/*
================
Sfx_DebrisRender
================
*/
void Sfx_DebrisRender(void)
{
    sSfxDebris *pDebris;

    for (pDebris = gpDebrisList->pNext; pDebris; pDebris = pDebris->pNext) {
        sSfxDebrisParticle *pPart;

        for (pPart = pDebris->pPartList->pNext; pPart; pPart = pPart->pNext) {
            if (pPart->pShape->pBCShape) {
                sBCShape *pBCShape = pPart->pShape->pBCShape; // our name

                Rdr_ShapeRender(pBCShape->pRdrShape, &pPart->mat, &pPart->pos);
            }
        }
    }
}
