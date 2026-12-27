// ps2_rdr_light.c -- the lights, and the colours that they give the vertices of shapes and skins

#include "common.h"
#include "Core/game/maths/inc/ps2_vecmat.h"
#include "Core/game/maths/inc/maths.h"
#include "Core/game/rdr2/inc/ps2_rdr_light.h"
#include "Core/game/rdr2/inc/ps2_rdr_mem.h"
#include "Core/game/rdr2/inc/ps2_rdr_vu.h"

sRdrRGBA gRdrColours[2] = {
    { 0, 0, 0, 0 },
    { 255, 255, 255, 255 }
};
sRdrLighting *gpRdrLighting;

/*
================
Rdr_LightInit

Gets the memory for numLights lights, and sets a dark grey as the light that comes from everywhere
================
*/
BOOL Rdr_LightInit(u32 numLights)
{
    gpRdrLighting = Mem_Malloc(sizeof(sRdrLighting), "Rdr Lighting");
    memset(gpRdrLighting, 0, sizeof(sRdrLighting));

    gpRdrLighting->numAllocLights = numLights;

    gpRdrLighting->aColour[4].x = 38.0f;
    gpRdrLighting->aColour[4].y = 35.0f;
    gpRdrLighting->aColour[4].z = 30.0f;

    gpRdrLighting->pLightBuff = Mem_Malloc(numLights * sizeof(sRdrLight), "Rdr Lights Buffer");
    gpRdrLighting->numLights = 0;
    Rdr_SetNumActiveLights(0);

    return TRUE;
}

/*
================
Rdr_LightTerm
================
*/
void Rdr_LightTerm(void)
{
    Mem_Free(gpRdrLighting->pLightBuff);
    Mem_Free(gpRdrLighting);
    gpRdrLighting = NULL;
}

/*
================
Rdr_LightCreate

Makes a light and returns it in *ppLight. Nothing checks whether there is room for one more
================
*/
BOOL Rdr_LightCreate(sVec3 *pPos, f32 range, sRdrRGBA *pClr, sRdrLight **ppLight)
{
    sRdrLight *pLight;

    pLight = &gpRdrLighting->pLightBuff[gpRdrLighting->numLights++];
    memset(pLight, 0, sizeof(sRdrLight));

    Rdr_LightSetPos(pLight, pPos);
    Rdr_LightSetColour(pLight, pClr);
    Rdr_LightSetRange(pLight, range);

    *ppLight = pLight;

    return TRUE;
}

/*
================
Rdr_LightDelete

Only forgets the light: its memory isn't used again
================
*/
void Rdr_LightDelete(sRdrLight **ppLight)
{
    if (*ppLight) {
        *ppLight = NULL;
    }
}

/*
================
Rdr_LightSet

Makes pLight number id of the lights that shine on the next objects. Rdr_LightCalcDirection has to be called first
================
*/
void Rdr_LightSet(sRdrLight *pLight, u32 id)
{
    gpRdrLighting->aLight[id] = pLight->worldDir;
    gpRdrLighting->aColour[id].x = pLight->clr.r;
    gpRdrLighting->aColour[id].y = pLight->clr.g;
    gpRdrLighting->aColour[id].z = pLight->clr.b;
}

/*
================
Rdr_SetGlobalAmbClr

Sets the light that comes from everywhere
================
*/
void Rdr_SetGlobalAmbClr(sRdrRGBA *pClr)
{
    gpRdrLighting->aColour[4].x = pClr->r;
    gpRdrLighting->aColour[4].y = pClr->g;
    gpRdrLighting->aColour[4].z = pClr->b;
}

/*
================
Rdr_SetGlobalMatClr

Does nothing
================
*/
void Rdr_SetGlobalMatClr(sRdrRGBA *pClr)
{
}

/*
================
Rdr_LightCalcDirection

Works out in which direction the light is, seen from pPos
================
*/
void Rdr_LightCalcDirection(sRdrLight *pLight, sVec3 *pPos)
{
    Vec3_Sub(&pLight->worldDir, &pLight->worldPos, pPos);
    Vec3_Normalise(&pLight->worldDir);
}

