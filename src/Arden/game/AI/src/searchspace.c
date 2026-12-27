// searchspace.c -- the waypoints that characters find their way with: the ones of the level, in search spaces, and those around its objects

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Arden/game/GameObj/inc/obj_game.h"
#include "Arden/game/GameObj/inc/obj_object.h"
#include "Core/game/maths/inc/maths.h"

static void SetupObjectWaypointConnections(PtrWaypoint pCurrent, PtrWaypoint pWaypoints,
        s32 kiNumObjectWaypoints);

s32 giNumObjectSearchSpaceData = 0;
s32 giNumObjectWaypoints = 0;
sSearchSpace gObjectSearchSpace = { SEARCHSPACE_TYPE_OBJECT, NULL, 0 };
static PtrSearchSpace gpAreaSearchSpace = NULL;
static u32 giNumAreaSearchSpaces = 0;
sObjectSearchSpace gObjectSearchSpaceData[128];
sWaypoint gObjectWaypoints[512];

/*
================
SearchSpace_Load

Loads the waypoints of a level
================
*/
void SearchSpace_Load(char *pFilename)
{
    u8 *pData = Res_Load(pFilename, NULL, "WaypointFile"); // our name

    SearchSpace_Construct(pData);
}

/*
================
SearchSpace_Construct

The file has the number of search spaces, the search spaces, and for each one its waypoints with the offsets of all their neighbours behind
them. The offsets become addresses, and each waypoint gets its part of one array of neighbours
================
*/
void SearchSpace_Construct(u8 *pData)
{
    u32 i;
    u32 j;
    u32 k;
    u32 iNumSearchSpaces;
    PtrSearchSpace pSearchSpaces;
    PtrSearchSpace pCurrentSearchSpace;
    PtrWaypoint pWaypoints;
    PtrWaypoint *ppCurrentConnection;
    u32 iTotalNumConnections = 0;
    u32 *pConnections;

    iNumSearchSpaces = *(u32 *) pData;
    pSearchSpaces = (PtrSearchSpace) (pData + sizeof(u32));

    pCurrentSearchSpace = pSearchSpaces;
    for (i = 0; i < iNumSearchSpaces; i++, pCurrentSearchSpace++) {
        pCurrentSearchSpace->pWaypoints = (PtrWaypoint) (pData + (u32) pCurrentSearchSpace->pWaypoints);
    }

    pCurrentSearchSpace = pSearchSpaces;
    for (i = 0; i < iNumSearchSpaces; i++, pCurrentSearchSpace++) {
        pWaypoints = pCurrentSearchSpace->pWaypoints;

        for (j = 0; j < pCurrentSearchSpace->iNumWaypoints; j++, pWaypoints++) {
            iTotalNumConnections += pWaypoints->iNumConnected;
        }
    }

    ppCurrentConnection = Mem_Malloc(iTotalNumConnections * sizeof(PtrWaypoint), "Waypoint Connections");

    pCurrentSearchSpace = pSearchSpaces;
    for (i = 0; i < iNumSearchSpaces; i++, pCurrentSearchSpace++) {
        pWaypoints = pCurrentSearchSpace->pWaypoints;
        pConnections = (u32 *) &pWaypoints[pCurrentSearchSpace->iNumWaypoints];

        for (j = 0; j < pCurrentSearchSpace->iNumWaypoints; j++, pWaypoints++) {
            pWaypoints->ppConnections = ppCurrentConnection;

            for (k = 0; k < pWaypoints->iNumConnected; k++, pConnections++, ppCurrentConnection++) {
                pWaypoints->ppConnections[k] = (PtrWaypoint) (pData + *pConnections);
            }
        }
    }

    giNumAreaSearchSpaces = iNumSearchSpaces;
    gpAreaSearchSpace = pSearchSpaces;
}

/*
================
SearchSpace_Draw

For testing: draws each waypoint as a cross, with lines to its neighbours
================
*/
void SearchSpace_Draw(PtrSearchSpace pSearchSpace)
{
    u32 i;
    u32 j;
    sRdrRGBA col2 = { 255, 0, 0, 255 };
    sRdrRGBA col1 = { 128, 0, 128, 255 };
    PtrWaypoint pWaypoints = pSearchSpace->pWaypoints;
    u32 kiNumWaypoints = pSearchSpace->iNumWaypoints;

    for (i = 0; i < kiNumWaypoints; i++, pWaypoints++) {
        Dbg_DrawCross(&pWaypoints->pos, NULL, 20.0f, &col1, 0);

        for (j = 0; j < pWaypoints->iNumConnected; j++) {
            Dbg_DrawLine(&pWaypoints->pos, &pWaypoints->ppConnections[j]->pos, &col2);
        }
    }
}

/*
================
SearchSpace_DrawPath

Does nothing
================
*/
void SearchSpace_DrawPath(void)
{
}

