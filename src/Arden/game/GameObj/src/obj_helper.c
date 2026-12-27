// obj_helper.c -- the helpers of a level's data, in the older format: places and shapes that the cameras use

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

#define OLD_HELPER_BOX 2 // our name: sObjOldHelper.type

/*
================
ObjOld_HelperConstruct

Prepares a table of helpers after loading: a number, and that many offsets, which become addresses. The y axis of a helper becomes its z axis, and the
z axis the negative y axis
================
*/
void ObjOld_HelperConstruct(u32 *pHelperData)
{
    u32 i;
    u32 *pOffset;
    u32 numHelpers;

    pOffset = pHelperData;
    numHelpers = *pOffset++;

    for (i = 0; i < numHelpers; i++) {
        sObjOldHelper *pHelper; // our name
        sVec3 axis;

        *pOffset = (u32) pHelperData + *pOffset;
        pHelper = (sObjOldHelper *) *pOffset;

        Vec3_Copy(&axis, (sVec3 *) &pHelper->mat.Yx);
        Vec3_Copy((sVec3 *) &pHelper->mat.Yx, (sVec3 *) &pHelper->mat.Zx);
        Vec3_ScaleCopy((sVec3 *) &pHelper->mat.Zx, &axis, -1.0f);

        pOffset++;
    }
}

/*
================
ObjOld_GetNumHelpers
================
*/
u32 ObjOld_GetNumHelpers(u32 *pHelperData)
{
    if (!pHelperData) {
        return 0;
    }

    return *pHelperData;
}

/*
================
ObjOld_GetHelper

A number behind the last helper gives the last one. Returns NULL if there is no table
================
*/
sObjOldHelper *ObjOld_GetHelper(u32 *pHelperData, u32 index)
{
    u32 numHelpers;
    sObjOldHelper **ppHelper;

    if (!pHelperData) {
        return NULL;
    }

    numHelpers = *pHelperData;

    index = MIN(index, numHelpers - 1);

    ppHelper = (sObjOldHelper **) (pHelperData + 1);
    ppHelper += index;

    return *ppHelper;
}

/*
================
ObjOld_HelperGetFixedPointInBox

Goes backwards from the target along the z axis of a matrix until the height of the box, and moves the point into the box. pCamera gets it. Returns 0
if the helper isn't a box or the axis is level, otherwise a mask: found, and for x and z whether the point was inside
================
*/
u32 ObjOld_HelperGetFixedPointInBox(sObjOldHelper *pBox, sMat33 *pMat, sVec3 *pTarget, sVec3 *pCamera)
{
    f32 lineDist;
    sVec3 planeNormal = { 0.0f, 1.0f, 0.0f };
    f32 planeDistance = pBox->pos.y - pTarget->y;
    f32 numer;
    f32 denom;
    sVec3 lineNormal;
    sVec3 dest;
    f32 halfWidth;
    f32 halfLength;
    u32 retVal;

    if (pBox->type != OLD_HELPER_BOX) {
        return 0;
    }

    Vec3_ScaleCopy(&lineNormal, (sVec3 *) &pMat->Zx, -1.0f);
    denom = Vec3_Dot(&lineNormal, &planeNormal);

    if (denom == 0.0f) {
        return 0;
    }

    numer = planeDistance - Vec3_Dot(pTarget, &planeNormal);
    lineDist = numer / denom;

    Vec3_ScaleCopy(&dest, &lineNormal, lineDist);
    Vec3_AddEq(&dest, pTarget);

    halfWidth = pBox->params.box.width * 0.5f;
    halfLength = pBox->params.box.length * 0.5f;

    retVal = FIXED_POINT_FOUND;

    if (dest.x < pBox->pos.x - halfWidth) {
        dest.x = pBox->pos.x - halfWidth;
    } else if (dest.x > pBox->pos.x + halfWidth) {
        dest.x = pBox->pos.x + halfWidth;
    } else {
        retVal |= FIXED_POINT_INSIDE_X;
    }

    if (dest.z < pBox->pos.z - halfLength) {
        dest.z = pBox->pos.z - halfLength;
    } else if (dest.z > pBox->pos.z + halfLength) {
        dest.z = pBox->pos.z + halfLength;
    } else {
        retVal |= FIXED_POINT_INSIDE_Z;
    }

    Vec3_Copy(pCamera, &dest);

    return retVal;
}
