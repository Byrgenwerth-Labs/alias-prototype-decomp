// ptl_render.c -- which cells of the level can be seen from the camera, and drawing them

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/rdr2/inc/ps2_rdr_primbuffers.h"
#include "Core/game/rdr2/inc/ps2_rdr.h"
#include "Core/game/maths/inc/maths.h"
#include "Arden/game/BCWorld/inc/bcworld.h"

/*
================
_Ptl_DrawViewspaceLine

Draws a line whose ends are given as the camera sees them
================
*/
void _Ptl_DrawViewspaceLine(sVec3 *pPos0, sVec3 *pPos1, sRdrRGBA *pCol)
{
    sRdrPBVFLine linePoint[2];
    sRdrPrimBufEntry prim;
    sVec3 wPos0;
    sVec3 wPos1;

    Vec3_MulMat(&wPos0, pPos0, &gpCamera->mat);
    Vec3_AddEq(&wPos0, &gpCamera->pos);
    Vec3_MulMat(&wPos1, pPos1, &gpCamera->mat);
    Vec3_AddEq(&wPos1, &gpCamera->pos);

    Rdr_PrimInitLinePersp(&prim);
    prim.basicPrimType = RDR_BASICPRIMSHADER_ALPHABLEND_NOZ;
    Rdr_PrimSetLineColour(linePoint, pCol->r, pCol->g, pCol->b, pCol->a);
    Vec3_Copy((sVec3 *) &linePoint[0], &wPos0);
    Vec3_Copy((sVec3 *) &linePoint[1], &wPos1);
    Rdr_PrimBufferAdd(RDR_PRIMBUF_LINE, &prim, 2, (u8 *) linePoint);
}

/*
================
_Ptl_DrawScreenRect3D

Draws the four sides of a rectangle from _Ptl_GetScreenRect3D
================
*/
void _Ptl_DrawScreenRect3D(sVec3 *v, sRdrRGBA *pClr)
{
    _Ptl_DrawViewspaceLine(&v[0], &v[1], pClr);
    _Ptl_DrawViewspaceLine(&v[1], &v[2], pClr);
    _Ptl_DrawViewspaceLine(&v[2], &v[3], pClr);
    _Ptl_DrawViewspaceLine(&v[3], &v[0], pClr);
}

/*
================
_Ptl_ClipToPlane

Cuts off what of a polygon with nvIn corners lies on the side of a plane that its normal points to. Writes the corners that are
left to pVOut, which needs room for one more than nvIn, and returns their number
================
*/
u32 _Ptl_ClipToPlane(u32 nvIn, sVec3 *pVIn, sVec3 *pN, f32 d, sVec3 *pVOut)
{
    u32 i = nvIn - 1;
    u32 j;
    u32 nvOut = 0;

    for (j = 0; j < nvIn; j++) {
        BOOL v0In = Vec3_Dot(pN, &pVIn[i]) + d <= 0.0f;
        BOOL v1In = Vec3_Dot(pN, &pVIn[j]) + d <= 0.0f;

        if (v0In) {
            if (v1In) {
                *pVOut = pVIn[j];
                nvOut++;
                pVOut++;
            } else {
                // the edge leaves the inner side: only the point where it meets the plane
                sVec3 e;
                f32 t;

                Vec3_Sub(&e, &pVIn[j], &pVIn[i]);
                t = -(d + Vec3_Dot(pN, &pVIn[i])) / Vec3_Dot(pN, &e);

                pVOut->x = pVIn[i].x + t * e.x;
                pVOut->y = pVIn[i].y + t * e.y;
                pVOut->z = pVIn[i].z + t * e.z;

                nvOut++;
                pVOut++;
            }
        } else if (v1In) {
            // the edge comes back: that point and the corner
            sVec3 e;
            f32 t;

            Vec3_Sub(&e, &pVIn[j], &pVIn[i]);
            t = -(d + Vec3_Dot(pN, &pVIn[i])) / Vec3_Dot(pN, &e);

            pVOut->x = pVIn[i].x + t * e.x;
            pVOut->y = pVIn[i].y + t * e.y;
            pVOut->z = pVIn[i].z + t * e.z;

            pVOut++;
            *pVOut = pVIn[j];
            nvOut += 2;
            pVOut++;
        }
        i = j;
    }
    return nvOut;
}