/*
================
SearchSpace_GetClosestWaypoint

Returns the waypoint with the smallest distance to pPos, walls or not. NULL if the search space has none
================
*/
PtrWaypoint SearchSpace_GetClosestWaypoint(PtrSearchSpace pSearchSpace, sVec3 *pPos)
{
    u32 i;
    f32 fClosestDistance = FLT_MAX;
    f32 fDistance = 0.0f; // guess: the 0. The debug info shows only that it has a start value
    PtrWaypoint pClosest = NULL;
    sVec3 testVec = { 0.0f, 0.0f, 0.0f };
    PtrWaypoint pWaypoints = pSearchSpace->pWaypoints;
    u32 kiNumWaypoints = pSearchSpace->iNumWaypoints;

    for (i = 0; i < kiNumWaypoints; i++) {
        Vec3_Sub(&testVec, &pWaypoints[i].pos, pPos);
        fDistance = Vec3_LenSquared(&testVec);

        if (fDistance < fClosestDistance) {
            fClosestDistance = fDistance;
            pClosest = &pWaypoints[i];
        }
    }

    return pClosest;
}

/*
================
SearchSpace_GetClosestWaypointInCell
================
*/
PtrWaypoint SearchSpace_GetClosestWaypointInCell(sCell *pCell, sVec3 *pPos)
{
    PtrWaypoint pWaypoint = Col_FindClosestWaypoint(pCell, pPos); // our name

    return pWaypoint;
}

/*
================
SearchSpace_Get

Returns the first search space of the level. SearchSpace_GetNumber tells how many there are
================
*/
PtrSearchSpace SearchSpace_Get(void)
{
    return gpAreaSearchSpace;
}

/*
================
SearchSpace_GetNumber
================
*/
u32 SearchSpace_GetNumber(void)
{
    return giNumAreaSearchSpaces;
}

/*
================
SearchSpace_GetWaypoint

Not written: always returns NULL
================
*/
PtrWaypoint SearchSpace_GetWaypoint(u32 index)
{
    return NULL;
}

/*
================
SetupObjectSearchSpace

Makes a search space of waypoints around the objects of the level: four for each one that characters run into, 50 units outside its corners
================
*/
void SetupObjectSearchSpace(void)
{
    s32 i;
    s32 j;
    s32 kNumObjects = ObjActive_GetNumActiveObj();

    for (i = 0; i < kNumObjects; i++) {
        sObjGame *pObj = ObjActive_GetGameObj(i);
        sObjObject *pObjObject;
        sVec3 vec;
        sVec3 verts[4];
        f32 fLength; // our name

        gObjectSearchSpaceData[i].bCollidable = Obj_IsObject(pObj)
                && ((sObjObject *) ((sObjInteractive *) pObj->pInfo)->pInfo)->pColInfo != NULL;

        if (gObjectSearchSpaceData[i].bCollidable) {
            giNumObjectSearchSpaceData++;

            pObjObject = ((sObjInteractive *) pObj->pInfo)->pInfo;

            Vec3_Copy(&verts[0], &pObjObject->collisionVolPos);
            verts[0].x += pObjObject->collisionVol.x;
            verts[0].z += pObjObject->collisionVol.z;

            Vec3_Copy(&verts[1], &pObjObject->collisionVolPos);
            verts[1].x -= pObjObject->collisionVol.x;
            verts[1].z += pObjObject->collisionVol.z;

            Vec3_Copy(&verts[2], &pObjObject->collisionVolPos);
            verts[2].x -= pObjObject->collisionVol.x;
            verts[2].z -= pObjObject->collisionVol.z;

            Vec3_Copy(&verts[3], &pObjObject->collisionVolPos);
            verts[3].x += pObjObject->collisionVol.x;
            verts[3].z -= pObjObject->collisionVol.z;

            for (j = 0; j < 4; j++) {
                Vec3_MulMat(&vec, &verts[j], &pObj->mat);
                Vec3_Sub(&vec, &vec, &pObjObject->collisionVolPos);
                fLength = Vec3_Norm(&vec);
                Vec3_Scale(&vec, fLength + 50.0f);

                // BUG: Vec3_Add adds the object's height once more
                vec.y = pObj->pos.y + 20.0f;

                Vec3_Add(&gObjectWaypoints[giNumObjectWaypoints].pos, &pObj->pos, &vec);

                gObjectSearchSpaceData[i].objectWaypoints[j] = &gObjectWaypoints[giNumObjectWaypoints];
                giNumObjectWaypoints++;
            }
        }
    }

    for (i = 0; i < giNumObjectWaypoints; i++) {
        PtrWaypoint pCurrent = &gObjectWaypoints[i]; // our name

        SetupObjectWaypointConnections(pCurrent, gObjectWaypoints, giNumObjectWaypoints);
    }

    gObjectSearchSpace.iNumWaypoints = giNumObjectWaypoints;
    gObjectSearchSpace.pWaypoints = gObjectWaypoints;
}

