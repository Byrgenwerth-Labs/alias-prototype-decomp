// pathmanager.c -- the paths of the characters: up to 16 at a time, each a list of up to 64 points

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

static PtrPathNode PathManager_FindLastVisibleNode(sObjGame *pObj, PtrPathNode pStart);
static s32 PathManager_GetIndex(PtrPathNode pNode);
static EPathState PathManager_DoGeometryFindPath(sObjGame *pObj, PtrSearchSpace pSearchSpace, sVec3 *pDesiredPos,
        PtrPathNode *ppPath);
static EPathState PathManager_DoObjectFindPath(sObjGame *pObj, PtrSearchSpace pSearchSpace, sVec3 *pDesiredPos,
        PtrPathNode *ppPath);
static EPathState PathManager_FindPath(sObjGame *pObj, PtrSearchSpace pSearchSpace, sVec3 *pDesiredPos,
        PtrPathNode *ppPath);

static s32 giCurrentPathIndex = -1;
static sPathManager gPathManager;

#define MAX_PATHS 16 // our name

/*
================
PathManager_Init

Makes all paths free
================
*/
void PathManager_Init(void)
{
    s32 i;
    s32 j;

    giCurrentPathIndex = -1;

    for (i = 0; i < MAX_PATHS; i++) {
        for (j = 0; j < 64; j++) {
            // BUG: both have only 16 elements. What is written behind bFree makes every iNextNode 1 again, until PathManager_ResetMemory
            gPathManager.iNextNode[j] = 0;
            gPathManager.bFree[j] = TRUE;
        }
    }
}

/*
================
PathManager_Term
================
*/
void PathManager_Term(void)
{
    PathManager_Init();
}

/*
================
PathManager_RequestPath

Looks for a way from the object to pDesiredPos. *ppPath becomes the first point of the path. It belongs to the caller until
PathManager_DeletePath; it stays as it was if the object can walk straight to the position
================
*/
EPathState PathManager_RequestPath(sObjGame *pObjGame, PtrSearchSpace pSearchSpace, sVec3 *pDesiredPos, PtrPathNode *ppPath)
{
    EPathState eSuccess = PATH_STATE_FAIL;

    if (!pSearchSpace || !pDesiredPos) {
        return PATH_STATE_FAIL;
    }

    if (pSearchSpace->eType == SEARCHSPACE_TYPE_GEOMETRY) {
        eSuccess = PathManager_DoGeometryFindPath(pObjGame, pSearchSpace, pDesiredPos, ppPath);
    } else if (pSearchSpace->eType == SEARCHSPACE_TYPE_OBJECT) {
        eSuccess = PathManager_DoObjectFindPath(pObjGame, pSearchSpace, pDesiredPos, ppPath);
    }

    return eSuccess;
}

/*
================
PathManager_ConstructPath

Makes the current path from the result of AStar_FindPath, which leads from the end to the start, and returns its first point
================
*/
PtrPathNode PathManager_ConstructPath(PtrAStarNode pNode)
{
    PtrAStarNode pIter = pNode;
    PtrPathNode pHead = NULL;
    PtrPathNode pTail = NULL;

    while (pIter) {
        pHead = PathManager_CreateNode();
        pHead->pPos = &pIter->pWaypoint->pos;
        pHead->pNext = pTail;

        pIter = pIter->pParent;
        pTail = pHead;
    }

    return pHead;
}

/*
================
PathManager_FixPath

Leaves out the points of a path that the object can cut short
================
*/
void PathManager_FixPath(sObjGame *pObj, PtrPathNode *ppPath)
{
    PtrPathNode pCurrent;
    PtrPathNode pPath = *ppPath;
    sVec3 curPos = { pObj->pos.x, pObj->pos.y, pObj->pos.z };

    pCurrent = PathManager_FindLastVisibleNode(pObj, pPath);

    while (pCurrent) {
        pPath->pNext = pCurrent->pNext;
        pPath->pPos = pCurrent->pPos;

        Vec3_Copy(&curPos, pPath->pPos);

        pCurrent = PathManager_FindLastVisibleNode(pObj, pPath->pNext);

        if (pPath->pNext) {
            pPath = pPath->pNext;
        }
    }
}

/*
================
PathManager_CreateNode

Takes the next free point of the current path. Nothing checks whether one is left
================
*/
PtrPathNode PathManager_CreateNode(void)
{
    PtrPathNode pNode = &gPathManager.paths[giCurrentPathIndex][gPathManager.iNextNode[giCurrentPathIndex]];

    gPathManager.iNextNode[giCurrentPathIndex]++;

    pNode->pPos = NULL;
    pNode->pNext = NULL;

    return pNode;
}

/*
================
PathManager_DeletePathNode

Does nothing: points are only given back with their whole path
================
*/
void PathManager_DeletePathNode(PtrPathNode pNode)
{
}

/*
================
PathManager_DeletePath

Makes the path that the point belongs to free again
================
*/
void PathManager_DeletePath(PtrPathNode pNode)
{
    s32 iIndex;

    if (!pNode) {
        return;
    }

    iIndex = PathManager_GetIndex(pNode);

    if (iIndex < 0) {
        return;
    }

    gPathManager.iNextNode[iIndex] = 0;
    gPathManager.bFree[iIndex] = TRUE;
}

