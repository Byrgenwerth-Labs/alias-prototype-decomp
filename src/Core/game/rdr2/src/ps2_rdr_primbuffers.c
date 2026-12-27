// ps2_rdr_primbuffers.c -- lines and sprites that are collected until they are drawn together

#include "common.h"
#include "Core/game/rdr2/inc/ps2_rdr_mem.h"
#include "Core/game/rdr2/inc/ps2_rdr_dma.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

// Which edges of what the graphics chip can draw, 0 to 4095 in both directions, a point lies beyond
#define CLIP_LEFT 1      // our name
#define CLIP_RIGHT 2     // our name
#define CLIP_TOP 4       // our name
#define CLIP_BOTTOM 8    // our name

#define CLIP_CODE(code, x, y) /* our name */ \
{ \
    (code) = 0; \
    if ((x) < 0.0f) { \
        (code) |= CLIP_LEFT; \
    } else if ((x) > 4095.0f) { \
        (code) |= CLIP_RIGHT; \
    } \
    if ((y) < 0.0f) { \
        (code) |= CLIP_TOP; \
    } else if ((y) > 4095.0f) { \
        (code) |= CLIP_BOTTOM; \
    } \
}

u32 gaMaxPrims[5] = { 1000, 2000, 1000, 1000, 1000 };
u32 gaMaxVerts[5] = { 2000, 6000, 4000, 4000, 1000 };
u32 gaSizeVtxFmt[5] = { 16, 0, 0, 24 };
u32 gaSizeQWVtxFmt[5] = { 2, 0, 0, 3 };
sRdrPrimBufMgr *gpRdrPrimBufMgr[5];

/*
================
Rdr_PrimBufferInit

Makes the buffers, one for each kind of primitive
================
*/
void Rdr_PrimBufferInit(void)
{
    u32 lp;
    sRdrPrimBufMgr *pPrimBufMgr; // our name

    for (lp = 0; lp < RDR_PRIMBUF_NUMTYPE; lp++) {
        gpRdrPrimBufMgr[lp] = pPrimBufMgr = Mem_Malloc(sizeof(sRdrPrimBufMgr), "Rdr Prim Buf Mgr");
        pPrimBufMgr->pPrimBuf = Mem_Malloc(gaMaxPrims[lp] * sizeof(sRdrPrimBufEntry), "    Prim Buf Entries");
        pPrimBufMgr->numPrim = 0;
        pPrimBufMgr->pVB = Mem_Malloc(gaSizeVtxFmt[lp] * gaMaxVerts[lp], "    Prim Buf Vtx Buffer");
        pPrimBufMgr->numVtx = 0;
        pPrimBufMgr->type = lp;
    }
}

/*
================
Rdr_PrimBufferFrameInit

Does nothing
================
*/
void Rdr_PrimBufferFrameInit(void)
{
}

/*
================
Rdr_PrimBufferFlushAll

Draws everything that was collected
================
*/
void Rdr_PrimBufferFlushAll(void)
{
    u32 blp;
    sRdrPrimBufMgr *pPrimBufMgr;

    for (blp = 0; blp < RDR_PRIMBUF_NUMTYPE; blp++) {
        pPrimBufMgr = gpRdrPrimBufMgr[blp];

        if (pPrimBufMgr->numPrim) {
            Rdr_PrimBufferFlush(pPrimBufMgr);
        }
    }
}

