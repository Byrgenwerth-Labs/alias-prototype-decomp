// ps2_rdr_skin.c -- draws skins: shapes whose vertices follow the bones of an animation

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/rdr2/inc/ps2_rdr_dma.h"
#include "Core/game/rdr2/inc/ps2_rdr_mem.h"
#include "Core/game/rdr2/inc/ps2_rdr_vu.h"

#define SPR_BONES 0x70003000    // our name: the bones' matrices on the scratchpad, behind the buffers of Rdr_VU0Process

sMat33 tempmat;

/*
================
Rdr_SkinInit

Does nothing
================
*/
void Rdr_SkinInit(void)
{
}

/*
================
Rdr_SkinStartFrame

Does nothing
================
*/
void Rdr_SkinStartFrame(void)
{
}

/*
================
Rdr_SkinConstruct

Has to be called once for a skin that was loaded
================
*/
void Rdr_SkinConstruct(sRdrSkin *pSkin, sTexFixList *pTexFixList)
{
    Rdr_ShapeConstruct(pSkin, pTexFixList);
}

/*
================
SetupSkinMatrices

Works out for each bone the matrix that brings a vertex from the skin as it was modelled to its place on the screen, and sends them all to vector unit
0. They stay on the scratchpad as well: Rdr_SkinProc reads both
================
*/
void SetupSkinMatrices(sAnimOutput *pOutput, sAnimSkel *pSkel)
{
    u32 lp;
    sMat33 *pMat;
    sMat33 mat1;
    sVec3 vec1, vec2, vec3;
    sVec3 *pBPosAnim;
    sVec3 *pBPosSkel;
    sMat44 *pM;
    float dx, dy, sz;

    if (pOutput->numNodes == 0) {
        return;
    }

    for (lp = 0; lp < pOutput->numNodes; lp++) {
        pMat = &pOutput->aMat[lp];
        pBPosAnim = &pOutput->aPos[lp];
        pBPosSkel = &pSkel->aNode[lp].pos;

        Mat33_MulTranspRight(&mat1, pMat, &gpCamera->mat);

        // the bone's place is meant for vertices that count from the bone, but they count from the skin's origin
        Vec3_MulMat(&vec3, pBPosSkel, pMat);
        Vec3_Sub(&vec2, pBPosAnim, &vec3);
        Vec3_SubEq(&vec2, &gpCamera->pos);
        Vec3_MulMatTransp(&vec1, &vec2, &gpCamera->mat);

        sz = 1.0f / gViewMatrix.Wz;
        dx = gpCamera->dValX * sz;
        dy = gpCamera->dValY * sz;

        pM = (sMat44 *) SPR_BONES;
        pM += lp;

        pM->Xx = mat1.Xx * dx; pM->Xy = mat1.Xy * dy; pM->Xz = mat1.Xz * sz; pM->Xw = mat1.Xz * sz;
        pM->Yx = mat1.Yx * dx; pM->Yy = mat1.Yy * dy; pM->Yz = mat1.Yz * sz; pM->Yw = mat1.Yz * sz;
        pM->Zx = mat1.Zx * dx; pM->Zy = mat1.Zy * dy; pM->Zz = mat1.Zz * sz; pM->Zw = mat1.Zz * sz;
        pM->Wx = vec1.x * dx; pM->Wy = vec1.y * dy; pM->Wz = vec1.z * sz; pM->Ww = vec1.z * sz;
    }

    // two tags in front of the matrices
    Rdr_VU0AddDmaRefUnpack((sDmaTag *) SPR_BONES - 2, (void *) SPR_BONES, pOutput->numNodes * 4, 0);
    Rdr_VU0AddDmaEnd((sDmaTag *) SPR_BONES - 1);
    Rdr_VU0SendDma((sDmaTag *) SPR_BONES - 2);
}

