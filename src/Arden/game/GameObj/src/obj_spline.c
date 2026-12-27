// obj_spline.c -- splines: lines through the level along which cameras move

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/maths/inc/maths.h"

#define SPLINE_HEAD_SIZE 16 // our name: a sObjSpline, filled up so that the points behind it are aligned

static sObjSplinePoint *ObjSpline_GetPointData(sObjSpline *pSpline);
static void ObjSpline_Render(sObjGame *pObj);
static BOOL PlaneLineSegmentIntersect(sObjSplinePoint *pPoint0, sObjSplinePoint *pPoint1, sVec3 *pPlaneOrigin,
        sVec3 *pPlaneNormal, sVec3 *pIntersect);

/*
================
ObjSpline_Construct

Prepares a spline after loading: its points move from its own coordinates into those of the level
================
*/
void ObjSpline_Construct(sObjGame *pObj, sObjSpline *pObjSpline, u8 *pGameObjData)
{
    s32 i;
    sObjSplinePoint *pPoint = ObjSpline_GetPointData(pObjSpline);

    pObj->pFnRender = ObjSpline_Render;

    for (i = 0; i < pObjSpline->vertCount; i++, pPoint++) {
        sVec3 transVert;

        Vec3_MulMat(&transVert, &pPoint->pos, &pObj->mat);
        Vec3_Add(&pPoint->pos, &transVert, &pObj->pos);
    }
}

/*
================
Obj_GetNumSplines

Returns how many splines a level has. pGameObjData is its table of objects: a number, and that many addresses
================
*/
u32 Obj_GetNumSplines(u32 *pGameObjData)
{
    u32 *pOffset;
    u32 numGameObjs = *pGameObjData;
    u32 i;
    sObjGame *pObj;
    sObjInteractive *pObjInteractive;
    u32 numOfSplines = 0;

    if (numGameObjs == 0) {
        return 0;
    }

    pOffset = pGameObjData + 1;

    for (i = 0; i < numGameObjs; i++, pOffset++) {
        pObj = (sObjGame *) *pOffset;

        if (pObj->type == OBJ_TYPE_INTERACTIVE) {
            pObjInteractive = pObj->pInfo;

            if (pObjInteractive->subType == OBJ_SUBTYPE_SPLINE) {
                numOfSplines++;
                pObj = NULL; // guess: something is set here that nothing reads. What it was isn't known
            }
        }
    }

    return numOfSplines;
}

/*
================
ObjSpline_GetPosFromDist

Finds the position at a part of the whole spline: dist is 0 at the start and 1 at the end. Returns the number of the point in front of it
================
*/
u32 ObjSpline_GetPosFromDist(sObjSpline *pSpline, f32 dist, sVec3 *pDest)
{
    sObjSplinePoint *pPos1;
    sObjSplinePoint *pPos2;
    sVec3 pPos1Scaled;
    sVec3 pPos2Scaled;
    f32 floatDist;
    u32 offset;
    f32 ratio;

    floatDist = dist * (pSpline->vertCount - 1);
    offset = floatDist;

    if (offset > pSpline->vertCount - 2) {
        offset = pSpline->vertCount - 2;
    }

    pPos1 = ObjSpline_GetPointData(pSpline) + offset;
    pPos2 = pPos1 + 1;

    ratio = floatDist - offset;

    Vec3_ScaleCopy(&pPos1Scaled, &pPos1->pos, 1.0f - ratio);
    Vec3_ScaleCopy(&pPos2Scaled, &pPos2->pos, ratio);
    Vec3_Add(pDest, &pPos1Scaled, &pPos2Scaled);

    return offset;
}

