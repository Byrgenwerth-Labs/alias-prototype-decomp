// ps2_sfx_coronas.c -- draws the coronas, the glow around the lights, and finds out which of them are hidden

#include "common.h"
#include "Core/game/rdr2/inc/ps2_rdr_dma.h"
#include "Core/game/rdr2/inc/ps2_rdr_mem.h"
#include "Arden/game/SFX/inc/sfx_coronas.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

sRdrTexture *pTestTexture;

/*
================
Sfx_CoronasInit

Loads the pictures of the coronas
================
*/
void Sfx_CoronasInit(void)
{
    u32 i; // our name

    for (i = 0; i < 1; i++) {
        gSfxCoronaTx[i].pTex = Res_Load(gSfxCoronaTx[i].name, NULL, "corona texture");
        gSfxCoronaTx[i].pTex->clamp = SCE_GS_SET_CLAMP(1, 1, 0, 0, 0, 0);
        Rdr_TextureConstruct(gSfxCoronaTx[i].pTex);
    }

    gpCoronaPool = LLCreateList();
    gpCoronaList = LLCreateList();
}

/*
================
Sfx_CoronasCleanup
================
*/
void Sfx_CoronasCleanup(void)
{
    if (gpCoronaList) {
        while (gpCoronaList->pNext) {
            Sfx_CoronaDelete(gpCoronaList->pNext);
        }
    }

    LLFreeList(gpCoronaList);
    LLFreeList(gpCoronaPool);
}

/*
================
Sfx_CoronasUpdate

There is nothing to do
================
*/
void Sfx_CoronasUpdate(void)
{
}

u32 bDbgCorona = 0;

