// ps2_rdr_dsv.c -- shadows: an object's outline, stretched away from the light, is drawn into a buffer, which then darkens the picture

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/maths/inc/maths.h"
#include "Core/game/rdr2/inc/ps2_rdr_dma.h"
#include "Core/game/rdr2/inc/ps2_rdr_mem.h"
#include "Core/game/rdr2/inc/ps2_rdr_vu.h"

f32 gDSVFloorStretch = 600.0f;
u32 dbugShadow;
sVUShadowConst gDSVVUConst;
sVec4 stretchData[4];

/*
================
Rdr_DSVInit

Sets the constants of the program that draws the volumes. A pixel of the buffer counts in its green: the front sides take one away, the back sides add
one, so that something is left where the picture lies inside a volume
================
*/
void Rdr_DSVInit(void)
{
    u64 treg;

    memset(&gDSVVUConst, 0, sizeof(sVUShadowConst));

    Vec4_Set(&gDSVVUConst.swScissor, 2000.0f, 2000.0f, 0.01f, 0.0f);
    Vec4_Set(&gDSVVUConst.screenVec, 2048.0f, 2048.0f, 1.0f / 134217728.0f, 2046.0f);

    // three registers for each corner of a triangle: UV, RGBAQ or UV again, XYZ2
    treg = 0x533533513;

    ((u64 *) &gDSVVUConst.gif1)[0] = SCE_GIF_SET_TAG(1, 1, 0, 0, 0, 9);
    ((u64 *) &gDSVVUConst.gif2)[0] = SCE_GIF_SET_TAG(1, 1, 0, 0, 0, 9);
    ((u64 *) &gDSVVUConst.gif1)[1] = treg;
    ((u64 *) &gDSVVUConst.gif2)[1] = treg;

    // with 5 bits for a colour the smallest step is 8
    if (gRdr_FsAA.shadPSM == SCE_GS_PSMCT24) {
        *(u32 *) &gDSVVUConst.colF.y = 255;
        *(u32 *) &gDSVVUConst.colB.y = 1;
    } else {
        *(u32 *) &gDSVVUConst.colF.y = 248;
        *(u32 *) &gDSVVUConst.colB.y = 8;
    }
}

/*
================
Rdr_DSVConstruct

Has to be called once for a shadow model that was loaded: its addresses count from its own start
================
*/
void Rdr_DSVConstruct(sRdrDSV *pDSV)
{
    if (pDSV->pVert) {
        pDSV->pVert = (sVec4 *) ((u32) pDSV->pVert + (u32) pDSV);
    }

    if (pDSV->pEdge) {
        pDSV->pEdge = (sRdrDSVEdge *) ((u32) pDSV->pEdge + (u32) pDSV);
    }
}

/*
================
Rdr_DSVScale

Does nothing
================
*/
void Rdr_DSVScale(sRdrDSV *pDSV, f32 scale)
{
}

