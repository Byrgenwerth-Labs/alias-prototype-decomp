// mem.c -- the game's own memory: heaps, each with a list of used and one of free blocks

#include "common.h"

#define MEM_MAX_LOG_ITEMS 1024

static void Mem_LogHeap(sMemHeap *pHeap);
static void Mem_GetFreeHeap(sMemHeap *pHeap, u32 *pFreeBytes, u32 *pLargestBlock);

sMem gMem;
static u32 logItemCount;
static sMemLogItem aLogItem[MEM_MAX_LOG_ITEMS];

/*
================
Mem_Init

Takes all the memory there is for one heap. The platform's part may change the size of the heap
================
*/
void Mem_Init(u32 defHeapSize, u32 memSize)
{
    sMem *pMem = &gMem;

    pMem->numHeaps = 0;
    pMem->currHeap = 0;

    PlatformMem_Init(&defHeapSize, memSize);

    Mem_NewHeap(defHeapSize);
}

/*
================
Mem_Term

Gives the memory of all heaps back
================
*/
void Mem_Term(void)
{
    sMem *pMem = &gMem;
    sMemHeap *pHeap; // our name
    u32 lp;

    for (lp = 0; lp < pMem->numHeaps; lp++) {
        pHeap = &pMem->aHeap[lp];

        free(pHeap->pFree);
        free(pHeap->pUsed);
        free(pHeap->pMem);
    }
}

/*
================
Mem_NewHeap

Makes a heap of one free block. Returns its number, or -1 if there isn't enough memory for it
================
*/
s32 Mem_NewHeap(u32 heapSize)
{
    sMem *pMem = &gMem;
    sMemHeap *pHeap;
    s32 heapIdx;
    u32 maxBlk;
    u32 newHeapSize;

    heapIdx = pMem->numHeaps;
    pHeap = &pMem->aHeap[heapIdx];

    newHeapSize = (heapSize + 31) / 32 * 32;

    PlatformMem_NewHeap(pHeap, &newHeapSize, &maxBlk);

    pHeap->heapSize = newHeapSize;
    pHeap->maxBlk = maxBlk;

    if (!pHeap->pFree || !pHeap->pUsed || !pHeap->pMem) {
        free(pHeap->pFree);
        free(pHeap->pUsed);
        free(pHeap->pMem);

        return -1;
    }

    pHeap->numUsedBlk = 0;
    pHeap->numFreeBlk = 1;

    pHeap->pFree->blkSize = heapSize;
    pHeap->pFree->pBlk = pHeap->pMem;

    pMem->numHeaps++;
    return heapIdx;
}

/*
================
Mem_UseHeap

Says which heap the functions below work with
================
*/
void Mem_UseHeap(s32 heapIdx)
{
    sMem *pMem = &gMem;

    pMem->currHeap = heapIdx;
}

/*
================
Mem_ResetHeap

Frees everything in the current heap at once
================
*/
void Mem_ResetHeap(void)
{
    sMem *pMem = &gMem;
    sMemHeap *pHeap;

    pHeap = &pMem->aHeap[pMem->currHeap];

    pHeap->numUsedBlk = 0;
    pHeap->numFreeBlk = 1;

    pHeap->pFree->blkSize = pHeap->heapSize;
    pHeap->pFree->pBlk = pHeap->pMem;
}

/*
================
DefragCompare

For qsort: free blocks in the order of their addresses
================
*/
static int DefragCompare(sMemFreeBlk *p1, sMemFreeBlk *p2)
{
    return (u32) p1->pBlk - (u32) p2->pBlk;
}

