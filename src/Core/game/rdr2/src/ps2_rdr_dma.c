// ps2_rdr_dma.c -- the chains of DMA tags that send a frame's data to the graphics interface and to the two vector units

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/rdr2/inc/ps2_rdr_dma.h"

int streamSize[3] = { 819, 16384, 8192 };
u64 *gpSprDmaBuffer;
u64 *gpSprDmaBufferStart;
sRdrDmaStream gRdrStream[3];

/*
================
Rdr_DmaInit

Gets the memory for the tags of the three channels. Each has two lists: one is written while the other is sent
================
*/
void Rdr_DmaInit(void)
{
    int i;

    for (i = 0; i < RDR_DMA_DMA_NUM_CHANNELS; i++) {
        gRdrStream[i].maxDmaTag = streamSize[i];
        gRdrStream[i].currDmaTag = 0;
        gRdrStream[i].pDmaTag = Mem_Malloc(streamSize[i] * 2 * sizeof(sDmaTag), "sDmaTag");
        gRdrStream[i].pCurrBuff = gRdrStream[i].pDmaTag;
    }
}

/*
================
Rdr_DmaSendData

Starts the transfer of a channel's list, which has to end with the tag of Rdr_AddDmaEnd, and begins the list anew
================
*/
void Rdr_DmaSendData(eRdrDmaChannel channel)
{
    FlushCache(WRITEBACK_DCACHE);

    switch (channel) {
    case RDR_DMA_VIF0:
        *D0_QWC = 0;
        *D0_TADR = (u32) gRdrStream[RDR_DMA_VIF0].pCurrBuff & 0x0FFFFFFF;
        *D_STAT = 0x1;
        FlushCache(WRITEBACK_DCACHE);
        *D0_CHCR = 0x145;    // start, from memory, as a chain, the upper half of each tag as well
        break;

    case RDR_DMA_VIF1:
        *D1_QWC = 0;
        *D1_TADR = (u32) gRdrStream[RDR_DMA_VIF1].pCurrBuff & 0x0FFFFFFF;
        *D_STAT = 0x2;
        FlushCache(WRITEBACK_DCACHE);
        *D1_CHCR = 0x145;
        break;

    case RDR_DMA_GIF:
        *GIF_MODE = 0x4;     // pictures may be interrupted by the other ways to the graphics chip
        *D2_QWC = 0;
        *D2_TADR = (u32) gRdrStream[channel].pCurrBuff & 0x0FFFFFFF;
        *D_STAT = 0x2;       // BUG: channel 1's bit, this one is channel 2
        FlushCache(WRITEBACK_DCACHE);
        *D2_CHCR = 0x105;    // start, from memory, as a chain
        break;
    }

    gRdrStream[channel].currDmaTag = 0;
}

/*
================
Rdr_DmaSwapBuffers

At the end of a frame: waits for the graphics chip, sends what was gathered, and takes the other half of each list for the next frame
================
*/
void Rdr_DmaSwapBuffers(void)
{
    int i;

    sceGsSyncPath(0, 0);

    for (i = 0; i < RDR_DMA_DMA_NUM_CHANNELS; i++) {
        if (gRdrStream[i].currDmaTag) {
            Rdr_AddDmaEnd(i);
            Rdr_DmaSendData(i);
        }

        gRdrStream[i].pCurrBuff = &gRdrStream[i].pDmaTag[gRdrStream[i].maxDmaTag * (gRdr.frameNumber & 1)];
        gRdrStream[i].numQW = 0;
    }
}

/*
================
Rdr_AddDmaCall

Adds a packet that has tags of its own and goes back with a return. base and offset say where in its memory the vector unit has its two buffers
================
*/
void Rdr_AddDmaCall(eRdrDmaChannel channel, void *pPacket, u32 base, u32 offset)
{
    sRdrDmaStream *pStream = &gRdrStream[channel];
    sDmaTag *pDmaTag = &pStream->pCurrBuff[pStream->currDmaTag];

    pStream->currDmaTag++;

    pStream->numQW++;
    pStream->numQW += ((sDmaTag *) pPacket)->qwc;

    pDmaTag->id = DMA_TAG_CALL << 4;
    pDmaTag->mark = 0;
    pDmaTag->pNext = pPacket;
    pDmaTag->qwc = 0;
    pDmaTag->vif[0] = SCE_VIF1_SET_BASE(base, 0);
    pDmaTag->vif[1] = SCE_VIF1_SET_OFFSET(offset, 0);
}

