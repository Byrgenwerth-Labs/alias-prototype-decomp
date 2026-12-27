// ps2_rdr_cull.c -- leaves out what the camera doesn't see

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

/*
================
Rdr_SphereViewConeReject

Returns 1 if the camera sees nothing of a sphere, else 0. Then *pClip gets TRUE if the sphere reaches beyond what the graphics chip can draw, so that
its triangles have to be cut off, else FALSE
================
*/
u32 Rdr_SphereViewConeReject(sVec3 *pPos, f32 radius, BOOL *pClip)
{
    f32 zDot;
    float minxDot;
    float maxxDot;
    float minyDot;
    float maxyDot;
    sVec3 camRel;
    sVec3 *pVCPlanes;

    pVCPlanes = gpCamera->aVCPlanes;

    Vec3_Sub(&camRel, pPos, &gpCamera->pos);

    zDot = Vec3_Dot(&camRel, &pVCPlanes[0]);
    minxDot = Vec3_Dot(&camRel, &pVCPlanes[2]);
    maxxDot = Vec3_Dot(&camRel, &pVCPlanes[3]);
    minyDot = Vec3_Dot(&camRel, &pVCPlanes[4]);
    maxyDot = Vec3_Dot(&camRel, &pVCPlanes[5]);

    if (zDot + radius < gpCamera->projInfo.minViewZ
            || zDot - radius > gpCamera->projInfo.maxViewZ
            || minxDot < -radius
            || maxxDot < -radius
            || minyDot < -radius
            || maxyDot < -radius) {
        return 1;
    }

    pVCPlanes = gpCamera->aVCPlanesGB;

    minxDot = Vec3_Dot(&camRel, &pVCPlanes[2]);
    maxxDot = Vec3_Dot(&camRel, &pVCPlanes[3]);
    minyDot = Vec3_Dot(&camRel, &pVCPlanes[4]);
    maxyDot = Vec3_Dot(&camRel, &pVCPlanes[5]);

    if (fabs(zDot - gpCamera->projInfo.minViewZ) < radius
            || fabs(minxDot) < radius
            || fabs(maxxDot) < radius
            || fabs(minyDot) < radius
            || fabs(maxyDot) < radius) {
        *pClip = TRUE;
    } else {
        *pClip = FALSE;
    }

    return 0;
}
