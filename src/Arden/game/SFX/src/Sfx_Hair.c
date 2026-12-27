// Sfx_Hair.c -- hair that swings: a mesh of points, held together by links, that moves the bones of a skin

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/maths/inc/maths.h"
#include "Core/game/timer/inc/timer.h"

u32 NUM_CONSTRAINT_LOOPS = 3;
u32 NUM_TIME_STEPS = 2;
sSfxHairCreateParams gSfxHairCP[1] = { { { 0.0f, 0.0f, 0.0f }, 1.8f, 0.8f, 0.3f, 0.1f, 0.35f, 0.3f } };
BOOL gbHairDbgInfo = 1;
BOOL gbDrawSkel = 0;
sSfxHair *gpHairPool;
sSfxHair *gpHairList;

/*
================
DbgPrintf

Prints nothing in this version
================
*/
static void DbgPrintf(char *buff)
{
}

/*
================
Sfx_HairNew

Takes a head of hair from the unused ones, or makes one if none is left
================
*/
static inline sSfxHair *Sfx_HairNew(void) // our name
{
    if (!gpHairPool->pNext) {
        LLGetNewLinkedNode(gpHairPool, sizeof(sSfxHair));
    }

    return LLLinkNode(gpHairList, LLUnlinkNode(gpHairPool->pNext));
}

/*
================
Sfx_HairFree

Puts a head of hair back to the unused ones
================
*/
static inline void Sfx_HairFree(sSfxHair *pHair) // our name
{
    LLLinkNode(gpHairPool, LLUnlinkNode(pHair));
}

/*
================
Sfx_HairInit
================
*/
void Sfx_HairInit(void)
{
    gpHairPool = LLCreateList();
    gpHairList = LLCreateList();
}

/*
================
Sfx_HairCleanup
================
*/
void Sfx_HairCleanup(void)
{
    if (gpHairList) {
        while (gpHairList->pNext) {
            Sfx_HairDelete(gpHairList->pNext);
        }
    }

    LLFreeList(gpHairList);
    LLFreeList(gpHairPool);
}