/*
================
ObjSpline_GetNearestPoint

Finds the point of a spline that is nearest to the target, as seen along the spline. Returns its number; pDest can be NULL
================
*/
u32 ObjSpline_GetNearestPoint(sObjSpline *pSpline, sVec3 *pTarget, sVec3 *pDest)
{
    u32 numPtsChecked;
    u32 retVal;
    sVec3 v;
    f32 dp;
    f32 distSq;
    BOOL localMaxFound = FALSE;
    sObjSplinePoint *pPoint;
    sObjSplinePoint *pFirstPoint;

    pFirstPoint = ObjSpline_GetPointData(pSpline);

    pPoint = pFirstPoint;

    Vec3_Sub(&v, pTarget, &pPoint->pos);
    dp = Vec3_Dot(&v, &pPoint->tangent);
    distSq = Vec3_Dot(&v, &v);

    retVal = 0;
    numPtsChecked = 1;
    pPoint++;

    while (numPtsChecked < pSpline->vertCount) {
        // The target is behind this point: go on in large steps
        while (dp <= 0.0f) {
            Vec3_Sub(&v, pTarget, &pPoint->pos);
            dp = Vec3_Dot(&v, &pPoint->tangent);

            numPtsChecked += 10;
            pPoint += 10;

            if (numPtsChecked >= pSpline->vertCount) {
                goto searched;
            }
        }

        // It is in front of it: the next point that it isn't in front of may be the nearest one
        while (dp > 0.0f) {
            Vec3_Sub(&v, pTarget, &pPoint->pos);
            dp = Vec3_Dot(&v, &pPoint->tangent);

            if (dp <= 0.0f) {
                f32 newDistSq = Vec3_Dot(&v, &v); // our name

                if (newDistSq < distSq) {
                    distSq = newDistSq;
                    retVal = numPtsChecked;
                    localMaxFound = TRUE;
                }
            }

            numPtsChecked++;

            if (numPtsChecked >= pSpline->vertCount) {
                f32 newDistSq = Vec3_Dot(&v, &v); // our name

                if (!localMaxFound && newDistSq < distSq) {
                    retVal = pSpline->vertCount - 1;
                }
                goto searched;
            }

            pPoint++;
        }
    }

searched:
    if (pDest) {
        Vec3_Copy(pDest, &pFirstPoint[retVal].pos);
    }

    return retVal;
}

/*
================
ObjSpline_GetNearestPointMinDist

Like ObjSpline_GetNearestPoint, but goes on along the spline until the point is at least minDist away from the target. The height doesn't count.
prevPoint is the point of the last frame: the search goes on to its side
================
*/
u32 ObjSpline_GetNearestPointMinDist(sObjSpline *pSpline, sVec3 *pTarget, sVec3 *pDest, f32 minDist, u32 prevPoint)
{
    u32 numPtsChecked;
    u32 retVal;
    sVec3 v;
    f32 dp;
    f32 distSq;
    BOOL localMaxFound = FALSE;
    sObjSplinePoint *pPoint;
    sObjSplinePoint *pFirstPoint;
    f32 minDistSq;
    s32 newRetVal;
    s32 searchDelta;

    minDistSq = minDist * minDist;
    pFirstPoint = ObjSpline_GetPointData(pSpline);

    pPoint = pFirstPoint;

    Vec3_Sub(&v, pTarget, &pPoint->pos);
    dp = Vec3_Dot(&v, &pPoint->tangent);
    distSq = Vec3_Dot(&v, &v);

    retVal = 0;
    numPtsChecked = 1;
    pPoint++;

    while (numPtsChecked < pSpline->vertCount) {
        // The target is behind this point: go on in large steps
        while (dp <= 0.0f) {
            Vec3_Sub(&v, pTarget, &pPoint->pos);
            dp = Vec3_Dot(&v, &pPoint->tangent);

            numPtsChecked += 10;
            pPoint += 10;

            if (numPtsChecked >= pSpline->vertCount) {
                goto searched;
            }
        }

        // It is in front of it: the next point that it isn't in front of may be the nearest one
        while (dp > 0.0f) {
            Vec3_Sub(&v, pTarget, &pPoint->pos);
            dp = Vec3_Dot(&v, &pPoint->tangent);

            if (dp <= 0.0f) {
                f32 newDistSq = Vec3_Dot(&v, &v); // our name

                if (newDistSq < distSq) {
                    distSq = newDistSq;
                    retVal = numPtsChecked;
                    localMaxFound = TRUE;
                }
            }

            numPtsChecked++;

            if (numPtsChecked >= pSpline->vertCount) {
                f32 newDistSq = Vec3_Dot(&v, &v); // our name

                if (!localMaxFound && newDistSq < distSq) {
                    retVal = pSpline->vertCount - 1;
                }
                goto searched;
            }

            pPoint++;
        }
    }

searched:
    newRetVal = retVal;

    pPoint = pFirstPoint + newRetVal;
    distSq = Math_Sqr(pTarget->x - pPoint->pos.x) + Math_Sqr(pTarget->z - pPoint->pos.z);

    if ((s32) prevPoint < newRetVal) {
        searchDelta = -1;
    } else {
        searchDelta = 1;
    }

    if (distSq < minDistSq) {
        do {
            newRetVal += searchDelta;

            if (newRetVal == pSpline->vertCount || newRetVal == -1) {
                if (retVal == 0) {
                    newRetVal = 0;
                    break;
                }

                // Nothing on this side: try the other one
                searchDelta = -searchDelta;
                newRetVal = retVal + searchDelta;

                pPoint = pFirstPoint + newRetVal;
                distSq = Math_Sqr(pTarget->x - pPoint->pos.x) + Math_Sqr(pTarget->z - pPoint->pos.z);

                while (distSq < minDistSq) {
                    newRetVal += searchDelta;

                    if (newRetVal == pSpline->vertCount || newRetVal == -1) {
                        newRetVal = retVal;
                        break;
                    }

                    pPoint = pFirstPoint + newRetVal;
                    distSq = Math_Sqr(pTarget->x - pPoint->pos.x) + Math_Sqr(pTarget->z - pPoint->pos.z);
                }
                break;
            }

            pPoint = pFirstPoint + newRetVal;
            distSq = Math_Sqr(pTarget->x - pPoint->pos.x) + Math_Sqr(pTarget->z - pPoint->pos.z);
        } while (distSq < minDistSq);
    }

    if (pDest) {
        Vec3_Copy(pDest, &pFirstPoint[newRetVal].pos);
    }

    return newRetVal;
}

