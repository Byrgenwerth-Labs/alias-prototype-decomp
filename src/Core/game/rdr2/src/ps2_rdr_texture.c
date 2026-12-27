// ps2_rdr_texture.c -- pictures: where they go in the graphics chip's memory, and which one is drawn with

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/rdr2/inc/ps2_rdr_dma.h"
#include "Core/game/rdr2/inc/ps2_rdr_mem.h"

static u64 gTexFlush[4] = { SCE_GIF_SET_TAG(1, 1, 0, 0, 0, 1), SCE_GIF_PACKED_AD, 0, SCE_GS_TEXFLUSH };

/*
================
Rdr_TexInit

Pictures get the graphics chip's memory behind the buffer for shadows. The first page is for the grey levels that pictures without colours of their
own share
================
*/
void Rdr_TexInit(void)
{
    gRdr.nVramTexStart = gRdr_FsAA.shadFBP * 8192;
    gRdr.nVramTexEnd = 0x400000;

    gRdr.nLinGradClutStart = gRdr.nVramTexStart / 256;
    gRdr.nVramTexStart += 8192;

    gRdr.nVramBuffPtr = gRdr.nVramTexStart;
    gRdr.nUploadNum = 1;
    gRdr.pLinGrad = NULL;
}

/*
================
Rdr_TexTerm

Does nothing
================
*/
void Rdr_TexTerm(void)
{
}

/*
================
Rdr_TextureConstruct

Has to be called once for a picture that was loaded: works out where its pixels and its table of colours stand in the file
================
*/
void Rdr_TextureConstruct(sRdrTexture *pTex)
{
    u32 bpp = 0;

    // behind the head and the list of pieces, at the next multiple of 32
    pTex->pBitmap = (u8 *) pTex + (sizeof(sRdrTexture) + pTex->numChunks * sizeof(sRdrTextureChunk) + 31) / 32 * 32;

    switch (pTex->format) {
    case SCE_GS_PSMCT32:
        bpp = 32;
        break;

    case SCE_GS_PSMCT16:
        bpp = 16;
        break;

    case SCE_GS_PSMT8:
        bpp = 8;
        break;

    case SCE_GS_PSMT4:
        bpp = 4;
        break;
    }

    if (bpp <= 8) {
        pTex->pClut = pTex->pBitmap + (pTex->wd * pTex->ht * bpp / 8 + 31) / 32 * 32;
    }
}

/*
================
Rdr_TexStartFrame

Forgets all pictures in the graphics chip's memory, and sends the shared grey levels again
================
*/
void Rdr_TexStartFrame(void)
{
    gRdr.nVramBuffPtr = gRdr.nVramTexStart;
    gRdr.nUploadNum++;
    gRdr.pLastTexture = NULL;

    Rdr_UploadTex(SCE_GS_PSMCT32, gRdr.nLinGradClutStart, 16, 16, 1, 16 * 16 * 4 / 16, gRdr.pLinGrad);
}

/*
================
Rdr_TexUploadPath2

Sends a picture to the graphics chip unless it is there already, and returns whether it had to. When the memory is full it begins at the start again
================
*/
u32 Rdr_TexUploadPath2(sRdrTexture *pTex)
{
    u8 *pUpData;
    u32 bpp8Format;
    u32 chunk;
    u32 vramStart;
    u32 vramClut;
    u32 numpages;
    sRdrTextureChunk *pChunk;

    if (pTex->loaded == gRdr.nUploadNum) {
        return FALSE;
    }

    numpages = pTex->texNumPages;
    if (gRdr.nVramBuffPtr + numpages * 8192 > gRdr.nVramTexEnd) {
        gRdr.nVramBuffPtr = gRdr.nVramTexStart;
        gRdr.nUploadNum++;
    }

    pTex->loaded = gRdr.nUploadNum;

    // from here on places are counted in units of 256 bytes, 32 to a page
    vramStart = gRdr.nVramBuffPtr / 256;
    gRdr.nVramBuffPtr += numpages * 8192;

    if (pTex->format == SCE_GS_PSMT4) {
        if (pTex->flags & 0x100) {
            vramClut = vramStart + (numpages - 1) * 32;
        } else {
            vramClut = vramStart + 31;
        }

        Rdr_UploadTex(SCE_GS_PSMCT32, vramClut, 8, 2, 1, 8 * 2 * 4 / 16, pTex->pClut);

        TEX0_HIGH(pTex->tex0) = (TEX0_HIGH(pTex->tex0) & ~TEX0_HIGH_CBP) | (vramClut << 5);
    } else if (pTex->format == SCE_GS_PSMT8) {
        bpp8Format = pTex->flags & 0x3;

        if (bpp8Format == 1 || bpp8Format == 2) {
            vramClut = gRdr.nLinGradClutStart;
        } else {
            if (pTex->flags & 0x100) {
                vramClut = vramStart + (pTex->texNumPages - 1) * 32;
            } else {
                vramClut = vramStart + 28;
            }

            Rdr_UploadTex(SCE_GS_PSMCT32, vramClut, 16, 16, 1, 16 * 16 * 4 / 16, pTex->pClut);
        }

        TEX0_HIGH(pTex->tex0) = (TEX0_HIGH(pTex->tex0) & ~TEX0_HIGH_CBP) | (vramClut << 5);
    }

    pUpData = pTex->pBitmap;
    pChunk = (sRdrTextureChunk *) (pTex + 1);

    for (chunk = 0; chunk < pTex->numChunks; chunk++, pChunk++) {
        // the width stands for the height, too
        Rdr_UploadTex(pTex->upFormat, vramStart + pChunk->blockOffset + pChunk->pageOffset * 32, pTex->chunkWidth, pTex->chunkWidth,
                pTex->chunkWidth / 64 ? pTex->chunkWidth / 64 : 1, pTex->chunkSize / 16, pUpData);

        pUpData += pTex->chunkSize;
    }

    TEX0_LOW(pTex->tex0) = (TEX0_LOW(pTex->tex0) & ~TEX0_LOW_TBP) | vramStart;

    return TRUE;
}

