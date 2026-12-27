// ps2_rdr_primshader.c -- how each kind of primitive is drawn: the graphics chip's state for it, and what vector unit 1 gets of its vertices

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/rdr2/inc/ps2_rdr_mem.h"
#include "Core/game/rdr2/inc/ps2_rdr_dma.h"
#include "Core/game/rdr2/inc/ps2_rdr_vu.h"

BOOL gClipEnabled = 0;
fpBasicPrimState gBasicPrimState[11] = {
    Rdr_BasicPrimShader_Opaque, Rdr_BasicPrimShader_AlphaMask, Rdr_BasicPrimShader_AlphaBlend,
    Rdr_BasicPrimShader_AlphaAdd, Rdr_BasicPrimShader_AlphaSub, Rdr_BasicPrimShader_AlphaFilter,
    Rdr_BasicPrimShader_Opaque_NoZ, Rdr_BasicPrimShader_AlphaMask_NoZ, Rdr_BasicPrimShader_AlphaBlend_NoZ,
    Rdr_BasicPrimShader_SV, Rdr_BasicPrimShader_ShadowBuffer
};
fpPrimShader gaRdrPrimShaders[] = {
    Rdr_PrimShader_LM_S, Rdr_PrimShader_VC_S, Rdr_PrimShader_AmbDiff, Rdr_PrimShader_AmbDiff, Rdr_PrimShader_Skin,
    Rdr_PrimShader_Lines, Rdr_PrimShader_Sprite
};

/*
================
Rdr_PrimShader_Sprite

Sends a sprite's picture to the graphics chip. A sprite without one gets a white picture
================
*/
void Rdr_PrimShader_Sprite(sRdrPrim *pPrim)
{
    if (pPrim->pTexObj[0]) {
        s32 nUploaded = Rdr_TexUploadPath2(pPrim->pTexObj[0]);    // our name

        if (nUploaded) {
            Rdr_TexFlush();
        }
        Rdr_SetTexture(pPrim->pTexObj[0]);
    } else {
        Rdr_SetTexture(gpWhiteTexture);
    }

    gRdr.pLastPrimShader = Rdr_PrimShader_Sprite;
}

/*
================
Rdr_PrimShader_Lines

Lines need nothing but their vertices
================
*/
void Rdr_PrimShader_Lines(sRdrPrim *pPrim)
{
    gRdr.pLastPrimShader = Rdr_PrimShader_Lines;
}

/*
================
Rdr_PrimShader_VC_S

Sends vertices, picture coordinates and picture to vector unit 1, for a shape whose light is in its vertices or its picture already
================
*/
void Rdr_PrimShader_VC_S(sRdrPrim *pPrim)
{
    u32 lp;
    sRdrPrimPacket *pPacket;

    if (gRdr.lastVUPaths != Rdr_VUShapeProg[0]) {
        Rdr_AddDmaRefUnpack(RDR_DMA_VIF1, &gaVUConst[gRdr.frameNumber & 1], VUCONST_QW, 0, UNPACK_V4_32, VUCONST_QW);
        Rdr_AddDmaCall(RDR_DMA_VIF1, Rdr_VUShapeProg, VU1_SHAPE_BASE, VU1_SHAPE_OFFSET);
        gRdr.lastVUPaths = Rdr_VUShapeProg[0];
    }

    Rdr_SetTexture(pPrim->pTexObj[0]);

    for (lp = 0, pPacket = pPrim->pPacket; lp < pPrim->numPacket; lp++, pPacket++) {
        Rdr_AddDmaRefUnpack(RDR_DMA_VIF1, &gRdr.pVtxArrayInfo->pCount[pPacket->countIdx],
                pPacket->numStrip, UNPACK_TO_BUFFER, UNPACK_V4_32, pPacket->numStrip);
        Rdr_AddDmaRefUnpackSkip1(RDR_DMA_VIF1, &gRdr.pVtxArrayInfo->pUV[pPacket->vertIdx],
                pPacket->numVert, pPacket->numStrip | UNPACK_TO_BUFFER, UNPACK_V4_32, pPacket->numVert);
        Rdr_AddDmaRefUnpackSkip1(RDR_DMA_VIF1, &gRdr.pVtxArrayInfo->pPos[pPacket->vertIdx],
                pPacket->numVert, (pPacket->numStrip + 1) | UNPACK_TO_BUFFER, UNPACK_V4_32, pPacket->numVert);
        if (lp == 0) {
            Rdr_AddDmaItopMscal(RDR_DMA_VIF1, pPacket->numStrip, (u32) Rdr_PreLitEntry);
        } else {
            Rdr_AddDmaItopMscnt(RDR_DMA_VIF1, pPacket->numStrip);
        }
    }

    gRdr.pLastPrimShader = Rdr_PrimShader_VC_S;
}