/*
================
Rdr_DSVStartFrame

Has to be called before the first shadow of a frame: from now on is drawn into the buffer for shadows. With dbugShadow the volumes go into the picture
itself
================
*/
void Rdr_DSVStartFrame(void)
{
    void *pRegs;    // our name
    u32 qwc;        // our name

    if (!dbugShadow) {
        Rdr_AddDmaRefDirect(RDR_DMA_VIF1, &gRdr_FsAA.shadClrEnv, gRdr_FsAA.shadClrEnv.gifTag.NLOOP + 1);
    }

    if (gRdr.lastVUPaths != Rdr_VUShapeProg[0]) {
        Rdr_AddDmaCall(RDR_DMA_VIF1, Rdr_VUShapeProg, VU1_SHADOW_BASE, VU1_SHADOW_OFFSET);
    } else {
        Rdr_AddDmaBaseOff(RDR_DMA_VIF1, VU1_SHADOW_BASE, VU1_SHADOW_OFFSET);
    }

    gDSVVUConst.dval.x = gpCamera->dValX;
    gDSVVUConst.dval.y = gpCamera->dValY;
    gDSVVUConst.dval.z = gViewMatrix.Wz;

    Rdr_AddDmaRefUnpack(RDR_DMA_VIF1, &gDSVVUConst, VUSHADOWCONST_QW, 0, UNPACK_V4_32, VUSHADOWCONST_QW);

    Rdr_VU0UploadMpg(Rdr_VU0ShadowMpg);

    // the depths are tested but never changed, and the colours may run over
    Rdr_BeginRegs();
    Rdr_AddReg(SCE_GS_SET_TEST(1, 0, 0, 1, 0, 0, 1, 2), SCE_GS_TEST_1);
    Rdr_AddReg(SCE_GS_SET_ZBUF(gRdr_FsAA.zFBP, gRdr_FsAA.zPSM, 1), SCE_GS_ZBUF_1);
    Rdr_AddReg(0, SCE_GS_COLCLAMP);
    if (!dbugShadow) {
        Rdr_AddReg(SCE_GS_SET_ALPHA(1, 2, 2, 0, 0x80), SCE_GS_ALPHA_1);
        Rdr_AddReg(SCE_GS_SET_PRIM(3, 0, 0, 0, 1, 0, 0, 0, 0), SCE_GS_PRIM);
    } else {
        Rdr_AddReg(SCE_GS_SET_PRIM(3, 0, 0, 0, 0, 0, 0, 0, 0), SCE_GS_PRIM);
    }
    Rdr_AddReg(SCE_GS_SET_ZBUF(gRdr_FsAA.zFBP, gRdr_FsAA.zPSM, 0), SCE_GS_ZBUF_1);
    pRegs = Rdr_EndRegs(&qwc);

    Rdr_AddDmaFlushRefDirect(RDR_DMA_VIF1, pRegs, qwc);
}

/*
================
Rdr_DSVEndFrame

Has to be called behind the last shadow of a frame: colours stop at 255 again, and vector unit 1 gets back what it needs for shapes
================
*/
void Rdr_DSVEndFrame(void)
{
    void *pRegs;    // our name
    u32 qwc;        // our name

    Rdr_BeginRegs();
    Rdr_AddReg(1, SCE_GS_COLCLAMP);
    pRegs = Rdr_EndRegs(&qwc);

    Rdr_AddDmaFlushRefDirect(RDR_DMA_VIF1, pRegs, qwc);

    Rdr_AddDmaBaseOff(RDR_DMA_VIF1, VU1_SHAPE_BASE, VU1_SHAPE_OFFSET);
    Rdr_AddDmaRefUnpack(RDR_DMA_VIF1, &gaVUConst[gRdr.frameNumber & 1], VUCONST_QW, 0, UNPACK_V4_32, VUCONST_QW);
}

