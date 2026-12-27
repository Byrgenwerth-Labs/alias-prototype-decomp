// ps2_rdr_shape.c -- draws shapes: models of one piece, with one matrix

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/rdr2/inc/ps2_rdr_mem.h"
#include "Core/game/rdr2/inc/ps2_rdr_dma.h"
#include "Core/game/rdr2/inc/ps2_rdr_vu.h"

sVUConst gaVUConst[2];

/*
================
Rdr_ShapeInit

Makes both blocks of constants. The frames take turns with them
================
*/
void Rdr_ShapeInit(void)
{
    SetupConstBlk(&gaVUConst[0]);
    SetupConstBlk(&gaVUConst[1]);
}

/*
================
SetupConstBlk

Fills in the constants of the program that draws shapes: the limits of the screen, the size of its numbers, and the tags of two packets for triangles
that were cut off at the edge
================
*/
void SetupConstBlk(sVUConst *pConst)
{
    memset(pConst, 0, sizeof(sVUConst));

    Vec4_Set(&pConst->swScissor, 1500.0f, 1500.0f, 0.01f, 0.0f);
    Vec4_Set(&pConst->screenVec, 2048.0f, 2048.0f, 1.0f / (f32) (1 << 27), 2046.0f);

    ((u64 *) &pConst->gif1)[0] = SCE_GIF_SET_TAG(3, 1, 0, 0, 0, 3);
    ((u64 *) &pConst->gif1)[1] = 0x512;    // ST, RGBAQ, XYZ2

    *(u32 *) &pConst->gifData1[1].w = 0x7F;
    *(u32 *) &pConst->gifData1[4].w = 0x7F;
    *(u32 *) &pConst->gifData1[7].w = 0x7F;

    ((u64 *) &pConst->gif2)[0] = SCE_GIF_SET_TAG(3, 1, 0, 0, 0, 3);
    ((u64 *) &pConst->gif2)[1] = 0x512;

    *(u32 *) &pConst->gifData2[1].w = 0x7F;
    *(u32 *) &pConst->gifData2[4].w = 0x7F;
    *(u32 *) &pConst->gifData2[7].w = 0x7F;
}

/*
================
Rdr_ShapeConstruct

Has to be called once for a shape that was loaded: its addresses count from its own start, and its pictures are numbers of pTexFixList. A part without
a picture gets a white one, and so do all without a list
================
*/
void Rdr_ShapeConstruct(sRdrShape *pShape, sTexFixList *pTexFixList)
{
    u32 lp;
    u32 numPrims = 0;

    if (pShape->vtxArrayInfo.pCount) {
        pShape->vtxArrayInfo.pCount = (sVec4 *) ((u32) pShape->vtxArrayInfo.pCount + (u32) pShape);
    }
    if (pShape->vtxArrayInfo.pUV) {
        pShape->vtxArrayInfo.pUV = (sVec4 *) ((u32) pShape->vtxArrayInfo.pUV + (u32) pShape);
    }
    if (pShape->vtxArrayInfo.pUV2) {
        pShape->vtxArrayInfo.pUV2 = (sVec4 *) ((u32) pShape->vtxArrayInfo.pUV2 + (u32) pShape);
    }
    if (pShape->vtxArrayInfo.pRGB2) {
        pShape->vtxArrayInfo.pRGB2 = (sVec4 *) ((u32) pShape->vtxArrayInfo.pRGB2 + (u32) pShape);
    }
    if (pShape->vtxArrayInfo.pPos) {
        pShape->vtxArrayInfo.pPos = (sVec4 *) ((u32) pShape->vtxArrayInfo.pPos + (u32) pShape);
    }
    if (pShape->vtxArrayInfo.pVNorm) {
        pShape->vtxArrayInfo.pVNorm = (sVec4 *) ((u32) pShape->vtxArrayInfo.pVNorm + (u32) pShape);
    }

    pShape->pPrim = (sRdrPrim *) ((u32) pShape->pPrim + (u32) pShape);

    for (lp = 0; lp < pShape->numBasicPrimTypes; lp++) {
        numPrims += pShape->numPrims[lp];
    }

    if (pTexFixList) {
        for (lp = 0; lp < numPrims; lp++) {
            pShape->pPrim[lp].pPacket = (sRdrPrimPacket *) ((u32) pShape + (u32) pShape->pPrim[lp].pPacket);
            if ((s32) pShape->pPrim[lp].pTexObj[0] == -1) {
                pShape->pPrim[lp].pTexObj[0] = gpWhiteTexture;
            } else {
                pShape->pPrim[lp].pTexObj[0] = pTexFixList[(u32) pShape->pPrim[lp].pTexObj[0]].pTexture;
            }
        }
    } else {
        for (lp = 0; lp < numPrims; lp++) {
            pShape->pPrim[lp].pPacket = (sRdrPrimPacket *) ((u32) pShape + (u32) pShape->pPrim[lp].pPacket);
            pShape->pPrim[lp].pTexObj[0] = gpWhiteTexture;
        }
    }
}