// what Rdr_PrimShader_LM_S draws: 0 the picture alone, 1 the light map alone, 2 both
u32 lampDebugMode = 2;
u32 subTexture = 0;

/*
================
Rdr_PrimShader_LM_S

Draws a shape whose light is a picture of its own, the one that is set as gRdr.pSXDTexture: first the shape as Rdr_PrimShader_VC_S does it, then once
more with the light map, by which what is there already is multiplied. A light map with 8 bits for a pixel takes three rounds, one for each colour
================
*/
void Rdr_PrimShader_LM_S(sRdrPrim *pPrim)
{
    u32 lp;
    u32 bpp8Mode;
    sRdrPrimPacket *pPacket;
    u64 *pDmaStart;
    u64 oldblend;

    if (gRdr.lastVUPaths != Rdr_VUShapeProg[0]) {
        Rdr_AddDmaRefUnpack(RDR_DMA_VIF1, &gaVUConst[gRdr.frameNumber & 1], VUCONST_QW, 0, UNPACK_V4_32, VUCONST_QW);
        Rdr_AddDmaCall(RDR_DMA_VIF1, Rdr_VUShapeProg, VU1_SHAPE_BASE, VU1_SHAPE_OFFSET);
        gRdr.lastVUPaths = Rdr_VUShapeProg[0];
    }

    if (lampDebugMode != 1) {
        Rdr_PrimShader_VC_S(pPrim);

        pDmaStart = (u64 *) Rdr_MemAlloc(32);
        pDmaStart[0] = SCE_GIF_SET_TAG(1, 1, 1, SCE_GS_SET_PRIM(3, 1, 1, 0, 1, 0, 0, 0, 0), 0, 1);
        pDmaStart[1] = SCE_GIF_PACKED_AD;
        pDmaStart[2] = SCE_GS_SET_ALPHA(1, 2, 0, 2, 0);
        pDmaStart[3] = SCE_GS_ALPHA_1;
        Rdr_AddDmaFlushRefDirect(RDR_DMA_VIF1, pDmaStart, 2);
    }

    if (lampDebugMode) {
        Rdr_SetTexture(gRdr.pSXDTexture);

        bpp8Mode = gRdr.pSXDTexture->flags & 3;

        if (bpp8Mode == 2) {
            for (lp = 0, pPacket = pPrim->pPacket; lp < pPrim->numPacket; lp++, pPacket++) {
                Rdr_AddDmaRefUnpack(RDR_DMA_VIF1, &gRdr.pVtxArrayInfo->pCount[pPacket->countIdx],
                        pPacket->numStrip, UNPACK_TO_BUFFER, UNPACK_V4_32, pPacket->numStrip);
                Rdr_AddDmaRefUnpackSkip1(RDR_DMA_VIF1, &gRdr.pVtxArrayInfo->pUV2[pPacket->vertIdx],
                        pPacket->numVert, pPacket->numStrip | UNPACK_TO_BUFFER, UNPACK_V4_32, pPacket->numVert);
                Rdr_AddDmaRefUnpackSkip1(RDR_DMA_VIF1, &gRdr.pVtxArrayInfo->pPos[pPacket->vertIdx],
                        pPacket->numVert, (pPacket->numStrip + 1) | UNPACK_TO_BUFFER, UNPACK_V4_32, pPacket->numVert);

                Rdr_SetSubTexture(0);
                if (lp == 0) {
                    Rdr_AddDmaItopMscal(RDR_DMA_VIF1, pPacket->numStrip, (u32) Rdr_PreLitEntry);
                } else {
                    Rdr_AddDmaItopMscnt(RDR_DMA_VIF1, pPacket->numStrip);
                }

                // guess: starts at the program's end, so that it draws the same vertices again
                Rdr_AddDmaMscal(RDR_DMA_VIF1, Rdr_PreLitDummyEntry);
                Rdr_SetSubTexture(1);
                Rdr_AddDmaItopMscnt(RDR_DMA_VIF1, pPacket->numStrip);

                Rdr_AddDmaMscal(RDR_DMA_VIF1, Rdr_PreLitDummyEntry);
                Rdr_SetSubTexture(2);
                Rdr_AddDmaItopMscnt(RDR_DMA_VIF1, pPacket->numStrip);
            }

            // all colours are drawn again
            pDmaStart = (u64 *) Rdr_MemAlloc(32);
            pDmaStart[0] = SCE_GIF_SET_TAG(1, 1, 0, 0, 0, 1);
            pDmaStart[1] = SCE_GIF_PACKED_AD;
            pDmaStart[2] = SCE_GS_SET_FRAME(gRdr_FsAA.drawFBP, gRdr_FsAA.drawWd >> 6, SCE_GS_PSMCT32, 0);
            pDmaStart[3] = SCE_GS_FRAME_1;
            Rdr_AddDmaFlushRefDirect(RDR_DMA_VIF1, pDmaStart, 2);
        } else {
            for (lp = 0, pPacket = pPrim->pPacket; lp < pPrim->numPacket; lp++, pPacket++) {
                Rdr_AddDmaRefUnpack(RDR_DMA_VIF1, &gRdr.pVtxArrayInfo->pCount[pPacket->countIdx],
                        pPacket->numStrip, UNPACK_TO_BUFFER, UNPACK_V4_32, pPacket->numStrip);
                Rdr_AddDmaRefUnpackSkip1(RDR_DMA_VIF1, &gRdr.pVtxArrayInfo->pUV2[pPacket->vertIdx],
                        pPacket->numVert, pPacket->numStrip | UNPACK_TO_BUFFER, UNPACK_V4_32, pPacket->numVert);
                Rdr_AddDmaRefUnpackSkip1(RDR_DMA_VIF1, &gRdr.pVtxArrayInfo->pPos[pPacket->vertIdx],
                        pPacket->numVert, (pPacket->numStrip + 1) | UNPACK_TO_BUFFER, UNPACK_V4_32, pPacket->numVert);
                if (lp == 0) {
                    Rdr_AddDmaItopMscal(RDR_DMA_VIF1, pPacket->numStrip, (u32) Rdr_PreLitEntry);
                } else {
                    Rdr_AddDmaItopMscnt(RDR_DMA_VIF1, pPacket->numStrip);
                }
            }
        }
    }

    gRdr.pLastPrimShader = Rdr_PrimShader_VC_S;

    // back to the state from before
    oldblend = gRdr.currBasicPrim;
    gRdr.currBasicPrim = 0xFFFFFFFF;
    gBasicPrimState[oldblend]();
}

