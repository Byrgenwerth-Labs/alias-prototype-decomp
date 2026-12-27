// Collision.c -- intersection tests between points, triangles, quads, boxes, spheres, cylinders, rays and the view frustum

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/collision/inc/collision.h"

static sOBBHierLevel gOBBHier[5] = {
    { 0, { 0 }, { 0.0f, 0.0f, 0.0f } },
    { 1, { 0 }, { 0.0f, 0.0f, 0.0f } },
    { 9, { 0 }, { 0.0f, 0.0f, 0.0f } },
    { 73, { 0 }, { 0.0f, 0.0f, 0.0f } },
    { 585, { 0 }, { 0.0f, 0.0f, 0.0f } }
};
static u8 gOHNodeDone[4681];
static u32 gOHMaxDepth;
static sVec3 *gpaOHIntPts;
static u32 *gpNumOHIntPts;
static sColTri *gpTAOHTri;
static sColTri **gapTAOHIntTris;
static f32 gTAOHRadiusSq;
static sColOBB *gpOHBox;
static f32 gTAOHTriProjMin[12];
static f32 gTAOHTriProjMax[12];
static sVec3 gTAOHTExOA[9];

/*
================
_Col_ProjectTriOnAxis

The part of an axis that a triangle covers, from fMin to fMax
================
*/
static inline void _Col_ProjectTriOnAxis(sVec3 *n, sVec3 *pTri, f32 *fMin, f32 *fMax)
{
    f32 dp;

    *fMax = *fMin = Vec3_Dot(n, &pTri[0]);

    dp = Vec3_Dot(n, &pTri[1]);
    if (dp < *fMin) {
        *fMin = dp;
    } else if (dp > *fMax) {
        *fMax = dp;
    }
    dp = Vec3_Dot(n, &pTri[2]);
    if (dp < *fMin) {
        *fMin = dp;
    } else if (dp > *fMax) {
        *fMax = dp;
    }
}

/*
================
_Col_ProjectTriOnPrincipalAxis

The same for one of the three axes of the world: 0 for x, 1 for y, 2 for z
================
*/
static inline void _Col_ProjectTriOnPrincipalAxis(u32 i, sVec3 *pTri, f32 *fMin, f32 *fMax)
{
    f32 a;

    *fMax = *fMin = ((f32 *) pTri)[i];

    a = ((f32 *) pTri)[i + 3];
    if (a < *fMin) {
        *fMin = a;
    } else if (a > *fMax) {
        *fMax = a;
    }
    a = ((f32 *) pTri)[i + 6];
    if (a < *fMin) {
        *fMin = a;
    } else if (a > *fMax) {
        *fMax = a;
    }
}

/*
================
_Col_ProjectQuadOnPrincipalPlane
================
*/
static inline void _Col_ProjectQuadOnPrincipalPlane(sVec3 *pQuadVerts3D, u32 a0, u32 a1, sVec2 *pQuadVerts2D)
{
    f32 *pQuadVerts;

    pQuadVerts = (f32 *) pQuadVerts3D;

    pQuadVerts2D->x = pQuadVerts[a0];
    pQuadVerts2D->y = pQuadVerts[a1];

    pQuadVerts += 3;
    pQuadVerts2D++;

    pQuadVerts2D->x = pQuadVerts[a0];
    pQuadVerts2D->y = pQuadVerts[a1];

    pQuadVerts += 3;
    pQuadVerts2D++;

    pQuadVerts2D->x = pQuadVerts[a0];
    pQuadVerts2D->y = pQuadVerts[a1];

    pQuadVerts += 3;
    pQuadVerts2D++;

    pQuadVerts2D->x = pQuadVerts[a0];
    pQuadVerts2D->y = pQuadVerts[a1];
}

/*
================
_Col_ProjectQuadOnAxis
================
*/
static inline void _Col_ProjectQuadOnAxis(sVec3 *n, sVec3 *pQuad, f32 *fMin, f32 *fMax)
{
    f32 dp;

    *fMax = *fMin = Vec3_Dot(n, &pQuad[0]);

    dp = Vec3_Dot(n, &pQuad[1]);
    if (dp < *fMin) {
        *fMin = dp;
    } else if (dp > *fMax) {
        *fMax = dp;
    }
    dp = Vec3_Dot(n, &pQuad[2]);
    if (dp < *fMin) {
        *fMin = dp;
    } else if (dp > *fMax) {
        *fMax = dp;
    }
    dp = Vec3_Dot(n, &pQuad[3]);
    if (dp < *fMin) {
        *fMin = dp;
    } else if (dp > *fMax) {
        *fMax = dp;
    }
}

/*
================
_Col_ProjectQuadOnPrincipalAxis
================
*/
static inline void _Col_ProjectQuadOnPrincipalAxis(u32 i, sVec3 *pQuad, f32 *fMin, f32 *fMax)
{
    f32 a;

    *fMax = *fMin = ((f32 *) pQuad)[i];

    a = ((f32 *) pQuad)[i + 3];
    if (a < *fMin) {
        *fMin = a;
    } else if (a > *fMax) {
        *fMax = a;
    }
    a = ((f32 *) pQuad)[i + 6];
    if (a < *fMin) {
        *fMin = a;
    } else if (a > *fMax) {
        *fMax = a;
    }
    a = ((f32 *) pQuad)[i + 9];
    if (a < *fMin) {
        *fMin = a;
    } else if (a > *fMax) {
        *fMax = a;
    }
}

/*
================
_Col_ProjectAABBOnAxis
================
*/
static inline void _Col_ProjectAABBOnAxis(sVec3 *n, sColAABB *pBox, f32 *fMin, f32 *fMax)
{
    f32 c = Vec3_Dot(n, &pBox->pos);
    f32 h = pBox->h.x * Math_Fabs(n->x) + pBox->h.y * Math_Fabs(n->y) + pBox->h.z * Math_Fabs(n->z);

    *fMin = c - h;
    *fMax = c + h;
}

/*
================
_Col_ProjectOBBOnAxis
================
*/
static inline void _Col_ProjectOBBOnAxis(sVec3 *n, sColOBB *pBox, f32 *fMin, f32 *fMax)
{
    f32 c = Vec3_Dot(n, &pBox->pos);
    f32 h = pBox->h.x * Math_Fabs(Vec3_Dot(n, (sVec3 *) &pBox->axes.Xx)) + pBox->h.y * Math_Fabs(Vec3_Dot(n, (sVec3 *) &pBox->axes.Yx)) +
            pBox->h.z * Math_Fabs(Vec3_Dot(n, (sVec3 *) &pBox->axes.Zx));

    *fMin = c - h;
    *fMax = c + h;
}

/*
================
_Col_ComputeTriInterval

The part of the line in which two triangles' planes meet that one of them covers. v has its corners along the line, d their distances from the other
plane, d01 and d02 the products of the first distance with the others: a corner alone on its side has two edges that cross the plane
================
*/
static inline void _Col_ComputeTriInterval(f32 *v, f32 *d, f32 d01, f32 d02, f32 *t0, f32 *t1)
{
    f32 t;

    if (d01 > 0.0f) {
        *t0 = (v[0] * d[2] - v[2] * d[0]) / (d[2] - d[0]);
        t = (v[1] * d[2] - v[2] * d[1]) / (d[2] - d[1]);
    } else if (d02 > 0.0f) {
        *t0 = (v[0] * d[1] - v[1] * d[0]) / (d[1] - d[0]);
        t = (v[1] * d[2] - v[2] * d[1]) / (d[2] - d[1]);
    } else if (d[1] * d[2] > 0.0f || d[0] != 0.0f) {
        *t0 = (v[0] * d[1] - v[1] * d[0]) / (d[1] - d[0]);
        t = (v[0] * d[2] - v[2] * d[0]) / (d[2] - d[0]);
    } else if (d[1] != 0.0f) {
        *t0 = (v[0] * d[1] - v[1] * d[0]) / (d[1] - d[0]);
        t = (v[1] * d[2] - v[2] * d[1]) / (d[2] - d[1]);
    } else if (d[2] != 0.0f) {
        *t0 = (v[0] * d[2] - v[2] * d[0]) / (d[2] - d[0]);
        t = (v[1] * d[2] - v[2] * d[1]) / (d[2] - d[1]);
    }

    if (t > *t0) {
        *t1 = t;
    } else {
        *t1 = *t0;
        *t0 = t;
    }
}

/*
================
_Col_SetupOBBHier

How far the hierarchy of a box goes: the box is halved depthX times along its first axis, and so on. gOBBHier has for each level the axes along which
it is still divided
================
*/
static inline void _Col_SetupOBBHier(u32 depthX, u32 depthY, u32 depthZ)
{
    u32 i;

    gOHMaxDepth = depthX;
    if (depthY > gOHMaxDepth) {
        gOHMaxDepth = depthY;
    }
    if (depthZ > gOHMaxDepth) {
        gOHMaxDepth = depthZ;
    }

    for (i = 0; i < depthX; i++) {
        gOBBHier[i].numDiv[0] = 1;
        gOBBHier[i].posOffset.x = 0.5f;
    }
    for (; i < 5; i++) {
        gOBBHier[i].numDiv[0] = 0;
        gOBBHier[i].posOffset.x = 0.0f;
    }

    for (i = 0; i < depthY; i++) {
        gOBBHier[i].numDiv[1] = 1;
        gOBBHier[i].posOffset.y = 0.5f;
    }
    for (; i < 5; i++) {
        gOBBHier[i].numDiv[1] = 0;
        gOBBHier[i].posOffset.y = 0.0f;
    }

    for (i = 0; i < depthZ; i++) {
        gOBBHier[i].numDiv[2] = 1;
        gOBBHier[i].posOffset.z = 0.5f;
    }
    for (; i < 5; i++) {
        gOBBHier[i].numDiv[2] = 0;
        gOBBHier[i].posOffset.z = 0.0f;
    }
}