/*
================
SearchSpace_GetAgentSearchSpace

Returns the search space with the nearest waypoint that pObj can see, or NULL if it sees none
================
*/
PtrSearchSpace SearchSpace_GetAgentSearchSpace(sObjGame *pObj)
{
    PtrSearchSpace pSearchSpace;
    PtrSearchSpace pBelongs = NULL;
    PtrWaypoint pClosest = NULL;
    f32 fDistance;
    f32 fMinDistance = FLT_MAX;
    u32 i;

    for (i = 0; i < giNumAreaSearchSpaces; i++) {
        pSearchSpace = &gpAreaSearchSpace[i];

        fDistance = SearchSpace_GetVisibleWaypointDistance(pObj, pSearchSpace, &pClosest);

        if (pClosest && fDistance < fMinDistance) {
            fMinDistance = fDistance;
            pBelongs = pSearchSpace;
        }
    }

    return pBelongs;
}

/*
================
SearchSpace_GetVisibleWaypointDistance

*ppWaypoint becomes the nearest waypoint that pObj can see and that isn't more than 150 units higher or lower, or NULL
================
*/
f32 SearchSpace_GetVisibleWaypointDistance(sObjGame *pObj, PtrSearchSpace pSearchSpace, PtrWaypoint *ppWaypoint)
{
    s32 i;
    sCell *pCell = pObj->pCell;
    PtrWaypoint pWaypoints = pSearchSpace->pWaypoints;
    PtrWaypoint pClosest = NULL;
    s32 kiNumWaypoints = pSearchSpace->iNumWaypoints;
    f32 fDistance = FLT_MAX;
    f32 fMinDistance = FLT_MAX;
    sVec3 offset = { 0.0f, 20.0f, 0.0f };
    sVec3 pos;
    sVec3 diff;
    f32 heightDiff;

    Vec3_Add(&pos, &pObj->pos, &offset);

    for (i = 0; i < kiNumWaypoints; i++) {
        heightDiff = pWaypoints[i].pos.y - pos.y;

        if (heightDiff > 150.0f || heightDiff < -150.0f) {
            continue;
        }

        if (Col_LineOfSightBlocked(pCell, &pos, &pWaypoints[i].pos)) {
            continue;
        }

        Vec3_Sub(&diff, &pos, &pWaypoints[i].pos);
        fDistance = Vec3_LenAcc(&diff);

        if (fDistance < fMinDistance) {
            fMinDistance = fDistance;
            pClosest = &pWaypoints[i];
        }
    }

    *ppWaypoint = pClosest;

    // BUG: this is the distance of the last waypoint that was looked at, not that of the nearest one
    return fDistance;
}

/*
================
CheckObjectDistanceAndCollision

Tells whether nobody can walk from pSrc to pDst: they are further apart than kfDistanceCheck, or a simple object stands between them
================
*/
static BOOL CheckObjectDistanceAndCollision(sVec3 *pSrc, sVec3 *pDst, f32 kfDistanceCheck)
{
    s32 i;
    sColRay ray;
    sColOBB objCol;
    sObjGame *pObj;
    sObjObject *pObjObject;
    s32 kiNumObjects = ObjActive_GetNumActiveObj();
    f32 fDistance = 0.0f;
    BOOL bCollision = FALSE;
    f32 fLength; // our name

    Vec3_Sub(&ray.n, pDst, pSrc);
    Vec3_Copy(&ray.o, pSrc);
    fLength = Vec3_Norm(&ray.n);

    if (fLength > kfDistanceCheck) {
        return TRUE;
    }

    for (i = 0; i < kiNumObjects; i++) {
        pObj = ObjActive_GetGameObj(i);

        if (Obj_IsSimpleObject(pObj)) {
            pObjObject = ((sObjInteractive *) pObj->pInfo)->pInfo;

            Vec3_Add(&objCol.pos, &pObj->pos, &pObjObject->collisionVolPos);
            Vec3_Copy(&objCol.h, &pObjObject->collisionVol);
            Mat33_Copy(&objCol.axes, &pObj->mat);

            if (Col_RayOBBIntersect(&ray, &objCol, &fDistance) && fDistance < fLength) {
                bCollision = TRUE;
            }
        }
    }

    return bCollision;
}

/*
================
SetupObjectWaypointConnections

Makes all waypoints that can be reached from pCurrent within 200 units its neighbours
================
*/
static void SetupObjectWaypointConnections(PtrWaypoint pCurrent, PtrWaypoint pWaypoints, s32 kiNumObjectWaypoints)
{
    s32 i;
    sWaypoint *pConnections[64];
    s32 iNumberOfConnections = 0;

    for (i = 0; i < kiNumObjectWaypoints; i++) {
        if (&pWaypoints[i] == pCurrent) {
            continue;
        }

        if (CheckObjectDistanceAndCollision(&pCurrent->pos, &pWaypoints[i].pos, 200.0f)) {
            continue;
        }

        pConnections[iNumberOfConnections] = &pWaypoints[i];
        iNumberOfConnections++;
    }

    if (iNumberOfConnections != 0) {
        pCurrent->ppConnections = Mem_Malloc(iNumberOfConnections * sizeof(PtrWaypoint), "Object Waypoints");
        memcpy(pCurrent->ppConnections, pConnections, iNumberOfConnections * sizeof(PtrWaypoint));
        pCurrent->iNumConnected = iNumberOfConnections;
    }
}