/*
================
Rdr_PrimShader_AmbDiff

The same as Rdr_PrimShader_VC_S, with the colours that Rdr_LightShape worked out from the lights
================
*/
void Rdr_PrimShader_AmbDiff(sRdrPrim *pPrim)
{
    u32 lp;
    sRdrPrimPacket *pPacket;

    if (gRdr.lastVUPaths != Rdr_VUShapeProg[0]) {
        Rdr_AddDmaRefUnpack(RDR_DMA_VIF1, &gaVUConst[gRdr.frameNumber & 1], VUCONST_QW, 0, UNPACK_V4_32, VUCONST_QW);
        Rdr_AddDmaCall(RDR_DMA_VIF1, Rdr_VUShapeProg, VU1_SHAPE_BASE, VU1_SHAPE_OFFSET);
        gRdr.lastVUPaths = Rdr_VUShapeProg[0];
    }

    Rdr_SetTexture(pPrim->pTexObj[0]);

    for (lp = 0, pPacket = pPrim->pPacket; lp < pPrim->numPacket; lp++, pPacket++) {
        Rdr_AddDmaRefUnpack(RDR_DMA_VIF1, &gRdr.pVtxArrayInfo->pCount[pPacket->countIdx],
                pPacket->numStrip, UNPACK_TO_BUFFER, UNPACK_V4_32, pPacket->numStrip);
        Rdr_AddDmaRefUnpackSkip2(RDR_DMA_VIF1, &gRdr.pVtxArrayInfo->pUV[pPacket->vertIdx],
                pPacket->numVert, pPacket->numStrip | UNPACK_TO_BUFFER, UNPACK_V4_32, pPacket->numVert);
        Rdr_AddDmaRefUnpackSkip2(RDR_DMA_VIF1, &gRdr.pVtxArrayInfo->pPos[pPacket->vertIdx],
                pPacket->numVert, (pPacket->numStrip + 1) | UNPACK_TO_BUFFER, UNPACK_V4_32, pPacket->numVert);
        Rdr_AddDmaRefUnpackSkip2(RDR_DMA_VIF1, &gRdr.pVtxArrayInfo->pRGB2[pPacket->vertNormIdx >> 2],
                ((pPacket->numVert + 3) & ~3) >> 2, (pPacket->numStrip + 2) | UNPACK_TO_BUFFER, UNPACK_V4_8, (pPacket->numVert + 3) & ~3);
        if (lp == 0) {
            Rdr_AddDmaItopMscal(RDR_DMA_VIF1, pPacket->numStrip, (u32) Rdr_LitEntry);
        } else {
            Rdr_AddDmaItopMscnt(RDR_DMA_VIF1, pPacket->numStrip);
        }
    }

    gRdr.pLastPrimShader = Rdr_PrimShader_AmbDiff;
}

