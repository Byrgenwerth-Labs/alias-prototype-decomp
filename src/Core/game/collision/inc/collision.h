// collision.h -- projects triangles on the plane of two axes

#ifndef COLLISION_H
#define COLLISION_H

#include "Core/game/maths/inc/ps2_vecmat.h"

/*
================
Col_GetNormPrincipalPlane

The two axes whose plane a surface lies in the most
================
*/
static inline void Col_GetNormPrincipalPlane(sVec3 *pNorm, u32 *a0, u32 *a1, u32 *a2)
{
    sVec3 n;

    n.x = Math_Fabs(pNorm->x);
    n.y = Math_Fabs(pNorm->y);
    n.z = Math_Fabs(pNorm->z);

    if (n.x > n.y) {
        if (n.x > n.z) {
            *a0 = 2;
            *a1 = 1;
            *a2 = 0;
        } else {
            *a0 = 0;
            *a1 = 1;
            *a2 = 2;
        }
    } else {
        if (n.y > n.z) {
            *a0 = 0;
            *a1 = 2;
            *a2 = 1;
        } else {
            *a0 = 0;
            *a1 = 1;
            *a2 = 2;
        }
    }
}

/*
================
Col_ProjectTriOnPrincipalPlane
================
*/
static inline void Col_ProjectTriOnPrincipalPlane(sVec3 *pTriVerts3D, u32 a0, u32 a1, sVec2 *pTriVerts2D)
{
    f32 *pTriVerts;

    pTriVerts = (f32 *) pTriVerts3D;

    pTriVerts2D->x = pTriVerts[a0];
    pTriVerts2D->y = pTriVerts[a1];

    pTriVerts += 3;
    pTriVerts2D++;

    pTriVerts2D->x = pTriVerts[a0];
    pTriVerts2D->y = pTriVerts[a1];

    pTriVerts += 3;
    pTriVerts2D++;

    pTriVerts2D->x = pTriVerts[a0];
    pTriVerts2D->y = pTriVerts[a1];
}

#endif