/*
================
Rdr_DSVRenderSkin

Draws the shadow of a skin, whose bones SetupSkinMatrices has just sent to vector unit 0. pVec is the middle of the character, halfHt half its height,
stretchDist how far away from the light the shadow of its head reaches. That of its feet reaches gDSVFloorStretch, and what is between is shared out
by the height on the screen
================
*/
void Rdr_DSVRenderSkin(sRdrDSV *pDSV, sRdrLight *pLight, sVec3 *pVec, f32 halfHt, f32 stretchDist)
{
    sVec3 vec;
    float distRatio;
    float sz;
    float distRatio2;
    float headheight;
    sRdrDSVEdge *pEdge;
    u8 *pDst;
    u8 *pDstEdge;
    u32 edge;
    s32 numVert;
    s32 maxVertPkt;

    // where the light is on the screen
    Vec3_Sub(&vec, &pLight->worldPos, &gpCamera->pos);
    Vec3_MulMatTransp((sVec3 *) &stretchData[1], &vec, &gpCamera->mat);

    sz = 1.0f / gDSVVUConst.dval.z;
    stretchData[1].x *= gDSVVUConst.dval.x * sz;
    stretchData[1].y *= gDSVVUConst.dval.y * sz;
    stretchData[1].z *= sz;
    stretchData[1].w = stretchData[1].z;

    // how many times its distance from the light each end of the character is moved
    Vec3_Sub(&vec, pVec, &pLight->worldPos);
    vec.y -= halfHt;
    distRatio2 = gDSVFloorStretch / Vec3_LenAcc(&vec);
    vec.y += 2.0f * halfHt;
    distRatio = stretchDist / Vec3_LenAcc(&vec);

    Vec3_Sub(&vec, pVec, &gpCamera->pos);
    headheight = vec.x * gpCamera->mat.Yx + (vec.y + halfHt) * gpCamera->mat.Yy + vec.z * gpCamera->mat.Yz;
    headheight *= gDSVVUConst.dval.y * sz;

    distRatio2 = (distRatio2 - distRatio) / (2.0f * halfHt * gDSVVUConst.dval.y * sz);

    stretchData[2].x = distRatio2;
    stretchData[2].y = distRatio2;
    stretchData[2].z = distRatio2;
    stretchData[2].w = distRatio2;

    stretchData[3].x = headheight;
    stretchData[3].y = headheight;
    stretchData[3].z = headheight;
    stretchData[3].w = headheight;

    stretchData[0].x = distRatio;
    stretchData[0].y = distRatio;
    stretchData[0].z = distRatio;
    stretchData[0].w = distRatio;

    __asm__ __volatile__(
        "lqc2         vf28, 0x30(%0)\n"     // the head's height on the screen
        "lqc2         vf29, 0x20(%0)\n"     // guess: how much farther a vertex is moved for each unit below it
        "lqc2         vf30, 0x00(%0)\n"     // how far the head is moved
        "lqc2         vf31, 0x10(%0)\n"     // the light
        : : "r"(stretchData));

    // the vertices, and behind them room for all edges, two triangles for each
    pDst = Rdr_MemAllocAligned(pDSV->numVert * sizeof(sVec4) + pDSV->numEdge * 6 * sizeof(sVec4));
    Rdr_VU0Process(pDst, pDSV->pVert, pDSV->numVert, 0, 255, Rdr_DSVSkinProc);

    // an edge whose two faces are on different sides, one towards the light and one away from it, becomes a wall of two triangles
    pEdge = pDSV->pEdge;
    pDstEdge = pDst + pDSV->numVert * sizeof(sVec4);

    for (edge = 0; edge < pDSV->numEdge; edge++, pEdge++) {
        if (((sVec4 *) pDst)[pEdge->f0].w != ((sVec4 *) pDst)[pEdge->f1].w) {
            Vec4_Copy(&((sVec4 *) pDstEdge)[0], &((sVec4 *) pDst)[pEdge->v0]);
            Vec4_Copy(&((sVec4 *) pDstEdge)[1], &((sVec4 *) pDst)[pEdge->v1]);
            Vec4_Copy(&((sVec4 *) pDstEdge)[2], &((sVec4 *) pDst)[pEdge->v3]);

            Vec4_Copy(&((sVec4 *) pDstEdge)[3], &((sVec4 *) pDst)[pEdge->v0]);
            Vec4_Copy(&((sVec4 *) pDstEdge)[4], &((sVec4 *) pDst)[pEdge->v3]);
            Vec4_Copy(&((sVec4 *) pDstEdge)[5], &((sVec4 *) pDst)[pEdge->v2]);

            // only the first corner's w says how the triangle is turned
            ((sVec4 *) pDstEdge)[1].w = ((sVec4 *) pDstEdge)[1].z;
            ((sVec4 *) pDstEdge)[2].w = ((sVec4 *) pDstEdge)[2].z;
            ((sVec4 *) pDstEdge)[4].w = ((sVec4 *) pDstEdge)[4].z;
            ((sVec4 *) pDstEdge)[5].w = ((sVec4 *) pDstEdge)[5].z;

            pDstEdge += 6 * sizeof(sVec4);
        }
    }

    numVert = (pDstEdge - pDst) >> 4;
    Rdr_MemShrink(pDst, numVert * sizeof(sVec4));

    maxVertPkt = 255;
    while (numVert > 0) {
        u32 inpVert = MIN(maxVertPkt, numVert);

        Rdr_AddDmaRefUnpack(RDR_DMA_VIF1, pDst, inpVert, UNPACK_TO_BUFFER, UNPACK_V4_32, inpVert);
        numVert -= maxVertPkt;
        Rdr_AddDmaItopMscal(RDR_DMA_VIF1, inpVert, (u32) Rdr_ShadowEntry);

        pDst += inpVert * sizeof(sVec4);
    }
}

