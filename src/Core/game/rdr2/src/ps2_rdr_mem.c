// ps2_rdr_mem.c -- memory for what is drawn: two halves, one for the frame that is being written and one for the frame that is being drawn

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

#define RDR_MEM_SIZE 0x200000    // our name: for one frame

u8 *pRdrMemBuffer;
u8 *pNextFreeSpace;
u8 *pSpaceLimit;

/*
================
Rdr_MemInit

Gets the memory. Rdr_MemAlloc of ps2_rdr_mem.h gives it out
================
*/
s32 Rdr_MemInit(void)
{
    pRdrMemBuffer = Mem_Malloc(2 * RDR_MEM_SIZE, "Rdr Mem");

    pNextFreeSpace = pRdrMemBuffer;
    pSpaceLimit = pRdrMemBuffer + RDR_MEM_SIZE;

    return TRUE;
}

/*
================
Rdr_MemTerm
================
*/
void Rdr_MemTerm(void)
{
    // BUG: gives NULL back instead of the memory
    pRdrMemBuffer = NULL;
    pSpaceLimit = NULL;
    Mem_Free(pRdrMemBuffer);
}

/*
================
Rdr_MemSwapBuffers

Goes on with the half that isn't being drawn, from its start
================
*/
void Rdr_MemSwapBuffers(void)
{
    pNextFreeSpace = pRdrMemBuffer + (gRdr.frameNumber & 1) * RDR_MEM_SIZE;
    pSpaceLimit = pNextFreeSpace + RDR_MEM_SIZE;
}