/*
================
Rdr_LightSkin

Works out the colours of a skin's vertices from the lights, the normals and the bones, and returns them, one word for each normal, in this frame's
memory. guess: with zSpec the skin was to shine as well; nothing reads specOn
================
*/
u32 *Rdr_LightSkin(sRdrSkin *pSkin, sAnimOutput *pOutput, int zSpec)
{
    sMat44 *pLmat;
    sMat44 *pCmat;
    u32 lp;
    u32 lp2;
    sMat33 *pMat;
    u32 *pColours;    // our name

    gpRdrLighting->specOn = zSpec;

    // for each bone the directions of the four lights as it sees them, in columns
    for (lp = 0; lp < pOutput->numNodes; lp++) {
        sVec3 vecs[4];

        pMat = &pOutput->aMat[lp];

        for (lp2 = 0; lp2 < gpRdrLighting->numActiveLights; lp2++) {
            Vec3_MulMatTransp(&vecs[lp2], &gpRdrLighting->aLight[lp2], pMat);
        }
        for (; lp2 < 4; lp2++) {
            Vec3_Zero(&vecs[lp2]);
        }

        pLmat = (sMat44 *) (SPR_BASE + 2 * sizeof(sDmaTag) + lp * sizeof(sMat44));

        pLmat->Xx = vecs[0].x; pLmat->Xy = vecs[1].x; pLmat->Xz = vecs[2].x; pLmat->Xw = vecs[3].x;
        pLmat->Yx = vecs[0].y; pLmat->Yy = vecs[1].y; pLmat->Yz = vecs[2].y; pLmat->Yw = vecs[3].y;
        pLmat->Zx = vecs[0].z; pLmat->Zy = vecs[1].z; pLmat->Zz = vecs[2].z; pLmat->Zw = vecs[3].z;
    }

    Rdr_VU0AddDmaRefUnpack((sDmaTag *) SPR_BASE, (void *) (SPR_BASE + 2 * sizeof(sDmaTag)), pOutput->numNodes * 4, 0);
    Rdr_VU0AddDmaEnd((sDmaTag *) (SPR_BASE + sizeof(sDmaTag)));
    Rdr_VU0SendDma((void *) SPR_BASE);

    pCmat = &gpRdrLighting->colourMat;

    Vec3_Copy((sVec3 *) &pCmat->Xx, &gpRdrLighting->aColour[0]);
    Vec3_Copy((sVec3 *) &pCmat->Yx, &gpRdrLighting->aColour[1]);
    Vec3_Copy((sVec3 *) &pCmat->Zx, &gpRdrLighting->aColour[2]);
    Vec3_Copy((sVec3 *) &pCmat->Wx, &gpRdrLighting->aColour[4]);
    pCmat->Xw = 1.0f;
    pCmat->Yw = 1.0f;
    pCmat->Zw = 1.0f;
    pCmat->Ww = 1.0f;

    Rdr_VU0UploadMpg(Rdr_VU0Mpg);

    __asm__ __volatile__(
        // Rdr_VULightInit. guess: sets the program's constants
        "vcallms      0x0\n"
        // the lights' colours, and the one that comes from everywhere
        "lqc2         vf5, 0x00(%1)\n"
        "lqc2         vf6, 0x10(%1)\n"
        "lqc2         vf7, 0x20(%1)\n"
        "lqc2         vf8, 0x30(%1)\n"
        : : "r"(&gpRdrLighting->lightMat), "r"(&gpRdrLighting->colourMat));

    pColours = Rdr_MemAlloc(pSkin->numVertNorm * sizeof(u32));
    Rdr_VU0Process(pColours, pSkin->vtxArrayInfo.pVNorm, pSkin->numVertNorm, 2, 256, Rdr_LightProcSkin);

    return pColours;
}