/*
================
Rdr_SkinProc

For Rdr_VU0Process: moves the qwc vertices at pSpr to their places on the screen, eight in each round. The lowest bytes of a vertex's x and y name its
two bones, as the place of their matrices in vector unit 0's memory
================
*/
void Rdr_SkinProc(int pSpr, u32 qwc)
{
    __asm__ __volatile__(
        ".set noreorder\n"
        "addiu        $11, $0, 0xFC0\n"      // the last matrix, counted in bytes from the first one
        "lui          $9, 0x7000\n"
        "ori          $9, $9, 0x3000\n"      // SPR_BONES
        "addiu        $8, %0, 0\n"

        // four vertices
        "lqc2         vf11, 0x00(%0)\n"
        "lqc2         vf12, 0x10(%0)\n"
        "lqc2         vf13, 0x20(%0)\n"
        "lqc2         vf14, 0x30(%0)\n"

        // the first one's first matrix comes from the scratchpad
        "lbu          $10, 0x00(%0)\n"
        "sll          $10, $10, 4\n"
        "add          $10, $10, $9\n"
        "lqc2         vf1, 0x00($10)\n"
        "lqc2         vf2, 0x10($10)\n"
        "lqc2         vf3, 0x20($10)\n"
        "lqc2         vf4, 0x30($10)\n"

        // guess: the program reads the other seven from vector unit 0's memory
        "lbu          $10, 0x04(%0)\n"
        "ctc2         $10, $vi4\n"
        "lbu          $10, 0x10(%0)\n"
        "ctc2         $10, $vi1\n"
        "lbu          $10, 0x14(%0)\n"
        "ctc2         $10, $vi5\n"
        "lbu          $10, 0x20(%0)\n"
        "ctc2         $10, $vi2\n"
        "lbu          $10, 0x24(%0)\n"
        "ctc2         $10, $vi6\n"
        "lbu          $10, 0x30(%0)\n"
        "ctc2         $10, $vi3\n"
        "lbu          $10, 0x34(%0)\n"
        "ctc2         $10, $vi7\n"
        "vcallms      0xAD0\n"               // Rdr_SkinEntry1

        "1:\n"
        // the next four come while it works, in the same way
        "lqc2         vf15, 0x40(%0)\n"
        "lqc2         vf16, 0x50(%0)\n"
        "lqc2         vf17, 0x60(%0)\n"
        "lqc2         vf18, 0x70(%0)\n"
        "lbu          $10, 0x40(%0)\n"
        "sll          $10, $10, 4\n"
        "ble          $10, $11, 2f\n"
        "add          $10, $10, $9\n"
        "sub          $10, $10, $11\n"
        "2:\n"
        "lqc2         vf28, 0x00($10)\n"
        "lqc2         vf29, 0x10($10)\n"
        "lqc2         vf30, 0x20($10)\n"
        "lqc2         vf31, 0x30($10)\n"
        "lbu          $10, 0x44(%0)\n"
        "ctc2         $10, $vi11\n"
        "lbu          $10, 0x50(%0)\n"
        "ctc2         $10, $vi8\n"
        "lbu          $10, 0x54(%0)\n"
        "ctc2         $10, $vi12\n"
        "lbu          $10, 0x60(%0)\n"
        "ctc2         $10, $vi9\n"
        "lbu          $10, 0x64(%0)\n"
        "ctc2         $10, $vi13\n"
        "lbu          $10, 0x70(%0)\n"
        "ctc2         $10, $vi10\n"
        "lbu          $10, 0x74(%0)\n"
        "ctc2         $10, $vi14\n"
        "addiu        %0, %0, 0x80\n"
        "vcallms      0xC30\n"               // Rdr_SkinEntry2 starts as soon as the first program has ended

        // the first four are done
        "sqc2         vf11, 0x00($8)\n"
        "sqc2         vf12, 0x10($8)\n"
        "sqc2         vf13, 0x20($8)\n"
        "sqc2         vf14, 0x30($8)\n"

        // and the first four of the next round
        "lqc2         vf11, 0x00(%0)\n"
        "lqc2         vf12, 0x10(%0)\n"
        "lqc2         vf13, 0x20(%0)\n"
        "lqc2         vf14, 0x30(%0)\n"
        "lbu          $10, 0x00(%0)\n"
        "sll          $10, $10, 4\n"
        "ble          $10, $11, 3f\n"
        "add          $10, $10, $9\n"
        "sub          $10, $10, $11\n"
        "3:\n"
        "lqc2         vf1, 0x00($10)\n"
        "lqc2         vf2, 0x10($10)\n"
        "lqc2         vf3, 0x20($10)\n"
        "lqc2         vf4, 0x30($10)\n"
        "lbu          $10, 0x04(%0)\n"
        "ctc2         $10, $vi4\n"
        "lbu          $10, 0x10(%0)\n"
        "ctc2         $10, $vi1\n"
        "lbu          $10, 0x14(%0)\n"
        "ctc2         $10, $vi5\n"
        "lbu          $10, 0x20(%0)\n"
        "ctc2         $10, $vi2\n"
        "lbu          $10, 0x24(%0)\n"
        "ctc2         $10, $vi6\n"
        "lbu          $10, 0x30(%0)\n"
        "ctc2         $10, $vi3\n"
        "lbu          $10, 0x34(%0)\n"
        "ctc2         $10, $vi7\n"
        "vcallms      0xAD0\n"
        "addi         %1, %1, -8\n"

        // the second four are done
        "sqc2         vf15, 0x40($8)\n"
        "sqc2         vf16, 0x50($8)\n"
        "sqc2         vf17, 0x60($8)\n"
        "sqc2         vf18, 0x70($8)\n"

        "bgtz         %1, 1b\n"
        "addiu        $8, $8, 0x80\n"
        ".set reorder\n"
        : "+r"(pSpr), "+r"(qwc) : : "$8", "$9", "$10", "$11", "memory");
}