/*
================
Rdr_AddDmaRef

Adds qwc units of 16 bytes at pData, which hold their own commands for the vector interface
================
*/
void Rdr_AddDmaRef(eRdrDmaChannel channel, void *pData, u32 qwc)
{
    sRdrDmaStream *pStream = &gRdrStream[channel];
    sDmaTag *pDmaTag = &pStream->pCurrBuff[pStream->currDmaTag];

    pStream->currDmaTag++;

    pStream->numQW += 1 + qwc;

    pDmaTag->id = DMA_TAG_REF << 4;
    pDmaTag->mark = 0;
    pDmaTag->pNext = pData;
    pDmaTag->qwc = qwc;
    pDmaTag->vif[0] = 0;
    pDmaTag->vif[1] = 0;
}

/*
================
Rdr_AddDmaRefUnpack

Adds data that are unpacked to vuaddr in the vector unit's memory. format says how a vector of them is packed, recvQwc how many there are
================
*/
void Rdr_AddDmaRefUnpack(eRdrDmaChannel channel, void *pData, u32 qwc, u32 vuaddr, u32 format, u32 recvQwc)
{
    sRdrDmaStream *pStream = &gRdrStream[channel];
    sDmaTag *pDmaTag = &pStream->pCurrBuff[pStream->currDmaTag];

    pStream->currDmaTag++;

    pStream->numQW += 1 + qwc;

    pDmaTag->id = DMA_TAG_REF << 4;
    pDmaTag->mark = 0;
    pDmaTag->pNext = pData;
    pDmaTag->qwc = qwc;
    pDmaTag->vif[0] = SCE_VIF1_SET_STCYCL(4, 4, 0);
    pDmaTag->vif[1] = SCE_VIF1_SET_UNPACK(vuaddr, recvQwc, format, 0);
}

/*
================
Rdr_AddDmaRefUnpackSkip1

The same as Rdr_AddDmaRefUnpack, but one place is left free behind each vector, for a second list
================
*/
void Rdr_AddDmaRefUnpackSkip1(eRdrDmaChannel channel, void *pData, u32 qwc, u32 vuaddr, u32 format, u32 recvQwc)
{
    sRdrDmaStream *pStream = &gRdrStream[channel];
    sDmaTag *pDmaTag = &pStream->pCurrBuff[pStream->currDmaTag];

    pStream->currDmaTag++;

    pStream->numQW += 1 + qwc;

    pDmaTag->id = DMA_TAG_REF << 4;
    pDmaTag->mark = 0;
    pDmaTag->pNext = pData;
    pDmaTag->qwc = qwc;
    pDmaTag->vif[0] = SCE_VIF1_SET_STCYCL(1, 2, 0);
    pDmaTag->vif[1] = SCE_VIF1_SET_UNPACK(vuaddr, recvQwc, format, 0);
}

/*
================
Rdr_AddDmaRefUnpackSkip2

The same as Rdr_AddDmaRefUnpack, but two places are left free behind each vector
================
*/
void Rdr_AddDmaRefUnpackSkip2(eRdrDmaChannel channel, void *pData, u32 qwc, u32 vuaddr, u32 format, u32 recvQwc)
{
    sRdrDmaStream *pStream = &gRdrStream[channel];
    sDmaTag *pDmaTag = &pStream->pCurrBuff[pStream->currDmaTag];

    pStream->currDmaTag++;

    pStream->numQW += 1 + qwc;

    pDmaTag->id = DMA_TAG_REF << 4;
    pDmaTag->mark = 0;
    pDmaTag->pNext = pData;
    pDmaTag->qwc = qwc;
    pDmaTag->vif[0] = SCE_VIF1_SET_STCYCL(1, 3, 0);
    pDmaTag->vif[1] = SCE_VIF1_SET_UNPACK(vuaddr, recvQwc, format, 0);
}

/*
================
Rdr_AddDmaRefDirect

Adds data that go straight to the graphics chip
================
*/
void Rdr_AddDmaRefDirect(eRdrDmaChannel channel, void *pData, u32 qwc)
{
    sRdrDmaStream *pStream = &gRdrStream[channel];
    sDmaTag *pDmaTag = &pStream->pCurrBuff[pStream->currDmaTag];

    pStream->currDmaTag++;

    pStream->numQW += 1 + qwc;

    pDmaTag->id = DMA_TAG_REF << 4;
    pDmaTag->mark = 0;
    pDmaTag->pNext = pData;
    pDmaTag->qwc = qwc;
    pDmaTag->vif[0] = 0;
    pDmaTag->vif[1] = SCE_VIF1_SET_DIRECT(qwc, 0);
}