/*
================
Sfx_CoronasRender

Draws the coronas of the visible cells. A corona is as bright as the part of a small square around its light that nothing hides. The graphics chip
finds that part out: it draws the square, makes it smaller until one point is left, and writes that into the palette of the corona's picture
================
*/
void Sfx_CoronasRender(void)
{
    u32 i;
    u32 qwc;
    void *pDma; // our name

    if (gNumVisCells == 0) {
        return;
    }

    gRdr.pLastTexture = NULL;
    gRdr.lastTexClamp = 5;

    // the chip's second set of registers draws into a picture of 64 by 32 points, where the squares are made smaller
    Rdr_BeginRegs();
    Rdr_AddReg(SCE_GS_SET_TEX1(0, 0, 1, 1, 0, 0, 0), SCE_GS_TEX1_2);
    Rdr_AddReg(SCE_GS_SET_CLAMP(1, 1, 0, 0, 0, 0), SCE_GS_CLAMP_2);
    Rdr_AddReg(SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 0, 0), SCE_GS_TEST_2);
    Rdr_AddReg(SCE_GS_SET_XYOFFSET(0, 0), SCE_GS_XYOFFSET_2);
    Rdr_AddReg(SCE_GS_SET_SCISSOR(0, 64, 0, 32), SCE_GS_SCISSOR_2);
    Rdr_AddReg(SCE_GS_SET_FRAME(gRdr.nLinGradClutStart >> 5, 1, SCE_GS_PSMCT32, 0), SCE_GS_FRAME_2);
    pDma = Rdr_EndRegs(&qwc);
    Rdr_AddDmaRefDirect(RDR_DMA_VIF1, pDma, qwc);

    for (i = 0; i < gNumVisCells; i++) {
        sCell *pCell = gaVisCells[i].pCell;
        u32 j;

        for (j = 0; j < pCell->numCoronas; j++) {
            sSfxCorona *pCorona;
            sVec3 vec;
            sVec3 pos;
            float ooz;
            float sx; // our name
            float sy; // our name
            float sz; // our name
            float size;
            float halfsize;
            float cs;
            float ccx;
            float ccy;
            float u0;
            float v0;
            u32 vramAddr;

            pCorona = pCell->pCoronaList[j];

            if (Sfx_CoronaIsDrawn(pCorona)) {
                continue;
            }
            Sfx_CoronaSetDrawn(pCorona);

            Vec3_Sub(&vec, &pCorona->pos, &gpCamera->pos);
            Vec3_MulMatTransp(&pos, &vec, &gpCamera->mat);

            if (pos.z < 0.0f) {
                continue;
            }

            ooz = 1.0f / pos.z;
            sz = pCorona->sz = gViewMatrix.Wz * ooz;
            sx = pCorona->sx = pos.x * ooz * gpCamera->dValX + 2048.0f;
            sy = pCorona->sy = pos.y * ooz * gpCamera->dValY + 2048.0f;

            size = pCorona->cp.size * (ooz * pCorona->cp.zVal0) * pCorona->cp.zVal1;
            halfsize = size * 0.5f;

            cs = ooz * 8000.0f;
            if (cs > 20.0f) {
                cs = 20.0f;
            }
            if (cs < 2.0f) {
                cs = 2.0f;
            }

            if (sx < 2048.0f - gRdr.drawWd / 2 - cs) {
                continue;
            }
            if (sx > 2048.0f + gRdr.drawWd / 2 + cs) {
                continue;
            }
            if (sy < 2048.0f - gRdr.drawHt / 2 - cs) {
                continue;
            }
            if (sy > 2048.0f + gRdr.drawHt / 2 + cs) {
                continue;
            }

            ccx = sx;
            ccy = sy;
            if (ccx < 2048.0f - gRdr.drawWd / 2 + cs) {
                ccx = 2048.0f - gRdr.drawWd / 2 + cs;
            }
            if (ccx > 2048.0f + gRdr.drawWd / 2 - cs) {
                ccx = 2048.0f + gRdr.drawWd / 2 - cs;
            }
            if (ccy < 2048.0f - gRdr.drawHt / 2 + cs) {
                ccy = 2048.0f - gRdr.drawHt / 2 + cs;
            }
            if (ccy > 2048.0f + gRdr.drawHt / 2 - cs) {
                ccy = 2048.0f + gRdr.drawHt / 2 - cs;
            }

            Rdr_BeginRegs();

            // the opacity of the screen's points is set to 0 in the square, and to 255 where nothing hides the light. Colours and depths stay
            Rdr_AddReg(SCE_GS_SET_ALPHA(2, 2, 2, 1, 0), SCE_GS_ALPHA_1);
            Rdr_AddReg(SCE_GS_SET_TEST(1, 0, 0, 1, 0, 0, 1, 2), SCE_GS_TEST_1);
            Rdr_AddReg(SCE_GS_SET_PRIM(6, 0, 0, 0, 1, 0, 0, 0, 0), SCE_GS_PRIM);
            Rdr_AddReg(SCE_GS_SET_RGBAQ(0, 0, 0, 0, 0), SCE_GS_RGBAQ);
            Rdr_AddReg(SCE_GS_SET_XYZ((ccx - cs) * 16.0f, (ccy - cs) * 16.0f, 0xFFFFFFFF), SCE_GS_XYZ2);
            Rdr_AddReg(SCE_GS_SET_XYZ((ccx + cs) * 16.0f, (ccy + cs) * 16.0f, 0xFFFFFFFF), SCE_GS_XYZ2);
            Rdr_AddReg(SCE_GS_SET_RGBAQ(255, 255, 255, 255, 0), SCE_GS_RGBAQ);
            Rdr_AddReg(SCE_GS_SET_XYZ((sx - cs) * 16.0f, (sy - cs) * 16.0f, sz * 16.0f), SCE_GS_XYZ2);
            Rdr_AddReg(SCE_GS_SET_XYZ((sx + cs) * 16.0f, (sy + cs) * 16.0f, sz * 16.0f), SCE_GS_XYZ2);
            Rdr_AddReg(SCE_GS_SET_PRIM(6, 0, 1, 0, 0, 0, 1, 1, 0), SCE_GS_PRIM);

            u0 = ccx - 2048.0f + gRdr_FsAA.drawWd / 2;
            v0 = ccy - 2048.0f + gRdr_FsAA.drawHt / 2;

            // copy the square from the screen: 16 by 16 points
            Rdr_AddReg(SCE_GS_SET_TEX0(gRdr_FsAA.drawFBP * 32, (gRdr_FsAA.drawWd >> 6) & 0x3F, gRdr_FsAA.drawPSM, 10, 10, 1, 1, 0, 0, 0, 0, 0),
                    SCE_GS_TEX0_2);
            Rdr_AddReg(0, SCE_GS_TEXFLUSH);
            Rdr_AddReg(SCE_GS_SET_UV((u0 - cs + 1.0f) * 16.0f, (v0 - cs + 1.0f) * 16.0f), SCE_GS_UV);
            Rdr_AddReg(SCE_GS_SET_XYZ(16 * 16, 0, 0), SCE_GS_XYZ2);
            Rdr_AddReg(SCE_GS_SET_UV((u0 + cs - 1.0f) * 16.0f, (v0 + cs - 1.0f) * 16.0f), SCE_GS_UV);
            Rdr_AddReg(SCE_GS_SET_XYZ(32 * 16, 16 * 16, 0), SCE_GS_XYZ2);

            // 8 by 8, 4 by 4, 2 by 2
            Rdr_AddReg(SCE_GS_SET_TEX0(gRdr.nLinGradClutStart, 1, SCE_GS_PSMCT32, 9, 9, 1, 1, 0, 0, 0, 0, 0), SCE_GS_TEX0_2);
            Rdr_AddReg(0, SCE_GS_TEXFLUSH);
            Rdr_AddReg(SCE_GS_SET_UV(17 * 16, 1 * 16), SCE_GS_UV);
            Rdr_AddReg(SCE_GS_SET_XYZ(32 * 16, 0, 0), SCE_GS_XYZ2);
            Rdr_AddReg(SCE_GS_SET_UV(33 * 16, 17 * 16), SCE_GS_UV);
            Rdr_AddReg(SCE_GS_SET_XYZ(40 * 16, 8 * 16, 0), SCE_GS_XYZ2);

            Rdr_AddReg(0, SCE_GS_TEXFLUSH);
            Rdr_AddReg(SCE_GS_SET_UV(33 * 16, 1 * 16), SCE_GS_UV);
            Rdr_AddReg(SCE_GS_SET_XYZ(40 * 16, 0, 0), SCE_GS_XYZ2);
            Rdr_AddReg(SCE_GS_SET_UV(41 * 16, 9 * 16), SCE_GS_UV);
            Rdr_AddReg(SCE_GS_SET_XYZ(44 * 16, 4 * 16, 0), SCE_GS_XYZ2);

            Rdr_AddReg(0, SCE_GS_TEXFLUSH);
            Rdr_AddReg(SCE_GS_SET_UV(41 * 16, 1 * 16), SCE_GS_UV);
            Rdr_AddReg(SCE_GS_SET_XYZ(44 * 16, 0, 0), SCE_GS_XYZ2);
            Rdr_AddReg(SCE_GS_SET_UV(45 * 16, 5 * 16), SCE_GS_UV);
            Rdr_AddReg(SCE_GS_SET_XYZ(46 * 16, 2 * 16, 0), SCE_GS_XYZ2);

            // the middle of the four points becomes the opacity of all colours in the palette
            Rdr_AddReg(0, SCE_GS_TEXFLUSH);

            vramAddr = (TEX0_HIGH(gSfxCoronaTx[pCorona->cp.txIndex].pTex->tex0) >> 5) & 0x3FFF;
            Rdr_AddReg(SCE_GS_SET_RGBAQ(127, 127, 127, 127, 0), SCE_GS_RGBAQ);
            Rdr_AddReg(SCE_GS_SET_FRAME(vramAddr >> 5, 1, SCE_GS_PSMCT32, 0x00FFFFFF), SCE_GS_FRAME_2);
            Rdr_AddReg(SCE_GS_SET_UV(45 * 16, 1 * 16), SCE_GS_UV);
            Rdr_AddReg(SCE_GS_SET_XYZ(48 * 16, 16 * 16, 0), SCE_GS_XYZ2);
            Rdr_AddReg(SCE_GS_SET_UV(45 * 16, 1 * 16), SCE_GS_UV);
            Rdr_AddReg(SCE_GS_SET_XYZ(64 * 16, 32 * 16, 0), SCE_GS_XYZ2);

            // the corona itself, added to the screen
            Rdr_AddReg(SCE_GS_SET_ALPHA(0, 2, 0, 1, 128), SCE_GS_ALPHA_1);
            Rdr_AddReg(SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 0, 0), SCE_GS_TEST_1);
            Rdr_AddReg(0, SCE_GS_TEXFLUSH);
            Rdr_AddReg(SCE_GS_SET_RGBAQ(96, 96, 96, 96, 0), SCE_GS_RGBAQ);
            Rdr_AddReg(SCE_GS_SET_PRIM(6, 0, 1, 0, 1, 0, 1, 0, 0), SCE_GS_PRIM);
            Rdr_AddReg(gSfxCoronaTx[pCorona->cp.txIndex].pTex->tex0, SCE_GS_TEX0_1);
            Rdr_AddReg(SCE_GS_SET_UV(0, 0), SCE_GS_UV);
            Rdr_AddReg(SCE_GS_SET_XYZ((sx - halfsize) * 16.0f, (sy - halfsize) * 16.0f, 0), SCE_GS_XYZ2);
            Rdr_AddReg(SCE_GS_SET_UV(gSfxCoronaTx[pCorona->cp.txIndex].pTex->wd * 16, gSfxCoronaTx[pCorona->cp.txIndex].pTex->ht * 16), SCE_GS_UV);
            Rdr_AddReg(SCE_GS_SET_XYZ((sx + halfsize) * 16.0f, (sy + halfsize) * 16.0f, 0), SCE_GS_XYZ2);
            Rdr_AddReg(SCE_GS_SET_FRAME(gRdr.nLinGradClutStart >> 5, 1, SCE_GS_PSMCT32, 0), SCE_GS_FRAME_2);

            pDma = Rdr_EndRegs(&qwc);
            Rdr_AddDmaRefDirect(RDR_DMA_VIF1, pDma, qwc);
        }
    }
}