/*
================
Rdr_PrimShader_Skin

The same as Rdr_PrimShader_AmbDiff, for a skin
================
*/
void Rdr_PrimShader_Skin(sRdrPrim *pPrim)
{
    u32 lp;
    sRdrPrimPacket *pPacket;

    if (gRdr.lastVUPaths != Rdr_VUShapeProg[0]) {
        Rdr_AddDmaRefUnpack(RDR_DMA_VIF1, &gaVUConst[gRdr.frameNumber & 1], VUCONST_QW, 0, UNPACK_V4_32, VUCONST_QW);
        Rdr_AddDmaCall(RDR_DMA_VIF1, Rdr_VUShapeProg, VU1_SHAPE_BASE, VU1_SHAPE_OFFSET);
        gRdr.lastVUPaths = Rdr_VUShapeProg[0];
    }

    Rdr_SetTexture(pPrim->pTexObj[0]);

    for (lp = 0, pPacket = pPrim->pPacket; lp < pPrim->numPacket; lp++, pPacket++) {
        Rdr_AddDmaRefUnpack(RDR_DMA_VIF1, &gRdr.pVtxArrayInfo->pCount[pPacket->countIdx],
                pPacket->numStrip, UNPACK_TO_BUFFER, UNPACK_V4_32, pPacket->numStrip);
        Rdr_AddDmaRefUnpackSkip2(RDR_DMA_VIF1, &gRdr.pVtxArrayInfo->pUV[pPacket->vertIdx],
                pPacket->numVert, pPacket->numStrip | UNPACK_TO_BUFFER, UNPACK_V4_32, pPacket->numVert);
        Rdr_AddDmaRefUnpackSkip2(RDR_DMA_VIF1, &gRdr.pVtxArrayInfo->pPos[pPacket->vertIdx],
                pPacket->numVert, (pPacket->numStrip + 1) | UNPACK_TO_BUFFER, UNPACK_V4_32, pPacket->numVert);
        Rdr_AddDmaRefUnpackSkip2(RDR_DMA_VIF1, &gRdr.pVtxArrayInfo->pRGB2[pPacket->vertNormIdx >> 2],
                ((pPacket->numVert + 3) & ~3) >> 2, (pPacket->numStrip + 2) | UNPACK_TO_BUFFER, UNPACK_V4_8, (pPacket->numVert + 3) & ~3);
        if (lp == 0) {
            Rdr_AddDmaItopMscal(RDR_DMA_VIF1, pPacket->numStrip, (u32) Rdr_SkinEntry);
        } else {
            Rdr_AddDmaItopMscnt(RDR_DMA_VIF1, pPacket->numStrip);
        }
    }

    gRdr.pLastPrimShader = Rdr_PrimShader_Skin;
}