/*
================
Rdr_AddDmaFlushRefDirect

The same as Rdr_AddDmaRefDirect, but waits first until the vector unit has ended and what it draws has been sent
================
*/
void Rdr_AddDmaFlushRefDirect(eRdrDmaChannel channel, void *pData, u32 qwc)
{
    sRdrDmaStream *pStream = &gRdrStream[channel];
    sDmaTag *pDmaTag = &pStream->pCurrBuff[pStream->currDmaTag];

    pStream->currDmaTag++;

    pStream->numQW += 1 + qwc;

    pDmaTag->id = DMA_TAG_REF << 4;
    pDmaTag->mark = 0;
    pDmaTag->pNext = pData;
    pDmaTag->qwc = qwc;
    pDmaTag->vif[0] = SCE_VIF1_SET_FLUSH(0);
    pDmaTag->vif[1] = SCE_VIF1_SET_DIRECT(qwc, 0);
}

/*
================
Rdr_AddDmaFlushERefDirect

The same as Rdr_AddDmaRefDirect, but waits first until the vector unit's program has ended
================
*/
void Rdr_AddDmaFlushERefDirect(eRdrDmaChannel channel, void *pData, u32 qwc)
{
    sRdrDmaStream *pStream = &gRdrStream[channel];
    sDmaTag *pDmaTag = &pStream->pCurrBuff[pStream->currDmaTag];

    pStream->currDmaTag++;

    pStream->numQW += 1 + qwc;

    pDmaTag->id = DMA_TAG_REF << 4;
    pDmaTag->mark = 0;
    pDmaTag->pNext = pData;
    pDmaTag->qwc = qwc;
    pDmaTag->vif[0] = SCE_VIF1_SET_FLUSHE(0);
    pDmaTag->vif[1] = SCE_VIF1_SET_DIRECT(qwc, 0);
}

/*
================
Rdr_AddDmaFlush

Waits until the vector unit's program has ended and what it draws has been sent
================
*/
void Rdr_AddDmaFlush(eRdrDmaChannel channel)
{
    sRdrDmaStream *pStream = &gRdrStream[channel];
    sDmaTag *pDmaTag = &pStream->pCurrBuff[pStream->currDmaTag];

    pStream->currDmaTag++;

    pStream->numQW++;

    pDmaTag->id = DMA_TAG_CNT << 4;
    pDmaTag->mark = 0;
    pDmaTag->pNext = NULL;
    pDmaTag->qwc = 0;
    pDmaTag->vif[0] = 0;
    pDmaTag->vif[1] = SCE_VIF1_SET_FLUSH(0);
}

/*
================
Rdr_AddDmaFlushA

Waits also for the pictures that go to the graphics chip by the third way
================
*/
void Rdr_AddDmaFlushA(eRdrDmaChannel channel)
{
    sRdrDmaStream *pStream = &gRdrStream[channel];
    sDmaTag *pDmaTag = &pStream->pCurrBuff[pStream->currDmaTag];

    pStream->currDmaTag++;

    pStream->numQW++;

    pDmaTag->id = DMA_TAG_REF << 4;
    pDmaTag->mark = 0;
    pDmaTag->pNext = NULL;
    pDmaTag->qwc = 0;
    pDmaTag->vif[0] = 0;
    pDmaTag->vif[1] = SCE_VIF1_SET_FLUSHA(0);
}

/*
================
Rdr_AddDmaMscal

Starts the vector unit's program at pProg, an address in its own memory in bytes, and waits for its end
================
*/
void Rdr_AddDmaMscal(eRdrDmaChannel channel, void *pProg)
{
    sRdrDmaStream *pStream = &gRdrStream[channel];
    sDmaTag *pDmaTag = &pStream->pCurrBuff[pStream->currDmaTag];

    pStream->currDmaTag++;

    pStream->numQW++;

    pDmaTag->id = DMA_TAG_CNT << 4;
    pDmaTag->mark = 0;
    pDmaTag->pNext = NULL;
    pDmaTag->qwc = 0;
    pDmaTag->vif[0] = SCE_VIF1_SET_MSCAL((u32) pProg >> 3, 0);
    pDmaTag->vif[1] = SCE_VIF1_SET_FLUSH(0);
}

/*
================
Rdr_AddDmaMscnt

Goes on with the vector unit's program where it ended, and waits for its end
================
*/
void Rdr_AddDmaMscnt(eRdrDmaChannel channel)
{
    sRdrDmaStream *pStream = &gRdrStream[channel];
    sDmaTag *pDmaTag = &pStream->pCurrBuff[pStream->currDmaTag];

    pStream->currDmaTag++;

    pStream->numQW++;

    pDmaTag->id = DMA_TAG_CNT << 4;
    pDmaTag->mark = 0;
    pDmaTag->pNext = NULL;
    pDmaTag->qwc = 0;
    pDmaTag->vif[0] = SCE_VIF1_SET_MSCNT(0);
    pDmaTag->vif[1] = SCE_VIF1_SET_FLUSH(0);
}