/*
================
PathManager_FindPreviousNode

Returns the point before pNode, or NULL if it is the first one of its path
================
*/
PtrPathNode PathManager_FindPreviousNode(PtrPathNode pNode)
{
    s32 iIndex = PathManager_GetIndex(pNode); // our name
    PtrPathNode pPrevious = pNode - 1;

    if (pPrevious < gPathManager.paths[iIndex]) {
        return NULL;
    }

    return pPrevious;
}

/*
================
PathManager_GetLastNode

Returns the last point of the path that pNode belongs to, or NULL if it has none
================
*/
PtrPathNode PathManager_GetLastNode(PtrPathNode pNode)
{
    s32 iIndex = PathManager_GetIndex(pNode);

    if (iIndex < 0) {
        return NULL;
    }

    if (gPathManager.iNextNode[iIndex] == 0) {
        return NULL;
    }

    return &gPathManager.paths[iIndex][gPathManager.iNextNode[iIndex] - 1];
}

/*
================
PathManager_DeletePathFromNode

Makes pNode the last point of its path
================
*/
void PathManager_DeletePathFromNode(PtrPathNode pNode)
{
    s32 iIndex = PathManager_GetIndex(pNode);
    s32 iNode; // our name

    if (iIndex >= 0) {
        iNode = pNode - gPathManager.paths[iIndex];

        gPathManager.iNextNode[iIndex] = iNode + 1;
    }
}

/*
================
PathManager_FindLastVisibleNode

Returns the last point of the path that the object can walk to straight, counted from pStart and up to the first one that it can't reach.
That is pStart itself if none can be reached
================
*/
static PtrPathNode PathManager_FindLastVisibleNode(sObjGame *pObj, PtrPathNode pStart)
{
    PtrPathNode pCurrent = pStart;
    PtrPathNode pLastNode = pStart;
    sVec3 testPos = { 0.0f, 0.0f, 0.0f };

    while (pCurrent) {
        Vec3_Copy(&testPos, pCurrent->pPos);

        if (ObjCharacterNPC_CanMoveToPoint(pObj, &testPos, 30.0f)) {
            pLastNode = pCurrent;
        } else {
            return pLastNode;
        }

        pCurrent = pCurrent->pNext;
    }

    return pLastNode;
}

/*
================
PathManager_CheckPathAvailability

Returns the number of a free path, or -1 if there is none
================
*/
static s32 PathManager_CheckPathAvailability(void)
{
    u32 i;

    for (i = 0; i < MAX_PATHS; i++) {
        if (gPathManager.bFree[i]) {
            return i;
        }
    }

    return -1;
}

/*
================
PathManager_ResetMemory

Makes the path empty, and the memory of the search with it
================
*/
static void PathManager_ResetMemory(s32 iPathIndex)
{
    if (gPathManager.iNextNode[iPathIndex] != 0) {
        gPathManager.iNextNode[iPathIndex] = 0;
    }

    AStar_ResetMemory();
    Queue_ResetMemory();
}

/*
================
PathManager_GetIndex

Returns the number of the path that the point belongs to, or -1 if it stands in front of all of them
================
*/
static s32 PathManager_GetIndex(PtrPathNode pNode)
{
    s32 i;

    for (i = MAX_PATHS - 1; i >= 0; i--) {
        if (pNode >= gPathManager.paths[i]) {
            return i;
        }
    }

    return -1;
}

/*
================
PathManager_DoGeometryFindPath

Looks for a path only if the object can't walk straight to the position
================
*/
static EPathState PathManager_DoGeometryFindPath(sObjGame *pObj, PtrSearchSpace pSearchSpace, sVec3 *pDesiredPos,
        PtrPathNode *ppPath)
{
    if (ObjCharacterNPC_CanMoveToPoint(pObj, pDesiredPos, 30.0f)) {
        return PATH_STATE_SUCCEEDED;
    }

    return PathManager_FindPath(pObj, pSearchSpace, pDesiredPos, ppPath);
}

/*
================
PathManager_DoObjectFindPath

Looks for a path only if an object stands between pObj and the position
================
*/
static EPathState PathManager_DoObjectFindPath(sObjGame *pObj, PtrSearchSpace pSearchSpace, sVec3 *pDesiredPos,
        PtrPathNode *ppPath)
{
    if (!AgentUtil_PickClosestObjectOnVector(&pObj->pos, pDesiredPos)) {
        return PATH_STATE_SUCCEEDED;
    }

    return PathManager_FindPath(pObj, pSearchSpace, pDesiredPos, ppPath);
}

/*
================
PathManager_FindPath

Searches with A* and keeps the result in a free path. Fails if none is free
================
*/
static EPathState PathManager_FindPath(sObjGame *pObj, PtrSearchSpace pSearchSpace, sVec3 *pDesiredPos,
        PtrPathNode *ppPath)
{
    EPathState ePathStatus = PATH_STATE_FAIL;
    PtrAStarNode pPath = NULL;

    giCurrentPathIndex = PathManager_CheckPathAvailability();

    if (giCurrentPathIndex >= 0) {
        PathManager_ResetMemory(giCurrentPathIndex);

        ePathStatus = AStar_FindPath(pObj, pSearchSpace, pDesiredPos, &pPath);

        if (ePathStatus == PATH_STATE_SUCCEEDED) {
            *ppPath = PathManager_ConstructPath(pPath);

            if (*ppPath) {
                gPathManager.bFree[giCurrentPathIndex] = FALSE;
            }
        }
    }

    return ePathStatus;
}
