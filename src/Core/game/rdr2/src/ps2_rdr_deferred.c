// ps2_rdr_deferred.c -- draws what was put off

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/rdr2/inc/ps2_rdr_dma.h"
#include "Core/game/rdr2/inc/ps2_rdr_vu.h"

/*
================
Rdr_RenderDeferred

Draws the primitives of an entry of the list for transparent shapes (ps2_rdr_alpha.c), all of one kind
================
*/
void Rdr_RenderDeferred(sRdrDefData *pDefData)
{
    sRdrPrim *pPrim;
    u32 lp;

    Rdr_AddDmaRefUnpack(RDR_DMA_VIF1, pDefData->pVUPL, VUPL_QW, VUPL_CAMPOS, UNPACK_V4_32, VUPL_QW);
    gRdr.pVtxArrayInfo = pDefData->pVtxArrayInfo;

    pPrim = pDefData->pPrims;
    gBasicPrimState[pDefData->basicPrimType]();

    for (lp = 0; lp < pDefData->numPrims; lp++, pPrim++) {
        Rdr_TexUploadPath2(pPrim->pTexObj[0]);
        gaRdrPrimShaders[pPrim->primShader](pPrim);
    }

    Rdr_AddDmaFlush(RDR_DMA_VIF1);
}