/*
================
Rdr_LightProcSkin

For Rdr_VU0Process: turns the qwc normals at pSpr into colours of four bytes in the same place, sixteen in each round. guess: the fourth number of a
normal says where in vector unit 0's memory the lights of its bone are
================
*/
void Rdr_LightProcSkin(int pSpr, u32 qwc)
{
    __asm__ __volatile__(
        ".set noreorder\n"
        "addiu        $8, %0, 0\n"

        // the first eight normals: Rdr_LightSkinEntry1 lights them
        "lqc2         vf10, 0x00(%0)\n"
        "lqc2         vf11, 0x10(%0)\n"
        "lqc2         vf12, 0x20(%0)\n"
        "lqc2         vf13, 0x30(%0)\n"
        "lqc2         vf14, 0x40(%0)\n"
        "lqc2         vf15, 0x50(%0)\n"
        "lqc2         vf16, 0x60(%0)\n"
        "lqc2         vf17, 0x70(%0)\n"
        "vcallms      0x510\n"

        "1:\n"
        // the next eight come while it works; Rdr_LightSkinEntry2 starts as soon as it has ended
        "lqc2         vf20, 0x80(%0)\n"
        "lqc2         vf21, 0x90(%0)\n"
        "lqc2         vf22, 0xA0(%0)\n"
        "lqc2         vf23, 0xB0(%0)\n"
        "lqc2         vf24, 0xC0(%0)\n"
        "lqc2         vf25, 0xD0(%0)\n"
        "lqc2         vf26, 0xE0(%0)\n"
        "lqc2         vf27, 0xF0(%0)\n"
        "addiu        %0, %0, 0x100\n"
        "vcallms      0x7F0\n"

        // the colours of the first eight, each packed from four words into four bytes
        "qmfc2        $9, vf10\n"
        "ppacb        $9, $0, $9\n"
        "ppacb        $9, $0, $9\n"
        "sw           $9, 0x00($8)\n"
        "qmfc2        $9, vf11\n"
        "ppacb        $9, $0, $9\n"
        "ppacb        $9, $0, $9\n"
        "sw           $9, 0x04($8)\n"
        "qmfc2        $9, vf12\n"
        "ppacb        $9, $0, $9\n"
        "ppacb        $9, $0, $9\n"
        "sw           $9, 0x08($8)\n"
        "qmfc2        $9, vf13\n"
        "ppacb        $9, $0, $9\n"
        "ppacb        $9, $0, $9\n"
        "sw           $9, 0x0C($8)\n"
        "qmfc2        $9, vf14\n"
        "ppacb        $9, $0, $9\n"
        "ppacb        $9, $0, $9\n"
        "sw           $9, 0x10($8)\n"
        "qmfc2        $9, vf15\n"
        "ppacb        $9, $0, $9\n"
        "ppacb        $9, $0, $9\n"
        "sw           $9, 0x14($8)\n"
        "qmfc2        $9, vf16\n"
        "ppacb        $9, $0, $9\n"
        "ppacb        $9, $0, $9\n"
        "sw           $9, 0x18($8)\n"
        "qmfc2        $9, vf17\n"
        "ppacb        $9, $0, $9\n"
        "ppacb        $9, $0, $9\n"
        "sw           $9, 0x1C($8)\n"

        // and the first eight of the next round
        "lqc2         vf10, 0x00(%0)\n"
        "lqc2         vf11, 0x10(%0)\n"
        "lqc2         vf12, 0x20(%0)\n"
        "lqc2         vf13, 0x30(%0)\n"
        "lqc2         vf14, 0x40(%0)\n"
        "lqc2         vf15, 0x50(%0)\n"
        "lqc2         vf16, 0x60(%0)\n"
        "lqc2         vf17, 0x70(%0)\n"
        "vcallms      0x510\n"
        "addi         %1, %1, -16\n"

        // the colours of the second eight
        "qmfc2        $9, vf20\n"
        "ppacb        $9, $0, $9\n"
        "ppacb        $9, $0, $9\n"
        "sw           $9, 0x20($8)\n"
        "qmfc2        $9, vf21\n"
        "ppacb        $9, $0, $9\n"
        "ppacb        $9, $0, $9\n"
        "sw           $9, 0x24($8)\n"
        "qmfc2        $9, vf22\n"
        "ppacb        $9, $0, $9\n"
        "ppacb        $9, $0, $9\n"
        "sw           $9, 0x28($8)\n"
        "qmfc2        $9, vf23\n"
        "ppacb        $9, $0, $9\n"
        "ppacb        $9, $0, $9\n"
        "sw           $9, 0x2C($8)\n"
        "qmfc2        $9, vf24\n"
        "ppacb        $9, $0, $9\n"
        "ppacb        $9, $0, $9\n"
        "sw           $9, 0x30($8)\n"
        "qmfc2        $9, vf25\n"
        "ppacb        $9, $0, $9\n"
        "ppacb        $9, $0, $9\n"
        "sw           $9, 0x34($8)\n"
        "qmfc2        $9, vf26\n"
        "ppacb        $9, $0, $9\n"
        "ppacb        $9, $0, $9\n"
        "sw           $9, 0x38($8)\n"
        "qmfc2        $9, vf27\n"
        "ppacb        $9, $0, $9\n"
        "ppacb        $9, $0, $9\n"
        "sw           $9, 0x3C($8)\n"

        "bgtz         %1, 1b\n"
        "addiu        $8, $8, 0x40\n"
        ".set reorder\n"
        : "+r"(pSpr), "+r"(qwc) : : "$8", "$9", "memory");
}