/*
================
Rdr_DSVRender

Draws the shadow of a shape at pVec with the rotation pMat. stretchDist is how far away from the light it reaches. pMtxPal and halfHt aren't used
================
*/
void Rdr_DSVRender(sRdrDSV *pDSV, sRdrLight *pLight, sMat33 *pMat, sVec3 *pVec, sMat34 *pMtxPal, f32 halfHt, f32 stretchDist)
{
    u32 edge;
    s32 numVert;
    s32 maxVertPkt;
    sVec3 vec;
    sVec3 vec2;
    sMat33 mat;
    float sz;
    float dx, dy;
    sMat44 mat44;
    sMat44 *pM;
    u8 *pDst;
    u8 *pDstEdge;
    float distRatio;
    sRdrDSVEdge *pEdge;

    // from the shape to the screen
    Mat33_MulTranspRight(&mat, pMat, &gpCamera->mat);
    Vec3_Sub(&vec2, pVec, &gpCamera->pos);
    Vec3_MulMatTransp(&vec, &vec2, &gpCamera->mat);

    sz = 1.0f / gDSVVUConst.dval.z;
    pM = &mat44;
    dx = gDSVVUConst.dval.x * sz;
    dy = gDSVVUConst.dval.y * sz;

    pM->Xx = mat.Xx * dx; pM->Xy = mat.Xy * dy; pM->Xz = mat.Xz * sz; pM->Xw = mat.Xz * sz;
    pM->Yx = mat.Yx * dx; pM->Yy = mat.Yy * dy; pM->Yz = mat.Yz * sz; pM->Yw = mat.Yz * sz;
    pM->Zx = mat.Zx * dx; pM->Zy = mat.Zy * dy; pM->Zz = mat.Zz * sz; pM->Zw = mat.Zz * sz;
    pM->Wx = vec.x * dx; pM->Wy = vec.y * dy; pM->Wz = vec.z * sz; pM->Ww = vec.z * sz;

    Rdr_VU0UploadMpg(Rdr_VU0ShadowMpg);

    // how many times its distance from the light a vertex is moved
    Vec3_Sub(&vec2, pVec, &pLight->worldPos);
    distRatio = stretchDist / Vec3_LenAcc(&vec2);

    stretchData[0].x = distRatio;
    stretchData[0].y = distRatio;
    stretchData[0].z = distRatio;
    stretchData[0].w = distRatio;

    // where the shape sees the light
    Vec3_Sub(&vec, &pLight->worldPos, pVec);
    Vec3_MulMatTransp((sVec3 *) &stretchData[1], &vec, pMat);
    stretchData[1].w = 1.0f;

    __asm__ __volatile__(
        "lqc2         vf6, 0x10(%1)\n"      // the light
        "lqc2         vf1, 0x00(%0)\n"      // the matrix
        "lqc2         vf2, 0x10(%0)\n"
        "lqc2         vf3, 0x20(%0)\n"
        "lqc2         vf4, 0x30(%0)\n"
        "lqc2         vf5, 0x00(%1)\n"      // how far a vertex is moved
        // the light on the screen
        "vmulax.xyzw  ACC, vf1, vf6x\n"
        "vmadday.xyzw ACC, vf2, vf6y\n"
        "vmaddaz.xyzw ACC, vf3, vf6z\n"
        "vmaddw.xyzw  vf7, vf4, vf6w\n"
        : : "r"(pM), "r"(stretchData));

    // the vertices, and behind them room for all edges, two triangles for each
    pDst = Rdr_MemAllocAligned(pDSV->numVert * sizeof(sVec4) + pDSV->numEdge * 6 * sizeof(sVec4));
    Rdr_VU0Process(pDst, pDSV->pVert, pDSV->numVert, 0, 255, Rdr_DSVProc);

    // an edge whose two faces are on different sides, one towards the light and one away from it, becomes a wall of two triangles
    pEdge = pDSV->pEdge;
    pDstEdge = pDst + pDSV->numVert * sizeof(sVec4);

    for (edge = 0; edge < pDSV->numEdge; edge++, pEdge++) {
        if (((sVec4 *) pDst)[pEdge->f0].w != ((sVec4 *) pDst)[pEdge->f1].w) {
            Vec4_Copy(&((sVec4 *) pDstEdge)[0], &((sVec4 *) pDst)[pEdge->v0]);
            Vec4_Copy(&((sVec4 *) pDstEdge)[1], &((sVec4 *) pDst)[pEdge->v1]);
            Vec4_Copy(&((sVec4 *) pDstEdge)[2], &((sVec4 *) pDst)[pEdge->v3]);

            Vec4_Copy(&((sVec4 *) pDstEdge)[3], &((sVec4 *) pDst)[pEdge->v0]);
            Vec4_Copy(&((sVec4 *) pDstEdge)[4], &((sVec4 *) pDst)[pEdge->v3]);
            Vec4_Copy(&((sVec4 *) pDstEdge)[5], &((sVec4 *) pDst)[pEdge->v2]);

            // only the first corner's w says how the triangle is turned
            ((sVec4 *) pDstEdge)[1].w = ((sVec4 *) pDstEdge)[1].z;
            ((sVec4 *) pDstEdge)[2].w = ((sVec4 *) pDstEdge)[2].z;
            ((sVec4 *) pDstEdge)[4].w = ((sVec4 *) pDstEdge)[4].z;
            ((sVec4 *) pDstEdge)[5].w = ((sVec4 *) pDstEdge)[5].z;

            pDstEdge += 6 * sizeof(sVec4);
        }
    }

    numVert = (pDstEdge - pDst) >> 4;
    Rdr_MemShrink(pDst, numVert * sizeof(sVec4));

    maxVertPkt = 255;
    while (numVert > 0) {
        u32 inpVert = MIN(maxVertPkt, numVert);

        Rdr_AddDmaRefUnpack(RDR_DMA_VIF1, pDst, inpVert, UNPACK_TO_BUFFER, UNPACK_V4_32, inpVert);
        numVert -= maxVertPkt;
        Rdr_AddDmaItopMscal(RDR_DMA_VIF1, inpVert, (u32) Rdr_ShadowEntry);

        pDst += inpVert * sizeof(sVec4);
    }
}

