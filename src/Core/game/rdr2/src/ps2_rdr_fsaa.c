// ps2_rdr_fsaa.c -- the buffers in the graphics chip's memory
//
// A frame is drawn into the back one, with 32 bits for a colour, and then copied into the one that is shown, which has 16.

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/rdr2/inc/ps2_rdr_dma.h"
#include "Core/game/rdr2/inc/ps2_rdr_mem.h"

static void GrabTGA(void);
static void StoreTextureVIF1(u_long128 *base_addr, short start_addr, short pixel_mode, short x, short y, short w,
        short h, short frame_width);

sRdr_FsAA gRdr_FsAA;
int gRdr_FsNoClear;
int gRdrScreenGrab;
static u8 gRdrScreen[1310720];
u8 pTGAMemory[983058];

/*
================
Rdr_AASetDrawEnv

Fills in the registers for drawing into a buffer of drawWd by drawHt pixels at page drawFBP. With clear it is first filled with a colour, and its
depths are set back
================
*/
void Rdr_AASetDrawEnv(sRdr_FsAADrawEnv *pEnv, u32 drawFBP, u32 drawPSM, u32 drawWd, u32 drawHt, u32 zFBP, u32 zPSM,
        u32 zTest, u32 zMask, u32 clear, u8 r, u8 g, u8 b, u8 a)
{
    sceGsSetDefDrawEnv(&pEnv->drawEnv, drawPSM, drawWd, drawHt, zTest, zPSM);

    pEnv->drawEnv.frame1.FBP = drawFBP;
    *(u_long *) &pEnv->drawEnv.zbuf1 = SCE_GS_SET_ZBUF(zFBP, zPSM & 0xF, zMask);

    *(u_long128 *) &pEnv->gifTag = 0;
    pEnv->gifTag.NLOOP = clear ? 14 : 8;
    pEnv->gifTag.EOP = 1;
    pEnv->gifTag.NREG = 1;
    pEnv->gifTag.REGS0 = SCE_GIF_PACKED_AD;

    sceGsSetDefClear(&pEnv->clear, zTest, 2048 - (drawWd >> 1), 2048 - (drawHt >> 1), drawWd, drawHt, r, g, b, a, 0);
}

/*
================
Rdr_AAInit

Divides up the graphics chip's memory: the picture that is shown, the one that is drawn, its depths, and the buffer for shadows. Rdr_TexInit gets what
is left
================
*/
void Rdr_AAInit(void)
{
    sRdr_FsAA *pFsAA = &gRdr_FsAA;
    u32 wd;
    u32 ht;
    u32 dht;

    wd = (gRdr.drawWd + 31) & ~31;
    ht = (gRdr.drawHt + 31) & ~31;
    dht = (gRdr.dispHt + 31) & ~31;

    pFsAA->dispWd = wd;
    pFsAA->dispHt = dht;
    pFsAA->dispPSM = SCE_GS_PSMCT16S;
    pFsAA->dispFBP = 0;

    pFsAA->drawWd = wd;
    pFsAA->drawHt = ht;
    pFsAA->drawPSM = SCE_GS_PSMCT32;
    pFsAA->drawFBP = (wd * dht * 2) >> 13;

    pFsAA->zPSM = SCE_GS_PSMZ32;
    pFsAA->zFBP = pFsAA->drawFBP + ((wd * ht * 4) >> 13);
    pFsAA->zTest = 3;

    pFsAA->shadWd = wd;
    pFsAA->shadHt = ht;
    pFsAA->shadPSM = SCE_GS_PSMCT16S;
    pFsAA->shadFBP = pFsAA->zFBP + ((wd * ht * 4) >> 13);

    sceGsSetDefDispEnv(&pFsAA->dispEnv, pFsAA->dispPSM, pFsAA->dispWd, pFsAA->dispHt, 0, 0);
    pFsAA->dispEnv.dispfb.FBP = pFsAA->dispFBP;

    gRdr.bkColour.r = 0;
    gRdr.bkColour.g = 0;
    gRdr.bkColour.b = 64;
    Rdr_AASetDrawEnv(&pFsAA->backClrEnv, pFsAA->drawFBP, pFsAA->drawPSM, pFsAA->drawWd, pFsAA->drawHt, pFsAA->zFBP,
            pFsAA->zPSM, pFsAA->zTest, 0, 1, gRdr.bkColour.r, gRdr.bkColour.g, gRdr.bkColour.b, gRdr.bkColour.a);

    Rdr_AASetDrawEnv(&pFsAA->backEnv, pFsAA->drawFBP, pFsAA->drawPSM, pFsAA->drawWd, pFsAA->drawHt, pFsAA->zFBP,
            pFsAA->zPSM, pFsAA->zTest, 0, 0, 0, 0, 0, 0);

    Rdr_AASetDrawEnv(&pFsAA->frontEnv, pFsAA->dispFBP, pFsAA->dispPSM, pFsAA->dispWd, pFsAA->dispHt, pFsAA->zFBP,
            pFsAA->zPSM, 0, 1, 0, 0, 0, 0, 0);

    *(u_long *) &pFsAA->frontEnv.drawEnv.scissor1 = SCE_GS_SET_SCISSOR(0, pFsAA->dispWd, 0, pFsAA->dispHt);
    *(u_long *) &pFsAA->frontEnv.drawEnv.xyoffset1 = SCE_GS_SET_XYOFFSET(0, 0);

    Rdr_AASetDrawEnv(&pFsAA->shadEnv, pFsAA->shadFBP, pFsAA->shadPSM, pFsAA->shadWd, pFsAA->shadHt, pFsAA->zFBP,
            pFsAA->zPSM, 0, 1, 0, 0, 0, 0, 0);

    Rdr_AASetDrawEnv(&pFsAA->shadClrEnv, pFsAA->shadFBP, pFsAA->shadPSM, pFsAA->shadWd, pFsAA->shadHt, pFsAA->zFBP,
            pFsAA->zPSM, 0, 1, 1, 0, 0, 0, 0);

    pFsAA->shadClrEnv.drawEnv.dthe.DTHE = 0;
    pFsAA->shadEnv.drawEnv.dthe.DTHE = 0;

    pFsAA->backTex0 = SCE_GS_SET_TEX0(pFsAA->drawFBP * 32, (pFsAA->drawWd >> 6) & 0x3F, pFsAA->drawPSM, 10, 10, 1, 1,
            0, 0, 0, 0, 0);
    pFsAA->shadTex0 = SCE_GS_SET_TEX0(pFsAA->shadFBP * 32, (pFsAA->shadWd >> 6) & 0x3F, pFsAA->shadPSM, 10, 10, 1, 1,
            0, 0, 0, 0, 0);

    gRdr_FsNoClear = FALSE;
}