/*
================
Rdr_LightShape

The same as Rdr_LightSkin for a shape, which has one matrix
================
*/
u32 *Rdr_LightShape(sRdrShape *pShape, sMat33 *pMat, int zSpec)
{
    sMat44 *pLmat;
    sMat44 *pCmat;
    sVec3 vecs[4];
    u32 lp;
    u32 *pColours;    // our name

    gpRdrLighting->specOn = zSpec;

    for (lp = 0; lp < gpRdrLighting->numActiveLights; lp++) {
        Vec3_MulMatTransp(&vecs[lp], &gpRdrLighting->aLight[lp], pMat);
    }
    for (; lp < 4; lp++) {
        Vec3_Zero(&vecs[lp]);
    }

    pLmat = &gpRdrLighting->lightMat;

    pLmat->Xx = vecs[0].x; pLmat->Xy = vecs[1].x; pLmat->Xz = vecs[2].x; pLmat->Xw = vecs[3].x;
    pLmat->Yx = vecs[0].y; pLmat->Yy = vecs[1].y; pLmat->Yz = vecs[2].y; pLmat->Yw = vecs[3].y;
    pLmat->Zx = vecs[0].z; pLmat->Zy = vecs[1].z; pLmat->Zz = vecs[2].z; pLmat->Zw = vecs[3].z;

    pCmat = &gpRdrLighting->colourMat;

    Vec3_Copy((sVec3 *) &pCmat->Xx, &gpRdrLighting->aColour[0]);
    Vec3_Copy((sVec3 *) &pCmat->Yx, &gpRdrLighting->aColour[1]);
    Vec3_Copy((sVec3 *) &pCmat->Zx, &gpRdrLighting->aColour[2]);
    Vec3_Copy((sVec3 *) &pCmat->Wx, &gpRdrLighting->aColour[4]);
    pCmat->Xw = 1.0f;
    pCmat->Yw = 1.0f;
    pCmat->Zw = 1.0f;
    pCmat->Ww = 1.0f;

    Rdr_VU0UploadMpg(Rdr_VU0Mpg);

    __asm__ __volatile__(
        // Rdr_VULightInit. guess: sets the program's constants
        "vcallms      0x0\n"
        // the lights' directions, in columns
        "lqc2         vf1, 0x00(%0)\n"
        "lqc2         vf2, 0x10(%0)\n"
        "lqc2         vf3, 0x20(%0)\n"
        "lqc2         vf4, 0x30(%0)\n"
        // their colours, and the one that comes from everywhere
        "lqc2         vf5, 0x00(%1)\n"
        "lqc2         vf6, 0x10(%1)\n"
        "lqc2         vf7, 0x20(%1)\n"
        "lqc2         vf8, 0x30(%1)\n"
        : : "r"(&gpRdrLighting->lightMat), "r"(&gpRdrLighting->colourMat));

    pColours = Rdr_MemAllocAligned(pShape->numVertNorm * sizeof(u32));
    Rdr_VU0Process(pColours, pShape->vtxArrayInfo.pVNorm, pShape->numVertNorm, 2, 256, Rdr_LightProcShape);

    return pColours;
}

