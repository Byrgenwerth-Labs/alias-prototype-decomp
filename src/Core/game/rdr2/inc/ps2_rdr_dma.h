// ps2_rdr_dma.h -- writes packets of registers for the graphics chip

#ifndef PS2_RDR_DMA_H
#define PS2_RDR_DMA_H

#include "Core/game/rdr2/inc/ps2_rdr_mem.h"

// Rdr_AddDmaRefUnpack: how a vector of the data is packed, and what is added to its place in the vector unit's memory
#define UNPACK_V4_32 0xC                                   // our name: four numbers of 32 bits
#define UNPACK_V4_8 0xE                                    // our name: four bytes, which become numbers of 32 bits
#define UNPACK_TO_BUFFER 0x8000                            // our name: the place counts from the start of the buffer that is being filled

/*
================
Rdr_BeginRegs

Starts a list of registers in this frame's memory. Its first two words are left for Rdr_EndRegs
================
*/
static inline void Rdr_BeginRegs(void) // our name
{
    gpSprDmaBufferStart = (u64 *) pNextFreeSpace;
    gpSprDmaBuffer = gpSprDmaBufferStart + 2;
}

/*
================
Rdr_AddReg

A value and the number of the register that it is for. Any other pair of 64-bit words goes the same way
================
*/
static inline void Rdr_AddReg(u64 a, u64 b) // our name
{
    *gpSprDmaBuffer++ = a;
    *gpSprDmaBuffer++ = b;
}

/*
================
Rdr_EndRegs

Writes the tag in front of the list, and takes the memory of both, which is what it returns. *pQwc gets their size in units of 16 bytes
================
*/
static inline void *Rdr_EndRegs(u32 *pQwc) // our name
{
    u32 qwc = (u32) ((u8 *) gpSprDmaBuffer - (u8 *) gpSprDmaBufferStart) >> 4;

    gpSprDmaBufferStart[0] = SCE_GIF_SET_TAG(qwc - 1, 1, 0, 0, 0, 1);
    gpSprDmaBufferStart[1] = SCE_GIF_PACKED_AD;

    *pQwc = qwc;

    return Rdr_MemAlloc(qwc * 16);
}

/*
================
Rdr_BeginRegsCount

Starts a list of so many registers that something else will follow
================
*/
static inline void Rdr_BeginRegsCount(u32 count) // our name
{
    gpSprDmaBuffer = gpSprDmaBufferStart = (u64 *) pNextFreeSpace;
    *gpSprDmaBuffer++ = SCE_GIF_SET_TAG(count, 0, 0, 0, 0, 1);
    *gpSprDmaBuffer++ = SCE_GIF_PACKED_AD;
}

/*
================
Rdr_EndRegsCount

Ends such a list: takes its memory, which is what it returns. *pQwc gets its size in units of 16 bytes
================
*/
static inline void *Rdr_EndRegsCount(u32 *pQwc) // our name
{
    u32 qwc = (u32) ((u8 *) gpSprDmaBuffer - (u8 *) gpSprDmaBufferStart) >> 4;

    *pQwc = qwc;

    return Rdr_MemAlloc(qwc * 16);
}

#endif
