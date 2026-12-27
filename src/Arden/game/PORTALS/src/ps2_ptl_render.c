// ps2_ptl_render.c -- the way from cell to cell through the portals that can be seen, and drawing one shape of the level

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

/*
================
_Ptl_UpdateCellsVisibility

Marks a cell as seen in this frame and enters it in gaVisCells, then goes through each of its active portals into the next one that
isn't marked yet. pRect is the part of the screen that this cell is seen in, pFrus the space behind it. Portals that leave less than
5 pixels in a direction are left out
================
*/
void _Ptl_UpdateCellsVisibility(sCell *pCell, sRect *pRect, sColFrustum *pFrus)
{
    u32 i;
    u32 j;
    sMat44 camMat;
    sMat44 matTrans;
    sMat44 matRot;

    pCell->frameNumber = gRdr.frameNumber;
    gaVisCells[gNumVisCells].pCell = pCell;
    memcpy(&gaVisCells[gNumVisCells].frus, pFrus, sizeof(sColFrustum));
    gNumVisCells++;

    // from the world to the camera
    Mat44_SetIdentity(&matRot);
    memcpy(&matRot.Xx, &gpCamera->mat.Xx, sizeof(sVec3));
    memcpy(&matRot.Yx, &gpCamera->mat.Yx, sizeof(sVec3));
    memcpy(&matRot.Zx, &gpCamera->mat.Zx, sizeof(sVec3));
    Mat44_CopyTransp(&matRot, &matRot);
    Mat44_SetIdentity(&matTrans);
    matTrans.Wx = -gpCamera->pos.x;
    matTrans.Wy = -gpCamera->pos.y;
    matTrans.Wz = -gpCamera->pos.z;
    Mat44_Mul(&camMat, &matTrans, &matRot);

    for (i = 0; i < pCell->numPtls; i++) {
        sPortal *pPortal = pCell->pPtlsList[i];
        sVec3 v[8];
        u32 nv;
        sRect rc;
        sCell *pNextCell = NULL;

        if (!pPortal->bActive) {
            continue;
        }

        if (pPortal->aCells[0] == pCell) {
            pNextCell = pPortal->aCells[1];
        } else if (pPortal->aCells[1] == pCell) {
            pNextCell = pPortal->aCells[0];
        }
        if (!pNextCell || Ptl_IsCellVisible(pNextCell)) {
            continue;
        }

        nv = _Ptl_ClipPortalToFrustum(pPortal, pFrus, v, &camMat);
        if (nv == 0) {
            continue;
        }

        // the part of the screen that the portal takes up
        rc.left = pRect->right;
        rc.top = pRect->bottom;
        rc.right = pRect->left;
        rc.bottom = pRect->top;
        for (j = 0; j < nv; j++) {
            float ooz = 1.0f / v[j].z;
            float x = v[j].x * ooz * gpCamera->dValX + (gRdr.drawWd >> 1);
            float y = v[j].y * ooz * gpCamera->dValY + (gRdr.drawHt >> 1);

            rc.left = MIN(rc.left, x);
            rc.right = MAX(rc.right, x);
            rc.top = MIN(rc.top, y);
            rc.bottom = MAX(rc.bottom, y);
        }

        rc.left = MAX(rc.left, pRect->left);
        rc.right = MIN(rc.right, pRect->right);
        rc.top = MAX(rc.top, pRect->top);
        rc.bottom = MIN(rc.bottom, pRect->bottom);
        if (rc.right - rc.left >= 5.0f && rc.bottom - rc.top >= 5.0f) {
            sColFrustum frus;

            _Ptl_GetScreenRect3D(&rc, v);
            _Ptl_FrustumFromScreenRect3D(&frus, v);
            _Ptl_UpdateCellsVisibility(pNextCell, &rc, &frus);
        }
    }
}

/*
================
Ptl_TestCul

Tests the sphere around a shape against what the camera sees. Sets 0x4000 in its flags if it can't be seen, and 4 if nothing of it has
to be cut off at the edges of the picture
================
*/
void Ptl_TestCul(sRdrShape *pShape, sMat33 *pMat, sVec3 *pPos)
{
    u32 bClipEnabled;
    sVec3 pos;

    pShape->flags = 0;

    Vec3_MulMat(&pos, &pShape->offsetC, pMat);
    Vec3_AddEq(&pos, pPos);
    if (Rdr_SphereViewConeReject(&pos, pShape->radius, &bClipEnabled)) {
        pShape->flags |= 0x4000;
    }
    if (!bClipEnabled) {
        pShape->flags |= 4;
    }
}

/*
================
Ptl_RenderBCShape

Draws a shape of the level, if the camera can see it
================
*/
void Ptl_RenderBCShape(sBCShape *pBCShape)
{
    Ptl_TestCul(pBCShape->pRdrShape, &pBCShape->wRot, &pBCShape->wTrans);
    if (((sRdrShape *) pBCShape->pRdrShape)->flags & 0x4000) {
        return;
    }

    if (pBCShape->pLMTex && lampDebugMode) {
        Rdr_TexUploadPath2(pBCShape->pLMTex);
        gRdr.pSXDTexture = pBCShape->pLMTex;
    }
    Rdr_ShapeRender(pBCShape->pRdrShape, &pBCShape->wRot, &pBCShape->wTrans);
}