/*
================
Rdr_LightProcShape

For Rdr_VU0Process: the same as Rdr_LightProcSkin for the normals of a shape
================
*/
void Rdr_LightProcShape(int pSpr, u32 qwc)
{
    __asm__ __volatile__(
        ".set noreorder\n"
        "addiu        $8, %0, 0\n"

        // the first eight normals: Rdr_LightEntry1 lights them
        "lqc2         vf10, 0x00(%0)\n"
        "lqc2         vf11, 0x10(%0)\n"
        "lqc2         vf12, 0x20(%0)\n"
        "lqc2         vf13, 0x30(%0)\n"
        "lqc2         vf14, 0x40(%0)\n"
        "lqc2         vf15, 0x50(%0)\n"
        "lqc2         vf16, 0x60(%0)\n"
        "lqc2         vf17, 0x70(%0)\n"
        "vcallms      0x10\n"

        "1:\n"
        // the next eight come while it works; Rdr_LightEntry2 starts as soon as it has ended
        "lqc2         vf20, 0x80(%0)\n"
        "lqc2         vf21, 0x90(%0)\n"
        "lqc2         vf22, 0xA0(%0)\n"
        "lqc2         vf23, 0xB0(%0)\n"
        "lqc2         vf24, 0xC0(%0)\n"
        "lqc2         vf25, 0xD0(%0)\n"
        "lqc2         vf26, 0xE0(%0)\n"
        "lqc2         vf27, 0xF0(%0)\n"
        "addiu        %0, %0, 0x100\n"
        "vcallms      0x290\n"

        // the colours of the first eight, each packed from four words into four bytes
        "qmfc2        $9, vf10\n"
        "ppacb        $9, $0, $9\n"
        "ppacb        $9, $0, $9\n"
        "sw           $9, 0x00($8)\n"
        "qmfc2        $9, vf11\n"
        "ppacb        $9, $0, $9\n"
        "ppacb        $9, $0, $9\n"
        "sw           $9, 0x04($8)\n"
        "qmfc2        $9, vf12\n"
        "ppacb        $9, $0, $9\n"
        "ppacb        $9, $0, $9\n"
        "sw           $9, 0x08($8)\n"
        "qmfc2        $9, vf13\n"
        "ppacb        $9, $0, $9\n"
        "ppacb        $9, $0, $9\n"
        "sw           $9, 0x0C($8)\n"
        "qmfc2        $9, vf14\n"
        "ppacb        $9, $0, $9\n"
        "ppacb        $9, $0, $9\n"
        "sw           $9, 0x10($8)\n"
        "qmfc2        $9, vf15\n"
        "ppacb        $9, $0, $9\n"
        "ppacb        $9, $0, $9\n"
        "sw           $9, 0x14($8)\n"
        "qmfc2        $9, vf16\n"
        "ppacb        $9, $0, $9\n"
        "ppacb        $9, $0, $9\n"
        "sw           $9, 0x18($8)\n"
        "qmfc2        $9, vf17\n"
        "ppacb        $9, $0, $9\n"
        "ppacb        $9, $0, $9\n"
        "sw           $9, 0x1C($8)\n"

        // and the first eight of the next round
        "lqc2         vf10, 0x00(%0)\n"
        "lqc2         vf11, 0x10(%0)\n"
        "lqc2         vf12, 0x20(%0)\n"
        "lqc2         vf13, 0x30(%0)\n"
        "lqc2         vf14, 0x40(%0)\n"
        "lqc2         vf15, 0x50(%0)\n"
        "lqc2         vf16, 0x60(%0)\n"
        "lqc2         vf17, 0x70(%0)\n"
        "vcallms      0x10\n"
        "addi         %1, %1, -16\n"

        // the colours of the second eight
        "qmfc2        $9, vf20\n"
        "ppacb        $9, $0, $9\n"
        "ppacb        $9, $0, $9\n"
        "sw           $9, 0x20($8)\n"
        "qmfc2        $9, vf21\n"
        "ppacb        $9, $0, $9\n"
        "ppacb        $9, $0, $9\n"
        "sw           $9, 0x24($8)\n"
        "qmfc2        $9, vf22\n"
        "ppacb        $9, $0, $9\n"
        "ppacb        $9, $0, $9\n"
        "sw           $9, 0x28($8)\n"
        "qmfc2        $9, vf23\n"
        "ppacb        $9, $0, $9\n"
        "ppacb        $9, $0, $9\n"
        "sw           $9, 0x2C($8)\n"
        "qmfc2        $9, vf24\n"
        "ppacb        $9, $0, $9\n"
        "ppacb        $9, $0, $9\n"
        "sw           $9, 0x30($8)\n"
        "qmfc2        $9, vf25\n"
        "ppacb        $9, $0, $9\n"
        "ppacb        $9, $0, $9\n"
        "sw           $9, 0x34($8)\n"
        "qmfc2        $9, vf26\n"
        "ppacb        $9, $0, $9\n"
        "ppacb        $9, $0, $9\n"
        "sw           $9, 0x38($8)\n"
        "qmfc2        $9, vf27\n"
        "ppacb        $9, $0, $9\n"
        "ppacb        $9, $0, $9\n"
        "sw           $9, 0x3C($8)\n"

        "bgtz         %1, 1b\n"
        "addiu        $8, $8, 0x40\n"
        ".set reorder\n"
        : "+r"(pSpr), "+r"(qwc) : : "$8", "$9", "memory");
}