/*
================
Mem_DefragHeap

Joins free blocks of the current heap that lie next to each other
================
*/
void Mem_DefragHeap(void)
{
    sMem *pMem = &gMem;
    sMemHeap *pHeap;
    u32 lp;
    sMemFreeBlk *pThisBlk;
    sMemFreeBlk *pNextBlk;

    pHeap = &pMem->aHeap[pMem->currHeap];

    if (pHeap->numFreeBlk < 2) {
        return;
    }

    qsort(pHeap->pFree, pHeap->numFreeBlk, sizeof(sMemFreeBlk), DefragCompare);

    for (lp = 0; lp < pHeap->numFreeBlk - 1; lp++) {
again:
        pThisBlk = &pHeap->pFree[lp];
        pNextBlk = &pHeap->pFree[lp + 1];

        if ((u32) pThisBlk->pBlk + pThisBlk->blkSize == (u32) pNextBlk->pBlk) {
            pThisBlk->blkSize += pNextBlk->blkSize;

            if (lp + 1 != pHeap->numFreeBlk - 1) {
                memcpy(pNextBlk, pNextBlk + 1, (pHeap->numFreeBlk - 1 - (lp + 1)) * sizeof(sMemFreeBlk));
            }

            pHeap->numFreeBlk--;

            if (lp < pHeap->numFreeBlk - 1) {
                goto again;
            }
        }
    }
}

/*
================
Mem_Malloc

Takes memory from the first free block of the current heap that is large enough. The size is rounded up to 32 bytes; the text is for Mem_Log.
Returns NULL if there is no such block or the heap has no room for another entry
================
*/
void *Mem_Malloc(u32 byteCount, char *typeStr)
{
    sMem *pMem = &gMem;
    sMemHeap *pHeap;
    u32 freeIdx;
    u32 usedIdx;
    void *pBlk;
    sMemUsedBlk *pUsed;
    sMemFreeBlk *pFree; // our name

    byteCount = (byteCount + 31) / 32 * 32;

    pHeap = &pMem->aHeap[pMem->currHeap];

    if (pHeap->numUsedBlk >= pHeap->maxBlk) {
        return NULL;
    }

    for (freeIdx = 0; freeIdx < pHeap->numFreeBlk; freeIdx++) {
        if (pHeap->pFree[freeIdx].blkSize >= byteCount) {
            goto found;
        }
    }

    return NULL;

found:
    pFree = &pHeap->pFree[freeIdx];
    usedIdx = pHeap->numUsedBlk;
    pUsed = &pHeap->pUsed[usedIdx];

    pBlk = pFree->pBlk;

    pUsed->blkSize = byteCount;
    pUsed->pBlk = pBlk;
    pUsed->typeStr = typeStr;

    if (pFree->blkSize > byteCount) {
        pFree->pBlk = (void *) ((u32) pFree->pBlk + byteCount);
        pFree->blkSize -= byteCount;
    } else {
        pHeap->numFreeBlk--;

        if (freeIdx != pHeap->numFreeBlk) {
            *pFree = pHeap->pFree[pHeap->numFreeBlk];
        }
    }

    pHeap->numUsedBlk++;

    return pBlk;
}

/*
================
Mem_Free

Puts a block of the current heap on the list of free ones. It isn't joined with its neighbours: Mem_DefragHeap does that
================
*/
void Mem_Free(void *pAddr)
{
    sMem *pMem = &gMem;
    sMemHeap *pHeap;
    u32 lp;

    pHeap = &pMem->aHeap[pMem->currHeap];

    for (lp = 0; lp < pHeap->numUsedBlk; lp++) {
        if (pHeap->pUsed[lp].pBlk == pAddr) {
            break;
        }
    }

    if (lp == pHeap->numUsedBlk) {
        return;
    }

    pHeap->pFree[pHeap->numFreeBlk].blkSize = pHeap->pUsed[lp].blkSize;
    pHeap->pFree[pHeap->numFreeBlk].pBlk = pAddr;
    pHeap->numFreeBlk++;

    pHeap->numUsedBlk--;

    if (lp != pHeap->numUsedBlk) {
        pHeap->pUsed[lp] = pHeap->pUsed[pHeap->numUsedBlk];
    }
}

