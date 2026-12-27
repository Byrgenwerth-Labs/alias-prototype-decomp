// CollisionDetect.c -- what the characters run into: triangles and quads of the level and its moving objects, sight lines, and edges to climb on

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/maths/inc/ps2_qtn.h"
#include "Core/game/maths/inc/maths.h"
#include "Arden/game/GameObj/inc/obj_game.h"
#include "Arden/game/GameObj/inc/obj_object.h"

static EColRetState TestAABBCollisionAgainstQuadDownwards(sColSimpleDynamics *pColAABB,
        sColCollisionData *pColData, sColQuadInfo *pColQuadInfo, sColQuad *pColQuad);
static EColRetState TestAABBCollisionAgainstQuadHorizontal(sColSimpleDynamics *pColAABB,
        sColCollisionData *pColData, sColQuadInfo *pColQuadInfo, sColQuad *pColQuad);
static EColRetState TestAABBCollisionAgainstTriDownwards(sColSimpleDynamics *pColAABB,
        sColCollisionData *pColData, sColTriInfo *pColTriInfo, sColTri *pColTri);
static EColRetState TestAABBCollisionAgainstTriHorizontal(sColSimpleDynamics *pColAABB,
        sColCollisionData *pColData, sColTriInfo *pColTriInfo, sColTri *pColTri);
static void TestAABBCollisionAgainstDynobs(sColSimpleDynamics *pColAABB, sColCollisionData *pColData);
static BOOL TestAABBAgainstDynobs(register sColAABB *pAABB, sObjGame *pObjExclude);
static void GetClosestWaypointInGridSquare(sColGridInfo *pGridSquare, sVec3 *pPos, sWaypoint **ppClosestWaypoint,
        f32 *pMinSqrDist);
static void GetClosestWaypointInSurroundingSquares(u32 searchOffset, u32 gridX, u32 gridZ,
        sColCellHdr *pColCellHdr, sVec3 *pPos, sWaypoint **ppClosestWaypoint, f32 *pMinSqrDist);
static void TransformColTri(sColTri *pColTriTrans, sColTri *pColTri, sMat33 *pMat, sVec3 *pvTrans);
static void TransformColQuad(sColQuad *pColQuadTrans, sColQuad *pColQuad, sMat33 *pMat, sVec3 *pvTrans);
static void BuildAABBColListFromCell(sColAABB *pBox, sColCellHdr *pColCellHdr);
static void CollideAABB(sColSimpleDynamics *pColAABB, BOOL bCheckFall);
static void DrawGridSquare(sVec3 *pVec, f32 size, sRdrRGBA *pColour);
static void DrawGridCross(u32 gridX, u32 gridZ, sColCellHdr *pColCellHdr, sRdrRGBA *pColour);
static BOOL ColQuadInGridSquareHit(sColGridInfo *pGridSquare, sColRay *pColRay, f32 rayLength);
static BOOL ColTriInGridSquareHit(sColGridInfo *pGridSquare, sColRay *pColRay, f32 rayLength);
static BOOL ColClosestQuadInGridSquareHit(sColGridInfo *pGridSquare, sColRay *pColRay, f32 *pRayLength,
        sColQuadInfo **ppColQuadInfo);
static BOOL ColClosestTriInGridSquareHit(sColGridInfo *pGridSquare, sColRay *pColRay, f32 *pRayLength,
        sColTriInfo **ppColTriInfo);

static sColCollisionData gColData;
u32 gNumColTris;
sColTri gColTriList[8];
sColMaterial gDefaultColMtl;

/*
================
Col_Construct

Makes the collision data of a loaded level usable: its offsets become addresses, and so do the numbers of materials and waypoints.
A surface without a material gets the default one, stone
================
*/
void Col_Construct(u32 *pColData)
{
    u32 cellNum;
    sColCellHdr *pColCellHdr;
    u32 dropEdgeNum;
    sColDropEdge *pColDropEdge;
    u32 peerEdgeNum;
    sColPeerEdge *pColPeerEdge;
    u32 triNum;
    sColTriInfo *pColTriInfo;
    u32 quadNum;
    sColQuadInfo *pColQuadInfo;
    sColHdr *pColHdr; // our name

    gDefaultColMtl.type = COL_MTL_TYPE_STONE;
    gDefaultColMtl.surface = COL_MTL_SURFACE_NORMAL;
    gDefaultColMtl.staticFriction = 1.0f;
    gDefaultColMtl.slidingFriction = 1.0f;

    pColHdr = (sColHdr *) pColData;
    pColHdr->pColCellHdr = (sColCellHdr *) ((u32) pColData + (u32) pColHdr->pColCellHdr);
    pColHdr->pColMaterial = (sColMaterial *) ((u32) pColData + (u32) pColHdr->pColMaterial);

    pColCellHdr = pColHdr->pColCellHdr;
    for (cellNum = 0; cellNum < pColHdr->numCells; cellNum++) {
        if (pColCellHdr->pColTriInfo) {
            pColCellHdr->pColTriInfo = (sColTriInfo *) ((u32) pColData + (u32) pColCellHdr->pColTriInfo);

            pColTriInfo = pColCellHdr->pColTriInfo;
            for (triNum = 0; triNum < pColCellHdr->numColTriInfos; triNum++) {
                if ((s32) pColTriInfo->pMaterial == -1) {
                    pColTriInfo->pMaterial = &gDefaultColMtl;
                } else {
                    pColTriInfo->pMaterial = &pColHdr->pColMaterial[(u32) pColTriInfo->pMaterial];
                }
                pColTriInfo++;
            }
        }

        if (pColCellHdr->pColQuadInfo) {
            pColCellHdr->pColQuadInfo = (sColQuadInfo *) ((u32) pColData + (u32) pColCellHdr->pColQuadInfo);

            pColQuadInfo = pColCellHdr->pColQuadInfo;
            for (quadNum = 0; quadNum < pColCellHdr->numColQuadInfos; quadNum++) {
                if ((s32) pColQuadInfo->pMaterial == -1) {
                    pColQuadInfo->pMaterial = &gDefaultColMtl;
                } else {
                    pColQuadInfo->pMaterial = &pColHdr->pColMaterial[(u32) pColQuadInfo->pMaterial];
                }
                pColQuadInfo++;
            }
        }

        if (pColCellHdr->pColDropEdge) {
            pColCellHdr->pColDropEdge = (sColDropEdge *) ((u32) pColData + (u32) pColCellHdr->pColDropEdge);

            pColDropEdge = pColCellHdr->pColDropEdge;
            for (dropEdgeNum = 0; dropEdgeNum < pColCellHdr->numColDropEdges; dropEdgeNum++) {
                if (pColDropEdge->pNeighbour1) {
                    pColDropEdge->pNeighbour1 = (sColDropEdge *) ((u32) pColData + (u32) pColDropEdge->pNeighbour1);
                }
                if (pColDropEdge->pNeighbour2) {
                    pColDropEdge->pNeighbour2 = (sColDropEdge *) ((u32) pColData + (u32) pColDropEdge->pNeighbour2);
                }
                pColDropEdge++;
            }
        }

        if (pColCellHdr->pColPeerEdge) {
            pColCellHdr->pColPeerEdge = (sColPeerEdge *) ((u32) pColData + (u32) pColCellHdr->pColPeerEdge);

            pColPeerEdge = pColCellHdr->pColPeerEdge;
            for (peerEdgeNum = 0; peerEdgeNum < pColCellHdr->numColPeerEdges; peerEdgeNum++) {
                pColPeerEdge->pV1 = (sVec3 *) ((u32) pColData + (u32) pColPeerEdge->pV1);
                pColPeerEdge->pV2 = (sVec3 *) ((u32) pColData + (u32) pColPeerEdge->pV2);
                pColPeerEdge->pPlaneNormal = (sVec3 *) ((u32) pColData + (u32) pColPeerEdge->pPlaneNormal);
                pColPeerEdge++;
            }
        }

        if (pColCellHdr->pGrid) {
            u32 gridSquare;
            sColGridInfo *pGrid;

            pColCellHdr->pGrid = (sColGridInfo *) ((u32) pColData + (u32) pColCellHdr->pGrid);

            pGrid = pColCellHdr->pGrid;
            for (gridSquare = 0; gridSquare < pColCellHdr->gridXDiv * pColCellHdr->gridZDiv; gridSquare++) {
                if (pGrid->numTriRefs) {
                    sColTriInfo **ppTri;
                    u32 triRef;

                    pGrid->ppTriRefList = (sColTriInfo **) ((u32) pColData + (u32) pGrid->ppTriRefList);

                    ppTri = pGrid->ppTriRefList;
                    for (triRef = 0; triRef < pGrid->numTriRefs; triRef++) {
                        *ppTri = (sColTriInfo *) ((u32) pColData + (u32) *ppTri);
                        ppTri++;
                    }
                }

                if (pGrid->numQuadRefs) {
                    sColQuadInfo **ppQuad;
                    u32 quadRef;

                    pGrid->ppQuadRefList = (sColQuadInfo **) ((u32) pColData + (u32) pGrid->ppQuadRefList);

                    ppQuad = pGrid->ppQuadRefList;
                    for (quadRef = 0; quadRef < pGrid->numQuadRefs; quadRef++) {
                        *ppQuad = (sColQuadInfo *) ((u32) pColData + (u32) *ppQuad);
                        ppQuad++;
                    }
                }

                if (pGrid->numDropEdgeRefs) {
                    sColDropEdge **ppDropEdge;
                    u32 dropEdgeRef;

                    pGrid->ppDropEdgeRefList = (sColDropEdge **) ((u32) pColData + (u32) pGrid->ppDropEdgeRefList);

                    ppDropEdge = pGrid->ppDropEdgeRefList;
                    for (dropEdgeRef = 0; dropEdgeRef < pGrid->numDropEdgeRefs; dropEdgeRef++) {
                        *ppDropEdge = (sColDropEdge *) ((u32) pColData + (u32) *ppDropEdge);
                        ppDropEdge++;
                    }
                }

                if (pGrid->numPeerEdgeRefs) {
                    sColPeerEdge **ppPeerEdge;
                    u32 peerEdgeRef;

                    pGrid->ppPeerEdgeRefList = (sColPeerEdge **) ((u32) pColData + (u32) pGrid->ppPeerEdgeRefList);

                    ppPeerEdge = pGrid->ppPeerEdgeRefList;
                    for (peerEdgeRef = 0; peerEdgeRef < pGrid->numPeerEdgeRefs; peerEdgeRef++) {
                        *ppPeerEdge = (sColPeerEdge *) ((u32) pColData + (u32) *ppPeerEdge);
                        ppPeerEdge++;
                    }
                }

                if (pGrid->numWaypointRefs) {
                    sWaypoint **ppWaypoint;
                    u32 waypointRef;

                    pGrid->ppWaypointRefList = (sWaypoint **) ((u32) pColData + (u32) pGrid->ppWaypointRefList);

                    ppWaypoint = pGrid->ppWaypointRefList;
                    for (waypointRef = 0; waypointRef < pGrid->numWaypointRefs; waypointRef++) {
                        *ppWaypoint = SearchSpace_GetWaypoint((u32) *ppWaypoint);
                        ppWaypoint++;
                    }
                }

                pGrid++;
            }
        }

        pColCellHdr++;
    }
}

/*
================
Col_DynobConstruct

The same for the moving objects of a level. The offsets of each one count from the start of its own data
================
*/
void Col_DynobConstruct(u32 *pColData)
{
    u32 lp1;
    u32 lp2;
    u32 lp3;
    u32 nDynobs;
    sColDynobInfo **ppDynobInfo;
    sColDynobMeshInfo *pDynobMesh;
    sColDropEdge *pColDropEdge;
    sColTriInfo *pColTriInfo;
    sColQuadInfo *pColQuadInfo;

    nDynobs = pColData[0];
    ppDynobInfo = (sColDynobInfo **) &pColData[2];

    for (lp1 = 0; lp1 < nDynobs; lp1++) {
        ppDynobInfo[lp1] = (sColDynobInfo *) ((u32) ppDynobInfo[lp1] + (u32) pColData);
        ppDynobInfo[lp1]->pColMesh = (sColDynobMeshInfo *) ((u32) ppDynobInfo[lp1]->pColMesh + (u32) ppDynobInfo[lp1]);
        ppDynobInfo[lp1]->pColMaterial = (sColMaterial *) ((u32) ppDynobInfo[lp1]->pColMaterial + (u32) ppDynobInfo[lp1]);
        if (ppDynobInfo[lp1]->pColDropEdge) {
            ppDynobInfo[lp1]->pColDropEdge = (sColDropEdge *) ((u32) ppDynobInfo[lp1]->pColDropEdge + (u32) ppDynobInfo[lp1]);
        }

        pColDropEdge = ppDynobInfo[lp1]->pColDropEdge;
        for (lp2 = 0; lp2 < ppDynobInfo[lp1]->numColDropEdges; lp2++) {
            if (pColDropEdge->pNeighbour1) {
                pColDropEdge->pNeighbour1 = (sColDropEdge *) ((u32) ppDynobInfo[lp1] + (u32) pColDropEdge->pNeighbour1);
            }
            if (pColDropEdge->pNeighbour2) {
                pColDropEdge->pNeighbour2 = (sColDropEdge *) ((u32) ppDynobInfo[lp1] + (u32) pColDropEdge->pNeighbour2);
            }
            pColDropEdge++;
        }

        pDynobMesh = ppDynobInfo[lp1]->pColMesh;
        for (lp2 = 0; lp2 < ppDynobInfo[lp1]->numMeshes; lp2++) {
            if (pDynobMesh->pColTriInfo) {
                pDynobMesh->pColTriInfo = (sColTriInfo *) ((u32) pDynobMesh->pColTriInfo + (u32) ppDynobInfo[lp1]);
            }
            if (pDynobMesh->pColQuadInfo) {
                pDynobMesh->pColQuadInfo = (sColQuadInfo *) ((u32) pDynobMesh->pColQuadInfo + (u32) ppDynobInfo[lp1]);
            }

            pColTriInfo = pDynobMesh->pColTriInfo;
            for (lp3 = 0; lp3 < pDynobMesh->numColTriInfos; lp3++) {
                pColTriInfo->pMaterial = &ppDynobInfo[lp1]->pColMaterial[(u32) pColTriInfo->pMaterial];
                pColTriInfo++;
            }

            pColQuadInfo = pDynobMesh->pColQuadInfo;
            for (lp3 = 0; lp3 < pDynobMesh->numColQuadInfos; lp3++) {
                pColQuadInfo->pMaterial = &ppDynobInfo[lp1]->pColMaterial[(u32) pColQuadInfo->pMaterial];
                pColQuadInfo++;
            }

            pDynobMesh++;
        }
    }
}