/*
================
Rdr_BasicPrimShader_Opaque

The graphics chip's state for solid triangles. This and the functions below do nothing when the state is set already
================
*/
void Rdr_BasicPrimShader_Opaque(void)
{
    if (gRdr.currBasicPrim != RDR_BASICPRIMSHADER_OPAQUE) {
        void *pRegs;    // our name
        u32 qwc;        // our name

        Rdr_BeginRegs();
        Rdr_AddReg(SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, 2), SCE_GS_TEST_1);
        Rdr_AddReg(SCE_GS_SET_PRIM(3, 1, 1, 0, 0, 0, 0, 0, 0), SCE_GS_PRIM);
        Rdr_AddReg(SCE_GS_SET_ZBUF(gRdr_FsAA.zFBP, gRdr_FsAA.zPSM, 0), SCE_GS_ZBUF_1);
        pRegs = Rdr_EndRegs(&qwc);
        Rdr_AddDmaFlushRefDirect(RDR_DMA_VIF1, pRegs, qwc);

        gRdr.currBasicPrim = RDR_BASICPRIMSHADER_OPAQUE;
        gRdr.bAlphaOn = FALSE;
    }
}

/*
================
Rdr_BasicPrimShader_AlphaMask

The state for pictures with holes: a pixel whose alpha is 64 or less isn't drawn
================
*/
void Rdr_BasicPrimShader_AlphaMask(void)
{
    if (gRdr.currBasicPrim != RDR_BASICPRIMSHADER_ALPHAMASK) {
        void *pRegs;    // our name
        u32 qwc;        // our name

        Rdr_BeginRegs();
        Rdr_AddReg(SCE_GS_SET_TEST(1, 6, 64, 0, 0, 0, 1, 2), SCE_GS_TEST_1);
        Rdr_AddReg(SCE_GS_SET_PRIM(3, 1, 1, 0, 0, 0, 0, 0, 0), SCE_GS_PRIM);
        Rdr_AddReg(SCE_GS_SET_ZBUF(gRdr_FsAA.zFBP, gRdr_FsAA.zPSM, 0), SCE_GS_ZBUF_1);
        pRegs = Rdr_EndRegs(&qwc);
        Rdr_AddDmaFlushRefDirect(RDR_DMA_VIF1, pRegs, qwc);

        gRdr.currBasicPrim = RDR_BASICPRIMSHADER_ALPHAMASK;
        gRdr.bAlphaOn = FALSE;
    }
}

/*
================
Rdr_BasicPrimShader_AlphaBlend

The state for transparent triangles, which mix with what is behind them by their alpha. They don't change the depths
================
*/
void Rdr_BasicPrimShader_AlphaBlend(void)
{
    if (gRdr.currBasicPrim != RDR_BASICPRIMSHADER_ALPHABLEND) {
        void *pRegs;    // our name
        u32 qwc;        // our name

        Rdr_BeginRegs();
        Rdr_AddReg(SCE_GS_SET_ALPHA(0, 1, 0, 1, 0), SCE_GS_ALPHA_1);
        Rdr_AddReg(SCE_GS_SET_TEST(1, 6, 0, 0, 0, 0, 1, 2), SCE_GS_TEST_1);
        Rdr_AddReg(SCE_GS_SET_PRIM(3, 1, 1, 0, 1, 0, 0, 0, 0), SCE_GS_PRIM);
        Rdr_AddReg(SCE_GS_SET_ZBUF(gRdr_FsAA.zFBP, gRdr_FsAA.zPSM, 1), SCE_GS_ZBUF_1);
        pRegs = Rdr_EndRegs(&qwc);
        Rdr_AddDmaFlushRefDirect(RDR_DMA_VIF1, pRegs, qwc);

        gRdr.currBasicPrim = RDR_BASICPRIMSHADER_ALPHABLEND;
        gRdr.bAlphaOn = TRUE;
    }
}