/*
================
ObjSpline_GetNearestPointFixedLine

Finds where a plane through the target cuts the spline. The first row of pCameraMat is the direction that the plane faces. Without a cut pDest gets
the end of the spline that is nearer
================
*/
void ObjSpline_GetNearestPointFixedLine(sObjSpline *pSpline, sVec3 *pTarget, sMat33 *pCameraMat, sVec3 *pDest)
{
    u32 numPtsChecked;
    sObjSplinePoint *pPoint;
    sObjSplinePoint *pFirstPoint;
    f32 closestDist = FLT_MAX;
    sVec3 closestIntersect;

    pPoint = ObjSpline_GetPointData(pSpline);
    pFirstPoint = pPoint;

    numPtsChecked = 0;

    while (numPtsChecked < pSpline->vertCount - 1) {
        sVec3 intersect;

        if (PlaneLineSegmentIntersect(pPoint, pPoint + 1, pTarget, (sVec3 *) &pCameraMat->Xx, &intersect)) {
            sVec3 relVec;
            f32 dist; // our name

            // BUG: relVec has no value yet. It should be the place of the cut
            Vec3_SubEq(&relVec, pTarget);
            dist = Vec3_LenAcc(&relVec);

            if (dist < closestDist) {
                Vec3_Copy(&closestIntersect, &intersect);
                closestDist = dist;
            }
        }

        pPoint++;
        numPtsChecked++;
    }

    if (closestDist < FLT_MAX) {
        Vec3_Copy(pDest, &closestIntersect);
    } else {
        sVec3 first;
        sVec3 last;

        Vec3_Sub(&first, pTarget, &pFirstPoint->pos);
        Vec3_Sub(&last, pTarget, &pPoint->pos);

        if (Vec3_LenAcc(&first) < Vec3_LenAcc(&last)) {
            Vec3_Copy(pDest, &pFirstPoint->pos);
        } else {
            Vec3_Copy(pDest, &pPoint->pos);
        }
    }
}