/*
================
Col_GetCellHdr

The collision data of a cell by its number, NULL if there is none
================
*/
sColCellHdr *Col_GetCellHdr(u32 *pColData, u32 index)
{
    sColHdr *pColHdr; // our name

    if (!pColData) {
        return NULL;
    }

    pColHdr = (sColHdr *) pColData;

    // BUG: the number behind the last cell's gets through
    if (index > pColHdr->numCells) {
        return NULL;
    }

    return &pColHdr->pColCellHdr[index];
}

/*
================
Col_UpdateCollisionAABB

Moves a character's box by its velocity as far as the level lets it. First collects the triangles and quads near its new place from
all cells, then tests against them. The flags and the surfaces that it touches are in pColAABB afterwards
================
*/
void Col_UpdateCollisionAABB(sColSimpleDynamics *pColAABB, BOOL bCheckFall)
{
    u32 cellNum;

    pColAABB->bBlocked = FALSE;
    pColAABB->bFalling = FALSE;
    pColAABB->bSliding = FALSE;
    pColAABB->pColTriInfoFore = NULL;
    pColAABB->pColQuadInfoFore = NULL;
    pColAABB->pColTriInfoDown = NULL;
    pColAABB->pColQuadInfoDown = NULL;

    gColData.ppColTriInfoNext = gColData.ppColTriInfoList;
    gColData.ppColQuadInfoNext = gColData.ppColQuadInfoList;

    Vec3_Add(&gColData.box.pos, &pColAABB->vLastPos, &pColAABB->vVelocity);
    Vec3_AddEq(&gColData.box.pos, &pColAABB->vColOffset);
    Vec3_Copy(&gColData.box.h, &pColAABB->vColVol);

    for (cellNum = 0; cellNum < gpWorld->pCellData[0]; cellNum++) {
        sCell *pCell = (sCell *) ((u32) gpWorld->pCellData + gpWorld->pCellData[cellNum + 1]);

        BuildAABBColListFromCell(&gColData.box, pCell->pColCellHdr);
    }

    CollideAABB(pColAABB, bCheckFall);
}

/*
================
Col_DynobAttachmentStart

Lets a character's box ride on a moving object from now on, with the object's present place as the start. NULL ends the ride
================
*/
void Col_DynobAttachmentStart(sColSimpleDynamics *pColAABB, sObjGame *pDynob)
{
    if (!pDynob) {
        pColAABB->pAttachment = NULL;
    } else {
        sObjObject *pObject = ((sObjInteractive *) pDynob->pInfo)->pInfo;

        if (pColAABB->pAttachment != pDynob) {
            Vec3_Copy(&pColAABB->vLastAttachmentPos, &pObject->dynobOutput.pos);
            Mat33_Copy(&pColAABB->matLastAttachmentRot, &pObject->dynobOutput.mat);
            pColAABB->pAttachment = pDynob;
        }
    }
}

/*
================
Col_DynobAttachmentUpdate

Takes a character along with the moving object that it stands on: moves and turns it as far as the object has moved and turned since the
last call
================
*/
void Col_DynobAttachmentUpdate(sColSimpleDynamics *pColAABB)
{
    if (pColAABB->pAttachment) {
        sVec3 vOffset;
        sMat33 matRot;
        sMat33 matTmp;
        sObjObject *pObjectPar = ((sObjInteractive *) pColAABB->pAttachment->pInfo)->pInfo;

        Vec3_Sub(&vOffset, &pColAABB->pObj->pos, &pColAABB->vLastAttachmentPos);
        Vec3_Copy(&pColAABB->vLastAttachmentPos, &pObjectPar->dynobOutput.pos);

        Mat33_MulTranspRight(&matRot, &pObjectPar->dynobOutput.mat, &pColAABB->matLastAttachmentRot);
        Mat33_Copy(&pColAABB->matLastAttachmentRot, &pObjectPar->dynobOutput.mat);

        Mat33_Mul(&matTmp, &pColAABB->pObj->mat, &matRot);
        Mat33_Copy(&pColAABB->pObj->mat, &matTmp);
        Qtn_FromMat(&pColAABB->pObj->qtn, &pColAABB->pObj->mat);

        Vec3_MulMat(&pColAABB->pObj->pos, &vOffset, &matRot);
        Vec3_AddEq(&pColAABB->pObj->pos, &pObjectPar->dynobOutput.pos);
    }
}

/*
================
Col_LineOfSightBlocked

Whether something of the level stands between two points. The moving objects don't count. pCell isn't used: all cells are searched
================
*/
BOOL Col_LineOfSightBlocked(sCell *pCell, sVec3 *pPoint0, sVec3 *pPoint1)
{
    u32 cellNum;
    sColRay colRay;
    f32 rayLength; // our name

    Vec3_Copy(&colRay.o, pPoint0);
    Vec3_Sub(&colRay.n, pPoint1, pPoint0);
    rayLength = Vec3_Norm(&colRay.n);

    for (cellNum = 0; cellNum < gpWorld->pCellData[0]; cellNum++) {
        sCell *pSearchCell = (sCell *) ((u32) gpWorld->pCellData + gpWorld->pCellData[cellNum + 1]);
        sColCellHdr *pColCellHdr;
        sGridColResult gridColResult;
        u32 spanNum;
        sColSpan *pSpan;

        if (!pSearchCell) {
            printf("ERROR in Col_LineOfSightBlocked - Null cell.\n");
            continue;
        }

        pColCellHdr = pSearchCell->pColCellHdr;
        if (!pColCellHdr->pGrid) {
            continue;
        }
        if (!Col_LineCellGrid2DIntersect(pPoint0, pPoint1, pColCellHdr, &gridColResult)) {
            continue;
        }

        // the squares under the line, row by row
        for (spanNum = 0, pSpan = gridColResult.pSpan; spanNum < gridColResult.gridH; spanNum++, pSpan++) {
            u32 squareNum;
            sColGridInfo *pGridSquare;
            u32 gridOffset;

            gridOffset = (gridColResult.y + spanNum) * pColCellHdr->gridXDiv + gridColResult.x + pSpan->start;
            pGridSquare = &pColCellHdr->pGrid[gridOffset];
            for (squareNum = pSpan->start; squareNum <= pSpan->stop; squareNum++, pGridSquare++) {
                if (ColQuadInGridSquareHit(pGridSquare, &colRay, rayLength)) {
                    return TRUE;
                }
                if (ColTriInGridSquareHit(pGridSquare, &colRay, rayLength)) {
                    return TRUE;
                }
            }
        }
    }

    return FALSE;
}

/*
================
Col_FindFirstObstruction

The first thing of the level that a line from pPoint0 to pPoint1 meets. If there is one, TRUE comes back, *pfDist becomes the distance
to it, and *ppColTriInfo or *ppColQuadInfo gets it, the other one NULL. Each of the three may be NULL
================
*/
BOOL Col_FindFirstObstruction(sCell *pCell, sVec3 *pPoint0, sVec3 *pPoint1, sColTriInfo **ppColTriInfo,
        sColQuadInfo **ppColQuadInfo, f32 *pfDist)
{
    u32 cellNum;
    sColRay colRay;
    f32 rayLength;
    BOOL bCollision = FALSE;

    Vec3_Copy(&colRay.o, pPoint0);
    Vec3_Sub(&colRay.n, pPoint1, pPoint0);
    rayLength = Vec3_Norm(&colRay.n);

    for (cellNum = 0; cellNum < gpWorld->pCellData[0]; cellNum++) {
        sCell *pSearchCell = (sCell *) ((u32) gpWorld->pCellData + gpWorld->pCellData[cellNum + 1]);
        sColCellHdr *pColCellHdr;
        sGridColResult gridColResult;
        u32 spanNum;
        sColSpan *pSpan;

        if (!pSearchCell) {
            printf("ERROR in Col_LineOfSightBlocked - Null cell.\n");
            continue;
        }

        pColCellHdr = pSearchCell->pColCellHdr;
        if (!pColCellHdr->pGrid) {
            continue;
        }
        if (!Col_LineCellGrid2DIntersect(pPoint0, pPoint1, pColCellHdr, &gridColResult)) {
            continue;
        }

        for (spanNum = 0, pSpan = gridColResult.pSpan; spanNum < gridColResult.gridH; spanNum++, pSpan++) {
            u32 squareNum;
            sColGridInfo *pGridSquare;
            u32 gridOffset;

            gridOffset = (gridColResult.y + spanNum) * pColCellHdr->gridXDiv + gridColResult.x + pSpan->start;
            pGridSquare = &pColCellHdr->pGrid[gridOffset];
            for (squareNum = pSpan->start; squareNum <= pSpan->stop; squareNum++, pGridSquare++) {
                // each hit makes rayLength shorter, so that a later one is always nearer
                if (ColClosestQuadInGridSquareHit(pGridSquare, &colRay, &rayLength, ppColQuadInfo)) {
                    bCollision = TRUE;
                    if (ppColTriInfo) {
                        *ppColTriInfo = NULL;
                    }
                    if (pfDist) {
                        *pfDist = rayLength;
                    }
                }
                if (ColClosestTriInGridSquareHit(pGridSquare, &colRay, &rayLength, ppColTriInfo)) {
                    bCollision = TRUE;
                    if (ppColQuadInfo) {
                        *ppColQuadInfo = NULL;
                    }
                    if (pfDist) {
                        *pfDist = rayLength;
                    }
                }
            }
        }
    }

    return bCollision;
}

/*
================
Col_LineOfSightMultiBlocked

Several sight lines at once, up to eight, that lie close together: the squares to search are those under the first one. TRUE if all of
them are blocked. *pBlockedFlags has a bit for each blocked line; pBlockedFlags may be NULL
================
*/
BOOL Col_LineOfSightMultiBlocked(sCell *pCell, sVec3 *pPoint0List, sVec3 *pPoint1List, u32 numRays, u32 *pBlockedFlags)
{
    u32 cellNum;
    u32 rayNum;
    u32 blockedFlags = 0;
    u32 blockedCount = 0;
    sColRay colRay[8];
    f32 rayLength[8];
    sVec3 *pPoint0;
    sVec3 *pPoint1;

    pPoint0 = pPoint0List;
    pPoint1 = pPoint1List;
    for (rayNum = 0; rayNum < numRays; rayNum++) {
        Vec3_Copy(&colRay[rayNum].o, pPoint0);
        Vec3_Sub(&colRay[rayNum].n, pPoint1, pPoint0);
        rayLength[rayNum] = Vec3_Norm(&colRay[rayNum].n);
        pPoint0++;
        pPoint1++;
    }

    for (cellNum = 0; cellNum < gpWorld->pCellData[0]; cellNum++) {
        sCell *pSearchCell = (sCell *) ((u32) gpWorld->pCellData + gpWorld->pCellData[cellNum + 1]);
        sColCellHdr *pColCellHdr;
        sGridColResult gridColResult;
        sColRay *pColRay;
        u32 spanNum;
        sColSpan *pSpan;

        // BUG: this should be pSearchCell. Without a cell from the caller nothing is searched
        if (!pCell) {
            printf("ERROR in Col_LineOfSightMultiBlocked - Null cell.\n");
            continue;
        }

        pColCellHdr = pSearchCell->pColCellHdr;
        if (!pColCellHdr->pGrid) {
            continue;
        }
        if (!Col_LineCellGrid2DIntersect(pPoint0List, pPoint1List, pColCellHdr, &gridColResult)) {
            continue;
        }

        pColRay = colRay;
        for (rayNum = 0; rayNum < numRays; rayNum++, pColRay++) {
            if (blockedFlags & (1 << rayNum)) {
                continue;
            }

            for (spanNum = 0, pSpan = gridColResult.pSpan; spanNum < gridColResult.gridH; spanNum++, pSpan++) {
                u32 squareNum;
                sColGridInfo *pGridSquare;
                u32 gridOffset;

                gridOffset = (gridColResult.y + spanNum) * pColCellHdr->gridXDiv + gridColResult.x + pSpan->start;
                pGridSquare = &pColCellHdr->pGrid[gridOffset];
                for (squareNum = pSpan->start; squareNum <= pSpan->stop; squareNum++, pGridSquare++) {
                    if (ColQuadInGridSquareHit(pGridSquare, pColRay, rayLength[rayNum])) {
                        blockedCount++;
                        blockedFlags |= 1 << rayNum;
                        if (blockedCount == numRays) {
                            if (pBlockedFlags) {
                                *pBlockedFlags = blockedFlags;
                            }
                            return TRUE;
                        }
                        goto nextRay;
                    }
                    if (ColTriInGridSquareHit(pGridSquare, pColRay, rayLength[rayNum])) {
                        blockedCount++;
                        blockedFlags |= 1 << rayNum;
                        if (blockedCount == numRays) {
                            if (pBlockedFlags) {
                                *pBlockedFlags = blockedFlags;
                            }
                            return TRUE;
                        }
                        goto nextRay;
                    }
                }
            }
nextRay:
            ;
        }
    }

    if (pBlockedFlags) {
        *pBlockedFlags = blockedFlags;
    }
    return FALSE;
}

/*
================
Col_TestDropEdgePlayer

Whether the way that the player faces leads to an edge to climb up or down on: at most 20 units below the player or 350 above, turned the
right way, and with room for the player beyond it. *pfHeight becomes the edge's height above the player, *pfEdgeDist the distance to it
================
*/
BOOL Col_TestDropEdgePlayer(sColRay *pRay, sColDropEdge *pDropEdge, f32 *pfHeight, f32 *pfEdgeDist)
{
    sColRay rayMond;
    f32 fTimeT;
    sVec2 vDir = { pRay->n.x, pRay->n.z };

    *pfHeight = pDropEdge->vCentre.y - pRay->o.y;

    if (*pfHeight > -20.0f && *pfHeight < 350.0f) {
        if (*pfHeight < 5.0f) {
            if (Vec2_Dot(&vDir, &pDropEdge->vN) < 0.0f) {
                return FALSE;
            }
        } else {
            if (Vec2_Dot(&vDir, &pDropEdge->vN) > 0.0f) {
                return FALSE;
            }
        }

        Vec3_Copy(&rayMond.o, &pDropEdge->v1);
        Vec3_Copy(&rayMond.n, &pDropEdge->vDirection);

        if (Col_RayIntersect(pRay, &rayMond, pfEdgeDist, &fTimeT)
                && *pfEdgeDist >= 0.0f && fTimeT >= 0.0f && fTimeT < pDropEdge->fLength) {
            sColAABB box;
            sVec3 vPos;

            if (*pfHeight < 5.0f) {
                // BUG: *pfEdgeDist is the way to the edge. The way along it, which is meant here, is fTimeT
                Vec3_ScaleCopy(&vPos, &pDropEdge->vDirection, *pfEdgeDist);
                Vec3_AddEq(&vPos, &pDropEdge->v1);

                Vec3_Set(&box.pos, pDropEdge->vN.x * 30.0f, 0.0f, pDropEdge->vN.y * 30.0f);
                Vec3_AddEq(&box.pos, &vPos);
                box.pos.y -= 5.0f;
                Vec3_Set(&box.h, 29.0f, 15.0f, 29.0f);

                if (Col_TestAABBWorldCollision(&box.pos, &box.h, NULL)) {
                    return FALSE;
                }
            } else if (pDropEdge->eType != DROPEDGE_LEDGE) {
                f32 fTestHeight;

                if (pDropEdge->eType == DROPEDGE_FENCE) {
                    fTestHeight = 45.0f;
                } else {
                    fTestHeight = 90.0f;
                }

                // BUG: the same
                Vec3_ScaleCopy(&vPos, &pDropEdge->vDirection, *pfEdgeDist);
                Vec3_AddEq(&vPos, &pDropEdge->v1);

                Vec3_Set(&box.pos, pDropEdge->vN.x * -15.0f, 0.0f, pDropEdge->vN.y * -15.0f);
                Vec3_AddEq(&box.pos, &vPos);
                box.pos.y += fTestHeight;
                Vec3_Set(&box.h, 24.0f, fTestHeight - 1.0f, 24.0f);

                if (Col_TestAABBWorldCollision(&box.pos, &box.h, NULL)) {
                    return FALSE;
                }
            }

            return TRUE;
        }
    }

    return FALSE;
}