/*
================
Col_LineSeg2DIntersect
================
*/
BOOL Col_LineSeg2DIntersect(sVec2 *a, sVec2 *b, sVec2 *c)
{
    f32 n;
    f32 d;

    d = a->y * b->x - a->x * b->y;

    if (d > 0.0f) {
        n = b->y * c->x - b->x * c->y;
        if (n < 0.0f || n > d) {
            return FALSE;
        }
        n = a->x * c->y - a->y * c->x;
        if (n < 0.0f || n > d) {
            return FALSE;
        }
    } else {
        n = b->y * c->x - b->x * c->y;
        if (n > 0.0f || n < d) {
            return FALSE;
        }
        n = a->x * c->y - a->y * c->x;
        if (n > 0.0f || n < d) {
            return FALSE;
        }
    }
    return TRUE;
}

/*
================
Col_PtInTri2D
================
*/
BOOL Col_PtInTri2D(sVec2 *pPt, sVec2 *pTri)
{
    sVec2 v;
    sVec2 e10, e20, e21;
    f32 v10x20;

    v.x = pPt->x - pTri[0].x;
    v.y = pPt->y - pTri[0].y;

    e10.x = pTri[1].x - pTri[0].x;
    e10.y = pTri[1].y - pTri[0].y;

    e20.x = pTri[2].x - pTri[0].x;
    e20.y = pTri[2].y - pTri[0].y;

    v10x20 = e10.x * e20.y - e20.x * e10.y;

    if ((v.x * e10.y - e10.x * v.y) * v10x20 > 0.0f) {
        return FALSE;
    }
    if ((v.x * e20.y - e20.x * v.y) * v10x20 < 0.0f) {
        return FALSE;
    }

    v.x = pPt->x - pTri[1].x;
    v.y = pPt->y - pTri[1].y;

    e21.x = pTri[2].x - pTri[1].x;
    e21.y = pTri[2].y - pTri[1].y;

    if ((v.x * e21.y - e21.x * v.y) * (e21.x * e10.y - e10.x * e21.y) < 0.0f) {
        return FALSE;
    }
    return TRUE;
}

/*
================
Col_PtInQuad2D
================
*/
BOOL Col_PtInQuad2D(sVec2 *pPt, sVec2 *pQuad)
{
    sVec2 v;
    sVec2 e10;
    sVec2 e30;
    sVec2 e12;
    sVec2 e32;
    f32 v10x30;
    f32 v12x32;

    v.x = pPt->x - pQuad->x;
    v.y = pPt->y - pQuad->y;

    e10.x = pQuad[1].x - pQuad->x;
    e10.y = pQuad[1].y - pQuad->y;

    e30.x = pQuad[3].x - pQuad->x;
    e30.y = pQuad[3].y - pQuad->y;

    v10x30 = e10.x * e30.y - e30.x * e10.y;

    if ((v.x * e10.y - e10.x * v.y) * v10x30 > 0.0f) {
        return FALSE;
    }
    if ((v.x * e30.y - e30.x * v.y) * v10x30 < 0.0f) {
        return FALSE;
    }
    v.x = pPt->x - pQuad[2].x;
    v.y = pPt->y - pQuad[2].y;

    e12.x = pQuad[1].x - pQuad[2].x;
    e12.y = pQuad[1].y - pQuad[2].y;

    e32.x = pQuad[3].x - pQuad[2].x;
    e32.y = pQuad[3].y - pQuad[2].y;

    v12x32 = e12.x * e32.y - e32.x * e12.y;

    if ((v.x * e12.y - e12.x * v.y) * v12x32 > 0.0f) {
        return FALSE;
    }
    if ((v.x * e32.y - e32.x * v.y) * v12x32 < 0.0f) {
        return FALSE;
    }
    return TRUE;
}

/*
================
Col_LineSegTri2DIntersect
================
*/
BOOL Col_LineSegTri2DIntersect(sVec2 *pLineSeg, sVec2 *pTri)
{
    u32 i;
    u32 k;
    sVec2 a;
    sVec2 b;
    sVec2 c;

    Vec2_Sub(&a, &pLineSeg[1], pLineSeg);

    k = 2;
    for (i = 0; i < 3; i++) {
        Vec2_Sub(&b, &pTri[k], &pTri[i]);
        Vec2_Sub(&c, pLineSeg, &pTri[k]);

        if (Col_LineSeg2DIntersect(&a, &b, &c)) {
            return TRUE;
        }
        k = i;
    }

    if (Col_PtInTri2D(pLineSeg, pTri)) {
        return TRUE;
    }
    return FALSE;
}

/*
================
Col_LineSegQuad2DIntersect
================
*/
BOOL Col_LineSegQuad2DIntersect(sVec2 *pLineSeg, sVec2 *pQuad)
{
    u32 i;
    u32 k;
    sVec2 a;
    sVec2 b;
    sVec2 c;

    Vec2_Sub(&a, &pLineSeg[1], pLineSeg);

    k = 3;
    for (i = 0; i < 4; i++) {
        Vec2_Sub(&b, &pQuad[k], &pQuad[i]);
        Vec2_Sub(&c, pLineSeg, &pQuad[k]);

        if (Col_LineSeg2DIntersect(&a, &b, &c)) {
            return TRUE;
        }
        k = i;
    }

    if (Col_PtInQuad2D(pLineSeg, pQuad)) {
        return TRUE;
    }
    return FALSE;
}

/*
================
Col_PtInTriProjection
================
*/
BOOL Col_PtInTriProjection(sVec3 *pPt, sColTri *pTri)
{
    sVec2 p;
    sVec2 v[3];
    u32 a0;
    u32 a1;
    u32 a2;    // our name: XGRA has it

    Col_GetNormPrincipalPlane(&pTri->n, &a0, &a1, &a2);
    Col_ProjectTriOnPrincipalPlane(pTri->v, a0, a1, v);

    p.x = ((f32 *) pPt)[a0];
    p.y = ((f32 *) pPt)[a1];

    return Col_PtInTri2D(&p, v);
}

/*
================
Col_PtInTri
================
*/
BOOL Col_PtInTri(sVec3 *pPt, sColTri *pTri)
{
    if (Math_Fabs(Vec3_Dot(pPt, &pTri->n) + pTri->d) > 0.001f) {
        return FALSE;
    }
    return Col_PtInTriProjection(pPt, pTri);
}

/*
================
Col_PtInQuadProjection
================
*/
BOOL Col_PtInQuadProjection(sVec3 *pPt, sColQuad *pQuad)
{
    sVec2 p;
    sVec2 v[4];
    u32 a0;
    u32 a1;
    u32 a2;    // our name: XGRA has it

    Col_GetNormPrincipalPlane(&pQuad->n, &a0, &a1, &a2);
    _Col_ProjectQuadOnPrincipalPlane(pQuad->v, a0, a1, v);

    p.x = ((f32 *) pPt)[a0];
    p.y = ((f32 *) pPt)[a1];

    return Col_PtInQuad2D(&p, v);
}

/*
================
Col_PtInQuad
================
*/
BOOL Col_PtInQuad(sVec3 *pPt, sColQuad *pQuad)
{
    if (Math_Fabs(Vec3_Dot(pPt, &pQuad->n) + pQuad->d) > 0.001f) {
        return FALSE;
    }
    return Col_PtInQuadProjection(pPt, pQuad);
}

/*
================
Col_PtInAABB
================
*/
BOOL Col_PtInAABB(sVec3 *pPt, sColAABB *pBox)
{
    sVec3 v;

    Vec3_Sub(&v, pPt, &pBox->pos);

    return Math_Fabs(v.x) <= pBox->h.x && Math_Fabs(v.y) <= pBox->h.y && Math_Fabs(v.z) <= pBox->h.z;
}

/*
================
Col_PtInOBB
================
*/
BOOL Col_PtInOBB(sVec3 *pPt, sColOBB *pBox)
{
    sVec3 v;

    Vec3_Sub(&v, pPt, &pBox->pos);

    return Math_Fabs(Vec3_Dot(&v, (sVec3 *) &pBox->axes.Xx)) <= pBox->h.x
            && Math_Fabs(Vec3_Dot(&v, (sVec3 *) &pBox->axes.Yx)) <= pBox->h.y
            && Math_Fabs(Vec3_Dot(&v, (sVec3 *) &pBox->axes.Zx)) <= pBox->h.z;
}

/*
================
Col_PtInSphere
================
*/
BOOL Col_PtInSphere(sVec3 *pPt, sColSphere *pSphere)
{
    sVec3 v;

    Vec3_Sub(&v, pPt, &pSphere->pos);

    return Vec3_Dot(&v, &v) <= pSphere->r * pSphere->r;
}

