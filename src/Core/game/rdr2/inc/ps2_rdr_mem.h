// ps2_rdr_mem.h -- takes memory for this frame's drawing

#ifndef PS2_RDR_MEM_H
#define PS2_RDR_MEM_H

/*
================
Rdr_MemAlloc

Memory for this frame. The size is rounded up to a multiple of 16
================
*/
static inline void *Rdr_MemAlloc(s32 size) // our name
{
    void *pData;

    size = (size + 15) & ~15;

    pData = pNextFreeSpace;
    pNextFreeSpace += size;

    return pData;
}

/*
================
Rdr_MemAllocAligned

The same for any size, and the address can be divided by 64: it is the start of a line of the cache
================
*/
static inline void *Rdr_MemAllocAligned(s32 size) // our name
{
    void *pData;

    pData = pNextFreeSpace = (u8 *) (((u32) pNextFreeSpace + 63) & ~63);
    size = (size + 15) & ~15;
    pNextFreeSpace += size;

    return pData;
}

/*
================
Rdr_MemShrink

Gives back what isn't needed of the memory that was taken last: only size bytes of pMem are kept
================
*/
static inline void Rdr_MemShrink(u8 *pMem, s32 size) // our name
{
    size = (size + 15) & ~15;
    pNextFreeSpace = pMem + size;
}

#endif