/*
================
Col_TestDropEdge

Whether a ray leads to an edge at about its own height, up to 20 units above or below. *pfHeight becomes the edge's height above the
ray's start, *pfEdgeDist the distance to it
================
*/
BOOL Col_TestDropEdge(sColRay *pRay, sColDropEdge *pDropEdge, f32 *pfHeight, f32 *pfEdgeDist)
{
    sColRay rayMond;
    f32 fTimeT;

    *pfHeight = pDropEdge->vCentre.y - pRay->o.y;

    if (*pfHeight > -20.0f && *pfHeight < 20.0f) {
        Vec3_Copy(&rayMond.o, &pDropEdge->v1);
        Vec3_Copy(&rayMond.n, &pDropEdge->vDirection);

        if (Col_RayIntersect(pRay, &rayMond, pfEdgeDist, &fTimeT)
                && *pfEdgeDist >= 0.0f && fTimeT >= 0.0f && fTimeT < pDropEdge->fLength) {
            return TRUE;
        }
    }

    return FALSE;
}

/*
================
Col_FindFirstDropEdgeInPath

The nearest edge of a cell or of a moving object that lies in the direction pvDir from pvOrigin, less than fLen away and at about the same
height; NULL if there is none. *pfHeight and *pfEdgeDist get its height above pvOrigin and the distance; both may be NULL
================
*/
sColDropEdge *Col_FindFirstDropEdgeInPath(sCell *pCell, sVec3 *pvOrigin, sVec3 *pvDir, f32 fLen, f32 *pfHeight,
        f32 *pfEdgeDist)
{
    s32 nOb;
    u32 i;
    sColRay ray;
    sColDropEdge *pDropEdge;
    sColDropEdge *pBestDropEdge = NULL;
    f32 fHeight;
    f32 fBestDist = fLen;
    f32 fDist;
    sColCellHdr *pColCellHdr;
    sVec2 vDir; // nothing reads it
    sColDropEdge dropEdgeTrans;
    sObjGame *pObj;
    sObjObject *pObjObject;

    if (!pCell) {
        printf("ERROR in Col_FindFirstDropEdgeInPath - Null cell.\n");
        return NULL;
    }

    pColCellHdr = pCell->pColCellHdr;

    if (!pColCellHdr->numColDropEdges) {
        return NULL;
    }

    Vec3_Copy(&ray.o, pvOrigin);
    Vec3_Copy(&ray.n, pvDir);

    vDir.x = pvDir->x;
    vDir.y = pvDir->z;

    for (i = 0, pDropEdge = pColCellHdr->pColDropEdge; i < pColCellHdr->numColDropEdges; i++, pDropEdge++) {
        if (Col_TestDropEdge(&ray, pDropEdge, &fHeight, &fDist)) {
            if (fDist < fBestDist) {
                if (pfHeight) {
                    *pfHeight = fHeight;
                }

                fBestDist = fDist;
                pBestDropEdge = pDropEdge;
            }
        }
    }

    for (nOb = 0; nOb < ObjActive_GetNumActiveObj(); nOb++) {
        pObj = ObjActive_GetGameObj(nOb);

        if (Obj_IsObject(pObj)) {
            pObjObject = ((sObjInteractive *) pObj->pInfo)->pInfo;

            if (pObjObject->properties & OBJECT_IS_OFF) {
                continue;
            }

            if (!pObjObject->pColInfo) {
                continue;
            }

            if (!pObjObject->pColInfo->numColDropEdges) {
                continue;
            }

            pDropEdge = pObjObject->pColInfo->pColDropEdge;
            for (i = 0; i < pObjObject->pColInfo->numColDropEdges; i++, pDropEdge++) {
                Col_TransformDropEdge(&dropEdgeTrans, pDropEdge, &pObjObject->dynobOutput.mat,
                        &pObjObject->dynobOutput.pos);

                if (Col_TestDropEdge(&ray, &dropEdgeTrans, &fHeight, &fDist)) {
                    if (fDist < fBestDist) {
                        if (pfHeight) {
                            *pfHeight = fHeight;
                        }

                        fBestDist = fDist;
                        pBestDropEdge = pDropEdge;
                    }
                }
            }
        }
    }

    if (pfEdgeDist) {
        *pfEdgeDist = fBestDist;
    }

    return pBestDropEdge;
}