/*
================
Rdr_PrimBufferFlush

Draws what one buffer holds, and empties it
================
*/
void Rdr_PrimBufferFlush(sRdrPrimBufMgr *pPrimBufMgr)
{
    u32 plp;
    sRdrPrimBufEntry *pPrimEntry;

    for (plp = 0, pPrimEntry = pPrimBufMgr->pPrimBuf; plp < pPrimBufMgr->numPrim; plp++, pPrimEntry++) {
        sRdrPrim *pPrim = &pPrimEntry->prim;    // our name

        gBasicPrimState[pPrimEntry->basicPrimType]();
        gaRdrPrimShaders[pPrim->primShader](pPrim);

        switch (pPrimBufMgr->type) {
        case RDR_PRIMBUF_LINE:
            if (pPrimEntry->persp) {
                Rdr_PrimDrawLinesPersp(pPrimEntry);
            } else {
                Rdr_PrimDrawLinesOrtho(pPrimEntry);
            }
            break;

        case RDR_PRIMBUF_TRI:
            break;

        case RDR_PRIMBUF_QUAD:
            break;

        case RDR_PRIMBUF_SPRITE:
            if (pPrimEntry->persp) {
                Rdr_PrimDrawSpritesPersp(pPrimEntry);
            } else {
                Rdr_PrimDrawSpritesOrtho(pPrimEntry);
            }
            break;

        case RDR_PRIMBUF_POINT:
            break;
        }
    }

    pPrimBufMgr->numPrim = 0;
    pPrimBufMgr->numVtx = 0;
}

/*
================
Rdr_PrimBufferAdd

Adds numVtx vertices to a buffer. They join the primitive that was added last if pPrimBufEntrySrc says the same as that one, else they become a new
one. A buffer without enough room is drawn first
================
*/
void Rdr_PrimBufferAdd(u32 primBufType, sRdrPrimBufEntry *pPrimBufEntrySrc, u32 numVtx, u8 *pVSrc)
{
    sRdrPrimBufMgr *pPrimBufMgr;
    sRdrPrimBufEntry *pPrimBufEntryDst;
    sRdrPrimBufEntry *pPrimBufEntryLast;
    u8 *pVDst; // our name

    pPrimBufMgr = gpRdrPrimBufMgr[primBufType];

    if (pPrimBufMgr->numVtx + numVtx > gaMaxVerts[primBufType]) {
        Rdr_PrimBufferFlush(pPrimBufMgr);
    }

    if (pPrimBufMgr->numPrim + 1 > gaMaxPrims[primBufType]) {
        Rdr_PrimBufferFlush(pPrimBufMgr);
    }

    if (pPrimBufMgr->numPrim) {
        pPrimBufEntryLast = &pPrimBufMgr->pPrimBuf[pPrimBufMgr->numPrim - 1];

        if (pPrimBufEntryLast->basicPrimType == pPrimBufEntrySrc->basicPrimType
                && pPrimBufEntryLast->persp == pPrimBufEntrySrc->persp
                && pPrimBufEntryLast->prim.primShader == pPrimBufEntrySrc->prim.primShader
                && pPrimBufEntryLast->prim.pTexObj[0] == pPrimBufEntrySrc->prim.pTexObj[0]) {
            pPrimBufEntryLast->numVtx += numVtx;
        } else {
            pPrimBufEntryDst = &pPrimBufMgr->pPrimBuf[pPrimBufMgr->numPrim];
            *pPrimBufEntryDst = *pPrimBufEntrySrc;
            pPrimBufMgr->numPrim++;
            pPrimBufEntryDst->vertexStart = pPrimBufMgr->numVtx;
            pPrimBufEntryDst->numVtx = numVtx;
        }
    } else {
        pPrimBufEntryDst = pPrimBufMgr->pPrimBuf;
        *pPrimBufEntryDst = *pPrimBufEntrySrc;
        pPrimBufMgr->numPrim++;
        pPrimBufEntryDst->vertexStart = pPrimBufMgr->numVtx;
        pPrimBufEntryDst->numVtx = numVtx;
    }

    pVDst = &pPrimBufMgr->pVB[pPrimBufMgr->numVtx * gaSizeVtxFmt[primBufType]];
    memcpy(pVDst, pVSrc, numVtx * gaSizeVtxFmt[primBufType]);
    pPrimBufMgr->numVtx += numVtx;
}

