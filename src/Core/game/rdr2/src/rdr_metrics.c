// rdr_metrics.c -- shows on the screen how much was drawn

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/rdr2/inc/ps2_rdr_primbuffers.h"

f32 METRICS_X = 40.0f;
f32 METRICS_WD = 250.0f;
f32 METRICS_START_Y = 20.0f;
f32 METRICS_STEP_Y = 20.0f;
u8 METRICS_BK_R = 0;
u8 METRICS_BK_G = 0;
u8 METRICS_BK_B = 50;
u8 METRICS_BK_A = 200;
f32 METRICS_FNT_START = 5.0f;
sRdrPrimBufEntry gPBEntry;
sRdrPBVFSprite gSprite[4];

/*
================
Rdr_DrawMetrics

Writes how many vertices and texture bytes this frame had, each with its share of what is allowed: green when it is little, red when it is all or
more. Below them the time for the frame is a bar, whose colour tells how many times it has filled the width
================
*/
void Rdr_DrawMetrics(void)
{
    f32 posY = METRICS_START_Y;
    u8 r;
    f32 f;

    if (!gRdrMetrics.dBrawMetrics) {
        return;
    }

    gPBEntry.prim.pTexObj[0] = gpWhiteTexture;
    Rdr_PrimInitSpriteOrtho(&gPBEntry);
    gPBEntry.basicPrimType = RDR_BASICPRIMSHADER_ALPHABLEND_NOZ;
    Rdr_PrimSetSpriteColour(gSprite, METRICS_BK_R, METRICS_BK_G, METRICS_BK_B, METRICS_BK_A);

    f = (f32) gRdrMetrics.shapeVerts / 10000.0f;
    r = (u8) MIN(f * 255.0f, 255.0f);
    Rdr_FntSetClr(r, 255 - r, 0, 255);
    Rdr_PrimSetSpritePos(gSprite, METRICS_X, posY, METRICS_WD, METRICS_STEP_Y);
    Rdr_PrimSetSpriteUV(gSprite, 0.0f, 0.0f, 1.0f, 1.0f);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPBEntry, gSprite);
    Rdr_FntPrintf((s32) (METRICS_X + METRICS_FNT_START), (s32) posY, "shape verts: %d (%3.1f)\n",
            gRdrMetrics.shapeVerts, f);
    posY += METRICS_STEP_Y;

    f = (f32) gRdrMetrics.hardSkinnedVerts / 1000.0f;
    r = (u8) MIN(f * 255.0f, 255.0f);
    Rdr_FntSetClr(r, 255 - r, 0, 255);
    Rdr_PrimSetSpritePos(gSprite, METRICS_X, posY, METRICS_WD, METRICS_STEP_Y);
    Rdr_PrimSetSpriteUV(gSprite, 0.0f, 0.0f, 1.0f, 1.0f);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPBEntry, gSprite);
    Rdr_FntPrintf((s32) (METRICS_X + METRICS_FNT_START), (s32) posY, "hskin verts: %d (%3.1f)\n",
            gRdrMetrics.hardSkinnedVerts, f);
    posY += METRICS_STEP_Y;

    f = (f32) gRdrMetrics.softSkinnedVerts / 500.0f;
    r = (u8) MIN(f * 255.0f, 255.0f);
    Rdr_FntSetClr(r, 255 - r, 0, 255);
    Rdr_PrimSetSpritePos(gSprite, METRICS_X, posY, METRICS_WD, METRICS_STEP_Y);
    Rdr_PrimSetSpriteUV(gSprite, 0.0f, 0.0f, 1.0f, 1.0f);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPBEntry, gSprite);
    Rdr_FntPrintf((s32) (METRICS_X + METRICS_FNT_START), (s32) posY, "sskin verts: %d (%3.1f)\n",
            gRdrMetrics.softSkinnedVerts, f);
    posY += METRICS_STEP_Y;

    f = (f32) gRdrMetrics.frameTexBytes / (10.0f * 1024.0f * 1024.0f);
    r = (u8) MIN(f * 255.0f, 255.0f);
    Rdr_FntSetClr(r, 255 - r, 0, 255);
    Rdr_PrimSetSpritePos(gSprite, METRICS_X, posY, METRICS_WD, METRICS_STEP_Y);
    Rdr_PrimSetSpriteUV(gSprite, 0.0f, 0.0f, 1.0f, 1.0f);
    Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPBEntry, gSprite);
    Rdr_FntPrintf((s32) (METRICS_X + METRICS_FNT_START), (s32) posY, "texels: %d KB (%3.1f)\n",
            gRdrMetrics.frameTexBytes >> 10, f);
    posY += METRICS_STEP_Y;

    Rdr_FntSetClr(255, 255, 255, 255);

    if (gRdrMetrics.renderTime) {
        u32 percent = gRdrMetrics.renderTime;
        u32 wd;
        u32 rgb = 0xFF0000;

        while (percent > 100.0f) {
            percent -= 100.0f;
            rgb >>= 8;
        }

        wd = (u32) ((METRICS_WD * percent) / 100.0f);
        Rdr_PrimSetSpriteColour(gSprite, rgb >> 16, (rgb >> 8) & 0xFF, rgb & 0xFF, 255);
        Rdr_PrimSetSpritePos(gSprite, METRICS_X, posY, wd, 5.0f);
        Rdr_PrimAddSprite(RDR_PRIMBUF_SPRITE, &gPBEntry, gSprite);
    }

    Rdr_PrimBufferFlushAll();
}
