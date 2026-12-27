// ps2_rdr_vu0.c -- sends programs and data to vector unit 0, which works out lights, bones and shadows

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/rdr2/inc/ps2_rdr_dma.h"

#define DMA_CHCR_BUSY 0x100       // our name: bit STR, set as long as a channel is sending

/*
================
Rdr_VU0Init

Does nothing
================
*/
void Rdr_VU0Init(void)
{
}

/*
================
Rdr_VU0UploadMpg

Sends a program, which is a list of DMA tags, to vector unit 0, unless it is there already, and waits until it has arrived
================
*/
void Rdr_VU0UploadMpg(void *pMpg)
{
    if (gRdr.lastVU0Prog != (u32) pMpg) {
        gRdr.lastVU0Prog = (u32) pMpg;

        *D0_QWC = 0;
        *D0_TADR = (u32) pMpg & 0x0FFFFFFF;
        *D_STAT = 0x1;
        *D0_CHCR = 0x145;    // start, from memory, as a chain, the upper half of each tag as well
        SYNC();

        do {
        } while (*D0_CHCR & DMA_CHCR_BUSY);
    }
}

/*
================
Rdr_VU0Process

Lets func work on qwc units of 16 bytes at pSrc and writes the results to pDst. It all goes through three buffers of buffSz units on the scratchpad:
while func works on one in place, the next piece comes into the second and the last results leave the third. func gets the buffer and its size, and
may leave less than it got: compress says how many times the size is halved
================
*/
void Rdr_VU0Process(void *pDst, void *pSrc, u32 qwc, u32 compress, u32 buffSz, void (*func)())
{
    int inpQwc, proQwc, outQwc;
    int inpSpr, proSpr, outSpr;
    int tempSpr;

    inpQwc = MIN(qwc, buffSz);
    proQwc = 0;
    outQwc = 0;

    inpSpr = 0;
    proSpr = buffSz * 16;
    outSpr = buffSz * 32;

    do {
    } while ((*D9_CHCR & DMA_CHCR_BUSY) || (*D8_CHCR & DMA_CHCR_BUSY));

    *D8_MADR = (u32) pDst;
    *D9_MADR = (u32) pSrc;

    while (inpQwc || outQwc || proQwc) {
        // channel 9 brings the next piece, channel 8 takes the last results away
        if (inpQwc && outQwc) {
            *D9_SADR = inpSpr;
            *D9_QWC = inpQwc;
            *D8_SADR = outSpr;
            *D8_QWC = outQwc >> compress;
            *D8_CHCR = 0x100;
            *D9_CHCR = 0x101;
            SYNC();
        } else if (inpQwc) {
            *D9_SADR = inpSpr;
            *D9_QWC = inpQwc;
            *D9_CHCR = 0x101;
            SYNC();
        } else if (outQwc) {
            *D8_SADR = outSpr;
            *D8_QWC = outQwc >> compress;
            *D8_CHCR = 0x100;
            SYNC();
        }

        if (proQwc) {
            func(proSpr | SPR_BASE, proQwc);
        }

        do {
        } while ((*D9_CHCR & DMA_CHCR_BUSY) || (*D8_CHCR & DMA_CHCR_BUSY));

        // each buffer goes on to its next job
        qwc -= inpQwc;
        tempSpr = outSpr;
        outQwc = proQwc;
        outSpr = proSpr;
        proSpr = inpSpr;
        proQwc = inpQwc;
        inpQwc = MIN(qwc, buffSz);
        inpSpr = tempSpr;
    }
}

/*
================
Rdr_VU0AddDmaRefUnpack

Writes a tag for qwc vectors at pData, which are unpacked to unpackAddr in vector unit 0's memory. The data are read past the cache
================
*/
void Rdr_VU0AddDmaRefUnpack(sDmaTag *pDmaTag, void *pData, u32 qwc, u32 unpackAddr)
{
    pDmaTag->id = DMA_TAG_REF << 4;
    pDmaTag->mark = 0;
    pDmaTag->pNext = (void *) (((u32) pData & 0x0FFFFFFF) | 0x80000000);
    pDmaTag->qwc = qwc;
    pDmaTag->vif[0] = SCE_VIF1_SET_STCYCL(4, 4, 0);
    pDmaTag->vif[1] = SCE_VIF1_SET_UNPACK(unpackAddr, qwc, UNPACK_V4_32, 0);
}

/*
================
Rdr_VU0AddDmaEnd

Writes the tag that ends a list for Rdr_VU0SendDma
================
*/
void Rdr_VU0AddDmaEnd(sDmaTag *pDmaTag)
{
    pDmaTag->id = DMA_TAG_END << 4;
    pDmaTag->mark = 0;
    pDmaTag->pNext = NULL;
    pDmaTag->qwc = 0;
    pDmaTag->vif[0] = 0;
    pDmaTag->vif[1] = 0;
}

/*
================
Rdr_VU0SendDma

Sends a list to vector unit 0 and waits until it has arrived
================
*/
void Rdr_VU0SendDma(void *pData)
{
    *D0_QWC = 0;
    *D0_TADR = ((u32) pData & 0x0FFFFFFF) | 0x80000000;
    *D_STAT = 0x1;
    FlushCache(WRITEBACK_DCACHE);
    *D0_CHCR = 0x145;
    SYNC();

    do {
    } while (*D0_CHCR & DMA_CHCR_BUSY);
}