/*
================
Rdr_BasicPrimShader_AlphaAdd

The state for triangles that add their colour to what is behind them, such as light
================
*/
void Rdr_BasicPrimShader_AlphaAdd(void)
{
    if (gRdr.currBasicPrim != RDR_BASICPRIMSHADER_ALPHAADD) {
        void *pRegs;    // our name
        u32 qwc;        // our name

        Rdr_BeginRegs();
        Rdr_AddReg(SCE_GS_SET_ALPHA(1, 2, 2, 0, 0x80), SCE_GS_ALPHA_1);
        Rdr_AddReg(SCE_GS_SET_TEST(1, 6, 0, 0, 0, 0, 1, 2), SCE_GS_TEST_1);
        Rdr_AddReg(SCE_GS_SET_PRIM(3, 1, 1, 0, 1, 0, 0, 0, 0), SCE_GS_PRIM);
        Rdr_AddReg(SCE_GS_SET_ZBUF(gRdr_FsAA.zFBP, gRdr_FsAA.zPSM, 1), SCE_GS_ZBUF_1);
        pRegs = Rdr_EndRegs(&qwc);
        Rdr_AddDmaFlushRefDirect(RDR_DMA_VIF1, pRegs, qwc);

        gRdr.currBasicPrim = RDR_BASICPRIMSHADER_ALPHAADD;
        gRdr.bAlphaOn = TRUE;
    }
}

/*
================
Rdr_BasicPrimShader_AlphaSub

The state for triangles that take their colour away from what is behind them
================
*/
void Rdr_BasicPrimShader_AlphaSub(void)
{
    if (gRdr.currBasicPrim != RDR_BASICPRIMSHADER_ALPHASUB) {
        void *pRegs;    // our name
        u32 qwc;        // our name

        Rdr_BeginRegs();
        Rdr_AddReg(SCE_GS_SET_ALPHA(1, 0, 2, 2, 0x80), SCE_GS_ALPHA_1);
        Rdr_AddReg(SCE_GS_SET_TEST(1, 6, 0, 0, 0, 0, 1, 2), SCE_GS_TEST_1);
        Rdr_AddReg(SCE_GS_SET_PRIM(3, 1, 1, 0, 1, 0, 0, 0, 0), SCE_GS_PRIM);
        Rdr_AddReg(SCE_GS_SET_ZBUF(gRdr_FsAA.zFBP, gRdr_FsAA.zPSM, 1), SCE_GS_ZBUF_1);
        pRegs = Rdr_EndRegs(&qwc);
        Rdr_AddDmaFlushRefDirect(RDR_DMA_VIF1, pRegs, qwc);

        gRdr.currBasicPrim = RDR_BASICPRIMSHADER_ALPHASUB;
        gRdr.bAlphaOn = TRUE;
    }
}

/*
================
Rdr_BasicPrimShader_AlphaFilter

The same state as for solid triangles
================
*/
void Rdr_BasicPrimShader_AlphaFilter(void)
{
    if (gRdr.currBasicPrim != RDR_BASICPRIMSHADER_ALPHAFILTER) {
        void *pRegs;    // our name
        u32 qwc;        // our name

        Rdr_BeginRegs();
        Rdr_AddReg(SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, 2), SCE_GS_TEST_1);
        Rdr_AddReg(SCE_GS_SET_PRIM(3, 1, 1, 0, 0, 0, 0, 0, 0), SCE_GS_PRIM);
        Rdr_AddReg(SCE_GS_SET_ZBUF(gRdr_FsAA.zFBP, gRdr_FsAA.zPSM, 0), SCE_GS_ZBUF_1);
        pRegs = Rdr_EndRegs(&qwc);
        Rdr_AddDmaFlushRefDirect(RDR_DMA_VIF1, pRegs, qwc);

        gRdr.currBasicPrim = RDR_BASICPRIMSHADER_ALPHAFILTER;
        gRdr.bAlphaOn = FALSE;
    }
}