/*
================
ObjSpline_GetNearestPointBehind

Like ObjSpline_GetNearestPointMinDist, but looks for a point that is far enough away on both sides, and takes the one that is less in the direction
of pOrientation. prevPoint isn't used
================
*/
u32 ObjSpline_GetNearestPointBehind(sObjSpline *pSpline, sVec3 *pTarget, sVec3 *pDest, f32 minDist, u32 prevPoint, sVec3 *pOrientation)
{
    u32 numPtsChecked;
    u32 retVal;
    sVec3 v;
    f32 dp;
    f32 distSq;
    f32 distSq1;
    f32 distSq2;
    BOOL localMaxFound = FALSE;
    sObjSplinePoint *pPoint;
    sObjSplinePoint *pPoint1;
    sObjSplinePoint *pPoint2;
    sObjSplinePoint *pFirstPoint;
    f32 minDistSq;
    s32 point1;
    s32 point2;
    sVec3 pointDir1;
    sVec3 pointDir2;

    minDistSq = minDist * minDist;
    pFirstPoint = ObjSpline_GetPointData(pSpline);

    pPoint = pFirstPoint;

    Vec3_Sub(&v, pTarget, &pPoint->pos);
    dp = Vec3_Dot(&v, &pPoint->tangent);
    distSq = Vec3_Dot(&v, &v);

    retVal = 0;
    numPtsChecked = 1;
    pPoint++;

    while (numPtsChecked < pSpline->vertCount) {
        // The target is behind this point: go on in large steps
        while (dp <= 0.0f) {
            Vec3_Sub(&v, pTarget, &pPoint->pos);
            dp = Vec3_Dot(&v, &pPoint->tangent);

            numPtsChecked += 10;
            pPoint += 10;

            if (numPtsChecked >= pSpline->vertCount) {
                goto searched;
            }
        }

        // It is in front of it: the next point that it isn't in front of may be the nearest one
        while (dp > 0.0f) {
            Vec3_Sub(&v, pTarget, &pPoint->pos);
            dp = Vec3_Dot(&v, &pPoint->tangent);

            if (dp <= 0.0f) {
                f32 newDistSq = Vec3_Dot(&v, &v); // our name

                if (newDistSq < distSq) {
                    distSq = newDistSq;
                    retVal = numPtsChecked;
                    localMaxFound = TRUE;
                }
            }

            numPtsChecked++;

            if (numPtsChecked >= pSpline->vertCount) {
                f32 newDistSq = Vec3_Dot(&v, &v); // our name

                if (!localMaxFound && newDistSq < distSq) {
                    retVal = pSpline->vertCount - 1;
                }
                goto searched;
            }

            pPoint++;
        }
    }

searched:
    pPoint = pFirstPoint + retVal;
    distSq = Math_Sqr(pTarget->x - pPoint->pos.x) + Math_Sqr(pTarget->z - pPoint->pos.z);

    if (distSq >= minDistSq) {
        if (pDest) {
            Vec3_Copy(pDest, &pFirstPoint[retVal].pos);
        }

        return retVal;
    }

    pPoint1 = pPoint;
    point1 = retVal;
    distSq1 = distSq;

    while (distSq1 < minDistSq && point1 < pSpline->vertCount - 1) {
        point1++;

        pPoint1 = pFirstPoint + point1;
        distSq1 = Math_Sqr(pTarget->x - pPoint1->pos.x) + Math_Sqr(pTarget->z - pPoint1->pos.z);
    }

    pPoint2 = pPoint;
    point2 = retVal;
    distSq2 = distSq;

    while (distSq2 < minDistSq && point2 > 0) {
        point2--;

        pPoint2 = pFirstPoint + point2;
        distSq2 = Math_Sqr(pTarget->x - pPoint2->pos.x) + Math_Sqr(pTarget->z - pPoint2->pos.z);
    }

    Vec3_Sub(&pointDir1, &pPoint1->pos, pTarget);
    Vec3_NormaliseAcc(&pointDir1);
    Vec3_Sub(&pointDir2, &pPoint2->pos, pTarget);
    Vec3_NormaliseAcc(&pointDir2);

    if (Vec3_Dot(&pointDir1, pOrientation) < Vec3_Dot(&pointDir2, pOrientation)) {
        retVal = point1;
    } else {
        retVal = point2;
    }

    if (pDest) {
        Vec3_Copy(pDest, &pFirstPoint[retVal].pos);
    }

    return retVal;
}