sVec3 temppos = { 0.0f, 0.0f, 0.0f };

/*
================
Rdr_SkinApply

Moves the vertices of a skin with the bones of pOutput. What it returns is in this frame's memory
================
*/
sVec4 *Rdr_SkinApply(sVec4 *pVert, u32 numVert, sAnimOutput *pOutput, sAnimSkel *pSkel)
{
    sVec4 *pDst;    // our name

    Rdr_VU0UploadMpg(Rdr_VU0Mpg);
    SetupSkinMatrices(pOutput, pSkel);

    pDst = Rdr_MemAllocAligned(numVert * sizeof(sVec4));
    Rdr_VU0Process(pDst, pVert, numVert, 0, 256, Rdr_SkinProc);

    return pDst;
}

/*
================
Rdr_SkinRender

Draws a skin in the pose of pOutput. A skin with the flag 0x4000 isn't drawn
================
*/
void Rdr_SkinRender(sRdrSkin *pSkin, sAnimOutput *pOutput, sAnimSkel *pSkel)
{
    sVec3 vec;
    u32 plp;
    u32 bplp;
    sRdrCamera *pCamera;
    sRdrPrim *pPrim;
    sRdrVtxArrayInfoPS2 vtxArray;
    sVUPL *pVUPL;    // our name

    if (pSkin->flags & 0x4000) {
        return;
    }

    pCamera = gpCamera;

    // the vertices and colours are this frame's own, the rest is the skin's
    pVUPL = Rdr_MemAlloc(sizeof(sVUPL));
    vtxArray.pCount = pSkin->vtxArrayInfo.pCount;
    vtxArray.pPos = Rdr_SkinApply(pSkin->vtxArrayInfo.pPos, pSkin->numVert, pOutput, pSkel);
    vtxArray.pUV = pSkin->vtxArrayInfo.pUV;
    vtxArray.pRGB2 = (sVec4 *) Rdr_LightSkin(pSkin, pOutput, FALSE);
    vtxArray.pUV2 = NULL;

    // where the first bone sees the camera
    Vec3_Sub(&vec, &gpCamera->pos, &pOutput->aPos[0]);
    Vec3_MulMatTransp((sVec3 *) &pVUPL->camPos, &vec, &pOutput->aMat[0]);
    pVUPL->dval.x = pCamera->dValX;
    pVUPL->dval.y = pCamera->dValY;
    pVUPL->dval.z = gViewMatrix.Wz;

    for (bplp = 0, pPrim = pSkin->pPrim; bplp < pSkin->numBasicPrimTypes; bplp++) {
        for (plp = 0; plp < pSkin->numPrims[bplp]; plp++, pPrim++) {
            Rdr_TexUploadPath2(pPrim->pTexObj[0]);
        }
    }

    Rdr_AddDmaRefUnpack(RDR_DMA_VIF1, pVUPL, VUPL_QW, VUPL_CAMPOS, UNPACK_V4_32, VUPL_QW);
    gRdr.pVtxArrayInfo = &vtxArray;

    for (bplp = 0, pPrim = pSkin->pPrim; bplp < pSkin->numBasicPrimTypes; bplp++) {
        // every part is drawn as solid, whatever it asks for
        gBasicPrimState[RDR_BASICPRIMSHADER_OPAQUE]();

        for (plp = 0; plp < pSkin->numPrims[bplp]; plp++, pPrim++) {
            gaRdrPrimShaders[RDR_PRIMSHADER_SKIN](pPrim);
        }
    }

    Rdr_AddDmaFlush(RDR_DMA_VIF1);
}