/*
================
Rdr_ShapeRender

Draws a shape at pPos with the rotation pMat. Its transparent parts wait until everything else is drawn. If it has normals, its colours are worked out
from the lights that are set. A shape with the flag 0x4000 isn't drawn
================
*/
void Rdr_ShapeRender(sRdrShape *pShape, sMat33 *pMat, sVec3 *pPos)
{
    sVec3 vec;
    sVec3 vec2;
    sMat33 mat;
    u32 plp;
    u32 bplp;
    sMat44 *pM;
    float dx;
    float dy;
    float sz;
    sRdrCamera *pCamera;
    sRdrPrim *pPrim;
    sVUPL *pVUPL;    // our name

    if (pShape->flags & 0x4000) {
        return;
    }

    if (pShape->numVertNorm) {
        pShape->vtxArrayInfo.pRGB2 = (sVec4 *) Rdr_LightShape(pShape, pMat, 0);
    }

    pCamera = gpCamera;

    pVUPL = Rdr_MemAlloc(sizeof(sVUPL));

    Vec3_Sub(&vec, &pCamera->pos, pPos);
    Vec3_MulMatTransp((sVec3 *) &pVUPL->camPos, &vec, pMat);

    pVUPL->dval.x = pCamera->dValX;
    pVUPL->dval.y = pCamera->dValY;
    pVUPL->dval.z = gViewMatrix.Wz;

    Mat33_MulTranspRight(&mat, pMat, &pCamera->mat);
    Vec3_Sub(&vec2, pPos, &pCamera->pos);
    Vec3_MulMatTransp(&vec, &vec2, &pCamera->mat);

    sz = 1.0f / pVUPL->dval.z;
    pM = (sMat44 *) pVUPL->mat;
    dx = pVUPL->dval.x * sz;
    dy = pVUPL->dval.y * sz;

    pM->Xx = mat.Xx * dx; pM->Xy = mat.Xy * dy; pM->Xz = 0.0f; pM->Xw = mat.Xz * sz;
    pM->Yx = mat.Yx * dx; pM->Yy = mat.Yy * dy; pM->Yz = 0.0f; pM->Yw = mat.Yz * sz;
    pM->Zx = mat.Zx * dx; pM->Zy = mat.Zy * dy; pM->Zz = 0.0f; pM->Zw = mat.Zz * sz;
    pM->Wx = vec.x * dx;  pM->Wy = vec.y * dy;  pM->Wz = 1.0f; pM->Ww = vec.z * sz;

    for (bplp = 0, pPrim = pShape->pPrim; bplp < pShape->numBasicPrimTypes; bplp++) {
        if (pShape->basicPrimTypes[bplp] < RDR_BASICPRIMSHADER_ALPHABLEND) {
            for (plp = 0; plp < pShape->numPrims[bplp]; plp++, pPrim++) {
                Rdr_TexUploadPath2(pPrim->pTexObj[0]);
            }
        }
    }

    Rdr_AddDmaRefUnpack(RDR_DMA_VIF1, pVUPL, VUPL_QW, VUPL_CAMPOS, UNPACK_V4_32, VUPL_QW);

    gRdr.pVtxArrayInfo = &pShape->vtxArrayInfo;

    for (bplp = 0, pPrim = pShape->pPrim; bplp < pShape->numBasicPrimTypes; bplp++) {
        if (pShape->basicPrimTypes[bplp] >= RDR_BASICPRIMSHADER_ALPHABLEND) {
            // BUG: pPrim stays where it is, so a kind that comes behind a transparent one gets that one's primitives
            Rdr_AlphaAddShape(pShape, pVUPL, pShape->basicPrimTypes[bplp], pShape->numPrims[bplp], pPrim);
            continue;
        }

        gBasicPrimState[pShape->basicPrimTypes[bplp]]();

        for (plp = 0; plp < pShape->numPrims[bplp]; plp++, pPrim++) {
            gaRdrPrimShaders[pPrim->primShader](pPrim);
        }
    }

    Rdr_AddDmaFlush(RDR_DMA_VIF1);
}

/*
================
Rdr_ShapeRender3

Draws the solid parts of a shape once more, with the matrix that is set already. Its pictures have to be in the graphics chip's memory
================
*/
void Rdr_ShapeRender3(sRdrShape *pShape)
{
    sRdrPrim *pPrim;
    u32 plp;
    u32 bplp;

    gRdr.pVtxArrayInfo = &pShape->vtxArrayInfo;

    for (bplp = 0, pPrim = pShape->pPrim; bplp < pShape->numBasicPrimTypes; bplp++) {
        if (pShape->basicPrimTypes[bplp] < RDR_BASICPRIMSHADER_ALPHABLEND) {
            gBasicPrimState[pShape->basicPrimTypes[bplp]]();

            for (plp = 0; plp < pShape->numPrims[bplp]; plp++, pPrim++) {
                gaRdrPrimShaders[pPrim->primShader](pPrim);
            }
        }
    }

    Rdr_AddDmaFlush(RDR_DMA_VIF1);
}
