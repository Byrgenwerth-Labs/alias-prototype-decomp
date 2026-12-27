// ps2_rdr_sprite.c -- draws rectangles and pictures onto the picture. Their places are pixels, (0, 0) at its middle

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/rdr2/inc/ps2_rdr_mem.h"

/*
================
Rdr_FillRect

Draws a rectangle of one colour, 0xRRGGBB. The highest byte of rgba isn't used
================
*/
void Rdr_FillRect(float x, float y, float w, float h, u32 rgba)
{
    u32 *pPacket;    // our name

    pPacket = Rdr_MemAlloc(96);

    ((u64 *) pPacket)[0] = SCE_GIF_SET_TAG(1, 1, 1, SCE_GS_SET_PRIM(5, 0, 0, 0, 0, 0, 1, 0, 0), 0, 5);
    pPacket[2] = 0x55551;    // RGBAQ, four times XYZ2

    pPacket[4] = (rgba >> 16) & 0xFF;
    pPacket[5] = (rgba >> 8) & 0xFF;
    pPacket[6] = rgba & 0xFF;
    pPacket[7] = 128;

    x = (x + 2048.0f) * 16.0f;
    y = (y + 2048.0f) * 16.0f;
    w *= 16.0f;
    h *= 16.0f;

    pPacket[8] = (s32) x;
    pPacket[9] = (s32) y;
    pPacket[10] = 0;
    pPacket[11] = 0;
    pPacket[12] = (s32) (x + w);
    pPacket[13] = (s32) y;
    pPacket[14] = 0;
    pPacket[15] = 0;
    pPacket[16] = (s32) (x + w);
    pPacket[17] = (s32) (y + h);
    pPacket[18] = 0;
    pPacket[19] = 0;
    pPacket[20] = (s32) x;
    pPacket[21] = (s32) (y + h);
    pPacket[22] = 0;
    pPacket[23] = 0;

    Rdr_AddDmaRefDirect(RDR_DMA_VIF1, pPacket, 6);
}

/*
================
Rdr_Sprite

Works out everything to draw a picture as two triangles, but never sends it. guess: not finished, or left behind by Rdr_Sprite2
================
*/
void Rdr_Sprite(sRdrTexture *pTex, float x, float y, float w, float h, u32 rgba)
{
    u32 *pPacket;    // our name

    Rdr_TexUploadPath2(pTex);

    pPacket = Rdr_MemAlloc(192);

    ((u64 *) pPacket)[0] = SCE_GIF_SET_TAG(2, 0, 0, 0, 0, 1);
    pPacket[2] = SCE_GIF_PACKED_AD;
    pPacket[3] = 0;

    pPacket[4] = rgba;
    pPacket[5] = 0;
    pPacket[6] = SCE_GS_RGBAQ;
    pPacket[7] = 0;

    ((u64 *) pPacket)[4] = pTex->tex0;
    pPacket[10] = SCE_GS_TEX0_1;
    pPacket[11] = 0;

    ((u64 *) pPacket)[6] = SCE_GIF_SET_TAG(1, 1, 1, SCE_GS_SET_PRIM(5, 0, 1, 0, 0, 0, 1, 0, 0), 0, 8);
    pPacket[14] = 0x53535353;    // four times UV, XYZ2
    pPacket[15] = 0;

    x = (x + 2048.0f) * 16.0f;
    y = (y + 2048.0f) * 16.0f;
    w *= 16.0f;
    h *= 16.0f;

    pPacket[16] = 0;
    pPacket[17] = 0;
    pPacket[18] = 0;
    pPacket[19] = 0;
    pPacket[20] = (s32) x;
    pPacket[21] = (s32) y;
    pPacket[22] = 0;
    pPacket[23] = 0;

    pPacket[24] = (s32) (pTex->wd * 16.0f);
    pPacket[25] = 0;
    pPacket[26] = 0;
    pPacket[27] = 0;
    pPacket[28] = (s32) (x + w);
    pPacket[29] = (s32) y;
    pPacket[30] = 0;
    pPacket[31] = 0;

    pPacket[32] = (s32) (pTex->wd * 16.0f);
    pPacket[33] = (s32) (pTex->ht * 16.0f);
    pPacket[34] = 0;
    pPacket[35] = 0;
    pPacket[36] = (s32) (x + w);
    pPacket[37] = (s32) (y + h);
    pPacket[38] = 0;
    pPacket[39] = 0;

    pPacket[40] = 0;
    pPacket[41] = (s32) (pTex->ht * 16.0f);
    pPacket[42] = 0;
    pPacket[43] = 0;
    pPacket[44] = (s32) x;
    pPacket[45] = (s32) (y + h);
    pPacket[46] = 0;
    pPacket[47] = 0;
}

/*
================
Rdr_Sprite2

Draws a picture as a sprite. rgba, 0xAABBGGRR, is what its colours are multiplied by, 128 for 1
================
*/
void Rdr_Sprite2(sRdrTexture *pTex, float x, float y, float w, float h, u32 rgba)
{
    u64 *pPacket;    // our name

    Rdr_TexUploadPath2(pTex);

    pPacket = Rdr_MemAlloc(112);

    pPacket[0] = SCE_GIF_SET_TAG(3, 1, 0, 0, 0, 1);
    pPacket[1] = SCE_GIF_PACKED_AD;

    pPacket[2] = rgba;
    pPacket[3] = SCE_GS_RGBAQ;

    pPacket[4] = pTex->tex0;
    pPacket[5] = SCE_GS_TEX0_1;

    pPacket[6] = SCE_GS_SET_PRIM(6, 0, 1, 0, 1, 0, 1, 0, 0);
    pPacket[7] = SCE_GS_PRIM;

    pPacket[8] = SCE_GIF_SET_TAG(1, 1, 0, 0, 1, 4);
    pPacket[9] = 0x5353;    // twice UV, XYZ2

    x = (x + 2048.0f) * 16.0f;
    y = (y + 2048.0f) * 16.0f;
    w *= 16.0f;
    h *= 16.0f;

    pPacket[10] = SCE_GS_SET_UV(0, 0);
    pPacket[11] = SCE_GS_SET_XYZ(x, y, 0);
    pPacket[12] = SCE_GS_SET_UV((u32) (pTex->wd * 16.0f), (u32) (pTex->ht * 16.0f));
    pPacket[13] = SCE_GS_SET_XYZ(x + w, y + h, 0);

    Rdr_AddDmaRefDirect(RDR_DMA_VIF1, pPacket, 7);
}