/*
================
Rdr_DSVProc

For Rdr_VU0Process: moves the qwc vertices at pSpr, three to a triangle, two triangles in each round. guess: the program leaves the vertex on the
screen or the end of its shadow, and in the w of each whether the triangle is turned to the light
================
*/
void Rdr_DSVProc(int pSpr, u32 qwc)
{
    __asm__ __volatile__(
        ".set noreorder\n"
        "addiu        $8, %0, 0\n"

        // the first triangle
        "lqc2         vf11, 0x00(%0)\n"
        "lqc2         vf12, 0x10(%0)\n"
        "lqc2         vf13, 0x20(%0)\n"
        "vcallms      0x0\n"                 // Rdr_ShadowEntry1

        "1:\n"
        // the second one comes while the program works
        "lqc2         vf14, 0x30(%0)\n"
        "lqc2         vf15, 0x40(%0)\n"
        "lqc2         vf16, 0x50(%0)\n"
        "addiu        %0, %0, 0x60\n"
        "vcallms      0xE8\n"                // Rdr_ShadowEntry2 starts as soon as the first program has ended
        "nop\n"
        "nop\n"
        "nop\n"
        "nop\n"
        "nop\n"

        // the first one is done
        "sqc2         vf11, 0x00($8)\n"
        "sqc2         vf12, 0x10($8)\n"
        "sqc2         vf13, 0x20($8)\n"

        // and the first one of the next round
        "lqc2         vf11, 0x00(%0)\n"
        "lqc2         vf12, 0x10(%0)\n"
        "lqc2         vf13, 0x20(%0)\n"
        "vcallms      0x0\n"
        "addi         %1, %1, -6\n"
        "nop\n"
        "nop\n"
        "nop\n"
        "nop\n"

        // the second one is done
        "sqc2         vf14, 0x30($8)\n"
        "sqc2         vf15, 0x40($8)\n"
        "sqc2         vf16, 0x50($8)\n"

        "bgtz         %1, 1b\n"
        "addiu        $8, $8, 0x60\n"
        ".set reorder\n"
        : "+r"(pSpr), "+r"(qwc) : : "$8", "memory");
}