/*
================
Mem_GetFree

How much is free in all heaps together, and the largest single block. Either pointer may be NULL
================
*/
void Mem_GetFree(u32 *pFreeBytes, u32 *pLargestBlock)
{
    sMem *pMem = &gMem;
    u32 lp;
    u32 free;
    u32 largestBlock = 0;
    u32 overallFree = 0;
    u32 overallLargestBlock = 0;

    for (lp = 0; lp < pMem->numHeaps; lp++) {
        Mem_GetFreeHeap(&pMem->aHeap[lp], &free, &largestBlock);
        overallFree += free;
        if (largestBlock > overallLargestBlock) {
            overallLargestBlock = largestBlock;
        }
    }

    if (pFreeBytes) {
        *pFreeBytes = overallFree;
    }
    if (pLargestBlock) {
        *pLargestBlock = overallLargestBlock;
    }
}

/*
================
Mem_Log

Prints what all heaps hold
================
*/
void Mem_Log(void)
{
    sMem *pMem = &gMem;
    u32 lp;

    printf("\n/*****************************************************************************\n");
    printf(" * Mem Log\n");
    printf(" * -------\n");
    printf(" * No. of heaps : %d\n", pMem->numHeaps);

    for (lp = 0; lp < pMem->numHeaps; lp++) {
        printf(" * Heap %2d\n", lp);
        printf(" * -------\n");

        Mem_LogHeap(&pMem->aHeap[lp]);
    }

    printf(" *****************************************************************************/\n");
}

/*
================
Mem_NewLogItem

Returns the number of the line of the log for this kind of memory. A kind that has none yet gets one
================
*/
static int Mem_NewLogItem(char *typeStr)
{
    u32 lp;

    for (lp = 0; lp < logItemCount; lp++) {
        if (strcmp(typeStr, aLogItem[lp].typeStr) == 0) {
            break;
        }
    }

    if (lp != logItemCount) {
        return lp;
    }

    aLogItem[lp].typeStr = typeStr;
    aLogItem[lp].numUsed = 0;
    aLogItem[lp].byteCount = 0;
    logItemCount++;

    return lp;
}

/*
================
Mem_LogHeap

Prints how full a heap is, and how much each kind of memory takes
================
*/
static void Mem_LogHeap(sMemHeap *pHeap)
{
    u32 freeBytes;
    u32 usedBytes;
    u32 lp;
    int item; // our name

    freeBytes = 0;
    for (lp = 0; lp < pHeap->numFreeBlk; lp++) {
        freeBytes += pHeap->pFree[lp].blkSize;
    }

    usedBytes = 0;
    logItemCount = 0;

    for (lp = 0; lp < pHeap->numUsedBlk; lp++) {
        usedBytes += pHeap->pUsed[lp].blkSize;

        item = Mem_NewLogItem(pHeap->pUsed[lp].typeStr);
        aLogItem[item].byteCount += pHeap->pUsed[lp].blkSize;
        aLogItem[item].numUsed++;
    }

    printf(" * Heapsize   %10d\n", pHeap->heapSize);
    printf(" * Used Bytes %10d in %d Blocks\n", usedBytes, pHeap->numUsedBlk);
    printf(" * Free Bytes %10d in %d Blocks\n", freeBytes, pHeap->numFreeBlk);
    printf(" *\n");
    printf(" * %-32s %10s %10s\n", "TYPE", "No. Used", "Bytes");
    printf(" * %-32s %10s %10s\n", "----", "--------", "-----");

    for (lp = 0; lp < logItemCount; lp++) {
        printf(" * %-32s %10d %10d\n", aLogItem[lp].typeStr, aLogItem[lp].numUsed, aLogItem[lp].byteCount);
    }

    printf(" *\n");
}

/*
================
Mem_GetFreeHeap

The same as Mem_GetFree for one heap
================
*/
static void Mem_GetFreeHeap(sMemHeap *pHeap, u32 *pFreeBytes, u32 *pLargestBlock)
{
    u32 freeBytes = 0;
    u32 largestBlock = 0;
    u32 lp;

    for (lp = 0; lp < pHeap->numFreeBlk; lp++) {
        freeBytes += pHeap->pFree[lp].blkSize;
        if (pHeap->pFree[lp].blkSize > largestBlock) {
            largestBlock = pHeap->pFree[lp].blkSize;
        }
    }

    *pFreeBytes = freeBytes;
    *pLargestBlock = largestBlock;
}
