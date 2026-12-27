// obj_oldcamera.c -- the cameras of a level's data, in the older format that has them in a table of their own

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

/*
================
ObjOld_CameraConstruct

Prepares a table of cameras after loading: a number, and that many offsets, which become addresses. The y axis of a camera becomes its z axis, and the
z axis the negative y axis
================
*/
void ObjOld_CameraConstruct(u32 *pCameraData)
{
    u32 i;
    u32 *pOffset;
    u32 numCameras;

    pOffset = pCameraData;
    numCameras = *pOffset++;

    for (i = 0; i < numCameras; i++) {
        sObjOldCamera *pCamera; // our name
        sVec3 axis;

        *pOffset = (u32) pCameraData + *pOffset;
        pCamera = (sObjOldCamera *) *pOffset;

        Vec3_Copy(&axis, (sVec3 *) &pCamera->mat.Yx);
        Vec3_Copy((sVec3 *) &pCamera->mat.Yx, (sVec3 *) &pCamera->mat.Zx);
        Vec3_ScaleCopy((sVec3 *) &pCamera->mat.Zx, &axis, -1.0f);

        pOffset++;
    }
}

/*
================
ObjOld_GetNumCameras
================
*/
u32 ObjOld_GetNumCameras(u32 *pCameraData)
{
    if (!pCameraData) {
        return 0;
    }

    return *pCameraData;
}

/*
================
ObjOld_GetCamera

A number behind the last camera gives the last one. Returns NULL if there is no table
================
*/
sObjOldCamera *ObjOld_GetCamera(u32 *pCameraData, u32 index)
{
    u32 numCameras;
    sObjOldCamera **ppCamera;

    if (!pCameraData) {
        return NULL;
    }

    numCameras = *pCameraData;

    index = MIN(index, numCameras - 1);

    ppCamera = (sObjOldCamera **) (pCameraData + 1);
    ppCamera += index;

    return *ppCamera;
}