/*
================
Sfx_HairCreate

Hair for a head: a particle for each node of pAnimSkel and a link from each to its parent. Particles whose node has "rigid" in its name stay where
they are on the head, those with "stiff" swing less. The hair does not go into the sphere around pColSphereOSPos, which stands for the head
================
*/
sSfxHair *Sfx_HairCreate(u32 type, sAnimSkel *pAnimSkel, sMat33 *pMat, sVec3 *pPos, sRdrSkin *pRdrSkin, sVec3 *pColSphereOSPos, f32 colSphereRad)
{
    sSfxHair *pHair = Sfx_HairNew();
    u32 i;
    sSfxHairParticle *pPart;
    sSfxHairLink *pLink;
    f32 startY;
    f32 endY;

    memset(&pHair->cp, 0, sizeof(sSfxHair) - 8);

    pHair->cp = gSfxHairCP[type];
    Sfx_HairSetWorldTransform(pHair, pMat, pPos, TRUE);
    pHair->colSphereOSPos = *pColSphereOSPos;
    pHair->colSphereRad = colSphereRad;

    pHair->pAnimSkel = pAnimSkel;
    pHair->pRdrSkin = pRdrSkin;

    pHair->animOut.numNodes = pAnimSkel->numNodes;
    for (i = 0; i < pHair->animOut.numNodes; i++) {
        pHair->animOut.aMat[i] = pHair->mat;
    }

    pHair->numParts = pHair->pAnimSkel->numNodes;
    pHair->numLinks = pHair->numParts - 1;

    pHair->pParts = Mem_Malloc(pHair->numParts * sizeof(sSfxHairParticle), "Cloth sim particles");
    pHair->pLinks = Mem_Malloc(pHair->numLinks * sizeof(sSfxHairLink), "Cloth sim links");

    // the highest and the lowest particle
    pPart = pHair->pParts;
    for (i = 0; i < pAnimSkel->numNodes; i++) {
        sAnimNode *pNode = &pAnimSkel->aNode[i]; // our name

        Vec3_Copy(&pPart->osPos, &pNode->pos);

        if (i == 0) {
            startY = pPart->osPos.y;
            endY = startY;
        } else if (pPart->osPos.y > startY) {
            startY = pPart->osPos.y;
        } else if (pPart->osPos.y < endY) {
            endY = pPart->osPos.y;
        }

        pPart++;
    }

    pLink = pHair->pLinks;
    for (i = 0; i < pAnimSkel->numNodes; i++) {
        sAnimNode *pNode = &pAnimSkel->aNode[i]; // our name

        if (pNode->parent != -1) {
            pLink->pPart0 = &pHair->pParts[i];
            pLink->pPart1 = &pHair->pParts[pNode->parent];
            pLink++;
        }
    }
    endY = startY - endY;

    for (i = 0; i < pHair->numParts; i++) {
        f32 ht;
        BOOL bStiff;

        pPart = &pHair->pParts[i];

        Vec3_MulMat(&pPart->pos, &pPart->osPos, pMat);
        Vec3_AddEq(&pPart->pos, pPos);
        Vec3_Copy(&pPart->prevPos, &pPart->pos);

        if (strstr(pHair->pAnimSkel->aNode[i].nameStr, "rigid")) {
            pPart->bLocked = TRUE;
        } else {
            pPart->bLocked = FALSE;
        }

        bStiff = FALSE;
        if (strstr(pHair->pAnimSkel->aNode[i].nameStr, "stiff")) {
            bStiff = TRUE;
        }

        pPart->acc.x = 0.0f;
        pPart->acc.y = 0.0f;
        pPart->acc.z = 0.0f;

        // the lower it is, the further it can swing
        ht = startY - pPart->osPos.y;
        if (bStiff) {
            pPart->stiffnessFac = pHair->cp.stiffnessFacB0 + ht * ht / (endY * endY) * (pHair->cp.stiffnessFacB1 - pHair->cp.stiffnessFacB0);
        } else {
            pPart->stiffnessFac = pHair->cp.stiffnessFacA0 + ht * ht / (endY * endY) * (pHair->cp.stiffnessFacA1 - pHair->cp.stiffnessFacA0);
        }
    }

    for (i = 0; i < pHair->numLinks; i++) {
        sVec3 v;

        pLink = &pHair->pLinks[i];
        Vec3_Sub(&v, &pLink->pPart0->osPos, &pLink->pPart1->osPos);
        pLink->orgLen = Vec3_Norm(&v);
    }

    pHair->prevUpdateTime = Timer_GetTime();

    return pHair;
}

/*
================
Sfx_HairDelete
================
*/
void Sfx_HairDelete(sSfxHair *pHair)
{
    Mem_Free(pHair->pParts);
    Mem_Free(pHair->pLinks);
    Sfx_HairFree(pHair);
}

/*
================
Sfx_HairRender

Nothing if gbDrawSkel asks for the bones instead, which this version does not draw
================
*/
void Sfx_HairRender(void)
{
    sSfxHair *pHair;

    for (pHair = gpHairList->pNext; pHair; pHair = pHair->pNext) {
        if (!gbDrawSkel) {
            Rdr_SkinRender(pHair->pRdrSkin, &pHair->animOut, pHair->pAnimSkel);
        }
    }
}

/*
================
Sfx_HairSetWorldTransform

Where the head is now. bInit says that it was put there and did not move, so the hair does not swing
================
*/
void Sfx_HairSetWorldTransform(sSfxHair *pHair, sMat33 *pMat, sVec3 *pPos, BOOL bInit)
{
    pHair->mat = *pMat;

    if (bInit) {
        pHair->prevPos = *pPos;
    } else {
        pHair->prevPos = pHair->pos;
    }

    pHair->pos = *pPos;
}