/*
================
Rdr_AAApplyBackBuffer

Draws the back buffer into the one that is shown, in strips of 32 pixels. The pattern in DIMX hides that a colour has fewer bits there
================
*/
void Rdr_AAApplyBackBuffer(void)
{
    u32 i;
    void *pRegs;    // our name
    u32 qwc;        // our name

    Rdr_BeginRegsCount(7);
    Rdr_AddReg(gRdr_FsAA.backTex0, SCE_GS_TEX0_1);
    Rdr_AddReg(SCE_GS_SET_TEX1(1, 0, 1, 1, 1, 0, 1), SCE_GS_TEX1_1);
    Rdr_AddReg(SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 0, 0), SCE_GS_TEST_1);
    Rdr_AddReg(SCE_GS_SET_CLAMP(1, 1, 0, 0, 0, 0), SCE_GS_CLAMP_1);
    Rdr_AddReg(SCE_GS_SET_DIMX(4, 2, 5, 3, 0, 6, 1, 7, 5, 3, 4, 2, 1, 7, 0, 6), SCE_GS_DIMX);
    Rdr_AddReg(SCE_GS_SET_PRIM(6, 0, 1, 0, 0, 0, 1, 0, 0), SCE_GS_PRIM);
    Rdr_AddReg(SCE_GS_SET_RGBAQ(128, 128, 128, 128, 0), SCE_GS_RGBAQ);

    // two corners for each strip, UV and XYZ2 of each
    Rdr_AddReg(SCE_GIF_SET_TAG(gRdr_FsAA.drawWd / 32, 1, 0, 0, 1, 4), 0x5353);

    for (i = 0; i < gRdr_FsAA.drawWd; i += 32) {
        Rdr_AddReg(SCE_GS_SET_UV(i * 16, 0), SCE_GS_SET_XYZ(i * 16, 0, 0));
        Rdr_AddReg(SCE_GS_SET_UV((i + 32) * 16, gRdr_FsAA.dispHt * 16), SCE_GS_SET_XYZ((i + 32) * 16, gRdr_FsAA.dispHt * 16, 0));
    }

    pRegs = Rdr_EndRegsCount(&qwc);

    FlushCache(WRITEBACK_DCACHE);
    sceGsSyncPath(0, 0);

    *D2_QWC = qwc;
    if (((u32) pRegs & SPR_BASE) == SPR_BASE) {
        // on the scratchpad
        *D2_MADR = ((u32) pRegs & 0x0FFFFFFF) | 0x80000000;
    } else {
        *D2_MADR = (u32) pRegs & 0x0FFFFFFF;
    }
    *D2_CHCR = 0x101;    // start, from memory
}