/*
================
_Ptl_ClipPortalToFrustum

Writes the part of a portal that lies in pFrus to pVOut, as the camera sees it. Returns the number of its corners, 0 if nothing of
the portal can be seen
================
*/
u32 _Ptl_ClipPortalToFrustum(sPortal *pPortal, sColFrustum *pFrus, sVec3 *pVOut, sMat44 *pCamMat)
{
    sVec3 vv[8];
    u32 i; // our name
    u32 nv; // our name

    for (i = 0; i < 4; i++) {
        Vec3_MulMat44(&pVOut[i], &pPortal->colQuad.v[i], pCamMat);
    }

    nv = _Ptl_ClipToPlane(4, pVOut, &pFrus->plane[0].n, pFrus->plane[0].d, vv);
    nv = _Ptl_ClipToPlane(nv, vv, &pFrus->plane[1].n, pFrus->plane[1].d, pVOut);
    nv = _Ptl_ClipToPlane(nv, pVOut, &pFrus->plane[2].n, pFrus->plane[2].d, vv);
    nv = _Ptl_ClipToPlane(nv, vv, &pFrus->plane[3].n, pFrus->plane[3].d, pVOut);
    nv = _Ptl_ClipToPlane(nv, pVOut, &pFrus->plane[4].n, pFrus->plane[4].d, vv);
    nv = _Ptl_ClipToPlane(nv, vv, &pFrus->plane[5].n, pFrus->plane[5].d, pVOut);
    return nv;
}

/*
================
_Ptl_GetScreenRect3D

The corners of a rectangle of the screen as points in front of the camera, at the distance 1. pRect is in pixels
================
*/
void _Ptl_GetScreenRect3D(sRect *pRect, sVec3 *v)
{
    f32 h = Rdr_GetDrawHt() * 0.5f;
    f32 w = Rdr_GetDrawWd() * 0.5f;
    f32 dx = w * gpCamera->projInfo.cosHalfFovH / gpCamera->projInfo.sinHalfFovH;
    f32 dy = h * gpCamera->projInfo.cosHalfFovV / gpCamera->projInfo.sinHalfFovV;

    v[0].x = (pRect->left - w) / dx;
    v[0].y = (h - pRect->top) / dy;
    v[0].z = 1.0f;

    v[1].x = (pRect->right - w) / dx;
    v[1].y = (h - pRect->top) / dy;
    v[1].z = 1.0f;

    v[2].x = (pRect->right - w) / dx;
    v[2].y = (h - pRect->bottom) / dy;
    v[2].z = 1.0f;

    v[3].x = (pRect->left - w) / dx;
    v[3].y = (h - pRect->bottom) / dy;
    v[3].z = 1.0f;
}

/*
================
_Ptl_PlaneFrom3Pts

The plane through three points: every point p on it has pN * p + *pD = 0
================
*/
void _Ptl_PlaneFrom3Pts(sVec3 *pV0, sVec3 *pV1, sVec3 *pV2, sVec3 *pN, f32 *pD)
{
    sVec3 e0;
    sVec3 e1;

    Vec3_Sub(&e0, pV2, pV0);
    Vec3_Sub(&e1, pV1, pV0);
    Vec3_Cross(pN, &e0, &e1);
    Vec3_Normalise(pN);
    *pD = -Vec3_Dot(pN, pV0);
}

/*
================
_Ptl_FrustumFromScreenRect3D

The space that is seen through a rectangle from _Ptl_GetScreenRect3D: its four sides, the camera's own plane and the farthest one
that is drawn. The normals point outwards
================
*/
void _Ptl_FrustumFromScreenRect3D(sColFrustum *pFrus, sVec3 *pRc)
{
    sVec3 v = { 0.0f, 0.0f, 0.0f };

    _Ptl_PlaneFrom3Pts(&v, &pRc[3], &pRc[0], &pFrus->plane[0].n, &pFrus->plane[0].d);
    _Ptl_PlaneFrom3Pts(&v, &pRc[0], &pRc[1], &pFrus->plane[1].n, &pFrus->plane[1].d);
    _Ptl_PlaneFrom3Pts(&v, &pRc[1], &pRc[2], &pFrus->plane[2].n, &pFrus->plane[2].d);
    _Ptl_PlaneFrom3Pts(&v, &pRc[2], &pRc[3], &pFrus->plane[3].n, &pFrus->plane[3].d);

    pFrus->plane[4].n.x = 0.0f;
    pFrus->plane[4].n.y = 0.0f;
    pFrus->plane[4].n.z = -1.0f;
    pFrus->plane[4].d = 0.0f;

    pFrus->plane[5].n.x = 0.0f;
    pFrus->plane[5].n.y = 0.0f;
    pFrus->plane[5].n.z = 1.0f;
    pFrus->plane[5].d = -gpCamera->projInfo.maxViewZ;
}

