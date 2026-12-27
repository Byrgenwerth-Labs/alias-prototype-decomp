// ps2_rdr_alpha.c -- transparent shapes: they wait until everything else is drawn, and are then drawn from back to front

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"

#define ALPHA_MAX_ENTRIES 2000    // our name

sRdrAlphaBufMgr *gpRdrAlphaBufMgr;

/*
================
Rdr_AlphaInit

Gets the memory for the list of transparent shapes
================
*/
void Rdr_AlphaInit(void)
{
    gpRdrAlphaBufMgr = Mem_Malloc(sizeof(sRdrAlphaBufMgr), "Rdr Alpha Buffer Mgr");
    gpRdrAlphaBufMgr->pAlphaBuf = Mem_Malloc(ALPHA_MAX_ENTRIES * sizeof(sRdrAlphaBufEntry), "   Alpha entry buffer");

    gpRdrAlphaBufMgr->pRoot = NULL;
    gpRdrAlphaBufMgr->numAlphaBufEntry = 0;
    Rdr_AlphaSetSortBucket(0);
}

/*
================
Rdr_AlphaFrameInit

Empties the list at the start of a frame
================
*/
void Rdr_AlphaFrameInit(void)
{
    gpRdrAlphaBufMgr->pRoot = NULL;
    gpRdrAlphaBufMgr->numAlphaBufEntry = 0;
    Rdr_AlphaSetSortBucket(0);
}

/*
================
Rdr_AlphaTerm

Does nothing: the memory of the list isn't given back
================
*/
void Rdr_AlphaTerm(void)
{
}

/*
================
Rdr_AlphaSetSortBucket

Sets the group of the shapes that are added from now on. A group with a higher number is drawn before the lower ones, however far away its shapes are
================
*/
void Rdr_AlphaSetSortBucket(u32 bucket)
{
    gpRdrAlphaBufMgr->currentBucket = bucket;
}

/*
================
Rdr_AlphaAdd

Adds primitives of one kind to the list. Their distance comes from the matrix in pVUPL. When the list is full they aren't drawn
================
*/
inline void Rdr_AlphaAdd(u32 flags, u32 basicPrimType, u32 numPrims, sRdrPrim *pPrims, sRdrVtxArrayInfoPS2 *pVtxInfo, sVUPL *pVUPL)
{
    sRdrAlphaBufEntry *pAlpha;

    if (gpRdrAlphaBufMgr->numAlphaBufEntry == ALPHA_MAX_ENTRIES) {
        return;
    }

    pAlpha = &gpRdrAlphaBufMgr->pAlphaBuf[gpRdrAlphaBufMgr->numAlphaBufEntry++];

    pAlpha->pL = NULL;
    pAlpha->pG = NULL;
    pAlpha->pC = NULL;
    pAlpha->z = pVUPL->mat[3].w * pVUPL->dval.z;
    pAlpha->sortBucket = gpRdrAlphaBufMgr->currentBucket;

    pAlpha->defData.flags = flags;
    pAlpha->defData.numPrims = numPrims;
    pAlpha->defData.basicPrimType = basicPrimType;
    pAlpha->defData.pPrims = pPrims;
    pAlpha->defData.pVUPL = pVUPL;
    pAlpha->defData.pVtxArrayInfo = pVtxInfo;
}

/*
================
Rdr_AlphaAddShape

Adds a shape's primitives of one kind to the list
================
*/
void Rdr_AlphaAddShape(sRdrShape *pShape, sVUPL *pVUPL, u32 basicPrimType, u32 numPrims, sRdrPrim *pPrims)
{
    Rdr_AlphaAdd(pShape->flags, basicPrimType, numPrims, pPrims, &pShape->vtxArrayInfo, pVUPL);
}

/*
================
Rdr_AlphaAddSkin

Does nothing: skins are never transparent
================
*/
void Rdr_AlphaAddSkin(sRdrSkin *pSkin, u32 basicPrimType, u32 numPrims, sRdrPrim *pPrims, u32 numBones, sVec3 *pWorldPos)
{
}

/*
================
Rdr_AlphaSortBuffer

Makes a tree of the list, with its first entry as the root
================
*/
void Rdr_AlphaSortBuffer(void)
{
    u32 lp;
    sRdrAlphaBufEntry *pAlpha;

    pAlpha = &gpRdrAlphaBufMgr->pAlphaBuf[1];
    gpRdrAlphaBufMgr->pRoot = &gpRdrAlphaBufMgr->pAlphaBuf[0];

    for (lp = 1; lp < gpRdrAlphaBufMgr->numAlphaBufEntry; lp++, pAlpha++) {
        Rdr_AlphaSort(gpRdrAlphaBufMgr->pRoot, pAlpha);
    }
}

/*
================
Rdr_AlphaSort

Puts an entry into the tree below pRoot: what is farther away, or of a higher group, goes to pG, the rest to pL
================
*/
void Rdr_AlphaSort(sRdrAlphaBufEntry *pRoot, sRdrAlphaBufEntry *pAlpha)
{
    if (pAlpha->sortBucket == pRoot->sortBucket) {
        if (pAlpha->z < pRoot->z) {
            if (pRoot->pL) {
                Rdr_AlphaSort(pRoot->pL, pAlpha);
            } else {
                pRoot->pL = pAlpha;
            }
        } else {
            if (pRoot->pG) {
                Rdr_AlphaSort(pRoot->pG, pAlpha);
            } else {
                pRoot->pG = pAlpha;
            }
        }
    } else if (pAlpha->sortBucket < pRoot->sortBucket) {
        if (pRoot->pL) {
            Rdr_AlphaSort(pRoot->pL, pAlpha);
        } else {
            pRoot->pL = pAlpha;
        }
    } else {
        if (pRoot->pG) {
            Rdr_AlphaSort(pRoot->pG, pAlpha);
        } else {
            pRoot->pG = pAlpha;
        }
    }
}

/*
================
Rdr_AlphaRenderTree

Draws the tree below pAlpha, the farthest shape first
================
*/
void Rdr_AlphaRenderTree(sRdrAlphaBufEntry *pAlpha)
{
    if (pAlpha->pG) {
        Rdr_AlphaRenderTree(pAlpha->pG);
    }

    Rdr_RenderDeferred(&pAlpha->defData);

    if (pAlpha->pL) {
        Rdr_AlphaRenderTree(pAlpha->pL);
    }
}

/*
================
Rdr_AlphaFlush

Draws all transparent shapes of this frame, and empties the list
================
*/
void Rdr_AlphaFlush(void)
{
    if (gpRdrAlphaBufMgr->numAlphaBufEntry) {
        Rdr_AlphaSortBuffer();
        Rdr_AlphaRenderTree(gpRdrAlphaBufMgr->pRoot);
        gpRdrAlphaBufMgr->numAlphaBufEntry = 0;
    }
}
