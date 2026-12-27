// Portals.c -- the cells of a level, which are its rooms, and the one that the camera is in

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

sCellVisInfo gaVisCells[13];
u32 gNumVisCells;
sCell *gpCurCell;
sActiveLight *gpALList;
sActiveLight *gpALPool;

/*
================
Ptl_Init

Starts with the camera in the cell of that number, and makes the lists for the lights that shine on an object
================
*/
void Ptl_Init(u32 startCellID)
{
    u32 i;

    gpCurCell = (sCell *) ((u32) gpWorld->pCellData + gpWorld->pCellData[startCellID + 1]);
    gNumVisCells = 0;

    gpALPool = LLCreateList();
    for (i = 0; i < 2; i++) {
        LLGetNewLinkedNode(gpALPool, sizeof(sActiveLight));
    }
    gpALList = LLCreateList();
}

/*
================
Ptl_Term
================
*/
void Ptl_Term(void)
{
    LLFreeList(gpALPool);
    gpALPool = NULL;
    LLFreeList(gpALList);
    gpALList = NULL;
}

/*
================
Ptl_GetNextCell

Which cell something is in that was in pPrevCell and has moved from pPrevPos to pCurPos: the one behind the active portal that it
went through, or still pPrevCell
================
*/
sCell *Ptl_GetNextCell(sVec3 *pPrevPos, sVec3 *pCurPos, sCell *pPrevCell)
{
    u32 i;
    sColRay ray0;
    f32 t;

    if (!pPrevCell) {
        return NULL;
    }

    ray0.o = *pPrevPos;
    Vec3_Sub(&ray0.n, pCurPos, pPrevPos);
    if (ray0.n.x * ray0.n.x + ray0.n.y * ray0.n.y + ray0.n.z * ray0.n.z == 0.0f) {
        return pPrevCell;
    }

    for (i = 0; i < pPrevCell->numPtls; i++) {
        sPortal *pPortal = pPrevCell->pPtlsList[i];
        sCell *pNextCell = NULL;

        if (!pPortal->bActive) {
            continue;
        }

        if (pPortal->aCells[0] == pPrevCell) {
            pNextCell = pPortal->aCells[1];
        } else if (pPortal->aCells[1] == pPrevCell) {
            pNextCell = pPortal->aCells[0];
        }
        if (!pNextCell) {
            continue;
        }

        if (Col_RayQuadIntersect(&ray0, &pPortal->colQuad, &t) && t >= 0.0f && t <= 1.0f) {
            return pNextCell;
        }
    }
    return pPrevCell;
}

/*
================
Ptl_ResetCurrentCell

For the developers: the button triangle puts the camera into a cell at the nearest active portal, each time into the one on
its other side
================
*/
void Ptl_ResetCurrentCell(void)
{
    static BOOL bFirst = TRUE;
    u32 i;
    f32 nearestPtlDistSq;
    sPortal *pNearestPtl;

    if (Inp_KeyDown(0, INP_BUTTON_TRIANGLE)) {
        bFirst = !bFirst;

        if (gpWorld->pCellData[0] == 1) {
            gpCurCell = (sCell *) ((u32) gpWorld->pCellData + gpWorld->pCellData[1]);
            return;
        }

        nearestPtlDistSq = FLT_MAX;
        pNearestPtl = (sPortal *) ((u32) gpWorld->pCellData + gpWorld->pCellData[gpWorld->pCellData[0] + 2]);
        for (i = 0; i < gpWorld->pCellData[gpWorld->pCellData[0] + 1]; i++) {
            sVec3 v;
            sPortal *pPtl = (sPortal *) ((u32) gpWorld->pCellData + gpWorld->pCellData[i + gpWorld->pCellData[0] + 2]);
            f32 distSq; // our name

            if (!pPtl->bActive) {
                continue;
            }

            Vec3_Sub(&v, &pPtl->colQuad.v[0], &gpCamera->pos);
            distSq = Vec3_Dot(&v, &v);
            if (distSq < nearestPtlDistSq) {
                nearestPtlDistSq = distSq;
                pNearestPtl = pPtl;
            }
        }
        gpCurCell = bFirst ? pNearestPtl->aCells[0] : pNearestPtl->aCells[1];
    }
}

/*
================
Ptl_SetCurrentCell
================
*/
void Ptl_SetCurrentCell(sCell *pCell)
{
    gpCurCell = pCell;
}

/*
================
Ptl_GetCurrentCell
================
*/
sCell *Ptl_GetCurrentCell(void)
{
    return gpCurCell;
}
