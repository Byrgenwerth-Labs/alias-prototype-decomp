// obj_oldlight.c -- the lights of a level's data, in the older format that has them in a table of their own

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/timer/inc/timer.h"

/*
================
ObjOld_LightConstruct

Prepares a table of lights after loading: a number, and that many offsets, which become addresses. The y axis of a light becomes its z axis, and the
z axis the negative y axis. A light that flickers starts dark
================
*/
void ObjOld_LightConstruct(u32 *pLightData)
{
    u32 i;
    u32 *pOffset;
    u32 numLights;

    pOffset = pLightData;
    numLights = *pOffset++;

    for (i = 0; i < numLights; i++, pOffset++) {
        sObjOldLight *pLight; // our name
        sVec3 axis;

        *pOffset = (u32) pLightData + *pOffset;
        pLight = (sObjOldLight *) *pOffset;

        Vec3_Copy(&axis, (sVec3 *) &pLight->mat.Yx);
        Vec3_Copy((sVec3 *) &pLight->mat.Yx, (sVec3 *) &pLight->mat.Zx);
        Vec3_ScaleCopy((sVec3 *) &pLight->mat.Zx, &axis, -1.0f);

        if (pLight->flickerRate > 0) {
            pLight->prevUpdateTime = Timer_GetTime();
            pLight->intensityDelta = 1.0f / (pLight->flickerRate * 2);
            pLight->intensity = 0.0f;
        }
    }
}

/*
================
ObjOld_GetNumLights
================
*/
u32 ObjOld_GetNumLights(u32 *pLightData)
{
    if (!pLightData) {
        return 0;
    }

    return *pLightData;
}

/*
================
ObjOld_GetLight

A number behind the last light gives the last one. Returns NULL if there is no table
================
*/
sObjOldLight *ObjOld_GetLight(u32 *pLightData, u32 index)
{
    u32 numLights;
    sObjOldLight **ppLight;

    if (!pLightData) {
        return NULL;
    }

    numLights = *pLightData;

    index = MIN(index, numLights - 1);

    ppLight = (sObjOldLight **) (pLightData + 1);
    ppLight += index;

    return *ppLight;
}
