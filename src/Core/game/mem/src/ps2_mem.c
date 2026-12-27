// ps2_mem.c -- where the memory for the heap comes from on the PlayStation 2

#include "common.h"

#define MEM_MAX_BLOCKS 2048

u32 gMemSizeTotal;
u32 gMemStart;
u32 gMemSize;
u32 gMemEnd;

/*
================
PlatformMem_Init

Remembers how many megabytes of memory the machine has. The size of the heap follows from it later
================
*/
void PlatformMem_Init(u32 *defHeapSize, u32 memSize)
{
    gMemSizeTotal = memSize;
}

/*
================
PlatformMem_NewHeap

Takes nearly all the memory behind the program for the heap and its two lists. The size that is asked for doesn't count
================
*/
void PlatformMem_NewHeap(sMemHeap *pHeap, u32 *pHeapSize, u32 *pMaxBlk)
{
    u32 maxBlk = MEM_MAX_BLOCKS;

    gMemStart = (u32) end;
    gMemStart += 64 * 1024;
    gMemEnd = gMemSizeTotal * 1024 * 1024;
    gMemSize = gMemEnd - gMemStart - 128 * 1024;
    gMemSize &= ~1023;

    gMemStart = (u32) malloc(gMemSize);
    if (!gMemStart) {
        printf("ERROR: Not enough memory - cannot allocate heap of %d bytes (%d K)\n", gMemSize, gMemSize / 1024);

        while (!(gMemStart = (u32) malloc(gMemSize))) {
            gMemSize -= 1024;
        }
        printf("FIXED: Changed memory heap size allocated to %d bytes (%d K)\n", gMemSize, gMemSize / 1024);
        printf("NB. Check C:\\usr\\local\\sce\\ee\\lib\\app.cmd for increased stack size\n");
    }

    gMemStart = (gMemStart + 31) / 32 * 32;
    pHeap->pFree = (sMemFreeBlk *) gMemStart;
    gMemStart += MEM_MAX_BLOCKS * sizeof(sMemFreeBlk);
    pHeap->pUsed = (sMemUsedBlk *) gMemStart;
    gMemStart += maxBlk * sizeof(sMemUsedBlk);

    pHeap->pMem = (void *) gMemStart;

    *pHeapSize = gMemSize;
    *pMaxBlk = maxBlk;
}