/*
================
Rdr_DSVSkinProc

The same as Rdr_DSVProc for a skin. The lowest byte of a vertex's w names its bone, as the place of its matrix in vector unit 0's memory
================
*/
void Rdr_DSVSkinProc(int pSpr, u32 qwc)
{
    __asm__ __volatile__(
        ".set noreorder\n"
        "lui          $9, 0x7000\n"
        "ori          $9, $9, 0x3000\n"      // the bones' matrices on the scratchpad, see SetupSkinMatrices
        "addiu        $11, $0, 0xFC0\n"      // the last matrix, counted in bytes from the first one
        "addiu        $8, %0, 0\n"

        // the first triangle
        "lqc2         vf13, 0x00(%0)\n"
        "lqc2         vf14, 0x10(%0)\n"
        "lqc2         vf15, 0x20(%0)\n"

        // its first vertex's matrix comes from the scratchpad
        "lbu          $10, 0x0C(%0)\n"
        "sll          $10, $10, 4\n"
        "add          $10, $10, $9\n"
        "lqc2         vf1, 0x00($10)\n"
        "lqc2         vf2, 0x10($10)\n"
        "lqc2         vf3, 0x20($10)\n"
        "lqc2         vf4, 0x30($10)\n"

        // guess: the program reads the other two from vector unit 0's memory
        "lbu          $10, 0x1C(%0)\n"
        "ctc2         $10, $vi1\n"
        "lbu          $10, 0x2C(%0)\n"
        "ctc2         $10, $vi2\n"
        "vcallms      0x430\n"               // Rdr_ShadowSkin2Entry1

        "1:\n"
        // the second one comes while it works, in the same way
        "lqc2         vf16, 0x30(%0)\n"
        "lqc2         vf17, 0x40(%0)\n"
        "lqc2         vf18, 0x50(%0)\n"
        "lbu          $10, 0x3C(%0)\n"
        "sll          $10, $10, 4\n"
        "ble          $10, $11, 2f\n"
        "add          $10, $10, $9\n"
        "sub          $10, $10, $11\n"
        "2:\n"
        "lqc2         vf5, 0x00($10)\n"
        "lqc2         vf6, 0x10($10)\n"
        "lqc2         vf7, 0x20($10)\n"
        "lqc2         vf8, 0x30($10)\n"
        "lbu          $10, 0x4C(%0)\n"
        "ctc2         $10, $vi3\n"
        "lbu          $10, 0x5C(%0)\n"
        "ctc2         $10, $vi4\n"
        "addiu        %0, %0, 0x60\n"
        "vcallms      0x5C0\n"               // Rdr_ShadowSkin2Entry2 starts as soon as the first program has ended

        // the matrices for the first one of the next round
        "lbu          $10, 0x0C(%0)\n"
        "sll          $10, $10, 4\n"
        "ble          $10, $11, 3f\n"
        "add          $10, $10, $9\n"
        "sub          $10, $10, $11\n"
        "3:\n"
        "lqc2         vf1, 0x00($10)\n"
        "lqc2         vf2, 0x10($10)\n"
        "lqc2         vf3, 0x20($10)\n"
        "lqc2         vf4, 0x30($10)\n"
        "lbu          $10, 0x1C(%0)\n"
        "ctc2         $10, $vi1\n"
        "lbu          $10, 0x2C(%0)\n"
        "ctc2         $10, $vi2\n"

        // the first one is done
        "sqc2         vf13, 0x00($8)\n"
        "sqc2         vf14, 0x10($8)\n"
        "sqc2         vf15, 0x20($8)\n"

        // and the first one of the next round
        "lqc2         vf13, 0x00(%0)\n"
        "lqc2         vf14, 0x10(%0)\n"
        "lqc2         vf15, 0x20(%0)\n"
        "vcallms      0x430\n"
        "addi         %1, %1, -6\n"
        "nop\n"
        "nop\n"
        "nop\n"
        "nop\n"

        // the second one is done
        "sqc2         vf16, 0x30($8)\n"
        "sqc2         vf17, 0x40($8)\n"
        "sqc2         vf18, 0x50($8)\n"

        "bgtz         %1, 1b\n"
        "addiu        $8, $8, 0x60\n"
        ".set reorder\n"
        : "+r"(pSpr), "+r"(qwc) : : "$8", "$9", "$10", "$11", "memory");
}