/*
================
Rdr_PrimDrawLinesOrtho

Draws lines whose corners are places in the picture, (0, 0) at its top left
================
*/
void Rdr_PrimDrawLinesOrtho(sRdrPrimBufEntry *pPrimEntry)
{
    sRdrPBVFLine *pVSrc;
    u32 *pDma;
    u32 lp;
    u32 qwc;
    f32 wo;
    f32 ho;
    u32 *pDmaStart; // our name

    pVSrc = (sRdrPBVFLine *) &gpRdrPrimBufMgr[RDR_PRIMBUF_LINE]->pVB[pPrimEntry->vertexStart * gaSizeVtxFmt[RDR_PRIMBUF_LINE]];

    wo = 2048.0f - (f32) (gRdr.drawWd >> 1);
    ho = 2048.0f - (f32) (gRdr.drawHt >> 1);

    qwc = gaSizeQWVtxFmt[RDR_PRIMBUF_LINE] * pPrimEntry->numVtx;
    qwc++;

    pDmaStart = (u32 *) Rdr_MemAlloc(qwc << 4);
    pDma = pDmaStart;

    *(u64 *) pDma = SCE_GIF_SET_TAG(pPrimEntry->numVtx, 1, 1,
            SCE_GS_SET_PRIM(1, 0, 0, 0, 0, 0, 1, 0, 0), 0, 2);
    pDma += 2;
    *pDma++ = (SCE_GS_XYZ2 << 4) | SCE_GS_RGBAQ;
    *pDma++ = 0;

    for (lp = 0; lp < pPrimEntry->numVtx; lp++, pVSrc++) {
        *pDma++ = pVSrc->colDiff & 0xFF;
        *pDma++ = (pVSrc->colDiff >> 8) & 0xFF;
        *pDma++ = (pVSrc->colDiff >> 16) & 0xFF;
        *pDma++ = (pVSrc->colDiff >> 24) & 0xFF;

        *pDma++ = (u32) ((pVSrc->x + wo) * 16.0f);
        *pDma++ = (u32) ((pVSrc->y + ho) * 16.0f);
        *pDma++ = 0xFFFFFFFF;
        *pDma++ = 0;
    }

    Rdr_AddDmaRefDirect(RDR_DMA_VIF1, pDmaStart, qwc);
}