/*
================
Col_PtInCylinder
================
*/
BOOL Col_PtInCylinder(sVec3 *pPt, sColCylinder *pCyl)
{
    sVec3 v;
    f32 c;    // our name: XGRA has it
    f32 d;

    Vec3_Sub(&v, pPt, &pCyl->pos);
    d = Vec3_Dot(&v, (sVec3 *) &pCyl->axes.Zx);

    if (d < 0.0f || d > pCyl->h) {
        return FALSE;
    }

    c = Vec3_Dot(&v, (sVec3 *) &pCyl->axes.Xx);
    d = Vec3_Dot(&v, (sVec3 *) &pCyl->axes.Yx);

    return c * c + d * d <= pCyl->r * pCyl->r;
}

/*
================
Col_Tri2DIntersect
================
*/
BOOL Col_Tri2DIntersect(sVec2 *pTri0, sVec2 *pTri1)
{
    u32 i;
    u32 j;
    u32 k;
    u32 l;
    sVec2 a;
    sVec2 b[3];
    sVec2 c;

    l = 2;
    for (j = 0; j < 3; j++) {
        Vec2_Sub(&b[j], &pTri1[l], &pTri1[j]);
        l = j;
    }

    k = 2;
    for (i = 0; i < 3; i++) {
        Vec2_Sub(&a, &pTri0[i], &pTri0[k]);

        l = 2;
        for (j = 0; j < 3; j++) {
            Vec2_Sub(&c, &pTri0[k], &pTri1[l]);

            if (Col_LineSeg2DIntersect(&a, &b[j], &c)) {
                return TRUE;
            }
            l = j;
        }

        k = i;
    }

    if (Col_PtInTri2D(pTri0, pTri1)) {
        return TRUE;
    }
    if (Col_PtInTri2D(pTri1, pTri0)) {
        return TRUE;
    }
    return FALSE;
}

/*
================
Col_TriIntersect
================
*/
BOOL Col_TriIntersect(sColTri *pTri0, sColTri *pTri1)
{
    u32 i;
    u32 index;
    f32 du[3];
    f32 dv[3];
    f32 du01;
    f32 du02;
    f32 dv01;
    f32 dv02;
    f32 v[3];
    f32 tu0;
    f32 tu1;
    f32 tv0;
    f32 tv1;
    sVec3 d;

    for (i = 0; i < 3; i++) {
        du[i] = Vec3_Dot(&pTri1->n, &pTri0->v[i]) + pTri1->d;
        if (Math_Fabs(du[i]) <= 0.001f) {
            du[i] = 0.0f;
        }
    }
    du01 = du[0] * du[1];
    du02 = du[0] * du[2];

    if (du01 > 0.0f && du02 > 0.0f) {
        return FALSE;
    }
    for (i = 0; i < 3; i++) {
        dv[i] = Vec3_Dot(&pTri0->n, &pTri1->v[i]) + pTri0->d;
        if (Math_Fabs(dv[i]) <= 0.001f) {
            dv[i] = 0.0f;
        }
    }
    dv01 = dv[0] * dv[1];
    dv02 = dv[0] * dv[2];

    if (dv01 > 0.0f && dv02 > 0.0f) {
        return FALSE;
    }

    // both lie in one plane
    if (Vec3_Dot((sVec3 *) du, (sVec3 *) du) <= 0.001f) {
        u32 a0;
        u32 a1;
        u32 a2;    // our name: XGRA has it
        sVec2 tri0Proj[3];
        sVec2 tri1Proj[3];

        Col_GetNormPrincipalPlane(&pTri0->n, &a0, &a1, &a2);

        Col_ProjectTriOnPrincipalPlane(pTri0->v, a0, a1, tri0Proj);
        Col_ProjectTriOnPrincipalPlane(pTri1->v, a0, a1, tri1Proj);

        return Col_Tri2DIntersect(tri0Proj, tri1Proj);
    }

    // d is the direction of the line in which the planes meet, and index its longest axis
    Vec3_Cross(&d, &pTri0->n, &pTri1->n);

    d.x = Math_Fabs(d.x);
    d.y = Math_Fabs(d.y);
    d.z = Math_Fabs(d.z);

    if (d.x > d.y) {
        if (d.x > d.z) {
            index = 0;
        } else {
            index = 2;
        }
    } else if (d.y > d.z) {
        index = 1;
    } else {
        index = 2;
    }

    v[0] = ((f32 *) &pTri0->v[0])[index];
    v[1] = ((f32 *) &pTri0->v[1])[index];
    v[2] = ((f32 *) &pTri0->v[2])[index];
    _Col_ComputeTriInterval(v, du, du01, du02, &tu0, &tu1);

    v[0] = ((f32 *) &pTri1->v[0])[index];
    v[1] = ((f32 *) &pTri1->v[1])[index];
    v[2] = ((f32 *) &pTri1->v[2])[index];
    _Col_ComputeTriInterval(v, dv, dv01, dv02, &tv0, &tv1);

    return !(tu0 > tv1 || tu1 < tv0);
}

/*
================
Col_TriQuad2DIntersect
================
*/
BOOL Col_TriQuad2DIntersect(sVec2 *pTri, sVec2 *pQuad)
{
    u32 i;
    u32 j;
    u32 k;
    u32 l = 2;
    sVec2 a;
    sVec2 b[3];
    sVec2 c;

    for (j = 0; j < 3; j++) {
        Vec2_Sub(&b[j], &pTri[l], &pTri[j]);
        l = j;
    }

    k = 3;
    for (i = 0; i < 4; i++) {
        Vec2_Sub(&a, &pQuad[i], &pQuad[k]);

        l = 2;
        for (j = 0; j < 3; j++) {
            Vec2_Sub(&c, &pQuad[k], &pTri[l]);

            if (Col_LineSeg2DIntersect(&a, &b[j], &c)) {
                return TRUE;
            }
            l = j;
        }

        k = i;
    }

    if (Col_PtInTri2D(pQuad, pTri)) {
        return TRUE;
    }
    if (Col_PtInQuad2D(pTri, pQuad)) {
        return TRUE;
    }
    return FALSE;
}