/*
================
Rdr_AddDmaItopMscal

Starts the vector unit's program at progAddr. It can read the number itop
================
*/
void Rdr_AddDmaItopMscal(eRdrDmaChannel channel, u32 itop, u32 progAddr)
{
    sRdrDmaStream *pStream = &gRdrStream[channel];
    sDmaTag *pDmaTag = &pStream->pCurrBuff[pStream->currDmaTag];

    pStream->currDmaTag++;

    pStream->numQW++;

    pDmaTag->id = DMA_TAG_CNT << 4;
    pDmaTag->mark = 0;
    pDmaTag->pNext = NULL;
    pDmaTag->qwc = 0;
    pDmaTag->vif[0] = SCE_VIF1_SET_ITOP(itop, 0);
    pDmaTag->vif[1] = SCE_VIF1_SET_MSCAL(progAddr >> 3, 0);
}

/*
================
Rdr_AddDmaItopMscnt

Goes on with the vector unit's program where it ended. It can read the number itop
================
*/
void Rdr_AddDmaItopMscnt(eRdrDmaChannel channel, u32 itop)
{
    sRdrDmaStream *pStream = &gRdrStream[channel];
    sDmaTag *pDmaTag = &pStream->pCurrBuff[pStream->currDmaTag];

    pStream->currDmaTag++;

    pStream->numQW++;

    pDmaTag->id = DMA_TAG_CNT << 4;
    pDmaTag->mark = 0;
    pDmaTag->pNext = NULL;
    pDmaTag->qwc = 0;
    pDmaTag->vif[0] = SCE_VIF1_SET_ITOP(itop, 0);
    pDmaTag->vif[1] = SCE_VIF1_SET_MSCNT(0);
}

/*
================
Rdr_AddDmaMark

Writes a number into the vector interface's register for marks, which shows how far the list has come
================
*/
void Rdr_AddDmaMark(eRdrDmaChannel channel, s16 mark)
{
    sRdrDmaStream *pStream = &gRdrStream[channel];
    sDmaTag *pDmaTag = &pStream->pCurrBuff[pStream->currDmaTag];

    pStream->currDmaTag++;

    pStream->numQW++;

    pDmaTag->id = DMA_TAG_CNT << 4;
    pDmaTag->mark = 0;
    pDmaTag->pNext = NULL;
    pDmaTag->qwc = 0;
    pDmaTag->vif[0] = 0;
    pDmaTag->vif[1] = SCE_VIF1_SET_MARK(mark, 0);
}

/*
================
Rdr_AddDmaBaseOff

Sets where in its memory the vector unit has its two buffers
================
*/
void Rdr_AddDmaBaseOff(eRdrDmaChannel channel, u32 base, u32 offset)
{
    sRdrDmaStream *pStream = &gRdrStream[channel];
    sDmaTag *pDmaTag = &pStream->pCurrBuff[pStream->currDmaTag];

    pStream->currDmaTag++;

    pStream->numQW++;

    pDmaTag->id = DMA_TAG_CNT << 4;
    pDmaTag->mark = 0;
    pDmaTag->pNext = NULL;
    pDmaTag->qwc = 0;
    pDmaTag->vif[0] = SCE_VIF1_SET_BASE(base, 0);
    pDmaTag->vif[1] = SCE_VIF1_SET_OFFSET(offset, 0);
}

/*
================
Rdr_AddDmaVifInt

Interrupts the processor when the list has come this far: Rdr_Vif1IntHandler measures the time of a frame with it
================
*/
void Rdr_AddDmaVifInt(eRdrDmaChannel channel)
{
    sRdrDmaStream *pStream = &gRdrStream[channel];
    sDmaTag *pDmaTag = &pStream->pCurrBuff[pStream->currDmaTag];

    pStream->currDmaTag++;

    pStream->numQW++;

    pDmaTag->id = DMA_TAG_REF << 4;
    pDmaTag->mark = 0;
    pDmaTag->pNext = NULL;
    pDmaTag->qwc = 0;
    pDmaTag->vif[0] = 0;
    pDmaTag->vif[1] = SCE_VIF1_SET_NOP(1);
}

/*
================
Rdr_AddDmaEnd

Ends the list. All but the graphics interface wait until everything has been drawn
================
*/
void Rdr_AddDmaEnd(eRdrDmaChannel channel)
{
    sRdrDmaStream *pStream = &gRdrStream[channel];
    sDmaTag *pDmaTag = &pStream->pCurrBuff[pStream->currDmaTag];

    pStream->currDmaTag++;

    pStream->numQW++;

    pDmaTag->id = DMA_TAG_END << 4;
    pDmaTag->mark = 0;
    pDmaTag->pNext = NULL;
    pDmaTag->qwc = 0;
    if (channel == RDR_DMA_GIF) {
        pDmaTag->vif[0] = 0;
    } else {
        pDmaTag->vif[0] = SCE_VIF1_SET_FLUSH(0);
    }
    pDmaTag->vif[1] = 0;
}