/*
================
Rdr_BasicPrimShader_Opaque_NoZ

The state for solid triangles that are drawn whatever is in front of them
================
*/
void Rdr_BasicPrimShader_Opaque_NoZ(void)
{
    if (gRdr.currBasicPrim != RDR_BASICPRIMSHADER_OPAQUE_NOZ) {
        void *pRegs;    // our name
        u32 qwc;        // our name

        Rdr_BeginRegs();
        Rdr_AddReg(SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 0, 0), SCE_GS_TEST_1);
        Rdr_AddReg(SCE_GS_SET_PRIM(3, 1, 1, 0, 0, 0, 0, 0, 0), SCE_GS_PRIM);
        Rdr_AddReg(SCE_GS_SET_ZBUF(gRdr_FsAA.zFBP, gRdr_FsAA.zPSM, 1), SCE_GS_ZBUF_1);
        pRegs = Rdr_EndRegs(&qwc);
        Rdr_AddDmaFlushRefDirect(RDR_DMA_VIF1, pRegs, qwc);

        gRdr.currBasicPrim = RDR_BASICPRIMSHADER_OPAQUE_NOZ;
        gRdr.bAlphaOn = FALSE;
    }
}

/*
================
Rdr_BasicPrimShader_AlphaMask_NoZ

The state for pictures with holes that are drawn whatever is in front of them
================
*/
void Rdr_BasicPrimShader_AlphaMask_NoZ(void)
{
    if (gRdr.currBasicPrim != RDR_BASICPRIMSHADER_ALPHAMASK_NOZ) {
        void *pRegs;    // our name
        u32 qwc;        // our name

        Rdr_BeginRegs();
        Rdr_AddReg(SCE_GS_SET_TEST(1, 6, 64, 0, 0, 0, 0, 0), SCE_GS_TEST_1);
        Rdr_AddReg(SCE_GS_SET_PRIM(3, 1, 1, 0, 0, 0, 0, 0, 0), SCE_GS_PRIM);
        Rdr_AddReg(SCE_GS_SET_ZBUF(gRdr_FsAA.zFBP, gRdr_FsAA.zPSM, 1), SCE_GS_ZBUF_1);
        pRegs = Rdr_EndRegs(&qwc);
        Rdr_AddDmaFlushRefDirect(RDR_DMA_VIF1, pRegs, qwc);

        gRdr.currBasicPrim = RDR_BASICPRIMSHADER_ALPHAMASK_NOZ;
        gRdr.bAlphaOn = FALSE;
    }
}

/*
================
Rdr_BasicPrimShader_AlphaBlend_NoZ

The state for transparent triangles that are drawn whatever is in front of them
================
*/
void Rdr_BasicPrimShader_AlphaBlend_NoZ(void)
{
    if (gRdr.currBasicPrim != RDR_BASICPRIMSHADER_ALPHABLEND_NOZ) {
        void *pRegs;    // our name
        u32 qwc;        // our name

        Rdr_BeginRegs();
        Rdr_AddReg(SCE_GS_SET_ALPHA(0, 1, 0, 1, 0), SCE_GS_ALPHA_1);
        Rdr_AddReg(SCE_GS_SET_TEST(1, 6, 0, 0, 0, 0, 0, 0), SCE_GS_TEST_1);
        Rdr_AddReg(SCE_GS_SET_PRIM(3, 1, 1, 0, 1, 0, 0, 0, 0), SCE_GS_PRIM);
        Rdr_AddReg(SCE_GS_SET_ZBUF(gRdr_FsAA.zFBP, gRdr_FsAA.zPSM, 1), SCE_GS_ZBUF_1);
        pRegs = Rdr_EndRegs(&qwc);
        Rdr_AddDmaFlushRefDirect(RDR_DMA_VIF1, pRegs, qwc);

        gRdr.currBasicPrim = RDR_BASICPRIMSHADER_ALPHABLEND_NOZ;
        gRdr.bAlphaOn = TRUE;
    }
}

/*
================
Rdr_BasicPrimShader_SV

Does nothing: the volumes of shadows set their state themselves
================
*/
void Rdr_BasicPrimShader_SV(void)
{
}

/*
================
Rdr_BasicPrimShader_ShadowBuffer

Does nothing
================
*/
void Rdr_BasicPrimShader_ShadowBuffer(void)
{
}