/*
================
Rdr_CopyShadowToAlpha

Draws the buffer for shadows into the alpha of the picture, in strips of 32 pixels: dstAlpha for each pixel in which something is left, 0 for the
others. Rdr_ApplyShadowBuffer then darkens those that have the highest bit of alpha
================
*/
void Rdr_CopyShadowToAlpha(u32 dstAlpha)
{
    u32 i;
    void *pRegs;    // our name
    u32 qwc;        // our name

    Rdr_BeginRegsCount(11);
    Rdr_AddReg(0, SCE_GS_TEXFLUSH);
    Rdr_AddReg(SCE_GS_SET_XYOFFSET(0, 0), SCE_GS_XYOFFSET_1);
    Rdr_AddReg(SCE_GS_SET_SCISSOR(0, gRdr_FsAA.drawWd, 0, gRdr_FsAA.drawHt), SCE_GS_SCISSOR_1);
    Rdr_AddReg(SCE_GS_SET_FRAME(gRdr_FsAA.drawFBP, gRdr_FsAA.drawWd / 64, gRdr_FsAA.drawPSM, 0x00FFFFFF), SCE_GS_FRAME_1);
    Rdr_AddReg(SCE_GS_SET_TEX0(gRdr_FsAA.shadFBP * 32, gRdr_FsAA.shadWd / 64, gRdr_FsAA.shadPSM, 10, 10, 1, 1, 0, 0, 0, 0, 0), SCE_GS_TEX0_1);
    Rdr_AddReg(SCE_GS_SET_TEST(1, 0, 0, 1, 0, 0, 0, 0), SCE_GS_TEST_1);
    Rdr_AddReg(SCE_GS_SET_TEX1(1, 0, 0, 0, 0, 0, 0), SCE_GS_TEX1_1);
    Rdr_AddReg(0, SCE_GS_FBA_1);
    Rdr_AddReg(SCE_GS_SET_TEXA(dstAlpha, 1, 0), SCE_GS_TEXA);    // a black pixel gets 0
    Rdr_AddReg(SCE_GS_SET_PRIM(6, 0, 1, 0, 0, 0, 1, 0, 0), SCE_GS_PRIM);
    Rdr_AddReg(SCE_GS_SET_RGBAQ(128, 128, 128, 128, 0x3F800000), SCE_GS_RGBAQ);

    // two corners for each strip, UV and XYZ2 of each
    Rdr_AddReg(SCE_GIF_SET_TAG(gRdr_FsAA.drawWd / 32, 0, 0, 0, 1, 4), 0x5353);

    for (i = 0; i < gRdr_FsAA.drawWd; i += 32) {
        Rdr_AddReg(SCE_GS_SET_UV(i * 16 + 8, 8), SCE_GS_SET_XYZ(i * 16, 0, 0));
        Rdr_AddReg(SCE_GS_SET_UV((i + 32) * 16 + 8, gRdr_FsAA.shadHt * 16 + 8), SCE_GS_SET_XYZ(i * 16 + 32 * 16, gRdr_FsAA.drawHt * 16, 0));
    }

    Rdr_AddReg(SCE_GIF_SET_TAG(2, 1, 0, 0, 0, 1), SCE_GIF_PACKED_AD);
    Rdr_AddReg(0, SCE_GS_TEXFLUSH);
    Rdr_AddReg(SCE_GS_SET_TEX1(1, 0, 1, 1, 1, 0, 1), SCE_GS_TEX1_1);
    pRegs = Rdr_EndRegsCount(&qwc);

    Rdr_AddDmaFlushRefDirect(RDR_DMA_VIF1, pRegs, qwc);
}