/*
================
Col_TriAABBIntersect
================
*/
BOOL Col_TriAABBIntersect(sColTri *pTri, sColAABB *pBox)
{
    f32 fMin0;
    f32 fMax0;
    f32 fMin1;    // our name: XGRA has it
    f32 fMax1;
    f32 p;
    f32 h;
    u32 i;
    u32 j;
    sVec3 n;
    sVec3 axis[3] = {
        { 1.0f, 0.0f, 0.0f },
        { 0.0f, 1.0f, 0.0f },
        { 0.0f, 0.0f, 1.0f }
    };

    fMin0 = Vec3_Dot(&pTri->n, &pTri->v[0]);
    fMax0 = fMin0;

    _Col_ProjectAABBOnAxis(&pTri->n, pBox, &fMin1, &fMax1);

    if (fMax1 < fMin0 || fMax0 < fMin1) {
        return FALSE;
    }

    for (i = 0; i < 3; i++) {
        _Col_ProjectTriOnPrincipalAxis(i, pTri->v, &fMin0, &fMax0);

        h = ((f32 *) &pBox->h)[i];
        p = ((f32 *) &pBox->pos)[i];
        fMin1 = p - h;
        fMax1 = p + h;

        if (fMax1 < fMin0 || fMax0 < fMin1) {
            return FALSE;
        }
    }

    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            Vec3_Cross(&n, &pTri->e[i], &axis[j]);
            _Col_ProjectTriOnAxis(&n, pTri->v, &fMin0, &fMax0);
            _Col_ProjectAABBOnAxis(&n, pBox, &fMin1, &fMax1);

            if (fMax1 < fMin0 || fMax0 < fMin1) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

/*
================
Col_TriOBBIntersect
================
*/
BOOL Col_TriOBBIntersect(sColTri *pTri, sColOBB *pBox)
{
    f32 fMin0;
    f32 fMax0;
    f32 fMin1;    // our name: XGRA has it
    f32 fMax1;
    f32 dp;    // our name: XGRA has it
    f32 *h;    // our name: XGRA has it
    sVec3 n;
    sVec3 *pAxis;    // our name: XGRA has it
    u32 i;
    u32 j;

    fMin0 = Vec3_Dot(&pTri->n, &pTri->v[0]);
    fMax0 = fMin0;

    _Col_ProjectOBBOnAxis(&pTri->n, pBox, &fMin1, &fMax1);

    if (fMax1 < fMin0 || fMax0 < fMin1) {
        return FALSE;
    }

    for (i = 0; i < 3; i++) {
        pAxis = &((sVec3 *) &pBox->axes.Xx)[i];
        _Col_ProjectTriOnAxis(pAxis, pTri->v, &fMin0, &fMax0);

        h = &((f32 *) &pBox->h)[i];
        dp = Vec3_Dot(pAxis, &pBox->pos);
        fMin1 = dp - *h;
        fMax1 = dp + *h;

        if (fMax1 < fMin0 || fMax0 < fMin1) {
            return FALSE;
        }
    }

    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            pAxis = &((sVec3 *) &pBox->axes.Xx)[j];
            Vec3_Cross(&n, &pTri->e[i], pAxis);
            _Col_ProjectTriOnAxis(&n, pTri->v, &fMin0, &fMax0);
            _Col_ProjectOBBOnAxis(&n, pBox, &fMin1, &fMax1);

            if (fMax1 < fMin0 || fMax0 < fMin1) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

/*
================
Col_Tri2DCircleIntersect

Only a circle that reaches a corner, or whose centre lies in the triangle, is certain to be found
================
*/
BOOL Col_Tri2DCircleIntersect(sVec2 *pvTri, sVec2 *pvCentre, f32 fRadius)
{
    sVec2 v[3];
    sVec2 vEdge;
    f32 a[3];
    f32 b;
    f32 rSq;
    u32 i;
    f32 len;    // our name

    rSq = fRadius * fRadius;

    for (i = 0; i < 3; i++) {
        Vec2_Sub(&v[i], pvCentre, &pvTri[i]);
        a[i] = Vec2_Dot(&v[i], &v[i]);
        if (a[i] <= rSq) {
            return TRUE;
        }
    }

    if (Col_PtInTri2D(pvCentre, pvTri)) {
        return TRUE;
    }

    // BUG: vEdge doesn't have the length 1, so b is too large, and the second and the third edge are tested with the corner in front of theirs
    Vec2_Sub(&vEdge, &pvTri[1], &pvTri[0]);
    len = Vec2_Len(&vEdge);
    b = Vec2_Dot(&v[0], &vEdge);
    if (b > 0.0f && b <= len && a[0] - b * b <= rSq) {
        return TRUE;
    }
    Vec2_Sub(&vEdge, &pvTri[2], &pvTri[1]);
    len = Vec2_Len(&vEdge);
    b = Vec2_Dot(&v[0], &vEdge);
    if (b > 0.0f && b <= len && a[0] - b * b <= rSq) {
        return TRUE;
    }
    Vec2_Sub(&vEdge, &pvTri[0], &pvTri[2]);
    len = Vec2_Len(&vEdge);
    b = Vec2_Dot(&v[1], &vEdge);
    if (b > 0.0f && b <= len && a[1] - b * b <= rSq) {
        return TRUE;
    }
    return FALSE;
}

/*
================
Col_TriSphereIntersect
================
*/
BOOL Col_TriSphereIntersect(sColTri *pTri, sColSphere *pSphere)
{
    sVec3 v[3];
    f32 a[3];
    f32 b;
    f32 rSq;
    u32 i;

    rSq = pSphere->r * pSphere->r;

    b = Vec3_Dot(&pTri->n, &pSphere->pos) + pTri->d;
    if (b * b > rSq) {
        return FALSE;
    }

    for (i = 0; i < 3; i++) {
        Vec3_Sub(&v[i], &pSphere->pos, &pTri->v[i]);
        a[i] = Vec3_Dot(&v[i], &v[i]);
        if (a[i] <= rSq) {
            return TRUE;
        }
    }

    b = Vec3_Dot(&v[0], &pTri->e[0]);
    if (b > 0.0f && b <= pTri->el[0] && a[0] - b * b <= rSq) {
        return TRUE;
    }
    b = Vec3_Dot(&v[0], &pTri->e[1]);
    if (b > 0.0f && b <= pTri->el[1] && a[0] - b * b <= rSq) {
        return TRUE;
    }
    b = Vec3_Dot(&v[1], &pTri->e[2]);
    if (b > 0.0f && b <= pTri->el[2] && a[1] - b * b <= rSq) {
        return TRUE;
    }

    if (Col_PtInTriProjection(&pSphere->pos, pTri)) {
        return TRUE;
    }
    return FALSE;
}

/*
================
Col_Quad2DIntersect
================
*/
BOOL Col_Quad2DIntersect(sVec2 *pQuad0, sVec2 *pQuad1)
{
    u32 i;
    u32 j;
    u32 k;
    u32 l;
    sVec2 a;
    sVec2 b[4];
    sVec2 c;

    l = 3;
    for (j = 0; j < 4; j++) {
        Vec2_Sub(&b[j], &pQuad1[l], &pQuad1[j]);
        l = j;
    }

    k = 3;
    for (i = 0; i < 4; i++) {
        Vec2_Sub(&a, &pQuad0[i], &pQuad0[k]);

        l = 3;
        for (j = 0; j < 4; j++) {
            Vec2_Sub(&c, &pQuad0[k], &pQuad1[l]);

            if (Col_LineSeg2DIntersect(&a, &b[j], &c)) {
                return TRUE;
            }
            l = j;
        }

        k = i;
    }

    if (Col_PtInQuad2D(pQuad0, pQuad1)) {
        return TRUE;
    }
    if (Col_PtInQuad2D(pQuad1, pQuad0)) {
        return TRUE;
    }
    return FALSE;
}

/*
================
Col_QuadAABBIntersect
================
*/
BOOL Col_QuadAABBIntersect(sColQuad *pQuad, sColAABB *pBox)
{
    f32 fMin0;
    f32 fMax0;
    f32 fMin1;    // our name: XGRA has it
    f32 fMax1;
    f32 p;
    f32 h;
    u32 i;
    u32 j;
    sVec3 n;
    sVec3 axis[3] = {
        { 1.0f, 0.0f, 0.0f },
        { 0.0f, 1.0f, 0.0f },
        { 0.0f, 0.0f, 1.0f }
    };

    fMin0 = Vec3_Dot(&pQuad->n, &pQuad->v[0]);
    fMax0 = fMin0;

    _Col_ProjectAABBOnAxis(&pQuad->n, pBox, &fMin1, &fMax1);

    if (fMax1 < fMin0 || fMax0 < fMin1) {
        return FALSE;
    }

    for (i = 0; i < 3; i++) {
        _Col_ProjectQuadOnPrincipalAxis(i, pQuad->v, &fMin0, &fMax0);

        h = ((f32 *) &pBox->h)[i];
        p = ((f32 *) &pBox->pos)[i];
        fMin1 = p - h;
        fMax1 = p + h;

        if (fMax1 < fMin0 || fMax0 < fMin1) {
            return FALSE;
        }
    }

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 3; j++) {
            Vec3_Cross(&n, &pQuad->e[i], &axis[j]);
            _Col_ProjectQuadOnAxis(&n, pQuad->v, &fMin0, &fMax0);
            _Col_ProjectAABBOnAxis(&n, pBox, &fMin1, &fMax1);

            if (fMax1 < fMin0 || fMax0 < fMin1) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

/*
================
Col_QuadOBBIntersect
================
*/
BOOL Col_QuadOBBIntersect(sColQuad *pQuad, sColOBB *pBox)
{
    f32 fMin0;
    f32 fMax0;
    f32 fMin1;    // our name: XGRA has it
    f32 fMax1;
    f32 dp;    // our name: XGRA has it
    f32 *h;    // our name: XGRA has it
    sVec3 n;
    sVec3 *pAxis;    // our name: XGRA has it
    u32 i;
    u32 j;

    fMin0 = Vec3_Dot(&pQuad->n, &pQuad->v[0]);
    fMax0 = fMin0;

    _Col_ProjectOBBOnAxis(&pQuad->n, pBox, &fMin1, &fMax1);

    if (fMax1 < fMin0 || fMax0 < fMin1) {
        return FALSE;
    }

    for (i = 0; i < 3; i++) {
        pAxis = &((sVec3 *) &pBox->axes.Xx)[i];
        _Col_ProjectQuadOnAxis(pAxis, pQuad->v, &fMin0, &fMax0);

        h = &((f32 *) &pBox->h)[i];
        dp = Vec3_Dot(pAxis, &pBox->pos);
        fMin1 = dp - *h;
        fMax1 = dp + *h;

        if (fMax1 < fMin0 || fMax0 < fMin1) {
            return FALSE;
        }
    }

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 3; j++) {
            pAxis = &((sVec3 *) &pBox->axes.Xx)[j];
            Vec3_Cross(&n, &pQuad->e[i], pAxis);
            _Col_ProjectQuadOnAxis(&n, pQuad->v, &fMin0, &fMax0);
            _Col_ProjectOBBOnAxis(&n, pBox, &fMin1, &fMax1);

            if (fMax1 < fMin0 || fMax0 < fMin1) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

/*
================
Col_QuadSphereIntersect
================
*/
BOOL Col_QuadSphereIntersect(sColQuad *pQuad, sColSphere *pSphere)
{
    sVec3 v[4];
    f32 a[4];
    f32 b;
    f32 rSq;
    u32 i;

    rSq = pSphere->r * pSphere->r;

    b = Vec3_Dot(&pQuad->n, &pSphere->pos) + pQuad->d;
    if (b * b > rSq) {
        return FALSE;
    }

    for (i = 0; i < 4; i++) {
        Vec3_Sub(&v[i], &pSphere->pos, &pQuad->v[i]);
        a[i] = Vec3_Dot(&v[i], &v[i]);
        if (a[i] <= rSq) {
            return TRUE;
        }
    }

    b = Vec3_Dot(&v[0], &pQuad->e[0]);
    if (b > 0.0f && b <= pQuad->el[0] && a[0] - b * b <= rSq) {
        return TRUE;
    }
    b = Vec3_Dot(&v[0], &pQuad->e[3]);
    if (b > 0.0f && b <= pQuad->el[3] && a[0] - b * b <= rSq) {
        return TRUE;
    }
    b = Vec3_Dot(&v[1], &pQuad->e[1]);
    if (b > 0.0f && b <= pQuad->el[1] && a[1] - b * b <= rSq) {
        return TRUE;
    }
    b = Vec3_Dot(&v[2], &pQuad->e[2]);
    if (b > 0.0f && b <= pQuad->el[2] && a[2] - b * b <= rSq) {
        return TRUE;
    }

    if (Col_PtInQuadProjection(&pSphere->pos, pQuad)) {
        return TRUE;
    }
    return FALSE;
}

/*
================
Col_AABBIntersect
================
*/
BOOL Col_AABBIntersect(sColAABB *pBox0, sColAABB *pBox1)
{
    if (Math_Fabs(pBox0->pos.x - pBox1->pos.x) >= pBox0->h.x + pBox1->h.x) {
        return FALSE;
    }
    if (Math_Fabs(pBox0->pos.y - pBox1->pos.y) >= pBox0->h.y + pBox1->h.y) {
        return FALSE;
    }
    if (Math_Fabs(pBox0->pos.z - pBox1->pos.z) >= pBox0->h.z + pBox1->h.z) {
        return FALSE;
    }
    return TRUE;
}

/*
================
Col_AABBOBBIntersect
================
*/
BOOL Col_AABBOBBIntersect(sColAABB *pAabb, sColOBB *pObb)
{
    sVec3 t;
    sMat33 abs;

    Vec3_Sub(&t, &pObb->pos, &pAabb->pos);

    abs.Xx = Math_Fabs(pObb->axes.Xx);
    abs.Xy = Math_Fabs(pObb->axes.Xy);
    abs.Xz = Math_Fabs(pObb->axes.Xz);

    abs.Yx = Math_Fabs(pObb->axes.Yx);
    abs.Yy = Math_Fabs(pObb->axes.Yy);
    abs.Yz = Math_Fabs(pObb->axes.Yz);

    abs.Zx = Math_Fabs(pObb->axes.Zx);
    abs.Zy = Math_Fabs(pObb->axes.Zy);
    abs.Zz = Math_Fabs(pObb->axes.Zz);

    if (Math_Fabs(t.x) > pAabb->h.x + pObb->h.x * abs.Xx + pObb->h.y * abs.Yx + pObb->h.z * abs.Zx) {
        return FALSE;
    }

    if (Math_Fabs(t.y) > pAabb->h.y + pObb->h.x * abs.Xy + pObb->h.y * abs.Yy + pObb->h.z * abs.Zy) {
        return FALSE;
    }

    if (Math_Fabs(t.z) > pAabb->h.z + pObb->h.x * abs.Xz + pObb->h.y * abs.Yz + pObb->h.z * abs.Zz) {
        return FALSE;
    }

    if (Math_Fabs(t.x * pObb->axes.Xx + t.y * pObb->axes.Xy + t.z * pObb->axes.Xz)
            > pObb->h.x + pAabb->h.x * abs.Xx + pAabb->h.y * abs.Xy + pAabb->h.z * abs.Xz) {
        return FALSE;
    }

    if (Math_Fabs(t.x * pObb->axes.Yx + t.y * pObb->axes.Yy + t.z * pObb->axes.Yz)
            > pObb->h.y + pAabb->h.x * abs.Yx + pAabb->h.y * abs.Yy + pAabb->h.z * abs.Yz) {
        return FALSE;
    }

    if (Math_Fabs(t.x * pObb->axes.Zx + t.y * pObb->axes.Zy + t.z * pObb->axes.Zz)
            > pObb->h.z + pAabb->h.x * abs.Zx + pAabb->h.y * abs.Zy + pAabb->h.z * abs.Zz) {
        return FALSE;
    }

    if (Math_Fabs(t.z * pObb->axes.Xy - t.y * pObb->axes.Xz)
            > pAabb->h.y * abs.Xz + pAabb->h.z * abs.Xy + pObb->h.y * abs.Zx + pObb->h.z * abs.Yx) {
        return FALSE;
    }

    if (Math_Fabs(t.z * pObb->axes.Yy - t.y * pObb->axes.Yz)
            > pAabb->h.y * abs.Yz + pAabb->h.z * abs.Yy + pObb->h.x * abs.Zx + pObb->h.z * abs.Xx) {
        return FALSE;
    }

    if (Math_Fabs(t.z * pObb->axes.Zy - t.y * pObb->axes.Zz)
            > pAabb->h.y * abs.Zz + pAabb->h.z * abs.Zy + pObb->h.x * abs.Yx + pObb->h.y * abs.Xx) {
        return FALSE;
    }

    if (Math_Fabs(t.x * pObb->axes.Xz - t.z * pObb->axes.Xx)
            > pAabb->h.x * abs.Xz + pAabb->h.z * abs.Xx + pObb->h.y * abs.Zy + pObb->h.z * abs.Yy) {
        return FALSE;
    }

    if (Math_Fabs(t.x * pObb->axes.Yz - t.z * pObb->axes.Yx)
            > pAabb->h.x * abs.Yz + pAabb->h.z * abs.Yx + pObb->h.x * abs.Zy + pObb->h.z * abs.Xy) {
        return FALSE;
    }

    if (Math_Fabs(t.x * pObb->axes.Zz - t.z * pObb->axes.Zx)
            > pAabb->h.x * abs.Zz + pAabb->h.z * abs.Zx + pObb->h.x * abs.Yy + pObb->h.y * abs.Xy) {
        return FALSE;
    }

    if (Math_Fabs(t.y * pObb->axes.Xx - t.x * pObb->axes.Xy)
            > pAabb->h.x * abs.Xy + pAabb->h.y * abs.Xx + pObb->h.y * abs.Zz + pObb->h.z * abs.Yz) {
        return FALSE;
    }

    if (Math_Fabs(t.y * pObb->axes.Yx - t.x * pObb->axes.Yy)
            > pAabb->h.x * abs.Yy + pAabb->h.y * abs.Yx + pObb->h.x * abs.Zz + pObb->h.z * abs.Xz) {
        return FALSE;
    }

    if (Math_Fabs(t.y * pObb->axes.Zx - t.x * pObb->axes.Zy)
            > pAabb->h.x * abs.Zy + pAabb->h.y * abs.Zx + pObb->h.x * abs.Yz + pObb->h.y * abs.Xz) {
        return FALSE;
    }

    return TRUE;
}

/*
================
Col_AABBSphereIntersect
================
*/
BOOL Col_AABBSphereIntersect(sColAABB *pBox, sColSphere *pSphere)
{
    u32 i;
    f32 d = 0.0f;
    f32 c;
    f32 b0;
    f32 b1;
    f32 e;
    sVec3 sphereLocPos;

    sphereLocPos.x = pSphere->pos.x - pBox->pos.x;
    sphereLocPos.y = pSphere->pos.y - pBox->pos.y;
    sphereLocPos.z = pSphere->pos.z - pBox->pos.z;

    for (i = 0; i < 3; i++) {
        b1 = ((f32 *) pBox)[i + 3];
        b0 = -b1;

        c = ((f32 *) &sphereLocPos)[i];

        if (c < b0) {
            e = c - b0;
            d += e * e;
        } else {
            if (c > b1) {
                e = c - b1;
                d += e * e;
            }
        }
    }
    return pSphere->r * pSphere->r >= d;
}

/*
================
Col_OBBIntersect

Looks for an axis on which the boxes don't meet: the three of each box, and each of the first crossed with each of the second
================
*/
BOOL Col_OBBIntersect(sColOBB *pBox0, sColOBB *pBox1)
{
    sColOBB locBox1;
    sVec3 t;
    sMat33 abs;

    // the second box as the first one sees it
    memcpy(&locBox1.h, &pBox1->h, sizeof(sVec3));

    Mat33_MulTranspRight(&locBox1.axes, &pBox1->axes, &pBox0->axes);

    Vec3_Sub(&t, &pBox1->pos, &pBox0->pos);

    locBox1.pos.x = Vec3_Dot(&t, (sVec3 *) &pBox0->axes.Xx);
    locBox1.pos.y = Vec3_Dot(&t, (sVec3 *) &pBox0->axes.Yx);
    locBox1.pos.z = Vec3_Dot(&t, (sVec3 *) &pBox0->axes.Zx);

    abs.Xx = Math_Fabs(locBox1.axes.Xx);
    abs.Xy = Math_Fabs(locBox1.axes.Xy);
    abs.Xz = Math_Fabs(locBox1.axes.Xz);

    abs.Yx = Math_Fabs(locBox1.axes.Yx);
    abs.Yy = Math_Fabs(locBox1.axes.Yy);
    abs.Yz = Math_Fabs(locBox1.axes.Yz);

    abs.Zx = Math_Fabs(locBox1.axes.Zx);
    abs.Zy = Math_Fabs(locBox1.axes.Zy);
    abs.Zz = Math_Fabs(locBox1.axes.Zz);

    if (Math_Fabs(locBox1.pos.x) > pBox0->h.x + locBox1.h.x * abs.Xx + locBox1.h.y * abs.Yx + locBox1.h.z * abs.Zx) {
        return FALSE;
    }

    if (Math_Fabs(locBox1.pos.y) > pBox0->h.y + locBox1.h.x * abs.Xy + locBox1.h.y * abs.Yy + locBox1.h.z * abs.Zy) {
        return FALSE;
    }

    if (Math_Fabs(locBox1.pos.z) > pBox0->h.z + locBox1.h.x * abs.Xz + locBox1.h.y * abs.Yz + locBox1.h.z * abs.Zz) {
        return FALSE;
    }

    if (Math_Fabs(locBox1.pos.x * locBox1.axes.Xx + locBox1.pos.y * locBox1.axes.Xy + locBox1.pos.z * locBox1.axes.Xz) >
            locBox1.h.x + pBox0->h.x * abs.Xx + pBox0->h.y * abs.Xy + pBox0->h.z * abs.Xz) {
        return FALSE;
    }

    if (Math_Fabs(locBox1.pos.x * locBox1.axes.Yx + locBox1.pos.y * locBox1.axes.Yy + locBox1.pos.z * locBox1.axes.Yz) >
            locBox1.h.y + pBox0->h.x * abs.Yx + pBox0->h.y * abs.Yy + pBox0->h.z * abs.Yz) {
        return FALSE;
    }

    if (Math_Fabs(locBox1.pos.x * locBox1.axes.Zx + locBox1.pos.y * locBox1.axes.Zy + locBox1.pos.z * locBox1.axes.Zz) >
            locBox1.h.z + pBox0->h.x * abs.Zx + pBox0->h.y * abs.Zy + pBox0->h.z * abs.Zz) {
        return FALSE;
    }

    if (Math_Fabs(locBox1.pos.z * locBox1.axes.Xy - locBox1.pos.y * locBox1.axes.Xz) >
            pBox0->h.y * abs.Xz + pBox0->h.z * abs.Xy + locBox1.h.y * abs.Zx + locBox1.h.z * abs.Yx) {
        return FALSE;
    }

    if (Math_Fabs(locBox1.pos.z * locBox1.axes.Yy - locBox1.pos.y * locBox1.axes.Yz) >
            pBox0->h.y * abs.Yz + pBox0->h.z * abs.Yy + locBox1.h.x * abs.Zx + locBox1.h.z * abs.Xx) {
        return FALSE;
    }

    if (Math_Fabs(locBox1.pos.z * locBox1.axes.Zy - locBox1.pos.y * locBox1.axes.Zz) >
            pBox0->h.y * abs.Zz + pBox0->h.z * abs.Zy + locBox1.h.x * abs.Yx + locBox1.h.y * abs.Xx) {
        return FALSE;
    }

    if (Math_Fabs(locBox1.pos.x * locBox1.axes.Xz - locBox1.pos.z * locBox1.axes.Xx) >
            pBox0->h.x * abs.Xz + pBox0->h.z * abs.Xx + locBox1.h.y * abs.Zy + locBox1.h.z * abs.Yy) {
        return FALSE;
    }

    if (Math_Fabs(locBox1.pos.x * locBox1.axes.Yz - locBox1.pos.z * locBox1.axes.Yx) >
            pBox0->h.x * abs.Yz + pBox0->h.z * abs.Yx + locBox1.h.x * abs.Zy + locBox1.h.z * abs.Xy) {
        return FALSE;
    }

    if (Math_Fabs(locBox1.pos.x * locBox1.axes.Zz - locBox1.pos.z * locBox1.axes.Zx) >
            pBox0->h.x * abs.Zz + pBox0->h.z * abs.Zx + locBox1.h.x * abs.Yy + locBox1.h.y * abs.Xy) {
        return FALSE;
    }

    if (Math_Fabs(locBox1.pos.y * locBox1.axes.Xx - locBox1.pos.x * locBox1.axes.Xy) >
            pBox0->h.x * abs.Xy + pBox0->h.y * abs.Xx + locBox1.h.y * abs.Zz + locBox1.h.z * abs.Yz) {
        return FALSE;
    }

    if (Math_Fabs(locBox1.pos.y * locBox1.axes.Yx - locBox1.pos.x * locBox1.axes.Yy) >
            pBox0->h.x * abs.Yy + pBox0->h.y * abs.Yx + locBox1.h.x * abs.Zz + locBox1.h.z * abs.Xz) {
        return FALSE;
    }

    if (Math_Fabs(locBox1.pos.y * locBox1.axes.Zx - locBox1.pos.x * locBox1.axes.Zy) >
            pBox0->h.x * abs.Zy + pBox0->h.y * abs.Zx + locBox1.h.x * abs.Yz + locBox1.h.y * abs.Xz) {
        return FALSE;
    }

    return TRUE;
}

/*
================
Col_OBBSphereIntersect
================
*/
BOOL Col_OBBSphereIntersect(sColOBB *pBox, sColSphere *pSphere)
{
    u32 i;
    f32 d = 0.0f;
    f32 c;
    f32 b0;
    f32 b1;
    f32 e;
    sVec3 v;
    sVec3 sphereLocPos;

    v.x = pSphere->pos.x - pBox->pos.x;
    v.y = pSphere->pos.y - pBox->pos.y;
    v.z = pSphere->pos.z - pBox->pos.z;

    Vec3_MulMatTransp(&sphereLocPos, &v, &pBox->axes);

    for (i = 0; i < 3; i++) {
        b1 = ((f32 *) pBox)[i + 12];
        b0 = -b1;

        c = ((f32 *) &sphereLocPos)[i];

        if (c < b0) {
            e = c - b0;
            d += e * e;
        } else {
            if (c > b1) {
                e = c - b1;
                d += e * e;
            }
        }
    }
    return pSphere->r * pSphere->r >= d;
}

/*
================
Col_RayIntersect
================
*/
BOOL Col_RayIntersect(sColRay *pRay0, sColRay *pRay1, f32 *t0, f32 *t1)
{
    sVec3 u;
    sVec3 v;
    sVec3 w;
    f32 d;

    Vec3_Cross(&v, &pRay0->n, &pRay1->n);
    d = Vec3_Dot(&v, &v);

    if (d <= 0.001f) {
        return FALSE;
    }
    d = 1.0f / d;

    Vec3_Sub(&w, &pRay1->o, &pRay0->o);

    Vec3_Cross(&u, &w, &pRay1->n);
    *t0 = Vec3_Dot(&u, &v) * d;

    Vec3_Cross(&u, &w, &pRay0->n);
    *t1 = Vec3_Dot(&u, &v) * d;

    return TRUE;
}

/*
================
Col_RayABBIntersect
================
*/
BOOL Col_RayABBIntersect(sColRay *pRay, sColAABB *pBox, f32 *t)
{
    f32 tMin = 1.17549435e-38f;
    f32 tMax = 3.402823466e+38f;
    f32 e;
    f32 f;
    f32 *h;    // our name: XGRA has it
    sVec3 p;
    u32 i;

    Vec3_Sub(&p, &pBox->pos, &pRay->o);

    for (i = 0; i < 3; i++) {
        h = &((f32 *) pBox)[i + 3];

        e = ((f32 *) &p)[i];
        f = ((f32 *) pRay)[i + 3];

        if (Math_Fabs(f) > 1.1920929e-07f) {
            f32 t1;
            f32 t2;

            f = 1.0f / f;
            t1 = (e + *h) * f;
            t2 = (e - *h) * f;

            if (t1 > t2) {
                if (t2 > tMin) {
                    tMin = t2;
                }
                if (t1 < tMax) {
                    tMax = t1;
                }
            } else {
                if (t1 > tMin) {
                    tMin = t1;
                }
                if (t2 < tMax) {
                    tMax = t2;
                }
            }
            if (tMin > tMax || tMax < 0.0f) {
                return FALSE;
            }
            continue;
        }
        if (-e - *h > 0.0f || -e + *h < 0.0f) {
            return FALSE;
        }
    }

    if (tMin > 0.0f) {
        *t = tMin;
    } else {
        *t = tMax;
    }
    return TRUE;
}

/*
================
Col_RayOBBIntersect
================
*/
BOOL Col_RayOBBIntersect(sColRay *pRay, sColOBB *pBox, f32 *t)
{
    f32 tMin = 1.17549435e-38f;
    f32 tMax = 3.402823466e+38f;
    f32 e;
    f32 f;
    f32 *h;    // our name: XGRA has it
    sVec3 p;
    sVec3 *axis;
    u32 i;

    Vec3_Sub(&p, &pBox->pos, &pRay->o);

    for (i = 0; i < 3; i++) {
        axis = &(&pBox->pos)[i + 1];
        h = &((f32 *) pBox)[i + 12];

        e = Vec3_Dot(axis, &p);
        f = Vec3_Dot(axis, &pRay->n);

        if (Math_Fabs(f) > 1.1920929e-07f) {
            f32 t1;
            f32 t2;

            f = 1.0f / f;
            t1 = (e + *h) * f;
            t2 = (e - *h) * f;

            if (t1 > t2) {
                if (t2 > tMin) {
                    tMin = t2;
                }
                if (t1 < tMax) {
                    tMax = t1;
                }
            } else {
                if (t1 > tMin) {
                    tMin = t1;
                }
                if (t2 < tMax) {
                    tMax = t2;
                }
            }
            if (tMin > tMax || tMax < 0.0f) {
                return FALSE;
            }
            continue;
        }
        if (-e - *h > 0.0f || -e + *h < 0.0f) {
            return FALSE;
        }
    }

    if (tMin > 0.0f) {
        *t = tMin;
    } else {
        *t = tMax;
    }
    return TRUE;
}

/*
================
Col_RayTriIntersect
================
*/
BOOL Col_RayTriIntersect(sColRay *pRay, sColTri *pTri, f32 *t)
{
    f32 tt;
    sVec3 v;

    tt = -(pTri->d + Vec3_Dot(&pTri->n, &pRay->o)) / Vec3_Dot(&pTri->n, &pRay->n);

    v.x = pRay->o.x + tt * pRay->n.x;
    v.y = pRay->o.y + tt * pRay->n.y;
    v.z = pRay->o.z + tt * pRay->n.z;

    if (Col_PtInTriProjection(&v, pTri)) {
        *t = tt;
        return TRUE;
    }

    return FALSE;
}

/*
================
Col_RayQuadIntersect
================
*/
BOOL Col_RayQuadIntersect(sColRay *pRay, sColQuad *pQuad, f32 *t)
{
    f32 tt;
    sVec3 v;

    tt = -(pQuad->d + Vec3_Dot(&pQuad->n, &pRay->o)) / Vec3_Dot(&pQuad->n, &pRay->n);

    v.x = pRay->o.x + tt * pRay->n.x;
    v.y = pRay->o.y + tt * pRay->n.y;
    v.z = pRay->o.z + tt * pRay->n.z;

    if (Col_PtInQuad(&v, pQuad)) {
        *t = tt;
        return TRUE;
    }

    return FALSE;
}

/*
================
Col_RaySphereIntersect
================
*/
BOOL Col_RaySphereIntersect(sColRay *pRay, sColSphere *pSphere, f32 *t)
{
    sVec3 v;
    f32 a;    // our name: XGRA has it
    f32 b;    // our name: XGRA has it
    f32 rSq = pSphere->r * pSphere->r;
    f32 tt;

    Vec3_Sub(&v, &pSphere->pos, &pRay->o);
    a = Vec3_Dot(&v, &v);
    b = Vec3_Dot(&v, &pRay->n);

    tt = rSq - (a - b * b);
    if (tt < 0.0f) {
        return FALSE;
    }
    *t = b - Math_Sqrt(tt);
    return TRUE;
}

/*
================
Col_FrustumAABBIntersectFuzzy
================
*/
eFrustumColResult Col_FrustumAABBIntersectFuzzy(sColFrustum *pFrustum, sColAABB *pBox)
{
    u32 i;
    sVec3 v;
    sVec3 h;
    BOOL bIntersecting;

    bIntersecting = FALSE;

    for (i = 0; i < 6; i++) {
        sVec3 *n = &pFrustum->plane[i].n;    // our name: XGRA has it

        if (n->x >= 0.0f) {
            h.x = -pBox->h.x;
        } else {
            h.x = pBox->h.x;
        }
        if (n->y >= 0.0f) {
            h.y = -pBox->h.y;
        } else {
            h.y = pBox->h.y;
        }
        if (n->z >= 0.0f) {
            h.z = -pBox->h.z;
        } else {
            h.z = pBox->h.z;
        }

        Vec3_Add(&v, &pBox->pos, &h);
        if (Vec3_Dot(&v, n) + pFrustum->plane[i].d > 0.0f) {
            return FRUS_COL_OUTSIDE;
        }

        Vec3_Sub(&v, &pBox->pos, &h);
        if (Vec3_Dot(&v, n) + pFrustum->plane[i].d > 0.0f) {
            bIntersecting = TRUE;
        }
    }
    return bIntersecting ? FRUS_COL_INTERSECTING : FRUS_COL_INSIDE;
}

/*
================
Col_FrustumOBBIntersectFuzzy
================
*/
eFrustumColResult Col_FrustumOBBIntersectFuzzy(sColFrustum *pFrustum, sColOBB *pBox)
{
    u32 i;
    sVec3 v;
    f32 dp;
    f32 h;
    BOOL bIntersecting;

    bIntersecting = FALSE;

    for (i = 0; i < 6; i++) {
        sVec3 *n = &pFrustum->plane[i].n;    // our name: XGRA has it

        dp = Vec3_Dot(n, (sVec3 *) &pBox->axes.Xx);
        if (dp >= 0.0f) {
            h = pBox->h.x * dp;
        } else {
            h = -pBox->h.x * dp;
        }
        dp = Vec3_Dot(n, (sVec3 *) &pBox->axes.Yx);
        if (dp >= 0.0f) {
            h += pBox->h.y * dp;
        } else {
            h -= pBox->h.y * dp;
        }
        dp = Vec3_Dot(n, (sVec3 *) &pBox->axes.Zx);
        if (dp >= 0.0f) {
            h += pBox->h.z * dp;
        } else {
            h -= pBox->h.z * dp;
        }

        v.x = pBox->pos.x - h * n->x;
        v.y = pBox->pos.y - h * n->y;
        v.z = pBox->pos.z - h * n->z;
        if (Vec3_Dot(&v, n) + pFrustum->plane[i].d > 0.0f) {
            return FRUS_COL_OUTSIDE;
        }

        v.x = pBox->pos.x + h * n->x;
        v.y = pBox->pos.y + h * n->y;
        v.z = pBox->pos.z + h * n->z;
        if (Vec3_Dot(&v, n) + pFrustum->plane[i].d > 0.0f) {
            bIntersecting = TRUE;
        }
    }
    return bIntersecting ? FRUS_COL_INTERSECTING : FRUS_COL_INSIDE;
}

/*
================
Col_FrustumSphereIntersectFuzzy
================
*/
eFrustumColResult Col_FrustumSphereIntersectFuzzy(sColFrustum *pFrustum, sColSphere *pSphere)
{
    u32 i;
    f32 d;
    f32 rSq;
    BOOL bIntersecting;

    bIntersecting = FALSE;

    rSq = pSphere->r * pSphere->r;

    for (i = 0; i < 6; i++) {
        d = Vec3_Dot(&pFrustum->plane[i].n, &pSphere->pos) + pFrustum->plane[i].d;
        if (d > pSphere->r) {
            return FRUS_COL_OUTSIDE;
        } else if (d * d <= rSq) {
            bIntersecting = TRUE;
        }
    }
    return bIntersecting ? FRUS_COL_INTERSECTING : FRUS_COL_INSIDE;
}

/*
================
Col_SphereIntersect
================
*/
BOOL Col_SphereIntersect(sColSphere *pSphere0, sColSphere *pSphere1)
{
    sVec3 v;
    f32 rSq;

    rSq = pSphere0->r + pSphere1->r;
    rSq *= rSq;

    Vec3_Sub(&v, &pSphere0->pos, &pSphere1->pos);

    return rSq >= Vec3_Dot(&v, &v);
}

/*
================
Col_SphereCapsuleIntersect
================
*/
BOOL Col_SphereCapsuleIntersect(sColSphere *pSphere, sColCylinder *pCyl)
{
    sVec3 v;
    f32 r;
    f32 c;    // our name: XGRA has it
    f32 d;

    Vec3_Sub(&v, &pSphere->pos, &pCyl->pos);
    d = Vec3_Dot(&v, (sVec3 *) &pCyl->axes.Zx);

    if (-pSphere->r > d || pSphere->r + pCyl->h < d) {
        return FALSE;
    }
    r = pSphere->r + pCyl->r;

    c = Vec3_Dot(&v, (sVec3 *) &pCyl->axes.Xx);
    d = Vec3_Dot(&v, (sVec3 *) &pCyl->axes.Yx);

    return c * c + d * d <= r * r;
}

/*
================
_Col_TriOBBHierIntersect

Tests gpTAOHTri with a box, and if they meet with the up to eight boxes that this one is divided into. The smallest ones that meet the triangle go
into the list, by their offset from the middle of the whole box. pos is the box's number among those of its depth, index its place in gOHNodeDone.
Returns 1 when the whole box is done, so that no other triangle needs to be tested with it, else 0
================
*/
u32 _Col_TriOBBHierIntersect(sColOBB *pBox, sVec3 *pOffset, u32 depth, u32 pos, u32 index)
{
    u32 i;
    u32 j;
    u32 k;
    sVec3 dh;
    sColOBB pChildBox;
    u32 numChildrenDone;
    f32 fmin;    // our name: XGRA has it
    f32 fmax;
    f32 dp;
    f32 *h;    // our name: XGRA has it
    sVec3 *pAxis;    // our name: XGRA has it

    numChildrenDone = 0;

    // the axes that can separate a triangle from a box: its normal, the box's three axes, and each edge crossed with each of these. All boxes of
    // the hierarchy have the same axes, so the triangle's part of each is only worked out for the first one
    if (depth == 0) {
        _Col_ProjectOBBOnAxis(&gpTAOHTri->n, pBox, &fmin, &fmax);

        if (-gpTAOHTri->d > fmax || -gpTAOHTri->d < fmin) {
            return 0;
        }

        for (i = 0; i < 3; i++) {
            j = i + 9;

            pAxis = &((sVec3 *) &pBox->axes.Xx)[i];

            _Col_ProjectTriOnAxis(pAxis, gpTAOHTri->v, &gTAOHTriProjMin[j], &gTAOHTriProjMax[j]);

            h = &((f32 *) &pBox->h)[i];
            dp = Vec3_Dot(pAxis, &pBox->pos);
            fmin = dp - *h;
            fmax = dp + *h;

            if (fmax < gTAOHTriProjMin[j] || gTAOHTriProjMax[j] < fmin) {
                return 0;
            }
        }

        for (i = 0; i < 3; i++) {
            for (j = 0; j < 3; j++) {
                u32 k = i * 3 + j;

                pAxis = &((sVec3 *) &pBox->axes.Xx)[j];
                Vec3_Cross(&gTAOHTExOA[k], &gpTAOHTri->e[i], pAxis);

                _Col_ProjectTriOnAxis(&gTAOHTExOA[k], gpTAOHTri->v, &gTAOHTriProjMin[k], &gTAOHTriProjMax[k]);

                _Col_ProjectOBBOnAxis(&gTAOHTExOA[k], pBox, &fmin, &fmax);

                if (fmax < gTAOHTriProjMin[k] || gTAOHTriProjMax[k] < fmin) {
                    return 0;
                }
            }
        }
    } else {
        _Col_ProjectOBBOnAxis(&gpTAOHTri->n, pBox, &fmin, &fmax);

        if (-gpTAOHTri->d > fmax || -gpTAOHTri->d < fmin) {
            return 0;
        }

        for (i = 0; i < 3; i++) {
            j = i + 9;

            pAxis = &((sVec3 *) &pBox->axes.Xx)[i];

            h = &((f32 *) &pBox->h)[i];
            dp = Vec3_Dot(pAxis, &pBox->pos);
            fmin = dp - *h;
            fmax = dp + *h;

            if (fmax < gTAOHTriProjMin[j] || gTAOHTriProjMax[j] < fmin) {
                return 0;
            }
        }

        for (i = 0; i < 3; i++) {
            for (j = 0; j < 3; j++) {
                u32 k = i * 3 + j;

                _Col_ProjectOBBOnAxis(&gTAOHTExOA[k], pBox, &fmin, &fmax);

                if (fmax < gTAOHTriProjMin[k] || gTAOHTriProjMax[k] < fmin) {
                    return 0;
                }
            }
        }
    }
    if (depth >= gOHMaxDepth) {
        memcpy(&gpaOHIntPts[*gpNumOHIntPts], pOffset, sizeof(sVec3));
        gapTAOHIntTris[*gpNumOHIntPts] = gpTAOHTri;
        (*gpNumOHIntPts)++;
        gOHNodeDone[index] = 1;
        return 1;
    }

    memcpy(&pChildBox.axes, &pBox->axes, sizeof(sMat33));

    Vec3_Mul(&dh, &pBox->h, &gOBBHier[depth].posOffset);
    Vec3_Sub(&pChildBox.h, &pBox->h, &dh);

    for (i = 0; i <= gOBBHier[depth].numDiv[2]; i++) {
        sVec3 dz;

        Vec3_ScaleCopy(&dz, (sVec3 *) &pBox->axes.Zx, dh.z);

        for (j = 0; j <= gOBBHier[depth].numDiv[1]; j++) {
            sVec3 dy;

            Vec3_ScaleCopy(&dy, (sVec3 *) &pBox->axes.Yx, dh.y);

            for (k = 0; k <= gOBBHier[depth].numDiv[0]; k++) {
                u32 childPos;
                u32 childIndex;
                sVec3 dx;
                sVec3 childOffset;

                childPos = i * 4 + j * 2 + k + pos * 8;
                childIndex = gOBBHier[depth].start + childPos;

                if (gOHNodeDone[childIndex]) {
                    numChildrenDone++;
                } else {
                    Vec3_ScaleCopy(&dx, (sVec3 *) &pBox->axes.Xx, dh.x);

                    Vec3_Add(&childOffset, pOffset, &dh);

                    // for a disc the corners of the box don't count
                    if (depth + 1 >= gOHMaxDepth && childOffset.y * childOffset.y + childOffset.z * childOffset.z >= gTAOHRadiusSq) {
                        gOHNodeDone[childIndex] = 1;
                        numChildrenDone++;
                    } else {
                        pChildBox.pos.x = pBox->pos.x + dx.x + dy.x + dz.x;
                        pChildBox.pos.y = pBox->pos.y + dx.y + dy.y + dz.y;
                        pChildBox.pos.z = pBox->pos.z + dx.z + dy.z + dz.z;

                        numChildrenDone += _Col_TriOBBHierIntersect(&pChildBox, &childOffset, depth + 1, childPos, childIndex);
                    }
                }

                dh.x = -dh.x;
            }

            dh.y = -dh.y;
        }

        dh.z = -dh.z;
    }

    if (numChildrenDone == i * j * k) {
        gOHNodeDone[index] = 1;
        return 1;
    }

    return 0;
}

/*
================
Col_TriArrayOBBHierIntersect

The places in a box that a number of triangles reach. The box is divided depthX times along its first axis, and so on; paIntPts gets the middle of
each part that meets a triangle, apIntTris the first triangle that does. With bDisc the box stands for a disc around its first axis
================
*/
void Col_TriArrayOBBHierIntersect(sColTri *paTris, u32 numTris, sColOBB *pBox, u32 depthX, u32 depthY, u32 depthZ, sVec3 *paIntPts,
        sColTri **apIntTris, u32 *pNumIntPts, BOOL bDisc)
{
    u32 i;
    sVec3 offset = { 0 };

    *pNumIntPts = 0;

    memset(gOHNodeDone, 0, sizeof(gOHNodeDone));

    gpaOHIntPts = paIntPts;
    gapTAOHIntTris = apIntTris;
    gpNumOHIntPts = pNumIntPts;

    _Col_SetupOBBHier(depthX, depthY, depthZ);

    if (bDisc) {
        gTAOHRadiusSq = pBox->h.y * pBox->h.y;
    } else {
        gTAOHRadiusSq = FLT_MAX;
    }

    for (i = 0; i < numTris; i++) {
        gpTAOHTri = &paTris[i];
        if (_Col_TriOBBHierIntersect(pBox, &offset, 0, 0, 0)) {
            return;
        }
    }
}

/*
================
_Col_OBBHierIntersect
================
*/
void _Col_OBBHierIntersect(sColOBB *pBox, sVec3 *pOffset, u32 depth)
{
    u32 i;
    u32 j;
    u32 k;
    sVec3 dh;
    sColOBB pChildBox;

    if (!Col_OBBIntersect(pBox, gpOHBox)) {
        return;
    }
    if (depth >= gOHMaxDepth) {
        memcpy(&gpaOHIntPts[*gpNumOHIntPts], pOffset, sizeof(gpaOHIntPts[*gpNumOHIntPts]));
        (*gpNumOHIntPts)++;
    } else {
        memcpy(&pChildBox.axes, &pBox->axes, sizeof(pChildBox.axes));

        Vec3_Mul(&dh, &pBox->h, &gOBBHier[depth].posOffset);
        Vec3_Sub(&pChildBox.h, &pBox->h, &dh);

        for (i = 0; i <= gOBBHier[depth].numDiv[2]; i++) {
            sVec3 dz;

            Vec3_ScaleCopy(&dz, (sVec3 *) &pBox->axes.Zx, dh.z);

            for (j = 0; j <= gOBBHier[depth].numDiv[1]; j++) {
                sVec3 dy;

                Vec3_ScaleCopy(&dy, (sVec3 *) &pBox->axes.Yx, dh.y);

                for (k = 0; k <= gOBBHier[depth].numDiv[0]; k++) {
                    sVec3 dx;
                    sVec3 childOffset;

                    Vec3_ScaleCopy(&dx, (sVec3 *) &pBox->axes.Xx, dh.x);

                    Vec3_Add(&childOffset, pOffset, &dh);

                    pChildBox.pos.x = pBox->pos.x + dx.x + dy.x + dz.x;
                    pChildBox.pos.y = pBox->pos.y + dx.y + dy.y + dz.y;
                    pChildBox.pos.z = pBox->pos.z + dx.z + dy.z + dz.z;

                    _Col_OBBHierIntersect(&pChildBox, &childOffset, depth + 1);

                    dh.x = -dh.x;
                }

                dh.y = -dh.y;
            }

            dh.z = -dh.z;
        }
    }
}

/*
================
Col_OBBHierIntersect

The places at which two boxes meet, for each of them the middles of the parts that meet the other box
================
*/
void Col_OBBHierIntersect(sColOBB *pBox0, u32 depthX0, u32 depthY0, u32 depthZ0, sColOBB *pBox1, u32 depthX1, u32 depthY1,
        u32 depthZ1, sVec3 *paIntPts0, u32 *pNumIntPts0, sVec3 *paIntPts1, u32 *pNumIntPts1)
{
    sVec3 offset = { 0 };

    *pNumIntPts0 = 0;
    *pNumIntPts1 = 0;

    _Col_SetupOBBHier(depthX0, depthY0, depthZ0);

    gpaOHIntPts = paIntPts0;
    gpNumOHIntPts = pNumIntPts0;
    gpOHBox = pBox1;
    _Col_OBBHierIntersect(pBox0, &offset, 0);

    _Col_SetupOBBHier(depthX1, depthY1, depthZ1);

    if (*pNumIntPts0) {
        gpaOHIntPts = paIntPts1;
        gpNumOHIntPts = pNumIntPts1;
        gpOHBox = pBox0;
        _Col_OBBHierIntersect(pBox1, &offset, 0);
    }
}
