// ps2_rdr.c -- starts the drawing, begins and ends each frame, and clears the graphics chip's memory

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/rdr2/inc/ps2_rdr_vu.h"

sRdr gRdr;
sRdrCamera gRdrCamera;
sRdrMetrics gRdrMetrics;
sRdrCamera gRdrPrevCamera;
int gRdr_RendTex;
int gRdr_PutRendTex;

/*
================
Rdr_InitGS

Resets the graphics chip and clears its memory. vidMode is SCE_GS_PAL or SCE_GS_NTSC
================
*/
void Rdr_InitGS(int vidMode)
{
    sceGsResetGraph(0, SCE_GS_INTERLACE, (s16) vidMode, SCE_GS_FIELD);
    Rdr_GifClearVram();
}

/*
================
Rdr_Vif1IntHandler

Called when vector interface 1 has come to the tag of Rdr_AddDmaVifInt, at the end of a frame's drawing: notes how long that took, and lets the
interface go on
================
*/
int Rdr_Vif1IntHandler(int ca)
{
    u16 count = *T1_COUNT;    // our name

    gRdr.vif1Count = count - gRdr.vif1LastCount;

    *VIF1_FBRST = 0x8;        // ends the stop that came with the interrupt

    ExitHandler();
    return -1;
}

/*
================
Rdr_Init

Starts everything that draws. wd and ht are the size of the picture that is drawn, dHt the height of the one that is shown
================
*/
void Rdr_Init(u32 wd, u32 ht, u32 dHt, int vidMode)
{
    sRdr *pRdr = &gRdr;

    pRdr->drawWd = wd;
    pRdr->drawHt = ht;
    pRdr->dispHt = dHt;
    pRdr->videoMode = vidMode;
    pRdr->bkColour.r = 0;
    pRdr->bkColour.g = 0;
    pRdr->bkColour.b = 0;

    pRdr->lastVUPaths = 0;
    pRdr->lastVUProg = -1;
    pRdr->pLastPrimShader = NULL;
    pRdr->lastTexClamp = -1;
    pRdr->pLastTexture = NULL;
    pRdr->vif1Count = 0;
    pRdr->vif1LastCount = 0;

    Rdr_InitGS(vidMode);
    Rdr_AAInit();
    Rdr_TexInit();
    Rdr_AlphaInit();
    Rdr_LightInit(768);
    Rdr_DSVInit();
    Rdr_MemInit();
    Rdr_DmaInit();
    Rdr_PrimBufferInit();
    Rdr_ShapeInit();

    AddIntcHandler(INTC_VIF1, Rdr_Vif1IntHandler, 0);
    EnableIntc(INTC_VIF1);

    pRdr->inFrame = FALSE;
}

/*
================
Rdr_Term
================
*/
void Rdr_Term(void)
{
    Rdr_MemTerm();
}

/*
================
Rdr_StartFrame

Has to be called before anything is drawn in a frame
================
*/
void Rdr_StartFrame(void)
{
    Rdr_TexStartFrame();
    Rdr_AlphaFrameInit();

    gRdr.inFrame = TRUE;

    Rdr_AddDmaCall(RDR_DMA_VIF1, Rdr_VUStartFrameProg, 0, 0);
    gRdr.lastVUPaths = 0;

    gRdr.currBasicPrim = -1;
}

/*
================
Rdr_EndFrame

Draws what has been waiting, sends the frame to the graphics chip, and gets ready for the next one
================
*/
void Rdr_EndFrame(void)
{
    Rdr_AlphaFlush();
    Rdr_PrimBufferFlushAll();
    Rdr_DrawMetrics();
    Rdr_AAEndFrame();

    Rdr_AddDmaVifInt(RDR_DMA_VIF1);
    Rdr_DmaSwapBuffers();
    gRdr.vif1LastCount = *T1_COUNT;

    Rdr_MemSwapBuffers();
    gRdr.frameNumber++;
}

/*
================
GrabVram

Only waits until the graphics chip is done. guess: it once saved the chip's memory, and ReplaceVram brought it back
================
*/
void GrabVram(void)
{
    sceGsSyncPath(0, 0);
}

/*
================
ReplaceVram

Only waits until the graphics chip is done
================
*/
void ReplaceVram(void)
{
    sceGsSyncPath(0, 0);
}

/*
================
Rdr_GifClearVram

Draws a black square of 1024 by 1024 pixels at the start of the graphics chip's memory, and waits until it is there
================
*/
void Rdr_GifClearVram(void)
{
    sceGifPacket gif_pkt;
    sceDmaChan *dmaGIF;

    dmaGIF = sceDmaGetChan(SCE_DMA_GIF);

    // the packet is made on the scratchpad
    sceGifPkInit(&gif_pkt, (u_long128 *) SPR_BASE);
    sceGifPkReset(&gif_pkt);

    sceGifPkAddGsData(&gif_pkt, SCE_GIF_SET_TAG(8, 1, 0, 0, 0, 1));
    sceGifPkAddGsData(&gif_pkt, SCE_GIF_PACKED_AD);

    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_FRAME(0, 1024 / 64, SCE_GS_PSMCT32, 0));
    sceGifPkAddGsData(&gif_pkt, SCE_GS_FRAME_1);

    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_XYOFFSET(0, 0));
    sceGifPkAddGsData(&gif_pkt, SCE_GS_XYOFFSET_1);

    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_SCISSOR(0, 1023, 0, 1023));
    sceGifPkAddGsData(&gif_pkt, SCE_GS_SCISSOR_1);

    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, 1));
    sceGifPkAddGsData(&gif_pkt, SCE_GS_TEST_1);

    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_PRIM(6, 0, 0, 0, 0, 0, 0, 0, 0));
    sceGifPkAddGsData(&gif_pkt, SCE_GS_PRIM);

    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_RGBAQ(0, 0, 0, 0, 0x3F800000));
    sceGifPkAddGsData(&gif_pkt, SCE_GS_RGBAQ);

    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_XYZ(0, 0, 0));
    sceGifPkAddGsData(&gif_pkt, SCE_GS_XYZF2);

    sceGifPkAddGsData(&gif_pkt, SCE_GS_SET_XYZ(1023 * 16, 1023 * 16, 0));
    sceGifPkAddGsData(&gif_pkt, SCE_GS_XYZF2);

    sceGifPkTerminate(&gif_pkt);

    sceGsSyncPath(0, 0);
    sceDmaSendN(dmaGIF, (void *) ((u32) gif_pkt.pBase | 0x80000000), sceGifPkSize(&gif_pkt));
    sceGsSyncPath(0, 0);
}