/*
================
Rdr_ApplyShadowBuffer

Darkens the picture, in strips of 32 pixels, wherever the highest bit of its alpha is set
================
*/
void Rdr_ApplyShadowBuffer(void)
{
    u32 i;
    void *pRegs;    // our name
    u32 qwc;        // our name

    Rdr_BeginRegsCount(8);
    Rdr_AddReg(0, SCE_GS_TEXFLUSH);
    Rdr_AddReg(SCE_GS_SET_FRAME(gRdr_FsAA.drawFBP, gRdr_FsAA.drawWd / 64, gRdr_FsAA.drawPSM, 0), SCE_GS_FRAME_1);
    Rdr_AddReg(SCE_GS_SET_XYOFFSET(0, 0), SCE_GS_XYOFFSET_1);
    Rdr_AddReg(SCE_GS_SET_SCISSOR(0, gRdr_FsAA.drawWd, 0, gRdr_FsAA.drawHt), SCE_GS_SCISSOR_1);
    Rdr_AddReg(SCE_GS_SET_TEST(0, 0, 0, 0, 1, 1, 0, 0), SCE_GS_TEST_1);
    Rdr_AddReg(SCE_GS_SET_ALPHA(1, 2, 2, 2, 0x40), SCE_GS_ALPHA_1);
    Rdr_AddReg(SCE_GS_SET_PRIM(6, 0, 0, 0, 1, 0, 0, 0, 0), SCE_GS_PRIM);
    Rdr_AddReg(SCE_GS_SET_RGBAQ(64, 64, 32, 32, 0x3F800000), SCE_GS_RGBAQ);

    // two corners for each strip, XYZ2 of each
    Rdr_AddReg(SCE_GIF_SET_TAG(gRdr_FsAA.drawWd / 32, 1, 0, 0, 1, 2), 0x55);

    for (i = 0; i < gRdr_FsAA.drawWd; i += 32) {
        Rdr_AddReg(SCE_GS_SET_XYZ(i * 16, 0, 0), SCE_GS_SET_XYZ((i + 32) * 16, gRdr_FsAA.drawHt * 16, 0));
    }

    pRegs = Rdr_EndRegsCount(&qwc);

    Rdr_AddDmaFlushRefDirect(RDR_DMA_VIF1, pRegs, qwc);
}