/*
================
Rdr_AAEndFrame

Shows the frame that has just been drawn, saves it to a file if gRdrScreenGrab is set, and clears the back buffer for the next one unless
Rdr_AANoClearEnable forbade it
================
*/
void Rdr_AAEndFrame(void)
{
    sceGsSyncPath(0, 0);

    gRdrMetrics.renderTime = gRdr.vif1Count * 0.32f;

    sceGsSyncV(0);

    sceGsPutDrawEnv(&gRdr_FsAA.frontEnv.gifTag);
    sceGsSyncPath(0, 0);

    Rdr_AAApplyBackBuffer();
    sceGsSyncPath(0, 0);

    if (!gRdr_FsNoClear) {
        if (gRdrScreenGrab) {
            StoreTextureVIF1((u_long128 *) gRdrScreen, (u16) gRdr_FsAA.drawFBP * 32, SCE_GS_PSMCT32, 0, 0, 640, 256,
                    640);
            StoreTextureVIF1((u_long128 *) &gRdrScreen[640 * 256 * 4], (u16) gRdr_FsAA.drawFBP * 32, SCE_GS_PSMCT32, 0,
                    256, 640, 256, 640);
            GrabTGA();
            gRdrScreenGrab = FALSE;
        }

        sceGsPutDrawEnv(&gRdr_FsAA.backClrEnv.gifTag);
        sceGsSyncPath(0, 0);

        sceGsPutDispEnv(&gRdr_FsAA.dispEnv);
        sceGsSyncPath(0, 0);
    } else {
        sceGsPutDrawEnv(&gRdr_FsAA.backEnv.gifTag);
        sceGsSyncPath(0, 0);

        sceGsPutDispEnv(&gRdr_FsAA.dispEnv);
        sceGsSyncPath(0, 0);
    }
}

/*
================
Rdr_AANoClearEnable

With enable the next frames are drawn over the old one instead of a cleared picture. It ends the frame that is being drawn and starts another
================
*/
void Rdr_AANoClearEnable(int enable)
{
    gRdr_FsNoClear = enable;

    if (gRdr.inFrame) {
        Rdr_EndFrame();
        Rdr_StartFrame();
    }
}

/*
================
GrabTGA

Writes the picture in gRdrScreen, 640 by 512 pixels, to a file on the developer's computer
================
*/
static void GrabTGA(void)
{
    s8 FileName[256];
    u8 *pGSMemDump;
    u8 *pSrc;
    u8 *pDest;
    s32 FileHandle;
    s32 x;
    s32 y;
    t_TARGAHEADER *pTargaHeader;
    static s32 ScreenCount = 0;

    pGSMemDump = gRdrScreen;
    sprintf((char *) FileName, "host0:\\Grabs\\GRAB%04d.tga", ScreenCount);

    FileHandle = sceOpen((char *) FileName, SCE_WRONLY | SCE_CREAT | SCE_TRUNC);
    if (FileHandle < 0) {
        printf("\nCould Not Open %s for ScreenCapture", FileName);
        return;
    }

    pTargaHeader = (t_TARGAHEADER *) pTGAMemory;
    memset(pTargaHeader, 0, sizeof(t_TARGAHEADER));

    pTargaHeader->ImageType = 2;
    pTargaHeader->ImageWidth = 640;
    pTargaHeader->ImageHeight = 512;
    pTargaHeader->PixelDepth = 24;

    pSrc = pGSMemDump;
    pDest = (u8 *) (pTargaHeader + 1);

    for (y = 511; y >= 0; y--) {
        for (x = 0; x < 640; x++) {
            pDest[y * 640 * 3 + x * 3 + 2] = *pSrc++;
            pDest[y * 640 * 3 + x * 3 + 1] = *pSrc++;
            pDest[y * 640 * 3 + x * 3] = *pSrc++;
            pSrc++;
        }
    }

    sceWrite(FileHandle, pTGAMemory, sizeof(pTGAMemory));
    sceClose(FileHandle);

    ScreenCount++;
}

/*
================
StoreTextureVIF1

Copies a part of the graphics chip's memory to base_addr. start_addr counts in units of 256 bytes
================
*/
static void StoreTextureVIF1(u_long128 *base_addr, short start_addr, short pixel_mode, short x, short y, short w,
        short h, short frame_width)
{
    sceGsStoreImage gsImage;

    sceGsSetDefStoreImage(&gsImage, start_addr, frame_width / 64, pixel_mode, x, y, w, h);
    FlushCache(WRITEBACK_DCACHE);
    sceGsSyncPath(0, 0);

    sceGsExecStoreImage(&gsImage, base_addr);

    sceGsSyncPath(0, 0);
    FlushCache(WRITEBACK_DCACHE);
}