/*
================
Rdr_PrimDrawLinesPersp

Draws lines whose ends are places in the world. What is behind the camera or too far outside the picture for the graphics chip is cut off first
================
*/
void Rdr_PrimDrawLinesPersp(sRdrPrimBufEntry *pPrimEntry)
{
    sRdrPBVFLine *pVSrc;
    u32 lp;
    u64 *pDma;    // our name
    u32 qwc;      // our name

    pVSrc = (sRdrPBVFLine *) &gpRdrPrimBufMgr[RDR_PRIMBUF_LINE]->pVB[pPrimEntry->vertexStart * gaSizeVtxFmt[RDR_PRIMBUF_LINE]];

    Rdr_BeginRegs();

    for (lp = 0; lp < (pPrimEntry->numVtx >> 1); lp++, pVSrc += 2) {
        sVec3 vec;
        sVec3 pos1;
        sVec3 pos2;

        // where both ends are for the camera
        Vec3_Copy(&vec, (sVec3 *) &pVSrc[0].x);
        Vec3_SubEq(&vec, &gpCamera->pos);
        Vec3_MulMatTransp(&pos1, &vec, &gpCamera->mat);

        Vec3_Copy(&vec, (sVec3 *) &pVSrc[1].x);
        Vec3_SubEq(&vec, &gpCamera->pos);
        Vec3_MulMatTransp(&pos2, &vec, &gpCamera->mat);

        if (pos1.z > gpCamera->projInfo.minViewZ || pos2.z > gpCamera->projInfo.minViewZ) {
            float ooz;
            float x;
            float y;
            float ratio;
            float sx1;
            float sy1;
            float sz1;
            float sx2;
            float sy2;
            float sz2;
            u32 clip;
            u32 clip1;
            u32 clip2;

            // an end that is too near is moved along the line
            if (pos1.z < gpCamera->projInfo.minViewZ) {
                ratio = (pos2.z - gpCamera->projInfo.minViewZ) / (pos2.z - pos1.z);
                pos1.x = pos2.x + ratio * (pos1.x - pos2.x);
                pos1.y = pos2.y + ratio * (pos1.y - pos2.y);
                pos1.z = gpCamera->projInfo.minViewZ;
            } else if (pos2.z < gpCamera->projInfo.minViewZ) {
                ratio = (pos1.z - gpCamera->projInfo.minViewZ) / (pos1.z - pos2.z);
                pos2.x = pos1.x + ratio * (pos2.x - pos1.x);
                pos2.y = pos1.y + ratio * (pos2.y - pos1.y);
                pos2.z = gpCamera->projInfo.minViewZ;
            }

            // where they are in the picture
            ooz = 1.0f / pos1.z;
            sz1 = gViewMatrix.Wz * ooz;
            sx1 = pos1.x * ooz * gpCamera->dValX + 2048.0f;
            sy1 = pos1.y * ooz * gpCamera->dValY + 2048.0f;

            ooz = 1.0f / pos2.z;
            sz2 = gViewMatrix.Wz * ooz;
            sx2 = pos2.x * ooz * gpCamera->dValX + 2048.0f;
            sy2 = pos2.y * ooz * gpCamera->dValY + 2048.0f;

            CLIP_CODE(clip1, sx1, sy1);
            CLIP_CODE(clip2, sx2, sy2);

            // one end after the other is moved to the edge that it lies beyond, until both are inside or the line passes outside
            if (clip1 | clip2) {
                while (!(clip1 & clip2)) {
                    clip = clip1 ? clip1 : clip2;
                    if (clip & CLIP_LEFT) {
                        y = sy1 + (sy2 - sy1) * (0.0f - sx1) / (sx2 - sx1);
                        x = 0.0f;
                    } else if (clip & CLIP_RIGHT) {
                        y = sy1 + (sy2 - sy1) * (4095.0f - sx1) / (sx2 - sx1);
                        x = 4095.0f;
                    } else if (clip & CLIP_TOP) {
                        x = sx1 + (sx2 - sx1) * (0.0f - sy1) / (sy2 - sy1);
                        y = 0.0f;
                    } else if (clip & CLIP_BOTTOM) {
                        x = sx1 + (sx2 - sx1) * (4095.0f - sy1) / (sy2 - sy1);
                        y = 4095.0f;
                    } else {
                        break;
                    }

                    if (clip1) {
                        sx1 = x;
                        sy1 = y;
                        CLIP_CODE(clip1, sx1, sy1);
                    } else {
                        sx2 = x;
                        sy2 = y;
                        CLIP_CODE(clip2, sx2, sy2);
                    }

                    if (!(clip1 | clip2)) {
                        break;
                    }
                }
            }

            if (!(clip1 | clip2)) {
                u64 a;
                u64 b;

                a = (pVSrc[0].colDiff & 0xFF) | ((u64) ((pVSrc[0].colDiff >> 8) & 0xFF) << 32);
                b = ((pVSrc[0].colDiff >> 16) & 0xFF) | ((u64) ((pVSrc[0].colDiff >> 24) & 0xFF) << 32);
                Rdr_AddReg(a, b);

                a = ((u64) (sy1 * 16.0f) << 32) | (u64) (sx1 * 16.0f);
                b = (u64) (sz1 * 16.0f);
                Rdr_AddReg(a, b);

                a = (pVSrc[1].colDiff & 0xFF) | ((u64) ((pVSrc[1].colDiff >> 8) & 0xFF) << 32);
                b = ((pVSrc[1].colDiff >> 16) & 0xFF) | ((u64) ((pVSrc[1].colDiff >> 24) & 0xFF) << 32);
                Rdr_AddReg(a, b);

                a = ((u64) (sy2 * 16.0f) << 32) | (u64) (sx2 * 16.0f);
                b = (u64) (sz2 * 16.0f);
                Rdr_AddReg(a, b);
            }
        }
    }

    // the tag for the list goes in front of it. If there is nothing behind it, its memory is given back
    pDma = Rdr_EndRegsCount(&qwc);

    if (qwc == 1) {
        Rdr_MemShrink((u8 *) pDma, 0);
    } else {
        pDma[0] = SCE_GIF_SET_TAG((qwc - 1) / gaSizeQWVtxFmt[RDR_PRIMBUF_LINE], 1, 1,
                SCE_GS_SET_PRIM(1, 0, 0, 0, 0, 0, 1, 0, 0), 0, 2);
        pDma[1] = (SCE_GS_XYZ2 << 4) | SCE_GS_RGBAQ;
        Rdr_AddDmaFlushRefDirect(RDR_DMA_VIF1, pDma, qwc);
    }
}