/*
================
Rdr_SetTexture

Makes the graphics chip draw with this picture. It has to be in its memory: Rdr_TexUploadPath2
================
*/
void Rdr_SetTexture(sRdrTexture *pTex)
{
    void *pRegs;    // our name
    u32 qwc;        // our name

    Rdr_BeginRegs();

    if (pTex != gRdr.pLastTexture) {
        Rdr_AddReg(pTex->tex0, SCE_GS_TEX0_1);
        gRdr.pLastTexture = pTex;
    }

    if (pTex->clamp != gRdr.lastTexClamp) {
        Rdr_AddReg(pTex->clamp, SCE_GS_CLAMP_1);
        gRdr.lastTexClamp = pTex->clamp;
    }

    pRegs = Rdr_EndRegs(&qwc);
    if (qwc) {
        Rdr_AddDmaFlushRefDirect(RDR_DMA_VIF1, pRegs, qwc);
    }
}

/*
================
Rdr_SetSubTexture

The picture set last holds three in its pages, one behind the other, one for each of red, green and blue: draws with number subTex from now on, and
only into its own colour. Does nothing for other pictures
================
*/
void Rdr_SetSubTexture(u32 subTex)
{
    static u32 mask[3] = { 0xFF00FFFF, 0xFFFF00FF, 0xFFFFFF00 };
    u32 vramStart;
    u32 val;
    u64 tex0;
    void *pRegs;    // our name
    u32 qwc;        // our name

    if ((gRdr.pLastTexture->flags & 0x3) != 2) {
        return;
    }

    val = TEX0_LOW(gRdr.pLastTexture->tex0);
    vramStart = val & TEX0_LOW_TBP;
    vramStart += subTex * (gRdr.pLastTexture->texNumPages / 3) * 32;

    tex0 = gRdr.pLastTexture->tex0;
    TEX0_LOW(tex0) = (val & ~TEX0_LOW_TBP) | vramStart;

    Rdr_BeginRegs();
    Rdr_AddReg(tex0, SCE_GS_TEX0_1);
    Rdr_AddReg(SCE_GS_SET_FRAME(gRdr_FsAA.drawFBP, gRdr_FsAA.drawWd / 64, SCE_GS_PSMCT32, mask[subTex]), SCE_GS_FRAME_1);
    pRegs = Rdr_EndRegs(&qwc);

    Rdr_AddDmaFlushRefDirect(RDR_DMA_VIF1, pRegs, qwc);
}

/*
================
Rdr_TexFlush

Has to be called when pictures have been sent and before they are drawn with: the graphics chip then forgets what it kept of the old ones
================
*/
void Rdr_TexFlush(void)
{
    Rdr_AddDmaRefDirect(RDR_DMA_VIF1, gTexFlush, sizeof(gTexFlush) / 16);
}

/*
================
Rdr_UploadTex

Sends img_qwc units of 16 bytes at pImage to the place vramAddr in the graphics chip's memory, which counts in units of 256 bytes. buffWidth counts in
units of 64 pixels
================
*/
void Rdr_UploadTex(u32 format, u32 vramAddr, u32 pixWidth, u32 pixHeight, u32 buffWidth, u32 img_qwc, u8 *pImage)
{
    void *pRegs;    // our name
    u32 qwc;        // our name

    Rdr_BeginRegsCount(4);
    Rdr_AddReg(SCE_GS_SET_BITBLTBUF(0, 0, 0, vramAddr, buffWidth, format), SCE_GS_BITBLTBUF);
    Rdr_AddReg(SCE_GS_SET_TRXREG(pixWidth, pixHeight), SCE_GS_TRXREG);
    Rdr_AddReg(SCE_GS_SET_TRXPOS(0, 0, 0, 0, 0), SCE_GS_TRXPOS);
    Rdr_AddReg(SCE_GS_SET_TRXDIR(0), SCE_GS_TRXDIR);
    Rdr_AddReg(SCE_GIF_SET_TAG(img_qwc, 1, 0, 0, 2, 0), 0);    // the picture follows
    pRegs = Rdr_EndRegsCount(&qwc);

    Rdr_AddDmaRefDirect(RDR_DMA_VIF1, pRegs, qwc);
    Rdr_AddDmaRefDirect(RDR_DMA_VIF1, pImage, img_qwc);
}