/*
================
Col_FindPlayerDropEdge

Looks for the nearest edge of a cell or of a moving object that the player can climb up or down on, in the direction pvDir and less than
fLen away. It goes into the player's data, with its place in the world for a moving object, and bit 0x40 of nState says that there is one
================
*/
void Col_FindPlayerDropEdge(sObjGame *pObj, sCell *pCell, sVec3 *pvDir, f32 fLen)
{
    s32 nOb;
    u32 i;
    sColRay ray;
    sColDropEdge *pDropEdge;
    sColDropEdge *pBestDropEdge = NULL;
    f32 fHeight;
    f32 fBestDist = fLen;
    f32 fDist;
    sColCellHdr *pColCellHdr;
    sVec2 vDir; // nothing reads it
    sColDropEdge dropEdgeTrans;
    sColDropEdge dropEdgeTransBest;
    sObjGame *pObjOb;
    sObjObject *pObjObject;
    sObjCharacterPlayer *pPlayer = ((sObjCharacter *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pInfo;
    BOOL bDynamicDropEdge = FALSE;

    pPlayer->nState &= ~PLAYER_STATE_DROP_EDGE;

    if (!pCell) {
        printf("ERROR in Col_FindFirstDropEdgeInPath - Null cell.\n");
        return;
    }

    pColCellHdr = pCell->pColCellHdr;

    if (!pColCellHdr->numColDropEdges) {
        return;
    }

    Vec3_ScaleCopy(&ray.o, pvDir, -15.0f);
    Vec3_AddEq(&ray.o, &pObj->pos);
    Vec3_Copy(&ray.n, pvDir);

    vDir.x = pvDir->x;
    vDir.y = pvDir->z;

    for (i = 0, pDropEdge = pColCellHdr->pColDropEdge; i < pColCellHdr->numColDropEdges; i++, pDropEdge++) {
        if (Col_TestDropEdgePlayer(&ray, pDropEdge, &fHeight, &fDist)) {
            if (fDist < fBestDist) {
                pPlayer->fClimbHeight = fHeight;

                fBestDist = fDist;
                pBestDropEdge = pDropEdge;
            }
        }
    }

    for (nOb = 0; nOb < ObjActive_GetNumActiveObj(); nOb++) {
        pObjOb = ObjActive_GetGameObj(nOb);

        if (Obj_IsObject(pObjOb)) {
            pObjObject = ((sObjInteractive *) pObjOb->pInfo)->pInfo;

            if (pObjObject->properties & OBJECT_IS_OFF) {
                continue;
            }

            if (!pObjObject->pColInfo) {
                continue;
            }

            if (!pObjObject->pColInfo->numColDropEdges) {
                continue;
            }

            pDropEdge = pObjObject->pColInfo->pColDropEdge;
            for (i = 0; i < pObjObject->pColInfo->numColDropEdges; i++, pDropEdge++) {
                Col_TransformDropEdge(&dropEdgeTrans, pDropEdge, &pObjObject->dynobOutput.mat,
                        &pObjObject->dynobOutput.pos);

                if (Col_TestDropEdgePlayer(&ray, &dropEdgeTrans, &fHeight, &fDist)) {
                    if (fDist < fBestDist) {
                        pPlayer->fClimbHeight = fHeight;

                        fBestDist = fDist;
                        memcpy(&dropEdgeTransBest, &dropEdgeTrans, sizeof(sColDropEdge));
                        pBestDropEdge = pDropEdge;

                        bDynamicDropEdge = TRUE;
                    }
                }
            }
        }
    }

    if (pBestDropEdge) {
        pPlayer->fDropEdgeDist = fBestDist;
        pPlayer->pDropEdge = pBestDropEdge;

        if (bDynamicDropEdge) {
            memcpy(&pPlayer->dropEdge, &dropEdgeTransBest, sizeof(sColDropEdge));
        } else {
            memcpy(&pPlayer->dropEdge, pBestDropEdge, sizeof(sColDropEdge));
        }
        pPlayer->nState |= PLAYER_STATE_DROP_EDGE;
    }
}

/*
================
Col_FindPeerEdge

The nearest edge of a wall that one can look round, less than fMaxDist away from pvOrigin and on its front side; NULL if there is none.
Heights don't count. *pfDist gets the distance; pfDist may be NULL. pCell isn't used: all cells are searched
================
*/
sColPeerEdge *Col_FindPeerEdge(sCell *pCell, sVec3 *pvOrigin, f32 fMaxDist, f32 *pfDist)
{
    u32 i;
    sColPeerEdge *pPeerEdge;
    sColPeerEdge *pBestPeerEdge = NULL;
    sVec3 vPos;
    f32 fBestDist = fMaxDist;
    sColCellHdr *pColCellHdr;
    u32 cellNum;
    f32 fDist; // our name

    for (cellNum = 0; cellNum < gpWorld->pCellData[0]; cellNum++) {
        sCell *pSearchCell = (sCell *) ((u32) gpWorld->pCellData + gpWorld->pCellData[cellNum + 1]);

        pColCellHdr = pSearchCell->pColCellHdr;

        if (!pColCellHdr->numColPeerEdges) {
            continue;
        }

        pPeerEdge = pColCellHdr->pColPeerEdge;
        for (i = 0; i < pColCellHdr->numColPeerEdges; i++) {
            Vec3_Sub(&vPos, &pPeerEdge->vCentre, pvOrigin); // nothing reads it

            if (Vec3_Dot(pvOrigin, pPeerEdge->pPlaneNormal) + pPeerEdge->planeDist > 0.0f) {
                if (Vec3_ClosestPointOnLineSeg(&vPos, pPeerEdge->pV2, pPeerEdge->pV1, pvOrigin)) {
                    fDist = Math_Sqrt(Math_Sqr(vPos.x - pvOrigin->x) + Math_Sqr(vPos.z - pvOrigin->z));
                    if (fDist < fBestDist) {
                        pBestPeerEdge = pPeerEdge;
                        fBestDist = fDist;
                    }
                }
            }

            pPeerEdge++;
        }
    }

    if (pfDist) {
        *pfDist = fBestDist;
    }

    return pBestPeerEdge;
}

/*
================
Col_FindDropEdgeBelow

An edge of a cell between 50 and 200 units below pvOrigin and less than 100 away from it across the ground, to drop down on; NULL if there
is none. *pvEdgePos gets the nearest point on it
================
*/
sColDropEdge *Col_FindDropEdgeBelow(sCell *pCell, sVec3 *pvOrigin, sVec3 *pvEdgePos)
{
    u32 i;
    sColDropEdge *pDropEdge;
    sColDropEdge *pBestDropEdge = NULL;
    f32 fHeight;
    f32 fBestHeight = -200.0f;
    sVec3 vPos;
    sColCellHdr *pColCellHdr;

    if (!pCell) {
        printf("ERROR in Col_FindDropEdgeBelow - Null cell.\n");
        return NULL;
    }

    pColCellHdr = pCell->pColCellHdr;

    // BUG: this should be numColDropEdges. A cell without an edge to look round has none to drop down on
    if (!pColCellHdr->numColPeerEdges) {
        return NULL;
    }

    for (i = 0, pDropEdge = pColCellHdr->pColDropEdge; i < pColCellHdr->numColDropEdges; i++) {
        if (Vec3_ClosestPointOnLineSeg(&vPos, &pDropEdge->v1, &pDropEdge->v2, pvOrigin)) {
            fHeight = vPos.y - pvOrigin->y;

            if (fHeight < -50.0f && fHeight > fBestHeight) {
                if (Math_Sqr(vPos.x - pvOrigin->x) + Math_Sqr(vPos.z - pvOrigin->z) < 10000.0f) {
                    // BUG: fBestHeight stays as it is, so the last edge that fits is taken and not the highest one
                    Vec3_Copy(pvEdgePos, &vPos);
                    pBestDropEdge = pDropEdge;
                }
            }
        }

        pDropEdge++;
    }

    return pBestDropEdge;
}

/*
================
Col_FindLandingDropEdge

The nearest edge of a cell to land on after a jump in the direction pvDir: between 100 and fLen away, from 200 units below pvOrigin to 300
above, and facing the one who jumps; NULL if there is none. *pfHeight and *pfEdgeDist get its height above pvOrigin and the distance;
both may be NULL
================
*/
sColDropEdge *Col_FindLandingDropEdge(sCell *pCell, sVec3 *pvOrigin, sVec3 *pvDir, f32 fLen, f32 *pfHeight,
        f32 *pfEdgeDist)
{
    u32 i;
    sColRay ray1;
    sColRay ray2;
    sColDropEdge *pDropEdge;
    sColDropEdge *pBestDropEdge = NULL;
    f32 fHeight;
    f32 fBestDist1 = fLen;
    f32 fTime1;
    f32 fTime2;
    sVec2 vDir2D;
    sColCellHdr *pColCellHdr;

    if (!pCell) {
        printf("ERROR in Col_FindLandingDropEdge - Null cell.\n");
        return NULL;
    }

    pColCellHdr = pCell->pColCellHdr;

    if (!pColCellHdr->numColDropEdges) {
        return NULL;
    }

    Vec2_Set(&vDir2D, pvDir->x, pvDir->z);
    Vec3_Copy(&ray1.o, pvOrigin);
    Vec3_Copy(&ray1.n, pvDir);

    for (i = 0, pDropEdge = pColCellHdr->pColDropEdge; i < pColCellHdr->numColDropEdges; i++, pDropEdge++) {
        fHeight = pDropEdge->vCentre.y - pvOrigin->y;

        if (fHeight > -200.0f && fHeight < 300.0f) {
            if (Vec2_Dot(&vDir2D, &pDropEdge->vN) < 0.0f) {
                Vec3_Copy(&ray2.o, &pDropEdge->v1);
                Vec3_Copy(&ray2.n, &pDropEdge->vDirection);

                if (Col_RayIntersect(&ray1, &ray2, &fTime1, &fTime2)
                        && fTime1 >= 100.0f && fTime2 >= 0.0f && fTime1 < fBestDist1 && fTime2 < pDropEdge->fLength) {
                    if (pfHeight) {
                        *pfHeight = fHeight;
                    }
                    if (pfEdgeDist) {
                        *pfEdgeDist = fTime1;
                    }

                    fBestDist1 = fTime1;
                    pBestDropEdge = pDropEdge;
                }
            }
        }
    }

    return pBestDropEdge;
}

/*
================
Col_TransformDropEdge

Turns and moves a drop edge from the space of its moving object into the world
================
*/
void Col_TransformDropEdge(sColDropEdge *pDropEdgeTrans, sColDropEdge *pDropEdge, sMat33 *pMat, sVec3 *pvTrans)
{
    Vec3_MulMat(&pDropEdgeTrans->v1, &pDropEdge->v1, pMat);
    Vec3_AddEq(&pDropEdgeTrans->v1, pvTrans);

    Vec3_MulMat(&pDropEdgeTrans->v2, &pDropEdge->v2, pMat);
    Vec3_AddEq(&pDropEdgeTrans->v2, pvTrans);

    Vec3_MulMat(&pDropEdgeTrans->vCentre, &pDropEdge->vCentre, pMat);
    Vec3_AddEq(&pDropEdgeTrans->vCentre, pvTrans);

    Vec3_MulMat(&pDropEdgeTrans->vDirection, &pDropEdge->vDirection, pMat);

    pDropEdgeTrans->vN.x = pDropEdgeTrans->vDirection.z;
    pDropEdgeTrans->vN.y = -pDropEdgeTrans->vDirection.x;

    pDropEdgeTrans->fLength = pDropEdge->fLength;
    pDropEdgeTrans->fD = pDropEdgeTrans->vN.x * pDropEdgeTrans->v1.x + pDropEdgeTrans->vN.y * pDropEdgeTrans->v1.z;
    pDropEdgeTrans->eType = pDropEdge->eType;
    pDropEdgeTrans->pNeighbour1 = pDropEdge->pNeighbour1;
    pDropEdgeTrans->pNeighbour2 = pDropEdge->pNeighbour2;
}

/*
================
Col_DrawAllColTrisAndQuads

For the developers: draws the edges of all triangles and quads that one can run into in a cell, stairs, ladders and poles in colours of
their own, and with showNormals a short line for each surface's normal
================
*/
void Col_DrawAllColTrisAndQuads(sCell *pCell, BOOL showNormals)
{
    u32 triNum;
    u32 quadNum;
    sVec3 newPos;
    sVec3 normal;
    sColCellHdr *pColCellHdr;
    sColTriInfo *pColTriInfo;
    sColQuadInfo *pColQuadInfo;

    if (!pCell) {
        printf("ERROR in Col_DrawAllColTrisAndQuads - Null cell.\n");
        return;
    }

    pColCellHdr = pCell->pColCellHdr;

    for (triNum = 0, pColTriInfo = pColCellHdr->pColTriInfo; triNum < pColCellHdr->numColTriInfos;
            triNum++, pColTriInfo++) {
        sColTri *pColTri = &pColTriInfo->colTri;
        sRdrRGBA colour = { 127, 0, 63, 255 };

        if (pColTriInfo->pMaterial) {
            switch (pColTriInfo->pMaterial->surface) {
            case COL_MTL_SURFACE_UNKNOWN:
            case COL_MTL_SURFACE_NORMAL:
                break;
            case COL_MTL_SURFACE_STAIRS:
                colour.r = 255;
                colour.b = 0;
                break;
            case COL_MTL_SURFACE_LADDER:
                colour.g = 255;
                colour.b = 0;
                break;
            case COL_MTL_SURFACE_POLE:
                colour.r = 255;
                colour.g = 255;
                colour.b = 0;
                break;
            default:
                break;
            }
        }

        Dbg_DrawLine(&pColTri->v[0], &pColTri->v[1], &colour);
        Dbg_DrawLine(&pColTri->v[1], &pColTri->v[2], &colour);
        Dbg_DrawLine(&pColTri->v[2], &pColTri->v[0], &colour);

        if (showNormals) {
            Vec3_Add(&newPos, &pColTri->v[0], &pColTri->v[1]);
            Vec3_AddEq(&newPos, &pColTri->v[2]);
            Vec3_Scale(&newPos, 1.0f / 3.0f);
            Vec3_ScaleCopy(&normal, &pColTri->n, 25.0f);
            Vec3_AddEq(&normal, &newPos);
            Dbg_DrawLine(&newPos, &normal, &colour);
        }
    }

    for (quadNum = 0, pColQuadInfo = pColCellHdr->pColQuadInfo; quadNum < pColCellHdr->numColQuadInfos;
            quadNum++, pColQuadInfo++) {
        sColQuad *pColQuad = &pColQuadInfo->colQuad;
        sRdrRGBA colour = { 63, 0, 127, 255 };

        if (pColQuadInfo->pMaterial) {
            switch (pColQuadInfo->pMaterial->surface) {
            case COL_MTL_SURFACE_UNKNOWN:
            case COL_MTL_SURFACE_NORMAL:
                break;
            case COL_MTL_SURFACE_STAIRS:
                colour.r = 255;
                colour.b = 0;
                break;
            case COL_MTL_SURFACE_LADDER:
                colour.g = 255;
                colour.b = 0;
                break;
            case COL_MTL_SURFACE_POLE:
                colour.r = 255;
                colour.g = 255;
                colour.b = 0;
                break;
            default:
                break;
            }
        }

        Dbg_DrawLine(&pColQuad->v[0], &pColQuad->v[1], &colour);
        Dbg_DrawLine(&pColQuad->v[1], &pColQuad->v[2], &colour);
        Dbg_DrawLine(&pColQuad->v[2], &pColQuad->v[3], &colour);
        Dbg_DrawLine(&pColQuad->v[3], &pColQuad->v[0], &colour);

        if (showNormals) {
            Vec3_Add(&newPos, &pColQuad->v[0], &pColQuad->v[1]);
            Vec3_AddEq(&newPos, &pColQuad->v[2]);
            Vec3_AddEq(&newPos, &pColQuad->v[3]);
            Vec3_Scale(&newPos, 0.25f);
            Vec3_ScaleCopy(&normal, &pColQuad->n, 25.0f);
            Vec3_AddEq(&normal, &newPos);
            Dbg_DrawLine(&newPos, &normal, &colour);
        }
    }
}

/*
================
Col_DrawAllDynamicColTrisAndQuads

The same for the moving objects, with their axes and the boxes around them
================
*/
void Col_DrawAllDynamicColTrisAndQuads(BOOL showNormals)
{
    s32 i;
    s32 nActiveObj = ObjActive_GetNumActiveObj();
    u32 k;
    sObjGame *pObj;
    sObjObject *pObjObject;
    sColDynobMeshInfo *pMeshCol;
    sColTriInfo *pColTriInfo;
    sColQuadInfo *pColQuadInfo;
    u32 triNum;
    u32 quadNum;
    sVec3 newPos;
    sVec3 normal;
    sColTri colTriTrans;
    sColQuad colQuadTrans;

    for (i = 0; i < nActiveObj; i++) {
        pObj = ObjActive_GetGameObj(i);
        if (!Obj_IsObject(pObj)) {
            continue;
        }

        pObjObject = ((sObjInteractive *) pObj->pInfo)->pInfo;
        if (pObjObject->properties & OBJECT_IS_OFF) {
            continue;
        }
        if (!pObjObject->pColInfo) {
            continue;
        }

        Dbg_DrawAlignedAxes(&pObjObject->dynobOutput.pos, &pObjObject->dynobOutput.mat, 100.0f);

        {
            sRdrRGBA aabbcolour = { 0, 255, 0, 255 };
            sVec3 tempAABBPos;
            sVec3 tempOffsetPos;

            Vec3_MulMat(&tempOffsetPos, &pObjObject->pColInfo->vColOffset, &pObjObject->dynobOutput.mat);
            Vec3_Add(&tempAABBPos, &pObjObject->dynobOutput.pos, &tempOffsetPos);
            Col_UpdateDynobCollisionVolume(&tempOffsetPos, &pObjObject->pColInfo->vColVol, &pObjObject->dynobOutput.mat);
            Dbg_DrawBoxCentred(&tempAABBPos, &gIdentity33, tempOffsetPos.z * 2.0f, tempOffsetPos.x * 2.0f,
                    tempOffsetPos.y * 2.0f, &aabbcolour);
        }

        for (k = 0; k < pObjObject->pColInfo->numMeshes; k++) {
            pMeshCol = &pObjObject->pColInfo->pColMesh[k];

            for (triNum = 0, pColTriInfo = pMeshCol->pColTriInfo; triNum < pMeshCol->numColTriInfos;
                    triNum++, pColTriInfo++) {
                sColTri *pColTri = &pColTriInfo->colTri;
                sRdrRGBA colour = { 255, 255, 255, 255 };

                if (pColTriInfo->pMaterial) {
                    switch (pColTriInfo->pMaterial->surface) {
                    case COL_MTL_SURFACE_UNKNOWN:
                    case COL_MTL_SURFACE_NORMAL:
                        break;
                    case COL_MTL_SURFACE_STAIRS:
                        colour.r = 255;
                        colour.b = 0;
                        break;
                    case COL_MTL_SURFACE_LADDER:
                        colour.g = 255;
                        colour.b = 0;
                        break;
                    case COL_MTL_SURFACE_POLE:
                        colour.r = 255;
                        colour.g = 255;
                        colour.b = 0;
                        break;
                    default:
                        break;
                    }
                }

                TransformColTri(&colTriTrans, pColTri, &pObjObject->dynobOutput.mat, &pObjObject->dynobOutput.pos);

                Dbg_DrawLine(&colTriTrans.v[0], &colTriTrans.v[1], &colour);
                Dbg_DrawLine(&colTriTrans.v[1], &colTriTrans.v[2], &colour);
                Dbg_DrawLine(&colTriTrans.v[2], &colTriTrans.v[0], &colour);

                if (showNormals) {
                    Vec3_Add(&newPos, &colTriTrans.v[0], &colTriTrans.v[1]);
                    Vec3_AddEq(&newPos, &colTriTrans.v[2]);
                    Vec3_Scale(&newPos, 1.0f / 3.0f);
                    Vec3_ScaleCopy(&normal, &colTriTrans.n, 25.0f);
                    Vec3_AddEq(&normal, &newPos);
                    Dbg_DrawLine(&newPos, &normal, &colour);
                }
            }

            for (quadNum = 0, pColQuadInfo = pMeshCol->pColQuadInfo; quadNum < pMeshCol->numColQuadInfos;
                    quadNum++, pColQuadInfo++) {
                sColQuad *pColQuad = &pColQuadInfo->colQuad;
                sRdrRGBA colour = { 255, 255, 255, 255 };

                if (pColQuadInfo->pMaterial) {
                    switch (pColQuadInfo->pMaterial->surface) {
                    case COL_MTL_SURFACE_UNKNOWN:
                    case COL_MTL_SURFACE_NORMAL:
                        break;
                    case COL_MTL_SURFACE_STAIRS:
                        colour.r = 255;
                        colour.b = 0;
                        break;
                    case COL_MTL_SURFACE_LADDER:
                        colour.g = 255;
                        colour.b = 0;
                        break;
                    case COL_MTL_SURFACE_POLE:
                        colour.r = 255;
                        colour.g = 255;
                        colour.b = 0;
                        break;
                    default:
                        break;
                    }
                }

                TransformColQuad(&colQuadTrans, pColQuad, &pObjObject->dynobOutput.mat, &pObjObject->dynobOutput.pos);

                Dbg_DrawLine(&colQuadTrans.v[0], &colQuadTrans.v[1], &colour);
                Dbg_DrawLine(&colQuadTrans.v[1], &colQuadTrans.v[2], &colour);
                Dbg_DrawLine(&colQuadTrans.v[2], &colQuadTrans.v[3], &colour);
                Dbg_DrawLine(&colQuadTrans.v[3], &colQuadTrans.v[0], &colour);

                if (showNormals) {
                    Vec3_Add(&newPos, &colQuadTrans.v[0], &colQuadTrans.v[1]);
                    Vec3_AddEq(&newPos, &colQuadTrans.v[2]);
                    Vec3_AddEq(&newPos, &colQuadTrans.v[3]);
                    Vec3_Scale(&newPos, 0.25f);
                    Vec3_ScaleCopy(&normal, &colQuadTrans.n, 25.0f);
                    Vec3_AddEq(&normal, &newPos);
                    Dbg_DrawLine(&newPos, &normal, &colour);
                }
            }
        }
    }
}

/*
================
Col_DrawDropEdges

For the developers: draws the edges of a cell that one can climb up or down on, each kind in its colour, with a short line that shows which
way they face
================
*/
void Col_DrawDropEdges(sCell *pCell)
{
    u32 i;
    sRdrRGBA red = { 255, 0, 0, 240 };
    sRdrRGBA yellow = { 255, 255, 0, 240 };
    sRdrRGBA blue = { 0, 0, 255, 240 };
    sRdrRGBA green = { 0, 255, 0, 240 };
    sVec3 vDir;
    sColDropEdge *pDropEdge;
    sColCellHdr *pColCellHdr;

    if (!pCell) {
        printf("ERROR in Col_DrawDropEdges - Null cell.\n");
        return;
    }

    pColCellHdr = pCell->pColCellHdr;

    if (pColCellHdr->numColDropEdges == 0) {
        return;
    }

    pDropEdge = pColCellHdr->pColDropEdge;
    for (i = 0; i < pColCellHdr->numColDropEdges; i++) {
        Vec3_Sub(&vDir, &pDropEdge->v2, &pDropEdge->v1);

        switch (pDropEdge->eType) {
        case DROPEDGE_FLOOR:
            Dbg_DrawVector(&pDropEdge->v1, &vDir, &green);
            break;
        case DROPEDGE_LEDGE:
            Dbg_DrawVector(&pDropEdge->v1, &vDir, &red);
            break;
        case DROPEDGE_FENCE:
            Dbg_DrawVector(&pDropEdge->v1, &vDir, &yellow);
            break;
        default:
            Dbg_DrawVector(&pDropEdge->v1, &vDir, &blue);
            break;
        }

        Vec3_Set(&vDir, pDropEdge->vN.x * 10.0f, 0.0f, pDropEdge->vN.y * 10.0f);
        Dbg_DrawVector(&pDropEdge->vCentre, &vDir, &blue);

        pDropEdge++;
    }
}

/*
================
Col_DrawDynamicDropEdges

The same for the moving objects
================
*/
void Col_DrawDynamicDropEdges(void)
{
    u32 i;
    s32 nOb;
    sRdrRGBA red = { 255, 0, 0, 240 };
    sRdrRGBA yellow = { 255, 255, 0, 240 };
    sRdrRGBA blue = { 0, 0, 255, 240 };
    sRdrRGBA green = { 0, 255, 0, 240 };
    sVec3 vDir;
    sVec3 vPos;
    sColDropEdge *pDropEdge;
    sObjGame *pObj;
    sObjObject *pObjObject;

    for (nOb = 0; nOb < ObjActive_GetNumActiveObj(); nOb++) {
        pObj = ObjActive_GetGameObj(nOb);
        if (!Obj_IsObject(pObj)) {
            continue;
        }

        pObjObject = ((sObjInteractive *) pObj->pInfo)->pInfo;
        if (pObjObject->properties & OBJECT_IS_OFF) {
            continue;
        }
        if (!pObjObject->pColInfo) {
            continue;
        }

        if (pObjObject->pColInfo->numColDropEdges == 0) {
            continue;
        }

        pDropEdge = pObjObject->pColInfo->pColDropEdge;
        for (i = 0; i < pObjObject->pColInfo->numColDropEdges; i++) {
            Vec3_Sub(&vPos, &pDropEdge->v2, &pDropEdge->v1);
            Vec3_MulMat(&vDir, &vPos, &pObjObject->dynobOutput.mat);
            Vec3_MulMat(&vPos, &pDropEdge->v1, &pObjObject->dynobOutput.mat);
            Vec3_AddEq(&vPos, &pObjObject->dynobOutput.pos);

            switch (pDropEdge->eType) {
            case DROPEDGE_FLOOR:
                Dbg_DrawVector(&vPos, &vDir, &green);
                break;
            case DROPEDGE_LEDGE:
                Dbg_DrawVector(&vPos, &vDir, &red);
                break;
            case DROPEDGE_FENCE:
                Dbg_DrawVector(&vPos, &vDir, &yellow);
                break;
            default:
                Dbg_DrawVector(&vPos, &vDir, &blue);
                break;
            }

            Vec3_Set(&vPos, pDropEdge->vN.x * 10.0f, 0.0f, pDropEdge->vN.y * 10.0f);
            Vec3_MulMat(&vDir, &vPos, &pObjObject->dynobOutput.mat);
            Vec3_MulMat(&vPos, &pDropEdge->vCentre, &pObjObject->dynobOutput.mat);
            Vec3_AddEq(&vPos, &pObjObject->dynobOutput.pos);
            Dbg_DrawVector(&vPos, &vDir, &blue);

            pDropEdge++;
        }
    }
}

/*
================
Col_DrawPeerEdges

For the developers: draws the edges of a cell that one can look round, with a short line that shows which way they face
================
*/
void Col_DrawPeerEdges(sCell *pCell)
{
    u32 i;
    sRdrRGBA blue = { 0, 0, 255, 240 };
    sRdrRGBA green = { 0, 255, 0, 240 };
    sVec3 vDir;
    sColPeerEdge *pPeerEdge;
    sColCellHdr *pColCellHdr;

    if (!pCell) {
        printf("ERROR in Col_DrawPeerEdges - Null cell.\n");
        return;
    }

    pColCellHdr = pCell->pColCellHdr;

    if (pColCellHdr->numColPeerEdges == 0) {
        return;
    }

    pPeerEdge = pColCellHdr->pColPeerEdge;
    for (i = 0; i < pColCellHdr->numColPeerEdges; i++) {
        Vec3_Sub(&vDir, pPeerEdge->pV2, pPeerEdge->pV1);
        Dbg_DrawVector(pPeerEdge->pV1, &vDir, &blue);

        Vec3_Set(&vDir, pPeerEdge->vN.x * 10.0f, 0.0f, pPeerEdge->vN.y * 10.0f);
        Dbg_DrawVector(&pPeerEdge->vCentre, &vDir, &green);

        pPeerEdge++;
    }
}

/*
================
Col_TestAABBWorldCollision

Whether a box with the centre pvColPos and half the size pvColVol touches the level or one of its moving objects. pObjExclude is left
out, usually the character that asks
================
*/
BOOL Col_TestAABBWorldCollision(sVec3 *pvColPos, sVec3 *pvColVol, sObjGame *pObjExclude)
{
    u32 cellNum;
    sColQuadInfo **ppColQuadInfo;
    sColTriInfo **ppColTriInfo;

    Vec3_Copy(&gColData.box.pos, pvColPos);
    Vec3_Copy(&gColData.box.h, pvColVol);

    for (cellNum = 0; cellNum < gpWorld->pCellData[0]; cellNum++) {
        sCell *pCell = (sCell *) ((u32) gpWorld->pCellData + gpWorld->pCellData[cellNum + 1]);

        BuildAABBColListFromCell(&gColData.box, pCell->pColCellHdr);
    }

    ppColQuadInfo = gColData.ppColQuadInfoList;
    while (ppColQuadInfo < gColData.ppColQuadInfoNext) {
        sColQuadInfo *pColQuadInfo = *ppColQuadInfo;

        if (Col_QuadAABBIntersect(&pColQuadInfo->colQuad, &gColData.box)) {
            return TRUE;
        }
        ppColQuadInfo++;
    }

    ppColTriInfo = gColData.ppColTriInfoList;
    while (ppColTriInfo < gColData.ppColTriInfoNext) {
        sColTriInfo *pColTriInfo = *ppColTriInfo;

        if (Col_TriAABBIntersect(&pColTriInfo->colTri, &gColData.box)) {
            return TRUE;
        }
        ppColTriInfo++;
    }

    if (TestAABBAgainstDynobs(&gColData.box, pObjExclude)) {
        return TRUE;
    }
    return FALSE;
}

/*
================
Col_UpdateCollisionMesh

Does nothing in this version
================
*/
void Col_UpdateCollisionMesh(sColSimpleDynamics *pColAABB, sVec3 *pVertList, u32 numTris, BOOL bCheckFall)
{
}

/*
================
BuildAABBColListFromSquare

Adds the quads and triangles of one square of the grid to the lists in gColData, but for those that lie wholly more than 50 units above
or below the box, and those that are listed already. gridX and gridZ may lie outside the grid
================
*/
static void BuildAABBColListFromSquare(sColCellHdr *pColCellHdr, u32 gridX, u32 gridZ, sColAABB *pBox)
{
    u32 triNum;
    u32 quadNum;
    sColGridInfo *pGridSquare;
    sColTriInfo **ppTriRef;
    sColQuadInfo **ppQuadRef;

    if (gridX >= pColCellHdr->gridXDiv || gridZ >= pColCellHdr->gridZDiv) {
        return;
    }

    pGridSquare = pColCellHdr->pGrid + gridX + gridZ * pColCellHdr->gridXDiv;
    ppTriRef = pGridSquare->ppTriRefList;

    for (quadNum = 0, ppQuadRef = pGridSquare->ppQuadRefList; quadNum < pGridSquare->numQuadRefs; quadNum++) {
        sColQuadInfo *pColQuadInfo = *ppQuadRef;
        BOOL found = FALSE;
        sColQuadInfo **ppColQuadInfo = gColData.ppColQuadInfoList;
        sVec3 *pVert = pColQuadInfo->colQuad.v;
        f32 boxTop = pBox->pos.y + (pBox->h.y + 50.0f);
        f32 boxBottom = pBox->pos.y - (pBox->h.y + 50.0f);

        if ((pVert[0].y > boxTop && pVert[1].y > boxTop && pVert[2].y > boxTop && pVert[3].y > boxTop)
                || (pVert[0].y < boxBottom && pVert[1].y < boxBottom && pVert[2].y < boxBottom
                && pVert[3].y < boxBottom)) {
            ppQuadRef++;
            continue;
        }

        while (ppColQuadInfo < gColData.ppColQuadInfoNext) {
            if (*ppColQuadInfo == pColQuadInfo) {
                found = TRUE;
                break;
            }
            ppColQuadInfo++;
        }

        if (!found) {
            *gColData.ppColQuadInfoNext = pColQuadInfo;
            gColData.ppColQuadInfoNext++;
        }
        ppQuadRef++;
    }

    for (triNum = 0; triNum < pGridSquare->numTriRefs; triNum++) {
        sColTriInfo *pColTriInfo = *ppTriRef;
        BOOL found = FALSE;
        sColTriInfo **ppColTriInfo = gColData.ppColTriInfoList;
        sVec3 *pVert = pColTriInfo->colTri.v;
        f32 boxTop = pBox->pos.y + (pBox->h.y + 50.0f);
        f32 boxBottom = pBox->pos.y - (pBox->h.y + 50.0f);

        if ((pVert[0].y > boxTop && pVert[1].y > boxTop && pVert[2].y > boxTop)
                || (pVert[0].y < boxBottom && pVert[1].y < boxBottom && pVert[2].y < boxBottom)) {
            ppTriRef++;
            continue;
        }

        while (ppColTriInfo < gColData.ppColTriInfoNext) {
            if (*ppColTriInfo == pColTriInfo) {
                found = TRUE;
                break;
            }
            ppColTriInfo++;
        }

        if (!found) {
            *gColData.ppColTriInfoNext = pColTriInfo;
            gColData.ppColTriInfoNext++;
        }
        ppTriRef++;
    }
}

/*
================
CollideMovingCylinders

Whether something with the radius fColRadius that goes from pvPosFrom to pvPosTo comes too near to pvObs. *pfPathDist, if there is one,
gets the length of the way up to the nearest point
================
*/
static BOOL CollideMovingCylinders(sVec3 *pvPosFrom, sVec3 *pvPosTo, sVec3 *pvObs, f32 fColRadius, f32 *pfPathDist)
{
    sVec3 vPos;
    sVec3 vDist;

    Vec3_ClosestPointOnLineSeg(&vPos, pvPosFrom, pvPosTo, pvObs);
    Vec3_Sub(&vDist, &vPos, pvObs);
    if (Vec3_LenSquared(&vDist) < fColRadius * fColRadius) {
        if (pfPathDist) {
            Vec3_Sub(&vDist, &vPos, pvPosFrom);
            *pfPathDist = Vec3_LenAcc(&vDist);
        }
        return TRUE;
    }

    return FALSE;
}

/*
================
CollideAABBForwards

Makes a character's velocity such that its box runs into nothing: tests the quads and triangles in gColData and the moving objects, which
turns the velocity aside at a hit, and starts again with the new one. When three rounds don't help the character stays where it was.
TRUE if it ran into something. count is 0 for the first round
================
*/
static BOOL CollideAABBForwards(sColSimpleDynamics *pColAABB, u32 count)
{
    sColTriInfo **ppColTriInfo = gColData.ppColTriInfoList;
    sColQuadInfo **ppColQuadInfo = gColData.ppColQuadInfoList;

    gColData.fMinTime = FLT_MAX;
    gColData.nCollisions = 0;
    gColData.pDynObj = NULL;
    gColData.pDynamics = pColAABB;

    if (count >= 3) {
        Vec3_Set(&pColAABB->vVelocity, 0.0f, 0.0f, 0.0f);
        pColAABB->fSpeed = 0.0f;
        Vec3_Copy(&pColAABB->vNewPos, &pColAABB->vLastPos);
        return TRUE;
    }

    count++;

    Vec3_Add(&gColData.vNewPos, &pColAABB->vNewPos, &pColAABB->vVelocity);
    Vec3_Add(&gColData.box.pos, &gColData.vNewPos, &pColAABB->vColOffset);
    Vec3_Copy(&gColData.box.h, &pColAABB->vColVol);
    Vec3_NormaliseCopy(&gColData.vNormVel, &pColAABB->vVelocity);

    while (ppColQuadInfo < gColData.ppColQuadInfoNext) {
        sColQuadInfo *pColQuadInfo = *ppColQuadInfo;

        TestAABBCollisionAgainstQuadHorizontal(pColAABB, &gColData, pColQuadInfo, &pColQuadInfo->colQuad);
        ppColQuadInfo++;
    }

    while (ppColTriInfo < gColData.ppColTriInfoNext) {
        sColTriInfo *pColTriInfo = *ppColTriInfo;

        TestAABBCollisionAgainstTriHorizontal(pColAABB, &gColData, pColTriInfo, &pColTriInfo->colTri);
        ppColTriInfo++;
    }

    TestAABBCollisionAgainstDynobs(pColAABB, &gColData);

    if (gColData.nCollisions) {
        pColAABB->pColQuadInfoFore = gColData.pColQuadInfo;
        pColAABB->pColTriInfoFore = gColData.pColTriInfo;
        pColAABB->vColPosFore = gColData.vColPos;

        CollideAABBForwards(pColAABB, count);
        return TRUE;
    }

    return FALSE;
}

/*
================
CollideAABBDownwards

The same for a character that falls. A moving object that it lands on takes it along from now on. TRUE if there is something under it
================
*/
static BOOL CollideAABBDownwards(sColSimpleDynamics *pColAABB, u32 count)
{
    sColTriInfo **ppColTriInfo = gColData.ppColTriInfoList;
    sColQuadInfo **ppColQuadInfo = gColData.ppColQuadInfoList;

    gColData.fMinTime = FLT_MAX;
    gColData.nCollisions = 0;
    gColData.pDynObj = NULL;
    gColData.pDynamics = pColAABB;

    if (count >= 3) {
        Vec3_Set(&pColAABB->vVelocity, 0.0f, 0.0f, 0.0f);
        pColAABB->fSpeed = 0.0f;
        Vec3_Copy(&pColAABB->vNewPos, &pColAABB->vLastPos);
        return TRUE;
    }

    count++;

    Vec3_Add(&gColData.vNewPos, &pColAABB->vNewPos, &pColAABB->vVelocity);
    Vec3_Add(&gColData.box.pos, &gColData.vNewPos, &pColAABB->vColOffset);
    Vec3_Copy(&gColData.box.h, &pColAABB->vColVol);
    Vec3_NormaliseCopy(&gColData.vNormVel, &pColAABB->vVelocity);

    while (ppColQuadInfo < gColData.ppColQuadInfoNext) {
        sColQuadInfo *pColQuadInfo = *ppColQuadInfo;

        TestAABBCollisionAgainstQuadDownwards(pColAABB, &gColData, pColQuadInfo, &pColQuadInfo->colQuad);
        ppColQuadInfo++;
    }

    while (ppColTriInfo < gColData.ppColTriInfoNext) {
        sColTriInfo *pColTriInfo = *ppColTriInfo;

        TestAABBCollisionAgainstTriDownwards(pColAABB, &gColData, pColTriInfo, &pColTriInfo->colTri);
        ppColTriInfo++;
    }

    TestAABBCollisionAgainstDynobs(pColAABB, &gColData);

    if (count == 1) {
        Col_DynobAttachmentStart(pColAABB, gColData.pDynObj);
    }

    if (gColData.nCollisions) {
        pColAABB->pColQuadInfoDown = gColData.pColQuadInfo;
        pColAABB->pColTriInfoDown = gColData.pColTriInfo;

        CollideAABBDownwards(pColAABB, count);
        return TRUE;
    }

    return FALSE;
}

/*
================
CollideCharacterAABBStepUp

Takes out of a character's velocity what goes into the quads and triangles in gColData, all in one round and without the moving objects.
TRUE if there was something. count isn't used. guess: for stepping up on something; nothing in the game calls it
================
*/
BOOL CollideCharacterAABBStepUp(sColSimpleDynamics *pColAABB, u32 count)
{
    sColTriInfo **ppColTriInfo = gColData.ppColTriInfoList;
    sColQuadInfo **ppColQuadInfo = gColData.ppColQuadInfoList;
    sColAABB box;
    sVec3 newPos;
    u32 numCollisions = 0;
    sVec3 normVel;

    Vec3_Add(&newPos, &pColAABB->vNewPos, &pColAABB->vVelocity);
    Vec3_Add(&box.pos, &newPos, &pColAABB->vColOffset);
    Vec3_Copy(&box.h, &pColAABB->vColVol);
    Vec3_NormaliseCopy(&normVel, &pColAABB->vVelocity);

    while (ppColQuadInfo < gColData.ppColQuadInfoNext) {
        sColQuadInfo *pColQuadInfo = *ppColQuadInfo;
        sColQuad *pColQuad = &pColQuadInfo->colQuad;

        if (Vec3_Dot(&normVel, &pColQuad->n) < 0.0f) {
            if (Col_QuadAABBIntersect(pColQuad, &box)) {
                sVec3 offset;
                f32 scale;

                scale = Vec3_Dot(&pColAABB->vVelocity, &pColQuad->n);

                if (scale < -0.01f || scale > 0.01f) {
                    Vec3_ScaleCopy(&offset, &pColQuad->n, -scale);
                    Vec3_AddEq(&pColAABB->vVelocity, &offset);
                    Vec3_NormaliseCopy(&normVel, &pColAABB->vVelocity);
                    Vec3_AddEq(&newPos, &offset);
                    Vec3_Copy(&box.pos, &newPos);
                    numCollisions++;
                }
            }
        }

        ppColQuadInfo++;
    }

    while (ppColTriInfo < gColData.ppColTriInfoNext) {
        sColTriInfo *pColTriInfo = *ppColTriInfo;
        sColTri *pColTri = &pColTriInfo->colTri;

        if (Vec3_Dot(&normVel, &pColTri->n) < 0.0f) {
            if (Col_TriAABBIntersect(pColTri, &box)) {
                sVec3 offset;
                f32 scale;

                scale = Vec3_Dot(&pColAABB->vVelocity, &pColTri->n);

                if (scale < -0.01f || scale > 0.01f) {
                    Vec3_ScaleCopy(&offset, &pColTri->n, -scale);
                    Vec3_AddEq(&pColAABB->vVelocity, &offset);
                    Vec3_NormaliseCopy(&normVel, &pColAABB->vVelocity);
                    Vec3_AddEq(&newPos, &offset);
                    Vec3_Copy(&box.pos, &newPos);
                    numCollisions++;
                }
            }
        }

        ppColTriInfo++;
    }

    if (numCollisions) {
        return TRUE;
    }

    return FALSE;
}

/*
================
TestAABBCollisionAgainstQuad

A character's box, moved by its velocity, against one quad. If it runs into it, the velocity and the place lose what goes into the surface,
so that the box slides along it.
Of several hits pColData keeps the one whose surface the velocity runs into fastest; COLRET_HIT_FIRST says that it is this one
================
*/
static EColRetState TestAABBCollisionAgainstQuad(sColSimpleDynamics *pColAABB, sColCollisionData *pColData,
        sColQuadInfo *pColQuadInfo, sColQuad *pColQuad)
{
    EColRetState eRet = COLRET_NONE;

    if (Vec3_Dot(&pColData->vNormVel, &pColQuad->n) < 0.0f) {
        if (Col_QuadAABBIntersect(pColQuad, &pColData->box)) {
            sVec3 offset;
            f32 scale;

            scale = Vec3_Dot(&pColAABB->vVelocity, &pColQuad->n);

            if (scale < -0.01f || scale > 0.01f) {
                eRet = COLRET_HIT;

                if (scale < pColData->fMinTime) {
                    f32 fDist;
                    f32 fHitTime;

                    fDist = Vec3_Dot(&pColQuad->n, &pColAABB->vNewPos) + pColQuad->d;
                    fHitTime = -fDist / scale;

                    pColData->pColQuadInfo = pColQuadInfo;
                    pColData->pColTriInfo = NULL;
                    Vec3_ScaleCopy(&pColData->vColPos, &pColAABB->vVelocity, fHitTime);
                    Vec3_AddEq(&pColData->vColPos, &pColAABB->vNewPos);
                    pColData->fMinTime = scale;
                    eRet = COLRET_HIT_FIRST;
                }

                Vec3_ScaleCopy(&offset, &pColQuad->n, -scale);
                Vec3_AddEq(&pColAABB->vVelocity, &offset);
                Vec3_NormaliseCopy(&pColData->vNormVel, &pColAABB->vVelocity);
                Vec3_AddEq(&pColData->vNewPos, &offset);
                Vec3_Copy(&pColData->box.pos, &pColData->vNewPos);
                pColData->nCollisions++;
            }
        }
    }

    return eRet;
}

/*
================
TestAABBCollisionAgainstQuadDownwards

The same for a box that falls: it stops when it meets the quad.
Of several hits pColData keeps the one whose surface the velocity runs into fastest; COLRET_HIT_FIRST says that it is this one
================
*/
static EColRetState TestAABBCollisionAgainstQuadDownwards(sColSimpleDynamics *pColAABB, sColCollisionData *pColData,
        sColQuadInfo *pColQuadInfo, sColQuad *pColQuad)
{
    EColRetState eRet = COLRET_NONE;

    if (Vec3_Dot(&pColData->vNormVel, &pColQuad->n) < 0.0f) {
        if (Col_QuadAABBIntersect(pColQuad, &pColData->box)) {
            sVec3 offset; // unused in the original as well
            f32 scale;

            scale = Vec3_Dot(&pColAABB->vVelocity, &pColQuad->n);

            if (scale < -0.01f || scale > 0.01f) {
                eRet = COLRET_HIT;

                if (scale < pColData->fMinTime) {
                    f32 fDist;
                    f32 fHitTime;

                    fDist = Vec3_Dot(&pColQuad->n, &pColAABB->vNewPos) + pColQuad->d;
                    fHitTime = -fDist / scale;

                    pColData->pColQuadInfo = pColQuadInfo;
                    pColData->pColTriInfo = NULL;
                    Vec3_ScaleCopy(&pColData->vColPos, &pColAABB->vVelocity, fHitTime);
                    Vec3_AddEq(&pColData->vColPos, &pColAABB->vNewPos);
                    pColData->fMinTime = scale;
                    eRet = COLRET_HIT_FIRST;
                }

                Vec3_Set(&pColAABB->vVelocity, 0.0f, 0.0f, 0.0f);
                Vec3_Set(&pColData->vNormVel, 0.0f, 0.0f, 0.0f);
                pColData->nCollisions++;
            }
        }
    }

    return eRet;
}

/*
================
TestAABBCollisionAgainstQuadHorizontal

The same for a box that walks: a quad that isn't quite upright lifts it as the slope demands, along a wall it slides.
Of several hits pColData keeps the one whose surface the velocity runs into fastest; COLRET_HIT_FIRST says that it is this one
================
*/
static EColRetState TestAABBCollisionAgainstQuadHorizontal(sColSimpleDynamics *pColAABB, sColCollisionData *pColData,
        sColQuadInfo *pColQuadInfo, sColQuad *pColQuad)
{
    EColRetState eRet = COLRET_NONE;

    if (Vec3_Dot(&pColData->vNormVel, &pColQuad->n) < 0.0f) {
        if (Col_QuadAABBIntersect(pColQuad, &pColData->box)) {
            sVec3 offset;
            f32 scale;

            scale = Vec3_Dot(&pColAABB->vVelocity, &pColQuad->n);

            if (scale < -0.01f || scale > 0.01f) {
                f32 fGrad;

                eRet = COLRET_HIT;

                if (scale < pColData->fMinTime) {
                    f32 fDist;
                    f32 fHitTime;

                    fDist = Vec3_Dot(&pColQuad->n, &pColAABB->vNewPos) + pColQuad->d;
                    fHitTime = -fDist / scale;

                    pColData->pColQuadInfo = pColQuadInfo;
                    pColData->pColTriInfo = NULL;
                    Vec3_ScaleCopy(&pColData->vColPos, &pColAABB->vVelocity, fHitTime);
                    Vec3_AddEq(&pColData->vColPos, &pColAABB->vNewPos);
                    pColData->fMinTime = scale;
                    eRet = COLRET_HIT_FIRST;
                }

                if (pColQuad->n.y > 0.1f) {
                    fGrad = Math_Sqrt(Math_Sqr(pColQuad->n.x) + Math_Sqr(pColQuad->n.z)) / Math_Fabs(pColQuad->n.y);
                    offset.z = offset.x = 0.0f;
                    offset.y = pColAABB->vVelocity.y;
                    pColAABB->vVelocity.y = fGrad * Math_Sqrt(Math_Sqr(pColAABB->vVelocity.x) + Math_Sqr(pColAABB->vVelocity.z));
                    offset.y = pColAABB->vVelocity.y - offset.y;
                } else {
                    Vec3_ScaleCopy(&offset, &pColQuad->n, -scale);
                    Vec3_AddEq(&pColAABB->vVelocity, &offset);
                }

                Vec3_NormaliseCopy(&pColData->vNormVel, &pColAABB->vVelocity);
                Vec3_AddEq(&pColData->vNewPos, &offset);
                Vec3_Copy(&pColData->box.pos, &pColData->vNewPos);
                pColData->nCollisions++;
            }
        }
    }

    return eRet;
}

/*
================
TestAABBCollisionAgainstTri

A character's box, moved by its velocity, against one triangle. If it runs into it, the velocity and the place lose what goes into the
surface, so that the box slides along it.
Of several hits pColData keeps the one whose surface the velocity runs into fastest; COLRET_HIT_FIRST says that it is this one
================
*/
static EColRetState TestAABBCollisionAgainstTri(sColSimpleDynamics *pColAABB, sColCollisionData *pColData,
        sColTriInfo *pColTriInfo, sColTri *pColTri)
{
    EColRetState eRet = COLRET_NONE;

    if (Vec3_Dot(&pColData->vNormVel, &pColTri->n) < 0.0f) {
        if (Col_TriAABBIntersect(pColTri, &pColData->box)) {
            sVec3 offset;
            f32 scale;

            scale = Vec3_Dot(&pColAABB->vVelocity, &pColTri->n);

            if (scale < -0.01f || scale > 0.01f) {
                eRet = COLRET_HIT;

                if (scale < pColData->fMinTime) {
                    f32 fDist;
                    f32 fHitTime;

                    fDist = Vec3_Dot(&pColTri->n, &pColAABB->vNewPos) + pColTri->d;
                    fHitTime = -fDist / scale;

                    pColData->pColTriInfo = pColTriInfo;
                    pColData->pColQuadInfo = NULL;
                    Vec3_ScaleCopy(&pColData->vColPos, &pColAABB->vVelocity, fHitTime);
                    Vec3_AddEq(&pColData->vColPos, &pColAABB->vNewPos);
                    pColData->fMinTime = scale;
                    eRet = COLRET_HIT_FIRST;
                }

                Vec3_ScaleCopy(&offset, &pColTri->n, -scale);
                Vec3_AddEq(&pColAABB->vVelocity, &offset);
                Vec3_NormaliseCopy(&pColData->vNormVel, &pColAABB->vVelocity);
                Vec3_AddEq(&pColData->vNewPos, &offset);
                Vec3_Copy(&pColData->box.pos, &pColData->vNewPos);
                pColData->nCollisions++;
            }
        }
    }

    return eRet;
}

/*
================
TestAABBCollisionAgainstTriDownwards

The same for a box that falls: it stops when it meets the triangle.
Of several hits pColData keeps the one whose surface the velocity runs into fastest; COLRET_HIT_FIRST says that it is this one
================
*/
static EColRetState TestAABBCollisionAgainstTriDownwards(sColSimpleDynamics *pColAABB, sColCollisionData *pColData,
        sColTriInfo *pColTriInfo, sColTri *pColTri)
{
    EColRetState eRet = COLRET_NONE;

    if (Vec3_Dot(&pColData->vNormVel, &pColTri->n) < 0.0f) {
        if (Col_TriAABBIntersect(pColTri, &pColData->box)) {
            sVec3 offset; // unused in the original as well
            f32 scale;

            scale = Vec3_Dot(&pColAABB->vVelocity, &pColTri->n);

            if (scale < -0.01f || scale > 0.01f) {
                eRet = COLRET_HIT;

                if (scale < pColData->fMinTime) {
                    f32 fDist;
                    f32 fHitTime;

                    fDist = Vec3_Dot(&pColTri->n, &pColAABB->vNewPos) + pColTri->d;
                    fHitTime = -fDist / scale;

                    pColData->pColTriInfo = pColTriInfo;
                    pColData->pColQuadInfo = NULL;
                    Vec3_ScaleCopy(&pColData->vColPos, &pColAABB->vVelocity, fHitTime);
                    Vec3_AddEq(&pColData->vColPos, &pColAABB->vNewPos);
                    pColData->fMinTime = scale;
                    eRet = COLRET_HIT_FIRST;
                }

                Vec3_Set(&pColAABB->vVelocity, 0.0f, 0.0f, 0.0f);
                Vec3_Set(&pColData->vNormVel, 0.0f, 0.0f, 0.0f);
                pColData->nCollisions++;
            }
        }
    }

    return eRet;
}

/*
================
TestAABBCollisionAgainstTriHorizontal

The same for a box that walks: a triangle that isn't quite upright lifts it as the slope demands, along a wall it slides.
Of several hits pColData keeps the one whose surface the velocity runs into fastest; COLRET_HIT_FIRST says that it is this one
================
*/
static EColRetState TestAABBCollisionAgainstTriHorizontal(sColSimpleDynamics *pColAABB, sColCollisionData *pColData,
        sColTriInfo *pColTriInfo, sColTri *pColTri)
{
    EColRetState eRet = COLRET_NONE;
    f32 fGrad;

    if (Vec3_Dot(&pColData->vNormVel, &pColTri->n) < 0.0f) {
        if (Col_TriAABBIntersect(pColTri, &pColData->box)) {
            sVec3 offset;
            f32 scale;

            scale = Vec3_Dot(&pColAABB->vVelocity, &pColTri->n);

            if (scale < -0.01f || scale > 0.01f) {
                eRet = COLRET_HIT;

                if (scale < pColData->fMinTime) {
                    f32 fDist;
                    f32 fHitTime;

                    fDist = Vec3_Dot(&pColTri->n, &pColAABB->vNewPos) + pColTri->d;
                    fHitTime = -fDist / scale;

                    pColData->pColTriInfo = pColTriInfo;
                    pColData->pColQuadInfo = NULL;
                    Vec3_ScaleCopy(&pColData->vColPos, &pColAABB->vVelocity, fHitTime);
                    Vec3_AddEq(&pColData->vColPos, &pColAABB->vNewPos);
                    pColData->fMinTime = scale;
                    eRet = COLRET_HIT_FIRST;
                }

                if (pColTri->n.y > 0.1f) {
                    fGrad = Math_Sqrt(Math_Sqr(pColTri->n.x) + Math_Sqr(pColTri->n.z)) / Math_Fabs(pColTri->n.y);
                    offset.z = offset.x = 0.0f;
                    offset.y = pColAABB->vVelocity.y;
                    pColAABB->vVelocity.y = fGrad * Math_Sqrt(Math_Sqr(pColAABB->vVelocity.x) + Math_Sqr(pColAABB->vVelocity.z));
                    offset.y = pColAABB->vVelocity.y - offset.y;
                } else {
                    Vec3_ScaleCopy(&offset, &pColTri->n, -scale);
                    Vec3_AddEq(&pColAABB->vVelocity, &offset);
                }

                Vec3_NormaliseCopy(&pColData->vNormVel, &pColAABB->vVelocity);
                Vec3_AddEq(&pColData->vNewPos, &offset);
                Vec3_Copy(&pColData->box.pos, &pColData->vNewPos);
                pColData->nCollisions++;
            }
        }
    }

    return eRet;
}

/*
================
TestAABBCollisionAgainstDynobs

A character's box, moved by its velocity, against the triangles and quads of all moving objects but the character itself, what is
switched off or carried, and what it takes along
================
*/
static void TestAABBCollisionAgainstDynobs(sColSimpleDynamics *pColAABB, sColCollisionData *pColData)
{
    s32 nOb;
    u32 nMesh;
    u32 i;
    sObjObject *pObjObject;
    sColDynobMeshInfo *pMeshCol;
    sColTriInfo *pColTriInfo;
    sColQuadInfo *pColQuadInfo;
    sColTri colTriTrans;
    sColQuad colQuadTrans;
    sColAABB aabbObj;

    for (nOb = 0; nOb < ObjActive_GetNumActiveObj(); nOb++) {
        sObjGame *pDynObj = ObjActive_GetGameObj(nOb);

        if (pDynObj == pColAABB->pObj) {
            continue;
        }
        if (!Obj_IsObject(pDynObj)) {
            continue;
        }

        pObjObject = ((sObjInteractive *) pDynObj->pInfo)->pInfo;
        if (pObjObject->properties & OBJECT_IS_OFF) {
            continue;
        }
        if (pObjObject->colData.pAttachment == pColAABB->pObj) {
            continue;
        }
        if (pObjObject->variant == OBJ_OBJECT_VARIANT_HANDWEAPON) {
            continue;
        }
        if (!pObjObject->pColInfo) {
            continue;
        }

        {
            sVec3 tempDynobColPos;

            Vec3_MulMat(&tempDynobColPos, &pObjObject->pColInfo->vColOffset, &pObjObject->dynobOutput.mat);
            Vec3_Add(&aabbObj.pos, &pObjObject->dynobOutput.pos, &tempDynobColPos);
        }
        Col_UpdateDynobCollisionVolume(&aabbObj.h, &pObjObject->pColInfo->vColVol, &pObjObject->dynobOutput.mat);
        if (!Col_AABBIntersect(&pColData->box, &aabbObj)) {
            continue;
        }

        for (nMesh = 0; nMesh < pObjObject->pColInfo->numMeshes; nMesh++) {
            pMeshCol = &pObjObject->pColInfo->pColMesh[nMesh];

            for (i = 0, pColTriInfo = pMeshCol->pColTriInfo; i < pMeshCol->numColTriInfos; i++, pColTriInfo++) {
                sColTri *pColTri = &pColTriInfo->colTri; // our name

                TransformColTri(&colTriTrans, pColTri, &pObjObject->dynobOutput.mat, &pObjObject->dynobOutput.pos);
                if (TestAABBCollisionAgainstTri(pColAABB, pColData, pColTriInfo, &colTriTrans) == COLRET_HIT_FIRST) {
                    pColData->pDynObj = pDynObj;
                }
            }

            for (i = 0, pColQuadInfo = pMeshCol->pColQuadInfo; i < pMeshCol->numColQuadInfos; i++, pColQuadInfo++) {
                sColQuad *pColQuad = &pColQuadInfo->colQuad; // our name

                TransformColQuad(&colQuadTrans, pColQuad, &pObjObject->dynobOutput.mat, &pObjObject->dynobOutput.pos);
                if (TestAABBCollisionAgainstQuad(pColAABB, pColData, pColQuadInfo, &colQuadTrans) == COLRET_HIT_FIRST) {
                    pColData->pDynObj = pDynObj;
                }
            }
        }
    }
}

/*
================
TestAABBAgainstDynobs

Whether a box touches a triangle or quad of a moving object. pObjExclude, what is switched off and what is carried are left out
================
*/
static BOOL TestAABBAgainstDynobs(sColAABB *pAABB, sObjGame *pObjExclude)
{
    s32 nOb;
    u32 nMesh;
    u32 i;
    sObjObject *pObjObject;
    sColDynobMeshInfo *pMeshCol;
    sColTriInfo *pColTriInfo;
    sColQuadInfo *pColQuadInfo;
    sColTri colTriTrans;
    sColQuad colQuadTrans;
    sColAABB aabbObj;

    for (nOb = 0; nOb < ObjActive_GetNumActiveObj(); nOb++) {
        sObjGame *pDynObj = ObjActive_GetGameObj(nOb);

        if (!Obj_IsObject(pDynObj)) {
            continue;
        }
        if (pObjExclude == pDynObj) {
            continue;
        }

        pObjObject = ((sObjInteractive *) pDynObj->pInfo)->pInfo;
        if (pObjObject->variant == OBJ_OBJECT_VARIANT_HANDWEAPON) {
            continue;
        }
        if (pObjObject->properties & OBJECT_IS_OFF) {
            continue;
        }
        if (!pObjObject->pColInfo) {
            continue;
        }

        {
            sVec3 tempDynobColPos;

            Vec3_MulMat(&tempDynobColPos, &pObjObject->pColInfo->vColOffset, &pObjObject->dynobOutput.mat);
            Vec3_Add(&aabbObj.pos, &pObjObject->dynobOutput.pos, &tempDynobColPos);
        }
        Col_UpdateDynobCollisionVolume(&aabbObj.h, &pObjObject->pColInfo->vColVol, &pObjObject->dynobOutput.mat);
        if (!Col_AABBIntersect(pAABB, &aabbObj)) {
            continue;
        }

        for (nMesh = 0; nMesh < pObjObject->pColInfo->numMeshes; nMesh++) {
            pMeshCol = &pObjObject->pColInfo->pColMesh[nMesh];

            for (i = 0, pColTriInfo = pMeshCol->pColTriInfo; i < pMeshCol->numColTriInfos; i++, pColTriInfo++) {
                sColTri *pColTri = &pColTriInfo->colTri; // our name

                TransformColTri(&colTriTrans, pColTri, &pObjObject->dynobOutput.mat, &pObjObject->dynobOutput.pos);
                if (Col_TriAABBIntersect(&colTriTrans, pAABB)) {
                    return TRUE;
                }
            }

            for (i = 0, pColQuadInfo = pMeshCol->pColQuadInfo; i < pMeshCol->numColQuadInfos; i++, pColQuadInfo++) {
                sColQuad *pColQuad = &pColQuadInfo->colQuad; // our name

                TransformColQuad(&colQuadTrans, pColQuad, &pObjObject->dynobOutput.mat, &pObjObject->dynobOutput.pos);
                if (Col_QuadAABBIntersect(&colQuadTrans, pAABB)) {
                    return TRUE;
                }
            }
        }
    }

    return FALSE;
}

/*
================
Col_TestRayAgainstDynob

Whether a line from pPoint0 to pPoint1 hits a moving object, first tested with the box around it, then with its triangles and quads.
The first one that is hit counts, which needn't be the nearest. pColPos gets the point and pColNormal the surface's normal; both may
be NULL
================
*/
BOOL Col_TestRayAgainstDynob(sObjGame *pObj, sVec3 *pPoint0, sVec3 *pPoint1, sVec3 *pColPos, sVec3 *pColNormal)
{
    sObjObject *pObjObject;

    if (!Obj_IsObject(pObj)) {
        return FALSE;
    }

    pObjObject = ((sObjInteractive *) pObj->pInfo)->pInfo;
    if (pObjObject->pColInfo) {
        sColRay colRay;
        u32 nMesh;
        u32 i;
        sColDynobMeshInfo *pMeshCol;
        sColTriInfo *pColTriInfo;
        sColQuadInfo *pColQuadInfo;
        sColTri colTriTrans;
        sColQuad colQuadTrans;
        f32 rayLength; // our name
        f32 fHitTime;
        sColAABB box;

        Vec3_Copy(&colRay.o, pPoint0);
        Vec3_Sub(&colRay.n, pPoint1, pPoint0);
        rayLength = Vec3_Norm(&colRay.n);

        {
            sVec3 tempDynobColPos;

            Vec3_MulMat(&tempDynobColPos, &pObjObject->pColInfo->vColOffset, &pObjObject->dynobOutput.mat);
            Vec3_Add(&box.pos, &pObjObject->dynobOutput.pos, &tempDynobColPos);
        }
        Col_UpdateDynobCollisionVolume(&box.h, &pObjObject->pColInfo->vColVol, &pObjObject->dynobOutput.mat);

        if (!Col_RayABBIntersect(&colRay, &box, &fHitTime)) {
            return FALSE;
        }
        if (fHitTime < 0.0f || fHitTime > rayLength) {
            return FALSE;
        }

        for (nMesh = 0; nMesh < pObjObject->pColInfo->numMeshes; nMesh++) {
            pMeshCol = &pObjObject->pColInfo->pColMesh[nMesh];

            for (i = 0, pColTriInfo = pMeshCol->pColTriInfo; i < pMeshCol->numColTriInfos; i++, pColTriInfo++) {
                sColTri *pColTri = &pColTriInfo->colTri; // our name

                TransformColTri(&colTriTrans, pColTri, &pObjObject->dynobOutput.mat, &pObjObject->dynobOutput.pos);
                if (Col_RayTriIntersect(&colRay, &colTriTrans, &fHitTime)) {
                    if (fHitTime < rayLength && fHitTime > 0.0f) {
                        if (pColPos) {
                            // BUG: colRay.n is 1 long already, so this point lies too near to pPoint0
                            Vec3_ScaleCopy(pColPos, &colRay.n, fHitTime / rayLength);
                            Vec3_AddEq(pColPos, &colRay.o);
                        }
                        if (pColNormal) {
                            Vec3_Copy(pColNormal, &colTriTrans.n);
                        }
                        return TRUE;
                    }
                }
            }

            for (i = 0, pColQuadInfo = pMeshCol->pColQuadInfo; i < pMeshCol->numColQuadInfos; i++, pColQuadInfo++) {
                sColQuad *pColQuad = &pColQuadInfo->colQuad; // our name

                TransformColQuad(&colQuadTrans, pColQuad, &pObjObject->dynobOutput.mat, &pObjObject->dynobOutput.pos);
                if (Col_RayQuadIntersect(&colRay, &colQuadTrans, &fHitTime)) {
                    if (fHitTime < rayLength && fHitTime > 0.0f) {
                        if (pColPos) {
                            // BUG: the same
                            Vec3_ScaleCopy(pColPos, &colRay.n, fHitTime / rayLength);
                            Vec3_AddEq(pColPos, &colRay.o);
                        }
                        if (pColNormal) {
                            Vec3_Copy(pColNormal, &colQuadTrans.n);
                        }
                        return TRUE;
                    }
                }
            }
        }
    }

    return FALSE;
}

/*
================
GetClosestWaypointInGridSquare

Looks for a waypoint in one square of the grid that is closer to pPos than *pMinSqrDist, and writes it and its squared distance back
================
*/
static void GetClosestWaypointInGridSquare(sColGridInfo *pGridSquare, sVec3 *pPos, sWaypoint **ppClosestWaypoint,
        f32 *pMinSqrDist)
{
    u32 waypointNum;
    sWaypoint **ppWaypoint;
    sVec3 offset;
    f32 sqrDist; // our name

    if (pGridSquare->numWaypointRefs == 0) {
        return;
    }

    ppWaypoint = pGridSquare->ppWaypointRefList;
    for (waypointNum = 0; waypointNum < pGridSquare->numWaypointRefs; waypointNum++, ppWaypoint++) {
        Vec3_Sub(&offset, &(*ppWaypoint)->pos, pPos);
        sqrDist = Vec3_LenSquared(&offset);

        if (sqrDist < *pMinSqrDist) {
            *pMinSqrDist = sqrDist;
            *ppClosestWaypoint = *ppWaypoint;
        }
    }
}

/*
================
GetClosestWaypointInSurroundingSquares

Looks for the waypoint nearest to pPos in the ring of squares that are searchOffset away from the square gridX, gridZ, then in the next
wider ring, until one is found, up to 16 squares away. Draws a cross over each square that it looks at
================
*/
static void GetClosestWaypointInSurroundingSquares(u32 searchOffset, u32 gridX, u32 gridZ,
        sColCellHdr *pColCellHdr, sVec3 *pPos, sWaypoint **ppClosestWaypoint, f32 *pMinSqrDist)
{
    u32 gridXDiv = pColCellHdr->gridXDiv;
    u32 gridZDiv = pColCellHdr->gridZDiv;
    u32 searchXMin;
    u32 searchXMax;
    u32 searchZMin;
    u32 searchZMax;
    u32 searchX;
    u32 searchZ;
    u8 validCheck = 0;
    sColGridInfo *pGridSquare; // our name

    if (searchOffset > 16) {
        return;
    }

    if (gridX < searchOffset) {
        searchXMin = 0;
    } else {
        searchXMin = gridX - searchOffset;
        validCheck |= 0x1;
    }

    if (gridX + searchOffset < gridXDiv) {
        searchXMax = gridX + searchOffset;
        validCheck |= 0x2;
    } else {
        searchXMax = gridXDiv - 1;
    }

    if (gridZ < searchOffset) {
        searchZMin = 0;
    } else {
        searchZMin = gridZ - searchOffset;
        validCheck |= 0x4;
    }

    if (gridZ + searchOffset < gridZDiv) {
        searchZMax = gridZ + searchOffset;
        validCheck |= 0x8;
    } else {
        searchZMax = gridZDiv - 1;
    }

    if (!validCheck) {
        return;
    }

    if (validCheck & 0x4) {
        searchZ = searchZMin;
        for (searchX = searchXMin; searchX < searchXMax + 1; searchX++) {
            sRdrRGBA grey = { 63, 63, 63, 63 };

            DrawGridCross(searchX, searchZ, pColCellHdr, &grey);
            pGridSquare = pColCellHdr->pGrid + searchX + searchZ * gridXDiv;
            GetClosestWaypointInGridSquare(pGridSquare, pPos, ppClosestWaypoint, pMinSqrDist);
        }

        searchZMin++;
    }

    if (validCheck & 0x8) {
        searchZ = searchZMax;
        for (searchX = searchXMin; searchX < searchXMax + 1; searchX++) {
            sRdrRGBA grey = { 63, 63, 63, 63 };

            DrawGridCross(searchX, searchZ, pColCellHdr, &grey);
            pGridSquare = pColCellHdr->pGrid + searchX + searchZ * gridXDiv;
            GetClosestWaypointInGridSquare(pGridSquare, pPos, ppClosestWaypoint, pMinSqrDist);
        }
    } else {
        searchZMax++;
    }

    for (searchZ = searchZMin; searchZ < searchZMax; searchZ++) {
        if (validCheck & 0x1) {
            sRdrRGBA grey = { 63, 63, 63, 63 };

            searchX = searchXMin;
            DrawGridCross(searchX, searchZ, pColCellHdr, &grey);
            pGridSquare = pColCellHdr->pGrid + searchX + searchZ * gridXDiv;
            GetClosestWaypointInGridSquare(pGridSquare, pPos, ppClosestWaypoint, pMinSqrDist);
        }

        if (validCheck & 0x2) {
            sRdrRGBA grey = { 63, 63, 63, 63 };

            searchX = searchXMax;
            DrawGridCross(searchX, searchZ, pColCellHdr, &grey);
            pGridSquare = pColCellHdr->pGrid + searchX + searchZ * gridXDiv;
            GetClosestWaypointInGridSquare(pGridSquare, pPos, ppClosestWaypoint, pMinSqrDist);
        }
    }

    if (!*ppClosestWaypoint) {
        GetClosestWaypointInSurroundingSquares(searchOffset + 1, gridX, gridZ, pColCellHdr, pPos,
                ppClosestWaypoint, pMinSqrDist);
    }
}

/*
================
TransformColTri

Turns and moves a triangle from the space of its object into the world
================
*/
static void TransformColTri(sColTri *pColTriTrans, sColTri *pColTri, sMat33 *pMat, sVec3 *pvTrans)
{
    s32 i;

    Vec3_MulMat(&pColTriTrans->n, &pColTri->n, pMat);

    for (i = 0; i < 3; i++) {
        Vec3_MulMat(&pColTriTrans->v[i], &pColTri->v[i], pMat);
        Vec3_AddEq(&pColTriTrans->v[i], pvTrans);
        Vec3_MulMat(&pColTriTrans->e[i], &pColTri->e[i], pMat);
        pColTriTrans->el[i] = pColTri->el[i];
    }

    pColTriTrans->d = -Vec3_Dot(&pColTriTrans->n, &pColTriTrans->v[0]);
}

/*
================
TransformColQuad

Turns and moves a quad from the space of its object into the world
================
*/
static void TransformColQuad(sColQuad *pColQuadTrans, sColQuad *pColQuad, sMat33 *pMat, sVec3 *pvTrans)
{
    s32 i;

    Vec3_MulMat(&pColQuadTrans->n, &pColQuad->n, pMat);

    for (i = 0; i < 4; i++) {
        Vec3_MulMat(&pColQuadTrans->v[i], &pColQuad->v[i], pMat);
        Vec3_AddEq(&pColQuadTrans->v[i], pvTrans);
        Vec3_MulMat(&pColQuadTrans->e[i], &pColQuad->e[i], pMat);
        pColQuadTrans->el[i] = pColQuad->el[i];
    }

    pColQuadTrans->d = -Vec3_Dot(&pColQuadTrans->n, &pColQuadTrans->v[0]);
}

/*
================
CollideAABB

Moves a character's box in two steps: first along the ground, which may end at a wall, then down with bCheckFall. A character that
stands on nothing falls 2.7 units faster with each call
================
*/
static void CollideAABB(sColSimpleDynamics *pColAABB, BOOL bCheckFall)
{
    sVec3 vel; // nothing reads it
    BOOL collided = FALSE;

    Vec3_Copy(&vel, &pColAABB->vVelocity);

    if (pColAABB->fSpeed != 0.0f) {
        collided = CollideAABBForwards(pColAABB, 0);
    } else {
        Vec3_Set(&pColAABB->vVelocity, 0.0f, 0.0f, 0.0f);
    }
    Vec3_AddEq(&pColAABB->vNewPos, &pColAABB->vVelocity);
    if (collided) {
        pColAABB->bBlocked = TRUE;
    }

    if (!bCheckFall) {
        return;
    }

    pColAABB->fDownSpeed -= 2.7f;
    Vec3_Set(&pColAABB->vVelocity, 0.0f, pColAABB->fDownSpeed, 0.0f);
    if (CollideAABBDownwards(pColAABB, 0)) {
        pColAABB->fDownSpeed = 0.0f;
    } else {
        pColAABB->bFalling = TRUE;
    }
    Vec3_AddEq(&pColAABB->vNewPos, &pColAABB->vVelocity);
}

/*
================
DrawGridSquare

Draws the outline of a square of the grid, from its corner pVec on
================
*/
static void DrawGridSquare(sVec3 *pVec, f32 size, sRdrRGBA *pColour)
{
    sVec3 v0;
    sVec3 v1;

    Vec3_Copy(&v0, pVec);
    Vec3_Copy(&v1, pVec);

    v1.z += size;
    Dbg_DrawLine(&v0, &v1, pColour);

    v0.x = v1.x + size;
    v0.z = v1.z;
    Dbg_DrawLine(&v0, &v1, pColour);

    v1.x = v0.x;
    v1.z = v0.z - size;
    Dbg_DrawLine(&v0, &v1, pColour);

    v0.x = v1.x - size;
    v0.z = v1.z;
    Dbg_DrawLine(&v0, &v1, pColour);
}

/*
================
DrawGridCross

Draws a cross over a square of the grid, 120 units above the lowest point of the cell
================
*/
static void DrawGridCross(u32 gridX, u32 gridZ, sColCellHdr *pColCellHdr, sRdrRGBA *pColour)
{
    sVec3 squarePos[4];

    squarePos[0].x = pColCellHdr->minExtent.x + gridX * pColCellHdr->gridSize;
    squarePos[0].y = pColCellHdr->minExtent.y + 120.0f;
    squarePos[0].z = pColCellHdr->minExtent.z + gridZ * pColCellHdr->gridSize;

    Vec3_Copy(&squarePos[1], &squarePos[0]);
    Vec3_Copy(&squarePos[2], &squarePos[0]);
    Vec3_Copy(&squarePos[3], &squarePos[0]);

    squarePos[1].z += pColCellHdr->gridSize;

    squarePos[2].z += pColCellHdr->gridSize;
    squarePos[2].x += pColCellHdr->gridSize;

    squarePos[3].x += pColCellHdr->gridSize;

    Dbg_DrawLine(&squarePos[0], &squarePos[2], pColour);
    Dbg_DrawLine(&squarePos[1], &squarePos[3], pColour);
}

/*
================
Col_GetSearchExtents

The squares of the grid that a line touches, as a rectangle: the first and the last column and row. FALSE if it misses the grid
================
*/
static BOOL Col_GetSearchExtents(sVec3 *pPoint0, sVec3 *pPoint1, sColCellHdr *pColCellHdr, u32 *pGridXMin,
        u32 *pGridXMax, u32 *pGridZMin, u32 *pGridZMax)
{
    sGridColInfo gridColInfo;
    sGridColResult gridColResult;

    gridColInfo.x = pColCellHdr->minExtent.x;
    gridColInfo.z = pColCellHdr->minExtent.z;
    gridColInfo.gridSize = pColCellHdr->gridSize;
    gridColInfo.gridW = pColCellHdr->gridXDiv;
    gridColInfo.gridH = pColCellHdr->gridZDiv;

    if (!Col_LineGrid2DIntersect(pPoint0, pPoint1, &gridColInfo, &gridColResult)) {
        return FALSE;
    }

    *pGridXMin = gridColResult.x;
    *pGridZMin = gridColResult.y;

    *pGridXMax = gridColResult.x + gridColResult.gridW;
    *pGridZMax = gridColResult.y + gridColResult.gridH;

    return TRUE;
}

/*
================
ColQuadInGridSquareHit

Whether a ray hits a quad of one square of the grid before it has gone rayLength
================
*/
static BOOL ColQuadInGridSquareHit(sColGridInfo *pGridSquare, sColRay *pColRay, f32 rayLength)
{
    u32 quadNum;
    f32 dist;
    sColQuadInfo **ppQuadRef;

    for (quadNum = 0, ppQuadRef = pGridSquare->ppQuadRefList; quadNum < pGridSquare->numQuadRefs;
            quadNum++, ppQuadRef++) {
        if (Col_RayQuadIntersect(pColRay, &(*ppQuadRef)->colQuad, &dist)) {
            if (dist > 0.0f && dist < rayLength) {
                return TRUE;
            }
        }
    }

    return FALSE;
}

/*
================
ColTriInGridSquareHit

Whether a ray hits a triangle of one square of the grid before it has gone rayLength
================
*/
static BOOL ColTriInGridSquareHit(sColGridInfo *pGridSquare, sColRay *pColRay, f32 rayLength)
{
    u32 triNum;
    f32 dist;
    sColTriInfo **ppTriRef;

    for (triNum = 0, ppTriRef = pGridSquare->ppTriRefList; triNum < pGridSquare->numTriRefs;
            triNum++, ppTriRef++) {
        if (Col_RayTriIntersect(pColRay, &(*ppTriRef)->colTri, &dist)) {
            if (dist > 0.0f && dist < rayLength) {
                return TRUE;
            }
        }
    }

    return FALSE;
}

/*
================
ColClosestQuadInGridSquareHit

The first quad of one square of the grid that a ray hits. If there is one, *pRayLength becomes the distance to it, and ppColQuadInfo,
which may be NULL, gets it
================
*/
static BOOL ColClosestQuadInGridSquareHit(sColGridInfo *pGridSquare, sColRay *pColRay, f32 *pRayLength,
        sColQuadInfo **ppColQuadInfo)
{
    u32 quadNum;
    BOOL hitQuad;
    f32 dist;
    f32 maxDist = *pRayLength;
    sColQuadInfo **ppQuadRef;

    for (quadNum = 0, hitQuad = FALSE, ppQuadRef = pGridSquare->ppQuadRefList; quadNum < pGridSquare->numQuadRefs;
            quadNum++, ppQuadRef++) {
        if (Col_RayQuadIntersect(pColRay, &(*ppQuadRef)->colQuad, &dist)) {
            if (dist > 0.0f && dist < maxDist) {
                maxDist = dist;

                if (ppColQuadInfo) {
                    *ppColQuadInfo = *ppQuadRef;
                }

                hitQuad = TRUE;
            }
        }
    }

    *pRayLength = maxDist;

    return hitQuad;
}

/*
================
ColClosestTriInGridSquareHit

The first triangle of one square of the grid that a ray hits. If there is one, *pRayLength becomes the distance to it, and
ppColTriInfo, which may be NULL, gets it
================
*/
static BOOL ColClosestTriInGridSquareHit(sColGridInfo *pGridSquare, sColRay *pColRay, f32 *pRayLength,
        sColTriInfo **ppColTriInfo)
{
    u32 triNum;
    BOOL hitTri;
    f32 dist;
    f32 maxDist = *pRayLength;
    sColTriInfo **ppTriRef;

    for (triNum = 0, hitTri = FALSE, ppTriRef = pGridSquare->ppTriRefList; triNum < pGridSquare->numTriRefs;
            triNum++, ppTriRef++) {
        if (Col_RayTriIntersect(pColRay, &(*ppTriRef)->colTri, &dist)) {
            if (dist > 0.0f && dist < maxDist) {
                maxDist = dist;

                if (ppColTriInfo) {
                    *ppColTriInfo = *ppTriRef;
                }

                hitTri = TRUE;
            }
        }
    }

    *pRayLength = maxDist;

    return hitTri;
}

/*
================
Col_UpdateDynobCollisionVolume

The box around an object that has turned: pOldColVol is half its size without the turn, pNewColVol becomes the half size of the box
that holds it now
================
*/
void Col_UpdateDynobCollisionVolume(sVec3 *pNewColVol, sVec3 *pOldColVol, sMat33 *pMat)
{
    f32 a;
    f32 b;
    f32 *pMV = (f32 *) pMat;
    f32 Amin[3];
    f32 Amax[3];
    f32 Bmin[3];
    f32 Bmax[3];
    s32 i;
    s32 j;

    Amin[0] = -pOldColVol->x;
    Amin[1] = -pOldColVol->y;
    Amin[2] = -pOldColVol->z;

    Amax[0] = pOldColVol->x;
    Amax[1] = pOldColVol->y;
    Amax[2] = pOldColVol->z;

    Bmin[0] = Bmax[0] = 0.0f;
    Bmin[1] = Bmax[1] = 0.0f;
    Bmin[2] = Bmax[2] = 0.0f;

    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            a = pMV[j * 3 + i] * Amin[j];
            b = pMV[j * 3 + i] * Amax[j];
            if (a < b) {
                Bmin[i] += a;
                Bmax[i] += b;
            } else {
                Bmin[i] += b;
                Bmax[i] += a;
            }
        }
    }

    if (Bmin[0] < 0.0f) {
        Bmin[0] = -Bmin[0];
    }
    if (Bmin[1] < 0.0f) {
        Bmin[1] = -Bmin[1];
    }
    if (Bmin[2] < 0.0f) {
        Bmin[2] = -Bmin[2];
    }

    pNewColVol->x = Bmin[0];
    pNewColVol->y = Bmin[1];
    pNewColVol->z = Bmin[2];
    if (Bmax[0] > pNewColVol->x) {
        pNewColVol->x = Bmax[0];
    }
    if (Bmax[1] > pNewColVol->y) {
        pNewColVol->y = Bmax[1];
    }
    if (Bmax[2] > pNewColVol->z) {
        pNewColVol->z = Bmax[2];
    }
}