/*
================
Rdr_PrimDrawSpritesPersp

Does nothing
================
*/
void Rdr_PrimDrawSpritesPersp(sRdrPrimBufEntry *pPrimEntry)
{
}

/*
================
Rdr_PrimDrawSpritesOrtho

Draws sprites whose corners are places in the picture, (0, 0) at its top left
================
*/
void Rdr_PrimDrawSpritesOrtho(sRdrPrimBufEntry *pPrimEntry)
{
    sRdrPBVFSprite *pVSrc;
    u32 lp;
    f32 wo;
    f32 ho;
    u64 *pDma;    // our name
    u32 qwc;      // our name

    pVSrc = (sRdrPBVFSprite *) &gpRdrPrimBufMgr[RDR_PRIMBUF_SPRITE]->pVB[pPrimEntry->vertexStart * gaSizeVtxFmt[RDR_PRIMBUF_SPRITE]];

    wo = 2048.0f - (f32) (gRdr.drawWd >> 1);
    ho = 2048.0f - (f32) (gRdr.drawHt >> 1);

    Rdr_BeginRegs();

    for (lp = 0; lp < pPrimEntry->numVtx; lp++, pVSrc++) {
        u64 a;
        u64 b;

        a = (pVSrc->colDiff & 0xFF) | ((u64) ((pVSrc->colDiff >> 8) & 0xFF) << 32);
        b = ((pVSrc->colDiff >> 16) & 0xFF) | ((u64) ((pVSrc->colDiff >> 24) & 0xFF) << 32);
        Rdr_AddReg(a, b);

        a = ((u64) (pVSrc->v * 16.0f * pPrimEntry->prim.pTexObj[0]->ht) << 32) | (u64) (pVSrc->u * 16.0f * pPrimEntry->prim.pTexObj[0]->wd);
        Rdr_AddReg(a, 0);

        // four corners for each sprite, of which the first two draw nothing
        a = ((u64) ((pVSrc->y + ho) * 16.0f) << 32) | (u64) ((pVSrc->x + wo) * 16.0f);
        b = 0xFFFFFFFF;
        if ((lp & 3) <= 1) {
            b |= (u64) 0x8000 << 32;
        }
        Rdr_AddReg(a, b);
    }

    pDma = Rdr_EndRegsCount(&qwc);

    pDma[0] = SCE_GIF_SET_TAG(pPrimEntry->numVtx, 1, 1, SCE_GS_SET_PRIM(4, 0, 1, 0, gRdr.bAlphaOn, 0, 1, 0, 0), 0, 3);
    pDma[1] = 0x531;    // RGBAQ, UV, XYZ2

    Rdr_AddDmaFlushRefDirect(RDR_DMA_VIF1, pDma, qwc);
}