/*
================
_Ptl_DrawPtlRect

Draws the four sides of a portal in blue
================
*/
void _Ptl_DrawPtlRect(sPortal *pPtl)
{
    sRdrPBVFLine linePoint[2];
    sRdrPrimBufEntry prim;

    Rdr_PrimInitLinePersp(&prim);
    prim.basicPrimType = RDR_BASICPRIMSHADER_ALPHABLEND_NOZ;
    Rdr_PrimSetLineColour(linePoint, 0, 0, 255, 128);

    Vec3_Copy((sVec3 *) &linePoint[0], &pPtl->colQuad.v[0]);
    Vec3_Copy((sVec3 *) &linePoint[1], &pPtl->colQuad.v[1]);
    Rdr_PrimBufferAdd(RDR_PRIMBUF_LINE, &prim, 2, (u8 *) linePoint);

    Vec3_Copy((sVec3 *) &linePoint[0], &pPtl->colQuad.v[1]);
    Vec3_Copy((sVec3 *) &linePoint[1], &pPtl->colQuad.v[2]);
    Rdr_PrimBufferAdd(RDR_PRIMBUF_LINE, &prim, 2, (u8 *) linePoint);

    Vec3_Copy((sVec3 *) &linePoint[0], &pPtl->colQuad.v[2]);
    Vec3_Copy((sVec3 *) &linePoint[1], &pPtl->colQuad.v[3]);
    Rdr_PrimBufferAdd(RDR_PRIMBUF_LINE, &prim, 2, (u8 *) linePoint);

    Vec3_Copy((sVec3 *) &linePoint[0], &pPtl->colQuad.v[3]);
    Vec3_Copy((sVec3 *) &linePoint[1], &pPtl->colQuad.v[0]);
    Rdr_PrimBufferAdd(RDR_PRIMBUF_LINE, &prim, 2, (u8 *) linePoint);
}

/*
================
Ptl_UpdateCellsVisibility

Finds out which cells can be seen from the camera, starting in its own cell with the whole screen
================
*/
void Ptl_UpdateCellsVisibility(void)
{
    sRect rc;
    sVec3 v[4];
    sColFrustum frus;

    gNumVisCells = 0;

    rc.left = 0.0f;
    rc.top = 0.0f;
    rc.right = Rdr_GetDrawWd();
    rc.bottom = Rdr_GetDrawHt();

    _Ptl_GetScreenRect3D(&rc, v);
    _Ptl_FrustumFromScreenRect3D(&frus, v);
    _Ptl_UpdateCellsVisibility(gpCurCell, &rc, &frus);
}

/*
================
Ptl_IsCellVisible

Whether a cell can be seen in this frame
================
*/
BOOL Ptl_IsCellVisible(sCell *pCell)
{
    return pCell->frameNumber == gRdr.frameNumber;
}

/*
================
Ptl_RenderVisibleCells

Draws what belongs to the cells that can be seen. Something that lies in several of them is drawn only once
================
*/
void Ptl_RenderVisibleCells(void)
{
    u32 i;
    u32 j;

    for (i = 0; i < gNumVisCells; i++) {
        sCell *pCell = gaVisCells[i].pCell;

        for (j = 0; j < pCell->numObj; j++) {
            if (!BCShape_IsDrawn(pCell->pBCShapeList[j])) {
                Ptl_RenderBCShape(pCell->pBCShapeList[j]);
                BCShape_SetDrawn(pCell->pBCShapeList[j]);
            }
        }
    }
}