/*
================
ObjSpline_GetPointData

The points of a spline lie behind it
================
*/
static sObjSplinePoint *ObjSpline_GetPointData(sObjSpline *pSpline)
{
    return (sObjSplinePoint *) ((u8 *) pSpline + SPLINE_HEAD_SIZE);
}

/*
================
ObjSpline_Render

Draws a spline for the developers: a white cross at its start, and yellow lines from each tenth point to the next one
================
*/
static void ObjSpline_Render(sObjGame *pObj)
{
    sObjSpline *pSpline = ((sObjInteractive *) pObj->pInfo)->pInfo;
    sObjSplinePoint *pPoint = ObjSpline_GetPointData(pSpline);
    u32 pointNum;
    sRdrRGBA yellow = { 255, 255, 0, 255 };
    sRdrRGBA white = { 255, 255, 255, 255 };

    Dbg_DrawCross(&pPoint->pos, NULL, 5.0f, &white, FALSE);

    for (pointNum = 0; pointNum < pSpline->vertCount - 10; pointNum += 10) {
        Dbg_DrawLine(&pPoint->pos, &(pPoint + 10)->pos, &yellow);
        pPoint += 10;
    }
}

/*
================
PlaneLineSegmentIntersect

Returns whether a plane cuts the line between two points of a spline, and where. The line is taken along the tangent of the first point
================
*/
static BOOL PlaneLineSegmentIntersect(sObjSplinePoint *pPoint0, sObjSplinePoint *pPoint1, sVec3 *pPlaneOrigin,
        sVec3 *pPlaneNormal, sVec3 *pIntersect)
{
    sVec3 dir;
    f32 distance;

    Vec3_Sub(&dir, pPlaneOrigin, &pPoint0->pos);
    distance = Vec3_Dot(&dir, pPlaneNormal);

    if (distance == 0.0f) {
        Vec3_Copy(pIntersect, &pPoint0->pos);
        return TRUE;
    }

    if (distance < 0.0f) {
        Vec3_Sub(&dir, pPlaneOrigin, &pPoint1->pos);
        distance = Vec3_Dot(&dir, pPlaneNormal);

        if (distance == 0.0f) {
            Vec3_Copy(pIntersect, &pPoint1->pos);
            return TRUE;
        }

        if (distance < 0.0f) {
            return FALSE;
        } else {
            f32 planeDist = Vec3_Dot(pPlaneNormal, pPlaneOrigin); // our name
            f32 numer;
            f32 intersectDist;

            numer = Vec3_Dot(pPlaneNormal, &pPoint0->pos) - planeDist;
            intersectDist = -(numer / Vec3_Dot(pPlaneNormal, &pPoint0->tangent));

            Vec3_ScaleCopy(pIntersect, &pPoint0->tangent, intersectDist);
            Vec3_AddEq(pIntersect, &pPoint0->pos);

            return TRUE;
        }
    } else {
        Vec3_Sub(&dir, pPlaneOrigin, &pPoint1->pos);
        distance = Vec3_Dot(&dir, pPlaneNormal);

        if (distance == 0.0f) {
            Vec3_Copy(pIntersect, &pPoint1->pos);
            return TRUE;
        }

        if (distance < 0.0f) {
            f32 planeDist = Vec3_Dot(pPlaneNormal, pPlaneOrigin); // our name
            f32 numer;
            f32 intersectDist;

            numer = Vec3_Dot(pPlaneNormal, &pPoint0->pos) - planeDist;
            intersectDist = -(numer / Vec3_Dot(pPlaneNormal, &pPoint0->tangent));

            Vec3_ScaleCopy(pIntersect, &pPoint0->tangent, intersectDist);
            Vec3_AddEq(pIntersect, &pPoint0->pos);

            return TRUE;
        }

        return FALSE;
    }
}
